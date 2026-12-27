#include "CrimsonShootingStar.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>

#include "../ThirdParty/glm/glm.hpp"
#include "Actor.hpp"
#include "Config.hpp"
#include "CrimsonAnimation.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonConfigGameplay.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonGUI.hpp"
#include "CrimsonProgression.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonSDL.hpp"
#include "DMC3Input.hpp"
#include "File.hpp"
#include "Global.hpp"
#include "imgui.h"

namespace CrimsonShootingStar {

Tuning g_shootingStarTuning{};

namespace {

constexpr float kAngleStep = 0.000095873795f;
constexpr float kDegToRad = 0.0174532925f;
constexpr float kStockAttackRadius = 45.0f;
constexpr float kSwordLifetime = 180.0f;
constexpr float kSwordPostWait = 5.0f;
constexpr int kTrackedShlCount = 16;

constexpr float kAnimSpeedMin = 0.05f;
constexpr float kAnimSpeedMax = 4.0f;
constexpr float kTossFrameMin = -1.0f;
constexpr float kTossFrameMax = 200.0f;
constexpr float kTossAngleMin = 0.0f;
constexpr float kTossAngleMax = 89.0f;
constexpr float kConeSpreadMin = -89.0f;
constexpr float kConeSpreadMax = 89.0f;
constexpr float kSwordSpeedMin = 0.0f;
constexpr float kSwordSpeedMax = 2000.0f;
constexpr float kDamageMin = 0.0f;
constexpr float kDamageMax = 9999.0f;
constexpr float kDisplacementMin = -1000.0f;
constexpr float kDisplacementMax = 3000.0f;
constexpr float kAngleMin = -360.0f;
constexpr float kAngleMax = 360.0f;
constexpr float kStunMin = 0.0f;
constexpr float kStunMax = 9999.0f;
constexpr float kHitStopMin = 0.0f;
constexpr float kHitStopMax = 60.0f;
constexpr float kStyleMin = 0.0f;
constexpr float kStyleMax = 9999.0f;
constexpr float kCollisionRadiusMin = 1.0f;
constexpr float kCollisionRadiusMax = 1000.0f;
constexpr float kInertiaMin = -100.0f;
constexpr float kInertiaMax = 100.0f;
constexpr float kInertiaCapMin = 0.0f;
constexpr float kInertiaCapMax = 1000.0f;
constexpr float kInertiaDivisorMin = 0.01f;
constexpr float kInertiaDivisorMax = 10.0f;
constexpr float kOffsetMin = -1000.0f;
constexpr float kOffsetMax = 1000.0f;
constexpr float kSfxVolumeMin = 0.0f;
constexpr float kSfxVolumeMax = 100.0f;
constexpr float kCancelTimeMin = 0.0f;
constexpr float kCancelTimeMax = 2.0f;
constexpr float kRepeatRecoveryMin = 0.1f;
constexpr float kRepeatRecoveryMax = 3.0f;
constexpr float kRaveCancelTimeMin = 0.0f;
constexpr float kRaveCancelTimeMax = 2.0f;
constexpr float kJumpCancelRangeMin = 0.0f;
constexpr float kJumpCancelRangeMax = 1000.0f;
constexpr float kLockOnLeniencyMin = 0.0f;
constexpr float kLockOnLeniencyMax = 180.0f;

struct CancelInputSlot {
	const PlayerActorData* owner = nullptr;
	byte16 pending = 0;
	byte16 replayHeld = 0;
};

struct TrackedShl {
	uintptr_t addr = 0;
	int8_t coneIndex = 0;
	bool initialized = false;
	vec4 prevPos{};
};

struct RavePolicyLog {
	float firstBuffer[2] = { -1.0f, -1.0f };
	float firstExecute[2] = { -1.0f, -1.0f };
};

struct EntityState {
	bool active = false;
	bool tossFired = false;
	bool pendingInit = false;
	bool tauntBuffered = false;
	bool thrownInAir = false;
	float sinceThrow = 0.0f;
	float jdcReleaseTime = 0.0f;
	uint8 bufferedForAction = 0;
	uint8 lastRaveAction = 0;
	uintptr_t collisionDataAddr = 0;
	TrackedShl tracked[kTrackedShlCount]{};
	CancelInputSlot cancel{};
};

EntityState s_states[PLAYER_COUNT][ENTITY_COUNT];
RavePolicyLog s_raveLog[2];

float ClampFinite(float value, float minValue, float maxValue, float fallback) {
	if (!std::isfinite(value)) {
		value = fallback;
	}
	return std::clamp(value, minValue, maxValue);
}

int ClampInt(int value, int minValue, int maxValue, int fallback) {
	if (value < minValue || value > maxValue) {
		value = fallback;
	}
	return std::clamp(value, minValue, maxValue);
}

bool ResolveIndices(PlayerActorData& actorData, uint8& playerIndex, uint8& entityIndex) {
	if (actorData.character != CHARACTER::VERGIL) {
		return false;
	}
	playerIndex = activeConfig.Actor.enable ? actorData.newPlayerIndex : 0;
	entityIndex = activeConfig.Actor.enable ? actorData.newEntityIndex : (actorData.isClone ? ENTITY::CLONE : ENTITY::MAIN);
	if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) {
		return false;
	}
	if (activeConfig.Actor.enable) {
		// Only the active char's actors own a slot, other roster clones would stomp on it
		if (!CrimsonGameplay::IsActiveCharacterActor(reinterpret_cast<byte8*>(&actorData))) {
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
	}
	return true;
}

EntityState* GetState(PlayerActorData& actorData) {
	uint8 playerIndex = 0;
	uint8 entityIndex = 0;
	if (!ResolveIndices(actorData, playerIndex, entityIndex)) {
		return nullptr;
	}
	return &s_states[playerIndex][entityIndex];
}

bool IsActiveMove(PlayerActorData& actorData) {
	if (actorData.character != CHARACTER::VERGIL) {
		return false;
	}
	auto* state = GetState(actorData);
	return state && state->active && actorData.action == ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1;
}

bool IsRealRave(PlayerActorData& actorData) {
	return (actorData.action == ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1 ||
		actorData.action == ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_2) && !IsActiveMove(actorData);
}

bool IsAirJDC(PlayerActorData& actorData) {
	return (actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1 ||
		actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_2) && (actorData.state & STATE::IN_AIR);
}

bool IsCustomCancelMove(PlayerActorData& actorData) {
	return IsRealRave(actorData) || IsAirJDC(actorData);
}

bool RaveCancelReady(PlayerActorData& actorData) {
	uint8 playerIndex = 0;
	uint8 entityIndex = 0;
	if (!ResolveIndices(actorData, playerIndex, entityIndex)) {
		return false;
	}
	auto& actionTimer = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer
		: crimsonPlayer[playerIndex].actionTimerClone;
	const float cancelTime = actorData.action == ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1
		? ClampFinite(g_shootingStarTuning.rave1CancelTime, kRaveCancelTimeMin, kRaveCancelTimeMax, 0.53f)
		: ClampFinite(g_shootingStarTuning.rave2CancelTime, kRaveCancelTimeMin, kRaveCancelTimeMax, 0.55f);
	return actionTimer >= cancelTime;
}

bool CustomCancelReady(PlayerActorData& actorData) {
	if (IsRealRave(actorData)) {
		return RaveCancelReady(actorData);
	}
	if (IsAirJDC(actorData)) {
		auto* state = GetState(actorData);
		return state && state->jdcReleaseTime >= g_shootingStarTuning.jdcCancelTime;
	}
	return false;
}

bool IsEnemyInRange(PlayerActorData& actorData, float range) {
	auto pool_2128 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_2128 || !pool_2128[8]) {
		return false;
	}
	auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool_2128[8]);
	for (auto enemy : enemyVectorData.metadata) {
		if (!enemy.baseAddr) {
			continue;
		}
		auto& enemyData = *reinterpret_cast<EnemyActorData*>(enemy.baseAddr);
		if (!enemyData.baseAddr) {
			continue;
		}
		glm::vec3 playerPos(actorData.position.x, actorData.position.y, actorData.position.z);
		glm::vec3 enemyPos(enemyData.position.x, enemyData.position.y, enemyData.position.z);
		if (glm::distance(playerPos, enemyPos) <= range) {
			return true;
		}
	}
	return false;
}

bool IsSafeActorAddress(uintptr_t addr) {
	return addr != 0 && addr < 0xFFFFFFFFFFull && addr >= 0x10000;
}

bool UsesCancelWindow(PlayerActorData& actorData) {
	if (!activeConfig.Actor.enable || InCutscene()) {
		return false;
	}
	if (actorData.character != CHARACTER::VERGIL) {
		return false;
	}
	if (g_playerActorBaseAddrs.count < 2) {
		return false;
	}
	auto actorBaseAddr = reinterpret_cast<byte8*>(&actorData);
	if (actorBaseAddr == g_playerActorBaseAddrs[0] || actorBaseAddr == g_playerActorBaseAddrs[1]) {
		return false;
	}
	return actorData.mode == ACTOR_MODE::MISSION_18 || !actorData.weaponSwitchLocked;
}

bool IsAttackSwing(PlayerActorData& actorData) {
	auto* state = GetState(actorData);
	if (!state || !state->active) {
		return false;
	}
	if (actorData.action != ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1) {
		return false;
	}
	return actorData.eventData[0].event == ACTOR_EVENT::ATTACK;
}

byte16 GetCancelButtons() {
	return GetBinding(BINDING::MELEE_ATTACK) | GetBinding(BINDING::JUMP) |
		GetBinding(BINDING::STYLE_ACTION) | GetBinding(BINDING::SHOOT);
}

float GetCancelTime() {
	return ClampFinite(g_shootingStarTuning.cancelTime, kCancelTimeMin, kCancelTimeMax, 0.3f);
}

float GetRepeatRecoveryTime() {
	return ClampFinite(g_shootingStarTuning.repeatRecoveryTime, kRepeatRecoveryMin, kRepeatRecoveryMax, 0.85f);
}

// Cooldown since the last actual release, whatever came in between, plus the active windup
bool IsRepeatBlocked(const EntityState& state) {
	return (state.thrownInAir && state.sinceThrow < GetRepeatRecoveryTime()) ||
		(state.active && !state.tossFired);
}

void OpenCancelWindow(PlayerActorData& actorData) {
	using namespace NEXT_ACTION_REQUEST_POLICY;

	uint8 playerIndex = 0;
	uint8 entityIndex = 0;
	if (!ResolveIndices(actorData, playerIndex, entityIndex)) {
		return;
	}
	auto& actionTimer = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer
		: crimsonPlayer[playerIndex].actionTimerClone;
	if (actorData.action != ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1 || actionTimer < GetCancelTime()) {
		return;
	}
	for (auto index : { MELEE_ATTACK, SWORDMASTER_GUNSLINGER, JUMP_ROLL, ROYALGUARD, TRICKSTER_DARK_SLAYER, RANGED_ATTACK }) {
		actorData.nextActionRequestPolicy[index] = EXECUTE;
	}
	if (actorData.buttons[2] & GetCancelButtons()) {
		actorData.permissions = 3080;
	}
}

TrackedShl* FindTrackedShl(uintptr_t shlAddr) {
	if (!shlAddr) {
		return nullptr;
	}
	for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		for (uint8 entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex) {
			auto& state = s_states[playerIndex][entityIndex];
			for (auto& tracked : state.tracked) {
				if (tracked.addr == shlAddr) {
					return &tracked;
				}
			}
		}
	}
	return nullptr;
}

TrackedShl* AddTrackedShl(EntityState& state, uintptr_t shlAddr, int coneIndex) {
	for (auto& tracked : state.tracked) {
		if (tracked.addr == shlAddr) {
			tracked.coneIndex = static_cast<int8_t>(coneIndex);
			tracked.initialized = false;
			return &tracked;
		}
	}
	for (auto& tracked : state.tracked) {
		if (tracked.addr == 0) {
			tracked.addr = shlAddr;
			tracked.coneIndex = static_cast<int8_t>(coneIndex);
			tracked.initialized = false;
			return &tracked;
		}
	}
	auto& tracked = state.tracked[0];
	tracked.addr = shlAddr;
	tracked.coneIndex = static_cast<int8_t>(coneIndex);
	tracked.initialized = false;
	return &tracked;
}

uint8 GetSummonedSwordLevelByte() {
	if (ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::SUMMONED_SWORDS_LEVEL_3]) {
		return '4';
	}
	if (ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::SUMMONED_SWORDS_LEVEL_2]) {
		return '3';
	}
	return '2';
}

void ApplyTuningToDamage(const DamageData& stock, DamageData& out) {
	auto& tuning = g_shootingStarTuning;
	out.dmgValue = ClampFinite(tuning.dmgValue, kDamageMin, kDamageMax, stock.dmgValue);
	out.displacement = ClampFinite(tuning.displacement, kDisplacementMin, kDisplacementMax, stock.displacement);
	out.angle = ClampFinite(tuning.angle, kAngleMin, kAngleMax, stock.angle);
	out.attackReactionIdx = static_cast<uint32_t>(ClampInt(tuning.attackReactionIdx, 0, 16, stock.attackReactionIdx));
	out.knockbackAnimation = static_cast<uint32_t>(ClampInt(tuning.knockbackAnimation, 0, 16, stock.knockbackAnimation));
	out.stun = ClampFinite(tuning.stun, kStunMin, kStunMax, stock.stun);
	out.hitStopDuration = ClampFinite(tuning.hitStopDuration, kHitStopMin, kHitStopMax, stock.hitStopDuration);
	out.styleMeterIncrease = ClampFinite(tuning.styleMeterIncrease, kStyleMin, kStyleMax, stock.styleMeterIncrease);
}

DamageData* GetDamageSnapshot(const DamageData& stock) {
	DamageData edited = stock;
	ApplyTuningToDamage(stock, edited);

	static std::deque<DamageData> s_snapshots;
	for (auto& snapshot : s_snapshots) {
		if (std::memcmp(&snapshot, &edited, sizeof(DamageData)) == 0) {
			return &snapshot;
		}
	}
	s_snapshots.push_back(edited);
	return &s_snapshots.back();
}

void SetShlCollisionRadius(CPl021Shl01Actor& shl) {
	float radius = ClampFinite(g_shootingStarTuning.collisionRadius, kCollisionRadiusMin, kCollisionRadiusMax, 85.0f);
	float scale = radius / kStockAttackRadius;
	// Only record.mask bit 0 is the attack sphere; keep the stage probe at stock radius.
	for (int slot = 0; slot < 16; ++slot) {
		auto* metadata = shl.collision.slotMetadata[slot];
		uint16 recordIndex = shl.collision.slotRecord[slot];
		if (!metadata || recordIndex >= 2) {
			continue;
		}
		metadata->radiusScale = (shl.records[recordIndex].mask & 1) ? scale : 1.0f;
	}
}

void SetShlDamageData(CPl021Shl01Actor& shl, DamageData* tuned) {
	if (!tuned) {
		return;
	}
	shl.collision.currentDamage = reinterpret_cast<byte8*>(tuned);
	for (int slot = 0; slot < 16; ++slot) {
		auto* metadata = shl.collision.slotMetadata[slot];
		uint16 recordIndex = shl.collision.slotRecord[slot];
		if (!metadata || recordIndex >= 2 || !(shl.records[recordIndex].mask & 1)) {
			continue;
		}
		metadata->dmgDataAddr = reinterpret_cast<byte8*>(tuned);
	}
}

float ResolveShlSpeedScale(const CPl021Shl01Actor& shl) {
	float speedScale = shl.speedScale;
	if (!std::isfinite(speedScale)) {
		return 0.0f;
	}
	return std::max(speedScale, 0.0f);
}

float GetSwordCollideDelay(PlayerActorData& player) {
	auto* settings = reinterpret_cast<CharSettings2*>(player.actionData[5]);
	if (!settings) {
		return 0.0f;
	}
	float delay = settings->summonedSwordCollideDelay;
	return ClampFinite(delay, 0.0f, 60.0f, 0.0f);
}

void EnableShlStageProbe(CPl021Shl01Actor& shl) {
	// dmc3.exe+1DB79F writes 0x30000 to slot 1 metadata +0x14 in the stock travel state.
	if (auto* metadata = shl.collision.slotMetadata[1]) {
		metadata->targetMask = 0x30000u;
	}
}

// Clips the sword's step against stage geometry, it ends travel at the first polygon instead of passing through.
bool StopSwordOnStage(CPl021Shl01Actor& shl, TrackedShl& tracked, uintptr_t shlActorAddr) {
	auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool || !pool[5]) {
		return false;
	}
	uintptr_t collision = reinterpret_cast<uintptr_t>(pool[5]) + 0x710;
	const int layer = *reinterpret_cast<int*>(collision);
	alignas(16) float end[4] = { shl.position.x, shl.position.y, shl.position.z, 1.0f };
	alignas(16) float origin[4] = { tracked.prevPos.x, tracked.prevPos.y, tracked.prevPos.z, 1.0f };
	CrimsonReversedCalls::CollisionSetLayer_sub_14005EBC0(collision, 0);
	CrimsonReversedCalls::CollisionRaycastSegment_sub_14005FEC0(collision, end, origin);
	CrimsonReversedCalls::CollisionSetLayer_sub_14005EBC0(collision, layer);
	const float dx = end[0] - shl.position.x;
	const float dy = end[1] - shl.position.y;
	const float dz = end[2] - shl.position.z;
	if (dx * dx + dy * dy + dz * dz <= 0.01f * 0.01f) {
		tracked.prevPos = shl.position;
		return false;
	}
	shl.position.x = end[0];
	shl.position.y = end[1];
	shl.position.z = end[2];
	shl.position.a = 1.0f;
	CrimsonReversedCalls::SummonedSwordEndTravel_sub_1401DB1B0(shlActorAddr);
	tracked.addr = 0;
	tracked.initialized = false;
	return true;
}

bool SpawnSwords(PlayerActorData& actorData, EntityState& state) {
	uint8 levelByte = GetSummonedSwordLevelByte();
	int spawned = 0;
	for (int slot = 0; slot < 3; ++slot) {
		uintptr_t shlAddr = CrimsonReversedCalls::SummonedSwordSpawn_sub_1401DA910(
			reinterpret_cast<uintptr_t>(&actorData), 0, slot, levelByte);
		if (shlAddr) {
			AddTrackedShl(state, shlAddr, slot - 1);
			++spawned;
		}
	}
	return spawned > 0;
}

void PlaySummonFx(uintptr_t shlAddr) {
	uintptr_t vfx = CrimsonReversedCalls::PlayVFX_sub_1402E7CA0(3, 0x34Au, 0, 8);
	if (vfx) {
		*reinterpret_cast<uint32_t*>(vfx + 0xD8) = 3;
		*reinterpret_cast<uintptr_t*>(vfx + 0xC0) = shlAddr + 0x1D0;
		*reinterpret_cast<uint8_t*>(vfx + 0x65) = 1;
	}
	g_helperIndices[CHANNEL::STYLE_WEAPON] = HELPER_STYLE_WEAPON_VERGIL_DEFAULT;
	CrimsonReversedCalls::PlaySFXWithPos_ByType_sub_140339930(
		CrimsonReversedCalls::GetSFXContext(), 2u, shlAddr + 0x80, 0xDu);
}

// Yamato Rave 2's record chains on policy 1, so Rave 1/2 only open that one
uint32 GetAirChainPolicy(const PlayerActorData& actorData) {
	return (std::max)(actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::MELEE_ATTACK],
		actorData.nextActionRequestPolicy[1]);
}

bool IsFallbackActive(uintptr_t playerAddr) {
	if (!IsSafeActorAddress(playerAddr)) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	return IsActiveMove(actorData);
}

} // namespace

void ClampTuning(Tuning& tuning) {
	tuning.animSpeed = ClampFinite(tuning.animSpeed, kAnimSpeedMin, kAnimSpeedMax, 1.09f);
	tuning.tossFrame = ClampFinite(tuning.tossFrame, kTossFrameMin, kTossFrameMax, 18.0f);
	tuning.tossAngle = ClampFinite(tuning.tossAngle, kTossAngleMin, kTossAngleMax, 35.0f);
	tuning.coneSpread = ClampFinite(tuning.coneSpread, kConeSpreadMin, kConeSpreadMax, 9.5f);
	tuning.swordSpeed = ClampFinite(tuning.swordSpeed, kSwordSpeedMin, kSwordSpeedMax, 100.0f);
	tuning.dmgValue = ClampFinite(tuning.dmgValue, kDamageMin, kDamageMax, 4.0f);
	tuning.displacement = ClampFinite(tuning.displacement, kDisplacementMin, kDisplacementMax, 60.0f);
	tuning.angle = ClampFinite(tuning.angle, kAngleMin, kAngleMax, 0.0f);
	tuning.attackReactionIdx = ClampInt(tuning.attackReactionIdx, 0, 16, 4);
	tuning.knockbackAnimation = ClampInt(tuning.knockbackAnimation, 0, 16, 3);
	tuning.stun = ClampFinite(tuning.stun, kStunMin, kStunMax, 80.0f);
	tuning.hitStopDuration = ClampFinite(tuning.hitStopDuration, kHitStopMin, kHitStopMax, 3.0f);
	tuning.styleMeterIncrease = ClampFinite(tuning.styleMeterIncrease, kStyleMin, kStyleMax, 100.0f);
	tuning.collisionRadius = ClampFinite(tuning.collisionRadius, kCollisionRadiusMin, kCollisionRadiusMax, 85.0f);
	tuning.popUpInertia = ClampFinite(tuning.popUpInertia, kInertiaMin, kInertiaMax, 2.5f);
	tuning.floatMultiplier = ClampFinite(tuning.floatMultiplier, kInertiaMin, kInertiaMax, -0.27f);
	tuning.floatMultiplierEnd = ClampFinite(tuning.floatMultiplierEnd, kInertiaMin, kInertiaMax, -0.48f);
	tuning.floatRampStartFrame = ClampFinite(tuning.floatRampStartFrame, kTossFrameMin, kTossFrameMax, 30.0f);
	tuning.freeFallMultiplier = ClampFinite(tuning.freeFallMultiplier, kInertiaMin, kInertiaMax, -1.5f);
	tuning.fallStartFrame = ClampFinite(tuning.fallStartFrame, kTossFrameMin, kTossFrameMax, 40.0f);
	tuning.xInertiaCap = ClampFinite(tuning.xInertiaCap, kInertiaCapMin, kInertiaCapMax, 10.0f);
	tuning.xInertiaDivisor = ClampFinite(tuning.xInertiaDivisor, kInertiaDivisorMin, kInertiaDivisorMax, 2.21f);
	tuning.xInertiaMultiplier = ClampFinite(tuning.xInertiaMultiplier, kInertiaMin, kInertiaMax, -0.05f);
	tuning.lockOnLeniency = ClampFinite(tuning.lockOnLeniency, kLockOnLeniencyMin, kLockOnLeniencyMax, 20.0f);
	tuning.spawnOffsetForward = ClampFinite(tuning.spawnOffsetForward, kOffsetMin, kOffsetMax, 60.0f);
	tuning.spawnOffsetUp = ClampFinite(tuning.spawnOffsetUp, kOffsetMin, kOffsetMax, 120.0f);
	tuning.spawnOffsetSide = ClampFinite(tuning.spawnOffsetSide, kOffsetMin, kOffsetMax, 0.0f);
	tuning.throwSfxVolume = ClampFinite(tuning.throwSfxVolume, kSfxVolumeMin, kSfxVolumeMax, 26.0f);
	tuning.cancelTime = ClampFinite(tuning.cancelTime, kCancelTimeMin, kCancelTimeMax, 0.3f);
	tuning.repeatRecoveryTime = ClampFinite(tuning.repeatRecoveryTime, kRepeatRecoveryMin, kRepeatRecoveryMax, 0.85f);
	tuning.rave1CancelTime = ClampFinite(tuning.rave1CancelTime, kRaveCancelTimeMin, kRaveCancelTimeMax, 0.53f);
	tuning.rave2CancelTime = ClampFinite(tuning.rave2CancelTime, kRaveCancelTimeMin, kRaveCancelTimeMax, 0.55f);
	tuning.jdcCancelTime = ClampFinite(tuning.jdcCancelTime, kRaveCancelTimeMin, kRaveCancelTimeMax, 0.3f);
	tuning.jumpCancelRange = ClampFinite(tuning.jumpCancelRange, kJumpCancelRangeMin, kJumpCancelRangeMax, 200.0f);
}

bool CheckEnabled(uintptr_t playerAddr) {
	if (!IsSafeActorAddress(playerAddr) || !newVAirTaunt_pl021_00_3) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (actorData.character != CHARACTER::VERGIL) {
		return false;
	}
	auto* state = GetState(actorData);
	if (!state) {
		return false;
	}
	if (IsRepeatBlocked(*state)) {
		return false;
	}
	if (!activeCrimsonGameplay.Gameplay.General.extramoves ||
		!ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::SHOOTING_STAR_AIR_TAUNT]) {
		return false;
	}
	if (!(actorData.state & STATE::IN_AIR)) {
		return false;
	}
	if (actorData.eventData[0].event == ACTOR_EVENT::ATTACK) {
		if (IsCustomCancelMove(actorData)) {
			if (!CustomCancelReady(actorData)) {
				return false;
			}
		} else if (GetAirChainPolicy(actorData) != NEXT_ACTION_REQUEST_POLICY::EXECUTE) {
			return false;
		}
	}

	uint8 playerIndex = 0;
	uint8 entityIndex = 0;
	ResolveIndices(actorData, playerIndex, entityIndex);
	auto& actionTimer = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer
		: crimsonPlayer[playerIndex].actionTimerClone;

	state->active = true;
	state->tossFired = false;
	state->pendingInit = true;
	state->tauntBuffered = false;
	state->collisionDataAddr = reinterpret_cast<uintptr_t>(&actorData.collisionData);
	ResetCancelInput(actorData);
	actionTimer = 0.0f;
	actorData.action = ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1;
	CrimsonAnimation::SwapArchive(reinterpret_cast<byte8*>(playerAddr), MOTION_GROUP_VERGIL::YAMATO,
		newVAirTaunt_pl021_00_3, { ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1 });
	return true;
}

bool IsActiveByAddress(uintptr_t playerAddr) {
	return IsFallbackActive(playerAddr);
}

uint8 AirTauntGate(uintptr_t playerAddr) {
	if (!IsSafeActorAddress(playerAddr)) {
		return 1;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (actorData.character != CHARACTER::VERGIL) {
		return 1;
	}
	auto* state = GetState(actorData);
	if (!state) {
		return 1;
	}
	if (IsRepeatBlocked(*state)) {
		state->tauntBuffered = false;
		return 0;
	}
	const uint32 event = actorData.eventData[0].event;
	const uint32 meleePolicy = GetAirChainPolicy(actorData);
	const bool customCancelMove = IsCustomCancelMove(actorData);
	if (state->tauntBuffered) {
		if (actorData.bufferedAction != 0 || actorData.action != state->bufferedForAction ||
			!(actorData.state & STATE::IN_AIR)) {
			state->tauntBuffered = false;
		} else if (customCancelMove) {
			if (event != ACTOR_EVENT::ATTACK || CustomCancelReady(actorData)) {
				return 2;
			}
			return 0;
		} else if (event != ACTOR_EVENT::ATTACK || meleePolicy == NEXT_ACTION_REQUEST_POLICY::EXECUTE) {
			return 2;
		}
	}
	const bool canPress = (actorData.state & STATE::IN_AIR) &&
		actorData.bufferedAction == 0 &&
		activeCrimsonGameplay.Gameplay.General.extramoves &&
		ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::SHOOTING_STAR_AIR_TAUNT] &&
		(actorData.buttons[2] & GetBinding(BINDING::TAUNT));
	if (!state->tauntBuffered && event == ACTOR_EVENT::ATTACK && canPress) {
		if (customCancelMove) {
			state->tauntBuffered = true;
			state->bufferedForAction = actorData.action;
			return CustomCancelReady(actorData) ? 2 : 0;
		}
		if (meleePolicy == NEXT_ACTION_REQUEST_POLICY::BUFFER) {
			state->tauntBuffered = true;
			state->bufferedForAction = actorData.action;
			return 0;
		}
	}
	return 1;
}

uint8 BeginTriggerMoves(byte8* actorBaseAddr) {
	if (!IsSafeActorAddress(reinterpret_cast<uintptr_t>(actorBaseAddr))) {
		return 0;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::VERGIL || !IsActiveMove(actorData)) {
		return 0;
	}
	actorData.action = 0;
	return 1;
}

void EndTriggerMoves(byte8* actorBaseAddr, uint8 masked, uint8 result) {
	if (!masked || !IsSafeActorAddress(reinterpret_cast<uintptr_t>(actorBaseAddr))) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (result != 0) {
		if (auto* state = GetState(actorData)) {
			state->active = false;
			state->tossFired = false;
			state->pendingInit = false;
		}
		CrimsonAnimation::RestoreArchive(actorBaseAddr, MOTION_GROUP_VERGIL::YAMATO);
		return;
	}
	if (actorData.action == 0) {
		actorData.action = ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1;
	}
}

bool IsTrackedShlAddress(uintptr_t shlActorAddr) {
	return FindTrackedShl(shlActorAddr) != nullptr;
}

bool IsInSwing(PlayerActorData& actorData) {
	return IsActiveMove(actorData);
}

bool IsLocked(PlayerActorData& actorData) {
	if (actorData.character != CHARACTER::VERGIL) {
		return false;
	}
	auto* state = GetState(actorData);
	if (!state || !state->active || actorData.action != ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1) {
		return false;
	}
	uint8 playerIndex = 0;
	uint8 entityIndex = 0;
	if (!ResolveIndices(actorData, playerIndex, entityIndex)) {
		return false;
	}
	auto& actionTimer = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer
		: crimsonPlayer[playerIndex].actionTimerClone;
	const bool buffered = UsesCancelWindow(actorData) && IsAttackSwing(actorData);
	return actionTimer < (buffered ? GetCancelTime() : 0.2f);
}

bool IsWeaponModelActive(PlayerActorData& actorData) {
	return IsActiveMove(actorData) && !actorData.devil;
}

bool MutesOriginalMoveSfx(PlayerActorData& actorData) {
	if (actorData.character != CHARACTER::VERGIL) {
		return false;
	}
	auto* state = GetState(actorData);
	return state && state->active && actorData.action == ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1;
}

// Only attack spheres are dropped, Vergil's body/stage records must still spawn.
bool ShouldSuppressMotionCollision(uintptr_t collisionDataAddr, int recordIndex) {
	if (!collisionDataAddr || recordIndex < 0) {
		return false;
	}
	auto& collision = *reinterpret_cast<CollisionDataActor*>(collisionDataAddr);
	if (!collision.recordTable || !(collision.recordTable[recordIndex].mask & 1)) {
		return false;
	}
	for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		for (uint8 entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex) {
			const auto& state = s_states[playerIndex][entityIndex];
			if (state.active && state.collisionDataAddr == collisionDataAddr) {
				return true;
			}
		}
	}
	return false;
}

// From the Rave 1 init right before PlayAnimation(3, 6), a real Rave 1 has to find the stock archive here
void OnYamatoRaveAnimStart(uintptr_t playerAddr) {
	if (!IsSafeActorAddress(playerAddr)) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (actorData.character != CHARACTER::VERGIL) {
		return;
	}
	auto* state = GetState(actorData);
	if (state && state->active && state->pendingInit) {
		return;
	}
	if (state && state->active) {
		state->active = false;
		state->tossFired = false;
		state->pendingInit = false;
	}
	CrimsonAnimation::RestoreArchive(reinterpret_cast<byte8*>(playerAddr), MOTION_GROUP_VERGIL::YAMATO);
}

bool OnYamatoRaveStartX(uintptr_t playerAddr) {
	if (!IsSafeActorAddress(playerAddr)) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (!IsActiveMove(actorData)) {
		return false;
	}
	auto* state = GetState(actorData);
	if (!state->pendingInit) {
		return false;
	}
	state->pendingInit = false;
	ClampTuning(g_shootingStarTuning);
	auto& tuning = g_shootingStarTuning;
	float pull = std::min(actorData.horizontalPull, tuning.xInertiaCap) / tuning.xInertiaDivisor;
	float mult = (std::fabs(pull) < 0.01f) ? 0.0f : -std::copysign(std::fabs(tuning.xInertiaMultiplier), pull);
	CrimsonReversedCalls::ApplyNewXInertiaCPl_sub_1401FD050(playerAddr, pull, mult);
	actorData.motionSpeedMultiplier = tuning.animSpeed;
	actorData.motionSpeed = actorData.speed * tuning.animSpeed;
	return true;
}

bool OnYamatoRaveStartY(uintptr_t playerAddr) {
	if (!IsSafeActorAddress(playerAddr)) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (!IsActiveMove(actorData)) {
		return false;
	}
	ClampTuning(g_shootingStarTuning);
	CrimsonReversedCalls::ApplyNewYInertiaCPl_sub_1401FD110(
		playerAddr, 1, g_shootingStarTuning.popUpInertia, g_shootingStarTuning.floatMultiplier);
	return true;
}

bool OnYamatoRavePerFrame(uintptr_t playerAddr) {
	if (!IsSafeActorAddress(playerAddr)) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (!IsActiveMove(actorData)) {
		return false;
	}
	ClampTuning(g_shootingStarTuning);
	auto& tuning = g_shootingStarTuning;
	actorData.motionSpeedMultiplier = tuning.animSpeed;
	actorData.motionSpeed = actorData.speed * tuning.animSpeed;
	if (actorData.horizontalPullMultiplier != 0.0f) {
		const float nextPull = actorData.horizontalPull + actorData.horizontalPullMultiplier * actorData.speed;
		if ((actorData.horizontalPull > 0.0f && nextPull <= 0.0f) ||
			(actorData.horizontalPull < 0.0f && nextPull >= 0.0f)) {
			actorData.horizontalPull = 0.0f;
			actorData.horizontalPullMultiplier = 0.0f;
		}
	}
	float frame = CrimsonAnimation::GetMotionFrame(reinterpret_cast<byte8*>(&actorData));
	if (frame >= tuning.fallStartFrame) {
		actorData.verticalPullMultiplier = tuning.freeFallMultiplier;
	} else if (frame >= tuning.floatRampStartFrame) {
		const float t = std::clamp((frame - tuning.floatRampStartFrame) / (std::max)(tuning.fallStartFrame - tuning.floatRampStartFrame, 1.0f), 0.0f, 1.0f);
		actorData.verticalPullMultiplier = tuning.floatMultiplier + (tuning.floatMultiplierEnd - tuning.floatMultiplier) * t;
	}
	return true;
}

void PrepareFallTransition(uintptr_t playerAddr, float* arg5Slot) {
	if (!IsSafeActorAddress(playerAddr)) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (!IsActiveMove(actorData)) {
		return;
	}
	ClampTuning(g_shootingStarTuning);
	if (arg5Slot) {
		*arg5Slot = g_shootingStarTuning.freeFallMultiplier;
	}
	actorData.motionSpeedMultiplier = 1.0f;
	actorData.motionSpeed = actorData.speed;
}

bool OnSummonedSwordTravel(uintptr_t shlActorAddr, uintptr_t playerActorAddr) {
	auto* tracked = FindTrackedShl(shlActorAddr);
	if (!tracked) {
		return false;
	}
	auto& shl = *reinterpret_cast<CPl021Shl01Actor*>(shlActorAddr);
	uintptr_t resolvedPlayerAddr = reinterpret_cast<uintptr_t>(shl.playerActorAddr);
	if (!IsSafeActorAddress(resolvedPlayerAddr)) {
		resolvedPlayerAddr = playerActorAddr;
	}
	if (!IsSafeActorAddress(resolvedPlayerAddr)) {
		return false;
	}
	auto& player = *reinterpret_cast<PlayerActorData*>(resolvedPlayerAddr);
	ClampTuning(g_shootingStarTuning);
	auto& tuning = g_shootingStarTuning;

	if (!tracked->initialized) {
		int damageIndex = 1;
		if (shl.levelByte == '3') {
			damageIndex = 2;
		} else if (shl.levelByte == '4') {
			damageIndex = 3;
		}
		CrimsonReversedCalls::CollisionSelectDamageData_sub_14005C840(shlActorAddr + 0x220, damageIndex);
		DamageData* stock = reinterpret_cast<DamageData*>(shl.collision.currentDamage);
		if (!stock) {
			stock = reinterpret_cast<DamageData*>(appBaseAddr + damageDataOffsets.summonedSwordShl);
		}
		DamageData* tuned = stock ? GetDamageSnapshot(*stock) : nullptr;
		CrimsonReversedCalls::CollisionRegisterGroup_sub_14005C870(shlActorAddr + 0x220);
		if (tuned) {
			SetShlDamageData(shl, tuned);
		}
		SetShlCollisionRadius(shl);

		shl.formation = 0;
		shl.travelState = 3;
		shl.speed = tuning.swordSpeed;
		shl.collisionScale[0] = 1.0f;
		shl.collisionScale[1] = 1.0f;
		shl.collisionScale[2] = 1.0f;
		shl.collisionScale[3] = 1.0f;
		shl.hitFlags = 0;
		shl.collisionPause = 0;
		shl.hitCheckEnabled = 1;
		shl.lifetime = kSwordLifetime;
		shl.postWait = kSwordPostWait;
		shl.startGate = 1;
		shl.spawnFormation = 0;
		shl.stageProbeEnabled = 1;
		EnableShlStageProbe(shl);
		shl.collisionOn = 1;
		shl.visibleRequest = 1;

		float yaw = static_cast<float>(player.rotation) * kAngleStep;
		float fwdX = std::sin(yaw);
		float fwdZ = std::cos(yaw);
		float sideX = std::cos(yaw);
		float sideZ = -std::sin(yaw);
		vec4 spawnPos{};
		spawnPos.x = player.position.x + fwdX * tuning.spawnOffsetForward + sideX * tuning.spawnOffsetSide;
		spawnPos.y = player.position.y + tuning.spawnOffsetUp;
		spawnPos.z = player.position.z + fwdZ * tuning.spawnOffsetForward + sideZ * tuning.spawnOffsetSide;
		spawnPos.a = 1.0f;
		shl.position = spawnPos;
		tracked->prevPos = player.position;
		tracked->prevPos.y += tuning.spawnOffsetUp;
		tracked->prevPos.a = 1.0f;

		float aimYaw = yaw;
		float pitch = -tuning.tossAngle * kDegToRad;
		float defaultCosPitch = std::cos(pitch);
		float defaultSinPitch = std::sin(pitch);
		float defaultDirX = defaultCosPitch * std::sin(aimYaw);
		float defaultDirY = defaultSinPitch;
		float defaultDirZ = defaultCosPitch * std::cos(aimYaw);
		if (tuning.aimAtLockOn && player.lockOn && player.lockOnData.targetState == 1) {
			const auto& target = player.lockOnData.targetPosition;
			float dx = target.x - spawnPos.x;
			float dy = target.y - spawnPos.y;
			float dz = target.z - spawnPos.z;
			float length = std::sqrt(dx * dx + dy * dy + dz * dz);
			if (length > 0.001f) {
				dx /= length;
				dy /= length;
				dz /= length;
				float dot = defaultDirX * dx + defaultDirY * dy + defaultDirZ * dz;
				float angle = std::acos(std::clamp(dot, -1.0f, 1.0f));
				if (angle <= tuning.lockOnLeniency * kDegToRad) {
					float horizontal = std::sqrt(dx * dx + dz * dz);
					if (horizontal > 0.001f) {
						aimYaw = std::atan2(dx, dz);
					}
					pitch = std::atan2(dy, horizontal);
				}
			}
		}
		pitch = (std::min)(pitch, 0.0f); // never throw upwards
		float swordYaw = aimYaw + static_cast<float>(tracked->coneIndex) * tuning.coneSpread * kDegToRad;
		float cosPitch = std::cos(pitch);
		float sinPitch = std::sin(pitch);
		vec4 direction{};
		direction.x = cosPitch * std::sin(swordYaw);
		direction.y = sinPitch;
		direction.z = cosPitch * std::cos(swordYaw);
		direction.a = 0.0f;
		shl.direction = direction;

		if (tuning.playVanillaSummonFx) {
			PlaySummonFx(shlActorAddr);
		}
		tracked->initialized = true;
		return true;
	}

	float speedScale = ResolveShlSpeedScale(shl);
	if (shl.travelState == 4) {
		shl.postWait -= speedScale;
		if (shl.postWait <= 0.0f) {
			CrimsonReversedCalls::SummonedSwordEndTravel_sub_1401DB1B0(shlActorAddr);
			tracked->addr = 0;
			tracked->initialized = false;
		}
		return true;
	}

	shl.speed = tuning.swordSpeed;
	SetShlCollisionRadius(shl);
	shl.postWait -= speedScale;

	float dirX = shl.direction.x;
	float dirY = shl.direction.y;
	float dirZ = shl.direction.z;
	float length = std::sqrt(dirX * dirX + dirY * dirY + dirZ * dirZ);
	if (length <= 0.0001f || !std::isfinite(length)) {
		float yaw = static_cast<float>(player.rotation) * kAngleStep;
		dirX = std::sin(yaw);
		dirY = 0.0f;
		dirZ = std::cos(yaw);
	} else {
		dirX /= length;
		dirY /= length;
		dirZ /= length;
	}
	shl.direction.x = dirX;
	shl.direction.y = dirY;
	shl.direction.z = dirZ;

	float step = tuning.swordSpeed * speedScale;
	shl.position.x += dirX * step;
	shl.position.y += dirY * step;
	shl.position.z += dirZ * step;
	shl.position.a = 1.0f;

	if (StopSwordOnStage(shl, *tracked, shlActorAddr)) {
		return true;
	}

	if (shl.hitCheckEnabled == 0 || shl.collisionPause > 0) {
		shl.postWait = GetSwordCollideDelay(player);
		shl.travelState = 4;
		return true;
	}

	bool endTravel = (shl.hitFlags & 0x30000u) != 0;
	if (!endTravel) {
		shl.lifetime -= speedScale;
		if (shl.lifetime <= 0.0f) {
			endTravel = true;
		}
	}
	if (endTravel) {
		CrimsonReversedCalls::SummonedSwordEndTravel_sub_1401DB1B0(shlActorAddr);
		tracked->addr = 0;
		tracked->initialized = false;
	}
	return true;
}

bool ApplyDamage(uintptr_t attackerBaseAddr, const DamageData& source, DamageData& out) {
	if (!FindTrackedShl(attackerBaseAddr)) {
		return false;
	}
	ClampTuning(g_shootingStarTuning);
	ApplyTuningToDamage(source, out);
	return true;
}

void BufferCancelInput(PlayerActorData& actorData) {
	uint8 playerIndex = 0;
	uint8 entityIndex = 0;
	if (!ResolveIndices(actorData, playerIndex, entityIndex)) {
		return;
	}
	auto& slot = s_states[playerIndex][entityIndex].cancel;
	if (!UsesCancelWindow(actorData)) {
		if (slot.owner == &actorData) {
			slot.pending = 0;
			slot.replayHeld = 0;
		}
		return;
	}
	if (slot.owner != &actorData) {
		slot = {};
		slot.owner = &actorData;
	}

	// Jump passes straight through, air moves stay jump cancellable from the first frame
	const byte16 cancelButtons = GetCancelButtons() & ~GetBinding(BINDING::JUMP);
	auto& actionTimer = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer
		: crimsonPlayer[playerIndex].actionTimerClone;
	const bool isThrow = IsAttackSwing(actorData);

	if (slot.replayHeld) {
		slot.replayHeld &= ~actorData.buttons[0];
		actorData.buttons[3] |= slot.replayHeld;
		slot.replayHeld = 0;
	}

	if (actionTimer < GetCancelTime()) {
		if (!isThrow) {
			slot.pending = 0;
			return;
		}
		const byte16 pressed = actorData.buttons[2] & cancelButtons;
		if (pressed) {
			slot.pending = pressed;
		}
		for (auto& buttons : actorData.buttons) {
			buttons &= ~cancelButtons;
		}
		return;
	}

	if (!isThrow || !slot.pending) {
		slot.pending = 0;
		return;
	}
	if (actorData.buttons[2] & cancelButtons) {
		slot.pending = 0;
		return;
	}

	const byte16 replayed = slot.pending & cancelButtons;
	slot.pending = 0;
	slot.replayHeld = replayed & ~actorData.buttons[0];
	actorData.buttons[0] |= replayed;
	actorData.buttons[2] |= replayed;
	actorData.buttons[3] &= ~replayed;
}

void ResetCancelInput(PlayerActorData& actorData) {
	uint8 playerIndex = 0;
	uint8 entityIndex = 0;
	if (!ResolveIndices(actorData, playerIndex, entityIndex)) {
		return;
	}
	auto& slot = s_states[playerIndex][entityIndex].cancel;
	slot.pending = 0;
	slot.replayHeld = 0;
	slot.owner = &actorData;
}

void Update(byte8* actorBaseAddr) {
	if (!actorBaseAddr || reinterpret_cast<uintptr_t>(actorBaseAddr) >= 0xFFFFFFFFFFull) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::VERGIL) {
		return;
	}
	uint8 playerIndex = 0;
	uint8 entityIndex = 0;
	if (!ResolveIndices(actorData, playerIndex, entityIndex)) {
		return;
	}
	auto& state = s_states[playerIndex][entityIndex];
	auto& actionTimer = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer
		: crimsonPlayer[playerIndex].actionTimerClone;
	auto pool_10371 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (pool_10371 && pool_10371[8] && reinterpret_cast<EventData*>(pool_10371[8])->event != EVENT::PAUSE) {
		const float delta = CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier);
		if (state.thrownInAir) {
			state.sinceThrow += delta;
		}
		// recoverState[0] == 2 is the JDC release part, same window the JDC melee/trick cancels use
		if (IsAirJDC(actorData) && actorData.recoverState[0] >= 2) {
			state.jdcReleaseTime += delta;
		} else {
			state.jdcReleaseTime = 0.0f;
		}
	}
	ClampTuning(g_shootingStarTuning);
	auto& tuning = g_shootingStarTuning;
	state.collisionDataAddr = reinterpret_cast<uintptr_t>(&actorData.collisionData);

	const uint32 event = actorData.eventData[0].event;
	if (entityIndex == ENTITY::MAIN) {
		const bool realRave = IsRealRave(actorData);
		const int raveIndex = actorData.action == ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1 ? 0 : 1;
		if (state.lastRaveAction != actorData.action) {
			state.lastRaveAction = actorData.action;
			if (realRave) {
				s_raveLog[raveIndex] = RavePolicyLog{};
			}
		}
		if (realRave && event == ACTOR_EVENT::ATTACK) {
			auto& policyLog = s_raveLog[raveIndex];
			for (int i = 0; i < 2; ++i) {
				const uint32 policy = actorData.nextActionRequestPolicy[i];
				if (policy == NEXT_ACTION_REQUEST_POLICY::BUFFER && policyLog.firstBuffer[i] < 0.0f) {
					policyLog.firstBuffer[i] = actionTimer;
				} else if (policy == NEXT_ACTION_REQUEST_POLICY::EXECUTE && policyLog.firstExecute[i] < 0.0f) {
					policyLog.firstExecute[i] = actionTimer;
				}
			}
		}
	}

	const bool jumpCancel = event == ACTOR_EVENT::JUMP_CANCEL;
	const bool landing = event == ACTOR_EVENT::LANDING;
	if (landing || jumpCancel) {
		state.active = false;
		state.tossFired = false;
		state.pendingInit = false;
		state.tauntBuffered = false;
		state.thrownInAir = false;
		state.sinceThrow = 0.0f;
		state.collisionDataAddr = 0;
		ResetCancelInput(actorData);
	}

	if (state.active &&
		(actorData.action != ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1 || actionTimer > 2.5f / tuning.animSpeed)) {
		state.active = false;
		state.tossFired = false;
		state.pendingInit = false;
	}

	if (state.active && actorData.action == ACTION_VERGIL::YAMATO_AERIAL_RAVE_PART_1) {
		// Enemy step spheres are tiny and the pop up carries us out of them, so we force the step when anything's close
		if ((actorData.state & STATE::IN_AIR) &&
			event == ACTOR_EVENT::ATTACK &&
			(actorData.buttons[2] & GetBinding(BINDING::JUMP)) &&
			actorData.enemyStepCooldown <= 0.0f &&
			IsEnemyInRange(actorData, tuning.jumpCancelRange)) {
			byte8* charSettings = actorData.actionData[3];
			if (charSettings) {
				const float cooldown = *reinterpret_cast<float*>(charSettings + 0x2DC);
				if (std::isfinite(cooldown)) {
					actorData.enemyStepCooldown = cooldown;
					CrimsonReversedCalls::CPlRequestEvent_sub_1401E09D0(
						reinterpret_cast<uintptr_t>(&actorData), static_cast<uint32>(ACTOR_EVENT::JUMP_CANCEL));
					return;
				}
			}
		}
		if (!state.tossFired) {
			float frame = CrimsonAnimation::GetMotionFrame(actorBaseAddr);
			const bool inThrowAnim = actorData.motionData[0].group == MOTION_GROUP_VERGIL::YAMATO &&
				actorData.motionData[0].index == 6;
			if (inThrowAnim && frame >= tuning.tossFrame) {
				bool spawned = SpawnSwords(actorData, state);
				state.tossFired = true;
				if (spawned) {
					state.thrownInAir = true;
					state.sinceThrow = 0.0f;
					CrimsonSDL::PlayShootingStar(reinterpret_cast<uintptr_t>(&actorData), tuning.throwSfxVolume);
				}
			}
		}
		if (IsLocked(actorData)) {
			for (uint8 i = NEXT_ACTION_REQUEST_POLICY::MELEE_ATTACK; i < NEXT_ACTION_REQUEST_POLICY::END; ++i) {
				if (i == NEXT_ACTION_REQUEST_POLICY::JUMP_ROLL) {
					continue;
				}
				actorData.nextActionRequestPolicy[i] = 0;
			}
			actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::JUMP_ROLL] = NEXT_ACTION_REQUEST_POLICY::EXECUTE;
			actorData.bufferedAction = 0;
			actorData.buttons[0] &= ~GetBinding(BINDING::MELEE_ATTACK);
			actorData.buttons[0] &= ~GetBinding(BINDING::STYLE_ACTION);
			actorData.permissions &= ~PERMISSION::INTERACTION_STYLE_ATTACK;
		} else {
			OpenCancelWindow(actorData);
		}
	}
}

void OnLanding(PlayerActorData& actorData) {
	if (actorData.character != CHARACTER::VERGIL) {
		return;
	}
	auto* state = GetState(actorData);
	if (!state) {
		return;
	}
	state->active = false;
	state->tossFired = false;
	state->pendingInit = false;
	state->tauntBuffered = false;
	state->thrownInAir = false;
	state->sinceThrow = 0.0f;
	state->collisionDataAddr = 0;
	ResetCancelInput(actorData);
}

void Reset() {
	for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		for (uint8 entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex) {
			auto& state = s_states[playerIndex][entityIndex];
			state.active = false;
			state.tossFired = false;
			state.pendingInit = false;
			state.tauntBuffered = false;
			state.thrownInAir = false;
			state.sinceThrow = 0.0f;
			state.lastRaveAction = 0;
			state.bufferedForAction = 0;
			state.collisionDataAddr = 0;
			for (auto& tracked : state.tracked) {
				tracked.addr = 0;
				tracked.coneIndex = 0;
				tracked.initialized = false;
			}
			state.cancel = {};
		}
	}
}

void DebugWindow(bool& open) {
	if (!open) {
		return;
	}
	ClampTuning(g_shootingStarTuning);
	auto& tuning = g_shootingStarTuning;

	ImGui::SetNextWindowSize(ImVec2(560, 720), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Shooting Star", &open)) {
		ImGui::SetWindowFontScale(CrimsonGUI::scaleFactorY);
		ImGui::TextDisabled("Runtime tuning for Vergil's Shooting Star air taunt. Applies live; Reset restores the defaults.");
		ImGui::Separator();
		ImGui::PushItemWidth(220);

		ImGui::TextUnformatted("Move");
		ImGui::DragFloat("Anim speed", &tuning.animSpeed, 0.01f, kAnimSpeedMin, kAnimSpeedMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Toss frame", &tuning.tossFrame, 0.5f, kTossFrameMin, kTossFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Toss angle down", &tuning.tossAngle, 0.5f, kTossAngleMin, kTossAngleMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Cone spread", &tuning.coneSpread, 0.5f, kConeSpreadMin, kConeSpreadMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Sword speed", &tuning.swordSpeed, 1.0f, kSwordSpeedMin, kSwordSpeedMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::Separator();

		ImGui::TextUnformatted("Impact DamageData");
		ImGui::DragFloat("Damage", &tuning.dmgValue, 1.0f, kDamageMin, kDamageMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Displacement", &tuning.displacement, 1.0f, kDisplacementMin, kDisplacementMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Angle", &tuning.angle, 0.5f, kAngleMin, kAngleMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::InputInt("Reaction index", &tuning.attackReactionIdx);
		ImGui::InputInt("Knockback animation", &tuning.knockbackAnimation);
		ImGui::DragFloat("Stun", &tuning.stun, 1.0f, kStunMin, kStunMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Hitstop duration", &tuning.hitStopDuration, 0.1f, kHitStopMin, kHitStopMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Style Meter dmg", &tuning.styleMeterIncrease, 1.0f, kStyleMin, kStyleMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::Separator();

		ImGui::TextUnformatted("Collision");
		ImGui::DragFloat("Collision radius", &tuning.collisionRadius, 1.0f, kCollisionRadiusMin, kCollisionRadiusMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::Separator();

		ImGui::TextUnformatted("Hop and fall");
		ImGui::DragFloat("Pop-up inertia", &tuning.popUpInertia, 0.05f, kInertiaMin, kInertiaMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Float multiplier", &tuning.floatMultiplier, 0.01f, kInertiaMin, kInertiaMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Float multiplier end", &tuning.floatMultiplierEnd, 0.01f, kInertiaMin, kInertiaMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Float ramp start frame", &tuning.floatRampStartFrame, 0.5f, kTossFrameMin, kTossFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Free-fall multiplier", &tuning.freeFallMultiplier, 0.01f, kInertiaMin, kInertiaMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Fall start frame", &tuning.fallStartFrame, 0.5f, kTossFrameMin, kTossFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::Separator();

		ImGui::TextUnformatted("Horizontal inertia");
		ImGui::DragFloat("Inertia cap", &tuning.xInertiaCap, 0.1f, kInertiaCapMin, kInertiaCapMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Inertia divisor", &tuning.xInertiaDivisor, 0.01f, kInertiaDivisorMin, kInertiaDivisorMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("X Inertia Decay", &tuning.xInertiaMultiplier, 0.005f, kInertiaMin, kInertiaMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::Separator();

		ImGui::TextUnformatted("Extras");
		ImGui::Checkbox("Aim at lock-on target", &tuning.aimAtLockOn);
		ImGui::DragFloat("Lock-on leniency", &tuning.lockOnLeniency, 0.5f, kLockOnLeniencyMin, kLockOnLeniencyMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Spawn forward", &tuning.spawnOffsetForward, 1.0f, kOffsetMin, kOffsetMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Spawn up", &tuning.spawnOffsetUp, 1.0f, kOffsetMin, kOffsetMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Spawn side", &tuning.spawnOffsetSide, 1.0f, kOffsetMin, kOffsetMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Throw SFX volume", &tuning.throwSfxVolume, 1.0f, kSfxVolumeMin, kSfxVolumeMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Cancel time", &tuning.cancelTime, 0.01f, kCancelTimeMin, kCancelTimeMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Repeat recovery", &tuning.repeatRecoveryTime, 0.01f, kRepeatRecoveryMin, kRepeatRecoveryMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Rave 1 cancel time", &tuning.rave1CancelTime, 0.01f, kRaveCancelTimeMin, kRaveCancelTimeMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Rave 2 cancel time", &tuning.rave2CancelTime, 0.01f, kRaveCancelTimeMin, kRaveCancelTimeMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Air JDC cancel time", &tuning.jdcCancelTime, 0.01f, kRaveCancelTimeMin, kRaveCancelTimeMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Jump cancel range", &tuning.jumpCancelRange, 1.0f, kJumpCancelRangeMin, kJumpCancelRangeMax, "%.0f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::Text("Rave 1: p0 buffer %.2f exec %.2f | p1 buffer %.2f exec %.2f",
			s_raveLog[0].firstBuffer[0], s_raveLog[0].firstExecute[0],
			s_raveLog[0].firstBuffer[1], s_raveLog[0].firstExecute[1]);
		ImGui::Text("Rave 2: p0 buffer %.2f exec %.2f | p1 buffer %.2f exec %.2f",
			s_raveLog[1].firstBuffer[0], s_raveLog[1].firstExecute[0],
			s_raveLog[1].firstBuffer[1], s_raveLog[1].firstExecute[1]);
		ImGui::TextDisabled("Last real Rave policy timings, use to tune the cancel times");
		ImGui::Checkbox("Vanilla summon VFX/SFX (0x34A)", &tuning.playVanillaSummonFx);
		ImGui::PopItemWidth();
		ImGui::Separator();

		ClampTuning(tuning);
		if (ImGui::Button("Reset to defaults")) {
			tuning = Tuning{};
			ClampTuning(tuning);
		}
		ImGui::SameLine();
		if (ImGui::Button("Copy settings as code")) {
			char text[4096];
			snprintf(text, sizeof(text),
				"float animSpeed = %.2ff;\nfloat tossFrame = %.2ff;\nfloat tossAngle = %.2ff;\nfloat coneSpread = %.2ff;\nfloat swordSpeed = %.2ff;\n"
				"float dmgValue = %.2ff;\nfloat displacement = %.2ff;\nfloat angle = %.2ff;\nint attackReactionIdx = %d;\nint knockbackAnimation = %d;\n"
				"float stun = %.2ff;\nfloat hitStopDuration = %.3ff;\nfloat styleMeterIncrease = %.2ff;\n"
				"float collisionRadius = %.2ff;\nfloat popUpInertia = %.3ff;\nfloat floatMultiplier = %.3ff;\nfloat floatMultiplierEnd = %.3ff;\nfloat floatRampStartFrame = %.2ff;\n"
				"float freeFallMultiplier = %.3ff;\nfloat fallStartFrame = %.2ff;\n"
				"float xInertiaCap = %.2ff;\nfloat xInertiaDivisor = %.3ff;\nfloat xInertiaMultiplier = %.3ff;\n"
				"bool aimAtLockOn = %s;\nfloat lockOnLeniency = %.2ff;\nfloat spawnOffsetForward = %.2ff;\nfloat spawnOffsetUp = %.2ff;\nfloat spawnOffsetSide = %.2ff;\n"
				"float throwSfxVolume = %.2ff;\nfloat cancelTime = %.3ff;\nfloat repeatRecoveryTime = %.3ff;\n"
				"float rave1CancelTime = %.3ff;\nfloat rave2CancelTime = %.3ff;\nfloat jdcCancelTime = %.3ff;\nfloat jumpCancelRange = %.2ff;\nbool playVanillaSummonFx = %s;\n",
				tuning.animSpeed, tuning.tossFrame, tuning.tossAngle, tuning.coneSpread, tuning.swordSpeed,
				tuning.dmgValue, tuning.displacement, tuning.angle, tuning.attackReactionIdx, tuning.knockbackAnimation,
				tuning.stun, tuning.hitStopDuration, tuning.styleMeterIncrease,
				tuning.collisionRadius, tuning.popUpInertia, tuning.floatMultiplier, tuning.floatMultiplierEnd, tuning.floatRampStartFrame,
				tuning.freeFallMultiplier, tuning.fallStartFrame,
				tuning.xInertiaCap, tuning.xInertiaDivisor, tuning.xInertiaMultiplier,
				tuning.aimAtLockOn ? "true" : "false", tuning.lockOnLeniency, tuning.spawnOffsetForward, tuning.spawnOffsetUp, tuning.spawnOffsetSide,
				tuning.throwSfxVolume, tuning.cancelTime, tuning.repeatRecoveryTime,
				tuning.rave1CancelTime, tuning.rave2CancelTime, tuning.jdcCancelTime, tuning.jumpCancelRange,
				tuning.playVanillaSummonFx ? "true" : "false");
			ImGui::SetClipboardText(text);
		}
	}
	ImGui::End();
}

} // namespace CrimsonShootingStar
