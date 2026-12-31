#include "CrimsonDarkslayer.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <deque>
#include <map>
#include <vector>

#include "../ThirdParty/ImGui/imgui.h"
#include "Actor.hpp"
#include "Config.hpp"
#include "CrimsonAnimation.hpp"
#include "CrimsonCDraw.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonCollisionDebug.hpp"
#include "CrimsonConfig.hpp"
#include "CrimsonConfigGameplay.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonEfk.hpp"
#include "CrimsonEfkPreload.hpp"
#include "CrimsonFX.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonGUI.hpp"
#include "CrimsonMotionGraft.hpp"
#include "CrimsonProgression.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonSDL.hpp"
#include "CrimsonSplitscreen.hpp"
#include "CrimsonUtil.hpp"
#include "CrimsonYamato.hpp"
#include "DMC3Input.hpp"
#include "File.hpp"
#include "Global.hpp"

extern "C" byte8* g_DarkslayerJdcVergilCharSettings;
extern "C" byte8* g_DarkslayerJdcSpawnSettings;

namespace CrimsonDarkslayer {

namespace {

// Air inherits the Ground defaults and overrides its AoE, style meter, timing, VFX scale and audio.
constexpr DarkslayerDimensionSlashTuning MakeAirDimensionSlashPreset() {
    DarkslayerDimensionSlashTuning tuning{};
    tuning.aoeRadius = 150.0f;
    tuning.styleMeterIncrease = 385.0f;
    tuning.cancelDelayFrames = 28;
    tuning.windupExtraFrames = 0;
    tuning.vfxScale = 0.70f;
    tuning.fire.volume = 0.29f;
    tuning.fx.volume = 0.29f;
    tuning.endFx.volume = 0.29f;
    return tuning;
}

constexpr DarkslayerDimensionSlashTuning kAirDimensionSlashPreset = MakeAirDimensionSlashPreset();

} // namespace

DarkslayerAerialCleaveDebug g_darkslayerAerialCleaveDebug;
DarkslayerDimensionSlashTuning g_darkslayerDimensionSlashTuning;
// Startup, variant-aware fallbacks and the Air stock reset all read this preset.
DarkslayerDimensionSlashTuning g_darkslayerDimensionSlashAirTuning = kAirDimensionSlashPreset;

namespace {

constexpr uintptr_t kWeaponMotionPart = 0x1D80; // weapon's BodyPartData, plays the blade pose clips

constexpr float kFadeInSeconds     = 0.10f;
constexpr float kFadeInEfkSpeed    = 0.6f;
constexpr float kRaveYInertia      = 2.5f;
constexpr float kRaveYInertiaAccel = -0.27f;
constexpr float kRaveFallBlend     = -1.5f;
constexpr float kRaveVerticalStop  = -1.5f;
constexpr uint32 kFacingTurnSpeed  = 0xE39;
constexpr float kRotationToRadians = 6.28318530718f / 65536.0f;
// Vertical range for Dimension Slash; horizontal range stays the stock JDC setting
constexpr float kDimensionSlashMaxHeightDiff = 1000.0f;
// Seconds after the clip starts, lines the replacement swoosh up with the slash
constexpr float kGroundSlashSfxDelay = 0.30f;
constexpr float kRaveSfxDelay        = 0.10f;
// The overlay multiplies the model colour (0x80 is neutral), so zero alpha hides the model without tinting it
constexpr uint32 kFadeOverlayRgba = 0x00808080;

constexpr float kHitOnsetMin       = 0.0f;
constexpr float kHitOnsetMax       = 200.0f;
constexpr float kHitOnsetDefault   = DarkslayerDimensionSlashTuning{}.hitOnsetFrames;
constexpr float kAoeRadiusMin      = 0.0f;
constexpr float kAoeRadiusMax      = 1000.0f;
constexpr float kDamageMin         = 0.0f;
constexpr float kDamageMax         = 99999.0f;
constexpr float kDisplacementMin   = 0.0f;
constexpr float kDisplacementMax   = 2000.0f;
constexpr float kAngleMin          = -360.0f;
constexpr float kAngleMax          = 360.0f;
constexpr float kHitStopMin        = 0.0f;
constexpr float kHitStopMax        = 10.0f;
constexpr float kStyleMeterMin     = 0.0f;
constexpr float kStyleMeterMax     = 99999.0f;
constexpr float kStyleMeterDefault = DarkslayerDimensionSlashTuning{}.styleMeterIncrease;
constexpr float kImpactShakeMin    = 0.0f;
constexpr float kImpactShakeMax    = 3.0f;
constexpr float kImpactShakeDefault = DarkslayerDimensionSlashTuning{}.impactShakeStrength;
constexpr int   kInvulnMin         = 0;
constexpr int   kInvulnMax         = 600;
constexpr int   kInvulnDefault     = DarkslayerDimensionSlashTuning{}.invulnFrames;
constexpr int   kCancelDelayMin    = 0;
constexpr int   kCancelDelayMax    = 600;
constexpr int   kCancelDelayDefault = DarkslayerDimensionSlashTuning{}.cancelDelayFrames;
constexpr int   kAerialWindupExtraMin = 0;
constexpr int   kAerialWindupExtraMax = 120;
constexpr float kAudioVolumeMin    = 0.0f;
constexpr float kAudioVolumeMax    = 4.0f;
constexpr float kAudioVolumeDefault = DarkslayerDimensionSlashAudioTrack{}.volume;
constexpr float kAudioSpeedMin     = 0.1f;
constexpr float kAudioSpeedMax     = 4.0f;
constexpr float kAudioStartFrameMin = 0.0f;
constexpr float kAudioStartFrameMax = 600.0f;
constexpr float kEndFxDefaultStartFrame = 36.0f;
constexpr float kVisualSpeedMin    = 0.1f;
constexpr float kVisualSpeedMax    = 4.0f;
constexpr float kVfxScaleMin       = 0.1f;
constexpr float kVfxScaleMax       = 4.0f;
constexpr float kVfxScaleDefault   = 1.0f;
constexpr float kYamatoFadeOutVolumeDefault = 0.75f;

uintptr_t s_dimensionSlashSpawningShell = 0;
const DarkslayerDimensionSlashTuning* s_dimensionSlashSpawningTuning = nullptr;
bool s_dimensionSlashAirEnabled = true;
float s_yamatoFadeOutVolume = 0.75f;
float s_raveSlashColor[3] = { 1.0f, 1.0f, 1.0f };
float s_raveFlashColor[3] = { 1.0f, 1.0f, 1.0f };

struct DimensionSlashImpactPending {
    uintptr_t owner;
    float strength;
};
std::map<uintptr_t, DimensionSlashImpactPending> s_dimensionSlashImpactPending;

float ClipFinite(float value, float min, float max, float fallback) {
    if (!std::isfinite(value)) {
        return std::clamp(fallback, min, max);
    }
    return std::clamp(value, min, max);
}

DarkslayerDimensionSlashTuning& GetDimensionSlashTuning(bool aerial) {
    return aerial ? g_darkslayerDimensionSlashAirTuning : g_darkslayerDimensionSlashTuning;
}

bool EnsureDimensionSlashTuningInitialized() {
    static bool s_initialized = false;
    if (s_initialized) {
        return true;
    }
    auto* settings = reinterpret_cast<CharSettings2*>(File_staticFiles[pl021][11]);
    if (!settings) {
        return false;
    }
    s_initialized = true;
    return true;
}

struct DimensionSlashSpawnScope {
    uintptr_t previousShell;
    byte8* previousSettings;
    const DarkslayerDimensionSlashTuning* previousTuning;

    DimensionSlashSpawnScope(uintptr_t shell, byte8* settings, const DarkslayerDimensionSlashTuning& tuning)
        : previousShell(s_dimensionSlashSpawningShell), previousSettings(g_DarkslayerJdcSpawnSettings),
          previousTuning(s_dimensionSlashSpawningTuning) {
        s_dimensionSlashSpawningShell = shell;
        g_DarkslayerJdcSpawnSettings = settings;
        s_dimensionSlashSpawningTuning = &tuning;
    }

    ~DimensionSlashSpawnScope() {
        s_dimensionSlashSpawningShell = previousShell;
        g_DarkslayerJdcSpawnSettings = previousSettings;
        s_dimensionSlashSpawningTuning = previousTuning;
    }
};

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
    DIMENSION_SLASH_WINDUP = 0xD,
    DIMENSION_SLASH_RELEASE = 0xE,
    DIMENSION_SLASH_RECOVERY = 0xF,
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

// The Helm Breaker clip spawns records 24/25/26 on the dive and 38 on the landing. Our copies of the tables
// point them at four shapes of our own, so the dive can hit from above and the landing reached further.
constexpr int kAerialCleaveDiveRecords[] = { 24, 25, 26 };
constexpr int kAerialCleaveDiveCount     = 3;
constexpr int kAerialCleaveImpactRecord  = 38;
constexpr int kAerialCleaveDiveShape     = 24;
constexpr int kAerialCleaveImpactShape   = 38;
// Helm Breaker's damage entries, 9 on the dive and 10 on the landing
constexpr int kAerialCleaveDiveDamage    = 9;
constexpr int kAerialCleaveImpactDamage  = 10;

int AerialCleaveDiveIndex(int record) {
    for (int i = 0; i < kAerialCleaveDiveCount; i++) {
        if (kAerialCleaveDiveRecords[i] == record) {
            return i;
        }
    }
    return -1;
}

std::vector<CollisionRecord> s_aerialCleaveRecords;
std::vector<byte8> s_aerialCleaveShapes;
uint32 s_aerialCleaveShapeBase    = 0;
bool s_aerialCleaveCollisionBuilt = false;

void BuildAerialCleaveCollision() {
    if (s_aerialCleaveCollisionBuilt) {
        return;
    }
    s_aerialCleaveCollisionBuilt = true;
    if (!s_graft.collisionReady) {
        Log("Darkslayer: no grafted collisions, the Aerial Cleave keeps the Helm Breaker hitboxes.");
        return;
    }
    s_aerialCleaveRecords = s_graft.collisionRecords;
    s_aerialCleaveShapes  = s_graft.collisionShapes;
    constexpr size_t shapeSize = sizeof(CollisionShape);
    size_t base = s_aerialCleaveShapes.size();
    if ((int)s_aerialCleaveRecords.size() <= kAerialCleaveImpactRecord ||
        base < (size_t)(kAerialCleaveImpactShape + 1) * shapeSize) {
        Log("Darkslayer: the grafted collisions have no Helm Breaker dive/landing, keeping its hitboxes.");
        s_aerialCleaveRecords.clear();
        s_aerialCleaveShapes.clear();
        return;
    }
    size_t diveOffset   = (size_t)kAerialCleaveDiveShape * shapeSize;
    size_t impactOffset = (size_t)kAerialCleaveImpactShape * shapeSize;
    s_aerialCleaveShapes.resize(base + (kAerialCleaveDiveCount + 1) * shapeSize);
    auto* shapes = s_aerialCleaveShapes.data();
    for (int i = 0; i < kAerialCleaveDiveCount; i++) {
        std::memcpy(shapes + base + i * shapeSize, shapes + diveOffset, shapeSize);
    }
    std::memcpy(shapes + base + kAerialCleaveDiveCount * shapeSize, shapes + impactOffset, shapeSize);

    s_aerialCleaveShapeBase = (uint32)(base / shapeSize);
    for (int i = 0; i < kAerialCleaveDiveCount; i++) {
        s_aerialCleaveRecords[kAerialCleaveDiveRecords[i]].shape = (uint16)(s_aerialCleaveShapeBase + i);
    }
    s_aerialCleaveRecords[kAerialCleaveImpactRecord].shape = (uint16)(s_aerialCleaveShapeBase + kAerialCleaveDiveCount);
}

float* GetYamatoSlashMatrix(DarkslayerState& state);

// Chunk streams are walked once into a copy, the map is never freed so a part pointing into an older copy stays valid
std::map<std::pair<byte8*, int>, std::vector<byte8>> s_aerialCleaveRetimedChunks;

const std::vector<byte8>* GetRetimedChunks(byte8* source, int shift) {
    if (!source) {
        return nullptr;
    }
    auto key    = std::pair<byte8*, int>(source, shift);
    auto cached = s_aerialCleaveRetimedChunks.find(key);
    if (cached != s_aerialCleaveRetimedChunks.end()) {
        return &cached->second;
    }
    std::vector<byte8> chunks;
    auto* cursor = reinterpret_cast<uint8*>(source);
    bool complete = false;
    while (chunks.size() <= (size_t)4096) {
        uint8 op = *cursor;
        int size;
        if (op == 0) {
            size = 6;
        } else if (op == 1) {
            size = 8;
        } else if (op == 3 || op == 4) {
            size = 6;
        } else if (op >= 5 && op <= 8) {
            size = 2;
        } else if (op >= 0x10 && op <= 0x1F) {
            size = 4 + 2 * (op - 0xF);
        } else if (op == 0x20) {
            size = 4;
        } else if (op == 0x21) {
            size = 2;
        } else if (op == 0x22) {
            size = 6;
        } else if (op == 0x23) {
            size = 2;
        } else if (op == 0x24) {
            size = 4;
        } else {
            // 2 is a loop jump and everything else is unknown, leave the stream alone
            return nullptr;
        }
        chunks.insert(chunks.end(), cursor, cursor + size);
        if (op == 0) {
            uint16 frame;
            std::memcpy(&frame, cursor + 2, sizeof(frame));
            if (frame == 0x7FFF) {
                complete = true;
                break;
            }
            frame = (uint16)(frame + shift);
            std::memcpy(&chunks[chunks.size() - (size_t)size + 2], &frame, sizeof(frame));
        }
        cursor += size;
    }
    if (!complete) {
        return nullptr;
    }
    auto& stored = s_aerialCleaveRetimedChunks[key];
    stored       = chunks;
    return &stored;
}

// The swapped clip's chunks still come from pl000's table and stay on Helm Breaker's frames, so the parts get a copy retimed past our windup
void RetimeAerialCleaveChunks(byte8* actorBaseAddr, int shift) {
    if (shift <= 0) {
        return;
    }
    for (uint8 part = 0; part < 2; part++) {
        auto* bp = CrimsonAnimation::GetBodyPart(actorBaseAddr, part);
        if (!bp || !bp->chunkArchive || !bp->chunkStream) {
            continue;
        }
        if (bp->group != MOTION_GROUP_DANTE::REBELLION || bp->index != 0xA) {
            continue;
        }
        uint16 blockOffset;
        std::memcpy(&blockOffset, bp->chunkArchive + 2 * MOTION_GROUP_DANTE::REBELLION, sizeof(blockOffset));
        byte8* block = bp->chunkArchive + blockOffset;
        uint16 streamOffset;
        std::memcpy(&streamOffset, block + 2 * 0xA, sizeof(streamOffset));
        byte8* source = block + streamOffset;
        auto* copy    = GetRetimedChunks(source, shift);
        if (!copy) {
            continue;
        }
        // A part already in one of our copies falls outside the range, so this stays idempotent
        if (bp->chunkStream >= source && bp->chunkStream <= source + copy->size()) {
            bp->chunkStream = const_cast<byte8*>(copy->data()) + (bp->chunkStream - source);
            if (bp->chunkEndFrame != 0x7FFF) {
                bp->chunkEndFrame = (int16)(bp->chunkEndFrame + shift);
            }
        }
    }
}

// The spawn keeps the shape pointer but reads its geometry every frame, so the offsets and radii go in here.
void UpdateAerialCleaveCollision(PlayerActorData& actorData, DarkslayerState& state) {
    if (s_aerialCleaveRecords.empty()) {
        return;
    }
    auto& cfg       = g_darkslayerAerialCleaveDebug;
    auto& collision = actorData.collisionData;
    collision.recordTable = s_aerialCleaveRecords.data();
    collision.shapeTable  = s_aerialCleaveShapes.data();
    auto* shapes = reinterpret_cast<CollisionShape*>(
        s_aerialCleaveShapes.data() + s_aerialCleaveShapeBase * sizeof(CollisionShape));
    // Root joint 0 is the model matrix (feet, facing), so blade points go in as offsets from it
    int axis     = cfg.bladeAxis < 0 ? 0 : (cfg.bladeAxis > 2 ? 2 : cfg.bladeAxis);
    float* blade = GetYamatoSlashMatrix(state);
    float* model = CrimsonFX::GetModelPhysicsMatrix(actorData);
    bool onBlade = blade && model;
    float reach  = cfg.bladeLength * cfg.bladeReach;
    float direction[3] = {};
    if (onBlade) {
        direction[0] = blade[axis * 4 + 0];
        direction[1] = blade[axis * 4 + 1];
        direction[2] = blade[axis * 4 + 2];
        float length = std::sqrt(direction[0] * direction[0] + direction[1] * direction[1] +
                                 direction[2] * direction[2]);
        if (length < 0.0001f) {
            onBlade = false;
        } else {
            float sign = cfg.bladeAxisFlip ? -1.0f : 1.0f;
            for (int j = 0; j < 3; j++) {
                direction[j] = direction[j] / length * sign;
            }
        }
    }
    for (int i = 0; i < kAerialCleaveDiveCount; i++) {
        auto& sphere = cfg.diveSpheres[i];
        int mode     = sphere.mode < 0 ? 0 : (sphere.mode > 3 ? 3 : sphere.mode);
        // Modes 1 and 2 keep the sphere in front/behind Dante wherever the swing takes the blade
        if (mode == 3) {
            std::memcpy(shapes[i].offset, sphere.offset, sizeof(sphere.offset));
        } else if (!onBlade) {
            for (int j = 0; j < 3; j++) {
                shapes[i].offset[j] = cfg.diveOffsets[i][j] + sphere.offset[j];
            }
        } else {
            float delta[3];
            for (int j = 0; j < 3; j++) {
                float point = blade[12 + j] + direction[j] * reach * sphere.fraction;
                delta[j]    = point - model[12 + j];
            }
            float local[3];
            for (int j = 0; j < 3; j++) {
                float row[3] = { model[j * 4 + 0], model[j * 4 + 1], model[j * 4 + 2] };
                float square = row[0] * row[0] + row[1] * row[1] + row[2] * row[2];
                float along  = delta[0] * row[0] + delta[1] * row[1] + delta[2] * row[2];
                local[j] = square > 0.000001f ? along / square : 0.0f;
            }
            if (mode == 1) {
                local[2] = std::fabs(local[2]);
            } else if (mode == 2) {
                local[2] = -std::fabs(local[2]);
            }
            for (int j = 0; j < 3; j++) {
                shapes[i].offset[j] = local[j] + sphere.offset[j];
            }
        }
        shapes[i].radius = sphere.radius;
        s_aerialCleaveRecords[kAerialCleaveDiveRecords[i]].joint = 0;
    }
    auto& impact = shapes[kAerialCleaveDiveCount];
    std::memcpy(impact.offset, cfg.impactOffset, sizeof(cfg.impactOffset));
    impact.radius = cfg.impactRadius;
}

// Our dive windows, so the spheres live between diveStartFrame and diveEndFrame instead of the clip's chunks
void UpdateAerialCleaveDiveSlots(PlayerActorData& actorData, float frame) {
    auto& cfg       = g_darkslayerAerialCleaveDebug;
    auto& collision = actorData.collisionData;
    // The lifetimes keep counting down while the actor is frozen, so ours get topped back up
    if (cfg.pauseState == 3) {
        for (int slot = 0; slot < 16; slot++) {
            if (collision.slotMetadata[slot] &&
                (AerialCleaveDiveIndex(collision.slotRecord[slot]) >= 0 ||
                    collision.slotRecord[slot] == kAerialCleaveImpactRecord) &&
                !collision.slotManual[slot] && collision.slotTimer[slot] < 2.0f) {
                collision.slotTimer[slot] = 2.0f;
            }
        }
    }
    if (!cfg.diveTiming) {
        return;
    }
    bool inWindow  = frame >= cfg.diveStartFrame && frame < cfg.diveEndFrame;
    bool seen[kAerialCleaveDiveCount] = {};
    for (int slot = 0; slot < 16; slot++) {
        int index = collision.slotMetadata[slot] ? AerialCleaveDiveIndex(collision.slotRecord[slot]) : -1;
        if (index < 0) {
            continue;
        }
        if (!inWindow || seen[index]) {
            CrimsonReversedCalls::CollisionSlotExpire_sub_14005C3F0((uintptr_t)&collision, slot);
            continue;
        }
        seen[index]                = true;
        collision.slotManual[slot] = 1; // we own its lifetime now
    }
    if (!inWindow) {
        return;
    }
    auto* part   = CrimsonAnimation::GetBodyPart(reinterpret_cast<byte8*>(&actorData), 0);
    auto* joints = part ? part->joints : nullptr;
    if (!joints) {
        return;
    }
    bool missing = false;
    for (int i = 0; i < kAerialCleaveDiveCount; i++) {
        missing = missing || !seen[i];
    }
    if (!missing) {
        return;
    }
    // Only touched when we're actually spawning, a window over the landing mustn't steal the impact entry
    if (collision.damageTable) {
        collision.currentDamage = collision.damageTable + kAerialCleaveDiveDamage * sizeof(DamageData);
    }
    for (int i = 0; i < kAerialCleaveDiveCount; i++) {
        if (!seen[i]) {
            CrimsonReversedCalls::CollisionSpawnSlotJoints_sub_14005C630(
                (uintptr_t)&collision, kAerialCleaveDiveRecords[i], -1, (uintptr_t)joints);
        }
    }
}

void SubmitAerialCleaveCollisionPreviews(PlayerActorData& actorData) {
    if (!activeCrimsonGameplay.Debug.debugTools ||
        !activeCrimsonGameplay.Debug.showHitboxes ||
        !InGame()) {
        return;
    }
    auto& cfg = g_darkslayerAerialCleaveDebug;
    if (cfg.pauseState != 3 || s_aerialCleaveRecords.empty() ||
        actorData.collisionData.recordTable != s_aerialCleaveRecords.data() ||
        actorData.collisionData.shapeTable != s_aerialCleaveShapes.data()) {
        CrimsonCollisionDebug::ClearAerialCleavePreviews();
        return;
    }

    auto& collision = actorData.collisionData;
    CrimsonCollisionDebug::PreviewSphere previews[CrimsonCollisionDebug::kMaxPreviewSpheres] = {};
    uint32 count = 0;
    for (int slot = 0; slot < 16 && count < CrimsonCollisionDebug::kMaxPreviewSpheres; ++slot) {
        auto* metadata = collision.slotMetadata[slot];
        if (!metadata || !metadata->initialized || !metadata->sourceMatrixAddr) {
            continue;
        }
        const int recordIndex = static_cast<int>(collision.slotRecord[slot]);
        if (AerialCleaveDiveIndex(recordIndex) < 0 && recordIndex != kAerialCleaveImpactRecord) {
            continue;
        }
        if (recordIndex < 0 || static_cast<size_t>(recordIndex) >= s_aerialCleaveRecords.size()) {
            continue;
        }
        const size_t shapeIndex = static_cast<size_t>(s_aerialCleaveRecords[recordIndex].shape);
        const size_t shapeOffset = shapeIndex * sizeof(CollisionShape);
        if (shapeOffset + sizeof(CollisionShape) > s_aerialCleaveShapes.size()) {
            continue;
        }

        float local[3] = {};
        float radius = 0.0f;
        std::memcpy(local, s_aerialCleaveShapes.data() + shapeOffset + offsetof(CollisionShape, offset), sizeof(local));
        std::memcpy(&radius, s_aerialCleaveShapes.data() + shapeOffset + offsetof(CollisionShape, radius), sizeof(radius));

        float matrix[16] = {};
        std::memcpy(matrix, metadata->sourceMatrixAddr, sizeof(matrix));
        const float worldRadius = radius * metadata->radiusScale;
        const float world[3] = {
            local[0] * matrix[0] + local[1] * matrix[4] + local[2] * matrix[8] + matrix[12],
            local[0] * matrix[1] + local[1] * matrix[5] + local[2] * matrix[9] + matrix[13],
            local[0] * matrix[2] + local[1] * matrix[6] + local[2] * matrix[10] + matrix[14]
        };
        if (!std::isfinite(world[0]) || !std::isfinite(world[1]) || !std::isfinite(world[2]) ||
            !std::isfinite(worldRadius) || worldRadius <= 0.0f) {
            continue;
        }
        previews[count++] = CrimsonCollisionDebug::PreviewSphere{ world[0], world[1], world[2], worldRadius };
    }
    CrimsonCollisionDebug::SubmitAerialCleavePreviews(previews, count);
}

void StartAerialCleaveCollision(PlayerActorData& actorData) {
    // The graft only gets built on the first Darkslayer clip, the cleave can come before any of them
    CrimsonMotionGraft::Apply(s_graft, actorData);
    BuildAerialCleaveCollision();
    if (s_aerialCleaveRecords.empty()) {
        return;
    }
    actorData.collisionData.recordTable = s_aerialCleaveRecords.data();
    actorData.collisionData.shapeTable  = s_aerialCleaveShapes.data();
}

// Hands the actor back its grafted tables, the Helm Breaker's own hitboxes come from those.
void RestoreAerialCleaveCollision(PlayerActorData& actorData) {
    if (s_aerialCleaveRecords.empty()) {
        return;
    }
    auto& collision = actorData.collisionData;
    if (collision.recordTable == s_aerialCleaveRecords.data()) {
        // Ours are held open, so nothing else would clear them
        if (g_darkslayerAerialCleaveDebug.diveTiming) {
            for (int slot = 0; slot < 16; slot++) {
                if (collision.slotMetadata[slot] && AerialCleaveDiveIndex(collision.slotRecord[slot]) >= 0) {
                    CrimsonReversedCalls::CollisionSlotExpire_sub_14005C3F0((uintptr_t)&collision, slot);
                }
            }
        }
        collision.recordTable = s_graft.collisionRecords.data();
    }
    if (collision.shapeTable == s_aerialCleaveShapes.data()) {
        collision.shapeTable = s_graft.collisionShapes.data();
    }
}

void PauseYamatoMotion(DarkslayerState& state, bool paused) {
    if (!state.yamato) {
        return;
    }
    reinterpret_cast<BodyPartData*>(state.yamato + kWeaponMotionPart)->paused = paused ? 1 : 0;
}

// Leaves the freeze if one is running, an armed pause stays armed
void EndAerialCleavePause(byte8* actorBaseAddr, DarkslayerState& state) {
    auto& cfg = g_darkslayerAerialCleaveDebug;
    if (cfg.pauseState < 3) {
        return;
    }
    cfg.pauseState = 0;
    CrimsonAnimation::SetMotionPaused(actorBaseAddr, false);
    PauseYamatoMotion(state, false);
    CrimsonCollisionDebug::ClearAerialCleavePreviews();
}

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

    auto dimensionSlash          = CrimsonMotionGraft::StyleRecord(ACTION_DANTE::DARKSLAYER_DIMENSION_SLASH, 9, neutralChain);
    dimensionSlash.inputSource   = MOVE_RECORD::INPUT_COMMAND;
    dimensionSlash.command       = 2;
    dimensionSlash.conditions[0] = MOVE_RECORD::CONDITION_POLICY | 4;
    s_moveTable.push_back(dimensionSlash);

    auto airDimensionSlash          = CrimsonMotionGraft::StyleRecord(ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH, 9, neutralChain);
    airDimensionSlash.inputSource   = MOVE_RECORD::INPUT_COMMAND;
    airDimensionSlash.command       = 2;
    airDimensionSlash.airState      = MOVE_RECORD::AIR_AIR;
    airDimensionSlash.conditions[0] = MOVE_RECORD::CONDITION_POLICY | 4;
    s_moveTable.push_back(airDimensionSlash);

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

    auto aerialCleave          = CrimsonMotionGraft::StyleRecord(ACTION_DANTE::DARKSLAYER_AERIAL_CLEAVE, 9, neutralChain);
    aerialCleave.inputSource   = MOVE_RECORD::INPUT_COMMAND;
    aerialCleave.command       = 3;
    aerialCleave.airState      = MOVE_RECORD::AIR_AIR;
    aerialCleave.conditions[0] = MOVE_RECORD::CONDITION_POLICY | 4;
    s_moveTable.push_back(aerialCleave);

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
    CrimsonFX::StopEfkEffect(state.scabbardEfk);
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
    if (!vergil_pl021_00_3) {
        return;
    }
    // The air Dimension Slash keeps its own bank in this group until the swap ends
    if (newJudgementCutAir_pl021_00_3 &&
        actorData.motionArchives[MOTION_GROUP_DANTE::DARKSLAYER] == newJudgementCutAir_pl021_00_3) {
        return;
    }
    CrimsonAnimation::AssignArchive(
        reinterpret_cast<byte8*>(&actorData), MOTION_GROUP_DANTE::DARKSLAYER, vergil_pl021_00_3);
}

// The instance is freed with the stage, so a stale pointer only happens after an actor teardown
bool ValidateYamato(PlayerActorData& actorData, DarkslayerState& state) {
    EnsureMotionArchive(actorData);
    if (!state.yamato) {
        return CreateYamato(actorData, state);
    }
    if (!IsOwnerAlive(state)) {
        // Gone with its actor, nothing left to unlink
        CrimsonFX::StopEfkEffect(state.scabbardEfk);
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

bool IsDarkslayerActor(const PlayerActorData& actorData) {
    return actorData.character == CHARACTER::DANTE && actorData.newPlayerIndex < PLAYER_COUNT &&
           actorData.newCharacterIndex < CHARACTER_COUNT &&
           (actorData.newEntityIndex == ENTITY::MAIN || actorData.newEntityIndex == ENTITY::CLONE);
}

bool IsDimensionSlashAction(uint8 action) {
    return action == ACTION_DANTE::DARKSLAYER_DIMENSION_SLASH ||
        action == ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH;
}

bool IsDimensionSlashCancelOpen(const DarkslayerState& state) {
    if (!state.dimensionSlashWindupSampled || state.dimensionSlashCancelRemainingFrames > 0.0f) {
        return false;
    }
    return !state.dimensionSlashAerial || state.dimensionSlashShellSpawned;
}

bool HasActiveDimensionSlash(const PlayerActorData& actorData) {
    constexpr uintptr_t kJdcShlPrimaryVtableRva = 0x4DF190;
    constexpr uintptr_t kWorkLayerHeadOffset    = 9 * sizeof(uintptr_t);
    constexpr uintptr_t kWorkNextOffset         = 0x30;
    constexpr uintptr_t kWorkLifeStateOffset    = 0x1C;

    const auto* manager = CrimsonReversedCalls::sCWorkManager();
    const uintptr_t jdcShlVtable = reinterpret_cast<uintptr_t>(appBaseAddr + kJdcShlPrimaryVtableRva);
    const uintptr_t actorAddress = reinterpret_cast<uintptr_t>(&actorData);
    for (uintptr_t object = *reinterpret_cast<const uintptr_t*>(manager + kWorkLayerHeadOffset); object;
        object = *reinterpret_cast<const uintptr_t*>(object + kWorkNextOffset)) {
        if (*reinterpret_cast<const uintptr_t*>(object) != jdcShlVtable) {
            continue;
        }
        const uint32 lifeState = *reinterpret_cast<const uint32*>(object + kWorkLifeStateOffset);
        if (lifeState != 1 && lifeState != 2) {
            continue;
        }
        const auto& shlActorData = *reinterpret_cast<const CPl021Shl02Actor*>(object);
        // 1 waits to strike, 2 has the collision active
        if (shlActorData.playerActorAddr == actorAddress &&
            (shlActorData.aliveStatus == 1 || shlActorData.aliveStatus == 2)) {
            return true;
        }
    }
    return false;
}

bool IsDimensionSlashAttack(const PlayerActorData& actorData) {
    return IsDarkslayerActor(actorData) &&
        IsDimensionSlashAction(actorData.action) &&
        actorData.eventData[0].event == ACTOR_EVENT::ATTACK;
}

bool IsDimensionSlashOwnedState(const PlayerActorData& actorData, const DarkslayerState& state) {
    return state.ownerPlayerIndex == actorData.newPlayerIndex &&
        state.ownerCharacterIndex == actorData.newCharacterIndex &&
        state.ownerEntityIndex == actorData.newEntityIndex;
}

bool IsDimensionSlashCancelRecord(const MoveRecord& record) {
    if (record.kind == MOVE_RECORD::KIND_MELEE || record.kind == MOVE_RECORD::KIND_SHOOT ||
        record.kind == MOVE_RECORD::KIND_STYLE) {
        return true;
    }
    return record.kind == MOVE_RECORD::KIND_COMMAND && record.weapon <= WEAPON::KALINA_ANN;
}

void ClearDimensionSlashWindup(DarkslayerState& state) {
    state.dimensionSlashInvulnActive = false;
    state.dimensionSlashWindupSampled = false;
    state.dimensionSlashInvulnRemainingFrames = 0.0f;
    state.dimensionSlashCancelRemainingFrames = 0.0f;
    state.dimensionSlashInvulnOwner = 0;
    state.dimensionSlashMovementArmed = false;
    state.dimensionSlashAerial = false;
    state.dimensionSlashShellSpawned = false;
    state.dimensionSlashWindupRetimeOwner = 0;
    state.dimensionSlashWindupOriginalRate = 0.0f;
    state.dimensionSlashWindupAppliedRate = 0.0f;
}

void ExpireDimensionSlashInvulnerability(DarkslayerState& state) {
    state.dimensionSlashInvulnActive = false;
    state.dimensionSlashInvulnRemainingFrames = 0.0f;
    state.dimensionSlashInvulnOwner = 0;
}

void UpdateDimensionSlashInvulnerability(PlayerActorData& actorData, DarkslayerState& state) {
    if (!state.dimensionSlashInvulnActive || !IsDarkslayerActor(actorData)) {
        return;
    }
    if (state.dimensionSlashInvulnOwner != reinterpret_cast<uintptr_t>(&actorData) ||
        state.ownerPlayerIndex != actorData.newPlayerIndex ||
        state.ownerCharacterIndex != actorData.newCharacterIndex ||
        state.ownerEntityIndex != actorData.newEntityIndex) {
        return;
    }
    if (!IsDimensionSlashAction(actorData.action) ||
        actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {
        ExpireDimensionSlashInvulnerability(state);
        return;
    }
    const float speed = actorData.speed;
    if (!std::isfinite(speed) || speed <= 0.0f) {
        return;
    }
    state.dimensionSlashInvulnRemainingFrames -= speed;
    if (state.dimensionSlashInvulnRemainingFrames <= 0.0f) {
        ExpireDimensionSlashInvulnerability(state);
    }
}

void RestoreDimensionSlashWindupRate(PlayerActorData& actorData, DarkslayerState& state) {
    if (!state.dimensionSlashWindupRetimeOwner) {
        return;
    }
    // Only restore if our multiplier is still on the live owner.
    if (state.dimensionSlashWindupRetimeOwner == reinterpret_cast<uintptr_t>(&actorData) &&
        actorData.motionSpeedMultiplier == state.dimensionSlashWindupAppliedRate) {
        actorData.motionSpeedMultiplier = state.dimensionSlashWindupOriginalRate;
        actorData.motionSpeed = actorData.speed * state.dimensionSlashWindupOriginalRate;
    }
    state.dimensionSlashWindupRetimeOwner = 0;
    state.dimensionSlashWindupOriginalRate = 0.0f;
    state.dimensionSlashWindupAppliedRate = 0.0f;
}

// Reapplied during the windup, the pre-controller resets the multiplier on clip changes.
void ApplyDimensionSlashWindupRate(PlayerActorData& actorData, const DarkslayerState& state) {
    if (state.dimensionSlashWindupRetimeOwner != reinterpret_cast<uintptr_t>(&actorData)) {
        return;
    }
    actorData.motionSpeedMultiplier = state.dimensionSlashWindupAppliedRate;
    actorData.motionSpeed = actorData.speed * state.dimensionSlashWindupAppliedRate;
}

void SampleDimensionSlashWindupRate(PlayerActorData& actorData, DarkslayerState& state,
    const DarkslayerDimensionSlashTuning& tuning) {
    const int extraFrames = std::clamp(tuning.windupExtraFrames, kAerialWindupExtraMin, kAerialWindupExtraMax);
    if (extraFrames <= 0) {
        return;
    }
    const float frame    = CrimsonAnimation::GetMotionFrame(reinterpret_cast<byte8*>(&actorData));
    const float duration = CrimsonAnimation::GetMotionDuration(reinterpret_cast<byte8*>(&actorData));
    const float span     = duration - frame;
    const float baseRate = actorData.motionSpeedMultiplier;
    float rate = 0.0f;
    if (std::isfinite(span) && span > 0.0f && std::isfinite(baseRate) && baseRate > 0.0f) {
        // Span / base becomes span / base + extraFrames once the rate slows down by the same ratio
        rate = baseRate * span / (span + static_cast<float>(extraFrames) * baseRate);
    }
    if (!std::isfinite(rate) || rate <= 0.0f) {
        Log("Darkslayer: aerial Dimension Slash windup retiming skipped, frame %.3f duration %.3f multiplier %.3f.",
            frame, duration, baseRate);
        return;
    }
    state.dimensionSlashWindupRetimeOwner = reinterpret_cast<uintptr_t>(&actorData);
    state.dimensionSlashWindupOriginalRate = baseRate;
    state.dimensionSlashWindupAppliedRate = rate;
    actorData.motionSpeedMultiplier = rate;
    actorData.motionSpeed = actorData.speed * rate;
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

// Vergil's native release uses pub 0x8E, which resolves to PlayVFX_sub_1402E7CA0(3, 0x349, null, 8).
// We play that group/index directly with the root snapshot.
void PlayDimensionSlashCasterFlash(PlayerActorData& actorData, const DarkslayerDimensionSlashTuning& tuning) {
    auto* source = CrimsonFX::GetModelPhysicsMatrix(actorData);
    if (!source) {
        Log("Darkslayer: Dimension Slash caster flash matrix is unavailable.");
        return;
    }
    alignas(16) float matrix[16];
    std::memcpy(matrix, source, sizeof(matrix));
    const uintptr_t effect = CrimsonReversedCalls::PlayVFX_sub_1402E7CA0(
        3, 0x349, reinterpret_cast<uintptr_t>(matrix), 8);
    if (!effect) {
        Log("Darkslayer: Dimension Slash caster flash allocation failed.");
        return;
    }
    if (tuning.customCasterFlashColor) {
        auto& value = *reinterpret_cast<CValue_t*>(effect);
        value.colorMode = 2;
        value.color = ImGui::ColorConvertFloat4ToU32(ImVec4(
            tuning.casterFlashColor[0], tuning.casterFlashColor[1], tuning.casterFlashColor[2], 1.0f));
    }
}

bool FireDimensionSlash(PlayerActorData& actorData) {
    if (!CrimsonDetours::g_DarkslayerJdcSettingsHooksReady) {
        Log("Darkslayer: Dimension Slash JDC settings hooks are not ready.");
        return false;
    }
    if (!EnsureDimensionSlashTuningInitialized()) {
        Log("Darkslayer: Dimension Slash stock tuning settings are unavailable.");
        return false;
    }
    auto* settings = reinterpret_cast<CharSettings2*>(File_staticFiles[pl021][11]);
    if (!settings) {
        Log("Darkslayer: Dimension Slash settings are unavailable.");
        return false;
    }

    const bool aerial = actorData.action == ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH;
    auto& tuning = GetDimensionSlashTuning(aerial);

    const float yaw      = static_cast<float>(actorData.rotation) * kRotationToRadians;
    const float forwardX = std::sin(yaw);
    const float forwardZ = std::cos(yaw);

    alignas(16) vec4 position = {};
    position.a    = 1.0f;
    bool useTarget = actorData.lockOn && actorData.lockOnData.targetState == 1;
    if (useTarget) {
        const auto& target = actorData.lockOnData.targetPosition;
        const float dx     = target.x - actorData.position.x;
        const float dy     = target.y - actorData.position.y;
        const float dz     = target.z - actorData.position.z;
        const float flat   = std::sqrt(dx * dx + dz * dz);
        useTarget = std::fabs(dy) <= kDimensionSlashMaxHeightDiff && flat <= settings->jdcMaxRange;
        if (useTarget) {
            position.x = target.x;
            position.y = target.y;
            position.z = target.z;
        }
    }
    if (!useTarget) {
        position.x = actorData.position.x + forwardX * settings->jdcDefaultDistance;
        position.y = actorData.position.y + 120.0f;
        position.z = actorData.position.z + forwardZ * settings->jdcDefaultDistance;
    }

    alignas(16) float matrix[16] = {};
    matrix[0] = forwardX;
    matrix[1] = 0.0f;
    matrix[2] = forwardZ;
    matrix[3] = 0.0f;

    CrimsonSDL::DimensionSlashCastAudio audio;
    audio.fireEnabled     = tuning.fire.enabled;
    audio.fireVolume      = ClipFinite(tuning.fire.volume, kAudioVolumeMin, kAudioVolumeMax,
        aerial ? kAirDimensionSlashPreset.fire.volume : kAudioVolumeDefault);
    audio.fireSpeed       = ClipFinite(tuning.fire.speed, kAudioSpeedMin, kAudioSpeedMax, 1.0f);
    audio.fxEnabled       = tuning.fx.enabled;
    audio.fxVolume        = ClipFinite(tuning.fx.volume, kAudioVolumeMin, kAudioVolumeMax,
        aerial ? kAirDimensionSlashPreset.fx.volume : kAudioVolumeDefault);
    audio.fxSpeed         = ClipFinite(tuning.fx.speed, kAudioSpeedMin, kAudioSpeedMax, 1.0f);
    audio.fxStartFrame    = ClipFinite(tuning.fxStartFrame, kAudioStartFrameMin, kAudioStartFrameMax, 0.0f);
    audio.endFxEnabled    = tuning.endFx.enabled;
    audio.endFxVolume     = ClipFinite(tuning.endFx.volume, kAudioVolumeMin, kAudioVolumeMax,
        aerial ? kAirDimensionSlashPreset.endFx.volume : kAudioVolumeDefault);
    audio.endFxSpeed      = ClipFinite(tuning.endFx.speed, kAudioSpeedMin, kAudioSpeedMax, 1.0f);
    audio.endFxStartFrame = ClipFinite(tuning.endFxStartFrame, kAudioStartFrameMin, kAudioStartFrameMax,
        kEndFxDefaultStartFrame);

    g_DarkslayerJdcVergilCharSettings = reinterpret_cast<byte8*>(settings);
    const uintptr_t shell = CrimsonReversedCalls::SetJDCPosition_sub_1401DC1A0(
        (uintptr_t)&position, (uintptr_t)matrix, (uintptr_t)&actorData, 10);
    if (!shell) {
        Log("Darkslayer: couldn't allocate the Dimension Slash shell.");
        return false;
    }
    CrimsonSDL::RegisterDimensionSlashCast(shell, audio);

    CharSettings2 localSettings = {};
    localSettings.jdcRadius = ClipFinite(tuning.aoeRadius, kAoeRadiusMin, kAoeRadiusMax, settings->jdcRadius);
    localSettings.jdcDelay1 = ClipFinite(tuning.hitOnsetFrames, kHitOnsetMin, kHitOnsetMax, kHitOnsetDefault);

    const float impactShakeStrength = ClipFinite(tuning.impactShakeStrength, kImpactShakeMin, kImpactShakeMax,
        kImpactShakeDefault);
    s_dimensionSlashImpactPending.erase(shell);
    if (CrimsonDetours::g_DimensionSlashImpactHookReady && impactShakeStrength > 0.0f) {
        s_dimensionSlashImpactPending[shell] = { reinterpret_cast<uintptr_t>(&actorData), impactShakeStrength };
    }
    {
        DimensionSlashSpawnScope spawnScope(shell, reinterpret_cast<byte8*>(&localSettings), tuning);
        CrimsonReversedCalls::SpawnJDCShl_sub_1401DC320(shell + 0x60);
    }
    CrimsonSDL::StartDimensionSlashFire(shell, reinterpret_cast<const float*>(&actorData.position),
        reinterpret_cast<const float*>(&position));
    PlayDimensionSlashCasterFlash(actorData, tuning);
    return true;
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

void SetAerialCleaveImpactMatrix(PlayerActorData& actorData, DarkslayerState& state) {
    auto& cfg = g_darkslayerAerialCleaveDebug;
    float offset[16];
    CrimsonUtil::BuildRootMatrix(offset, cfg.fxPosition, cfg.fxRotationDegrees);
    float landing[16];
    std::memcpy(landing, CrimsonFX::IdentityMatrix(), sizeof(landing));
    CrimsonReversedCalls::MatrixRotateY_sub_140030FC0(
        landing, landing, (float)(int16)actorData.rotation * (1.0f / 65536.0f) * 6.283185f);
    std::memcpy(&landing[12], &actorData.position, sizeof(float) * 3);
    CrimsonFX::MultiplyMatrix(state.aerialCleaveFxMatrix, offset, landing);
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

// Katana bone 2, same spot Vergil's JDC charge uses
float* GetBladeBoneMatrix(WeaponData& weapon) {
    auto* bones = weapon.weaponCDraw ? reinterpret_cast<Matrix44Ptr*>(weapon.weaponCDraw->bonesMatrixesPtr) : nullptr;
    return bones ? bones[0].matrix2 : nullptr;
}

// The sheath CDraw sits right after the blade one, scabbard bone 0
float* GetScabbardBoneMatrix(WeaponData& weapon) {
    auto* bones = reinterpret_cast<ModelData*>(weapon.sheathCDraw)->bonesMatrixesPtr;
    return bones ? bones[0].matrix1 : nullptr;
}

// Dante's right hand, bone 9
float* GetRightHandMatrix(PlayerActorData& actorData) {
    if (actorData.activeModelIndexMirror >= countof(actorData.newModelData)) {
        return nullptr;
    }
    auto* bones = actorData.newModelData[actorData.activeModelIndexMirror].bonesMatrixesPtr;
    return bones ? bones[0].matrix10 : nullptr;
}

void PlayBladeEfk(EffekseerHandle& handle, EffekseerRefHandle effect, WeaponData& weapon) {
    CrimsonFX::StopEfkEffect(handle);
    auto* boneMatrix = GetBladeBoneMatrix(weapon);
    if (!effect || !boneMatrix) {
        return;
    }
    handle = CrimsonEfk::PlayEffectAtMatrix(effect, boneMatrix, weapon.actorBaseAddr);
}

void PlayScabbardEfk(DarkslayerState& state, WeaponData& weapon) {
    CrimsonFX::StopEfkEffect(state.scabbardEfk);
    if (!CrimsonEfkPreload::darkslayer_ScabbardConstant_Handle) {
        return;
    }
    auto* boneMatrix = GetScabbardBoneMatrix(weapon);
    if (!boneMatrix) {
        return;
    }
    state.scabbardEfk = CrimsonEfk::PlayEffectAtMatrix(
        CrimsonEfkPreload::darkslayer_ScabbardConstant_Handle, boneMatrix, weapon.actorBaseAddr);
}

void ShowYamato(PlayerActorData& actorData, DarkslayerState& state, bool fade, bool fadeEfk = false) {
    state.styleFlashActive = false;
    if (state.yamatoState == DARKSLAYER_YAMATO_STATE::SHOWN ||
        state.yamatoState == DARKSLAYER_YAMATO_STATE::FADING_IN) {
        return;
    }
    state.yamatoState  = fade ? DARKSLAYER_YAMATO_STATE::FADING_IN : DARKSLAYER_YAMATO_STATE::SHOWN;
    state.fadeElapsed  = 0;
    state.fadeDuration = fade ? kFadeInSeconds : 0.0f;
    CrimsonFX::StopEfkEffect(state.fadeOutEfk);
    if (state.yamato) {
        PlayScabbardEfk(state, *reinterpret_cast<WeaponData*>(state.yamato));
    }
    if (state.yamato && fade && fadeEfk) {
        auto& weapon = *reinterpret_cast<WeaponData*>(state.yamato);
        PlayBladeEfk(state.fadeInEfk, CrimsonEfkPreload::darkslayer_FadeIn_Handle, weapon);
        if (state.fadeInEfk) {
            CrimsonEfk::SetPlaybackSpeed(state.fadeInEfk, kFadeInEfkSpeed);
        }
        // The blade only gets a world matrix once the game has updated it, so seed the effect from the actor.
        auto matrix = CrimsonFX::GetActorEffectMatrix(actorData);
        if (matrix && state.fadeInEfk) {
            CrimsonEfk::SetMatrix(state.fadeInEfk, (float*)matrix);
        }
    }
}

// Fade out only starts over the sheathe finishing, idle, aiming or still in the Darkslayer move
bool CanPlayFadeOut(PlayerActorData& actorData) {
    auto event = actorData.eventData[0].event;
    return event == ACTOR_EVENT::IDLE || event == ACTOR_EVENT::LOCK_ON ||
        (event == ACTOR_EVENT::ATTACK && IsDarkslayerAction(actorData.action));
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
    CrimsonFX::StopEfkEffect(state.scabbardEfk);
    if (state.yamato) {
        auto& weapon = *reinterpret_cast<WeaponData*>(state.yamato);
        CrimsonCDraw::ClearOverlay(GetBladeEffectBlock(weapon));
        CrimsonFX::StopEfkEffect(state.fadeOutEfk);
        if (weapon.actorBaseAddr) {
            auto& actorData = *reinterpret_cast<PlayerActorData*>(weapon.actorBaseAddr);
            if (CanPlayFadeOut(actorData)) {
                if (auto* scabbard = GetScabbardBoneMatrix(weapon)) {
                    CrimsonSDL::PlayDarkslayerMoveSfx(reinterpret_cast<byte8*>(&actorData),
                        CrimsonSDL::DARKSLAYER_MOVE_SFX::YAMATO_FADE_OUT, &scabbard[12],
                        s_yamatoFadeOutVolume);
                }
                auto* boneMatrix = GetBladeBoneMatrix(weapon);
                if (!boneMatrix || !CrimsonEfkPreload::darkslayer_FadeOut_Handle) {
                    return;
                }
                auto* hand = GetRightHandMatrix(actorData);
                float inv[16];
                if (hand && CrimsonFX::InvertMatrix(inv, hand)) {
                    CrimsonFX::MultiplyMatrix(state.fadeOutLocal, boneMatrix, inv);
                    std::memcpy(state.fadeOutMatrix, boneMatrix, sizeof(state.fadeOutMatrix));
                    state.fadeOutEfk = CrimsonEfk::PlayEffectAtMatrix(
                        CrimsonEfkPreload::darkslayer_FadeOut_Handle, state.fadeOutMatrix, weapon.actorBaseAddr);
                    state.fadeOutMeleeIndex = actorData.meleeWeaponIndex;
                }
            }
        }
    }
}

void EndAerialCleave(PlayerActorData& actorData, DarkslayerState& state) {
    if (!state.aerialCleave) {
        return;
    }
    auto* actorBaseAddr = reinterpret_cast<byte8*>(&actorData);
    state.aerialCleave = false;
    state.aerialCleavePub = 0;
    state.aerialCleaveFxAdvancePending = false;
    state.engineMove = false;
    state.currentMove = 0;
    state.bladePose = YAMATO_POSE::SHEATHED;
    SetBladeTip(state, true);
    EndAerialCleavePause(actorBaseAddr, state);
    CrimsonAnimation::RestoreArchive(actorBaseAddr, MOTION_GROUP_DANTE::REBELLION);
    RestoreAerialCleaveCollision(actorData);
    CrimsonCollisionDebug::ClearAerialCleavePreviews();
    CrimsonFX::StopEfkEffect(state.moveEfk);
}

bool IsYamatoVisible(PlayerActorData& actorData) {
    if (!activeConfig.Actor.enable || !IsDarkslayerActor(actorData)) {
        return false;
    }
    auto& state = GetState(actorData);
    return state.yamatoState != DARKSLAYER_YAMATO_STATE::HIDDEN;
}

void UpdateFade(PlayerActorData& actorData, DarkslayerState& state, float deltaTime) {
    if (state.yamatoState != DARKSLAYER_YAMATO_STATE::FADING_IN) {
        return;
    }
    state.fadeElapsed += deltaTime;
    if (state.fadeElapsed >= state.fadeDuration) {
        // The fade in efk runs at its own (slower) speed, so it plays out instead of ending with the blade fade
        state.yamatoState  = DARKSLAYER_YAMATO_STATE::SHOWN;
        state.fadeDuration = 0.0f;
    }
}

void UpdateFadeOut(PlayerActorData& actorData, DarkslayerState& state) {
    if (state.fadeOutEfk && actorData.meleeWeaponIndex != state.fadeOutMeleeIndex) {
        CrimsonFX::StopEfkEffect(state.fadeOutEfk);
    }
    if (state.fadeOutEfk) {
        if (auto* hand = GetRightHandMatrix(actorData)) {
            CrimsonFX::MultiplyMatrix(state.fadeOutMatrix, state.fadeOutLocal, hand);
        }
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
        ShowYamato(actorData, state, true, true);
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
        auto ravePub = CrimsonFX::PlayVanillaEffectPub(clip == Clip::RAVE_1 ? EffectId::RAVE_1 : EffectId::RAVE_2,
            CrimsonFX::StartYawEffectMatrix(actorData), actorData);
        if (!ravePub) {
            Log("Darkslayer: Rave %d slash allocation failed.", clip == Clip::RAVE_1 ? 1 : 2);
        }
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

// Vergil's normal air JDC gravity/inertia from ApplyJDCFlyingArc, without the Just Frame launch
void ApplyDimensionSlashAirArc(PlayerActorData& actorData) {
    auto& playerData = crimsonPlayer[actorData.newPlayerIndex];
    const float actionTimer = (actorData.newEntityIndex == ENTITY::MAIN)
        ? playerData.actionTimer
        : playerData.actionTimerClone;
    CrimsonReversedCalls::TriggerCPlayerGravity_sub_1401FB300(
        (uintptr_t)&actorData, actorData.inertiaRotation, 1.0f);
    if (actionTimer <= 0.02f) {
        actorData.verticalPullMultiplier = -1.5f;
        CrimsonReversedCalls::ApplyNewXInertiaCPl_sub_1401FD050((uintptr_t)&actorData, 1.7f, -0.03f);
    } else if (actionTimer <= 0.45f) {
        CrimsonReversedCalls::ApplyNewYInertiaCPl_sub_1401FD110((uintptr_t)&actorData, 1, 1.5f, -0.27f);
    } else if (actionTimer >= 0.62f) {
        actorData.verticalPullMultiplier = -1.5f;
    }
}

void ExecuteDimensionSlash(PlayerActorData& actorData, DarkslayerState& state) {
    UpdateDimensionSlashInvulnerability(actorData, state);
    if (actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {
        return;
    }
    const bool aerial = actorData.action == ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH;
    auto& tuning = GetDimensionSlashTuning(aerial);
    if (aerial) {
        ApplyDimensionSlashAirArc(actorData);
        if (actorData.verticalPull < 0.0f &&
            CrimsonReversedCalls::IsCPlGrounded_sub_1401E8470((uintptr_t)&actorData, actorData.verticalPull)) {
            RestoreDimensionSlashWindupRate(actorData, state);
            ClearDimensionSlashWindup(state);
            CrimsonReversedCalls::LandCPlayer_sub_1401E04A0((uintptr_t)&actorData);
            return;
        }
    }
    auto& recoverState = actorData.recoverState[0];
    if (recoverState != 0 && state.dimensionSlashCancelRemainingFrames > 0.0f) {
        const float speed = actorData.speed;
        if (std::isfinite(speed) && speed > 0.0f) {
            state.dimensionSlashCancelRemainingFrames =
                std::max(state.dimensionSlashCancelRemainingFrames - speed, 0.0f);
        }
    }
    switch (recoverState) {
    case 0: {
        RestoreDimensionSlashWindupRate(actorData, state);
        ClearDimensionSlashWindup(state);
        state.dimensionSlashAerial = aerial;
        if (!state.yamato) {
            Log("Darkslayer: couldn't create the Yamato for the Dimension Slash.");
        }
        CrimsonReversedCalls::CPlAddPermissions_sub_1401E0B60((uintptr_t)&actorData, PERMISSION::UPDATE);
        CrimsonReversedCalls::CPlSetFacing_sub_1401FAD70(
            (uintptr_t)&actorData, kFacingTurnSpeed, GetFacingFrames(actorData, 0x00), 0, 0);
        if (aerial) {
            CrimsonAnimation::SwapArchive(reinterpret_cast<byte8*>(&actorData),
                MOTION_GROUP_DANTE::DARKSLAYER, newJudgementCutAir_pl021_00_3,
                { ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH });
        }
        StartClip(actorData, Clip::DIMENSION_SLASH_WINDUP);
        if (aerial) {
            SampleDimensionSlashWindupRate(actorData, state, tuning);
        }
        CrimsonGameplay::ConsumeBackToForward(actorData);
        state.bladePose       = YAMATO_POSE::SHEATHED;
        state.sheathJointFlag = 0;
        state.currentMove     = actorData.action;
        recoverState++;
        break;
    }
    case 1: {
        if (!state.dimensionSlashWindupSampled) {
            state.dimensionSlashWindupSampled = true;
            const int frames = std::clamp(tuning.invulnFrames, kInvulnMin, kInvulnMax);
            if (frames > 0) {
                state.dimensionSlashInvulnActive = true;
                state.dimensionSlashInvulnRemainingFrames = static_cast<float>(frames);
                state.dimensionSlashInvulnOwner = reinterpret_cast<uintptr_t>(&actorData);
            }
            const int cancelFrames = std::clamp(tuning.cancelDelayFrames, kCancelDelayMin, kCancelDelayMax);
            state.dimensionSlashCancelRemainingFrames = static_cast<float>(cancelFrames);
        }
        CrimsonReversedCalls::CPlUpdateFacing_sub_1401FA450((uintptr_t)&actorData);
        ApplyDimensionSlashWindupRate(actorData, state);
        if (CrimsonReversedCalls::CPlUpdateMotion_sub_1401EF8E0((uintptr_t)&actorData) == 4) {
            StartClip(actorData, Clip::DIMENSION_SLASH_RELEASE);
            recoverState++;
        } else {
            CrimsonReversedCalls::CPlSetMoveFromRootMotion_sub_1401FC4F0(
                (uintptr_t)&actorData, static_cast<uint16>(actorData.rotation + 0x8000), 1.0f);
        }
        break;
    }
    case 2: {
        CrimsonReversedCalls::CPlUpdateFacing_sub_1401FA450((uintptr_t)&actorData);
        // The release cue can land in this tick's motion update, including at clip end.
        const bool cueBefore = actorData.weaponMotionState[6] == 1;
        const bool ended = CrimsonReversedCalls::CPlUpdateMotion_sub_1401EF8E0((uintptr_t)&actorData) == 4;
        const bool cueAfter = actorData.weaponMotionState[6] == 1;
        const bool cue = cueBefore || cueAfter;
        if (cue) {
            state.dimensionSlashShellSpawned = FireDimensionSlash(actorData);
            if (ended) {
                StartClip(actorData, Clip::DIMENSION_SLASH_RECOVERY);
                recoverState += 2;
            } else {
                recoverState++;
            }
        } else if (ended) {
            StartClip(actorData, Clip::DIMENSION_SLASH_RECOVERY);
            recoverState += 2;
        } else {
            CrimsonReversedCalls::CPlSetMoveFromRootMotion_sub_1401FC4F0(
                (uintptr_t)&actorData, actorData.rotation, 1.0f);
        }
        break;
    }
    case 3: {
        CrimsonReversedCalls::CPlUpdateFacing_sub_1401FA450((uintptr_t)&actorData);
        if (CrimsonReversedCalls::CPlUpdateMotion_sub_1401EF8E0((uintptr_t)&actorData) == 4) {
            StartClip(actorData, Clip::DIMENSION_SLASH_RECOVERY);
            recoverState++;
        } else {
            CrimsonReversedCalls::CPlSetMoveFromRootMotion_sub_1401FC4F0(
                (uintptr_t)&actorData, actorData.rotation, 1.0f);
        }
        break;
    }
    case 4: {
        if (CrimsonReversedCalls::CPlUpdateMotion_sub_1401EF8E0((uintptr_t)&actorData) == 4) {
            RestoreDimensionSlashWindupRate(actorData, state);
            ClearDimensionSlashWindup(state);
            CrimsonReversedCalls::CPlReturnToNeutral_sub_1401E0030((uintptr_t)&actorData, 5);
        } else {
            CrimsonReversedCalls::CPlSetMoveFromRootMotion_sub_1401FC4F0(
                (uintptr_t)&actorData, actorData.rotation, 1.0f);
        }
        break;
    }
    }

    if (IsDimensionSlashAction(actorData.action) &&
        actorData.eventData[0].event == ACTOR_EVENT::ATTACK) {
        // Walking needs the stick back to neutral since entry, not the held opening direction.
        if (actorData.leftStickRadius <= LEFT_STICK_DEADZONE) {
            state.dimensionSlashMovementArmed = true;
        }
        const uint32 cancelMask = static_cast<uint32>(PERMISSION::WALK_RUN) |
            static_cast<uint32>(PERMISSION::JUMP_ROLL) |
            static_cast<uint32>(PERMISSION::INTERACTION_STYLE_ATTACK);
        uint32 allowedMask = 0;
        if (IsDimensionSlashCancelOpen(state)) {
            allowedMask |= static_cast<uint32>(PERMISSION::JUMP_ROLL) |
                static_cast<uint32>(PERMISSION::INTERACTION_STYLE_ATTACK);
            if (state.dimensionSlashMovementArmed) {
                allowedMask |= static_cast<uint32>(PERMISSION::WALK_RUN);
            }
        }
        // Clip chunks can open cancel permissions early, only keep what the cast allows.
        actorData.permissions &= ~(cancelMask & ~allowedMask);
        if (allowedMask) {
            CrimsonReversedCalls::CPlAddPermissions_sub_1401E0B60((uintptr_t)&actorData, allowedMask);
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

bool PlayDimensionSlashJDCVFX(CPl021Shl02Actor& shlActorData, float& visualSpeed) {
    const auto effectHandle =
        CrimsonEfkPreload::darkslayer_MoveFx_Handle[CrimsonEfkPreload::DARKSLAYER_MOVE_FX::DIMENSION_SLASH];
    if (effectHandle == 0 || effectHandle == static_cast<EffekseerRefHandle>(-1)) {
        return false;
    }
    const auto handle = CrimsonEfk::PlayEffect(
        effectHandle, shlActorData.position.x, shlActorData.position.y, shlActorData.position.z, nullptr);
    if (handle < 0) {
        return false;
    }

    const bool matched = reinterpret_cast<uintptr_t>(&shlActorData) == s_dimensionSlashSpawningShell &&
        s_dimensionSlashSpawningTuning != nullptr;
    const auto& tuning = matched ? *s_dimensionSlashSpawningTuning : g_darkslayerDimensionSlashTuning;
    visualSpeed = ClipFinite(tuning.visualSpeed, kVisualSpeedMin, kVisualSpeedMax, 1.0f);
    if (visualSpeed != 1.0f) {
        CrimsonEfk::SetPlaybackSpeed(handle, visualSpeed);
    }
    if (&tuning == &g_darkslayerDimensionSlashAirTuning) {
        const float scale = ClipFinite(tuning.vfxScale, kVfxScaleMin, kVfxScaleMax,
            kAirDimensionSlashPreset.vfxScale);
        if (scale != 1.0f) {
            Effekseer::Matrix43 matrix;
            matrix.Scaling(scale, scale, scale);
            matrix.Value[3][0] = shlActorData.position.x;
            matrix.Value[3][1] = shlActorData.position.y;
            matrix.Value[3][2] = shlActorData.position.z;
            CrimsonEfk::SetMatrix(handle, matrix);
        }
    }
    return true;
}

// From the Dimension Slash JDC collision detour, plays the tuned impact shake once per cast.
void OnDimensionSlashImpact(CPl021Shl02Actor& shlActorData) {
    const auto pendingIt = s_dimensionSlashImpactPending.find(reinterpret_cast<uintptr_t>(&shlActorData));
    if (pendingIt == s_dimensionSlashImpactPending.end()) {
        return;
    }
    const auto pending = pendingIt->second;
    s_dimensionSlashImpactPending.erase(pendingIt);
    if (pending.owner == 0 || shlActorData.playerActorAddr != pending.owner) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(pending.owner);
    if (actorData.character != CHARACTER::DANTE) {
        return;
    }
    const uint8 cameraShake = activeCrimsonConfig.Camera.cameraShake;
    if (cameraShake == CAMERASHAKE::OFF ||
        (cameraShake == CAMERASHAKE::ONLY_IN_SINGLE_PLAYER_CAM && g_isMPCamActive)) {
        return;
    }
    CrimsonSplitscreen::PlayScaledWeaponScreenShake(actorData, 9, pending.strength);
}

DamageData* GetDimensionSlashDamageData(uintptr_t shellBase, const DamageData& stock) {
    if (!CrimsonDetours::g_DimensionSlashDamageHookReady) {
        return nullptr;
    }
    if (shellBase == 0 || shellBase != s_dimensionSlashSpawningShell ||
        !s_dimensionSlashSpawningTuning || !EnsureDimensionSlashTuningInitialized()) {
        return nullptr;
    }

    const auto& tuning = *s_dimensionSlashSpawningTuning;
    const float styleMeterDefault = &tuning == &g_darkslayerDimensionSlashAirTuning
        ? kAirDimensionSlashPreset.styleMeterIncrease
        : kStyleMeterDefault;
    DamageData edited = stock;
    edited.dmgValue          = ClipFinite(tuning.damage, kDamageMin, kDamageMax, stock.dmgValue);
    edited.displacement      = ClipFinite(tuning.displacement, kDisplacementMin, kDisplacementMax, stock.displacement);
    edited.angle             = ClipFinite(tuning.angle, kAngleMin, kAngleMax, stock.angle);
    edited.attackReactionIdx = (tuning.reaction == 4 || tuning.reaction == 6)
        ? static_cast<uint32_t>(tuning.reaction) : stock.attackReactionIdx;
    edited.hitStopDuration   = ClipFinite(tuning.hitStopDuration, kHitStopMin, kHitStopMax, stock.hitStopDuration);
    edited.styleMeterIncrease = ClipFinite(tuning.styleMeterIncrease, kStyleMeterMin, kStyleMeterMax,
        styleMeterDefault);
    if (std::memcmp(&edited, &stock, sizeof(DamageData)) == 0) {
        return nullptr;
    }

    static std::deque<DamageData> s_dimensionSlashDamageSnapshots;
    for (auto& snapshot : s_dimensionSlashDamageSnapshots) {
        if (std::memcmp(&snapshot, &edited, sizeof(DamageData)) == 0) {
            return &snapshot;
        }
    }
    s_dimensionSlashDamageSnapshots.push_back(edited);
    return &s_dimensionSlashDamageSnapshots.back();
}

bool ShouldBlockIncomingHit(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return false;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsDarkslayerActor(actorData)) {
        return false;
    }
    auto& state = GetState(actorData);
    if (!state.dimensionSlashInvulnActive || state.dimensionSlashInvulnRemainingFrames <= 0.0f ||
        state.dimensionSlashInvulnOwner != reinterpret_cast<uintptr_t>(actorBaseAddr) ||
        state.ownerPlayerIndex != actorData.newPlayerIndex ||
        state.ownerCharacterIndex != actorData.newCharacterIndex ||
        state.ownerEntityIndex != actorData.newEntityIndex) {
        return false;
    }
    return IsDimensionSlashAction(actorData.action) &&
        actorData.eventData[0].event == ACTOR_EVENT::ATTACK;
}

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

// BUSY checks run before the neutral path; FLAG_FROM_NEUTRAL records route around them once open, or buffer while closed.
DimensionSlashCancelRoute GetDimensionSlashCancelRoute(PlayerActorData& actorData, const MoveRecord& record) {
    if (!IsDimensionSlashAttack(actorData)) {
        return DimensionSlashCancelRoute::Native;
    }
    if (!IsDimensionSlashCancelRecord(record)) {
        return DimensionSlashCancelRoute::Native;
    }
    if (IsDimensionSlashAction(record.action)) {
        return DimensionSlashCancelRoute::Skip;
    }
    auto& state = GetState(actorData);
    if (!IsDimensionSlashOwnedState(actorData, state)) {
        return DimensionSlashCancelRoute::Native;
    }
    const bool fromNeutral = (record.flags & MOVE_RECORD::FLAG_FROM_NEUTRAL) != 0;
    if (!IsDimensionSlashCancelOpen(state)) {
        return fromNeutral && actorData.bufferedAction == 0
            ? DimensionSlashCancelRoute::Buffer
            : DimensionSlashCancelRoute::Skip;
    }
    if (fromNeutral) {
        return DimensionSlashCancelRoute::Neutral;
    }
    return DimensionSlashCancelRoute::Native;
}

bool IsDarkslayerAction(uint8 action) {
    return action >= ACTION_DANTE::DARKSLAYER_COMBO_PART_1 && action <= ACTION_DANTE::DARKSLAYER_AERIAL_CLEAVE;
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
    state.aerialCleave     = false;
    state.aerialCleavePub  = 0;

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
    state.aerialCleave     = false;
    state.aerialCleavePub  = 0;
}

// From the PlayAnimation_sub_1401EFB90 detour before the native call.
void OnPlayAnimation(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsDarkslayerActor(actorData)) {
        return;
    }
    auto& state = GetState(actorData);
    if (state.dimensionSlashWindupRetimeOwner != reinterpret_cast<uintptr_t>(actorBaseAddr)) {
        return;
    }
    RestoreDimensionSlashWindupRate(actorData, state);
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

    if (actorData.action != ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH ||
        actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {
        RestoreDimensionSlashWindupRate(actorData, state);
    }

    // Cancel and shell-spawn state only belongs to the running Dimension Slash
    if (!IsDimensionSlashAction(actorData.action)) {
        ClearDimensionSlashWindup(state);
    }

    if (!state.yamato && !IsActive(actorData)) {
        return;
    }
    if (state.yamato && !ValidateYamato(actorData, state)) {
        return;
    }

    UpdateFade(actorData, state, deltaTime);
    UpdateFadeOut(actorData, state);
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
            state.engineMove     = false;
            state.pendingMoveSfx = -1;
            EndAerialCleave(actorData, state);
            return;
        }
    }

    if (state.aerialCleave && (actorData.action != ACTION_DANTE::REBELLION_HELM_BREAKER ||
        actorData.eventData[0].event != ACTOR_EVENT::ATTACK)) {
        EndAerialCleave(actorData, state);
        if (!state.styleFlashActive && !(IsDarkslayerAction(actorData.action) &&
            actorData.eventData[0].event == ACTOR_EVENT::ATTACK)) {
            HideYamato(state);
        }
    }

    if (state.engineMove) {
        bool running = actorData.action == ACTION_DANTE::REBELLION_STINGER_LEVEL_1 ||
            actorData.action == ACTION_DANTE::REBELLION_STINGER_LEVEL_2 ||
            actorData.action == ACTION_DANTE::REBELLION_STINGER_LEAP;
        if (state.aerialCleave) {
            running = actorData.action == ACTION_DANTE::REBELLION_HELM_BREAKER;
        }
        if (running) {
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

static void UpdateMoveTable(byte8* actorBaseAddr) {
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
        for (uint8 action = ACTION_DANTE::DARKSLAYER_COMBO_PART_1; action <= ACTION_DANTE::DARKSLAYER_AERIAL_CLEAVE; action++) {
            if (IsDimensionSlashAction(action)) {
                continue;
            }
            actorData.activeExpertise[action >> 5] |= 1u << (action & 0x1F);
        }
    }
    const uint8 dimensionSlash    = ACTION_DANTE::DARKSLAYER_DIMENSION_SLASH;
    const uint8 airDimensionSlash = ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH;
    const bool dimensionAllowed   = active && CrimsonDetours::g_DarkslayerJdcSettingsHooksReady &&
        actorData.lockOn && actorData.newPlayerIndex < PLAYER_COUNT &&
        CrimsonGameplay::IsBackToForward(actorData) && File_staticFiles[pl021][11] != nullptr &&
        !HasActiveDimensionSlash(actorData);
    const bool inAir              = (actorData.state & STATE::IN_AIR) != 0;
    auto setDimensionExpertise    = [&](uint8 action, bool ready) {
        const byte32 mask = 1u << (action & 0x1F);
        auto& expertise   = actorData.activeExpertise[action >> 5];
        if (ready) {
            expertise |= mask;
        } else {
            expertise &= ~mask;
        }
    };
    setDimensionExpertise(dimensionSlash, dimensionAllowed && !inAir);
    setDimensionExpertise(airDimensionSlash, dimensionAllowed && inAir && s_dimensionSlashAirEnabled);
}

uint8 TriggerMoves(byte8* actorBaseAddr, uint8(__fastcall* trampoline)(byte8*)) {
    UpdateMoveTable(actorBaseAddr);
    if (!actorBaseAddr) {
        return CrimsonGameplay::TriggerDirectionalMoves(actorBaseAddr, trampoline);
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsDimensionSlashAttack(actorData)) {
        return CrimsonGameplay::TriggerDirectionalMoves(actorBaseAddr, trampoline);
    }
    auto& state = GetState(actorData);
    if (!CrimsonDetours::g_DimensionSlashCancelHookReady || !IsDimensionSlashOwnedState(actorData, state) ||
        IsDimensionSlashCancelOpen(state)) {
        return CrimsonGameplay::TriggerDirectionalMoves(actorBaseAddr, trampoline);
    }
    // Selector guard at +39D0 only lets BUFFER/EXECUTE records through, permissions stay locked.
    auto& policy = actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::MELEE_ATTACK];
    const uint32 originalPolicy = policy;
    policy = NEXT_ACTION_REQUEST_POLICY::BUFFER;
    const uint8 result = CrimsonGameplay::TriggerDirectionalMoves(actorBaseAddr, trampoline);
    if (result == 0 && IsDimensionSlashAttack(actorData)) {
        policy = originalPolicy;
    }
    return result;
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
    // Chaining into another attack can reach the moves controller before Update sees Cleave end.
    EndAerialCleave(actorData, state);
    if (actorData.action == ACTION_DANTE::DARKSLAYER_AERIAL_CLEAVE) {
        // The engine's Helm Breaker keeps its dive, inertia and landing; only the action and its clip change.
        actorData.action = ACTION_DANTE::REBELLION_HELM_BREAKER;
        CrimsonAnimation::SwapArchive(actorBaseAddr, MOTION_GROUP_DANTE::REBELLION, newDarkslayerAerialCleave_pl000_00_3,
            { ACTION_DANTE::REBELLION_HELM_BREAKER });
        state.engineMove                    = true;
        state.aerialCleave                  = true;
        state.aerialCleaveClipChecked       = false;
        state.aerialCleaveFxPlayed          = false;
        state.aerialCleaveFxAdvancePending  = false;
        state.aerialCleaveSheathFxPlayed    = false;
        state.aerialCleaveSheathSoundPlayed = false;
        state.aerialCleaveWindupStarted     = false;
        state.aerialCleaveWindupDone        = false;
        state.aerialCleaveSeekedStage       = -1;
        state.aerialCleaveStage             = -1;
        state.aerialCleavePub               = 0;
        state.bladePose                     = YAMATO_POSE::SHEATHED;
        state.currentMove                   = actorData.action;
        if (ValidateYamato(actorData, state)) {
            ShowYamato(actorData, state, state.yamatoState == DARKSLAYER_YAMATO_STATE::HIDDEN);
        }
        // A freeze left running from the last cleave would hold the actor in place
        EndAerialCleavePause(actorBaseAddr, state);
        g_darkslayerAerialCleaveDebug.liveFrame = -1.0f;
        StartAerialCleaveCollision(actorData);
        return false;
    }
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
    case ACTION_DANTE::DARKSLAYER_DIMENSION_SLASH:
    case ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH:
        ExecuteDimensionSlash(actorData, state);
        break;
    default:
        CrimsonReversedCalls::CPlReturnToNeutral_sub_1401E0030((uintptr_t)&actorData, 5);
        break;
    }
    state.currentMove = actorData.action;
    return true;
}

// From the moves controller detour, right after the original call.
void AfterMovesController(byte8* actorBaseAddr, int64 movePart) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (actorData.character != CHARACTER::DANTE || actorData.newPlayerIndex >= PLAYER_COUNT) {
        return;
    }
    auto& state = GetState(actorData);
    if (!state.aerialCleave || actorData.action != ACTION_DANTE::REBELLION_HELM_BREAKER) {
        return;
    }
    auto& recoverState = actorData.recoverState[0];
    if (movePart == 1 && recoverState >= 1 && !state.aerialCleaveClipChecked) {
        state.aerialCleaveClipChecked = true;
        // Only clip 0xA is ours, the high-up variants would play vanilla Helm Breaker
        uint16 variant;
        std::memcpy(&variant, &actorData.recoverState[0xC], sizeof(variant));
        if (variant != 0) {
            CrimsonReversedCalls::PlayAnimation_sub_1401EFB90(
                (uintptr_t)&actorData, MOTION_GROUP_DANTE::REBELLION, 0xA, -1.0f, 0xFF, 0, 0);
            variant = 0;
            std::memcpy(&actorData.recoverState[0xC], &variant, sizeof(variant));
        }
    }

    auto& motion = actorData.motionData[0];
    if (motion.group != MOTION_GROUP_DANTE::REBELLION || motion.index != 0xA) {
        return;
    }
    auto& cfg   = g_darkslayerAerialCleaveDebug;
    float frame = CrimsonAnimation::GetMotionFrame(actorBaseAddr);
    RetimeAerialCleaveChunks(actorBaseAddr, cfg.windupFrames);
    int stage   = -1;
    if (frame >= cfg.sheathedFrame) {
        stage = 2;
    } else if (frame >= cfg.sheathPoseFrame) {
        stage = 1;
    } else if (frame >= cfg.drawFrame) {
        stage = 0;
    }
    float prevFrame         = cfg.liveFrame;
    cfg.liveFrame           = frame;
    cfg.liveStage           = stage;
    state.aerialCleaveStage = (int8)stage;

    // The GUI arms pauseState 1, the clip stops when it crosses pauseFrame. Armed past it waits for the next cleave
    if (cfg.pauseState == 1 && prevFrame < cfg.pauseFrame && frame >= cfg.pauseFrame) {
        state.aerialCleavePausePosition = actorData.position;
        cfg.pauseState = 3;
    } else if (cfg.pauseState == 2) {
        state.aerialCleavePausePosition = actorData.position;
        cfg.pauseState = 3;
    } else if (cfg.pauseState == 4) {
        CrimsonAnimation::SetMotionPaused(actorBaseAddr, false);
        PauseYamatoMotion(state, false);
        cfg.pauseState = 0;
    }
    if (cfg.pauseState == 3) {
        // The dive's pull keeps running while paused, so the actor stays where the freeze landed
        actorData.position       = state.aerialCleavePausePosition;
        actorData.horizontalPull = 0.0f;
        actorData.verticalPull   = 0.0f;
        CrimsonAnimation::SetMotionPaused(actorBaseAddr, true);
        PauseYamatoMotion(state, true);
    }

    // Helm Breaker's state 1 runs the gravity and waits for the chunk that kicks off the dive
    if (cfg.windupFrames > 0 && cfg.pauseState != 3 && recoverState == 1) {
        if (frame < (float)cfg.windupFrames) {
            if (!state.aerialCleaveWindupStarted) {
                state.aerialCleaveWindupStarted = true;
                actorData.verticalPull          = cfg.windupPull;
            }
            actorData.verticalPullMultiplier = cfg.windupPullMultiplier;
            if (actorData.verticalPull < 0.0f) {
                actorData.verticalPull = 0.0f;
            }
            // The game resets this multiplier on every clip change
            actorData.motionSpeedMultiplier = cfg.windupSpeed;
            actorData.motionSpeed           = actorData.speed * cfg.windupSpeed;
        } else if (!state.aerialCleaveWindupDone) {
            state.aerialCleaveWindupDone    = true;
            actorData.motionSpeedMultiplier = 1.0f;
            actorData.motionSpeed           = actorData.speed;
            // Back to what Helm Breaker's state 0 seeds (charSettings +0x60 / +0x64), so the descent plays like vanilla
            if (auto settings = actorData.actionData[5]) {
                CrimsonReversedCalls::ApplyNewYInertiaCPl_sub_1401FD110((uintptr_t)&actorData, 1,
                    *reinterpret_cast<float*>(settings + 0x60), *reinterpret_cast<float*>(settings + 0x64));
            }
        }
    }

    UpdateAerialCleaveCollision(actorData, state);
    if (!s_aerialCleaveRecords.empty() && actorData.collisionData.recordTable == s_aerialCleaveRecords.data()) {
        UpdateAerialCleaveDiveSlots(actorData, frame);
    }
    if (cfg.pauseState == 3) {
        SubmitAerialCleaveCollisionPreviews(actorData);
    } else {
        CrimsonCollisionDebug::ClearAerialCleavePreviews();
    }

    if (stage < 0) {
        state.bladePose = YAMATO_POSE::SHEATHED;
        SetBladeTip(state, true);
    } else {
        auto& stageCfg  = cfg.stages[stage];
        state.bladePose = (uint8)stageCfg.pose;
        SetBladeTip(state, stageCfg.hideTip);
        if (stageCfg.seekFrame >= 0 && state.aerialCleaveSeekedStage != (int8)stage && state.yamato) {
            CrimsonReversedCalls::SetMotion_sub_14005A290((uintptr_t)state.yamato + kWeaponMotionPart, 0,
                (uint32)stageCfg.pose, (int16)stageCfg.seekFrame, 0xFF, 0, 0);
            state.aerialCleaveSeekedStage = (int8)stage;
        }
    }

    // Fast-forward after the first update, the slash effect has a slow lead-in.
    if (state.aerialCleaveFxAdvancePending && state.aerialCleavePub) {
        if (CrimsonFX::AdvanceVanillaEffectPub(state.aerialCleavePub, cfg.fxAdvanceFrames)) {
            state.aerialCleaveFxAdvancePending = false;
        }
    }

    // Helm Breaker enters state 3 after landing, not when the dive clip reaches its hold frame.
    if (movePart == 1 && recoverState == 3 && !state.aerialCleaveFxPlayed) {
        state.aerialCleaveFxPlayed = true;
        SetAerialCleaveImpactMatrix(actorData, state);
        CrimsonSDL::PlayDarkslayerMoveSfx(actorBaseAddr, CrimsonSDL::DARKSLAYER_MOVE_SFX::STINGER,
            &state.aerialCleaveFxMatrix[12]);
        if (cfg.playVanillaFx) {
            state.aerialCleavePub = CrimsonFX::PlayVanillaEffectPub(
                EffectId::UPPER_SLASH, state.aerialCleaveFxMatrix, actorData);
            state.aerialCleaveFxAdvancePending = state.aerialCleavePub != 0 && cfg.fxAdvanceFrames > 0.0f;
        }
        auto efkHandle = CrimsonEfkPreload::darkslayer_MoveFx_Handle[CrimsonEfkPreload::DARKSLAYER_MOVE_FX::AERIAL_CLEAVE];
        if (cfg.playEfkFx && efkHandle) {
            CrimsonFX::StopEfkEffect(state.moveEfk);
            state.moveEfk = CrimsonEfk::PlayEffectAtMatrix(efkHandle, state.aerialCleaveFxMatrix, &actorData);
        }
    }

    if (cfg.sheathFxFrame >= 0.0f && frame >= cfg.sheathFxFrame && !state.aerialCleaveSheathFxPlayed) {
        state.aerialCleaveSheathFxPlayed = true;
        CrimsonFX::PlayVanillaEffect(EffectId::SLASH, GetYamatoSlashMatrix(state), actorData);
    }
    if (cfg.sheathSoundFrame >= 0.0f && frame >= cfg.sheathSoundFrame && !state.aerialCleaveSheathSoundPlayed) {
        state.aerialCleaveSheathSoundPlayed = true;
        // Combo 3's sheath click, Yamato sound type 11 index 2
        CrimsonReversedCalls::PlaySFXWithPos_ByType_sub_140339930(
            CrimsonReversedCalls::GetSFXContext(), 2, (uintptr_t)&actorData.position, 11);
        AwardStyleFlash(actorData);
    }
}

bool GetEffectAlive(PlayerActorData& actorData, uintptr_t pub, bool& alive) {
    if (actorData.character != CHARACTER::DANTE || actorData.newPlayerIndex >= PLAYER_COUNT ||
        actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {
        return false;
    }
    auto& state = GetState(actorData);
    if (!state.aerialCleave || !pub || pub != state.aerialCleavePub) {
        return false;
    }
    alive = true;
    return true;
}

static bool GetAerialCleaveDamageRow(const PlayerActorData& actorData, const DamageData* damageData, bool& isImpact) {
    auto dive   = reinterpret_cast<const DamageData*>(appBaseAddr + damageDataOffsets.rebellionHelmBreakerDive);
    auto impact = reinterpret_cast<const DamageData*>(appBaseAddr + damageDataOffsets.rebellionHelmBreakerImpact);
    if (damageData == dive) {
        isImpact = false;
        return true;
    }
    if (damageData == impact) {
        isImpact = true;
        return true;
    }
    auto table = reinterpret_cast<const DamageData*>(actorData.collisionData.damageTable);
    if (!table || (damageData != table + kAerialCleaveDiveDamage && damageData != table + kAerialCleaveImpactDamage)) {
        return false;
    }
    isImpact = damageData == table + kAerialCleaveImpactDamage;
    return true;
}

// From the damage calculation detour, the Helm Breaker's dive and landing rows are the only ones it touches.
bool AdjustDamage(PlayerActorData& actorData, DamageData* original, DamageData& out) {
    if (!original || actorData.character != CHARACTER::DANTE || actorData.newPlayerIndex >= PLAYER_COUNT) {
        return false;
    }
    auto& state = GetState(actorData);
    if (!state.aerialCleave) {
        return false;
    }
    bool isImpact;
    if (!GetAerialCleaveDamageRow(actorData, original, isImpact)) {
        return false;
    }
    auto& cfg = g_darkslayerAerialCleaveDebug;
    out.dmgValue *= cfg.damageScale;
    if (isImpact) {
        out.knockbackAnimation = (uint32)cfg.impactKnockbackAnimation;
        out.angle              = cfg.impactAngle;
        out.knockbackUnk3      = cfg.impactKnockbackUnk3;
        out.knockbackImpact    = cfg.impactKnockbackImpact;
    }
    return true;
}

bool IsYamatoMeleeHit(PlayerActorData& actorData, const DamageData* damageData) {
    if (!damageData || !IsDarkslayerActor(actorData)) {
        return false;
    }
    for (uint32 index = 0; index < kYamatoDamageCount; index++) {
        if (damageData == &s_yamatoDamage[index]) {
            return true;
        }
    }
    auto& state = GetState(actorData);
    if (!state.engineMove || actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {
        return false;
    }
    if (!state.aerialCleave) {
        return actorData.action == ACTION_DANTE::REBELLION_STINGER_LEVEL_1 ||
            actorData.action == ACTION_DANTE::REBELLION_STINGER_LEVEL_2 ||
            actorData.action == ACTION_DANTE::REBELLION_STINGER_LEAP;
    }
    if (actorData.action != ACTION_DANTE::REBELLION_HELM_BREAKER) {
        return false;
    }
    bool isImpact = false;
    return GetAerialCleaveDamageRow(actorData, damageData, isImpact);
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

void InitRaveEffects(CEfcPub_t* pub) {
    CrimsonReversedCalls::CEfcPub_Init_sub_14008DBB0(pub);
    if (!pub || (pub->kind != EffectId::RAVE_1 && pub->kind != EffectId::RAVE_2)) {
        return;
    }
    if (!pub->owner || pub->owner->character != CHARACTER::DANTE) {
        return;
    }
    auto applyColor = [](CValue_t* effect, const float* color) {
        effect->colorMode = 2;
        const uint32 rgb = ImGui::ColorConvertFloat4ToU32(ImVec4(
            color[0], color[1], color[2], 1.0f)) & 0x00FFFFFFu;
        effect->color = (effect->color & 0xFF000000) | rgb;
    };

    auto* slash = pub->firstEffect;
    const uint16 expectedIndex = pub->kind == EffectId::RAVE_1 ? 0x3A9 : 0x3AA;
    if (!slash) {
        Log("Darkslayer: Rave slash allocation failed.");
    } else if (slash->group != 3 || slash->index != expectedIndex) {
        Log("Darkslayer: Rave slash was not the expected CValue.");
    } else {
        applyColor(slash, s_raveSlashColor);
    }

    if (pub->kind != EffectId::RAVE_1) {
        return;
    }
    // Rave 1's standalone flash, slot 1, the game picks the index by costume
    auto* flash = pub->secondEffect;
    if (!flash) {
        Log("Darkslayer: Rave flash allocation failed.");
    } else if (flash->group != 3 ||
               (flash->index != 0x3E6 && flash->index != 0x40D && flash->index != 0x40E)) {
        Log("Darkslayer: Rave flash was not the expected CValue.");
    } else {
        applyColor(flash, s_raveFlashColor);
    }
}

void OnActorsCleared() {
    CrimsonCollisionDebug::ClearAerialCleavePreviews();
    CrimsonSDL::DiscardPendingDimensionSlashCasts();
    s_dimensionSlashImpactPending.clear();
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
            CrimsonFX::StopEfkEffect(state->fadeOutEfk);
            CrimsonFX::StopEfkEffect(state->scabbardEfk);
            state->fadeInEfk   = 0;
            state->moveEfk     = 0;
            ClearDimensionSlashWindup(*state);
            state->aerialCleave    = false;
            state->aerialCleavePub = 0;
        }
    }
}

// The effect tables are capped and our Yamato only loads its effects on the first Darkslayer move, by then
// enemies have filled them. Vergil's Yamato gets in at spawn, so we do the same. Already registered ids are skipped.
void OnActorsSpawned() {
    if (!IsEnabled()) {
        return;
    }
    bool hasDante = false;
    old_for_each(uint64, actorIndex, 2, g_playerActorBaseAddrs.count) {
        auto actorBaseAddr = g_playerActorBaseAddrs[actorIndex];
        if (!actorBaseAddr) {
            continue;
        }
        auto* actorData = reinterpret_cast<PlayerActorData*>(actorBaseAddr);
        if (actorData->character == CHARACTER::DANTE) {
            hasDante = true;
            break;
        }
    }
    if (!hasDante) {
        return;
    }
    byte8* archive = File_staticFiles[plwp_newvergilsword][7];
    if (!archive) {
        return;
    }
    CrimsonReversedCalls::EffectArchiveLoadFile_sub_1402C04C0(archive, 1);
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
    EndAerialCleave(actorData, *state);
    HideYamato(*state);
    return false;
}

bool IsYamatoShown(PlayerActorData& actorData) {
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
    if (!IsYamatoVisible(actorData)) {
        return false;
    }
    if (weapon->weapon >= MELEE_WEAPON_COUNT_DANTE) {
        return false;
    }
    auto meleeIndex = actorData.meleeWeaponIndex;
    if (meleeIndex >= MELEE_WEAPON_COUNT_DANTE) {
        return false;
    }
    // Yamato owns the hand, so the melee weapon goes to the back and stays drawn there.
    swap    = true;
    visible = actorData.newWeapons[meleeIndex] == weapon->weapon;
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
    if (state->currentMove != 0 && (IsDarkslayerAction(actorData.action) || state->aerialCleave)) {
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
    // The game owns parentMatrix and re-seeds it every frame, so a live one gets written in place and only
    // a null or the shared identity matrix gets swapped for our buffer
    if (auto* anchor = weapon.anchors[0]) {
        auto& cfg = g_darkslayerAerialCleaveDebug;
        int stage = state->aerialCleaveStage;
        bool keys = state->aerialCleave && stage == 1 && cfg.sheathKeys &&
            state->bladePose == (uint8)cfg.stages[1].pose;
        bool override = state->aerialCleave && stage >= 0 && stage < 3 && cfg.stages[stage].overrideRoot &&
            state->bladePose == (uint8)cfg.stages[stage].pose;
        if (override || keys) {
            float* target = anchor->parentMatrix;
            if (!target || target == CrimsonFX::IdentityMatrix() || target == state->aerialCleaveRootMatrix) {
                target = state->aerialCleaveRootMatrix;
            }
            if (keys) {
                float start[16];
                float end[16];
                CrimsonUtil::BuildRootMatrix(start, cfg.keyPosition[0], cfg.keyRotationDegrees[0]);
                CrimsonUtil::BuildRootMatrix(end, cfg.keyPosition[1], cfg.keyRotationDegrees[1]);
                float t = 0.0f;
                if (cfg.pauseState == 3 && cfg.editKey >= 0) {
                    t = cfg.editKey == 1 ? 1.0f : 0.0f;
                } else {
                    float span  = cfg.sheathKeyEndFrame - cfg.sheathPoseFrame;
                    float frame = cfg.liveFrame;
                    t = span > 0.0f ? std::clamp((frame - cfg.sheathPoseFrame) / span, 0.0f, 1.0f) : 1.0f;
                    if (cfg.sheathKeysSmooth) {
                        t = t * t * (3.0f - 2.0f * t);
                    }
                }
                CrimsonUtil::QuatToMat(
                    CrimsonUtil::QuatSlerp(CrimsonUtil::MatToQuat(start), CrimsonUtil::MatToQuat(end), t), target);
                target[12] = start[12] + (end[12] - start[12]) * t;
                target[13] = start[13] + (end[13] - start[13]) * t;
                target[14] = start[14] + (end[14] - start[14]) * t;
            } else {
                CrimsonUtil::BuildRootMatrix(target, cfg.stages[stage].position, cfg.stages[stage].rotationDegrees);
            }
            anchor->parentMatrix = target;
        } else if (anchor->parentMatrix == state->aerialCleaveRootMatrix) {
            anchor->parentMatrix = CrimsonFX::IdentityMatrix();
        }
    }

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

    if (auto* boneMatrix = GetBladeBoneMatrix(weapon)) {
        if (state->fadeInEfk) {
            CrimsonEfk::SetMatrix(state->fadeInEfk, boneMatrix);
        }
    }
    // Restarted whenever it ends or never got the sheath bones, while the sword is out
    if (state->yamatoState != DARKSLAYER_YAMATO_STATE::HIDDEN &&
        (!state->scabbardEfk || !CrimsonEfk::IsPlaying(state->scabbardEfk))) {
        PlayScabbardEfk(*state, weapon);
    }
    if (state->scabbardEfk) {
        if (auto* scabbard = GetScabbardBoneMatrix(weapon)) {
            CrimsonEfk::SetMatrix(state->scabbardEfk, scabbard);
        }
    }
}

void AerialCleaveDebugWindow(bool& open) {
	if (!open) {
		return;
	}
	auto& cleaveDebug = g_darkslayerAerialCleaveDebug;
	ImGui::SetNextWindowSize(ImVec2(520, 640), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Darkslayer Aerial Cleave", &open)) {
		ImGui::SetWindowFontScale(CrimsonGUI::scaleFactorY);

		ImGui::Text("Live: frame %.1f   stage %d", cleaveDebug.liveFrame, cleaveDebug.liveStage);
		ImGui::Separator();

		ImGui::TextUnformatted("Windup");
		ImGui::PushItemWidth(200);
		ImGui::InputInt("Windup frames (shifts the game's chunks)", &cleaveDebug.windupFrames);
		if (cleaveDebug.windupFrames < 0) {
			cleaveDebug.windupFrames = 0;
		} else if (cleaveDebug.windupFrames > 60) {
			cleaveDebug.windupFrames = 60;
		}
		ImGui::DragFloat("Windup animation speed", &cleaveDebug.windupSpeed, 0.01f, 0.05f, 3.0f, "%.2f");
		ImGui::DragFloat("Windup vertical pull", &cleaveDebug.windupPull, 0.05f, -10.0f, 10.0f, "%.2f");
		ImGui::DragFloat("Windup vertical pull multiplier", &cleaveDebug.windupPullMultiplier, 0.01f, -2.0f, 2.0f, "%.3f");
		ImGui::PopItemWidth();
		ImGui::TextDisabled("Windup frames apply from the next cleave.");
		ImGui::Separator();

		ImGui::TextUnformatted("Phase transitions (clip frames)");
		ImGui::PushItemWidth(200);
		ImGui::DragFloat("Draw -> stage 0", &cleaveDebug.drawFrame, 0.5f, 0.0f, 200.0f, "%.1f");
		ImGui::DragFloat("Sheath pose -> stage 1", &cleaveDebug.sheathPoseFrame, 0.5f, 0.0f, 200.0f, "%.1f");
		ImGui::DragFloat("Sheathed -> stage 2", &cleaveDebug.sheathedFrame, 0.5f, 0.0f, 200.0f, "%.1f");
		ImGui::PopItemWidth();
		ImGui::Separator();

		auto stageEditor = [](DarkslayerAerialCleaveStage& stageCfg) {
			ImGui::PushItemWidth(260);
			ImGui::InputInt("Pose", &stageCfg.pose, 1, 1, ImGuiInputTextFlags_CharsHexadecimal);
			ImGui::SameLine();
			ImGui::Text("(0x%02X)", stageCfg.pose);
			ImGui::InputInt("Seek frame (-1 = game)", &stageCfg.seekFrame);
			ImGui::Checkbox("Hide tip", &stageCfg.hideTip);
			ImGui::Checkbox("Override root (position/rotation)", &stageCfg.overrideRoot);
			ImGui::DragFloat3("Position XYZ", stageCfg.position, 0.05f, -100.0f, 100.0f, "%.3f");
			ImGui::DragFloat3("Rotation XYZ (deg)", stageCfg.rotationDegrees, 0.5f, -360.0f, 360.0f, "%.1f");
			ImGui::PopItemWidth();
			if (ImGui::Button("Rot 0")) {
				stageCfg.rotationDegrees[0] = stageCfg.rotationDegrees[1] = stageCfg.rotationDegrees[2] = 0.0f;
			}
			ImGui::SameLine();
			if (ImGui::Button("Pos 0")) {
				stageCfg.position[0] = stageCfg.position[1] = stageCfg.position[2] = 0.0f;
			}
		};
		const char* stageNames[3] = { "Stage 0: Draw", "Stage 1: Sheath", "Stage 2: Sheathed" };
		for (int s = 0; s < 3; s++) {
			ImGui::PushID(s);
			if (ImGui::CollapsingHeader(stageNames[s], ImGuiTreeNodeFlags_DefaultOpen)) {
				stageEditor(cleaveDebug.stages[s]);
			}
			ImGui::PopID();
		}
		ImGui::Separator();

		ImGui::TextUnformatted("Stage 1 keyframes");
		ImGui::Checkbox("Use keys", &cleaveDebug.sheathKeys);
		ImGui::SameLine();
		ImGui::Checkbox("Smooth", &cleaveDebug.sheathKeysSmooth);
		ImGui::PushItemWidth(200);
		ImGui::DragFloat("End key frame", &cleaveDebug.sheathKeyEndFrame, 0.5f, 0.0f, 200.0f, "%.1f");
		ImGui::SameLine();
		ImGui::SetNextItemWidth(90);
		ImGui::InputFloat("##sheathKeyEndFrameInput", &cleaveDebug.sheathKeyEndFrame, 0.0f, 0.0f, "%.2f");
		ImGui::PopItemWidth();
		const char* pauseStates[5] = { "playing", "armed, waits for the frame", "freezing", "paused", "resuming" };
		ImGui::Text("Animation: %s",
			pauseStates[cleaveDebug.pauseState >= 0 && cleaveDebug.pauseState < 5 ? cleaveDebug.pauseState : 0]);
		const char* keyNames[2] = { "Start key", "End key" };
		for (int k = 0; k < 2; k++) {
			ImGui::PushID(100 + k);
			float keyFrame = k == 0 ? cleaveDebug.sheathPoseFrame : cleaveDebug.sheathKeyEndFrame;
			ImGui::Text("%s (frame %.1f)", keyNames[k], keyFrame);
			ImGui::SameLine();
			if (ImGui::Button("Freeze here")) {
				cleaveDebug.pauseFrame = keyFrame;
				cleaveDebug.editKey = k;
				cleaveDebug.pauseState = 1;
			}
			ImGui::PushItemWidth(260);
			ImGui::DragFloat3("Position XYZ", cleaveDebug.keyPosition[k], 0.05f, -100.0f, 100.0f, "%.3f");
			ImGui::InputFloat3("Position (type)", cleaveDebug.keyPosition[k], "%.4f");
			ImGui::DragFloat3("Rotation XYZ (deg)", cleaveDebug.keyRotationDegrees[k], 0.5f, -360.0f, 360.0f, "%.1f");
			ImGui::InputFloat3("Rotation (type)", cleaveDebug.keyRotationDegrees[k], "%.3f");
			ImGui::PopItemWidth();
			if (ImGui::Button(k == 0 ? "Copy to end key" : "Copy to start key")) {
				memcpy(cleaveDebug.keyPosition[1 - k], cleaveDebug.keyPosition[k], sizeof(cleaveDebug.keyPosition[k]));
				memcpy(cleaveDebug.keyRotationDegrees[1 - k], cleaveDebug.keyRotationDegrees[k],
					sizeof(cleaveDebug.keyRotationDegrees[k]));
			}
			ImGui::PopID();
		}
		if (ImGui::Button("Resume")) {
			if (cleaveDebug.pauseState != 0) {
				cleaveDebug.pauseState = 4;
			}
		}
		ImGui::SameLine();
		ImGui::TextDisabled("Freeze works mid-move or arms for the next Aerial Cleave.");
		ImGui::Separator();

		ImGui::TextUnformatted("Impact and sheath effects");
		ImGui::PushItemWidth(200);
		ImGui::Checkbox("Vanilla 0x87", &cleaveDebug.playVanillaFx);
		ImGui::SameLine();
		ImGui::Checkbox("Crimson Efk", &cleaveDebug.playEfkFx);
		ImGui::DragFloat3("Impact sound / FX offset XYZ", cleaveDebug.fxPosition, 0.05f, -100.0f, 100.0f, "%.3f");
		ImGui::DragFloat3("Impact FX rotation (deg)", cleaveDebug.fxRotationDegrees, 0.5f, -360.0f, 360.0f, "%.1f");
		ImGui::DragFloat("Impact FX skip frames", &cleaveDebug.fxAdvanceFrames, 0.5f, 0.0f, 120.0f, "%.1f");
		ImGui::DragFloat("Sheath FX", &cleaveDebug.sheathFxFrame, 0.5f, -1.0f, 200.0f, "%.1f");
		ImGui::DragFloat("Sheath sound", &cleaveDebug.sheathSoundFrame, 0.5f, -1.0f, 200.0f, "%.1f");
		ImGui::PopItemWidth();
		ImGui::Separator();

		ImGui::TextUnformatted("Collision");
		ImGui::PushItemWidth(200);
		ImGui::Combo("Blade axis", &cleaveDebug.bladeAxis, "X\0Y\0Z\0");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Debug > Show Hitboxes draws these boxes.");
		}
		ImGui::Checkbox("Flip axis", &cleaveDebug.bladeAxisFlip);
		ImGui::DragFloat("Blade length", &cleaveDebug.bladeLength, 1.0f, 0.0f, 500.0f, "%.1f");
		ImGui::DragFloat("Blade reach", &cleaveDebug.bladeReach, 0.01f, 0.0f, 3.0f, "%.2f");
		for (int i = 0; i < 3; i++) {
			ImGui::PushID(300 + i);
			auto& sphere = cleaveDebug.diveSpheres[i];
			ImGui::Text("Dive sphere %d", i);
			ImGui::Combo("Mode", &sphere.mode, "Blade\0Blade, front\0Blade, behind\0Root offset\0");
			ImGui::DragFloat("Blade fraction", &sphere.fraction, 0.01f, 0.0f, 2.0f, "%.2f");
			ImGui::DragFloat3("Offset XYZ", sphere.offset, 1.0f, -500.0f, 500.0f, "%.1f");
			ImGui::DragFloat("Radius", &sphere.radius, 1.0f, 0.0f, 500.0f, "%.1f");
			ImGui::PopID();
		}
		for (int i = 0; i < 3; i++) {
			ImGui::PushID(200 + i);
			ImGui::DragFloat3("Fallback dive offset XYZ", cleaveDebug.diveOffsets[i], 1.0f, -500.0f, 500.0f, "%.1f");
			ImGui::PopID();
		}
		ImGui::DragFloat3("Impact offset XYZ", cleaveDebug.impactOffset, 1.0f, -500.0f, 500.0f, "%.1f");
		ImGui::DragFloat("Impact radius", &cleaveDebug.impactRadius, 1.0f, 0.0f, 500.0f, "%.1f");
		ImGui::PopItemWidth();
		ImGui::Separator();

		ImGui::TextUnformatted("Dive timing");
		ImGui::Checkbox("Own the dive timing", &cleaveDebug.diveTiming);
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Off = the clip's chunks spawn the dive (frames 13 to landing)");
		}
		ImGui::PushItemWidth(200);
		ImGui::DragFloat("Dive start frame", &cleaveDebug.diveStartFrame, 0.5f, 0.0f, 200.0f, "%.1f");
		ImGui::DragFloat("Dive end frame", &cleaveDebug.diveEndFrame, 0.5f, 0.0f, 200.0f, "%.1f");
		ImGui::PopItemWidth();
		ImGui::Separator();

		ImGui::Text("Frame %.1f", cleaveDebug.liveFrame);
		ImGui::PushItemWidth(120);
		ImGui::InputFloat("Freeze frame", &cleaveDebug.pauseFrame, 0.0f, 0.0f, "%.1f");
		ImGui::PopItemWidth();
		if (ImGui::Button("Freeze at frame")) {
			cleaveDebug.editKey    = -1;
			cleaveDebug.pauseState = 1;
		}
		ImGui::SameLine();
		if (ImGui::Button("Freeze now")) {
			cleaveDebug.editKey    = -1;
			cleaveDebug.pauseState = 2;
		}
		ImGui::SameLine();
		if (ImGui::Button("Resume##collision")) {
			if (cleaveDebug.pauseState != 0) {
				cleaveDebug.pauseState = 4;
			}
		}
		ImGui::TextDisabled("Debug > Show Hitboxes draws them, edits apply while frozen.");
		ImGui::Separator();

		ImGui::TextUnformatted("Damage");
		ImGui::PushItemWidth(200);
		ImGui::DragFloat("Damage scale", &cleaveDebug.damageScale, 0.01f, 0.0f, 4.0f, "%.2f");
		ImGui::InputInt("Impact knockback animation", &cleaveDebug.impactKnockbackAnimation);
		ImGui::DragFloat("Impact angle", &cleaveDebug.impactAngle, 0.5f, -360.0f, 360.0f, "%.1f");
		ImGui::DragFloat("Impact knockback unk3", &cleaveDebug.impactKnockbackUnk3, 1.0f, -1000.0f, 1000.0f, "%.1f");
		ImGui::DragFloat("Impact knockback impact", &cleaveDebug.impactKnockbackImpact, 1.0f, -1000.0f, 1000.0f, "%.1f");
		ImGui::PopItemWidth();
		ImGui::Separator();

		if (ImGui::Button("Copy settings as code")) {
			char text[8192];
			int len = snprintf(text, sizeof(text),
				"int windupFrames = %d;\nfloat windupSpeed = %.2ff;\nfloat windupPull = %.2ff;\nfloat windupPullMultiplier = %.3ff;\n"
				"float drawFrame = %.1ff;\nfloat sheathPoseFrame = %.1ff;\nfloat sheathedFrame = %.1ff;\n"
				"bool playVanillaFx = %s;\nbool playEfkFx = %s;\n"
				"float fxPosition[3] = { %.3ff, %.3ff, %.3ff };\nfloat fxRotationDegrees[3] = { %.3ff, %.3ff, %.3ff };\n"
				"float sheathFxFrame = %.1ff;\nfloat sheathSoundFrame = %.1ff;\n"
				"bool sheathKeys = %s;\nbool sheathKeysSmooth = %s;\nfloat sheathKeyEndFrame = %.1ff;\n"
				"float keyPosition[2][3] = { { %.3ff, %.3ff, %.3ff }, { %.3ff, %.3ff, %.3ff } };\n"
				"float keyRotationDegrees[2][3] = { { %.1ff, %.1ff, %.1ff }, { %.1ff, %.1ff, %.1ff } };\n"
				"int bladeAxis = %d;\nbool bladeAxisFlip = %s;\nfloat bladeLength = %.1ff;\nfloat bladeReach = %.2ff;\n"
				"float diveOffsets[3][3] = { { %.1ff, %.1ff, %.1ff }, { %.1ff, %.1ff, %.1ff }, { %.1ff, %.1ff, %.1ff } };\n"
				"DarkslayerAerialCleaveSphere diveSpheres[3] = {\n"
				"\t{ %d, %.2ff, { %.1ff, %.1ff, %.1ff }, %.1ff },\n"
				"\t{ %d, %.2ff, { %.1ff, %.1ff, %.1ff }, %.1ff },\n"
				"\t{ %d, %.2ff, { %.1ff, %.1ff, %.1ff }, %.1ff },\n"
				"};\n"
				"bool diveTiming = %s;\nfloat diveStartFrame = %.1ff;\nfloat diveEndFrame = %.1ff;\n"
				"float impactOffset[3] = { %.1ff, %.1ff, %.1ff };\n"
				"float impactRadius = %.1ff;\nfloat damageScale = %.2ff;\nint impactKnockbackAnimation = %d;\n"
				"float impactAngle = %.1ff;\nfloat impactKnockbackUnk3 = %.1ff;\nfloat impactKnockbackImpact = %.1ff;\n",
				cleaveDebug.windupFrames, cleaveDebug.windupSpeed, cleaveDebug.windupPull, cleaveDebug.windupPullMultiplier,
				cleaveDebug.drawFrame, cleaveDebug.sheathPoseFrame, cleaveDebug.sheathedFrame,
				cleaveDebug.playVanillaFx ? "true" : "false",
				cleaveDebug.playEfkFx ? "true" : "false",
				cleaveDebug.fxPosition[0], cleaveDebug.fxPosition[1], cleaveDebug.fxPosition[2],
				cleaveDebug.fxRotationDegrees[0], cleaveDebug.fxRotationDegrees[1], cleaveDebug.fxRotationDegrees[2],
				cleaveDebug.sheathFxFrame, cleaveDebug.sheathSoundFrame,
				cleaveDebug.sheathKeys ? "true" : "false", cleaveDebug.sheathKeysSmooth ? "true" : "false",
				cleaveDebug.sheathKeyEndFrame,
				cleaveDebug.keyPosition[0][0], cleaveDebug.keyPosition[0][1], cleaveDebug.keyPosition[0][2],
				cleaveDebug.keyPosition[1][0], cleaveDebug.keyPosition[1][1], cleaveDebug.keyPosition[1][2],
				cleaveDebug.keyRotationDegrees[0][0], cleaveDebug.keyRotationDegrees[0][1],
				cleaveDebug.keyRotationDegrees[0][2], cleaveDebug.keyRotationDegrees[1][0],
				cleaveDebug.keyRotationDegrees[1][1], cleaveDebug.keyRotationDegrees[1][2],
				cleaveDebug.bladeAxis, cleaveDebug.bladeAxisFlip ? "true" : "false",
				cleaveDebug.bladeLength, cleaveDebug.bladeReach,
				cleaveDebug.diveOffsets[0][0], cleaveDebug.diveOffsets[0][1], cleaveDebug.diveOffsets[0][2],
				cleaveDebug.diveOffsets[1][0], cleaveDebug.diveOffsets[1][1], cleaveDebug.diveOffsets[1][2],
				cleaveDebug.diveOffsets[2][0], cleaveDebug.diveOffsets[2][1], cleaveDebug.diveOffsets[2][2],
				cleaveDebug.diveSpheres[0].mode, cleaveDebug.diveSpheres[0].fraction,
				cleaveDebug.diveSpheres[0].offset[0], cleaveDebug.diveSpheres[0].offset[1],
				cleaveDebug.diveSpheres[0].offset[2], cleaveDebug.diveSpheres[0].radius,
				cleaveDebug.diveSpheres[1].mode, cleaveDebug.diveSpheres[1].fraction,
				cleaveDebug.diveSpheres[1].offset[0], cleaveDebug.diveSpheres[1].offset[1],
				cleaveDebug.diveSpheres[1].offset[2], cleaveDebug.diveSpheres[1].radius,
				cleaveDebug.diveSpheres[2].mode, cleaveDebug.diveSpheres[2].fraction,
				cleaveDebug.diveSpheres[2].offset[0], cleaveDebug.diveSpheres[2].offset[1],
				cleaveDebug.diveSpheres[2].offset[2], cleaveDebug.diveSpheres[2].radius,
				cleaveDebug.diveTiming ? "true" : "false",
				cleaveDebug.diveStartFrame, cleaveDebug.diveEndFrame,
				cleaveDebug.impactOffset[0], cleaveDebug.impactOffset[1], cleaveDebug.impactOffset[2],
				cleaveDebug.impactRadius, cleaveDebug.damageScale, cleaveDebug.impactKnockbackAnimation,
				cleaveDebug.impactAngle, cleaveDebug.impactKnockbackUnk3, cleaveDebug.impactKnockbackImpact);
			if (len > 0 && len < (int)sizeof(text)) {
				len += snprintf(text + len, sizeof(text) - len, "DarkslayerAerialCleaveStage stages[3] = {\n");
			}
			for (int s = 0; s < 3 && len > 0 && len < (int)sizeof(text); s++) {
				auto& c = cleaveDebug.stages[s];
				len += snprintf(text + len, sizeof(text) - len,
					"\t{ 0x%02X, %d, %s, %s, { %.3ff, %.3ff, %.3ff }, { %.1ff, %.1ff, %.1ff } }, // %s\n",
					c.pose, c.seekFrame, c.hideTip ? "true" : "false", c.overrideRoot ? "true" : "false",
					c.position[0], c.position[1], c.position[2],
					c.rotationDegrees[0], c.rotationDegrees[1], c.rotationDegrees[2], stageNames[s]);
			}
			if (len > 0 && len < (int)sizeof(text)) {
				snprintf(text + len, sizeof(text) - len, "};\n");
			}
			ImGui::SetClipboardText(text);
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset to defaults")) {
			cleaveDebug = DarkslayerAerialCleaveDebug{};
		}
	}
	ImGui::End();
}

void DimensionSlashDebugWindow(bool& open) {
    if (!open) {
        return;
    }
    static int tuningVariant = 0;
    const bool initialized = EnsureDimensionSlashTuningInitialized();
    const auto* stockSettings = reinterpret_cast<const CharSettings2*>(File_staticFiles[pl021][11]);
    const auto& stockDamage = *reinterpret_cast<const DamageData*>(appBaseAddr + damageDataOffsets.jdcShl);
    const bool stockSettingsAvailable = initialized && stockSettings != NULL;
    const bool stockReactionSelectable = stockDamage.attackReactionIdx == 4 || stockDamage.attackReactionIdx == 6;

    ImGui::SetNextWindowSize(ImVec2(580, 680), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Darkslayer Dimension Slash", &open)) {
        ImGui::SetWindowFontScale(CrimsonGUI::scaleFactorY);
        ImGui::RadioButton("Ground", &tuningVariant, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Air", &tuningVariant, 1);
        ImGui::SameLine();
        ImGui::Checkbox("Air enable", &s_dimensionSlashAirEnabled);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Allows starting new aerial Dimension Slash casts. Ongoing casts, cancels, ledge bypass and live shells are unaffected.");
        }
        ImGui::PushID(tuningVariant);
        const bool airProfile = tuningVariant == 1;
        auto& tuning = GetDimensionSlashTuning(airProfile);
        const float styleMeterDefault = airProfile ? kAirDimensionSlashPreset.styleMeterIncrease : kStyleMeterDefault;
        const float vfxScaleDefault = airProfile ? kAirDimensionSlashPreset.vfxScale : kVfxScaleDefault;
        tuning.hitOnsetFrames = ClipFinite(tuning.hitOnsetFrames, kHitOnsetMin, kHitOnsetMax,
            kHitOnsetDefault);
        tuning.aoeRadius = ClipFinite(tuning.aoeRadius, kAoeRadiusMin, kAoeRadiusMax,
            stockSettingsAvailable ? stockSettings->jdcRadius : kAoeRadiusMin);
        tuning.damage = ClipFinite(tuning.damage, kDamageMin, kDamageMax, stockDamage.dmgValue);
        tuning.displacement = ClipFinite(tuning.displacement, kDisplacementMin, kDisplacementMax, stockDamage.displacement);
        tuning.angle = ClipFinite(tuning.angle, kAngleMin, kAngleMax, stockDamage.angle);
        tuning.hitStopDuration = ClipFinite(tuning.hitStopDuration, kHitStopMin, kHitStopMax, stockDamage.hitStopDuration);
        tuning.styleMeterIncrease = ClipFinite(tuning.styleMeterIncrease, kStyleMeterMin, kStyleMeterMax,
            styleMeterDefault);
        tuning.impactShakeStrength = ClipFinite(tuning.impactShakeStrength, kImpactShakeMin, kImpactShakeMax,
            kImpactShakeDefault);
        if (tuning.reaction != 4 && tuning.reaction != 6) {
            tuning.reaction = stockReactionSelectable ? static_cast<int>(stockDamage.attackReactionIdx) : 0;
        }
        tuning.invulnFrames = std::clamp(tuning.invulnFrames, kInvulnMin, kInvulnMax);
        tuning.cancelDelayFrames = std::clamp(tuning.cancelDelayFrames, kCancelDelayMin, kCancelDelayMax);
        tuning.windupExtraFrames = std::clamp(tuning.windupExtraFrames,
            kAerialWindupExtraMin, kAerialWindupExtraMax);
        tuning.visualSpeed = ClipFinite(tuning.visualSpeed, kVisualSpeedMin, kVisualSpeedMax, 1.0f);
        tuning.vfxScale = ClipFinite(tuning.vfxScale, kVfxScaleMin, kVfxScaleMax, vfxScaleDefault);
        tuning.fxStartFrame = ClipFinite(tuning.fxStartFrame, kAudioStartFrameMin, kAudioStartFrameMax, 0.0f);
        tuning.endFxStartFrame = ClipFinite(tuning.endFxStartFrame, kAudioStartFrameMin, kAudioStartFrameMax,
            kEndFxDefaultStartFrame);
        ImGui::TextDisabled("Stock values are read-only from pl021 JDC settings and the jdcShl damage row.");
        if (!stockSettingsAvailable) {
            ImGui::TextDisabled("Stock pl021 JDC settings unavailable; settings stock values and reset are unavailable.");
        }
        ImGui::Separator();

        ImGui::TextUnformatted("Hit");
        ImGui::PushItemWidth(200);
        ImGui::DragFloat("Hit onset (frames)", &tuning.hitOnsetFrames, 0.5f, kHitOnsetMin, kHitOnsetMax,
            "%.1f", ImGuiSliderFlags_AlwaysClamp);
        tuning.hitOnsetFrames = ClipFinite(tuning.hitOnsetFrames, kHitOnsetMin, kHitOnsetMax,
            kHitOnsetDefault);
        ImGui::SameLine();
        if (stockSettingsAvailable) {
            ImGui::TextDisabled("stock %.1f", stockSettings->jdcDelay1);
        } else {
            ImGui::TextDisabled("stock unavailable");
        }
        ImGui::DragFloat("AoE radius", &tuning.aoeRadius, 1.0f, kAoeRadiusMin, kAoeRadiusMax,
            "%.0f", ImGuiSliderFlags_AlwaysClamp);
        tuning.aoeRadius = ClipFinite(tuning.aoeRadius, kAoeRadiusMin, kAoeRadiusMax,
            stockSettingsAvailable ? stockSettings->jdcRadius : kAoeRadiusMin);
        ImGui::SameLine();
        if (stockSettingsAvailable) {
            ImGui::TextDisabled("stock %.0f", stockSettings->jdcRadius);
        } else {
            ImGui::TextDisabled("stock unavailable");
        }
        ImGui::DragFloat("Damage", &tuning.damage, 1.0f, kDamageMin, kDamageMax, "%.0f",
            ImGuiSliderFlags_AlwaysClamp);
        tuning.damage = ClipFinite(tuning.damage, kDamageMin, kDamageMax, stockDamage.dmgValue);
        ImGui::SameLine();
        ImGui::TextDisabled("stock %.0f", stockDamage.dmgValue);
        ImGui::DragFloat("Knockback displacement", &tuning.displacement, 1.0f, kDisplacementMin, kDisplacementMax,
            "%.0f", ImGuiSliderFlags_AlwaysClamp);
        tuning.displacement = ClipFinite(tuning.displacement, kDisplacementMin, kDisplacementMax, stockDamage.displacement);
        ImGui::SameLine();
        ImGui::TextDisabled("stock %.0f", stockDamage.displacement);
        ImGui::DragFloat("Knockback angle", &tuning.angle, 0.5f, kAngleMin, kAngleMax, "%.1f",
            ImGuiSliderFlags_AlwaysClamp);
        tuning.angle = ClipFinite(tuning.angle, kAngleMin, kAngleMax, stockDamage.angle);
        ImGui::SameLine();
        ImGui::TextDisabled("stock %.1f", stockDamage.angle);
        static const char* reactionItems[] = { "4", "6" };
        int reactionIndex = tuning.reaction == 4 ? 0 : (tuning.reaction == 6 ? 1 : -1);
        if (ImGui::Combo("Reaction index", &reactionIndex, reactionItems, IM_ARRAYSIZE(reactionItems)) &&
            reactionIndex >= 0) {
            tuning.reaction = reactionIndex == 0 ? 4 : 6;
        }
        ImGui::SameLine();
        if (stockReactionSelectable) {
            ImGui::TextDisabled("stock %u", stockDamage.attackReactionIdx);
        } else {
            ImGui::TextDisabled("stock %u unavailable", stockDamage.attackReactionIdx);
        }
        ImGui::DragFloat("Hitstop duration", &tuning.hitStopDuration, 0.001f, kHitStopMin, kHitStopMax, "%.3f",
            ImGuiSliderFlags_AlwaysClamp);
        tuning.hitStopDuration = ClipFinite(tuning.hitStopDuration, kHitStopMin, kHitStopMax, stockDamage.hitStopDuration);
        ImGui::SameLine();
        ImGui::TextDisabled("stock %.3f", stockDamage.hitStopDuration);
        ImGui::DragFloat("Style Meter dmg", &tuning.styleMeterIncrease, 1.0f, kStyleMeterMin, kStyleMeterMax, "%.1f",
            ImGuiSliderFlags_AlwaysClamp);
        tuning.styleMeterIncrease = ClipFinite(tuning.styleMeterIncrease, kStyleMeterMin, kStyleMeterMax,
            styleMeterDefault);
        ImGui::SameLine();
        ImGui::TextDisabled("stock %.1f", stockDamage.styleMeterIncrease);
        ImGui::DragFloat("Impact shake strength", &tuning.impactShakeStrength, 0.01f, kImpactShakeMin, kImpactShakeMax,
            "%.2f", ImGuiSliderFlags_AlwaysClamp);
        tuning.impactShakeStrength = ClipFinite(tuning.impactShakeStrength, kImpactShakeMin, kImpactShakeMax,
            kImpactShakeDefault);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Multiplier for the Dimension Slash JDC impact camera shake, %.2fx default, 0 off. Applies to the next cast.", kImpactShakeDefault);
        }
        ImGui::SameLine();
        ImGui::TextDisabled("default %.2f", kImpactShakeDefault);
        ImGui::InputInt("Windup i-frames (60 FPS, 0 off)", &tuning.invulnFrames);
        tuning.invulnFrames = std::clamp(tuning.invulnFrames, kInvulnMin, kInvulnMax);
        ImGui::InputInt(airProfile
            ? "Aerial cancel delay (60 FPS, from start)"
            : "Cancel delay (60 FPS, 0 immediate)", &tuning.cancelDelayFrames);
        tuning.cancelDelayFrames = std::clamp(tuning.cancelDelayFrames, kCancelDelayMin, kCancelDelayMax);
        if (airProfile && ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Frames from the aerial move start before cancels open, and never before its shell spawns. Applies to the next cast.");
        }
        if (airProfile) {
            ImGui::InputInt("Extra aerial windup (60 FPS)", &tuning.windupExtraFrames);
            tuning.windupExtraFrames = std::clamp(tuning.windupExtraFrames,
                kAerialWindupExtraMin, kAerialWindupExtraMax);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Extra frames stretched into the aerial windup at 60 FPS, 0 keeps stock playback. Applies to the next cast.");
            }
        }
        ImGui::TextDisabled("Melee, gun and style inputs can queue during the cancel delay.");
        ImGui::TextDisabled("0 i-frames means no invulnerability. Both apply to the next cast.");
        if (stockSettingsAvailable) {
            ImGui::TextDisabled("Stock active duration %.0f stays native for both profiles.", stockSettings->jdcDelay2);
        } else {
            ImGui::TextDisabled("Stock active duration unavailable.");
        }
        ImGui::PopItemWidth();
        ImGui::Separator();

        ImGui::PushItemWidth(200);
        ImGui::DragFloat("Visual playback speed (x)", &tuning.visualSpeed, 0.01f,
            kVisualSpeedMin, kVisualSpeedMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        tuning.visualSpeed = ClipFinite(tuning.visualSpeed, kVisualSpeedMin, kVisualSpeedMax, 1.0f);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Multiplier for the Dimension Slash visual effect. Applies to the next cast.");
        }
        if (airProfile) {
            ImGui::DragFloat("Slash VFX scale (x)", &tuning.vfxScale, 0.01f, kVfxScaleMin, kVfxScaleMax,
                "%.2f", ImGuiSliderFlags_AlwaysClamp);
            tuning.vfxScale = ClipFinite(tuning.vfxScale, kVfxScaleMin, kVfxScaleMax, vfxScaleDefault);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Uniform scale for the custom aerial Dimension Slash VFX. 1.0 is the original effect size, %.2f is the starting value. Applies to the next cast.", kAirDimensionSlashPreset.vfxScale);
            }
        }
        ImGui::Checkbox("Custom caster flash color", &tuning.customCasterFlashColor);
        if (tuning.customCasterFlashColor) {
            ImGui::ColorEdit3("Caster flash color", tuning.casterFlashColor);
            ImGui::TextDisabled("Caster flash color applies to the next cast.");
        }
        ImGui::TextDisabled("Shared non-slash controls:");
        ImGui::ColorEdit3("Yamato Rave 1/2 slash color", s_raveSlashColor);
        ImGui::TextDisabled("Yamato Rave 1/2 slash color applies to Dante's next Rave.");
        ImGui::ColorEdit3("Yamato Rave 1 flash color", s_raveFlashColor);
        ImGui::TextDisabled("Yamato Rave 1 flash color applies to Dante's next Rave 1.");
        ImGui::PopItemWidth();
        ImGui::Separator();

        ImGui::TextUnformatted("Audio (volume and speed multipliers)");
        auto audioTrack = [](const char* id, const char* label, DarkslayerDimensionSlashAudioTrack& track,
            float defaultVolume) {
            ImGui::PushID(id);
            ImGui::Checkbox(label, &track.enabled);
            ImGui::SameLine();
            ImGui::PushItemWidth(120);
            ImGui::DragFloat("Volume", &track.volume, 0.01f, kAudioVolumeMin, kAudioVolumeMax, "%.2f",
                ImGuiSliderFlags_AlwaysClamp);
            track.volume = ClipFinite(track.volume, kAudioVolumeMin, kAudioVolumeMax, defaultVolume);
            ImGui::SameLine();
            ImGui::DragFloat("Speed", &track.speed, 0.01f, kAudioSpeedMin, kAudioSpeedMax, "%.2f",
                ImGuiSliderFlags_AlwaysClamp);
            track.speed = ClipFinite(track.speed, kAudioSpeedMin, kAudioSpeedMax, 1.0f);
            ImGui::PopItemWidth();
            ImGui::PopID();
        };
        audioTrack("Fire", "Fire", tuning.fire,
            airProfile ? kAirDimensionSlashPreset.fire.volume : kAudioVolumeDefault);
        audioTrack("FX", "FX", tuning.fx,
            airProfile ? kAirDimensionSlashPreset.fx.volume : kAudioVolumeDefault);
        audioTrack("EndFX", "End FX", tuning.endFx,
            airProfile ? kAirDimensionSlashPreset.endFx.volume : kAudioVolumeDefault);
        ImGui::DragFloat("Yamato fade-out volume (shared)", &s_yamatoFadeOutVolume, 0.01f,
            kAudioVolumeMin, kAudioVolumeMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        s_yamatoFadeOutVolume = ClipFinite(s_yamatoFadeOutVolume, kAudioVolumeMin, kAudioVolumeMax,
            kYamatoFadeOutVolumeDefault);
        ImGui::Separator();
        ImGui::TextUnformatted("VFX timeline start frames (next cast)");
        ImGui::PushItemWidth(200);
        ImGui::DragFloat("FX start frame", &tuning.fxStartFrame, 0.5f, kAudioStartFrameMin, kAudioStartFrameMax,
            "%.1f", ImGuiSliderFlags_AlwaysClamp);
        tuning.fxStartFrame = ClipFinite(tuning.fxStartFrame, kAudioStartFrameMin, kAudioStartFrameMax, 0.0f);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Frame the FX cue starts on the Dimension Slash VFX timeline, 0 at visual spawn. Scaled by visual playback speed, applies to the next cast.");
        }
        ImGui::SameLine();
        ImGui::TextDisabled("default 0");
        ImGui::DragFloat("End FX start frame", &tuning.endFxStartFrame, 0.5f, kAudioStartFrameMin, kAudioStartFrameMax,
            "%.1f", ImGuiSliderFlags_AlwaysClamp);
        tuning.endFxStartFrame = ClipFinite(tuning.endFxStartFrame, kAudioStartFrameMin, kAudioStartFrameMax,
            kEndFxDefaultStartFrame);
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Frame the End FX cue starts on the Dimension Slash VFX timeline, 0 at visual spawn. Stock damage timing is 35. Scaled by visual playback speed, applies to the next cast.");
        }
        ImGui::SameLine();
        ImGui::TextDisabled("default 36");
        ImGui::PopItemWidth();
        ImGui::Separator();

        if (!stockSettingsAvailable) {
            ImGui::TextDisabled("Reset to stock unavailable.");
        } else if (ImGui::Button("Reset to stock")) {
            tuning.hitOnsetFrames = stockSettings->jdcDelay1;
            tuning.aoeRadius = stockSettings->jdcRadius;
            tuning.damage = stockDamage.dmgValue;
            tuning.displacement = stockDamage.displacement;
            tuning.angle = stockDamage.angle;
            tuning.reaction = stockReactionSelectable ? static_cast<int>(stockDamage.attackReactionIdx) : 0;
            tuning.hitStopDuration = stockDamage.hitStopDuration;
            tuning.styleMeterIncrease = stockDamage.styleMeterIncrease;
            if (airProfile) {
                tuning.impactShakeStrength = kAirDimensionSlashPreset.impactShakeStrength;
                tuning.invulnFrames = kAirDimensionSlashPreset.invulnFrames;
                tuning.cancelDelayFrames = kAirDimensionSlashPreset.cancelDelayFrames;
                tuning.windupExtraFrames = kAirDimensionSlashPreset.windupExtraFrames;
                tuning.vfxScale = kAirDimensionSlashPreset.vfxScale;
                tuning.customCasterFlashColor = kAirDimensionSlashPreset.customCasterFlashColor;
                tuning.casterFlashColor[0] = kAirDimensionSlashPreset.casterFlashColor[0];
                tuning.casterFlashColor[1] = kAirDimensionSlashPreset.casterFlashColor[1];
                tuning.casterFlashColor[2] = kAirDimensionSlashPreset.casterFlashColor[2];
                tuning.fxStartFrame = kAirDimensionSlashPreset.fxStartFrame;
                tuning.endFxStartFrame = kAirDimensionSlashPreset.endFxStartFrame;
                tuning.fire = kAirDimensionSlashPreset.fire;
                tuning.fx = kAirDimensionSlashPreset.fx;
                tuning.endFx = kAirDimensionSlashPreset.endFx;
            } else {
                tuning.impactShakeStrength = kImpactShakeDefault;
                tuning.invulnFrames = kInvulnDefault;
                tuning.cancelDelayFrames = kCancelDelayDefault;
                tuning.customCasterFlashColor = true;
                tuning.casterFlashColor[0] = 1.0f;
                tuning.casterFlashColor[1] = 1.0f;
                tuning.casterFlashColor[2] = 1.0f;
                tuning.fxStartFrame = 0.0f;
                tuning.endFxStartFrame = kEndFxDefaultStartFrame;
                tuning.fire = {};
                tuning.fx = {};
                tuning.endFx = {};
            }
            tuning.visualSpeed = 1.0f;
        }
        if (ImGui::IsItemHovered() && stockSettingsAvailable) {
            if (airProfile) {
                ImGui::SetTooltip("Restores stock combat values plus the Air custom defaults: %d aerial cancel delay frames, %d extra aerial windup frames, %.2f VFX scale, %d i-frames, impact shake strength %.2f, visual playback at 1.0, audio tracks at %.2f volume / 1.0 speed, FX start frame 0, End FX start frame 36, and white caster flash defaults. Leaves shared Rave colors, shared Yamato fade-out volume, Air enable and Ground tuning unchanged.", kAirDimensionSlashPreset.cancelDelayFrames, kAirDimensionSlashPreset.windupExtraFrames, kAirDimensionSlashPreset.vfxScale, kAirDimensionSlashPreset.invulnFrames, kAirDimensionSlashPreset.impactShakeStrength, kAirDimensionSlashPreset.fire.volume);
            } else {
                ImGui::SetTooltip("Restores the Ground profile: stock gameplay values, %d i-frames, %d cancel delay frames, impact shake strength %.2f, visual playback at 1.0, audio at %.2f volume / 1.0 speed, FX start frame 0, End FX start frame 36, and white caster flash defaults. Leaves shared Rave colors, shared Yamato fade-out volume, Air enable and Air tuning unchanged.", kInvulnDefault, kCancelDelayDefault, kImpactShakeDefault, kAudioVolumeDefault);
            }
        }
        ImGui::PopID();
    }
    ImGui::End();
}} // namespace CrimsonDarkslayer
