#include "CrimsonWeaponPickups.hpp"

#include <memory>

#include "Core/Core.hpp"
#include "CrimsonReversedCalls.hpp"
#include "Config.hpp"
#include "Global.hpp"
#include "Utility/Detour.hpp"
#include "Vars.hpp"

namespace CrimsonWeaponPickups {

namespace {

constexpr uintptr_t SESSION_DATA_OFFSET = 0xC8F250;
constexpr uintptr_t MISSION_DATA_OFFSET = 0xC90E30;
constexpr uintptr_t PLAYER_POOL_OFFSET  = 0xC90E28;

// CItemKey id and collected flag
constexpr size_t ITEM_KEY_ID_OFFSET   = 0x60;
constexpr size_t ITEM_KEY_FLAG_OFFSET = 0x74;

constexpr uint8 MAX_TRACKED_ITEMS = 8;

struct PickupPlacement {
    uint8 itemId;
    uint8 missionCount;
    uint8 missions[2];
    uint16 room;
    float x;
    float y;
    float z;
};

constexpr PickupPlacement PICKUP_PLACEMENTS[] = {
    { ITEM::SHOTGUN, 1, { 3 }, 3, 2168.0f, 160.0f, 1624.0f },
    { ITEM::ARTEMIS, 2, { 6, 7 }, 122, 2522.0f, 478.0f, 2500.0f },
    { ITEM::SPIRAL, 2, { 9, 10 }, 206, 11603.0f, 3899.0f, 4575.0f },
    { ITEM::BEOWULF, 1, { 14 }, 237, 3799.0f, 0.0f, 5956.0f },
};

using SpawnRoomItemPlacementsFn = void(__fastcall*)(uintptr_t itmBlock);
using CItemKeyGrantFn           = void(__fastcall*)(uintptr_t obj);

std::unique_ptr<Utility::Detour_t> s_spawnRoomItemPlacementsHook;
std::unique_ptr<Utility::Detour_t> s_itemKeyGrantHook;

uintptr_t s_spawnedItems[MAX_TRACKED_ITEMS] = {};
uint8 s_spawnedItemCount = 0;

bool IsTrackedItem(uintptr_t obj) {
    for (uint8 index = 0; index < s_spawnedItemCount; index++) {
        if (s_spawnedItems[index] == obj) {
            return true;
        }
    }
    return false;
}

void UntrackItem(uintptr_t obj) {
    for (uint8 index = 0; index < s_spawnedItemCount; index++) {
        if (s_spawnedItems[index] == obj) {
            s_spawnedItems[index] = s_spawnedItems[--s_spawnedItemCount];
            return;
        }
    }
}

bool IsDantePresent() {
    if (!activeConfig.Actor.enable) {
        return false;
    }
    for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
        auto& playerData = GetPlayerData(playerIndex);
        for (uint8 characterIndex = 0; characterIndex < playerData.characterCount; characterIndex++) {
            if (GetCharacterData(playerIndex, characterIndex, ENTITY::MAIN).character == CHARACTER::DANTE) {
                return true;
            }
        }
    }
    return false;
}

// Room load, we drop Dante's weapon pickups into Vergil's campaign here
void __fastcall SpawnRoomItemPlacementsHook(uintptr_t itmBlock) {
    const auto original = s_spawnRoomItemPlacementsHook->GetTrampoline<SpawnRoomItemPlacementsFn>();
    original(itmBlock);

    s_spawnedItemCount = 0;

    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + SESSION_DATA_OFFSET);
    if (sessionData.character != CHARACTER::VERGIL || sessionData.bloodyPalace) {
        return;
    }
    auto missionData = *reinterpret_cast<MissionData**>(appBaseAddr + MISSION_DATA_OFFSET);
    if (!missionData) {
        return;
    }

    for (const auto& placement : PICKUP_PLACEMENTS) {
        if (placement.room != sessionData.room) {
            continue;
        }
        bool missionMatches = false;
        for (uint8 index = 0; index < placement.missionCount; index++) {
            if (placement.missions[index] == sessionData.mission) {
                missionMatches = true;
                break;
            }
        }
        if (!missionMatches || missionData->itemCounts[placement.itemId] != 0) {
            continue;
        }

        ItemPlacementEntry entry = {};
        entry.itemId = placement.itemId;
        entry.x      = placement.x;
        entry.y      = placement.y;
        entry.z      = placement.z;

        const uintptr_t obj = CrimsonReversedCalls::CItemKey_Create_sub_1401B55E0(0, &entry);
        if (!obj) {
            continue;
        }
        *reinterpret_cast<uint32*>(obj + ITEM_KEY_FLAG_OFFSET) = 0xFFFFFFFF;
        if (s_spawnedItemCount < MAX_TRACKED_ITEMS) {
            s_spawnedItems[s_spawnedItemCount++] = obj;
        }
        Log("WeaponPickups spawned item=%u room=%u mission=%u", static_cast<unsigned>(placement.itemId), sessionData.room,
            sessionData.mission);
    }
}

// Pickup touched, vanilla grant is fine when Dante is in the game, otherwise grant quietly
void __fastcall CItemKeyGrantHook(uintptr_t obj) {
    const auto original = s_itemKeyGrantHook->GetTrampoline<CItemKeyGrantFn>();
    if (!IsTrackedItem(obj)) {
        original(obj);
        return;
    }
    UntrackItem(obj);

    const uint8 id = *reinterpret_cast<uint8*>(obj + ITEM_KEY_ID_OFFSET);
    if (IsDantePresent()) {
        original(obj);
        Log("WeaponPickups granted item=%u", static_cast<unsigned>(id));
        return;
    }

    auto missionData = *reinterpret_cast<MissionData**>(appBaseAddr + MISSION_DATA_OFFSET);
    if (missionData) {
        missionData->itemCounts[id]++;
    }
    auto pool = *reinterpret_cast<uintptr_t**>(appBaseAddr + PLAYER_POOL_OFFSET);
    const uintptr_t ev = pool ? *reinterpret_cast<uintptr_t*>(reinterpret_cast<uintptr_t>(pool) + 0x30) : 0;
    if (ev) {
        *reinterpret_cast<uint8*>(ev + 0x7DA + id / 8) |= static_cast<uint8>(1u << (id % 8));
        *reinterpret_cast<uint8*>(ev + 0x7E2 + id / 8) |= static_cast<uint8>(1u << (id % 8));
    }
    Log("WeaponPickups granted item=%u silently", static_cast<unsigned>(id));
}

} // namespace

void ToggleDetours(bool enable) {
    using namespace Utility;

    static bool run = false;
    if (run == enable) {
        return;
    }

    if (!s_spawnRoomItemPlacementsHook) {
        s_spawnRoomItemPlacementsHook = std::make_unique<Detour_t>(
            (uintptr_t)appBaseAddr + 0x1B4440, &SpawnRoomItemPlacementsHook, 0, "SpawnRoomItemPlacements_sub_1401B4440");
    }
    s_spawnRoomItemPlacementsHook->Toggle(enable);

    if (!s_itemKeyGrantHook) {
        s_itemKeyGrantHook = std::make_unique<Detour_t>(
            (uintptr_t)appBaseAddr + 0x1B5AB0, &CItemKeyGrantHook, 0, "CItemKey_Grant_sub_1401B5AB0");
    }
    s_itemKeyGrantHook->Toggle(enable);

    run = enable;
}

} // namespace CrimsonWeaponPickups
