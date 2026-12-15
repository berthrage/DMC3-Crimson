#pragma once

#include "Core/DataTypes.hpp"
#include "Vars.hpp"

// The new Dante Darkslayer Style is not put under actorData.style, we still use STYLE::SWORDMASTER as the base.
// All Darkslayer-specific logic is handled separately from the base style system in this namespace.
// We basically recreate the moves entirely for Dante grafting Vergil moves into his Actor 
// (considering effects, animations, collisions).
namespace CrimsonDarkslayer {

// Checks if the Darkslayer mode is unlocked/enabled
bool IsEnabled();
// One of the ways we can check if Darkslayer == true.
// Darkslayer is on for this player. Read from the main entity, so the Doppelganger clone mirrors it.
bool IsActive(PlayerActorData& actorData);
DarkslayerState& GetState(PlayerActorData& actorData);

bool IsDarkslayerAction(uint8 action);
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

// From the CPlTriggerMoves fastcall detour
//swaps in the move table with the Yamato records while Darkslayer is on.
void UpdateMoveTable(byte8* actorBaseAddr);
// From the Dante moves controller detour. Returns true when the call is ours to answer.
bool Dispatch(byte8* actorBaseAddr, int64 movePart);
// The action id Vergil's effects want to see on the owner, for the Darkslayer moves that borrow them.
bool GetVergilEffectAction(PlayerActorData& actorData, uint8& vergilAction);


void OnActorsCleared();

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
