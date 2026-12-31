#pragma once

#include "Core/DataTypes.hpp"
#include "Vars.hpp"

// The new Dante Darkslayer Style is not put under actorData.style, we still use STYLE::SWORDMASTER as the base.
// All Darkslayer-specific logic is handled separately from the base style system in this namespace.
// We basically recreate the moves entirely for Dante grafting Vergil moves into his Actor 
// (considering effects, animations, collisions).
namespace CrimsonDarkslayer {

// Aerial Cleave tuning, opened from the debug menu. Frames are our clip's, windup included.
struct DarkslayerAerialCleaveStage {
    int pose;               // weaponMotionState[7]
    int seekFrame;          // weapon clip frame to start the pose at, -1 lets the game start it
    bool hideTip;
    bool overrideRoot;      // write position/rotation into the blade root
    float position[3];
    float rotationDegrees[3];
};

struct DarkslayerAerialCleaveSphere {
    int mode;        // 0 on the blade, 1 blade point forced in front, 2 forced behind, 3 fixed root offset
    float fraction;  // along the blade reach
    float offset[3]; // root offset for mode 3, added on top for the blade modes
    float radius;
};

struct DarkslayerAerialCleaveDebug {
    // Our clip has a windup in front of Helm Breaker's, the game's own chunks get pushed back by windupFrames
    int windupFrames = 10;
    float windupSpeed = 0.7f;           // clip speed during the windup
    float windupPull = 1.5f;            // verticalPull when the windup starts, up is positive
    float windupPullMultiplier = -0.1f; // verticalPullMultiplier during the windup, pull is clamped at 0 so he hovers instead of dropping
    float drawFrame = 14.0f;       // before this the Yamato stays SHEATHED with tip hidden
    float sheathPoseFrame = 50.0f;
    float sheathedFrame = 126.5f;
    DarkslayerAerialCleaveStage stages[3] = {
        { YAMATO_POSE::UPPER_SLASH, -1, false, false, {0,0,0}, {0,0,0} },
        { 0x0A,                      155, false, true, {0,0,0}, {18.5f, 180.0f, 173.0f} },
        { YAMATO_POSE::SHEATHED,    -1, true,  false, {0,0,0}, {0,0,0} },
    };
    // Stage 1 blends the blade root between two keys, start at sheathPoseFrame, end at sheathKeyEndFrame
    bool sheathKeys = true;
    bool sheathKeysSmooth = true;
    float sheathKeyEndFrame = 126.0f;
    float keyPosition[2][3] = {};
    float keyRotationDegrees[2][3] = { {18.5f, 180.0f, 173.0f}, {18.5f, 180.0f, 173.0f} };
    bool playVanillaFx = true;
    bool playEfkFx = true;
    float fxPosition[3] = {0,0,0}; // sound and slash offset from Dante's landing position
    float fxRotationDegrees[3] = {0,0,0};
    float fxAdvanceFrames = 21.0f; // skips the slash effect's lead-in once it spawns
    float sheathFxFrame = 113.5f;    // 0x89 on GetYamatoSlashMatrix, <0 off
    float sheathSoundFrame = 112.5f; // Yamato type 11 index 2 click, <0 off
    // The dive spheres sit along the Yamato blade (its slash matrix), out to bladeLength * bladeReach,
    // and get written as root offsets every frame. diveOffsets is the fallback for the blade modes
    // while there's no blade.
    int bladeAxis = 2;          // 0/1/2 = X/Y/Z row of the slash matrix
    bool bladeAxisFlip = true;
    float bladeLength = 43.0f;
    float bladeReach = 1.17f;
    float diveOffsets[3][3] = { {0, 40, 85}, {0, -10, 75}, {0, -60, 65} };
    DarkslayerAerialCleaveSphere diveSpheres[3] = {
        { 1, 1.0f, {0,0,0}, 60.0f },
        { 2, 1.0f, {0,0,0}, 60.0f },
        { 3, 0.0f, {0,80,0}, 70.0f },
    };
    // When on, we spawn/expire the dive ourselves between these clip frames instead of the clip's own chunks
    bool diveTiming = false;
    float diveStartFrame = 23.0f;
    float diveEndFrame = 28.0f;
    float impactOffset[3] = {0, 0, 100};
    float impactRadius = 125.0f;
    // Damage, Helm Breaker table entries 9 (dive) and 10 (landing)
    float damageScale = 0.8f;
    int impactKnockbackAnimation = 3;
    float impactAngle = 90.0f;
    float impactKnockbackUnk3 = 200.0f;
    float impactKnockbackImpact = 20.0f;
    // live readouts
    float liveFrame = -1.0f;
    int liveStage = -1;
    // Freeze, pauseState 1 armed, 2 freeze right now, 3 holds, 4 resumes. editKey -1 = not editing a sheath key
    float pauseFrame = -1.0f;
    int editKey = 0;
    int pauseState = 0;
};

extern DarkslayerAerialCleaveDebug g_darkslayerAerialCleaveDebug;
void AerialCleaveDebugWindow(bool& open);

struct DarkslayerDimensionSlashAudioTrack {
    bool enabled = true;
    float volume = 0.68f;
    float speed = 1.0f;
};

// Session-only Dimension Slash tuning, opened from the debug menu.
// Ground and Air keep separate profiles; Air starts from the Ground defaults.
struct DarkslayerDimensionSlashTuning {
    float hitOnsetFrames = 90.0f;
    float aoeRadius = 274.0f;
    float damage = 250.0f;
    float displacement = 300.0f;
    float angle = 10.0f;
    int reaction = 6;
    float hitStopDuration = 10.0f;
    float styleMeterIncrease = 500.0f;
    float impactShakeStrength = 0.55f;
    int invulnFrames = 15;
    int cancelDelayFrames = 45;
    int windupExtraFrames = 0;
    float visualSpeed = 0.5f;
    float vfxScale = 1.0f;
    bool customCasterFlashColor = true;
    float casterFlashColor[3] = {1.0f, 1.0f, 1.0f};
    float fxStartFrame = 0.0f;
    float endFxStartFrame = 36.0f;
    DarkslayerDimensionSlashAudioTrack fire;
    DarkslayerDimensionSlashAudioTrack fx;
    DarkslayerDimensionSlashAudioTrack endFx;
};
extern DarkslayerDimensionSlashTuning g_darkslayerDimensionSlashTuning;
extern DarkslayerDimensionSlashTuning g_darkslayerDimensionSlashAirTuning;
void DimensionSlashDebugWindow(bool& open);

// Checks if the Darkslayer mode is unlocked/enabled
bool IsEnabled();
// One of the ways we can check if Darkslayer == true.
// Darkslayer is on for this player. Read from the main entity, so the Doppelganger clone mirrors it.
bool IsActive(PlayerActorData& actorData);
DarkslayerState& GetState(PlayerActorData& actorData);

bool IsDarkslayerAction(uint8 action);

enum class DimensionSlashCancelRoute : uint8 {
    Native = 0,
    Neutral = 1,
    Skip = 2,
    Buffer = 3,
    TryMove = 4,
};
// From the CPlTriggerMoves selector detour, picks native, neutral, skip, or buffer for one move record.
DimensionSlashCancelRoute GetDimensionSlashCancelRoute(PlayerActorData& actorData, const MoveRecord& record);

// This is for the HUD, VO, styleswitch FX, etc
int GetDisplayStyle(PlayerActorData& actorData);

void Enter(byte8* actorBaseAddr);
void Exit(byte8* actorBaseAddr);
// Turns the mode back on without the switch FX, for a character switch that reverts the style.
void Restore(byte8* actorBaseAddr);
// The Darkslayer idle switch clip, tracked here so the Yamato can be drawn partway through it
void PlayStyleSwitchAnimation(PlayerActorData& actorData);

// Per frame, putting this on StyleSwitchController under Actor.cpp
void Update(byte8* actorBaseAddr);
// From the PlayAnimation detour, restores the aerial windup rate before a replacement clip.
void OnPlayAnimation(byte8* actorBaseAddr);

// From the CPlTriggerMoves fastcall detour
//swaps in the move table with the Yamato records while Darkslayer is on.
uint8 TriggerMoves(byte8* actorBaseAddr, uint8(__fastcall* trampoline)(byte8*));
// From the Dante moves controller detour. Returns true when the call is ours to answer.
bool Dispatch(byte8* actorBaseAddr, int64 movePart);
// Plays the Dimension Slash replacement VFX for a Dante-owned JDC shell; false falls back to the stock effect.
bool PlayDimensionSlashJDCVFX(CPl021Shl02Actor& shlActorData, float& visualSpeed);
// From the Dimension Slash JDC collision detour.
void OnDimensionSlashImpact(CPl021Shl02Actor& shlActorData);
// From the same detour, right after the original call. Drives the Aerial Cleave blade and effects off the
// Helm Breaker clip frames.
void AfterMovesController(byte8* actorBaseAddr, int64 movePart);
// The action id Vergil's effects want to see on the owner, for the Darkslayer moves that borrow them.
bool GetVergilEffectAction(PlayerActorData& actorData, uint8& vergilAction);
// Keeps the Aerial Cleave Upper Slash pub alive while the engine move runs under its own action.
bool GetEffectAlive(PlayerActorData& actorData, uintptr_t pub, bool& alive);
// From the CEfcPub_Init call detour, tints Dante's Rave 1/2 slash and Rave 1 flash effects.
void InitRaveEffects(CEfcPub_t* pub);
// From the damage calculation detour, scales and launches the Aerial Cleave's own two hitboxes.
bool AdjustDamage(PlayerActorData& actorData, DamageData* original, DamageData& out);
// From the adjudicator weapon match, true for a Darkslayer Yamato melee hit.
bool IsYamatoMeleeHit(PlayerActorData& actorData, const DamageData* damageData);
// From the JDC damage pick, snapshots Dante's tuned Dimension Slash row by value.
DamageData* GetDimensionSlashDamageData(uintptr_t shellBase, const DamageData& stock);
// From the shared incoming-hit callback, blocks hits during Dimension Slash's sampled windup.
bool ShouldBlockIncomingHit(byte8* actorBaseAddr);


void OnActorsCleared();
// From EventMain right after SpawnActors, before the enemies load theirs.
void OnActorsSpawned();

bool IsYamatoWeapon(uintptr_t weaponAddr);
bool ShouldDrawYamato(uintptr_t weaponAddr);
bool IsYamatoMoveRunning(PlayerActorData& actorData);
// Combo 3, the raves, Upper Slash and the Stinger play their own sounds from CrimsonSDL,
// so their clip weapon sound events are dropped (see SoundRelocations).
bool MutesOriginalMoveSfx(PlayerActorData& actorData);
bool IsYamatoShown(PlayerActorData& actorData);
// Answers the two questions every weapon object asks each frame (drawn, owns the attach pose).
bool GetWeaponModelOverride(uintptr_t weaponAddr, bool& swap, bool& visible);
void RefreshNevanPoseOnUnstow(uintptr_t weaponAddr);

// The weapon update detour
// the pose bytes, attach table and melee-index guard around the original call.
void PrepareYamatoUpdate(byte8* weaponAddr);
void FinishYamatoUpdate(byte8* weaponAddr);

}
