#pragma once

#include "Core/DataTypes.hpp"
#include "Vars.hpp"

namespace CrimsonAerialTweaks {

enum class AerialMove : uint8 {
	DanteWhirlwind,
	DanteRisingDragon,
	DanteTornado,
	DanteAirStinger,
	VergilRisingSun,
	VergilLunarPhase,
	VergilAirStinger,
	Count,
};

inline constexpr uint8 kMoveCount = static_cast<uint8>(AerialMove::Count);

struct Tuning {
	float popUpInertia = 0.0f;
	float floatMultiplier = 1.0f;
	float floatMultiplierEnd = 1.0f;
	float floatRampStartFrame = 30.0f;
	float freeFallMultiplier = 1.0f;
	float fallStartFrame = 40.0f;
	float xInertiaCap = 0.0f;
	float xInertiaDivisor = 1.0f;
	float xInertiaMultiplier = 0.0f;
	float repeatRecoveryTime = 0.0f;
	float cancelTime = -1.0f;
	float repeatFallMultiplier = 1.0f;
	float riseHeightPercent = 100.0f;
	float repeatRiseDropPercent = 0.0f;
};

extern Tuning g_tuning[kMoveCount];

const Tuning& GetDefaultTuning(AerialMove move);
void ClampTuning(AerialMove move);
inline void IncrementSaturating(uint8& value) {
	if (value < 0xFF) {
		++value;
	}
}

struct TriggerPolicyScope {
	uint16 changedToExecute = 0;
	uint16 changedToBuffer = 0;
	uint8 action = 0;
	uint8 event = 0;
	uint32 executionSerial = 0;
};

bool MarkPending(PlayerActorData& actorData, AerialMove move, uint8 targetAction);
void PrepareMovesController(byte8* actorBaseAddr);
void FinishMovesController(byte8* actorBaseAddr);
void Update(byte8* actorBaseAddr);
void OnLanding(PlayerActorData& actorData);
void OnTornadoHit(PlayerActorData& attacker, uintptr_t cDamageCalcAddr);
void OnActorsCleared();

bool MeetsExecutionHeight(const PlayerActorData& actorData);
bool IsAirRevolverInput(bool lockOn, uint8 tiltDirection);

bool ShouldFireSummonedSwordsDuringAirStinger(PlayerActorData& actorData, const MoveRecord& record);
TriggerPolicyScope BeginTriggerMoves(byte8* actorBaseAddr);
void EndTriggerMoves(byte8* actorBaseAddr, const TriggerPolicyScope& scope);
void BeginRepeatInput(byte8* actorBaseAddr);
void EndRepeatInput(byte8* actorBaseAddr);
AerialMove GetSelectedAerialMove(const PlayerActorData& actorData);
bool IsSelectedAerialGroundChain(PlayerActorData& actorData);
void MarkSelectedAerialMoveApplied(PlayerActorData& actorData, AerialMove move);

float GetCancelThresholdForAction(const PlayerActorData& actorData, uint8 action, float fallback);
bool HasCustomCancelForAction(const PlayerActorData& actorData, uint8 action);
float GetAerialExecutionAge(const PlayerActorData& actorData, uint8 action);
bool GetTrackedLaunchInertia(PlayerActorData& actorData, AerialMove move, float& out);

void SetVergilMovesControllerTrampoline(uintptr_t trampoline);
void SetTriggerCPlayerGravityTrampoline(uintptr_t trampoline);
void SetWhirlwindLaunchTrampoline(uintptr_t trampoline);
void SetRisingDragonLaunchTrampoline(uintptr_t trampoline);
void SetTryTriggerMoveTrampoline(uintptr_t trampoline);
void SetAirTrickTrampoline(uintptr_t trampoline);

void DrawDanteDebugWindow(bool& open);
void DrawVergilMoveSections();

}
