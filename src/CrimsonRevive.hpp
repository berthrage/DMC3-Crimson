#pragma once

#include <cstdint>
#include <optional>

#include "Core/DataTypes.hpp"

struct PlayerActorData;

namespace CrimsonRevive {

PlayerActorData* GetActiveMainActor(uint8 playerIndex);

std::optional<float> GetDisplayedProgress(uint8 playerIndex);

bool IsTarget(const PlayerActorData* actor);
// True until a hit revive succeeds; Gold Orbs don't count.
bool ShouldShowPromptText();
// True if the hit added revive progress.
bool OnHit(PlayerActorData& target, const PlayerActorData& attacker, float baseDamage);
bool TryEnemyStep(PlayerActorData& actor);

void PrepareLockOnCorpses(PlayerActorData* viewer);

PlayerActorData* FindLockOnCorpse(const PlayerActorData& viewer, const byte8* targetOwner);

bool IsCorpseLockOnEntry(uintptr_t entry);

void Update();

// One request per death.
bool MarkReviveRequested(uint8 playerIndex, PlayerActorData& actor);
bool IsReviveRequested(uint8 playerIndex);

void OnActorsCleared();

void DrawTuningWindow(bool* open);

}
