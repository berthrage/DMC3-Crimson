#include "CrimsonDarkslayer.hpp"

#include <algorithm>
#include <cstring>
#include <vector>

#include "Actor.hpp"
#include "Config.hpp"
#include "CrimsonAnimation.hpp"
#include "CrimsonCDraw.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonConfig.hpp"
#include "CrimsonConfigGameplay.hpp"
#include "CrimsonEfk.hpp"
#include "CrimsonEfkPreload.hpp"
#include "CrimsonFX.hpp"
#include "CrimsonMotionGraft.hpp"
#include "CrimsonProgression.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonSDL.hpp"
#include "CrimsonYamato.hpp"
#include "DMC3Input.hpp"
#include "File.hpp"
#include "Global.hpp"

namespace CrimsonDarkslayer {

namespace {

constexpr float kFadeInSeconds     = 0.10f;
constexpr float kRaveYInertia      = 2.5f;
constexpr float kRaveYInertiaAccel = -0.27f;
constexpr float kRaveFallBlend     = -1.5f;
constexpr float kRaveVerticalStop  = -1.5f;
constexpr uint32 kFacingTurnSpeed  = 0xE39;
// Seconds after the clip starts, lines the replacement swoosh up with the slash
constexpr float kGroundSlashSfxDelay = 0.30f;
constexpr float kRaveSfxDelay        = 0.10f;
// The overlay multiplies the model colour (0x80 is neutral), so zero alpha hides the model without tinting it
constexpr uint32 kFadeOverlayRgba = 0x00808080;

// Dante's Darkslayer style switch clip in newStyleSwitching02, the Yamato comes out at frame 97
constexpr uint8 kStyleSwitchClip        = 3;
constexpr float kStyleSwitchYamatoFrame = 97.0f;
constexpr float kStyleSwitchLoopFrames  = 50.0f;
constexpr uint8 kStyleSwitchLoopBlend   = 20;

// Vergil's Yamato clips in the bank we keep on MOTION_GROUP_DANTE::DARKSLAYER
namespace Clip {
enum {
    COMBO_1 = 3,
    COMBO_2 = 4,
    COMBO_3 = 5,
    COMBO_TAIL = 0x10,
    RAVE_1 = 6,
    RAVE_2 = 7,
    UPPER_SLASH = 0xB,
};
};

namespace EffectId {
enum {
    COMBO_3 = 0x86,
    UPPER_SLASH = 0x87,
    SLASH = 0x89,
    RAVE_1 = 0x98,
    RAVE_2 = 0x99,
};
};

constexpr uint8 kVergilYamatoGroup = 3;
// Dante's records from here on are zero padding, none of his motions spawn them
constexpr uint32 kFirstFreeRecord = 236;

// Dante's group 27 is a one-clip stub, so Vergil's Yamato group goes in its place
CrimsonMotionGraft::Graft s_graft = { pl000, pl021, kVergilYamatoGroup, MOTION_GROUP_DANTE::DARKSLAYER, kFirstFreeRecord, "Darkslayer" };

// The weapon keeps this table at +0x128 and indexes it with the pose byte, so every pose needs its own entry
YamatoAttachDef s_defs[YAMATO_POSE::TABLE_SIZE];
YamatoAttachDef* s_attachTable[YAMATO_POSE::TABLE_SIZE] = {};
bool s_attachTableReady = false;

DarkslayerState* FindStateByWeapon(uintptr_t weaponAddr) {
    for (int playerIndex = 0; playerIndex < PLAYER_COUNT; playerIndex++) {
        if ((uintptr_t)crimsonPlayer[playerIndex].darkslayer.yamato == weaponAddr) {
            return &crimsonPlayer[playerIndex].darkslayer;
        }
        if ((uintptr_t)crimsonPlayer[playerIndex].darkslayerClone.yamato == weaponAddr) {
            return &crimsonPlayer[playerIndex].darkslayerClone;
        }
    }
    return nullptr;
}

void BuildAttachTable() {
    if (s_attachTableReady) {
        return;
    }
    s_attachTableReady = true;

    auto gameTable = CrimsonReversedCalls::YamatoAttachTable_14058F770();
    for (int pose = 0; pose < YAMATO_POSE::TABLE_SIZE; pose++) {
        auto source = gameTable[pose];
        if (source) {
            std::memcpy(&s_defs[pose], source, sizeof(YamatoAttachDef));
        }
        // 0xFF tells the weapon update this pose has no motion, it then skips the block update and the root
        // matrix seed the blade joints read their parent from and they fault. A plain 0 keeps both running
        if (s_defs[pose].followBone0 == 0xFF) {
            s_defs[pose].followBone0 = 0;
        }
        if (s_defs[pose].followBone1 == 0xFF) {
            s_defs[pose].followBone1 = 0;
        }
        s_attachTable[pose] = &s_defs[pose];
    }
    // Bones from 0x32 up are joints of Vergil's DT body, which ApplyAttach_sub_14022DC60 reads through
    // Vergil-only actor fields and faults on Dante. Those poses take their human counterpart.
    for (int pose = 0; pose < YAMATO_POSE::TABLE_SIZE; pose++) {
        auto& def = s_defs[pose];
        if (def.bladeBone < YAMATO_POSE::DT_OFFSET && def.sheathBone < YAMATO_POSE::DT_OFFSET) {
            continue;
        }
        int human = pose >= YAMATO_POSE::DT_OFFSET ? pose - YAMATO_POSE::DT_OFFSET : YAMATO_POSE::HAND;
        if (s_defs[human].bladeBone >= YAMATO_POSE::DT_OFFSET || s_defs[human].sheathBone >= YAMATO_POSE::DT_OFFSET) {
            human = YAMATO_POSE::HAND;
        }
        std::memcpy(&def, &s_defs[human], sizeof(YamatoAttachDef));
    }
}

std::vector<MoveRecord> s_moveTable;
bool s_moveTableBuilt = false;

void BuildMoveTable() {
    if (s_moveTableBuilt) {
        return;
    }
    s_moveTableBuilt = true;
    s_moveTable.reserve(0x100);

    constexpr byte32 neutralChain = MOVE_RECORD::FLAG_FROM_NEUTRAL | MOVE_RECORD::FLAG_CHAIN;
    constexpr byte32 chain        = MOVE_RECORD::FLAG_CHAIN;
    constexpr byte32 condition    = MOVE_RECORD::FLAG_CHAIN | MOVE_RECORD::FLAG_CONDITION;
    constexpr byte32 neutralCond  = neutralChain | MOVE_RECORD::FLAG_CONDITION;

    auto upperSlash          = CrimsonMotionGraft::StyleRecord(ACTION_DANTE::DARKSLAYER_UPPER_SLASH, 9, neutralChain);
    upperSlash.inputSource   = MOVE_RECORD::INPUT_COMMAND;
    upperSlash.command       = 3;
    upperSlash.conditions[0] = MOVE_RECORD::CONDITION_POLICY | 4;
    s_moveTable.push_back(upperSlash);

    // Disabled for now, flip it to put it back on forward + Style
    constexpr bool stingerEnabled = false;
    auto stinger          = CrimsonMotionGraft::StyleRecord(ACTION_DANTE::DARKSLAYER_STINGER, 9, neutralChain);
    stinger.inputSource   = MOVE_RECORD::INPUT_COMMAND;
    stinger.command       = 2;
    stinger.conditions[0] = MOVE_RECORD::CONDITION_POLICY | 4;
    if constexpr (stingerEnabled) {
        s_moveTable.push_back(stinger);
    }

    auto combo1          = CrimsonMotionGraft::StyleRecord(ACTION_DANTE::DARKSLAYER_COMBO_PART_1, 0, neutralChain);
    combo1.conditions[0] = MOVE_RECORD::CONDITION_POLICY;
    combo1.conditions[4] = MOVE_RECORD::CONDITION_POLICY | MOVE_RECORD::CONDITION_OVERRIDE | 0xF;
    s_moveTable.push_back(combo1);

    auto combo2          = CrimsonMotionGraft::StyleRecord(ACTION_DANTE::DARKSLAYER_COMBO_PART_2, 1, chain);
    combo2.conditions[0] = MOVE_RECORD::CONDITION_POLICY;
    s_moveTable.push_back(combo2);

    auto combo3          = CrimsonMotionGraft::StyleRecord(ACTION_DANTE::DARKSLAYER_COMBO_PART_3, 9, chain);
    combo3.conditions[0] = MOVE_RECORD::CONDITION_POLICY;
    s_moveTable.push_back(combo3);

    auto rave1             = CrimsonMotionGraft::StyleRecord(ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_1, 0, neutralCond);
    rave1.triggerCondition = 7;
    rave1.airState         = MOVE_RECORD::AIR_AIR;
    rave1.conditions[0]    = MOVE_RECORD::CONDITION_POLICY | 4;
    s_moveTable.push_back(rave1);

    auto rave2             = CrimsonMotionGraft::StyleRecord(ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_2, 1, condition);
    rave2.triggerCondition = 7;
    rave2.airState         = MOVE_RECORD::AIR_AIR;
    rave2.conditions[0]    = MOVE_RECORD::CONDITION_POLICY;
    rave2.conditions[1]    = MOVE_RECORD::CONDITION_ACTION | ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_1;
    s_moveTable.push_back(rave2);

    // Swordmaster records get dropped, Style belongs to Yamato while the mode is on
    CrimsonMotionGraft::AppendMoveTable(s_moveTable, CrimsonReversedCalls::DanteMoveTable_1405905B0(),
        [](const MoveRecord& record) { return record.kind == MOVE_RECORD::KIND_STYLE && record.style == 0; });
}

bool IsOwnerAlive(const DarkslayerState& state) {
    if (!state.yamatoOwner) {
        return false;
    }
    auto& newActorData = GetNewActorData(state.ownerPlayerIndex, state.ownerCharacterIndex, state.ownerEntityIndex);
    if ((uintptr_t)newActorData.baseAddr == state.yamatoOwner) {
        return true;
    }
    return (uintptr_t)g_defaultNewActorData[state.ownerEntityIndex].baseAddr == state.yamatoOwner;
}

void DestroyYamato(DarkslayerState& state) {
    if (!state.yamato) {
        return;
    }
    auto weapon = reinterpret_cast<WeaponData*>(state.yamato);
    if (*reinterpret_cast<uintptr_t*>(weapon)) {
        // The destroy slot only frees resources, without the unlink the work manager keeps updating the
        // object and the next AssignMatrix_sub_140030D00 on its blade reads a null parent.
        CrimsonReversedCalls::UnlinkUIObject_sub_140326800(
            (uintptr_t)CrimsonReversedCalls::sCWorkManager(), (uintptr_t)weapon);
        CrimsonReversedCalls::WorkObject_Destroy(reinterpret_cast<byte8*>(weapon));
    }
    state.yamato      = nullptr;
    state.yamatoOwner = 0;
    state.yamatoState = DARKSLAYER_YAMATO_STATE::HIDDEN;
    state.currentMove = 0;
    state.quicksilverMatrix = false;
}

bool CreateYamato(PlayerActorData& actorData, DarkslayerState& state) {
    auto weapon = reinterpret_cast<WeaponData*>(CrimsonReversedCalls::CPlWpNewVergilSword_Create_sub_14022D960(
        (uintptr_t)&actorData, WEAPON::YAMATO_VERGIL));
    if (!weapon) {
        return false;
    }
    BuildAttachTable();
    state.yamato              = reinterpret_cast<byte8*>(weapon);
    state.yamatoOwner         = (uintptr_t)&actorData;
    state.ownerPlayerIndex    = actorData.newPlayerIndex;
    state.ownerCharacterIndex = actorData.newCharacterIndex;
    state.ownerEntityIndex    = actorData.newEntityIndex;
    return true;
}

// Vergil's Yamato bank on the unused Dante motion group. Actor setup only fills the groups the game
// knows, so it goes back in before anything plays a Yamato clip.
void EnsureMotionArchive(PlayerActorData& actorData) {
    if (vergil_pl021_00_3) {
        CrimsonAnimation::AssignArchive(
            reinterpret_cast<byte8*>(&actorData), MOTION_GROUP_DANTE::DARKSLAYER, vergil_pl021_00_3);
    }
}

// The instance is freed with the stage, so a stale pointer only happens after an actor teardown
bool ValidateYamato(PlayerActorData& actorData, DarkslayerState& state) {
    EnsureMotionArchive(actorData);
    if (!state.yamato) {
        return CreateYamato(actorData, state);
    }
    if (!IsOwnerAlive(state)) {
        // Gone with its actor, nothing left to unlink
        state.yamato      = nullptr;
        state.yamatoOwner = 0;
        state.yamatoState = DARKSLAYER_YAMATO_STATE::HIDDEN;
        state.currentMove = 0;
        return CreateYamato(actorData, state);
    }
    auto weapon = reinterpret_cast<WeaponData*>(state.yamato);
    if (weapon->actorBaseAddr != reinterpret_cast<byte8*>(&actorData)) {
        DestroyYamato(state);
        return CreateYamato(actorData, state);
    }
    return true;
}

CDrawEffectBlock* GetBladeEffectBlock(WeaponData& weapon) {
    return CrimsonCDraw::GetLiveEffectBlock(weapon.bladeCDraw);
}

// Not in the actor's weapon list, so CPlayer_SetVisibility_sub_1401FCA20 never gives it the quicksilver colour mode
void SyncQuicksilverMatrix(PlayerActorData& actorData, DarkslayerState& state) {
    const bool quicksilver = actorData.visibility == 2;
    if (!quicksilver && !state.quicksilverMatrix) {
        return;
    }
    auto& weapon = *reinterpret_cast<WeaponData*>(state.yamato);
    for (byte8* cdraw : { weapon.bladeCDraw, weapon.sheathCDraw }) {
        auto block = CrimsonCDraw::GetLiveEffectBlock(cdraw);
        if (!block) {
            continue;
        }
        CrimsonCDraw::SetQuicksilverMatrix(block, quicksilver);
    }
    state.quicksilverMatrix = quicksilver;
}

// The blade joints read their parent matrix through these anchors. A pose that never runs the motion block
// leaves the anchor null and joint evaluation faults, so a plain identity goes in its place.
void SeedAnchorMatrices(WeaponData& weapon) {
    for (auto anchor : { weapon.anchors[0], weapon.anchors[2] }) {
        if (!anchor) {
            continue;
        }
        if (!anchor->parentMatrix) {
            anchor->parentMatrix = CrimsonFX::IdentityMatrix();
        }
    }
}

// The clone the model overlay darkens, the Yamato isn't in the weapon list so the tint goes on here
bool IsDoppelgangerOverlayClone(PlayerActorData& actorData) {
    return activeConfig.Actor.enable && actorData.character == CHARACTER::DANTE &&
           activeCrimsonGameplay.Gameplay.Dante.advDoppelganger && actorData.newIsClone &&
           actorData.newEntityIndex == ENTITY::CLONE && actorData.newPlayerIndex < PLAYER_COUNT &&
           actorData.newCharacterIndex < CHARACTER_COUNT;
}

float GetFacingFrames(PlayerActorData& actorData, uint32 offset) {
    auto charSettings = actorData.actionData[5];
    if (!charSettings) {
        return 0.0f;
    }
    return *reinterpret_cast<float*>(charSettings + offset);
}

// The anchor the blade joints hang from, Yamato vtable+0x38 with part 1
float* GetYamatoSlashMatrix(DarkslayerState& state) {
    if (!state.yamato) {
        return nullptr;
    }
    auto anchor = reinterpret_cast<WeaponData*>(state.yamato)->anchors[1];
    return anchor ? anchor->matrix : nullptr;
}

// The sheath click pays out like Vergil's Combo 3, with Vergil's settings since Dante's don't have them
void AwardStyleFlash(PlayerActorData& actorData) {
    CrimsonYamato::AwardSheathStyle(actorData, File_staticFiles[pl021][11]);
}

constexpr uint32 kYamatoDamageCount = 8;
constexpr float kYamatoDamageScale  = 0.7f;
DamageData s_yamatoDamage[kYamatoDamageCount];

// Vergil's Yamato hits, knockback and all, at 70% damage.
byte8* GetDarkslayerDamage() {
    return CrimsonMotionGraft::CopyDamageTable(
        CHARACTER::VERGIL, kVergilYamatoGroup, s_yamatoDamage, kYamatoDamageCount, kYamatoDamageScale);
}

void StartClip(PlayerActorData& actorData, uint32 clip) {
    CrimsonMotionGraft::Apply(s_graft, actorData);
    CrimsonAnimation::PlayOptions options;
    options.cutFrames = 0;
    CrimsonAnimation::PlayMotion(reinterpret_cast<byte8*>(&actorData), MOTION_GROUP_DANTE::DARKSLAYER, clip, options);
    if (s_graft.collisionReady) {
        // PlayAnimation_sub_1401EFB90 just set Dante's group 27 damage, which has none of the Yamato attacks.
        if (auto damage = GetDarkslayerDamage()) {
            actorData.collisionData.damageTable = damage;
        }
    }
    // The DT body's second motion slot isn't mirrored yet, we haven't confirmed Vergil's offset for Dante's
    // actor and pointing it at the wrong place would write outside the actor.
}

// Vergil's moves call the weapon's vtable+0x70, which only writes this flag.
void SetBladeTip(DarkslayerState& state, bool value) {
    if (state.yamato) {
        reinterpret_cast<WeaponData*>(state.yamato)->hideYamatoTip = value;
    }
}

// weaponMotionState[6] carries the pose key of Vergil's clip; 1 and 2 report the blade near the sheath.
void UpdateSheathJoint(PlayerActorData& actorData, DarkslayerState& state) {
    auto key = actorData.weaponMotionState[6];
    if (key == 1) {
        state.sheathJointFlag = 1;
    }
    if (key == 2) {
        state.sheathJointFlag = 0;
    }
    SetBladeTip(state, state.sheathJointFlag != 1);
}

void PlayMoveEfkEffect(DarkslayerState& state, int slot, PlayerActorData& actorData) {
    auto matrix = CrimsonFX::GetActorEffectMatrix(actorData);
    if (!matrix || !CrimsonEfkPreload::darkslayer_MoveFx_Handle[slot]) {
        return;
    }
    CrimsonFX::StopEfkEffect(state.moveEfk);
    state.moveEfk = CrimsonEfk::PlayEffectAtMatrix(
        CrimsonEfkPreload::darkslayer_MoveFx_Handle[slot], (float*)matrix, &actorData);
}

void QueueMoveSfx(PlayerActorData& actorData, DarkslayerState& state, CrimsonSDL::DARKSLAYER_MOVE_SFX sfx, float delay) {
    state.pendingMoveSfx      = (int8)sfx;
    state.pendingMoveSfxMove  = actorData.action;
    state.pendingMoveSfxTimer = delay;
}

void UpdatePendingMoveSfx(PlayerActorData& actorData, DarkslayerState& state, float deltaTime) {
    if (state.pendingMoveSfx < 0) {
        return;
    }
    // Cancelled, hit or chained into something else before the slash came out.
    if (state.currentMove != state.pendingMoveSfxMove) {
        state.pendingMoveSfx = -1;
        return;
    }
    state.pendingMoveSfxTimer -= deltaTime;
    if (state.pendingMoveSfxTimer <= 0.0f) {
        CrimsonSDL::PlayDarkslayerMoveSfx((byte8*)&actorData, (CrimsonSDL::DARKSLAYER_MOVE_SFX)state.pendingMoveSfx);
        state.pendingMoveSfx = -1;
    }
}

void PlayFadeEfkEffect(DarkslayerState& state, WeaponData& weapon) {
    CrimsonFX::StopEfkEffect(state.fadeInEfk);
    if (!CrimsonEfkPreload::darkslayer_FadeIn_Handle) {
        return;
    }
    state.fadeInEfk = CrimsonEfk::PlayEffectAtMatrix(
        CrimsonEfkPreload::darkslayer_FadeIn_Handle, weapon.bladeWorldMatrix, weapon.actorBaseAddr);
}

void ShowYamato(PlayerActorData& actorData, DarkslayerState& state, bool fade) {
    state.styleFlashActive = false;
    if (state.yamatoState == DARKSLAYER_YAMATO_STATE::SHOWN ||
        state.yamatoState == DARKSLAYER_YAMATO_STATE::FADING_IN) {
        return;
    }
    state.yamatoState  = fade ? DARKSLAYER_YAMATO_STATE::FADING_IN : DARKSLAYER_YAMATO_STATE::SHOWN;
    state.fadeElapsed  = 0;
    state.fadeDuration = fade ? kFadeInSeconds : 0.0f;
    if (state.yamato && fade) {
        auto& weapon = *reinterpret_cast<WeaponData*>(state.yamato);
        PlayFadeEfkEffect(state, weapon);
        // The blade only gets a world matrix once the game has updated it, so seed the effect from the actor.
        auto matrix = CrimsonFX::GetActorEffectMatrix(actorData);
        if (matrix && state.fadeInEfk) {
            CrimsonEfk::SetMatrix(state.fadeInEfk, (float*)matrix);
        }
    }
}

void HideYamato(DarkslayerState& state) {
    if (state.yamatoState == DARKSLAYER_YAMATO_STATE::HIDDEN) {
        return;
    }
    state.yamatoState  = DARKSLAYER_YAMATO_STATE::HIDDEN;
    state.fadeElapsed  = 0;
    state.fadeDuration = 0;
    CrimsonFX::StopEfkEffect(state.fadeInEfk);
    CrimsonFX::StopEfkEffect(state.moveEfk);
    if (state.yamato) {
        CrimsonCDraw::ClearOverlay(GetBladeEffectBlock(*reinterpret_cast<WeaponData*>(state.yamato)));
    }
}

bool IsYamatoVisible(PlayerActorData& actorData) {
    auto& state = GetState(actorData);
    return state.yamatoState != DARKSLAYER_YAMATO_STATE::HIDDEN;
}

void UpdateFade(PlayerActorData& actorData, DarkslayerState& state, float deltaTime) {
    if (state.yamatoState != DARKSLAYER_YAMATO_STATE::FADING_IN) {
        return;
    }
    state.fadeElapsed += deltaTime;
    if (state.fadeElapsed >= state.fadeDuration) {
        state.yamatoState  = DARKSLAYER_YAMATO_STATE::SHOWN;
        state.fadeDuration = 0.0f;
        CrimsonFX::StopEfkEffect(state.fadeInEfk);
    }
}

// The lower body motion and the idle event decide, CrimsonAnimation drops its slot when the clip ends
bool IsStyleSwitchAnimationPlaying(PlayerActorData& actorData) {
    auto& motion = actorData.motionData[0];
    return motion.group == MOTION_GROUP_DANTE::TAUNTS && motion.index == kStyleSwitchClip &&
        actorData.eventData[0].event == ACTOR_EVENT::IDLE;
}

bool PlayStyleSwitchClip(PlayerActorData& actorData, float initialFrame, uint8 blendFrames) {
    if (!newStyleSwitching02_pl000_00_4) {
        Log("Darkslayer: the style switch bank is missing.");
        return false;
    }
    CrimsonAnimation::PlayOptions options;
    options.initialFrame = initialFrame;
    options.blendFrames  = blendFrames;
    options.returnToIdle = false;
    if (!CrimsonAnimation::Play(reinterpret_cast<byte8*>(&actorData), MOTION_GROUP_DANTE::TAUNTS, kStyleSwitchClip,
        newStyleSwitching02_pl000_00_4, options)) {
        Log("Darkslayer: the style switch animation didn't play.");
        return false;
    }
    // Without returnToIdle a leftover idle timer stays, and the idle handler plays idle over the clip
    actorData.motionTimer = 0.0f;
    return true;
}

void UpdateStyleFlash(PlayerActorData& actorData, DarkslayerState& state) {
    if (!state.styleFlashActive) {
        return;
    }
    // Moving, attacking or getting hit cuts the switch anim, and the sword goes with it.
    if (!IsStyleSwitchAnimationPlaying(actorData)) {
        state.styleFlashActive = false;
        bool moveLive = actorData.eventData[0].event == ACTOR_EVENT::ATTACK &&
            (IsDarkslayerAction(actorData.action) || state.engineMove);
        if (state.currentMove == 0 && !moveLive) {
            HideYamato(state);
        }
        return;
    }
    // The clip plays out once, so its tail is replayed to hold the pose until something else interrupts
    actorData.motionTimer = 0.0f;
    const float frame    = CrimsonAnimation::GetMotionFrame(reinterpret_cast<byte8*>(&actorData));
    const float duration = CrimsonAnimation::GetMotionDuration(reinterpret_cast<byte8*>(&actorData));
    if (duration > 0.0f && (!CrimsonAnimation::IsPlaying(reinterpret_cast<byte8*>(&actorData)) ||
        frame >= duration - 1.0f || frame < state.styleSwitchLastFrame)) {
        const float loopFrame = std::max(0.0f, duration - kStyleSwitchLoopFrames);
        PlayStyleSwitchClip(actorData, loopFrame, kStyleSwitchLoopBlend);
        state.styleSwitchLastFrame = loopFrame;
    }
    else {
        state.styleSwitchLastFrame = frame;
    }
    if (state.yamato && state.yamatoState == DARKSLAYER_YAMATO_STATE::HIDDEN &&
        CrimsonAnimation::GetMotionFrame(reinterpret_cast<byte8*>(&actorData)) >= kStyleSwitchYamatoFrame) {
        ShowYamato(actorData, state, true);
        // ShowYamato clears the flash, the sword stays out for the rest of the clip
        state.styleFlashActive = true;
    }
}

#pragma region Moves

// Ground combo. Same recipe as Vergil's, with the Yamato bank on our own motion group.
void ExecuteCombo(PlayerActorData& actorData, DarkslayerState& state, uint32 clip, uint32 facingOffset) {
    auto& recoverState = actorData.recoverState[0];
    switch (recoverState) {
    case 0: {
        CrimsonReversedCalls::CPlAddPermissions_sub_1401E0B60((uintptr_t)&actorData, PERMISSION::UPDATE);
        CrimsonReversedCalls::CPlSetFacing_sub_1401FAD70(
            (uintptr_t)&actorData, kFacingTurnSpeed, GetFacingFrames(actorData, facingOffset), 0, 0);
        StartClip(actorData, clip);
        state.bladePose       = YAMATO_POSE::SHEATHED;
        state.sheathJointFlag = 0;
        state.currentMove     = actorData.action;
        recoverState++;
        break;
    }
    case 1: {
        CrimsonReversedCalls::CPlUpdateFacing_sub_1401FA450((uintptr_t)&actorData);
        if (CrimsonReversedCalls::CPlUpdateMotion_sub_1401EF8E0((uintptr_t)&actorData) == 4) {
            CrimsonReversedCalls::CPlReturnToNeutral_sub_1401E0030((uintptr_t)&actorData, 5);
        } else {
            CrimsonReversedCalls::CPlSetMoveFromRootMotion_sub_1401FC4F0(
                (uintptr_t)&actorData, actorData.rotation, 1.0f);
        }
        break;
    }
    }
}

void ExecuteCombo3(PlayerActorData& actorData, DarkslayerState& state) {
    auto& recoverState = actorData.recoverState[0];
    switch (recoverState) {
    case 0: {
        CrimsonReversedCalls::CPlAddPermissions_sub_1401E0B60((uintptr_t)&actorData, PERMISSION::UPDATE);
        CrimsonReversedCalls::CPlSetFacing_sub_1401FAD70(
            (uintptr_t)&actorData, kFacingTurnSpeed, GetFacingFrames(actorData, 0x08), 0, 0);
        StartClip(actorData, Clip::COMBO_3);
        QueueMoveSfx(actorData, state, CrimsonSDL::DARKSLAYER_MOVE_SFX::COMBO_3_RAVE_1, kGroundSlashSfxDelay);
        CrimsonFX::PlayVanillaEffect(EffectId::COMBO_3, CrimsonFX::GetModelPhysicsMatrix(actorData), actorData);
        PlayMoveEfkEffect(state, CrimsonEfkPreload::DARKSLAYER_MOVE_FX::COMBO3, actorData);
        state.bladePose       = YAMATO_POSE::SHEATHED;
        state.sheathJointFlag = 0;
        state.currentMove     = actorData.action;
        recoverState++;
        break;
    }
    case 1: {
        CrimsonReversedCalls::CPlUpdateFacing_sub_1401FA450((uintptr_t)&actorData);
        if (CrimsonReversedCalls::CPlUpdateMotion_sub_1401EF8E0((uintptr_t)&actorData) == 4) {
            StartClip(actorData, Clip::COMBO_TAIL);
            SetBladeTip(state, true);
            state.bladePose = YAMATO_POSE::SLASH_TAIL;
            CrimsonFX::PlayVanillaEffect(EffectId::SLASH, GetYamatoSlashMatrix(state), actorData);
            state.styleFlashAwarded = false;
            recoverState++;
        } else {
            if (actorData.weaponMotionState[6] == 5) {
                state.bladePose = YAMATO_POSE::COMBO_3;
            }
            UpdateSheathJoint(actorData, state);
            CrimsonReversedCalls::CPlSetMoveFromRootMotion_sub_1401FC4F0(
                (uintptr_t)&actorData, actorData.rotation, 1.0f);
        }
        break;
    }
    case 2: {
        if (CrimsonReversedCalls::CPlUpdateMotion_sub_1401EF8E0((uintptr_t)&actorData) == 4) {
            CrimsonReversedCalls::CPlReturnToNeutral_sub_1401E0030((uintptr_t)&actorData, 5);
        } else {
            if (actorData.weaponMotionState[6] == 2 && !state.styleFlashAwarded) {
                state.styleFlashAwarded = true;
                AwardStyleFlash(actorData);
            }
            if (actorData.weaponMotionState[6] == 1) {
                state.bladePose = YAMATO_POSE::SHEATHED;
            }
            CrimsonReversedCalls::CPlSetMoveFromRootMotion_sub_1401FC4F0(
                (uintptr_t)&actorData, actorData.rotation, 1.0f);
        }
        break;
    }
    }
}

// Air rave. Vergil's recipe, except the horizontal inertia is dropped instead of carried over.
void ExecuteRave(PlayerActorData& actorData, DarkslayerState& state, uint32 clip) {
    auto& recoverState = actorData.recoverState[0];
    switch (recoverState) {
    case 0: {
        CrimsonReversedCalls::CPlSetFacing_sub_1401FAD70(
            (uintptr_t)&actorData, kFacingTurnSpeed, GetFacingFrames(actorData, 0x40), 0, 0);
        StartClip(actorData, clip);
        QueueMoveSfx(actorData, state, clip == Clip::RAVE_1
            ? CrimsonSDL::DARKSLAYER_MOVE_SFX::COMBO_3_RAVE_1 : CrimsonSDL::DARKSLAYER_MOVE_SFX::UPPER_SLASH_RAVE_2,
            kRaveSfxDelay);
        actorData.inertiaRotation2 = actorData.inertiaRotation;
        CrimsonReversedCalls::ApplyNewXInertiaCPl_sub_1401FD050((uintptr_t)&actorData, 0.0f, 0.0f);
        CrimsonReversedCalls::ApplyNewYInertiaCPl_sub_1401FD110(
            (uintptr_t)&actorData, 1, kRaveYInertia, kRaveYInertiaAccel);
        CrimsonReversedCalls::CPlClearMoveVelocity_sub_1401FA9E0((uintptr_t)&actorData);
        if (clip == Clip::RAVE_1) {
            SetBladeTip(state, true);
        }
        CrimsonFX::PlayVanillaEffect(clip == Clip::RAVE_1 ? EffectId::RAVE_1 : EffectId::RAVE_2,
            CrimsonFX::StartYawEffectMatrix(actorData), actorData);
        PlayMoveEfkEffect(state, clip == Clip::RAVE_1 ? CrimsonEfkPreload::DARKSLAYER_MOVE_FX::RAVE1
                                                     : CrimsonEfkPreload::DARKSLAYER_MOVE_FX::RAVE2,
            actorData);
        state.bladePose       = YAMATO_POSE::SHEATHED;
        state.sheathJointFlag = 0;
        state.currentMove     = actorData.action;
        recoverState++;
        break;
    }
    case 1: {
        CrimsonFX::UpdateYawEffectMatrix(actorData);
        CrimsonReversedCalls::CPlUpdateFacing_sub_1401FA450((uintptr_t)&actorData);
        if (actorData.verticalPull < 0.0f &&
            CrimsonReversedCalls::IsCPlGrounded_sub_1401E8470((uintptr_t)&actorData, actorData.verticalPull)) {
            CrimsonReversedCalls::LandCPlayer_sub_1401E04A0((uintptr_t)&actorData);
        } else if (CrimsonReversedCalls::CPlUpdateMotion_sub_1401EF8E0((uintptr_t)&actorData) == 4) {
            CrimsonReversedCalls::CPlFallTransition_sub_1401DFDA0(
                (uintptr_t)&actorData, 8, 5, actorData.verticalPull, kRaveFallBlend, 0);
        } else {
            auto key = actorData.weaponMotionState[6];
            if (clip == Clip::RAVE_1 && key == 2) {
                state.bladePose = YAMATO_POSE::HAND;
            }
            if (clip == Clip::RAVE_2) {
                if (key == 7) {
                    state.bladePose       = YAMATO_POSE::RAVE_2;
                    state.sheathJointFlag = 1;
                }
                if (key == 2) {
                    state.sheathJointFlag = 0;
                }
                SetBladeTip(state, state.sheathJointFlag != 1);
            }
            if (key == 3) {
                state.bladePose = YAMATO_POSE::SHEATHED;
            }
            if (key == 4) {
                actorData.verticalPullMultiplier = kRaveVerticalStop;
            }
            CrimsonReversedCalls::TriggerCPlayerGravity_sub_1401FB300(
                (uintptr_t)&actorData, actorData.inertiaRotation2, 1.0f);
            // Stricter than Vergil's "only above 10", any horizontal speed is dropped for the whole rave
            actorData.horizontalPull           = 0.0f;
            actorData.horizontalPullMultiplier = 0.0f;
        }
        break;
    }
    }
}

// Upper slash without the self-launch, only the enemy leaves the ground
void ExecuteUpperSlash(PlayerActorData& actorData, DarkslayerState& state) {
    auto& recoverState = actorData.recoverState[0];
    switch (recoverState) {
    case 0: {
        CrimsonReversedCalls::CPlAddPermissions_sub_1401E0B60((uintptr_t)&actorData, PERMISSION::UPDATE);
        CrimsonReversedCalls::CPlSetFacing_sub_1401FAD70(
            (uintptr_t)&actorData, kFacingTurnSpeed, GetFacingFrames(actorData, 0x34), 0, 0);
        StartClip(actorData, Clip::UPPER_SLASH);
        QueueMoveSfx(actorData, state, CrimsonSDL::DARKSLAYER_MOVE_SFX::UPPER_SLASH_RAVE_2, kGroundSlashSfxDelay);
        CrimsonFX::PlayVanillaEffect(EffectId::UPPER_SLASH, CrimsonFX::GetModelPhysicsMatrix(actorData), actorData);
        PlayMoveEfkEffect(state, CrimsonEfkPreload::DARKSLAYER_MOVE_FX::UPPER_SLASH, actorData);
        state.bladePose       = YAMATO_POSE::SHEATHED;
        state.sheathJointFlag = 0;
        state.currentMove     = actorData.action;
        recoverState++;
        break;
    }
    case 1: {
        CrimsonReversedCalls::CPlUpdateFacing_sub_1401FA450((uintptr_t)&actorData);
        if (CrimsonReversedCalls::CPlUpdateMotion_sub_1401EF8E0((uintptr_t)&actorData) == 4) {
            StartClip(actorData, Clip::COMBO_TAIL);
            state.bladePose = YAMATO_POSE::SLASH_TAIL;
            CrimsonFX::PlayVanillaEffect(EffectId::SLASH, GetYamatoSlashMatrix(state), actorData);
            state.styleFlashAwarded = false;
            recoverState++;
        } else {
            if (actorData.weaponMotionState[6] == 0xB) {
                state.bladePose = YAMATO_POSE::UPPER_SLASH;
            }
            UpdateSheathJoint(actorData, state);
            CrimsonReversedCalls::CPlSetMoveFromRootMotion_sub_1401FC4F0(
                (uintptr_t)&actorData, actorData.rotation, 1.0f);
        }
        break;
    }
    case 2: {
        if (CrimsonReversedCalls::CPlUpdateMotion_sub_1401EF8E0((uintptr_t)&actorData) == 4) {
            CrimsonReversedCalls::CPlReturnToNeutral_sub_1401E0030((uintptr_t)&actorData, 5);
        } else {
            // Same place Vergil's Combo 3 awards, lines up with the tail clip's sheath click
            if (actorData.weaponMotionState[6] == 2 && !state.styleFlashAwarded) {
                state.styleFlashAwarded = true;
                AwardStyleFlash(actorData);
            }
            if (actorData.weaponMotionState[6] == 1) {
                state.bladePose = YAMATO_POSE::SHEATHED;
            }
            CrimsonReversedCalls::CPlSetMoveFromRootMotion_sub_1401FC4F0(
                (uintptr_t)&actorData, actorData.rotation, 1.0f);
        }
        break;
    }
    }
}

#pragma endregion

} // namespace

bool IsEnabled() {
    return activeConfig.Actor.enable && g_VergilUnlocked &&
        activeCrimsonGameplay.Gameplay.General.extramoves &&
        ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::DARKSLAYER_STYLE];
}

DarkslayerState& GetState(PlayerActorData& actorData) {
    auto& playerData = crimsonPlayer[actorData.newPlayerIndex];
    return actorData.newEntityIndex == ENTITY::MAIN ? playerData.darkslayer : playerData.darkslayerClone;
}

bool IsActive(PlayerActorData& actorData) {
    if (!IsEnabled() || actorData.character != CHARACTER::DANTE) {
        return false;
    }
    if (actorData.newPlayerIndex >= PLAYER_COUNT) {
        return false;
    }
    return GetState(actorData).active;
}

bool IsDarkslayerAction(uint8 action) {
    return action >= ACTION_DANTE::DARKSLAYER_COMBO_PART_1 && action <= ACTION_DANTE::DARKSLAYER_HELM_BREAKER;
}

int GetDisplayStyle(PlayerActorData& actorData) {
    return IsActive(actorData) ? STYLE_DISPLAY::DANTE_DARKSLAYER : static_cast<int>(actorData.style);
}

void PlayStyleSwitchAnimation(PlayerActorData& actorData) {
    PlayStyleSwitchClip(actorData, -1.0f, 2);
}

void Enter(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsEnabled() || actorData.character != CHARACTER::DANTE || actorData.newPlayerIndex >= PLAYER_COUNT) {
        return;
    }
    auto& state = GetState(actorData);
    // StyleSwitch only plays the switch anim from idle
    const bool wasIdle = actorData.eventData[0].event == ACTOR_EVENT::IDLE;
    if (!StyleSwitch(actorBaseAddr, STYLE::SWORDMASTER, true)) {
        return;
    }
    state.active     = true;
    state.engineMove = false;
    state.styleFlashActive = false;

    if (!wasIdle || !IsStyleSwitchAnimationPlaying(actorData)) {
        return;
    }
    if (!ValidateYamato(actorData, state)) {
        Log("Darkslayer: couldn't create the Yamato for the style switch.");
        return;
    }
    // The sword stays sheathed until the clip reaches the draw
    HideYamato(state);
    state.styleSwitchLastFrame = 0;
    state.styleFlashActive = true;
}

void Exit(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (actorData.newPlayerIndex >= PLAYER_COUNT) {
        return;
    }
    auto& state    = GetState(actorData);
    state.active   = false;
    state.styleFlashActive = false;
    if (state.currentMove == 0) {
        HideYamato(state);
    }
}

void Restore(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsEnabled() || actorData.character != CHARACTER::DANTE || actorData.newPlayerIndex >= PLAYER_COUNT) {
        return;
    }
    auto& state      = GetState(actorData);
    state.active     = true;
    state.engineMove = false;
    state.styleFlashActive = false;
}

void Update(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (actorData.character != CHARACTER::DANTE || actorData.newPlayerIndex >= PLAYER_COUNT) {
        return;
    }
    auto& state      = GetState(actorData);
    const float deltaTime = CrimsonClock::DeltaTime() * (crimsonPlayer[actorData.newPlayerIndex].speed / g_FrameRateTimeMultiplier);

    if (!state.yamato && !IsActive(actorData)) {
        return;
    }
    if (state.yamato && !ValidateYamato(actorData, state)) {
        return;
    }

    UpdateFade(actorData, state, deltaTime);
    UpdateStyleFlash(actorData, state);
    if (state.yamato) {
        SyncQuicksilverMatrix(actorData, state);
    }

    if (!IsActive(actorData)) {
        state.styleFlashActive = false;
        // A move started in Darkslayer keeps the sword until it ends, the tracking below hides it then.
        if (state.currentMove == 0) {
            if (state.yamatoState != DARKSLAYER_YAMATO_STATE::HIDDEN) {
                HideYamato(state);
            }
            CrimsonFX::StopEfkEffect(state.moveEfk);
            state.engineMove = false;
            state.pendingMoveSfx = -1;
            return;
        }
    }

    if (state.engineMove) {
        bool stingerRunning = actorData.action == ACTION_DANTE::REBELLION_STINGER_LEVEL_1 ||
            actorData.action == ACTION_DANTE::REBELLION_STINGER_LEVEL_2 ||
            actorData.action == ACTION_DANTE::REBELLION_STINGER_LEAP;
        if (stingerRunning) {
            state.currentMove = actorData.action;
        } else {
            state.engineMove  = false;
            state.currentMove = 0;
            if (!state.styleFlashActive) {
                HideYamato(state);
            }
        }
    } else if (IsDarkslayerAction(actorData.action) && actorData.eventData[0].event == ACTOR_EVENT::ATTACK) {
        state.currentMove = actorData.action;
    } else if (state.currentMove != 0) {
        // action keeps the last move after returning to neutral, so the event is what says the move is over
        // Finished, cancelled, hit, jumped out of, put the sword away whatever ended it.
        state.currentMove = 0;
        if (!state.styleFlashActive) {
            HideYamato(state);
        }
    }

    UpdatePendingMoveSfx(actorData, state, deltaTime);

    // A regular attack takes the hand back.
    if (state.yamatoState != DARKSLAYER_YAMATO_STATE::HIDDEN && !state.engineMove &&
        !IsDarkslayerAction(actorData.action) && actorData.eventData[0].event == ACTOR_EVENT::ATTACK) {
        state.styleFlashActive = false;
        HideYamato(state);
    }
}

void UpdateMoveTable(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (actorData.character != CHARACTER::DANTE) {
        return;
    }
    BuildMoveTable();
    const bool active = IsActive(actorData);
    CrimsonMotionGraft::SetMoveTable(
        actorData, s_moveTable.data(), CrimsonReversedCalls::DanteMoveTable_1405905B0(), active);
    if (active) {
        for (uint8 action = ACTION_DANTE::DARKSLAYER_COMBO_PART_1; action <= ACTION_DANTE::DARKSLAYER_HELM_BREAKER; action++) {
            actorData.activeExpertise[action >> 5] |= 1u << (action & 0x1F);
        }
    }
}

bool Dispatch(byte8* actorBaseAddr, int64 movePart) {
    if (!actorBaseAddr) {
        return false;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsDarkslayerAction(actorData.action)) {
        return false;
    }
    auto& state = GetState(actorData);
    if (actorData.action == ACTION_DANTE::DARKSLAYER_STINGER) {
        // The engine's Stinger keeps its dash, hitbox and cancels; only the action it runs changes.
        actorData.action  = ACTION_DANTE::REBELLION_STINGER_LEVEL_1;
        state.engineMove  = true;
        state.currentMove = actorData.action;
        CrimsonSDL::PlayDarkslayerMoveSfx(actorBaseAddr, CrimsonSDL::DARKSLAYER_MOVE_SFX::STINGER);
        if (ValidateYamato(actorData, state)) {
            ShowYamato(actorData, state, state.yamatoState == DARKSLAYER_YAMATO_STATE::HIDDEN);
        }
        return false;
    }
    // Answer every part ourselves, the game's switch has no case for these and would return to neutral
    if (movePart != 1) {
        return true;
    }
    if (actorData.recoverState[0] == 0 && ValidateYamato(actorData, state)) {
        ShowYamato(actorData, state, state.yamatoState == DARKSLAYER_YAMATO_STATE::HIDDEN);
    }
    switch (actorData.action) {
    case ACTION_DANTE::DARKSLAYER_COMBO_PART_1:
        ExecuteCombo(actorData, state, Clip::COMBO_1, 0x00);
        break;
    case ACTION_DANTE::DARKSLAYER_COMBO_PART_2:
        ExecuteCombo(actorData, state, Clip::COMBO_2, 0x04);
        break;
    case ACTION_DANTE::DARKSLAYER_COMBO_PART_3:
        ExecuteCombo3(actorData, state);
        break;
    case ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_1:
        ExecuteRave(actorData, state, Clip::RAVE_1);
        break;
    case ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_2:
        ExecuteRave(actorData, state, Clip::RAVE_2);
        break;
    case ACTION_DANTE::DARKSLAYER_UPPER_SLASH:
        ExecuteUpperSlash(actorData, state);
        break;
    default:
        CrimsonReversedCalls::CPlReturnToNeutral_sub_1401E0030((uintptr_t)&actorData, 5);
        break;
    }
    state.currentMove = actorData.action;
    return true;
}

bool GetVergilEffectAction(PlayerActorData& actorData, uint8& vergilAction) {
    if (actorData.character != CHARACTER::DANTE || !IsDarkslayerAction(actorData.action) ||
        actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {
        return false;
    }
    switch (actorData.action) {
    case ACTION_DANTE::DARKSLAYER_COMBO_PART_1: vergilAction = 1; return true;
    case ACTION_DANTE::DARKSLAYER_COMBO_PART_2: vergilAction = 2; return true;
    case ACTION_DANTE::DARKSLAYER_COMBO_PART_3: vergilAction = 3; return true;
    case ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_1: vergilAction = 0xB; return true;
    case ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_2: vergilAction = 0xC; return true;
    case ACTION_DANTE::DARKSLAYER_UPPER_SLASH: vergilAction = 7; return true;
    }
    return false;
}

void OnActorsCleared() {
    for (int playerIndex = 0; playerIndex < PLAYER_COUNT; playerIndex++) {
        // active survives the rebuild so the style carries into the next room, like the base style does.
        for (auto* state : { &crimsonPlayer[playerIndex].darkslayer, &crimsonPlayer[playerIndex].darkslayerClone }) {
            state->yamato      = nullptr;
            state->yamatoOwner = 0;
            state->yamatoState = DARKSLAYER_YAMATO_STATE::HIDDEN;
            state->currentMove = 0;
            state->engineMove  = false;
            state->styleFlashActive = false;
            state->styleSwitchLastFrame = 0;
            state->quicksilverMatrix = false;
            state->fadeInEfk   = 0;
            state->moveEfk     = 0;
        }
    }
}

bool IsYamatoWeapon(uintptr_t weaponAddr) {
    return FindStateByWeapon(weaponAddr) != nullptr;
}

// Asked from the weapon's own update, which runs every frame even when Update is skipped (weapon switch
// lock, DT toggle), so the live move state decides here and not the cached one.
bool ShouldDrawYamato(uintptr_t weaponAddr) {
    auto* state = FindStateByWeapon(weaponAddr);
    if (!state || state->yamatoState == DARKSLAYER_YAMATO_STATE::HIDDEN) {
        return false;
    }
    auto* weapon = reinterpret_cast<WeaponData*>(weaponAddr);
    if (!weapon->actorBaseAddr) {
        return false;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(weapon->actorBaseAddr);
    bool attacking  = actorData.eventData[0].event == ACTOR_EVENT::ATTACK;
    bool moveLive   = attacking && (IsDarkslayerAction(actorData.action) || state->engineMove);
    // Not in the actor's weapon list, so hiding a switched-out character doesn't hide it.
    bool switchedOut = activeConfig.Actor.enable && actorData.newPlayerIndex < PLAYER_COUNT &&
        actorData.newCharacterIndex != GetPlayerData(actorData.newPlayerIndex).activeCharacterIndex;
    bool styleFlash = state->styleFlashActive && IsStyleSwitchAnimationPlaying(actorData);
    if (!switchedOut && (moveLive || styleFlash)) {
        return true;
    }
    state->currentMove = 0;
    state->engineMove  = false;
    state->styleFlashActive = false;
    HideYamato(*state);
    return false;
}

bool IsYamatoShown(PlayerActorData& actorData) {
    if (actorData.character != CHARACTER::DANTE || actorData.newPlayerIndex >= PLAYER_COUNT) {
        return false;
    }
    return IsYamatoVisible(actorData);
}

bool IsYamatoMoveRunning(PlayerActorData& actorData) {
    if (actorData.character != CHARACTER::DANTE || actorData.newPlayerIndex >= PLAYER_COUNT) {
        return false;
    }
    return GetState(actorData).currentMove != 0;
}

bool MutesOriginalMoveSfx(PlayerActorData& actorData) {
    if (actorData.character != CHARACTER::DANTE || actorData.newPlayerIndex >= PLAYER_COUNT) {
        return false;
    }
    auto& state = GetState(actorData);
    if (state.engineMove) {
        return state.currentMove != 0;
    }
    // StartClip can fire the clip's frame 0 events before currentMove catches up with a chained move
    uint32 move = state.currentMove;
    if (IsDarkslayerAction(actorData.action) && actorData.eventData[0].event == ACTOR_EVENT::ATTACK) {
        move = actorData.action;
    }
    switch (move) {
    case ACTION_DANTE::DARKSLAYER_COMBO_PART_3:
    case ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_1:
    case ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_2:
    case ACTION_DANTE::DARKSLAYER_UPPER_SLASH:
        return true;
    }
    return false;
}

bool GetWeaponModelOverride(uintptr_t weaponAddr, bool& swap, bool& visible) {
    auto* weapon = reinterpret_cast<WeaponData*>(weaponAddr);
    if (!weapon || !weapon->actorBaseAddr) {
        return false;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(weapon->actorBaseAddr);
    if (actorData.character != CHARACTER::DANTE || !IsYamatoVisible(actorData)) {
        return false;
    }
    if (weapon->weapon >= MELEE_WEAPON_COUNT_DANTE) {
        return false;
    }
    auto* weaponSlots = activeConfig.Actor.enable ? actorData.newWeapons : actorData.weapons;
    auto meleeIndex   = actorData.meleeWeaponIndex;
    if (meleeIndex >= MELEE_WEAPON_COUNT_DANTE) {
        return false;
    }
    // Yamato owns the hand, so the melee weapon goes to the back and stays drawn there.
    swap    = true;
    visible = weaponSlots[meleeIndex] == weapon->weapon;
    return true;
}

void RefreshNevanPoseOnUnstow(uintptr_t weaponAddr) {
    auto* weapon = reinterpret_cast<WeaponData*>(weaponAddr);
    if (!weapon || weapon->weapon != WEAPON::NEVAN || weapon->attachState != 1 || !weapon->actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(weapon->actorBaseAddr);
    uint8 key = actorData.weaponMotionState[3];
    // Native caches the raw actor key even while Nevan was stowed, so it would skip the unstow pose replay.
    if (key != 1 && weapon->lastActorAttachState == key) {
        weapon->lastActorAttachState = weapon->attachState;
    }
}

void PrepareYamatoUpdate(byte8* weaponAddr) {
    if (!weaponAddr) {
        return;
    }
    auto& weapon = *reinterpret_cast<WeaponData*>(weaponAddr);
    auto* state  = FindStateByWeapon((uintptr_t)weaponAddr);
    if (!state || !weapon.actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(weapon.actorBaseAddr);
    BuildAttachTable();

    state->savedWeaponMotionState[0] = actorData.weaponMotionState[6];
    state->savedWeaponMotionState[1] = actorData.weaponMotionState[7];
    state->savedWeaponMotionState[2] = actorData.weaponMotionState[8];
    state->savedWeaponMotionState[3] = actorData.lastWeaponMotionState7;
    state->savedWeaponMotionState[4] = actorData.lastWeaponMotionState8;
    state->savedActiveMeleeWeaponIndex = actorData.activeMeleeWeaponIndex;
    state->savedActiveModelIndex = actorData.activeModelIndex;

    // Like Vergil, the blade stays sheathed until the clip's own key draws it, the style switch never draws it
    uint8 pose = YAMATO_POSE::SHEATHED;
    if (state->currentMove != 0 && IsDarkslayerAction(actorData.action)) {
        pose = state->bladePose;
    } else {
        actorData.weaponMotionState[6] = 0; // blade tip joint shown
    }
    actorData.weaponMotionState[7] = pose;
    actorData.weaponMotionState[8] = pose;
    // The update compares the pose against these two, reporting it as already applied is what makes it
    // run the motion block update and seed the blade joints' root matrix every frame.
    actorData.lastWeaponMotionState7 = pose;
    actorData.lastWeaponMotionState8 = pose;
    // The update skips the attach work while Beowulf (melee index 1) is active, and for Dante that guard
    // would also block Cerberus, so it gets answered here for the length of the call.
    actorData.activeMeleeWeaponIndex = 0;
    // The update reads the DT model index to hide the sheath (Vergil's DT body has none), to pick the sheathless
    // DT poses, and it skips index 2 entirely (Vergil's Beowulf form, Dante's Cerberus form). Bones are fetched
    // later in ApplyAttach_sub_14022DC60, so the attach still follows Dante's DT body.
    actorData.activeModelIndex = 0;
    weapon.attachTable               = s_attachTable;
}

void FinishYamatoUpdate(byte8* weaponAddr) {
    if (!weaponAddr) {
        return;
    }
    auto& weapon = *reinterpret_cast<WeaponData*>(weaponAddr);
    auto* state  = FindStateByWeapon((uintptr_t)weaponAddr);
    if (!state || !weapon.actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(weapon.actorBaseAddr);

    actorData.weaponMotionState[6]   = state->savedWeaponMotionState[0];
    actorData.weaponMotionState[7]   = state->savedWeaponMotionState[1];
    actorData.weaponMotionState[8]   = state->savedWeaponMotionState[2];
    actorData.lastWeaponMotionState7 = state->savedWeaponMotionState[3];
    actorData.lastWeaponMotionState8 = state->savedWeaponMotionState[4];
    actorData.activeMeleeWeaponIndex = state->savedActiveMeleeWeaponIndex;
    actorData.activeModelIndex       = state->savedActiveModelIndex;
    // The first update installs the game's own table, so ours goes back after every call.
    weapon.attachTable = s_attachTable;

    SeedAnchorMatrices(weapon);

    float blend = 0.0f;
    if (state->yamatoState == DARKSLAYER_YAMATO_STATE::FADING_IN) {
        blend = 1.0f - (state->fadeDuration > 0.0f ? state->fadeElapsed / state->fadeDuration : 1.0f);
    }
    blend = std::clamp(blend, 0.0f, 1.0f);

    auto* block = GetBladeEffectBlock(weapon);
    if (state->yamatoState != DARKSLAYER_YAMATO_STATE::HIDDEN && IsDoppelgangerOverlayClone(actorData)) {
        // The alpha is lerped like the colours, so scaling it fades the blade in already holding the tint.
        uint32 rgba  = *reinterpret_cast<uint32*>(activeCrimsonConfig.Color.Doppelganger.clone);
        uint32 alpha = static_cast<uint32>(((rgba >> 24) & 0xFF) * (1.0f - blend));
        CrimsonCDraw::ApplyOverlay(block, (rgba & 0x00FFFFFF) | (alpha << 24), 1.0f);
    } else if (blend > 0.0f) {
        CrimsonCDraw::ApplyOverlay(block, kFadeOverlayRgba, blend);
    } else if (block && !CrimsonCDraw::HasOverlayColor(*block, kFadeOverlayRgba)) {
        // Drops the old clone colour when the actor stops being an eligible clone.
        CrimsonCDraw::ClearOverlay(block);
    }

    if (state->fadeInEfk) {
        CrimsonEfk::SetMatrix(state->fadeInEfk, weapon.bladeWorldMatrix);
    }
}

} // namespace CrimsonDarkslayer
