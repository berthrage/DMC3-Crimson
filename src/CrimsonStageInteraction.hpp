#pragma once

#include "Core/DataTypes.hpp"

struct ActorDataBase;
class DamageData;
struct PlayerActorData;

namespace CrimsonStageInteraction {

// Lets every player trigger room zones (doors, teleports, event triggers, catapults); the game only checks player 1.
// Also makes the Combat Adjudicators test the weapon of the player that hit them instead of player 1's.
void InitHooks();
PlayerActorData* SelectLiftPlayer(ActorDataBase* lift, PlayerActorData* mainActor);
uint8 AdjudicatorWeaponMatch(void* statue, const DamageData* damageData, void* attacker);

}
