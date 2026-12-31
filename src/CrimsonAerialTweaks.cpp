#include "CrimsonAerialTweaks.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <intrin.h>
#include <string>

#include "Actor.hpp"
#include "Config.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonConfigGameplay.hpp"
#include "CrimsonDarkslayer.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonGUI.hpp"
#include "CrimsonNevanAirPlay.hpp"
#include "CrimsonProgression.hpp"
#include "CrimsonReversedCalls.hpp"
#include "DMC3Input.hpp"
#include "Global.hpp"
#include "imgui.h"

namespace CrimsonAerialTweaks {

namespace {

constexpr float kScaleMin = 0.0f;
constexpr float kScaleMax = 10.0f;
constexpr float kInertiaMin = -100.0f;
constexpr float kInertiaMax = 100.0f;

constexpr float MaxPopUpInertia(AerialMove move) {
	return move == AerialMove::DanteTornado ? 0.0f : kInertiaMax;
}

constexpr float kDecayMin = 0.0f;
constexpr float kDecayMax = 100.0f;
constexpr float kFrameMin = -1.0f;
constexpr float kFrameMax = 200.0f;
constexpr float kCapMin = 0.0f;
constexpr float kCapMax = 1000.0f;
constexpr float kDivisorMin = 0.01f;
constexpr float kDivisorMax = 10.0f;
constexpr float kRecoveryMin = 0.0f;
constexpr float kRecoveryMax = 10.0f;
constexpr float kCancelMin = -1.0f;
constexpr float kCancelMax = 3.0f;
constexpr float kRepeatFallMin = 0.0f;
constexpr float kRepeatFallMax = 10.0f;
constexpr float kRiseHeightMaxPercent = 200.0f;

constexpr float kRecoveryOther = 0.85f;
constexpr float kDefaultRampStartFrame = 30.0f;
constexpr float kDefaultFallStartFrame = 40.0f;
constexpr float kRepeatPopUpDrop = 5.0f;
constexpr float kRepeatInputBufferWindow = 0.2f;
constexpr float kGroundedResetDelay = 0.1f;
constexpr float kDefaultAirTrickInertia = 8.5f;
constexpr float kNativeDecay = 0.98f;
float g_airTrickInertia = kDefaultAirTrickInertia;
bool s_tornadoCarryEnabled = true;
float s_tornadoCarryStrength = 1.0f;

constexpr float kAngleStep = 0.000095873795f;
constexpr float kVerticalNeutralBaseline = -1.0f;
constexpr float kRepeatFallBaseline = -0.1f;
constexpr float kVerticalPullMin = -70.0f;

constexpr Tuning kDefaultDanteWhirlwind = {
	6.5f, 0.219999999f, 1.0f, kDefaultRampStartFrame, 1.0f, 21.5f,
	0.0f, 1.0f, 0.0f, 0.72299999f, -1.0f, 1.0f,
};
constexpr Tuning kDefaultDanteRisingDragon = {
	10.0f, 0.889999986f, 1.0f, kDefaultRampStartFrame, 1.0f, kDefaultFallStartFrame,
	0.0f, 1.0f, 0.0f, 0.783f, -1.0f, 1.0f,
};
constexpr Tuning kDefaultDanteTornado = {
	-1.79999995f, 1.0f, 1.0f, kDefaultRampStartFrame, 1.0f, kDefaultFallStartFrame,
	0.0f, 1.0f, 0.0f, 1.33000004f, -1.0f, 3.03999996f,
};
constexpr Tuning kDefaultVergilRisingSun = {
	0.0f, 1.0f, 1.0f, kDefaultRampStartFrame, 1.0f, kDefaultFallStartFrame,
	0.0f, 1.0f, 0.0f, 2.1f, -1.0f, 1.0f,
	58.0f, 16.0f,
};
constexpr Tuning kDefaultVergilLunarPhase = {
	0.0f, 1.0f, 1.0f, kDefaultRampStartFrame, 1.0f, kDefaultFallStartFrame,
	0.0f, 1.0f, 0.0f, kRecoveryOther, -1.0f, 1.76999998f,
};
constexpr Tuning kDefaultVergilAirStinger = {
	0.0f, 1.0f, 1.0f, kDefaultRampStartFrame, 1.0f, kDefaultFallStartFrame,
	0.0f, 1.0f, 0.0f, 1.1f, -1.0f, 1.0f,
};
constexpr Tuning kDefaultDanteAirStinger = {
	0.0f, 1.0f, 1.0f, kDefaultRampStartFrame, 1.0f, kDefaultFallStartFrame,
	0.0f, 1.0f, 0.0f, 1.1f, -1.0f, 1.0f,
};

constexpr Tuning kDefaults[kMoveCount] = {
	kDefaultDanteWhirlwind,
	kDefaultDanteRisingDragon,
	kDefaultDanteTornado,
	kDefaultDanteAirStinger,
	kDefaultVergilRisingSun,
	kDefaultVergilLunarPhase,
	kDefaultVergilAirStinger,
};

constexpr float ComputeTrackedLaunchRise(const Tuning& tuning, uint8 ordinal) {
	return tuning.popUpInertia - static_cast<float>(ordinal - 1) * kRepeatPopUpDrop;
}

constexpr bool LaunchRiseScenarioPasses() {
	if (ComputeTrackedLaunchRise(kDefaultDanteWhirlwind, 1) != 6.5f ||
		ComputeTrackedLaunchRise(kDefaultDanteWhirlwind, 2) != 1.5f ||
		ComputeTrackedLaunchRise(kDefaultDanteWhirlwind, 3) != -3.5f ||
		ComputeTrackedLaunchRise(kDefaultDanteWhirlwind, 4) != -8.5f) {
		return false;
	}
	if (ComputeTrackedLaunchRise(kDefaultDanteRisingDragon, 1) != 10.0f ||
		ComputeTrackedLaunchRise(kDefaultDanteRisingDragon, 2) != 5.0f ||
		ComputeTrackedLaunchRise(kDefaultDanteRisingDragon, 3) != 0.0f ||
		ComputeTrackedLaunchRise(kDefaultDanteRisingDragon, 4) != -5.0f) {
		return false;
	}
	Tuning tuned = kDefaultDanteWhirlwind;
	tuned.popUpInertia = 17.5f;
	if (ComputeTrackedLaunchRise(tuned, 1) != 17.5f ||
		ComputeTrackedLaunchRise(tuned, 2) != 12.5f ||
		ComputeTrackedLaunchRise(tuned, 3) != 7.5f ||
		ComputeTrackedLaunchRise(tuned, 4) != 2.5f) {
		return false;
	}
	return true;
}
static_assert(LaunchRiseScenarioPasses(), "Aerial launch rise defaults and slider changes");

constexpr bool IsAboveHeightCutoff(float actorY, float floorY, float minimum) {
	return actorY - floorY > minimum;
}

constexpr float kRaisedFloorY = 16.0f;
constexpr float kStockHelmBreakerHeight = 120.0f;
static_assert(!IsAboveHeightCutoff(kRaisedFloorY + 119.0f, kRaisedFloorY, kStockHelmBreakerHeight));
static_assert(!IsAboveHeightCutoff(kRaisedFloorY + kStockHelmBreakerHeight, kRaisedFloorY, kStockHelmBreakerHeight));
static_assert(IsAboveHeightCutoff(kRaisedFloorY + 121.0f, kRaisedFloorY, kStockHelmBreakerHeight));

bool MeetsHelmBreakerHeight(const PlayerActorData& actorData) {
	const auto* settings = reinterpret_cast<const CharSettings1*>(actorData.actionData[3]);
	if (!settings) {
		Log("AerialTweaks: actor %llX has no CharSettings1, height gate fails closed.",
			static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&actorData)));
		return false;
	}
	return IsAboveHeightCutoff(actorData.position.y, actorData.groundHeight, settings->helmBreakerHeightRestriction);
}

constexpr float ComputeTornadoEntryPull(float verticalPull, float downwardInertia) {
	// Tornado only adds downward inertia, so positive inherited pull is dropped first.
	return (verticalPull > 0.0f ? 0.0f : verticalPull) + downwardInertia;
}

static_assert(ComputeTornadoEntryPull(4.0f, kDefaultDanteTornado.popUpInertia) ==
	kDefaultDanteTornado.popUpInertia);
static_assert(ComputeTornadoEntryPull(0.0f, kDefaultDanteTornado.popUpInertia) ==
	ComputeTornadoEntryPull(4.0f, kDefaultDanteTornado.popUpInertia));
static_assert(ComputeTornadoEntryPull(-4.0f, kDefaultDanteTornado.popUpInertia) ==
	-4.0f + kDefaultDanteTornado.popUpInertia);

constexpr uint8 kCancelPolicySlots[] = {
	NEXT_ACTION_REQUEST_POLICY::MELEE_ATTACK,
	NEXT_ACTION_REQUEST_POLICY::SWORDMASTER_GUNSLINGER,
	NEXT_ACTION_REQUEST_POLICY::JUMP_ROLL,
	NEXT_ACTION_REQUEST_POLICY::ROYALGUARD,
	NEXT_ACTION_REQUEST_POLICY::TRICKSTER_DARK_SLAYER,
	NEXT_ACTION_REQUEST_POLICY::RANGED_ATTACK,
};

struct RecoveryTimer {
	bool hasExecuted = false;
	float lastExecutionElapsed = 0.0f;

	constexpr bool IsBlocked(float now, float recovery) const {
		return hasExecuted && recovery > 0.0f && now - lastExecutionElapsed < recovery;
	}

	constexpr void Record(float now) {
		hasExecuted = true;
		lastExecutionElapsed = now;
	}

	constexpr void Reset() {
		hasExecuted = false;
		lastExecutionElapsed = 0.0f;
	}
};

constexpr bool RecoveryScenarioPasses() {
	RecoveryTimer a{};
	RecoveryTimer b{};
	a.Record(0.0f);
	b.Record(0.10f);
	if (!a.IsBlocked(0.20f, kRecoveryOther) || !b.IsBlocked(0.20f, kRecoveryOther)) {
		return false;
	}
	if (a.IsBlocked(0.85f, kRecoveryOther)) {
		return false;
	}
	if (a.IsBlocked(0.86f, kRecoveryOther) || !b.IsBlocked(0.86f, kRecoveryOther)) {
		return false;
	}
	b.Reset();
	return !b.IsBlocked(0.86f, kRecoveryOther);
}
static_assert(RecoveryScenarioPasses(), "Aerial repeat recovery scenario");

constexpr bool DefaultRepeatRecoveryScenarioPasses(const Tuning& tuning, float expectedRecovery) {
	if (tuning.repeatRecoveryTime != expectedRecovery) {
		return false;
	}
	RecoveryTimer timer{};
	timer.Record(0.0f);
	return timer.IsBlocked(expectedRecovery - 0.01f, expectedRecovery) &&
		!timer.IsBlocked(expectedRecovery, expectedRecovery);
}

constexpr bool ExactMoveRecoveryScenarioPasses() {
	return DefaultRepeatRecoveryScenarioPasses(kDefaultDanteWhirlwind, 0.72299999f) &&
		DefaultRepeatRecoveryScenarioPasses(kDefaultDanteRisingDragon, 0.783f);
}
static_assert(ExactMoveRecoveryScenarioPasses(), "Aerial Whirlwind/Rising Dragon repeat recovery defaults");

struct BufferedRepeatInput {
	AerialMove move = AerialMove::Count;
	float expiresAt = 0.0f;

	constexpr bool IsActive() const {
		return move < AerialMove::Count;
	}

	constexpr bool IsExpired(float elapsed) const {
		return IsActive() && elapsed > expiresAt;
	}

	constexpr void Clear() {
		move = AerialMove::Count;
		expiresAt = 0.0f;
	}

	constexpr void Arm(AerialMove value, float pressElapsed) {
		move = value;
		expiresAt = pressElapsed + kRepeatInputBufferWindow;
	}
};

constexpr bool RepeatBufferAllowsRemaining(float remaining) {
	return remaining <= kRepeatInputBufferWindow;
}

struct RepeatRecoveryStatus {
	bool blocked = false;
	bool queueAllowed = true;
	float remaining = 0.0f;
};

constexpr RepeatRecoveryStatus EvaluateRepeatTiming(const RecoveryTimer& timer, bool inProgress,
	float now, float recovery) {
	if (inProgress && recovery > 0.0f) {
		return RepeatRecoveryStatus{true, false, recovery};
	}
	const bool blocked = timer.IsBlocked(now, recovery);
	if (!blocked) {
		return RepeatRecoveryStatus{};
	}
	const float left = timer.lastExecutionElapsed + recovery - now;
	RepeatRecoveryStatus status{};
	status.blocked = true;
	status.remaining = left > 0.0f ? left : 0.0f;
	status.queueAllowed = RepeatBufferAllowsRemaining(status.remaining);
	return status;
}

constexpr bool AirStingerRecoveryScenarioPasses() {
	constexpr float recovery = 1.125f;
	constexpr float exitElapsed = 5.0f;

	RecoveryTimer stale{};
	stale.Record(0.0f);
	const auto active = EvaluateRepeatTiming(stale, true, exitElapsed, recovery);
	if (!active.blocked || active.queueAllowed || active.remaining != recovery) {
		return false;
	}

	stale.Record(exitElapsed);
	const auto exit = EvaluateRepeatTiming(stale, false, exitElapsed, recovery);
	if (!exit.blocked || exit.queueAllowed || exit.remaining != recovery) {
		return false;
	}

	const auto finalWindow = EvaluateRepeatTiming(stale, false,
		exitElapsed + recovery - 0.1f, recovery);
	if (!finalWindow.blocked || !finalWindow.queueAllowed) {
		return false;
	}

	const auto early = EvaluateRepeatTiming(stale, false,
		exitElapsed + recovery - 0.3f, recovery);
	if (!early.blocked || early.queueAllowed) {
		return false;
	}

	const auto expired = EvaluateRepeatTiming(stale, false, exitElapsed + recovery, recovery);
	if (expired.blocked || expired.remaining != 0.0f || !expired.queueAllowed) {
		return false;
	}

	stale.Reset();
	const auto reset = EvaluateRepeatTiming(stale, false, exitElapsed, recovery);
	if (reset.blocked) {
		return false;
	}

	RecoveryTimer zero{};
	zero.Record(exitElapsed);
	const auto zeroActive = EvaluateRepeatTiming(zero, true, exitElapsed, 0.0f);
	if (zeroActive.blocked || !zeroActive.queueAllowed || zeroActive.remaining != 0.0f) {
		return false;
	}
	const auto zeroPost = EvaluateRepeatTiming(zero, false, exitElapsed, 0.0f);
	if (zeroPost.blocked || !zeroPost.queueAllowed) {
		return false;
	}
	return true;
}
static_assert(AirStingerRecoveryScenarioPasses(), "Air Stinger post-move recovery timing");

constexpr bool ShouldArmRepeatBuffer(bool freshManagedPress, bool remapped, bool queueAllowed) {
	return freshManagedPress && !remapped && queueAllowed;
}

constexpr bool TryArmRepeatBuffer(BufferedRepeatInput& buffer, bool freshManagedPress, bool remapped,
	bool queueAllowed, AerialMove move, float pressElapsed) {
	if (!ShouldArmRepeatBuffer(freshManagedPress, remapped, queueAllowed)) {
		return false;
	}
	buffer.Arm(move, pressElapsed);
	return true;
}

constexpr bool RepeatBufferScenarioPasses() {
	if (!RepeatBufferAllowsRemaining(0.0f) || !RepeatBufferAllowsRemaining(0.19f) ||
		!RepeatBufferAllowsRemaining(kRepeatInputBufferWindow)) {
		return false;
	}
	if (RepeatBufferAllowsRemaining(kRepeatInputBufferWindow + 0.01f)) {
		return false;
	}

	constexpr float pressElapsed = 1.0f;
	BufferedRepeatInput buffer{};
	if (!TryArmRepeatBuffer(buffer, true, false, true, AerialMove::DanteWhirlwind, pressElapsed)) {
		return false;
	}
	if (!buffer.IsActive() || buffer.IsExpired(pressElapsed + 0.19f) ||
		buffer.IsExpired(pressElapsed + kRepeatInputBufferWindow) ||
		!buffer.IsExpired(pressElapsed + 0.201f) ||
		!buffer.IsExpired(pressElapsed + 0.21f)) {
		return false;
	}

	// Held or synthetic edges must not refill the buffer or extend its expiry.
	const float expiresAt = buffer.expiresAt;
	if (TryArmRepeatBuffer(buffer, false, false, true, AerialMove::DanteWhirlwind, pressElapsed + 0.05f) ||
		buffer.expiresAt != expiresAt) {
		return false;
	}
	if (ShouldArmRepeatBuffer(true, true, true)) {
		return false;
	}
	return true;
}
static_assert(RepeatBufferScenarioPasses(), "Aerial repeat input buffer window");

struct RepeatState {
	RecoveryTimer recovery;
	uint8 ordinal = 0;
};

struct ActiveRuntime {
	AerialMove move = AerialMove::Count;
	bool active = false;
	float executionAge = 0.0f;
	uint32 executionSerial = 0;
	float entryHorizontalPull = 0.0f;
	bool popUpApplied = false;
	bool nativeHorizontalApplied = false;
	bool carryHInit = false;
	bool carryVInit = false;
	bool carryHorizontalApplied = false;
	float carryH = 0.0f;
	float carryHM = 0.0f;
	float carryV = 0.0f;
	float carryVM = 0.0f;
};

struct FreshRepeatInput {
	AerialMove move = AerialMove::Count;
	float pressElapsed = 0.0f;
	bool cooldownBlocked = false;
	bool queueAllowed = false;
	bool applied = false;
	bool groundChain = false;

	constexpr bool IsActive() const {
		return move < AerialMove::Count;
	}
};

struct RetryRepeatInput {
	AerialMove move = AerialMove::Count;
	bool eligible = false;

	constexpr bool IsActive() const {
		return move < AerialMove::Count;
	}
};

struct SelectedAerialMoveState {
	AerialMove move = AerialMove::Count;
	bool applied = false;
	bool groundChain = false;

	constexpr bool IsActive() const {
		return move < AerialMove::Count;
	}
};

struct ActorState {
	const PlayerActorData* owner = nullptr;
	float elapsed = 0.0f;
	RepeatState repeat[kMoveCount];
	ActiveRuntime active;
	uint32 nextExecutionSerial = 0;
	bool controllerActive = false;
	bool gravityRanInController = false;
	bool jumpCancelLatched = false;
	bool landingLatched = false;
	float groundedSince = -1.0f;
	bool lunarPhaseGrounded = false;
	AerialMove exactScopeMove = AerialMove::Count;
	bool exactScopeActive = false;
	uint8 pendingMove = kMoveCount;
	uint8 pendingAction = 0;
	float pendingEntryHorizontalPull = 0.0f;
	bool pendingRecorded = false;
	AerialMove stingerInProgress = AerialMove::Count;
	BufferedRepeatInput bufferedRepeat;
	FreshRepeatInput freshRepeat;
	RetryRepeatInput retryRepeat;
	SelectedAerialMoveState selectedAerial;
	bool repeatInputScoped = false;
	uintptr_t tornadoCarried[8]{};
	uint8 tornadoCarriedCount = 0;
	float tornadoLastY = 0.0f;
	bool tornadoLastYValid = false;
};

ActorState s_states[PLAYER_COUNT][CHARACTER_COUNT][ENTITY_COUNT];

float ClampFinite(float value, float minValue, float maxValue, float fallback) {
	if (!std::isfinite(value)) {
		return fallback;
	}
	return std::clamp(value, minValue, maxValue);
}

bool ResolveTrackedIndices(PlayerActorData& actorData, uint8& playerIndex, uint8& characterIndex, uint8& entityIndex) {
	if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) {
		return false;
	}
	if (activeConfig.Actor.enable) {
		playerIndex = actorData.newPlayerIndex;
		characterIndex = actorData.newCharacterIndex;
		entityIndex = actorData.newEntityIndex;
		if (playerIndex >= PLAYER_COUNT || characterIndex >= CHARACTER_COUNT || entityIndex >= ENTITY_COUNT) {
			return false;
		}
		auto& newActorData = GetNewActorData(playerIndex, characterIndex, entityIndex);
		if (newActorData.baseAddr != reinterpret_cast<byte8*>(&actorData)) {
			return false;
		}
		if (entityIndex == ENTITY::CLONE) {
			auto& playerData = GetPlayerData(playerIndex);
			auto& mainRef = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
			if (!mainRef.baseAddr ||
				reinterpret_cast<PlayerActorData*>(mainRef.baseAddr)->cloneActorBaseAddr != reinterpret_cast<byte8*>(&actorData)) {
				return false;
			}
		}
	} else {
		playerIndex = 0;
		characterIndex = 0;
		entityIndex = actorData.isClone ? ENTITY::CLONE : ENTITY::MAIN;
	}
	return true;
}

ActorState* GetState(PlayerActorData& actorData, uint8& playerIndex, uint8& characterIndex, uint8& entityIndex) {
	if (!ResolveTrackedIndices(actorData, playerIndex, characterIndex, entityIndex)) {
		return nullptr;
	}
	if (activeConfig.Actor.enable &&
		!CrimsonGameplay::IsActiveCharacterActor(reinterpret_cast<byte8*>(&actorData))) {
		return nullptr;
	}
	auto& state = s_states[playerIndex][characterIndex][entityIndex];
	if (state.owner != &actorData) {
		state = ActorState{};
		state.owner = &actorData;
	}
	return &state;
}

ActorState* GetTrackedState(PlayerActorData& actorData, bool createIfMissing) {
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	if (!ResolveTrackedIndices(actorData, playerIndex, characterIndex, entityIndex)) {
		return nullptr;
	}
	auto& state = s_states[playerIndex][characterIndex][entityIndex];
	if (state.owner != &actorData) {
		if (!createIfMissing) {
			return nullptr;
		}
		state = ActorState{};
		state.owner = &actorData;
	}
	return &state;
}

enum class RepeatInputLane : uint8 {
	Melee,
	Style,
};

constexpr uint8 kBeowulfVergilRecordWeapon = static_cast<uint8>(WEAPON::BEOWULF_VERGIL - WEAPON::YAMATO_VERGIL);
constexpr uint8 kForceEdgeRecordWeapon = static_cast<uint8>(WEAPON::YAMATO_FORCE_EDGE - WEAPON::YAMATO_VERGIL);

RepeatInputLane RepeatLaneForMove(AerialMove move) {
	return move == AerialMove::DanteTornado ? RepeatInputLane::Style : RepeatInputLane::Melee;
}

uint8 RepeatLaneKind(RepeatInputLane lane) {
	return lane == RepeatInputLane::Style ? MOVE_RECORD::KIND_STYLE : MOVE_RECORD::KIND_MELEE;
}

byte16 RepeatLaneBinding(RepeatInputLane lane) {
	return GetBinding(lane == RepeatInputLane::Style ? BINDING::STYLE_ACTION : BINDING::MELEE_ATTACK);
}

byte16 RepeatButtonBindingForMove(AerialMove move) {
	return RepeatLaneBinding(RepeatLaneForMove(move));
}

constexpr uint8 ResolveVergilMeleeWeaponId(uint32 activeIndex, const uint8* relocatedWeapons) {
	if (activeIndex >= MELEE_WEAPON_COUNT_VERGIL) {
		return WEAPON::MAX;
	}
	return relocatedWeapons ? relocatedWeapons[activeIndex] :
		static_cast<uint8>(WEAPON::YAMATO_VERGIL + activeIndex);
}

constexpr bool VergilMeleeWeaponMappingScenarioPasses() {
	constexpr uint8 relocatedBank[MELEE_WEAPON_COUNT_VERGIL] = {
		WEAPON::YAMATO_FORCE_EDGE, WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL,
	};
	return ResolveVergilMeleeWeaponId(1, relocatedBank) == WEAPON::YAMATO_VERGIL &&
		ResolveVergilMeleeWeaponId(1, nullptr) == WEAPON::BEOWULF_VERGIL &&
		ResolveVergilMeleeWeaponId(2, nullptr) == WEAPON::YAMATO_FORCE_EDGE &&
		ResolveVergilMeleeWeaponId(MELEE_WEAPON_COUNT_VERGIL, relocatedBank) == WEAPON::MAX &&
		ResolveVergilMeleeWeaponId(0xFFFFFFFFu, relocatedBank) == WEAPON::MAX;
}
static_assert(VergilMeleeWeaponMappingScenarioPasses(), "Aerial Vergil melee weapon index mapping");

constexpr bool VergilQueuedWeaponScenarioPasses() {
	constexpr uint8 relocatedBank[MELEE_WEAPON_COUNT_VERGIL] = {
		WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE,
	};
	constexpr uint8 activeYamato = ResolveVergilMeleeWeaponId(0, nullptr);
	constexpr uint8 requestedBeowulf = ResolveVergilMeleeWeaponId(1, relocatedBank);
	constexpr uint8 promotedBeowulf = ResolveVergilMeleeWeaponId(1, nullptr);
	return activeYamato == WEAPON::YAMATO_VERGIL &&
		requestedBeowulf == WEAPON::BEOWULF_VERGIL &&
		activeYamato != requestedBeowulf &&
		promotedBeowulf == requestedBeowulf &&
		ResolveVergilMeleeWeaponId(0, relocatedBank) == activeYamato;
}
static_assert(VergilQueuedWeaponScenarioPasses(), "Aerial Vergil queued weapon chord scenario");

uint8 GetLiveMeleeWeaponId(const PlayerActorData& actorData) {
	// The actor system relocates the live weapon slot array to newWeapons.
	const bool relocated = activeConfig.Actor.enable;
	if (actorData.character == CHARACTER::VERGIL) {
		return ResolveVergilMeleeWeaponId(actorData.activeMeleeWeaponIndex,
			relocated ? actorData.newWeapons : nullptr);
	}
	const uint8* slots = relocated ? actorData.newWeapons : actorData.weapons;
	const size_t slotCount = relocated ? sizeof(actorData.newWeapons) : sizeof(actorData.weapons);
	if (static_cast<size_t>(actorData.meleeWeaponIndex) >= slotCount) {
		return WEAPON::MAX;
	}
	return slots[actorData.meleeWeaponIndex];
}

uint8 GetRequestedVergilMeleeWeaponId(const PlayerActorData& actorData) {
	const bool relocated = activeConfig.Actor.enable;
	return ResolveVergilMeleeWeaponId(actorData.queuedMeleeWeaponIndex,
		relocated ? actorData.newWeapons : nullptr);
}

uint8 GetMoveCheckWeaponId(const PlayerActorData& actorData) {
	// Matches CPlMoveCheckWeapon_sub_1401E7060, Vergil is checked against his queued weapon (+0x6488)
	return actorData.character == CHARACTER::VERGIL
		? GetRequestedVergilMeleeWeaponId(actorData)
		: GetLiveMeleeWeaponId(actorData);
}

bool MoveGatesPass(const PlayerActorData& actorData, AerialMove move, uint8 weapon) {
	switch (move) {
	case AerialMove::DanteWhirlwind:
		return actorData.character == CHARACTER::DANTE && weapon == WEAPON::AGNI_RUDRA &&
			ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::AGNI_RUDRA_WHIRLWIND_AIR];
	case AerialMove::DanteRisingDragon:
		return actorData.character == CHARACTER::DANTE && weapon == WEAPON::BEOWULF_DANTE &&
			activeCrimsonGameplay.Gameplay.General.extramoves &&
			ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::BEOWULF_RISING_DRAGON_AIR];
	case AerialMove::DanteTornado:
		// Darkslayer sits on Swordmaster and owns Style, so no Tornado while it's on
		return actorData.character == CHARACTER::DANTE && weapon == WEAPON::BEOWULF_DANTE &&
			actorData.style == STYLE::SWORDMASTER &&
			activeCrimsonGameplay.Gameplay.General.extramoves &&
			ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::SWORDMASTER_MODDED_MOVES] &&
			ExpConfig::missionExpDataDante.styleLevels[STYLE::SWORDMASTER] >= 2 &&
			!CrimsonDarkslayer::IsActive(const_cast<PlayerActorData&>(actorData));
	case AerialMove::DanteAirStinger:
		return actorData.character == CHARACTER::DANTE && weapon == WEAPON::REBELLION &&
			activeCrimsonGameplay.Gameplay.General.extramoves &&
			ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::REBELLION_STINGER_AIR];
	case AerialMove::VergilRisingSun:
		return actorData.character == CHARACTER::VERGIL && weapon == WEAPON::BEOWULF_VERGIL &&
			activeCrimsonGameplay.Gameplay.General.extramoves &&
			ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::BEOWULF_RISING_SUN_AIR] &&
			ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::BEOWULF_RISING_SUN];
	case AerialMove::VergilLunarPhase:
		return actorData.character == CHARACTER::VERGIL && weapon == WEAPON::BEOWULF_VERGIL &&
			activeCrimsonGameplay.Gameplay.General.extramoves &&
			ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::BEOWULF_LUNAR_PHASE_AIR];
	case AerialMove::VergilAirStinger:
		return actorData.character == CHARACTER::VERGIL && weapon == WEAPON::YAMATO_FORCE_EDGE &&
			activeCrimsonGameplay.Gameplay.General.extramoves &&
			ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::YAMATO_FORCE_EDGE_STINGER_AIR];
	default:
		return false;
	}
}

AerialMove ClassifyFreshAerialMove(PlayerActorData& actorData, byte16 pressedButtons) {
	if (!(actorData.state & STATE::IN_AIR)) {
		return AerialMove::Count;
	}
	const uint8 weapon = GetMoveCheckWeaponId(actorData);
	const bool lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON)) != 0;
	const uint8 tiltDirection = GetRelativeTiltDirection(actorData);
	const bool meleePressed = (pressedButtons & GetBinding(BINDING::MELEE_ATTACK)) != 0;
	const bool stylePressed = (pressedButtons & GetBinding(BINDING::STYLE_ACTION)) != 0;

	if (actorData.character == CHARACTER::DANTE) {
		if (meleePressed && lockOn && tiltDirection == TILT_DIRECTION::DOWN) {
			if (MoveGatesPass(actorData, AerialMove::DanteWhirlwind, weapon)) {
				return AerialMove::DanteWhirlwind;
			}
			if (MoveGatesPass(actorData, AerialMove::DanteRisingDragon, weapon)) {
				return AerialMove::DanteRisingDragon;
			}
		}
		if (meleePressed && lockOn && tiltDirection == TILT_DIRECTION::UP &&
			MoveGatesPass(actorData, AerialMove::DanteAirStinger, weapon)) {
			return AerialMove::DanteAirStinger;
		}
		if (stylePressed && MoveGatesPass(actorData, AerialMove::DanteTornado, weapon)) {
			const bool swapped = activeCrimsonGameplay.Gameplay.Dante.swapHammerVocalnoInputs;
			const bool eligibleDirection = !lockOn ||
				(tiltDirection != TILT_DIRECTION::DOWN &&
					(!swapped || tiltDirection != TILT_DIRECTION::UP));
			if (eligibleDirection) {
				return AerialMove::DanteTornado;
			}
		}
		return AerialMove::Count;
	}

	if (actorData.character == CHARACTER::VERGIL && meleePressed && lockOn) {
		if (tiltDirection == TILT_DIRECTION::DOWN &&
			MoveGatesPass(actorData, AerialMove::VergilRisingSun, weapon)) {
			return AerialMove::VergilRisingSun;
		}
		if (tiltDirection == TILT_DIRECTION::UP) {
			if (MoveGatesPass(actorData, AerialMove::VergilLunarPhase, weapon)) {
				return AerialMove::VergilLunarPhase;
			}
			if (MoveGatesPass(actorData, AerialMove::VergilAirStinger, weapon)) {
				return AerialMove::VergilAirStinger;
			}
		}
	}
	return AerialMove::Count;
}

bool RepeatMoveGatesPass(const PlayerActorData& actorData, AerialMove move) {
	return (actorData.state & STATE::IN_AIR) &&
		MoveGatesPass(actorData, move, GetMoveCheckWeaponId(actorData));
}

RepeatRecoveryStatus EvaluateRepeatRecovery(const ActorState& state, AerialMove move) {
	const uint8 moveIndex = static_cast<uint8>(move);
	if (moveIndex >= kMoveCount) {
		return RepeatRecoveryStatus{true, false, 0.0f};
	}
	ClampTuning(move);
	const float recovery = g_tuning[moveIndex].repeatRecoveryTime;
	const bool inProgress = state.stingerInProgress == move;
	return EvaluateRepeatTiming(state.repeat[moveIndex].recovery, inProgress, state.elapsed, recovery);
}

bool IsRepeatRecoveryBlocked(const ActorState& state, AerialMove move, float* remaining) {
	const auto status = EvaluateRepeatRecovery(state, move);
	if (remaining) {
		*remaining = status.remaining;
	}
	return status.blocked;
}

bool IsDirectDragonSourceRecord(const PlayerActorData& actorData, const MoveRecord& record) {
	return actorData.character == CHARACTER::DANTE &&
		record.kind == MOVE_RECORD::KIND_COMMAND &&
		record.action == ACTION_DANTE::BEOWULF_RISING_DRAGON_LAUNCH &&
		record.weapon == WEAPON::BEOWULF_DANTE;
}

bool IsNativeStingerRecord(const PlayerActorData& actorData, const MoveRecord& record) {
	if (actorData.character == CHARACTER::DANTE) {
		return record.weapon == WEAPON::REBELLION &&
			(record.action == ACTION_DANTE::REBELLION_STINGER_LEVEL_1 ||
				record.action == ACTION_DANTE::REBELLION_STINGER_LEVEL_2);
	}
	if (actorData.character == CHARACTER::VERGIL) {
		return record.weapon == kForceEdgeRecordWeapon &&
			(record.action == ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_1 ||
				record.action == ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_2);
	}
	return false;
}

bool IsStandaloneCrimsonAirCandidate(PlayerActorData& actorData, const MoveRecord& record) {
	if (!(actorData.state & STATE::IN_AIR)) {
		return false;
	}
	if (IsNativeStingerRecord(actorData, record) || IsDirectDragonSourceRecord(actorData, record)) {
		return true;
	}
	if (actorData.character == CHARACTER::VERGIL) {
		return record.kind == MOVE_RECORD::KIND_COMMAND &&
			record.weapon == kBeowulfVergilRecordWeapon && record.action == ACTION_VERGIL::BEOWULF_RISING_SUN;
	}
	if (actorData.character != CHARACTER::DANTE) {
		return false;
	}
	switch (record.action) {
	case ACTION_DANTE::CERBERUS_SWING:
		return record.kind == MOVE_RECORD::KIND_MELEE && record.weapon == WEAPON::CERBERUS &&
			IsAirRevolverInput((actorData.buttons[0] & GetBinding(BINDING::LOCK_ON)) != 0,
				GetRelativeTiltDirection(actorData));
	case ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH:
	case ACTION_DANTE::DARKSLAYER_AERIAL_CLEAVE:
	case ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_1:
	case ACTION_DANTE::DARKSLAYER_AERIAL_RAVE_PART_2:
		return record.kind == MOVE_RECORD::KIND_STYLE;
	default:
		return false;
	}
}

bool IsNativeRecordForMove(const PlayerActorData& actorData, const MoveRecord& record, AerialMove move,
	bool allowDragonDirectSource) {
	switch (move) {
	case AerialMove::DanteWhirlwind:
		return actorData.character == CHARACTER::DANTE &&
			record.kind == MOVE_RECORD::KIND_MELEE &&
			record.action == ACTION_DANTE::AGNI_RUDRA_AERIAL_CROSS &&
			record.weapon == WEAPON::AGNI_RUDRA;
	case AerialMove::DanteRisingDragon:
		if (actorData.character != CHARACTER::DANTE || record.weapon != WEAPON::BEOWULF_DANTE) {
			return false;
		}
		if (record.kind == MOVE_RECORD::KIND_MELEE && record.action == ACTION_DANTE::BEOWULF_KILLER_BEE) {
			return true;
		}
		return allowDragonDirectSource && record.kind == MOVE_RECORD::KIND_COMMAND &&
			record.action == ACTION_DANTE::BEOWULF_RISING_DRAGON_LAUNCH;
	case AerialMove::DanteTornado:
		return actorData.character == CHARACTER::DANTE &&
			record.kind == MOVE_RECORD::KIND_STYLE &&
			record.action == ACTION_DANTE::BEOWULF_THE_HAMMER &&
			record.weapon == WEAPON::BEOWULF_DANTE;
	case AerialMove::DanteAirStinger:
		// Lock-on + forward can also offer the stock Stinger command record in air, gate that too
		return actorData.character == CHARACTER::DANTE && record.weapon == WEAPON::REBELLION &&
			((record.kind == MOVE_RECORD::KIND_MELEE && record.action == ACTION_DANTE::REBELLION_HELM_BREAKER) ||
				IsNativeStingerRecord(actorData, record));
	case AerialMove::VergilRisingSun:
	case AerialMove::VergilLunarPhase:
		return actorData.character == CHARACTER::VERGIL &&
			record.kind == MOVE_RECORD::KIND_MELEE &&
			record.weapon == kBeowulfVergilRecordWeapon &&
			(record.action == ACTION_VERGIL::BEOWULF_STARFALL_LEVEL_1 ||
				record.action == ACTION_VERGIL::BEOWULF_STARFALL_LEVEL_2);
	case AerialMove::VergilAirStinger:
		return actorData.character == CHARACTER::VERGIL && record.weapon == kForceEdgeRecordWeapon &&
			((record.kind == MOVE_RECORD::KIND_MELEE &&
				 (record.action == ACTION_VERGIL::YAMATO_FORCE_EDGE_HELM_BREAKER_LEVEL_1 ||
					 record.action == ACTION_VERGIL::YAMATO_FORCE_EDGE_HELM_BREAKER_LEVEL_2)) ||
				IsNativeStingerRecord(actorData, record));
	default:
		return false;
	}
}

bool IsSelectedSourceAction(const PlayerActorData& actorData, AerialMove move) {
	const uint8 action = actorData.action;
	switch (move) {
	case AerialMove::DanteWhirlwind:
		return actorData.character == CHARACTER::DANTE && action == ACTION_DANTE::AGNI_RUDRA_AERIAL_CROSS;
	case AerialMove::DanteRisingDragon:
		return actorData.character == CHARACTER::DANTE &&
			(action == ACTION_DANTE::BEOWULF_KILLER_BEE || action == ACTION_DANTE::BEOWULF_RISING_DRAGON_LAUNCH);
	case AerialMove::DanteTornado:
		return actorData.character == CHARACTER::DANTE && action == ACTION_DANTE::BEOWULF_THE_HAMMER;
	case AerialMove::DanteAirStinger:
		return actorData.character == CHARACTER::DANTE &&
			(action == ACTION_DANTE::REBELLION_HELM_BREAKER ||
				action == ACTION_DANTE::REBELLION_STINGER_LEVEL_1 ||
				action == ACTION_DANTE::REBELLION_STINGER_LEVEL_2);
	case AerialMove::VergilRisingSun:
	case AerialMove::VergilLunarPhase:
		return actorData.character == CHARACTER::VERGIL &&
			(action == ACTION_VERGIL::BEOWULF_STARFALL_LEVEL_1 ||
				action == ACTION_VERGIL::BEOWULF_STARFALL_LEVEL_2);
	case AerialMove::VergilAirStinger:
		return actorData.character == CHARACTER::VERGIL &&
			(action == ACTION_VERGIL::YAMATO_FORCE_EDGE_HELM_BREAKER_LEVEL_1 ||
				action == ACTION_VERGIL::YAMATO_FORCE_EDGE_HELM_BREAKER_LEVEL_2 ||
				action == ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_1 ||
				action == ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_2);
	default:
		return false;
	}
}

bool IsMoveForCharacter(uint8 character, AerialMove move) {
	switch (move) {
	case AerialMove::DanteWhirlwind:
	case AerialMove::DanteRisingDragon:
	case AerialMove::DanteTornado:
	case AerialMove::DanteAirStinger:
		return character == CHARACTER::DANTE;
	case AerialMove::VergilRisingSun:
	case AerialMove::VergilLunarPhase:
	case AerialMove::VergilAirStinger:
		return character == CHARACTER::VERGIL;
	default:
		return false;
	}
}

bool IsExactEntryMove(AerialMove move) {
	return move == AerialMove::DanteWhirlwind || move == AerialMove::DanteRisingDragon;
}

bool IsRemapConfirmedMove(AerialMove move) {
	return move == AerialMove::DanteAirStinger || move == AerialMove::VergilAirStinger;
}

bool HasTrackedExactMoveState(const ActorState& state) {
	if (state.active.active && IsExactEntryMove(state.active.move)) {
		return true;
	}
	if (state.pendingMove < kMoveCount && IsExactEntryMove(static_cast<AerialMove>(state.pendingMove))) {
		return true;
	}
	if (state.exactScopeActive) {
		return true;
	}
	const uint8 whirlwind = static_cast<uint8>(AerialMove::DanteWhirlwind);
	const uint8 risingDragon = static_cast<uint8>(AerialMove::DanteRisingDragon);
	return state.repeat[whirlwind].recovery.hasExecuted || state.repeat[whirlwind].ordinal != 0 ||
		state.repeat[risingDragon].recovery.hasExecuted || state.repeat[risingDragon].ordinal != 0;
}

// GetState gates on IsActiveCharacterActor, keep already owned exact move state through gravity and update.
ActorState* GetStateOrExactOwnedForMove(PlayerActorData& actorData, AerialMove move,
	uint8& playerIndex, uint8& characterIndex, uint8& entityIndex) {
	if (auto* state = GetState(actorData, playerIndex, characterIndex, entityIndex)) {
		return state;
	}
	if (!IsExactEntryMove(move)) {
		return nullptr;
	}
	return GetTrackedState(actorData, false);
}

ActorState* GetStateOrExactOwned(PlayerActorData& actorData,
	uint8& playerIndex, uint8& characterIndex, uint8& entityIndex) {
	if (auto* state = GetState(actorData, playerIndex, characterIndex, entityIndex)) {
		return state;
	}
	auto* state = GetTrackedState(actorData, false);
	if (!state || !HasTrackedExactMoveState(*state)) {
		return nullptr;
	}
	return state;
}

AerialMove MoveForAction(uint8 character, uint8 action) {
	if (character == CHARACTER::DANTE) {
		switch (action) {
		case ACTION_DANTE::AGNI_RUDRA_WHIRLWIND_LAUNCH:
			return AerialMove::DanteWhirlwind;
		case ACTION_DANTE::BEOWULF_RISING_DRAGON_LAUNCH:
			return AerialMove::DanteRisingDragon;
		case ACTION_DANTE::BEOWULF_TORNADO:
			return AerialMove::DanteTornado;
		case ACTION_DANTE::REBELLION_STINGER_LEVEL_1:
		case ACTION_DANTE::REBELLION_STINGER_LEVEL_2:
			return AerialMove::DanteAirStinger;
		default:
			return AerialMove::Count;
		}
	}
	if (character == CHARACTER::VERGIL) {
		switch (action) {
		case ACTION_VERGIL::BEOWULF_RISING_SUN:
			return AerialMove::VergilRisingSun;
		case ACTION_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_1:
		case ACTION_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_2:
			return AerialMove::VergilLunarPhase;
		case ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_1:
		case ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_2:
			return AerialMove::VergilAirStinger;
		default:
			return AerialMove::Count;
		}
	}
	return AerialMove::Count;
}

// Air Stinger recovery starts when the Stinger action ends, not at the remap.
bool SyncAirStingerProgress(PlayerActorData& actorData, ActorState& state) {
	if (state.stingerInProgress >= AerialMove::Count) {
		return false;
	}
	const AerialMove move = state.stingerInProgress;
	if (!IsRemapConfirmedMove(move)) {
		state.stingerInProgress = AerialMove::Count;
		return false;
	}
	if (MoveForAction(actorData.character, actorData.action) == move) {
		return true;
	}
	state.stingerInProgress = AerialMove::Count;
	state.repeat[static_cast<uint8>(move)].recovery.Record(state.elapsed);
	return false;
}

bool IsRuntimeActiveForAction(PlayerActorData& actorData, const ActorState& state) {
	const auto& runtime = state.active;
	if (!runtime.active || runtime.move >= AerialMove::Count) {
		return false;
	}
	if (!IsMoveForCharacter(actorData.character, runtime.move)) {
		return false;
	}
	if (MoveForAction(actorData.character, actorData.action) != runtime.move) {
		return false;
	}
	if (IsExactEntryMove(runtime.move)) {
		return (actorData.state & STATE::IN_AIR) != 0;
	}
	return (actorData.state & STATE::IN_AIR) && actorData.eventData[0].event == ACTOR_EVENT::ATTACK;
}

bool IsExactMoveActiveFor(PlayerActorData& actorData, const ActorState& state, AerialMove move) {
	return IsExactEntryMove(move) && state.active.move == move && IsRuntimeActiveForAction(actorData, state);
}

void ClearActiveRuntime(ActiveRuntime& runtime) {
	runtime = ActiveRuntime{};
}

bool IsGroundLunarPhaseChain(const PlayerActorData& actorData, const ActorState& state) {
	return actorData.character == CHARACTER::VERGIL && state.lunarPhaseGrounded;
}

// Same as ExecuteWhirlwindLaunchMove_sub_1401FFFF0, stock Lunar Phase/Rising Sun are ground moves so nothing lands them
bool TryLandVergilAerial(PlayerActorData& actorData, ActiveRuntime& runtime) {
	if (!runtime.active ||
		(runtime.move != AerialMove::VergilRisingSun && runtime.move != AerialMove::VergilLunarPhase) ||
		MoveForAction(actorData.character, actorData.action) != runtime.move ||
		actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {
		return false;
	}
	float fallingValue = actorData.verticalPull;
	if (runtime.move == AerialMove::VergilLunarPhase) {
		if (!(fallingValue < 0.0f) && actorData.recoverState[0] != 4) {
			return false;
		}
	} else {
		if (!(runtime.carryV < 0.0f) && !(fallingValue < 0.0f)) {
			return false;
		}
		if (runtime.carryV < 0.0f) {
			fallingValue = runtime.carryV;
		}
	}
	if (!CrimsonReversedCalls::IsCPlGrounded_sub_1401E8470((uintptr_t)&actorData, (std::min)(fallingValue, 0.0f))) {
		return false;
	}
	CrimsonReversedCalls::LandCPlayer_sub_1401E04A0((uintptr_t)&actorData);
	ClearActiveRuntime(runtime);
	return true;
}

void PruneActiveTracking(PlayerActorData& actorData, ActorState& state) {
	if (state.active.active && !IsRuntimeActiveForAction(actorData, state)) {
		ClearActiveRuntime(state.active);
		state.exactScopeActive = false;
		state.exactScopeMove = AerialMove::Count;
	}
}

void ResetRepeatCounts(ActorState& state) {
	for (auto& repeat : state.repeat) {
		repeat.recovery.Reset();
		repeat.ordinal = 0;
	}
	state.stingerInProgress = AerialMove::Count;
	state.bufferedRepeat.Clear();
}

void ResetRepeatHistory(ActorState& state) {
	ResetRepeatCounts(state);
	ClearActiveRuntime(state.active);
	state.exactScopeActive = false;
	state.exactScopeMove = AerialMove::Count;
	state.pendingMove = kMoveCount;
	state.pendingAction = 0;
	state.pendingEntryHorizontalPull = 0.0f;
	state.pendingRecorded = false;
	state.freshRepeat = FreshRepeatInput{};
	state.retryRepeat = RetryRepeatInput{};
	state.selectedAerial = SelectedAerialMoveState{};
	state.repeatInputScoped = false;
}

void ProcessEventResets(PlayerActorData& actorData, ActorState& state) {
	const uint8 event = actorData.eventData[0].event;
	const bool jumpCancel = event == ACTOR_EVENT::JUMP_CANCEL;
	if (jumpCancel && !state.jumpCancelLatched) {
		ResetRepeatHistory(state);
	}
	state.jumpCancelLatched = jumpCancel;
	const bool landing = event == ACTOR_EVENT::LANDING;
	if (landing && !state.landingLatched) {
		ResetRepeatHistory(state);
	}
	state.landingLatched = landing;
}

// Pending comes from the airborne remap, confirm at the native move entry rather than the controller part.
bool TryConfirmPendingExactMove(PlayerActorData& actorData, ActorState& state, AerialMove move) {
	const uint8 moveIndex = static_cast<uint8>(move);
	if (!IsExactEntryMove(move) || !IsMoveForCharacter(actorData.character, move)) {
		return false;
	}
	if (state.pendingMove != moveIndex || state.pendingAction != actorData.action ||
		MoveForAction(actorData.character, actorData.action) != move) {
		return false;
	}
	const float entryHorizontalPull = state.pendingEntryHorizontalPull;
	state.pendingMove = kMoveCount;
	state.pendingAction = 0;
	state.pendingEntryHorizontalPull = 0.0f;
	state.pendingRecorded = false;
	if (!(actorData.state & STATE::IN_AIR)) {
		return false;
	}
	state.active = ActiveRuntime{};
	state.active.move = move;
	state.active.active = true;
	++state.nextExecutionSerial;
	if (state.nextExecutionSerial == 0) {
		state.nextExecutionSerial = 1;
	}
	state.active.executionSerial = state.nextExecutionSerial;
	state.active.entryHorizontalPull = entryHorizontalPull;
	auto& repeat = state.repeat[moveIndex];
	repeat.recovery.Record(state.elapsed);
	IncrementSaturating(repeat.ordinal);
	return true;
}

bool FindTrackedAerialState(const PlayerActorData& actorData, uint8 action, ActorState*& outState, AerialMove& outMove) {
	outState = nullptr;
	outMove = MoveForAction(actorData.character, action);
	if (outMove >= AerialMove::Count) {
		return false;
	}
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetStateOrExactOwnedForMove(const_cast<PlayerActorData&>(actorData), outMove, playerIndex, characterIndex, entityIndex);
	if (!state || !state->active.active || actorData.action != action ||
		!IsRuntimeActiveForAction(const_cast<PlayerActorData&>(actorData), *state) ||
		state->active.move != outMove) {
		return false;
	}
	outState = state;
	return true;
}

bool MoveUsesNativeGravity(AerialMove move) {
	switch (move) {
	case AerialMove::DanteWhirlwind:
	case AerialMove::DanteRisingDragon:
	case AerialMove::DanteTornado:
	case AerialMove::VergilLunarPhase:
		return true;
	default:
		return false;
	}
}

bool SupportsRepeatFallMultiplier(AerialMove move) {
	return move == AerialMove::DanteTornado ||
		move == AerialMove::VergilRisingSun ||
		move == AerialMove::VergilLunarPhase;
}

float RepeatFallFactor(AerialMove move, const Tuning& tuning, uint8 ordinal) {
	if (!SupportsRepeatFallMultiplier(move) || ordinal <= 1 || tuning.repeatFallMultiplier == 1.0f) {
		return 1.0f;
	}
	if (move == AerialMove::DanteTornado) {
		return tuning.repeatFallMultiplier;
	}
	const float ramp = 1.0f + (tuning.repeatFallMultiplier - 1.0f) * static_cast<float>(ordinal - 1);
	return std::clamp(ramp, 0.0f, kRepeatFallMax);
}

bool IsCarryPhase(const PlayerActorData& actorData, AerialMove move) {
	const uint8 state = actorData.recoverState[0];
	switch (move) {
	case AerialMove::DanteWhirlwind:
	case AerialMove::DanteRisingDragon:
		return state <= 2;
	case AerialMove::DanteTornado:
		return state < 2;
	case AerialMove::DanteAirStinger:
	case AerialMove::VergilAirStinger:
		return state == 1 || state == 2;
	case AerialMove::VergilRisingSun:
		return state <= 1;
	case AerialMove::VergilLunarPhase:
		return state < 4;
	default:
		return false;
	}
}

float ComputeVerticalScale(const Tuning& tuning, float frame) {
	if (!std::isfinite(frame)) {
		frame = 0.0f;
	}
	if (frame >= tuning.fallStartFrame) {
		return tuning.freeFallMultiplier;
	}
	if (frame >= tuning.floatRampStartFrame) {
		const float range = (std::max)(tuning.fallStartFrame - tuning.floatRampStartFrame, 1.0f);
		const float alpha = std::clamp((frame - tuning.floatRampStartFrame) / range, 0.0f, 1.0f);
		return tuning.floatMultiplier + (tuning.floatMultiplierEnd - tuning.floatMultiplier) * alpha;
	}
	return tuning.floatMultiplier;
}

float ComputeVerticalMultiplier(float nativeMultiplier, const Tuning& tuning, float frame, float repeatFallFactor) {
	float value = nativeMultiplier;
	if (repeatFallFactor != 1.0f) {
		if (value < 0.0f) {
			value *= repeatFallFactor;
		}
		else if (value == 0.0f) {
			value = kRepeatFallBaseline * repeatFallFactor;
		}
	}
	const float scale = ComputeVerticalScale(tuning, frame);
	if (scale != 1.0f) {
		if (value == 0.0f) {
			value = kVerticalNeutralBaseline;
		}
		value *= scale;
	}
	return std::isfinite(value) ? value : nativeMultiplier;
}

float HorizontalMultiplierForStep(float baseMultiplier, const Tuning& tuning, float pull) {
	if (tuning.xInertiaMultiplier <= 0.0f || pull == 0.0f) {
		return baseMultiplier;
	}
	return baseMultiplier - std::copysign(tuning.xInertiaMultiplier, pull);
}

bool HasHorizontalCapDivisor(const Tuning& tuning) {
	return tuning.xInertiaCap > 0.0f || tuning.xInertiaDivisor != 1.0f;
}

bool HasHorizontalTuning(const Tuning& tuning) {
	return HasHorizontalCapDivisor(tuning) || tuning.xInertiaMultiplier > 0.0f;
}

bool HasVerticalScaleTuning(const Tuning& tuning) {
	return tuning.floatMultiplier != 1.0f || tuning.floatMultiplierEnd != 1.0f ||
		tuning.freeFallMultiplier != 1.0f;
}

float ApplyHorizontalCapDivisorValue(float pull, const Tuning& tuning) {
	pull /= tuning.xInertiaDivisor;
	if (tuning.xInertiaCap > 0.0f) {
		pull = std::clamp(pull, -tuning.xInertiaCap, tuning.xInertiaCap);
	}
	return pull;
}

void ApplyHorizontalCapDivisor(PlayerActorData& actorData, const Tuning& tuning, float entryHorizontalPull) {
	float pull = actorData.horizontalPull;
	if (pull == 0.0f) {
		pull = entryHorizontalPull;
	}
	actorData.horizontalPull = ApplyHorizontalCapDivisorValue(pull, tuning);
}

struct NativeGravityContext {
	float originalVerticalMultiplier = 0.0f;
	float originalHorizontalMultiplier = 0.0f;
	float oldHorizontalPull = 0.0f;
	bool appliedHorizontalDecay = false;
};

bool PrepareNativeGravity(PlayerActorData& actorData, ActorState& state, NativeGravityContext& context) {
	auto& runtime = state.active;
	const bool exactMove = IsExactEntryMove(runtime.move);
	if (exactMove) {
		if (!state.exactScopeActive || state.exactScopeMove != runtime.move ||
			!IsExactMoveActiveFor(actorData, state, runtime.move)) {
			return false;
		}
	} else if (!state.controllerActive || !IsRuntimeActiveForAction(actorData, state)) {
		return false;
	}
	state.gravityRanInController = true;
	if (!MoveUsesNativeGravity(runtime.move)) {
		return false;
	}
	const uint8 moveIndex = static_cast<uint8>(runtime.move);
	ClampTuning(runtime.move);
	const auto& tuning = g_tuning[moveIndex];

	context.originalVerticalMultiplier = actorData.verticalPullMultiplier;
	context.originalHorizontalMultiplier = actorData.horizontalPullMultiplier;

	if (!runtime.popUpApplied) {
		runtime.popUpApplied = true;
		if (runtime.move == AerialMove::DanteTornado) {
			const float next = ComputeTornadoEntryPull(actorData.verticalPull, tuning.popUpInertia);
			if (std::isfinite(next)) {
				actorData.verticalPull = next;
			}
		} else if (!exactMove && tuning.popUpInertia != 0.0f) {
			const float next = actorData.verticalPull + tuning.popUpInertia;
			if (std::isfinite(next)) {
				actorData.verticalPull = next;
			}
		}
	}
	if (!runtime.nativeHorizontalApplied && HasHorizontalCapDivisor(tuning)) {
		runtime.nativeHorizontalApplied = true;
		ApplyHorizontalCapDivisor(actorData, tuning, runtime.entryHorizontalPull);
	}
	context.oldHorizontalPull = actorData.horizontalPull;

	const float frame = runtime.executionAge * 60.0f;
	const float repeatFallFactor = RepeatFallFactor(runtime.move, tuning, state.repeat[moveIndex].ordinal);
	actorData.verticalPullMultiplier = ComputeVerticalMultiplier(
		actorData.verticalPullMultiplier, tuning, frame, repeatFallFactor);

	const float horizontalMultiplier = HorizontalMultiplierForStep(
		actorData.horizontalPullMultiplier, tuning, actorData.horizontalPull);
	context.appliedHorizontalDecay = horizontalMultiplier != actorData.horizontalPullMultiplier;
	actorData.horizontalPullMultiplier = horizontalMultiplier;
	return true;
}

void FinishNativeGravity(PlayerActorData& actorData, const NativeGravityContext& context) {
	if (context.appliedHorizontalDecay) {
		auto& pull = actorData.horizontalPull;
		if ((context.oldHorizontalPull > 0.0f && pull <= 0.0f) ||
			(context.oldHorizontalPull < 0.0f && pull >= 0.0f)) {
			pull = 0.0f;
		}
	}
	actorData.verticalPullMultiplier = context.originalVerticalMultiplier;
	actorData.horizontalPullMultiplier = context.originalHorizontalMultiplier;
}

void ApplyRootOnlyCarry(PlayerActorData& actorData, ActorState& state) {
	auto& runtime = state.active;
	if (!runtime.active || runtime.move >= AerialMove::Count || MoveUsesNativeGravity(runtime.move)) {
		return;
	}
	if (!(actorData.state & STATE::IN_AIR)) {
		return;
	}
	const AerialMove move = runtime.move;
	const uint8 moveIndex = static_cast<uint8>(move);
	ClampTuning(move);
	const auto& tuning = g_tuning[moveIndex];
	const uint8 ordinal = state.repeat[moveIndex].ordinal;
	const float repeatFallFactor = RepeatFallFactor(move, tuning, ordinal);
	const bool hasH = HasHorizontalTuning(tuning);
	const bool hasV = HasVerticalScaleTuning(tuning) || tuning.popUpInertia != 0.0f ||
		repeatFallFactor != 1.0f;
	if (!hasH && !hasV) {
		return;
	}
	if (!IsRuntimeActiveForAction(actorData, state) || !IsCarryPhase(actorData, move)) {
		return;
	}

	if (hasH && !runtime.carryHInit) {
		runtime.carryHInit = true;
		runtime.carryH = actorData.horizontalPull;
		if (runtime.carryH == 0.0f) {
			runtime.carryH = runtime.entryHorizontalPull;
		}
		runtime.carryHM = actorData.horizontalPullMultiplier;
	}
	if (hasV && !runtime.carryVInit) {
		runtime.carryVInit = true;
		runtime.carryV = tuning.popUpInertia;
		runtime.carryVM = 0.0f;
		runtime.popUpApplied = true;
	}
	if (hasH && !runtime.carryHorizontalApplied && HasHorizontalCapDivisor(tuning)) {
		runtime.carryHorizontalApplied = true;
		float pull = runtime.carryH;
		if (pull == 0.0f) {
			pull = runtime.entryHorizontalPull;
		}
		runtime.carryH = ApplyHorizontalCapDivisorValue(pull, tuning);
	}

	const float speed = actorData.speed;
	if (!(speed > 0.0f) || !std::isfinite(speed)) {
		return;
	}
	const float frame = runtime.executionAge * 60.0f;
	const float verticalMultiplier = hasV
		? ComputeVerticalMultiplier(runtime.carryVM, tuning, frame, repeatFallFactor)
		: 0.0f;
	const float horizontalMultiplier = hasH
		? HorizontalMultiplierForStep(runtime.carryHM, tuning, runtime.carryH)
		: 0.0f;

	float dx = 0.0f;
	float dy = 0.0f;
	float dz = 0.0f;
	if (hasV && runtime.carryV < 0.0f &&
		CrimsonReversedCalls::IsCPlGrounded_sub_1401E8470((uintptr_t)&actorData, runtime.carryV)) {
		if (move == AerialMove::VergilRisingSun && TryLandVergilAerial(actorData, runtime)) {
			return;
		}
		runtime.carryV = 0.0f;
		return;
	}
	if (hasH) {
		const float angle = actorData.inertiaRotation * kAngleStep;
		dx = std::sin(angle) * runtime.carryH * speed;
		dz = std::cos(angle) * runtime.carryH * speed;
	}
	if (hasV) {
		dy = runtime.carryV * speed;
	}
	if (!std::isfinite(dx) || !std::isfinite(dy) || !std::isfinite(dz)) {
		return;
	}
	if (hasH) {
		actorData.position.x += dx;
		actorData.position.z += dz;
	}
	if (hasV) {
		actorData.position.y += dy;
	}

	if (hasH) {
		const float oldH = runtime.carryH;
		float nextH = runtime.carryH + horizontalMultiplier * speed;
		if ((oldH > 0.0f && nextH <= 0.0f) || (oldH < 0.0f && nextH >= 0.0f)) {
			nextH = 0.0f;
		}
		runtime.carryH = std::isfinite(nextH) ? nextH : 0.0f;
	}
	if (hasV) {
		float nextV = runtime.carryV + verticalMultiplier * speed;
		if (nextV < kVerticalPullMin) {
			nextV = kVerticalPullMin;
		}
		runtime.carryV = std::isfinite(nextV) ? nextV : 0.0f;
	}
}

bool QueryFloorY(const vec4& pos, float& outY) {
	auto* pool = CrimsonReversedCalls::GetActorPool();
	if (!pool || !pool[5]) {
		return false;
	}
	const uintptr_t stage = pool[5];
	if (*reinterpret_cast<uintptr_t*>(stage + 0x730) == 0) {
		return false;
	}
	alignas(16) vec4 ray = pos;
	ray.y += 130.0f;
	ray.a = 1.0f;
	alignas(16) vec4 hit{};
	alignas(16) uint8 scratch[64]{};
	if (!CrimsonReversedCalls::FloorRaycast_sub_14005E370(stage + 0x710, &ray, &hit, scratch, 0)) {
		return false;
	}
	outY = hit.y;
	return true;
}

EnemyActorData* FindLiveEnemy(uintptr_t addr) {
	uintptr_t* pool = CrimsonReversedCalls::GetActorPool();
	if (!pool || !pool[8]) {
		return nullptr;
	}
	auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool[8]);
	for (auto enemy : enemyVectorData.metadata) {
		if (!enemy.baseAddr) {
			continue;
		}
		auto& enemyData = *reinterpret_cast<EnemyActorData*>(enemy.baseAddr);
		if (!enemyData.baseAddr) {
			continue;
		}
		if (reinterpret_cast<uintptr_t>(enemy.baseAddr) == addr) {
			return &enemyData;
		}
	}
	return nullptr;
}

} // namespace

Tuning g_tuning[kMoveCount] = {
	kDefaultDanteWhirlwind,
	kDefaultDanteRisingDragon,
	kDefaultDanteTornado,
	kDefaultDanteAirStinger,
	kDefaultVergilRisingSun,
	kDefaultVergilLunarPhase,
	kDefaultVergilAirStinger,
};

const Tuning& GetDefaultTuning(AerialMove move) {
	const uint8 index = static_cast<uint8>(move);
	if (index >= kMoveCount) {
		return kDefaults[0];
	}
	return kDefaults[index];
}

void ClampTuning(AerialMove move) {
	const uint8 index = static_cast<uint8>(move);
	if (index >= kMoveCount) {
		return;
	}
	auto& tuning = g_tuning[index];
	const auto& defaults = kDefaults[index];
	tuning.popUpInertia = ClampFinite(tuning.popUpInertia, kInertiaMin, MaxPopUpInertia(move), defaults.popUpInertia);
	tuning.floatMultiplier = ClampFinite(tuning.floatMultiplier, kScaleMin, kScaleMax, defaults.floatMultiplier);
	tuning.floatMultiplierEnd = ClampFinite(tuning.floatMultiplierEnd, kScaleMin, kScaleMax, defaults.floatMultiplierEnd);
	tuning.floatRampStartFrame = ClampFinite(tuning.floatRampStartFrame, kFrameMin, kFrameMax, defaults.floatRampStartFrame);
	tuning.freeFallMultiplier = ClampFinite(tuning.freeFallMultiplier, kScaleMin, kScaleMax, defaults.freeFallMultiplier);
	tuning.fallStartFrame = ClampFinite(tuning.fallStartFrame, kFrameMin, kFrameMax, defaults.fallStartFrame);
	tuning.xInertiaCap = ClampFinite(tuning.xInertiaCap, kCapMin, kCapMax, defaults.xInertiaCap);
	tuning.xInertiaDivisor = ClampFinite(tuning.xInertiaDivisor, kDivisorMin, kDivisorMax, defaults.xInertiaDivisor);
	tuning.xInertiaMultiplier = ClampFinite(tuning.xInertiaMultiplier, kDecayMin, kDecayMax, defaults.xInertiaMultiplier);
	tuning.repeatRecoveryTime = ClampFinite(tuning.repeatRecoveryTime, kRecoveryMin, kRecoveryMax, defaults.repeatRecoveryTime);
	tuning.cancelTime = ClampFinite(tuning.cancelTime, kCancelMin, kCancelMax, defaults.cancelTime);
	tuning.repeatFallMultiplier = ClampFinite(tuning.repeatFallMultiplier, kRepeatFallMin, kRepeatFallMax, defaults.repeatFallMultiplier);
	tuning.riseHeightPercent = ClampFinite(tuning.riseHeightPercent, 0.0f, kRiseHeightMaxPercent, defaults.riseHeightPercent);
	tuning.repeatRiseDropPercent = ClampFinite(tuning.repeatRiseDropPercent, 0.0f, kRiseHeightMaxPercent, defaults.repeatRiseDropPercent);
}

bool MeetsExecutionHeight(const PlayerActorData& actorData) {
	return activeCrimsonGameplay.Gameplay.General.disableHeightRestriction ||
		!(actorData.state & STATE::IN_AIR) || MeetsHelmBreakerHeight(actorData);
}

bool IsAirRevolverInput(bool lockOn, uint8 tiltDirection) {
	return activeCrimsonGameplay.Gameplay.General.extramoves &&
		ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::CERBERUS_REVOLVER_AIR] &&
		lockOn && tiltDirection == TILT_DIRECTION::UP;
}

bool MarkPending(PlayerActorData& actorData, AerialMove move, uint8 targetAction) {
	if (!IsMoveForCharacter(actorData.character, move) ||
		MoveForAction(actorData.character, targetAction) != move) {
		return false;
	}
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetStateOrExactOwnedForMove(actorData, move, playerIndex, characterIndex, entityIndex);
	if (!state) {
		return false;
	}
	ProcessEventResets(actorData, *state);
	const uint8 moveIndex = static_cast<uint8>(move);
	const bool remapConfirmed = IsRemapConfirmedMove(move);
	const bool samePending = state->pendingMove == moveIndex && state->pendingAction == targetAction;
	if (samePending && (!remapConfirmed || state->stingerInProgress == move)) {
		return false;
	}
	state->pendingMove = moveIndex;
	state->pendingAction = targetAction;
	state->pendingEntryHorizontalPull = actorData.horizontalPull;
	if (remapConfirmed) {
		// Stinger is a ground move fired in air, the controller confirm isn't reliable for it so we count it on remap
		IncrementSaturating(state->repeat[moveIndex].ordinal);
		state->stingerInProgress = move;
		state->pendingRecorded = true;
	} else {
		state->pendingRecorded = false;
	}
	return true;
}

void PrepareMovesController(byte8* actorBaseAddr) {
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetState(actorData, playerIndex, characterIndex, entityIndex);
	if (!state) {
		return;
	}
	ProcessEventResets(actorData, *state);
	PruneActiveTracking(actorData, *state);
	state->controllerActive = true;
	state->gravityRanInController = false;
	if (state->pendingMove >= kMoveCount) {
		return;
	}
	if (IsExactEntryMove(static_cast<AerialMove>(state->pendingMove))) {
		return;
	}
	const auto move = static_cast<AerialMove>(state->pendingMove);
	if (state->pendingAction != actorData.action ||
		MoveForAction(actorData.character, actorData.action) != move ||
		!IsMoveForCharacter(actorData.character, move) ||
		!(actorData.state & STATE::IN_AIR) ||
		actorData.recoverState[0] != 0 ||
		actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {
		state->pendingMove = kMoveCount;
		state->pendingAction = 0;
		state->pendingEntryHorizontalPull = 0.0f;
		state->pendingRecorded = false;
		return;
	}
	const uint8 moveIndex = state->pendingMove;
	const float entryHorizontalPull = state->pendingEntryHorizontalPull;
	const bool alreadyRecorded = state->pendingRecorded;
	state->pendingMove = kMoveCount;
	state->pendingAction = 0;
	state->pendingEntryHorizontalPull = 0.0f;
	state->pendingRecorded = false;

	state->active = ActiveRuntime{};
	state->active.move = move;
	state->active.active = true;
	++state->nextExecutionSerial;
	if (state->nextExecutionSerial == 0) {
		state->nextExecutionSerial = 1;
	}
	state->active.executionSerial = state->nextExecutionSerial;
	state->active.entryHorizontalPull = entryHorizontalPull;
	if (!alreadyRecorded) {
		auto& repeat = state->repeat[moveIndex];
		repeat.recovery.Record(state->elapsed);
		IncrementSaturating(repeat.ordinal);
	}
}

void FinishMovesController(byte8* actorBaseAddr) {
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetState(actorData, playerIndex, characterIndex, entityIndex);
	if (!state) {
		return;
	}
	TryLandVergilAerial(actorData, state->active);
	PruneActiveTracking(actorData, *state);
	if (state->active.active && !MoveUsesNativeGravity(state->active.move) && !state->gravityRanInController) {
		ApplyRootOnlyCarry(actorData, *state);
	}
	TryLandVergilAerial(actorData, state->active);
	state->gravityRanInController = false;
	state->controllerActive = false;
}

void Update(byte8* actorBaseAddr) {
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetStateOrExactOwned(actorData, playerIndex, characterIndex, entityIndex);
	if (!state) {
		return;
	}
	ProcessEventResets(actorData, *state);
	// Landing out of an attack can skip LandCPlayer, but Air Stinger also flickers ON_FLOOR for a frame when it ends, so debounce it
	const bool grounded = (actorData.state & STATE::ON_FLOOR) && !(actorData.state & STATE::IN_AIR);
	if (grounded) {
		if (state->groundedSince < 0.0f) {
			state->groundedSince = state->elapsed;
		} else if (state->elapsed - state->groundedSince >= kGroundedResetDelay) {
			ResetRepeatCounts(*state);
		}
	} else {
		if (state->groundedSince >= 0.0f && actorData.eventData[0].event == ACTOR_EVENT::JUMP) {
			ResetRepeatCounts(*state);
		}
		state->groundedSince = -1.0f;
	}
	if (actorData.state & STATE::ON_FLOOR) {
		state->lunarPhaseGrounded = true;
	} else if ((actorData.state & STATE::IN_AIR) &&
		actorData.action != ACTION_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_1 &&
		actorData.action != ACTION_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_2) {
		state->lunarPhaseGrounded = false;
	}
	if (state->active.active && IsExactEntryMove(state->active.move)) {
		PruneActiveTracking(actorData, *state);
	}
	const auto pool_10371 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (pool_10371 && pool_10371[8] &&
		reinterpret_cast<EventData*>(pool_10371[8])->event != EVENT::PAUSE) {
		const float delta = CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier);
		if (std::isfinite(delta) && delta > 0.0f) {
			state->elapsed += delta;
			if (state->active.active) {
				state->active.executionAge += delta;
			}
		}
	}
	SyncAirStingerProgress(actorData, *state);
	if (actorData.character == CHARACTER::DANTE) {
		const bool carrying = state->active.active &&
			state->active.move == AerialMove::DanteTornado &&
			MoveForAction(actorData.character, actorData.action) == AerialMove::DanteTornado &&
			!(actorData.state & STATE::ON_FLOOR);
		if (carrying) {
			if (state->tornadoLastYValid) {
				const float dy = actorData.position.y - state->tornadoLastY;
				uint8 kept = 0;
				for (uint8 i = 0; i < state->tornadoCarriedCount; ++i) {
					const uintptr_t addr = state->tornadoCarried[i];
					EnemyActorData* enemy = FindLiveEnemy(addr);
					if (!enemy) {
						continue;
					}
					enemy->position.y += dy * s_tornadoCarryStrength;
					enemy->verticalPull = 0.0f;
					bool drop = false;
					float floorY = 0.0f;
					if (QueryFloorY(enemy->position, floorY) && enemy->position.y <= floorY) {
						enemy->position.y = floorY;
						drop = true;
					}
					if (!drop) {
						state->tornadoCarried[kept++] = addr;
					}
				}
				state->tornadoCarriedCount = kept;
			}
		} else if (state->tornadoCarriedCount > 0) {
			for (uint8 i = 0; i < state->tornadoCarriedCount; ++i) {
				if (EnemyActorData* enemy = FindLiveEnemy(state->tornadoCarried[i])) {
					enemy->verticalPull = 0.0f;
				}
			}
			state->tornadoCarriedCount = 0;
		}
		state->tornadoLastY = actorData.position.y;
		state->tornadoLastYValid = true;
	}
}

void OnTornadoHit(PlayerActorData& attacker, uintptr_t cDamageCalcAddr) {
	if (!s_tornadoCarryEnabled || attacker.character != CHARACTER::DANTE) {
		return;
	}
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetStateOrExactOwned(attacker, playerIndex, characterIndex, entityIndex);
	if (!state || !state->active.active ||
		state->active.move != AerialMove::DanteTornado ||
		MoveForAction(attacker.character, attacker.action) != AerialMove::DanteTornado) {
		return;
	}

	uintptr_t* pool = CrimsonReversedCalls::GetActorPool();
	if (!pool || !pool[8]) {
		return;
	}
	auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool[8]);
	uintptr_t enemyAddr = 0;
	EnemyActorData* enemy = nullptr;
	for (auto meta : enemyVectorData.metadata) {
		if (!meta.baseAddr) {
			continue;
		}
		auto* enemyData = reinterpret_cast<EnemyActorData*>(meta.baseAddr);
		if (!enemyData->baseAddr) {
			continue;
		}
		if (enemyData->enemy >= ENEMY::GIGAPEDE) {
			continue;
		}
		bool matches = false;
		__try {
			const uintptr_t cDamageAddr = reinterpret_cast<uintptr_t>(enemyData->CDamageAddr);
			if (cDamageAddr >= 0x10000 && (cDamageAddr & 0x7) == 0) {
				auto& cDamage = *reinterpret_cast<CDamage*>(cDamageAddr);
				matches = reinterpret_cast<uintptr_t>(cDamage.CDamageCalcAddr) == cDamageCalcAddr;
			}
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			matches = false;
		}
		if (!matches) {
			continue;
		}
		enemy = enemyData;
		enemyAddr = reinterpret_cast<uintptr_t>(meta.baseAddr);
		break;
	}
	if (!enemy) {
		return;
	}
	float floorY = 0.0f;
	if (!QueryFloorY(enemy->position, floorY) || enemy->position.y <= floorY + 20.0f) {
		return;
	}
	for (uint8 i = 0; i < state->tornadoCarriedCount; ++i) {
		if (state->tornadoCarried[i] == enemyAddr) {
			return;
		}
	}
	if (state->tornadoCarriedCount >= 8) {
		return;
	}
	state->tornadoCarried[state->tornadoCarriedCount++] = enemyAddr;
}

void OnLanding(PlayerActorData& actorData) {
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetStateOrExactOwned(actorData, playerIndex, characterIndex, entityIndex);
	if (!state) {
		return;
	}
	ResetRepeatHistory(*state);
	const uint8 event = actorData.eventData[0].event;
	state->jumpCancelLatched = event == ACTOR_EVENT::JUMP_CANCEL;
	state->landingLatched = event == ACTOR_EVENT::LANDING;
}

void OnActorsCleared() {
	for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		for (uint8 characterIndex = 0; characterIndex < CHARACTER_COUNT; ++characterIndex) {
			for (uint8 entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex) {
				s_states[playerIndex][characterIndex][entityIndex] = ActorState{};
			}
		}
	}
}

// Normal sword shots don't need to wait for the Stinger cancel window.
bool ShouldFireSummonedSwordsDuringAirStinger(PlayerActorData& actorData, const MoveRecord& record) {
	if (record.kind != MOVE_RECORD::KIND_SHOOT ||
		record.action < ACTION_VERGIL::SUMMONED_SWORDS_SHOOT - 2 ||
		record.action > ACTION_VERGIL::SUMMONED_SWORDS_SHOOT ||
		MoveForAction(actorData.character, actorData.action) != AerialMove::VergilAirStinger ||
		!(actorData.state & STATE::IN_AIR) ||
		actorData.eventData[0].event != ACTOR_EVENT::ATTACK ||
		CrimsonGameplay::BlocksMirageCloneSummonedSwords(actorData)) {
		return false;
	}
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetStateOrExactOwnedForMove(actorData, AerialMove::VergilAirStinger,
		playerIndex, characterIndex, entityIndex);
	return state && state->stingerInProgress == AerialMove::VergilAirStinger;
}

TriggerPolicyScope BeginTriggerMoves(byte8* actorBaseAddr) {
	TriggerPolicyScope scope{};
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		return scope;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	const auto move = MoveForAction(actorData.character, actorData.action);
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetStateOrExactOwnedForMove(actorData, move, playerIndex, characterIndex, entityIndex);
	if (!state || !IsRuntimeActiveForAction(actorData, *state)) {
		return scope;
	}
	if (move >= AerialMove::Count || state->active.move != move) {
		return scope;
	}
	ClampTuning(move);
	const auto& tuning = g_tuning[static_cast<uint8>(move)];
	if (tuning.cancelTime < 0.0f) {
		return scope;
	}
	scope.action = actorData.action;
	scope.event = actorData.eventData[0].event;
	scope.executionSerial = state->active.executionSerial;
	const bool ready = state->active.executionAge > tuning.cancelTime;
	for (uint8 slot : kCancelPolicySlots) {
		const uint16 bit = static_cast<uint16>(1u << slot);
		uint32& policy = actorData.nextActionRequestPolicy[slot];
		if (ready) {
			if (policy == NEXT_ACTION_REQUEST_POLICY::BUFFER) {
				policy = NEXT_ACTION_REQUEST_POLICY::EXECUTE;
				scope.changedToExecute |= bit;
			}
		} else if (policy == NEXT_ACTION_REQUEST_POLICY::EXECUTE) {
			policy = NEXT_ACTION_REQUEST_POLICY::BUFFER;
			scope.changedToBuffer |= bit;
		}
	}
	return scope;
}

void EndTriggerMoves(byte8* actorBaseAddr, const TriggerPolicyScope& scope) {
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull ||
		(scope.changedToExecute == 0 && scope.changedToBuffer == 0)) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.action != scope.action || actorData.eventData[0].event != scope.event) {
		return;
	}
	const auto move = MoveForAction(actorData.character, scope.action);
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetStateOrExactOwnedForMove(actorData, move, playerIndex, characterIndex, entityIndex);
	if (!state || !state->active.active || state->active.executionSerial != scope.executionSerial) {
		return;
	}
	for (uint8 slot : kCancelPolicySlots) {
		const uint16 bit = static_cast<uint16>(1u << slot);
		uint32& policy = actorData.nextActionRequestPolicy[slot];
		if ((scope.changedToExecute & bit) && policy == NEXT_ACTION_REQUEST_POLICY::EXECUTE) {
			policy = NEXT_ACTION_REQUEST_POLICY::BUFFER;
		} else if ((scope.changedToBuffer & bit) && policy == NEXT_ACTION_REQUEST_POLICY::BUFFER) {
			policy = NEXT_ACTION_REQUEST_POLICY::EXECUTE;
		}
	}
}

void BeginRepeatInput(byte8* actorBaseAddr) {
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetState(actorData, playerIndex, characterIndex, entityIndex);
	if (!state) {
		return;
	}

	state->freshRepeat = FreshRepeatInput{};
	state->retryRepeat = RetryRepeatInput{};
	state->selectedAerial = SelectedAerialMoveState{};
	ProcessEventResets(actorData, *state);
	SyncAirStingerProgress(actorData, *state);
	state->repeatInputScoped = true;

	if (state->bufferedRepeat.IsExpired(state->elapsed)) {
		state->bufferedRepeat.Clear();
	}
	if (!(actorData.state & STATE::IN_AIR)) {
		state->bufferedRepeat.Clear();
		return;
	}

	const byte16 pressedButtons = actorData.buttons[2];
	const AerialMove freshMove = ClassifyFreshAerialMove(actorData, pressedButtons);
	if (freshMove < AerialMove::Count) {
		state->bufferedRepeat.Clear();
		state->freshRepeat.move = freshMove;
		state->freshRepeat.pressElapsed = state->elapsed;
		// Stock Lunar Phase sets IN_AIR itself, so we remember if this chain started/landed on the floor
		state->freshRepeat.groundChain = freshMove == AerialMove::VergilLunarPhase &&
			IsGroundLunarPhaseChain(actorData, *state);
		if (state->freshRepeat.groundChain) {
			state->freshRepeat.cooldownBlocked = false;
			state->freshRepeat.queueAllowed = false;
		} else {
			const auto cooldown = EvaluateRepeatRecovery(*state, freshMove);
			state->freshRepeat.cooldownBlocked = cooldown.blocked;
			state->freshRepeat.queueAllowed = cooldown.queueAllowed;
		}
		return;
	}

	if (!state->bufferedRepeat.IsActive()) {
		return;
	}

	const AerialMove bufferedMove = state->bufferedRepeat.move;
	if (bufferedMove == AerialMove::VergilLunarPhase && state->lunarPhaseGrounded) {
		state->bufferedRepeat.Clear();
		return;
	}
	const byte16 laneBinding = RepeatButtonBindingForMove(bufferedMove);
	if ((pressedButtons & laneBinding) != 0) {
		return;
	}
	state->retryRepeat.move = bufferedMove;
	state->retryRepeat.eligible = RepeatMoveGatesPass(actorData, bufferedMove) &&
		!IsRepeatRecoveryBlocked(*state, bufferedMove, nullptr);
}

void EndRepeatInput(byte8* actorBaseAddr) {
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto* state = GetTrackedState(actorData, false);
	if (!state || !state->repeatInputScoped) {
		return;
	}
	TryArmRepeatBuffer(state->bufferedRepeat, state->freshRepeat.IsActive(), state->freshRepeat.applied,
		state->freshRepeat.queueAllowed, state->freshRepeat.move, state->freshRepeat.pressElapsed);
	state->freshRepeat = FreshRepeatInput{};
	state->retryRepeat = RetryRepeatInput{};
	state->selectedAerial = SelectedAerialMoveState{};
	state->repeatInputScoped = false;
}

AerialMove GetSelectedAerialMove(const PlayerActorData& actorData) {
	auto* state = GetTrackedState(const_cast<PlayerActorData&>(actorData), false);
	if (!state || !state->selectedAerial.IsActive() || state->selectedAerial.applied) {
		return AerialMove::Count;
	}
	return IsSelectedSourceAction(actorData, state->selectedAerial.move) ?
		state->selectedAerial.move : AerialMove::Count;
}

bool IsSelectedAerialGroundChain(PlayerActorData& actorData) {
	auto* state = GetTrackedState(actorData, false);
	return state && state->selectedAerial.IsActive() && state->selectedAerial.groundChain;
}

void MarkSelectedAerialMoveApplied(PlayerActorData& actorData, AerialMove move) {
	auto* state = GetTrackedState(actorData, false);
	if (!state || !state->selectedAerial.IsActive() || state->selectedAerial.move != move) {
		return;
	}
	state->selectedAerial.applied = true;
	state->bufferedRepeat.Clear();
	if (state->freshRepeat.IsActive()) {
		state->freshRepeat.applied = true;
	}
}

float GetCancelThresholdForAction(const PlayerActorData& actorData, uint8 action, float fallback) {
	ActorState* state = nullptr;
	AerialMove move = AerialMove::Count;
	if (!FindTrackedAerialState(actorData, action, state, move)) {
		return fallback;
	}
	ClampTuning(move);
	const float value = g_tuning[static_cast<uint8>(move)].cancelTime;
	return value >= 0.0f ? value : fallback;
}

bool HasCustomCancelForAction(const PlayerActorData& actorData, uint8 action) {
	ActorState* state = nullptr;
	AerialMove move = AerialMove::Count;
	if (!FindTrackedAerialState(actorData, action, state, move)) {
		return false;
	}
	ClampTuning(move);
	return g_tuning[static_cast<uint8>(move)].cancelTime >= 0.0f;
}

float GetAerialExecutionAge(const PlayerActorData& actorData, uint8 action) {
	ActorState* state = nullptr;
	AerialMove move = AerialMove::Count;
	if (!FindTrackedAerialState(actorData, action, state, move)) {
		return 0.0f;
	}
	return state->active.executionAge;
}

bool GetTrackedLaunchInertia(PlayerActorData& actorData, AerialMove move, float& out) {
	const uint8 moveIndex = static_cast<uint8>(move);
	if (moveIndex >= kMoveCount) {
		return false;
	}
	auto* state = GetTrackedState(actorData, false);
	if (!state) {
		return false;
	}
	if (IsExactEntryMove(move)) {
		if (!IsExactMoveActiveFor(actorData, *state, move)) {
			ProcessEventResets(actorData, *state);
			TryConfirmPendingExactMove(actorData, *state, move);
		}
		if (!IsExactMoveActiveFor(actorData, *state, move)) {
			return false;
		}
		const uint8 ordinal = state->repeat[moveIndex].ordinal;
		if (ordinal == 0) {
			return false;
		}
		ClampTuning(move);
		out = ComputeTrackedLaunchRise(g_tuning[moveIndex], ordinal);
		return true;
	}
	if (!IsRuntimeActiveForAction(actorData, *state) || state->active.move != move) {
		return false;
	}
	const uint8 ordinal = state->repeat[moveIndex].ordinal;
	if (ordinal == 0) {
		return false;
	}
	out = (3.0f - static_cast<float>(ordinal)) * 5.0f;
	return true;
}

void BeginExactMoveCall(byte8* actorBaseAddr, AerialMove move) {
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsMoveForCharacter(actorData.character, move)) {
		return;
	}
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetStateOrExactOwnedForMove(actorData, move, playerIndex, characterIndex, entityIndex);
	if (!state) {
		return;
	}
	ProcessEventResets(actorData, *state);
	TryConfirmPendingExactMove(actorData, *state, move);
	if (!IsExactMoveActiveFor(actorData, *state, move)) {
		return;
	}
	state->exactScopeActive = true;
	state->exactScopeMove = move;
}

void EndExactMoveCall(byte8* actorBaseAddr, AerialMove move) {
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto* state = GetTrackedState(actorData, false);
	if (!state) {
		return;
	}
	if (state->exactScopeMove == move) {
		state->exactScopeActive = false;
		state->exactScopeMove = AerialMove::Count;
	}
}

using ExactMoveTrampoline = void(__fastcall*)(byte8*);
using AirTrickTrampoline = void(__fastcall*)(byte8*);
using VergilMovesControllerTrampoline = void(__fastcall*)(byte8*, int);
using TriggerGravityTrampoline = void(__fastcall*)(byte8*, uint16, float);
using TryTriggerMoveTrampoline = char(__fastcall*)(uintptr_t, const MoveRecord*, uint8);

VergilMovesControllerTrampoline s_vergilMovesControllerTrampoline = nullptr;
TriggerGravityTrampoline s_triggerGravityTrampoline = nullptr;
ExactMoveTrampoline s_whirlwindLaunchTrampoline = nullptr;
ExactMoveTrampoline s_risingDragonLaunchTrampoline = nullptr;
TryTriggerMoveTrampoline s_tryTriggerMoveTrampoline = nullptr;
AirTrickTrampoline s_airTrickTrampoline = nullptr;

void SetVergilMovesControllerTrampoline(uintptr_t trampoline) {
	s_vergilMovesControllerTrampoline = reinterpret_cast<VergilMovesControllerTrampoline>(trampoline);
}

void SetTriggerCPlayerGravityTrampoline(uintptr_t trampoline) {
	s_triggerGravityTrampoline = reinterpret_cast<TriggerGravityTrampoline>(trampoline);
}

void SetWhirlwindLaunchTrampoline(uintptr_t trampoline) {
	s_whirlwindLaunchTrampoline = reinterpret_cast<ExactMoveTrampoline>(trampoline);
}

void SetRisingDragonLaunchTrampoline(uintptr_t trampoline) {
	s_risingDragonLaunchTrampoline = reinterpret_cast<ExactMoveTrampoline>(trampoline);
}

void SetTryTriggerMoveTrampoline(uintptr_t trampoline) {
	s_tryTriggerMoveTrampoline = reinterpret_cast<TryTriggerMoveTrampoline>(trampoline);
}

void SetAirTrickTrampoline(uintptr_t trampoline) {
	s_airTrickTrampoline = reinterpret_cast<AirTrickTrampoline>(trampoline);
}

void __fastcall AerialTweaksVergilMovesControllerCallback(byte8* actorBaseAddr, int movePart) {
	auto* trampoline = s_vergilMovesControllerTrampoline;
	if (!trampoline) {
		return;
	}
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		trampoline(actorBaseAddr, movePart);
		return;
	}
	PrepareMovesController(actorBaseAddr);
	trampoline(actorBaseAddr, movePart);
	FinishMovesController(actorBaseAddr);
}

uintptr_t __fastcall AerialTweaksRisingSunTravelCallback(uintptr_t actorAddr, int mode) {
	constexpr auto move = AerialMove::VergilRisingSun;
	constexpr auto moveIndex = static_cast<uint8>(move);
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorAddr);
	const auto* state = GetTrackedState(actorData, false);
	if (!state || !state->controllerActive || state->active.move != move ||
		!IsRuntimeActiveForAction(actorData, *state)) {
		return CrimsonReversedCalls::CPlApplyActionTravel_sub_1401FB540(actorAddr, mode);
	}

	const auto& tuning = g_tuning[moveIndex];
	const float basePercent = ClampFinite(tuning.riseHeightPercent,
		0.0f, kRiseHeightMaxPercent, kDefaultVergilRisingSun.riseHeightPercent);
	const float repeatDrop = ClampFinite(tuning.repeatRiseDropPercent,
		0.0f, kRiseHeightMaxPercent, kDefaultVergilRisingSun.repeatRiseDropPercent);
	const uint8 ordinal = state->repeat[moveIndex].ordinal;
	const float repeats = ordinal > 1 ? static_cast<float>(ordinal - 1) : 0.0f;
	const float percent = (std::max)(0.0f, basePercent - repeatDrop * repeats);
	if (percent == 100.0f) {
		return CrimsonReversedCalls::CPlApplyActionTravel_sub_1401FB540(actorAddr, mode);
	}

	const float startY = actorData.position.y;
	const auto result = CrimsonReversedCalls::CPlApplyActionTravel_sub_1401FB540(actorAddr, mode);
	const float rise = actorData.position.y - startY;
	if (rise > 0.0f && std::isfinite(rise)) {
		actorData.position.y = startY + rise * (percent / 100.0f);
	}
	return result;
}

void __fastcall AerialTweaksWhirlwindLaunchCallback(byte8* actorBaseAddr) {
	auto* trampoline = s_whirlwindLaunchTrampoline;
	if (!trampoline) {
		return;
	}
	BeginExactMoveCall(actorBaseAddr, AerialMove::DanteWhirlwind);
	trampoline(actorBaseAddr);
	EndExactMoveCall(actorBaseAddr, AerialMove::DanteWhirlwind);
}

void __fastcall AerialTweaksRisingDragonLaunchCallback(byte8* actorBaseAddr) {
	auto* trampoline = s_risingDragonLaunchTrampoline;
	if (!trampoline) {
		return;
	}
	BeginExactMoveCall(actorBaseAddr, AerialMove::DanteRisingDragon);
	trampoline(actorBaseAddr);
	EndExactMoveCall(actorBaseAddr, AerialMove::DanteRisingDragon);
}

// Shared by the phase 3 boost and the native fall recovery gravity call.
float GetAirTrickInertia(PlayerActorData& actorData) {
	if (actorData.character != CHARACTER::DANTE ||
		actorData.eventData[0].event != ACTOR_EVENT::AIR_TRICK_END ||
		!(actorData.state & STATE::IN_AIR) ||
		(actorData.state & STATE::ON_FLOOR) ||
		!activeCrimsonGameplay.Gameplay.General.inertia) {
		return 0.0f;
	}
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	if (!ResolveTrackedIndices(actorData, playerIndex, characterIndex, entityIndex)) {
		return 0.0f;
	}
	if (activeConfig.Actor.enable &&
		!CrimsonGameplay::IsActiveCharacterActor(reinterpret_cast<byte8*>(&actorData))) {
		return 0.0f;
	}
	return ClampFinite(g_airTrickInertia, 0.0f, kInertiaMax, kDefaultAirTrickInertia);
}

void __fastcall AerialTweaksTriggerGravityCallback(byte8* actorBaseAddr, uint16 angle, float horizontalInertiaMultiplier) {
	auto* trampoline = s_triggerGravityTrampoline;
	if (!trampoline) {
		return;
	}
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		trampoline(actorBaseAddr, angle, horizontalInertiaMultiplier);
		return;
	}
	(void)angle;
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	const auto actionMove = MoveForAction(actorData.character, actorData.action);
	uint8 playerIndex = 0;
	uint8 characterIndex = 0;
	uint8 entityIndex = 0;
	auto* state = GetStateOrExactOwnedForMove(actorData, actionMove, playerIndex, characterIndex, entityIndex);
	NativeGravityContext context{};
	const bool tuned = state && PrepareNativeGravity(actorData, *state, context);
	const float step = g_FrameRateTimeMultiplier;
	// Native fall recovery: CPlAirTrickFallUpdate_sub_1401F2330 calls gravity at dmc3.exe+1F238D, returning at +1F2392.
	const bool airTrickFall = reinterpret_cast<uintptr_t>(_ReturnAddress()) ==
			reinterpret_cast<uintptr_t>(appBaseAddr) + 0x1F2392 &&
		actorData.eventData[0].lastEvent == ACTOR_EVENT::TRICKSTER_AIR_TRICK;
	float airTrickLoss = 0.0f;
	if (airTrickFall && std::isfinite(step) && step > 0.0f && step != 1.0f &&
		GetAirTrickInertia(actorData) > 0.0f) {
		// Recovery multiplies horizontalPull by 0.98 after gravity at dmc3.exe+1F23AB; step-scale the loss and paired movement to keep the 60Hz distance.
		airTrickLoss = -std::expm1(std::log(kNativeDecay) * step);
		horizontalInertiaMultiplier *= airTrickLoss / ((1.0f - kNativeDecay) * step);
	}
	trampoline(actorBaseAddr, angle, horizontalInertiaMultiplier);
	if (tuned) {
		FinishNativeGravity(actorData, context);
	}
	if (airTrickLoss > 0.0f) {
		// Pre-compensate the recovery handler's pending 0.98 multiply so the pull leaves gravity at kNativeDecay^step.
		actorData.horizontalPull *= (1.0f - airTrickLoss) / kNativeDecay;
	}
}

char __fastcall AerialTweaksTryTriggerMoveCallback(uintptr_t actorAddr, const MoveRecord* record,
	uint8 chainBuffered) {
	auto* trampoline = s_tryTriggerMoveTrampoline;
	if (!trampoline) {
		return 0;
	}
	const uintptr_t recordAddr = reinterpret_cast<uintptr_t>(record);
	if (CrimsonDetours::ShouldBlockArtemisShotCandidate(actorAddr, recordAddr)) {
		return 0;
	}
	if (record && CrimsonNevanAirPlay::ShouldBlockMoveRecord(actorAddr, record->action)) {
		return 0;
	}

	auto* actorDataPtr = actorAddr && record ? reinterpret_cast<PlayerActorData*>(actorAddr) : nullptr;
	auto callOriginal = [&](ActorState* state, AerialMove selectedMove, bool groundChain) -> char {
		const MoveRecord* candidate = record;
		MoveRecord adjusted;
		if (actorDataPtr && !activeCrimsonGameplay.Gameplay.General.disableHeightRestriction &&
			!groundChain && (selectedMove < AerialMove::Count || IsStandaloneCrimsonAirCandidate(*actorDataPtr, *record))) {
			if (!MeetsHelmBreakerHeight(*actorDataPtr)) {
				return 0;
			}
			// The selector only keeps action IDs, so we can drop a different height check on this copy
			if ((record->flags & MOVE_RECORD::FLAG_CONDITION) &&
				(record->triggerCondition == MOVE_RECORD::TRIGGER_RAVE_HEIGHT ||
					record->triggerCondition == MOVE_RECORD::TRIGGER_YAMATO_RAVE_HEIGHT)) {
				adjusted = *record;
				adjusted.triggerCondition = MOVE_RECORD::TRIGGER_NONE;
				candidate = &adjusted;
			}
		}
		if (state) {
			state->selectedAerial.move = selectedMove;
			state->selectedAerial.applied = false;
			state->selectedAerial.groundChain = groundChain;
		}
		const char result = trampoline(actorAddr, candidate, chainBuffered);
		if (state) {
			state->selectedAerial = SelectedAerialMoveState{};
		}
		return result;
	};

	ActorState* state = nullptr;
	if (actorDataPtr) {
		auto& actorData = *actorDataPtr;
		state = GetTrackedState(actorData, false);
		if (state) {
			SyncAirStingerProgress(actorData, *state);
			// Command/lastMoveId candidates can offer Stinger without a fresh chord, gate those too.
			if ((actorData.state & STATE::IN_AIR) && IsNativeStingerRecord(actorData, *record)) {
				const AerialMove stingerMove = MoveForAction(actorData.character, record->action);
				if (stingerMove < AerialMove::Count &&
					IsRepeatRecoveryBlocked(*state, stingerMove, nullptr)) {
					return 0;
				}
			}
		}
		if (state && state->repeatInputScoped &&
			(state->freshRepeat.IsActive() || state->retryRepeat.IsActive())) {
			if (state->freshRepeat.IsActive()) {
				const AerialMove freshMove = state->freshRepeat.move;
				const bool matches = IsNativeRecordForMove(actorData, *record, freshMove,
					!state->freshRepeat.cooldownBlocked);
				if (matches) {
					if (state->freshRepeat.cooldownBlocked || chainBuffered != 0) {
						return 0;
					}
					const char result = callOriginal(state, freshMove, state->freshRepeat.groundChain);
					CrimsonDetours::ObserveArtemisShotCandidateResult(actorAddr, recordAddr, result);
					return result;
				}
				const bool sameLane = record->kind == RepeatLaneKind(RepeatLaneForMove(freshMove));
				const bool dragonFallback = freshMove == AerialMove::DanteRisingDragon &&
					IsDirectDragonSourceRecord(actorData, *record);
				if (sameLane || dragonFallback) {
					return 0;
				}
			} else {
				const AerialMove retryMove = state->retryRepeat.move;
				if (IsNativeRecordForMove(actorData, *record, retryMove, false)) {
					if (!state->retryRepeat.eligible || chainBuffered != 0) {
						return 0;
					}
					const byte16 binding = RepeatButtonBindingForMove(retryMove);
					const byte16 oldButtons2 = actorData.buttons[2];
					actorData.buttons[2] = static_cast<byte16>(oldButtons2 | binding);
					const char result = callOriginal(state, retryMove, false);
					const byte16 currentButtons2 = actorData.buttons[2];
					actorData.buttons[2] = static_cast<byte16>((currentButtons2 & ~binding) | (oldButtons2 & binding));
					CrimsonDetours::ObserveArtemisShotCandidateResult(actorAddr, recordAddr, result);
					return result;
				}
				if (retryMove == AerialMove::DanteRisingDragon && IsDirectDragonSourceRecord(actorData, *record)) {
					return 0;
				}
			}
		}
	}

	// A stock Stinger entering in air outside the remap path still needs recovery armed.
	bool armStockStinger = false;
	AerialMove stockStingerMove = AerialMove::Count;
	uint8 stockStingerOldAction = 0;
	if (actorDataPtr && state && record && chainBuffered == 0 &&
		(actorDataPtr->state & STATE::IN_AIR) && IsNativeStingerRecord(*actorDataPtr, *record)) {
		const AerialMove move = MoveForAction(actorDataPtr->character, record->action);
		if (move < AerialMove::Count && RepeatMoveGatesPass(*actorDataPtr, move) &&
			actorDataPtr->action != record->action) {
			armStockStinger = true;
			stockStingerMove = move;
			stockStingerOldAction = actorDataPtr->action;
		}
	}

	const char result = callOriginal(nullptr, AerialMove::Count, false);
	CrimsonDetours::ObserveArtemisShotCandidateResult(actorAddr, recordAddr, result);
	if (armStockStinger && result != 0 &&
		actorDataPtr->action == record->action &&
		actorDataPtr->action != stockStingerOldAction &&
		(actorDataPtr->state & STATE::IN_AIR) &&
		actorDataPtr->eventData[0].event == ACTOR_EVENT::ATTACK) {
		MarkPending(*actorDataPtr, stockStingerMove, record->action);
	}
	return result;
}

void __fastcall AerialTweaksAirTrickCallback(byte8* actorBaseAddr) {
	auto* trampoline = s_airTrickTrampoline;
	if (!trampoline) {
		return;
	}
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		trampoline(actorBaseAddr);
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	const bool airTrickRecovery = actorData.character == CHARACTER::DANTE &&
		actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_AIR_TRICK &&
		actorData.recoverState[0] == 3;
	trampoline(actorBaseAddr);
	if (!airTrickRecovery) {
		return;
	}
	const float airTrickInertia = GetAirTrickInertia(actorData);
	if (airTrickInertia > 0.0f) {
		// Native phase 3 transition replaces horizontal pull, so raise it after the tick.
		actorData.horizontalPull = std::max(actorData.horizontalPull, airTrickInertia);
	}
}

extern "C" VergilMovesControllerTrampoline g_AerialTweaksVergilMovesControllerCallback =
	&AerialTweaksVergilMovesControllerCallback;
extern "C" decltype(&AerialTweaksRisingSunTravelCallback) g_AerialTweaksRisingSunTravelCallback =
	&AerialTweaksRisingSunTravelCallback;
extern "C" TriggerGravityTrampoline g_AerialTweaksTriggerGravityCallback =
	&AerialTweaksTriggerGravityCallback;
extern "C" ExactMoveTrampoline g_AerialTweaksWhirlwindLaunchCallback =
	&AerialTweaksWhirlwindLaunchCallback;
extern "C" ExactMoveTrampoline g_AerialTweaksRisingDragonLaunchCallback =
	&AerialTweaksRisingDragonLaunchCallback;
extern "C" TryTriggerMoveTrampoline g_AerialTweaksTryTriggerMoveCallback =
	&AerialTweaksTryTriggerMoveCallback;
extern "C" AirTrickTrampoline g_AerialTweaksAirTrickCallback =
	&AerialTweaksAirTrickCallback;

namespace {

const char* TuningConstName(AerialMove move) {
	switch (move) {
	case AerialMove::DanteWhirlwind:
		return "kDefaultDanteWhirlwind";
	case AerialMove::DanteRisingDragon:
		return "kDefaultDanteRisingDragon";
	case AerialMove::DanteTornado:
		return "kDefaultDanteTornado";
	case AerialMove::DanteAirStinger:
		return "kDefaultDanteAirStinger";
	case AerialMove::VergilRisingSun:
		return "kDefaultVergilRisingSun";
	case AerialMove::VergilLunarPhase:
		return "kDefaultVergilLunarPhase";
	case AerialMove::VergilAirStinger:
		return "kDefaultVergilAirStinger";
	default:
		return "kDefaultDanteWhirlwind";
	}
}

std::string FormatFloatLiteral(float value) {
	if (!std::isfinite(value)) {
		value = 0.0f;
	}
	char buffer[64];
	snprintf(buffer, sizeof(buffer), "%.9g", static_cast<double>(value));
	std::string text = buffer;
	if (text.find_first_of(".eE") == std::string::npos) {
		text += ".0";
	}
	text += "f";
	return text;
}

std::string FormatNamedOrFloat(float value, float namedValue, const char* name) {
	if (value == namedValue) {
		return name;
	}
	return FormatFloatLiteral(value);
}

std::string FormatRecoveryLiteral(float value) {
	if (value == kRecoveryOther) {
		return "kRecoveryOther";
	}
	return FormatFloatLiteral(value);
}

uint8 GetAirTimeRepeatOrdinal(AerialMove move) {
	const uint8 moveIndex = static_cast<uint8>(move);
	if (moveIndex >= kMoveCount) {
		return 0;
	}
	uint8 maxOrdinal = 0;
	for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		for (uint8 characterIndex = 0; characterIndex < CHARACTER_COUNT; ++characterIndex) {
			for (uint8 entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex) {
				const auto& state = s_states[playerIndex][characterIndex][entityIndex];
				if (state.owner) {
					maxOrdinal = (std::max)(maxOrdinal, state.repeat[moveIndex].ordinal);
				}
			}
		}
	}
	return maxOrdinal;
}

uint8 GetMainDanteTornadoCarriedCount() {
	for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		for (uint8 characterIndex = 0; characterIndex < CHARACTER_COUNT; ++characterIndex) {
			const auto& state = s_states[playerIndex][characterIndex][ENTITY::MAIN];
			if (state.owner && state.owner->character == CHARACTER::DANTE) {
				return state.tornadoCarriedCount;
			}
		}
	}
	return 0;
}

bool GetMainVergilLunarPhaseGrounded() {
	for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		for (uint8 characterIndex = 0; characterIndex < CHARACTER_COUNT; ++characterIndex) {
			const auto& state = s_states[playerIndex][characterIndex][ENTITY::MAIN];
			if (state.owner && state.owner->character == CHARACTER::VERGIL) {
				return state.lunarPhaseGrounded;
			}
		}
	}
	return false;
}

void GetPlayerMoveRecovery(AerialMove move, float& remaining, uint8& ordinal) {
	remaining = 0.0f;
	ordinal = 0;
	const uint8 moveIndex = static_cast<uint8>(move);
	if (moveIndex >= kMoveCount) {
		return;
	}
	for (uint8 characterIndex = 0; characterIndex < CHARACTER_COUNT; ++characterIndex) {
		const auto& state = s_states[0][characterIndex][ENTITY::MAIN];
		if (state.owner && IsMoveForCharacter(state.owner->character, move)) {
			ordinal = state.repeat[moveIndex].ordinal;
			IsRepeatRecoveryBlocked(state, move, &remaining);
			return;
		}
	}
}

void DrawMoveSection(AerialMove move, const char* name) {
	const uint8 index = static_cast<uint8>(move);
	if (index >= kMoveCount) {
		return;
	}
	ClampTuning(move);
	auto& tuning = g_tuning[index];
	const auto& defaults = kDefaults[index];
	ImGui::PushID(static_cast<int>(index));
	ImGui::TextUnformatted(name);
	if (IsExactEntryMove(move)) {
		ImGui::TextDisabled("Pop-up is first launch rise (default 10); each repeat drops 5. Float/end/free-fall 1, cap 0, divisor 1, decay 0, cancel -1 = native.");
	} else if (move == AerialMove::VergilRisingSun) {
		ImGui::TextDisabled("Rise height scales native upward travel only. Pop-up adds separate inertia.");
		ImGui::TextDisabled("Repeat rise drop subtracts percentage points per repeat until a jump cancel or landing. 0 = off.");
		ImGui::TextDisabled("Repeat fall: 2nd = x, 3rd = 2x-1, etc; 1 = off.");
	} else if (move == AerialMove::VergilLunarPhase) {
		ImGui::TextDisabled("Neutral: pop-up 0, float/end/free-fall 1, cap 0 (off), divisor 1, decay 0, cancel -1 = native.");
		ImGui::TextDisabled("Repeat fall ramps per repeat: 2nd = x, 3rd = 2x-1, etc; 1 = off.");
		ImGui::TextDisabled("Lunar Phase grounded latch: %s", GetMainVergilLunarPhaseGrounded() ? "yes" : "no");
	} else {
		ImGui::TextDisabled("Neutral: pop-up 0, float/end/free-fall 1, cap 0 (off), divisor 1, decay 0, cancel -1 = native.");
	}
	ImGui::TextDisabled("Frames are 60 FPS action frames; ramp/fall frames shape edited float/free-fall scales.");
	ImGui::PushItemWidth(220);
	const char* popUpLabel = IsExactEntryMove(move) ? "First launch rise (pop-up)"
		: move == AerialMove::VergilRisingSun ? "Launch rise (pop-up)"
		: move == AerialMove::DanteTornado ? "Downward inertia" : "Pop-up inertia";
	ImGui::DragFloat(popUpLabel, &tuning.popUpInertia, 0.05f, kInertiaMin, MaxPopUpInertia(move), "%.3f", ImGuiSliderFlags_AlwaysClamp);
	if (move == AerialMove::VergilRisingSun) {
		ImGui::SliderFloat("Rise Height (first use)", &tuning.riseHeightPercent, 0.0f, kRiseHeightMaxPercent, "%.0f%%", ImGuiSliderFlags_AlwaysClamp);
		ImGui::SliderFloat("Repeat Rise Drop", &tuning.repeatRiseDropPercent, 0.0f, kRiseHeightMaxPercent, "%.0f pp", ImGuiSliderFlags_AlwaysClamp);
	}
	if (move == AerialMove::DanteTornado) {
		ImGui::Checkbox("Carry enemies", &s_tornadoCarryEnabled);
		ImGui::DragFloat("Carry strength", &s_tornadoCarryStrength, 0.05f, 0.0f, 3.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::TextDisabled("Carried enemies: %u", static_cast<unsigned>(GetMainDanteTornadoCarriedCount()));
	}
	ImGui::DragFloat("Float multiplier start", &tuning.floatMultiplier, 0.01f, kScaleMin, kScaleMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::DragFloat("Float multiplier end", &tuning.floatMultiplierEnd, 0.01f, kScaleMin, kScaleMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::DragFloat("Float ramp start frame", &tuning.floatRampStartFrame, 0.5f, kFrameMin, kFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::DragFloat("Free-fall multiplier", &tuning.freeFallMultiplier, 0.01f, kScaleMin, kScaleMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::DragFloat("Fall start frame", &tuning.fallStartFrame, 0.5f, kFrameMin, kFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::DragFloat("Inertia cap (0 = off)", &tuning.xInertiaCap, 0.1f, kCapMin, kCapMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::DragFloat("Inertia divisor", &tuning.xInertiaDivisor, 0.01f, kDivisorMin, kDivisorMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::DragFloat("X inertia decay (0 = off)", &tuning.xInertiaMultiplier, 0.005f, kDecayMin, kDecayMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::DragFloat("Repeat recovery (s)", &tuning.repeatRecoveryTime, 0.01f, kRecoveryMin, kRecoveryMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
	{
		float recoveryLeft = 0.0f;
		uint8 repeats = 0;
		GetPlayerMoveRecovery(move, recoveryLeft, repeats);
		ImGui::TextDisabled("Recovery left: %.2fs | Repeats: %u", recoveryLeft, static_cast<unsigned>(repeats));
	}
	ImGui::DragFloat("Cancel time (-1 = native)", &tuning.cancelTime, 0.01f, kCancelMin, kCancelMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
	if (SupportsRepeatFallMultiplier(move)) {
		ImGui::TextDisabled("Executions this airtime: %u", static_cast<unsigned>(GetAirTimeRepeatOrdinal(move)));
		ImGui::SliderFloat("Repeat fall multiplier (1 = off)", &tuning.repeatFallMultiplier, kRepeatFallMin, kRepeatFallMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
	}
	if (ImGui::Button("Reset to defaults")) {
		tuning = defaults;
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy settings as code")) {
		ClampTuning(move);
		std::string values[12] = {
			FormatFloatLiteral(tuning.popUpInertia),
			FormatFloatLiteral(tuning.floatMultiplier),
			FormatFloatLiteral(tuning.floatMultiplierEnd),
			FormatNamedOrFloat(tuning.floatRampStartFrame, kDefaultRampStartFrame, "kDefaultRampStartFrame"),
			FormatFloatLiteral(tuning.freeFallMultiplier),
			FormatNamedOrFloat(tuning.fallStartFrame, kDefaultFallStartFrame, "kDefaultFallStartFrame"),
			FormatFloatLiteral(tuning.xInertiaCap),
			FormatFloatLiteral(tuning.xInertiaDivisor),
			FormatFloatLiteral(tuning.xInertiaMultiplier),
			FormatRecoveryLiteral(tuning.repeatRecoveryTime),
			FormatFloatLiteral(tuning.cancelTime),
			FormatFloatLiteral(tuning.repeatFallMultiplier),
		};
		std::string extraValues;
		if (move == AerialMove::VergilRisingSun) {
			extraValues += "\t" + FormatFloatLiteral(tuning.riseHeightPercent) + ",\n";
			extraValues += "\t" + FormatFloatLiteral(tuning.repeatRiseDropPercent) + ",\n";
		}
		char text[2048];
		snprintf(text, sizeof(text),
			"constexpr Tuning %s = {\n"
			"\t%s, %s, %s, %s, %s, %s,\n"
			"\t%s, %s, %s, %s, %s, %s,\n"
			"%s"
			"};\n",
			TuningConstName(move),
			values[0].c_str(), values[1].c_str(), values[2].c_str(), values[3].c_str(), values[4].c_str(), values[5].c_str(),
			values[6].c_str(), values[7].c_str(), values[8].c_str(), values[9].c_str(), values[10].c_str(), values[11].c_str(),
			extraValues.c_str());
		ImGui::SetClipboardText(text);
	}
	ImGui::PopItemWidth();
	ClampTuning(move);
	ImGui::PopID();
	ImGui::Separator();
}

} // namespace

void DrawDanteDebugWindow(bool& open) {
	if (!open) {
		return;
	}
	ImGui::SetNextWindowSize(ImVec2(540, 720), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Dante Aerial Tweaks", &open)) {
		ImGui::SetWindowFontScale(CrimsonGUI::scaleFactorY);
		ImGui::TextDisabled("Session-only live tuning for air Whirlwind, Rising Dragon, Tornado and Air Trick.");
		ImGui::Separator();
		DrawMoveSection(AerialMove::DanteWhirlwind, "Air Whirlwind");
		DrawMoveSection(AerialMove::DanteRisingDragon, "Air Rising Dragon");
		DrawMoveSection(AerialMove::DanteTornado, "Air Tornado");
		DrawMoveSection(AerialMove::DanteAirStinger, "Air Stinger");
		ImGui::TextUnformatted("Air Trick");
		ImGui::TextDisabled("Requires Inertia; 0 = off, %.3f = default.", kDefaultAirTrickInertia);
		ImGui::PushItemWidth(220);
		ImGui::DragFloat("Air Trick inertia (0 = off)", &g_airTrickInertia, 0.05f, 0.0f, kInertiaMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::Button("Reset to defaults")) {
			g_airTrickInertia = kDefaultAirTrickInertia;
		}
		ImGui::PopItemWidth();
		g_airTrickInertia = ClampFinite(g_airTrickInertia, 0.0f, kInertiaMax, kDefaultAirTrickInertia);
	}
	ImGui::End();
}

void DrawVergilMoveSections() {
	DrawMoveSection(AerialMove::VergilRisingSun, "Air Rising Sun");
	DrawMoveSection(AerialMove::VergilLunarPhase, "Air Lunar Phase");
	DrawMoveSection(AerialMove::VergilAirStinger, "Air Stinger");
}

} // namespace CrimsonAerialTweaks
