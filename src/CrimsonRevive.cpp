#include "CrimsonRevive.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../ThirdParty/ImGui/imgui.h"
#include "Config.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonReviveCollision.hpp"
#include "Global.hpp"
#include "Vars.hpp"

namespace CrimsonRevive {
namespace {

constexpr float kProgressInterpolationSpeed = 20.0f;
constexpr float kProgressSnapEpsilon = 0.0005f;

constexpr float kEnemyStepYOffset = 30.0f;
constexpr float kEnemyStepRadius = 80.0f;
constexpr uintptr_t kEnemyStepCooldownOffset = 0x2DC;

constexpr std::array<float, STYLE_RANK::COUNT> kDefaultRankMultipliers = {
    0.55f, 0.65f, 0.80f, 1.00f, 1.30f, 1.75f, 2.45f, 3.50f,
};

enum class ReviveRequest { None, External, Hit };

struct ReviveSlot {
    PlayerActorData* actor = nullptr;
    float progress = 0.0f;
    float targetProgress = 0.0f;
    bool visible = false;
    ReviveRequest reviveRequest = ReviveRequest::None;
    bool completionPending = false;
};

ReviveSlot s_slots[PLAYER_COUNT];
std::array<float, STYLE_RANK::COUNT> s_rankMultipliers = kDefaultRankMultipliers;
double s_lastUpdateTime = -1.0;
bool s_hasCompletedHitRevive = false;

void ResetSlot(ReviveSlot& slot) {
    slot = {};
}

bool HasPendingOrRequestedRevive(const ReviveSlot& slot) {
    return slot.reviveRequest != ReviveRequest::None || slot.completionPending;
}

bool IsSettledDeath(const PlayerActorData* actor) {
    if (!actor || !actor->dead) {
        return false;
    }
    return actor->status == 1 &&
        actor->eventData[0].event == ACTOR_EVENT::DEATH &&
        actor->recoverState[0] == 2;
}

constexpr float kCorpseLockOnYOffset = 30.0f;

struct alignas(16) CorpseLockOnSlot {
    LockOnEntry_t entry;
    alignas(16) LockOnAnchor_t anchor;
    PlayerActorData* owner = nullptr;
    bool registered = false;
};

struct CorpseLockOnRow {
    PlayerActorData* viewer = nullptr;
    CorpseLockOnSlot slots[PLAYER_COUNT];
    bool rawListFullLogged = false;
};

CorpseLockOnRow s_corpseLockOnRows[PLAYER_COUNT][CHARACTER_COUNT];

bool IsPlausibleLockOnAddress(uintptr_t address) {
    return address > 0x10000 && address < 0x00007FFFFFFFFFFFULL;
}

bool IsMainViewerIdentity(const PlayerActorData& actor, uint8& playerIndex, uint8& characterIndex) {
    if (actor.newEntityIndex != ENTITY::MAIN || actor.newIsClone) {
        return false;
    }
    playerIndex = actor.newPlayerIndex;
    characterIndex = actor.newCharacterIndex;
    if (playerIndex >= PLAYER_COUNT || characterIndex >= CHARACTER_COUNT) {
        return false;
    }
    return true;
}

bool IsExactActiveMainActor(const PlayerActorData& actor) {
    uint8 playerIndex = 0;
    uint8 characterIndex = 0;
    if (!IsMainViewerIdentity(actor, playerIndex, characterIndex)) {
        return false;
    }
    return GetActiveMainActor(playerIndex) == &actor;
}

bool SlotOwnsEntry(const CorpseLockOnSlot& slot) {
    return slot.registered || slot.owner != nullptr || slot.entry.owner != nullptr;
}

void LogRawListFull(CorpseLockOnRow& row, uint8 playerIndex, uint8 characterIndex) {
    if (row.rawListFullLogged) {
        return;
    }
    row.rawListFullLogged = true;
    Log("CrimsonRevive: corpse lock-on raw list full for player %u character %u, retrying",
        static_cast<unsigned>(playerIndex),
        static_cast<unsigned>(characterIndex));
}

bool IsLivingActiveMainActor(const PlayerActorData& actor) {
    return InGame() && CrimsonGameplay::IsMultiplayerDeathRules() && !actor.dead && IsExactActiveMainActor(actor);
}

bool IsCorpseLockOnCandidate(const PlayerActorData* actor) {
    if (!actor || !IsTarget(actor)) {
        return false;
    }
    const uint8 playerIndex = actor->newPlayerIndex;
    if (playerIndex >= PLAYER_COUNT) {
        return false;
    }
    const ReviveSlot& slot = s_slots[playerIndex];
    // Keep lock-on while the revive ring finishes filling.
    if (slot.actor == actor && slot.reviveRequest != ReviveRequest::None) {
        return false;
    }
    return true;
}

void ForgetCorpseLockOnSlot(CorpseLockOnSlot& slot) {
    slot.owner = nullptr;
    slot.registered = false;
    LockOnEntry_t& entry = slot.entry;
    entry.owner = nullptr;
    entry.inSortedList = 0;
    entry.onScreen = 0;
    entry.primary = 0;
    entry.requiredRange = 0;
    entry.currentRange = 0;
    entry.locked = 0;
    entry.lockCount = 0;
    for (uint16& id : entry.lockSlots) {
        id = 0xFFFF;
    }
}

void ForgetCorpseLockOnRows() {
    for (auto& playerRows : s_corpseLockOnRows) {
        for (auto& row : playerRows) {
            row.viewer = nullptr;
            row.rawListFullLogged = false;
            for (auto& slot : row.slots) {
                ForgetCorpseLockOnSlot(slot);
            }
        }
    }
}

bool RawListContainsEntry(const LockOnData& lockOn, const LockOnEntry_t* entry) {
    const LockOnEntryNode* node = lockOn.rawListHead;
    uint32 guard = 0;
    while (node && IsPlausibleLockOnAddress(reinterpret_cast<uintptr_t>(node)) && guard++ < 512) {
        if (node->entry == entry) {
            return true;
        }
        node = node->next;
    }
    return false;
}

bool RegisterOwnEntryRaw(LockOnData& lockOn, LockOnEntry_t* entry) {
    if (RawListContainsEntry(lockOn, entry)) {
        return true;
    }
    LockOnEntryNode* node = lockOn.rawListFree;
    if (!node || !IsPlausibleLockOnAddress(reinterpret_cast<uintptr_t>(node))) {
        return false;
    }
    lockOn.rawListFree = node->next;
    node->entry = entry;
    node->next = lockOn.rawListHead;
    lockOn.rawListHead = node;
    ++lockOn.rawListCount;
    return true;
}

void RemoveOwnEntryFromLists(LockOnData& lockOn, LockOnEntry_t* entry) {
    LockOnEntryNode* previous = nullptr;
    LockOnEntryNode* node = lockOn.rawListHead;
    uint32 guard = 0;
    while (node && IsPlausibleLockOnAddress(reinterpret_cast<uintptr_t>(node)) && guard++ < 512) {
        LockOnEntryNode* next = node->next;
        if (node->entry == entry) {
            if (previous) {
                previous->next = next;
            } else {
                lockOn.rawListHead = next;
            }
            if (lockOn.rawListIterator == node) {
                lockOn.rawListIterator = next;
            }
            node->next = lockOn.rawListFree;
            lockOn.rawListFree = node;
            if (lockOn.rawListCount > 0) {
                --lockOn.rawListCount;
            }
            node = next;
            continue;
        }
        previous = node;
        node = next;
    }

    previous = nullptr;
    node = lockOn.sortedListHead;
    uint32 index = 0;
    guard = 0;
    while (node && IsPlausibleLockOnAddress(reinterpret_cast<uintptr_t>(node)) && guard++ < 512) {
        LockOnEntryNode* next = node->next;
        if (node->entry == entry) {
            if (previous) {
                previous->next = next;
            } else {
                lockOn.sortedListHead = next;
            }
            if (lockOn.sortedListIterator == node) {
                lockOn.sortedListIterator = next;
            }
            node->next = lockOn.sortedListFree;
            lockOn.sortedListFree = node;
            if (lockOn.sortedListCount > 0) {
                --lockOn.sortedListCount;
            }
            if (index < lockOn.selectedIndex) {
                --lockOn.selectedIndex;
            }
            node = next;
            continue;
        }
        ++index;
        previous = node;
        node = next;
    }
    if (lockOn.sortedListCount == 0) {
        lockOn.selectedIndex = 0;
    } else if (lockOn.selectedIndex >= lockOn.sortedListCount) {
        lockOn.selectedIndex = 0;
    }
}

void RetireCorpseLockOnEntry(PlayerActorData& viewer, CorpseLockOnSlot& slot) {
    LockOnData& lockOn = viewer.lockOnData;
    LockOnEntry_t& entry = slot.entry;
    if (slot.registered) {
        for (uint32 i = 0; i < 10; ++i) {
            const uint16 id = entry.lockSlots[i];
            if (id != 0xFFFF && static_cast<uint16>(lockOn.lockIds[i]) == id) {
                lockOn.lockIds[i] = 0xFF;
            }
        }
    }
    entry.lockCount = 0;
    entry.locked = 0;
    for (uint16& id : entry.lockSlots) {
        id = 0xFFFF;
    }
    RemoveOwnEntryFromLists(lockOn, &entry);

    const uintptr_t oldOwnerBase = reinterpret_cast<uintptr_t>(slot.owner);
    const bool selected = lockOn.targetEntry == reinterpret_cast<byte8*>(&entry) ||
        (oldOwnerBase != 0 && reinterpret_cast<uintptr_t>(lockOn.targetBaseAddr60) == oldOwnerBase + 0x60);
    if (selected) {
        lockOn.targetState = 0;
        lockOn.targetEntry = nullptr;
        lockOn.targetBaseAddr60 = nullptr;
        lockOn.rotationTowardsTarget = viewer.rotation;
    }

    // keep the static entry dereferenceable; only drop the owner and list state
    entry.owner = nullptr;
    entry.inSortedList = 0;
    entry.onScreen = 0;
    entry.primary = 0;
    entry.requiredRange = 0;
    entry.currentRange = 0;
    slot.owner = nullptr;
    slot.registered = false;
}

void UpdateCorpseLockOnEntry(PlayerActorData& viewer, CorpseLockOnSlot& slot, PlayerActorData& corpse, bool initialize) {
    LockOnEntry_t& entry = slot.entry;
    slot.anchor.position = corpse.position;
    slot.anchor.position.y += kCorpseLockOnYOffset;
    slot.anchor.position.a = 1.0f;
    entry.position = slot.anchor.position;

    const float dx = slot.anchor.position.x - viewer.position.x;
    const float dy = slot.anchor.position.y - viewer.position.y;
    const float dz = slot.anchor.position.z - viewer.position.z;
    const float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
    uint16 currentRange = 0;
    if (distance <= 3000.0f) {
        currentRange |= 8;
    }
    if (distance <= 300.0f) {
        currentRange |= 1;
    }
    if (distance <= 600.0f) {
        currentRange |= 2;
    }
    if (distance <= 900.0f) {
        currentRange |= 4;
    }

    entry.owner = reinterpret_cast<byte8*>(&corpse);
    entry.posObject = reinterpret_cast<byte8*>(&slot.anchor);
    entry.requiredRange = 0;
    entry.currentRange = currentRange;
    entry.distance = distance;
    entry.inSortedList = 0;
    entry.onScreen = 0;

    if (initialize) {
        entry.primary = 0;
        entry.locked = 0;
        entry.lockCount = 0;
        for (uint16& id : entry.lockSlots) {
            id = 0xFFFF;
        }
        std::memset(entry.unk_06, 0, sizeof(entry.unk_06));
        std::memset(entry.unk_10, 0, sizeof(entry.unk_10));
    }
    slot.owner = &corpse;
}

}

PlayerActorData* GetActiveMainActor(uint8 playerIndex) {
    if (playerIndex >= PLAYER_COUNT || playerIndex >= activeConfig.Actor.playerCount) {
        return nullptr;
    }
    auto& playerData = GetPlayerData(playerIndex);
    auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
    if (!activeNewActorData.baseAddr) {
        return nullptr;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
    if (actorData.newPlayerIndex != playerIndex ||
        actorData.newCharacterIndex != playerData.activeCharacterIndex ||
        actorData.newEntityIndex != ENTITY::MAIN ||
        actorData.newIsClone) {
        return nullptr;
    }
    return &actorData;
}

std::optional<float> GetDisplayedProgress(uint8 playerIndex) {
    if (playerIndex >= PLAYER_COUNT) {
        return std::nullopt;
    }
    const auto& slot = s_slots[playerIndex];
    if (!slot.visible) {
        return std::nullopt;
    }
    return (std::min)(1.0f, (std::max)(0.0f, slot.progress));
}

bool IsTarget(const PlayerActorData* actor) {
    if (!actor || !InGame() || !CrimsonGameplay::IsMultiplayerDeathRules()) {
        return false;
    }
    if (actor->newEntityIndex != ENTITY::MAIN || actor->newIsClone || actor->newPlayerIndex >= PLAYER_COUNT) {
        return false;
    }
    if (GetActiveMainActor(actor->newPlayerIndex) != actor) {
        return false;
    }
    return IsSettledDeath(actor);
}

bool ShouldShowPromptText() {
    return !s_hasCompletedHitRevive;
}

void PrepareLockOnCorpses(PlayerActorData* viewer) {
    if (!viewer) {
        return;
    }
    uint8 viewerIndex = 0;
    uint8 characterIndex = 0;
    if (!IsMainViewerIdentity(*viewer, viewerIndex, characterIndex)) {
        return;
    }

    CorpseLockOnRow& row = s_corpseLockOnRows[viewerIndex][characterIndex];
    if (GetActiveMainActor(viewerIndex) != viewer) {
        if (row.viewer != viewer) {
            return;
        }
        for (auto& slot : row.slots) {
            if (SlotOwnsEntry(slot)) {
                RetireCorpseLockOnEntry(*viewer, slot);
            }
        }
        return;
    }

    if (row.viewer != viewer) {
        for (auto& slot : row.slots) {
            ForgetCorpseLockOnSlot(slot);
        }
        row.rawListFullLogged = false;
        row.viewer = viewer;
    }

    LockOnData& lockOn = viewer->lockOnData;
    const bool updateDue = lockOn.lockOnUpdated != 1;
    const bool viewerAvailable = InGame() && CrimsonGameplay::IsMultiplayerDeathRules() && !viewer->dead;

    for (uint8 targetIndex = 0; targetIndex < PLAYER_COUNT; ++targetIndex) {
        CorpseLockOnSlot& slot = row.slots[targetIndex];
        PlayerActorData* candidate = nullptr;
        if (viewerAvailable && targetIndex != viewerIndex) {
            PlayerActorData* activeCorpse = GetActiveMainActor(targetIndex);
            if (activeCorpse && activeCorpse != viewer && IsCorpseLockOnCandidate(activeCorpse)) {
                candidate = activeCorpse;
            }
        }

        const bool ownerMatches = candidate &&
            slot.owner == candidate &&
            slot.entry.owner == reinterpret_cast<byte8*>(candidate);
        if (!ownerMatches) {
            if (SlotOwnsEntry(slot)) {
                RetireCorpseLockOnEntry(*viewer, slot);
            }
            if (!updateDue || !candidate) {
                continue;
            }
            UpdateCorpseLockOnEntry(*viewer, slot, *candidate, true);
            if (RegisterOwnEntryRaw(lockOn, &slot.entry)) {
                slot.registered = true;
                row.rawListFullLogged = false;
            } else {
                LogRawListFull(row, viewerIndex, characterIndex);
            }
            continue;
        }

        if (!updateDue) {
            continue;
        }
        UpdateCorpseLockOnEntry(*viewer, slot, *candidate, false);
        if (RegisterOwnEntryRaw(lockOn, &slot.entry)) {
            slot.registered = true;
            row.rawListFullLogged = false;
        } else {
            LogRawListFull(row, viewerIndex, characterIndex);
        }
    }
}

PlayerActorData* FindLockOnCorpse(const PlayerActorData& viewer, const byte8* targetOwner) {
    if (!targetOwner || !IsLivingActiveMainActor(viewer)) {
        return nullptr;
    }
    for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
        if (playerIndex == viewer.newPlayerIndex) {
            continue;
        }
        PlayerActorData* candidate = GetActiveMainActor(playerIndex);
        if (!candidate || candidate == &viewer) {
            continue;
        }
        if (reinterpret_cast<const byte8*>(candidate) != targetOwner) {
            continue;
        }
        if (IsCorpseLockOnCandidate(candidate)) {
            return candidate;
        }
    }
    return nullptr;
}

bool IsCorpseLockOnEntry(uintptr_t entry) {
    for (const auto& playerRows : s_corpseLockOnRows) {
        for (const auto& row : playerRows) {
            for (const auto& slot : row.slots) {
                if (reinterpret_cast<uintptr_t>(&slot.entry) == entry) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool OnHit(PlayerActorData& target, const PlayerActorData& attacker, float baseDamage) {
    if (!(baseDamage > 0.0f) || !std::isfinite(baseDamage)) {
        return false;
    }
    if (!IsTarget(&target)) {
        return false;
    }
    if (attacker.newEntityIndex != ENTITY::MAIN || attacker.newIsClone || attacker.dead) {
        return false;
    }
    const uint8 attackerIndex = attacker.newPlayerIndex;
    if (attackerIndex >= PLAYER_COUNT || attackerIndex >= activeConfig.Actor.playerCount) {
        return false;
    }
    if (GetActiveMainActor(attackerIndex) != &attacker) {
        return false;
    }
    const uint8 targetIndex = target.newPlayerIndex;
    if (targetIndex >= PLAYER_COUNT || targetIndex == attackerIndex) {
        return false;
    }

    ReviveSlot& slot = s_slots[targetIndex];
    if (slot.actor != &target) {
        ResetSlot(slot);
        slot.actor = &target;
    }
    if (HasPendingOrRequestedRevive(slot) || slot.targetProgress >= 1.0f) {
        return false;
    }

    // Attacker's rank before the native style award.
    uint32 rank = attacker.styleData.rank;
    if (rank >= STYLE_RANK::COUNT) {
        rank = STYLE_RANK::COUNT - 1;
    }
    const float gain = baseDamage * 0.001f * s_rankMultipliers[rank];
    if (!(gain > 0.0f) || !std::isfinite(gain)) {
        return false;
    }
    const float previousTargetProgress = slot.targetProgress;
    slot.targetProgress = (std::min)(1.0f, previousTargetProgress + gain);
    if (!(slot.targetProgress > previousTargetProgress)) {
        return false;
    }
    slot.visible = true;
    return true;
}

bool TryEnemyStep(PlayerActorData& jumper) {
    if (!InGame() || !CrimsonGameplay::IsMultiplayerDeathRules()) {
        return false;
    }
    if (jumper.newEntityIndex != ENTITY::MAIN || jumper.newIsClone || jumper.dead) {
        return false;
    }
    const uint8 jumperIndex = jumper.newPlayerIndex;
    if (jumperIndex >= PLAYER_COUNT || jumperIndex >= activeConfig.Actor.playerCount) {
        return false;
    }
    if (GetActiveMainActor(jumperIndex) != &jumper) {
        return false;
    }

    bool hasTarget = false;
    for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount && playerIndex < PLAYER_COUNT; ++playerIndex) {
        if (playerIndex == jumperIndex) {
            continue;
        }
        auto* candidate = GetActiveMainActor(playerIndex);
        if (!candidate || !IsTarget(candidate)) {
            continue;
        }
        const ReviveSlot& candidateSlot = s_slots[playerIndex];
        if (candidateSlot.actor == candidate &&
            (HasPendingOrRequestedRevive(candidateSlot) || candidateSlot.targetProgress >= 1.0f)) {
            continue;
        }
        vec4 downedCenter = candidate->position;
        downedCenter.y += kEnemyStepYOffset;
        if (CrimsonReversedCalls::CalcDistanceVec4_sub_14032E5F0(&downedCenter, &jumper.position) < kEnemyStepRadius) {
            hasTarget = true;
            break;
        }
    }
    if (!hasTarget) {
        return false;
    }

    byte8* charSettings = jumper.actionData[3]; // actor+0x3DE8, CharSettings1
    if (!charSettings) {
        return false;
    }
    const float cooldown = *reinterpret_cast<float*>(charSettings + kEnemyStepCooldownOffset);
    if (!std::isfinite(cooldown)) {
        return false;
    }
    jumper.enemyStepCooldown = cooldown;
    return true;
}

void Update() {
    const double now = CrimsonClock::Time();
    if (now == s_lastUpdateTime) {
        return;
    }
    s_lastUpdateTime = now;
    const float deltaTime = CrimsonClock::DeltaTime();

    if (!InGame()) {
        for (auto& slot : s_slots) {
            ResetSlot(slot);
        }
        return;
    }

    for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
        ReviveSlot& slot = s_slots[playerIndex];
        PlayerActorData* actor = GetActiveMainActor(playerIndex);
        if (slot.actor != actor) {
            ResetSlot(slot);
            slot.actor = actor;
        }
        if (!actor) {
            continue;
        }

        if (!actor->dead) {
            if (slot.reviveRequest == ReviveRequest::Hit) {
                s_hasCompletedHitRevive = true;
            }
            ResetSlot(slot);
            slot.actor = actor;
            continue;
        }

        if (!IsTarget(actor)) {
            slot.progress = 0.0f;
            slot.targetProgress = 0.0f;
            slot.visible = false;
            slot.completionPending = false;
            continue;
        }

        slot.visible = true;
        if (slot.reviveRequest != ReviveRequest::None) {
            continue;
        }
        if (slot.completionPending) {
            slot.progress = 1.0f;
            slot.completionPending = false;
            slot.reviveRequest = ReviveRequest::Hit;
            CrimsonReversedCalls::RevivePlayerActor_sub_1401E1510(*actor, true);
            if (GetActiveMainActor(playerIndex) == actor && !actor->dead) {
                s_hasCompletedHitRevive = true;
            }
            continue;
        }

        const float alpha = 1.0f - std::exp(-kProgressInterpolationSpeed * deltaTime);
        slot.progress += (slot.targetProgress - slot.progress) * alpha;
        if (slot.progress > slot.targetProgress) {
            slot.progress = slot.targetProgress;
        }
        if (std::fabs(slot.targetProgress - slot.progress) <= kProgressSnapEpsilon) {
            slot.progress = slot.targetProgress;
        }

        if (slot.targetProgress >= 1.0f && slot.progress >= 1.0f) {
            slot.progress = 1.0f;
            slot.completionPending = true;
        }
    }
}

bool MarkReviveRequested(uint8 playerIndex, PlayerActorData& actor) {
    if (playerIndex >= PLAYER_COUNT) {
        return false;
    }
    ReviveSlot& slot = s_slots[playerIndex];
    if (slot.actor != &actor) {
        ResetSlot(slot);
        slot.actor = &actor;
    }
    if (HasPendingOrRequestedRevive(slot)) {
        return false;
    }
    slot.reviveRequest = ReviveRequest::External;
    slot.completionPending = false;
    return true;
}

bool IsReviveRequested(uint8 playerIndex) {
    return playerIndex < PLAYER_COUNT && HasPendingOrRequestedRevive(s_slots[playerIndex]);
}

void OnActorsCleared() {
    for (auto& slot : s_slots) {
        ResetSlot(slot);
    }
    ForgetCorpseLockOnRows();
    CrimsonReviveCollision::Reset();
}

void DrawTuningWindow(bool* open) {
    constexpr const char* kRankLabels[STYLE_RANK::COUNT] = {
        "None", "D - Dope", "C - Crazy", "B - Blast", "A - Alright", "S - Sweet", "SS - Showtime", "SSS - Stylish",
    };
    ImGui::SetNextWindowSize(ImVec2(430.0f, 0.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Revive Tuning", open)) {
        ImGui::End();
        return;
    }
    for (uint32 rank = 0; rank < STYLE_RANK::COUNT; ++rank) {
        ImGui::PushID(static_cast<int>(rank));
        float multiplier = s_rankMultipliers[rank];
        if (ImGui::SliderFloat(kRankLabels[rank], &multiplier, 0.0f, 5.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
            if (std::isfinite(multiplier)) {
                s_rankMultipliers[rank] = std::clamp(multiplier, 0.0f, 5.0f);
            }
        }
        ImGui::PopID();
    }
    ImGui::Separator();
    if (ImGui::Button("Reset Revive Multipliers")) {
        s_rankMultipliers = kDefaultRankMultipliers;
    }
    ImGui::End();
}

}
