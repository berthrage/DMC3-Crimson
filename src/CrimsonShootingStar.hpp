#pragma once

#include "Core/DataTypes.hpp"
#include "Vars.hpp"

// Vergil's Shooting Star air taunt. Owns the per-entity state, sword tracking, tuning and debug window.
namespace CrimsonShootingStar {

struct Tuning {
	float animSpeed = 1.09f;
	float tossFrame = 18.0f;
	float tossAngle = 35.0f;
	float coneSpread = 9.5f;
	float swordSpeed = 100.0f;

	float dmgValue = 4.0f;
	float displacement = 60.0f;
	float angle = 0.0f;
	int attackReactionIdx = 4;
	int knockbackAnimation = 3;
	float stun = 80.0f;
	float hitStopDuration = 3.0f;
	float styleMeterIncrease = 100.0f;

	float collisionRadius = 85.0f;
	float popUpInertia = 2.5f;
	float floatMultiplier = -0.27f;
	float floatMultiplierEnd = -0.48f;
	float floatRampStartFrame = 30.0f;
	float freeFallMultiplier = -1.5f;
	float fallStartFrame = 40.0f;

	float xInertiaCap = 10.0f;
	float xInertiaDivisor = 2.21f;
	float xInertiaMultiplier = -0.05f;

	bool aimAtLockOn = false;
	float lockOnLeniency = 20.0f;
	float spawnOffsetForward = 60.0f;
	float spawnOffsetUp = 120.0f;
	float spawnOffsetSide = 0.0f;
	float throwSfxVolume = 26.0f;
	float cancelTime = 0.3f;
	float repeatRecoveryTime = 0.85f;
	float rave1CancelTime = 0.53f;
	float rave2CancelTime = 0.55f;
	float jdcCancelTime = 0.30f;
	float jumpCancelRange = 200.0f;
	bool playVanillaSummonFx = false;
};

extern Tuning g_shootingStarTuning;

void ClampTuning(Tuning& tuning);

bool CheckEnabled(uintptr_t playerAddr);
bool IsActiveByAddress(uintptr_t playerAddr);
uint8 AirTauntGate(uintptr_t playerAddr);
uint8 BeginTriggerMoves(byte8* actorBaseAddr);
void EndTriggerMoves(byte8* actorBaseAddr, uint8 masked, uint8 result);
bool IsTrackedShlAddress(uintptr_t shlActorAddr);
bool IsInSwing(PlayerActorData& actorData);
bool IsLocked(PlayerActorData& actorData);
bool IsWeaponModelActive(PlayerActorData& actorData);
bool MutesOriginalMoveSfx(PlayerActorData& actorData);
bool ShouldSuppressMotionCollision(uintptr_t collisionDataAddr, int recordIndex);

void OnYamatoRaveAnimStart(uintptr_t playerAddr);
bool OnYamatoRaveStartX(uintptr_t playerAddr);
bool OnYamatoRaveStartY(uintptr_t playerAddr);
bool OnYamatoRavePerFrame(uintptr_t playerAddr);
void PrepareFallTransition(uintptr_t playerAddr, float* arg5Slot);

bool OnSummonedSwordTravel(uintptr_t shlActorAddr, uintptr_t playerActorAddr);
bool ApplyDamage(uintptr_t attackerBaseAddr, const DamageData& source, DamageData& out);

void BufferCancelInput(PlayerActorData& actorData);
void ResetCancelInput(PlayerActorData& actorData);
void Update(byte8* actorBaseAddr);
void OnLanding(PlayerActorData& actorData);
void Reset();

void DebugWindow(bool& open);

} // namespace CrimsonShootingStar
