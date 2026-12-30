#include "CrimsonReviveCollision.hpp"

#include <array>
#include <bitset>

#include "CrimsonReversedCalls.hpp"
#include "CrimsonRevive.hpp"
#include "Vars.hpp"

namespace CrimsonReviveCollision {
namespace {

constexpr uint32 kSphereMode = 2;
constexpr float kCorpseYOffset = 30.0f;
constexpr float kCorpseRadius = 75.0f;
constexpr uint32 kTargetMaskBits = 0xFC0;

// 65536-bit instance-id set per attacker slot, per target slot; cleared when IsTarget drops or the actor pointer changes.
struct TargetDedup {
    PlayerActorData* actor = nullptr;
    std::array<std::bitset<65536>, PLAYER_COUNT> seen{};
};

struct TargetInfo {
    PlayerActorData* actor = nullptr;
    uint8 slot = 0;
};

struct AttackerInfo {
    PlayerActorData* actor = nullptr;
    uint8 slot = 0;
};

TargetDedup s_dedup[PLAYER_COUNT];

AttackerInfo FindLivingActiveMain(const void* pointer) {
    if (!pointer) {
        return {};
    }
    for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
        PlayerActorData* actor = CrimsonRevive::GetActiveMainActor(playerIndex);
        if (!actor || static_cast<const void*>(actor) != pointer) {
            continue;
        }
        if (actor->dead) {
            return {};
        }
        return { actor, playerIndex };
    }
    return {};
}

void ClearDedup(TargetDedup& state, PlayerActorData* actor) {
    for (auto& seen : state.seen) {
        seen.reset();
    }
    state.actor = actor;
}

bool Seen(const TargetDedup& state, uint8 attackerSlot, uint16 instanceId) {
    return attackerSlot < PLAYER_COUNT && state.seen[attackerSlot].test(instanceId);
}

void MarkSeen(TargetDedup& state, uint8 attackerSlot, uint16 instanceId) {
    if (attackerSlot < PLAYER_COUNT) {
        state.seen[attackerSlot].set(instanceId);
    }
}

uint32 GatherTargets(TargetInfo (&targets)[PLAYER_COUNT], CollisionDataMetadata (&spheres)[PLAYER_COUNT]) {
    uint32 count = 0;
    for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
        PlayerActorData* actor = CrimsonRevive::GetActiveMainActor(playerIndex);
        const bool target = actor && CrimsonRevive::IsTarget(actor);
        TargetDedup& state = s_dedup[playerIndex];
        if (target) {
            if (state.actor != actor) {
                ClearDedup(state, actor);
            }
        } else if (state.actor) {
            ClearDedup(state, nullptr);
        }
        if (!target) {
            continue;
        }
        vec4 center = actor->position;
        center.y += kCorpseYOffset;
        auto& sphere = spheres[count];
        sphere.mode = kSphereMode;
        sphere.hitboxPos = center;
        sphere.hitboxRadius = kCorpseRadius;
        sphere.pos2[0] = center;
        sphere.radiusCopy = kCorpseRadius;
        targets[count].actor = actor;
        targets[count].slot = playerIndex;
        ++count;
    }
    return count;
}

AttackerInfo ResolveAttacker(byte8* owner) {
    if (!owner) {
        return {};
    }
    if (AttackerInfo direct = FindLivingActiveMain(owner); direct.actor) {
        return direct;
    }
    return FindLivingActiveMain(CrimsonReversedCalls::GetKnownProjectileHitStyleOwner(owner));
}

void PlayReviveHitFeedback(const vec4& hitPos, const DamageData& damageData) {
    alignas(16) float matrix[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        hitPos.x, hitPos.y, hitPos.z, 1.0f,
    };
    // Stock CHitMark enemy hit effect, standalone (no follow target).
    const uintptr_t effect = CrimsonReversedCalls::PlayVFX_sub_1402E7CA0(3, 4, reinterpret_cast<uintptr_t>(matrix), 0x20);
    if (!effect) {
        Log("Revive hit feedback VFX spawn failed.");
    }
    const uint32 packedId = static_cast<uint32>(damageData.unk6Uint16) | (static_cast<uint32>(damageData.unk7Uint16) << 16);
    CrimsonReversedCalls::EnemyPlaySe_sub_1402C6D90(packedId, &hitPos, 0, 0, 1);
}

}

void ProcessAttacks(CollisionDataMetadata** lists, int index) {
    if (!lists) {
        return;
    }
    if (index < 0 || index > 15 || (index % 3) != 0) {
        return;
    }

    TargetInfo targets[PLAYER_COUNT]{};
    alignas(16) CollisionDataMetadata spheres[PLAYER_COUNT]{};
    const uint32 targetCount = GatherTargets(targets, spheres);
    if (targetCount == 0) {
        return;
    }

    for (CollisionDataMetadata* attack = lists[index]; attack; attack = attack->nextAttack) {
        if (attack->state != 2 || (attack->targetMask & kTargetMaskBits) == 0) {
            continue;
        }
        if (!attack->dmgDataAddr || !attack->owner) {
            continue;
        }
        AttackerInfo attacker = ResolveAttacker(attack->owner);
        if (!attacker.actor) {
            continue;
        }
        const auto* damageData = reinterpret_cast<const DamageData*>(attack->dmgDataAddr);
        const uint16 instanceId = static_cast<uint16>(attack->instanceId);
        for (uint32 i = 0; i < targetCount; ++i) {
            if (targets[i].slot == attacker.slot) {
                continue;
            }
            TargetDedup& state = s_dedup[targets[i].slot];
            if (Seen(state, attacker.slot, instanceId)) {
                continue;
            }
            // Native shape tests can pass without writing hitPos, seed from the target sphere center.
            alignas(16) vec4 hitPos = spheres[i].hitboxPos;
            if (!CrimsonReversedCalls::CollisionTestShape_sub_14005A980(lists, attack, &spheres[i], &hitPos)) {
                continue;
            }
            MarkSeen(state, attacker.slot, instanceId);
            if (CrimsonRevive::OnHit(*targets[i].actor, *attacker.actor, damageData->dmgValue)) {
                CrimsonReversedCalls::CallActorHitStyleCallback(attack->owner, damageData, damageData->dmgValue, 1.0f, 1.0f, 0);
                PlayReviveHitFeedback(hitPos, *damageData);
            }
        }
    }
}

void Reset() {
    for (auto& state : s_dedup) {
        ClearDedup(state, nullptr);
    }
}

}
