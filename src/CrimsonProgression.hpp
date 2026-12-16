#pragma once

#include <initializer_list>
#include "Core/DataTypes.hpp"
#include "Vars.hpp"

namespace ExpConfig {
struct ExpData {
    uint32 styleLevels[STYLE::MAX];
    float styleExpPoints[STYLE::MAX];
    bool unlocks[64];
    bool hasPairedWithActorSystem;
    ExpData& operator=(ExpData& expData) {
        CopyMemory(this, &expData, sizeof(*this));

        return *this;
    }

    ExpData& operator=(const std::initializer_list<int>&) {
        Log("Reset");

        SetMemory(this, 0, sizeof(*this));

        return *this;
    }
};

enum class ShopCategory : uint8 {
    DanteDevilArms,
    DanteGuns,
    DanteStyles,
    VergilDevilArms,
    VergilSummonedSwords,
    VergilStyle,
    Count,
};

enum class NativeUnlockKind : uint8 {
    None,
    ExpertiseBit,
    RangedLevel,
    StyleLevel,
};

struct NativeUnlock {
    NativeUnlockKind kind = NativeUnlockKind::None;
    uint16 bitId = 0;
    uint8 weapon = 0;
    uint8 style = 0;
    uint8 tier = 0;

    constexpr static NativeUnlock None() { return {}; }

    constexpr static NativeUnlock Expertise(uint16 id) {
        NativeUnlock native;
        native.kind = NativeUnlockKind::ExpertiseBit;
        native.bitId = id;
        return native;
    }

    constexpr static NativeUnlock Ranged(uint8 weapon, uint8 tier) {
        NativeUnlock native;
        native.kind = NativeUnlockKind::RangedLevel;
        native.weapon = weapon;
        native.tier = tier;
        return native;
    }

    constexpr static NativeUnlock StyleLevel(uint8 style, uint8 tier) {
        NativeUnlock native;
        native.kind = NativeUnlockKind::StyleLevel;
        native.style = style;
        native.tier = tier;
        return native;
    }

    constexpr uint8 Word() const { return static_cast<uint8>(bitId / 32); }
    constexpr byte32 Mask() const { return static_cast<byte32>(1u) << (bitId % 32); }
};

struct ShopUnlockEntry {
    uint8 character = 0;
    ShopCategory category = ShopCategory::Count;
    int16 unlockId = -1;
    const char* name = "";
    const char* description = "";
    uint32 price = 0;
    int16 prerequisite = -1;
    int16 nextTier = -1;
    int16 children[5] = { -1, -1, -1, -1, -1 };
    int8 devilArm = -1;
    int8 gun = -1;
    uint8 gateStyle = 0xFF;
    uint8 gateLevel = 0;
    bool extraMoveGated = false;
    NativeUnlock native = NativeUnlock::None();
};

// Paid style-level rows are the CCS alternate rule, separate from native style XP and actor style masks.
struct ShopStyleEntry {
    uint8 character = 0;
    ShopCategory category = ShopCategory::Count;
    uint8 styleId = 0;
    uint8 styleLevel = 0;
    uint32 styleExp = 0;
    int16 moddedUnlockId = -1;
    int16 moddedChildId = -1;
    const char* name = "";
    const char* description = "";
    uint32 price = 0;
    NativeUnlock native = NativeUnlock::None();
};

enum class ShopAction : uint8 {
    Purchase,
    Refund,
};

enum class ShopResult : uint8 {
    Ok,
    Disabled,
    InvalidEntry,
    AlreadyOwned,
    NotOwned,
    PrerequisiteMissing,
    StyleGateMissing,
    WeaponLocked,
    ExtraMovesDisabled,
    InsufficientFunds,
    CreditOverflow,
    HasDependents,
};

const ShopUnlockEntry* GetShopUnlockEntries(ShopCategory category, uint32& count);
const ShopStyleEntry* GetShopStyleEntries(ShopCategory category, uint32& count);

uint32 GetShopStyleDiscountPercent(const ShopStyleEntry& entry, const ExpData& expData);
uint32 GetShopStylePrice(const ShopStyleEntry& entry, const ExpData& expData);
ShopResult ValidateShopUnlockEntry(const ShopUnlockEntry& entry, ShopAction action, const ExpData& expData, uint32 redOrbs);
ShopResult ValidateShopStyleEntry(const ShopStyleEntry& entry, ShopAction action, const ExpData& expData, uint32 redOrbs);
ShopResult ExecuteShopUnlockTransaction(const ShopUnlockEntry& entry, ShopAction action);
ShopResult ExecuteShopStyleTransaction(const ShopStyleEntry& entry, ShopAction action);
const char* GetShopResultName(ShopResult result);

extern ExpData missionExpDataDante;
extern ExpData sessionExpDataDante;
extern ExpData savedExpDataDante[SAVE_COUNT];

extern ExpData missionExpDataVergil;
extern ExpData sessionExpDataVergil;
extern ExpData savedExpDataVergil[SAVE_COUNT];

extern PlayerProfileData missionProfileData[PLAYER_COUNT];
extern PlayerProfileData sessionProfileData[PLAYER_COUNT];
extern PlayerProfileData profiles[SAVE_COUNT+1][PLAYER_COUNT];

extern bool g_newGamePending;

void SyncSessionExpFromMission();
void SaveExp();
void LoadExp();
void InitExp();
void ToggleKillExpCreditDetours(bool enable);

constexpr uint32 DANTE_DOPPELGANGER_DELAY_COUNT = 3;
uint32 GetDanteDoppelgangerDelay(uint8 playerIndex);
void SetDanteDoppelgangerDelay(uint8 playerIndex, uint32 delay);

void ApplyCampaignProfile(PlayerProfileData& profile, uint32 character, bool force = false);
void ApplyCampaignProfileAll(uint32 character, bool force = false);
void SaveArcadeProfile();

void SavePlayerActorExp(byte8* actorBaseAddr = nullptr);
bool IsStyleExpOwner(byte8* actorBaseAddr);
bool IsAnyPlayerActiveActor(byte8* actorBaseAddr);

void UpdatePlayerActorExp(byte8* actorBaseAddr);

void UpdatePlayerActorExps();

void TransferUnlocksToActorSystem();
void TransferUnlocksToVanilla();
void PublishProgressionToSavePayload();
void SyncLoadoutOnModeSwitch(bool wasCCS, bool isCCS);

void MaintainUnlockAndExpertiseParity();

void MarkAsPairedWithActorSystem();

namespace Exp {
void InitSession();
void SceneMain();
void SceneMissionStart();
void SceneMissionResult();
void IncStyleExpPoints(byte8* actorBaseAddr);
} // namespace Exp
} // namespace ExpConfig
