#include "CrimsonSharedCam.hpp"

#include <algorithm>
#include <array>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../ThirdParty/glm/glm.hpp"
#include "Core/Core.hpp"
#include "Vars.hpp"
#include "Config.hpp"
#include "Global.hpp"
#include "CrimsonConfig.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonUtil.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonPatches.hpp"

namespace CrimsonSharedCam {
namespace {

enum class Mode {
	Off,
	Shared,
	Panoramic,
};

constexpr float kFocusBlendTime = 0.35f;
constexpr float kEnemyFocusNear = 500.0f;
constexpr float kEnemyFocusFar = 900.0f;
constexpr float kEnemyFocusWeight = 0.7f;
constexpr float kPanoramicEnemyRange = 1000.0f;
constexpr float kEnemyFrameRange = 900.0f;
constexpr float kTargetHoldTime = 0.5f; // hold lost targets briefly so soft-target flicker doesn't swing focus
constexpr float kEngageDwellTime = 0.3f;
constexpr float kReleaseHoldTime = 0.4f;
constexpr float kFramingSafety = 0.8f;
constexpr float kDistanceOutTau = 0.2f;
constexpr float kDistanceInTau = 0.45f;
constexpr float kDistanceHoldTime = 0.4f;
constexpr float kDistanceDeadband = 0.92f;
constexpr float kPullingInStop = 1.0f;
constexpr float kSharedSinglePlayerMaxScale = 2.6f;
constexpr float kSharedMultiplayerMaxScale = 3.0f;
constexpr float kPanoramicMaxScale = 1.6f;
constexpr float kSharedRange = 2200.0f;
constexpr float kSharedRangeLargeArena = 2800.0f;

Mode s_mode = Mode::Off;
bool s_focusValid = false;
glm::vec3 s_focus(0.0f);
glm::vec3 s_blendFrom(0.0f);
double s_blendStart = -1.0;
float s_distance = 0.0f;
bool s_distanceValid = false;
double s_distanceTime = 0.0;
float s_distanceHold = 0.0f;
bool s_pullingIn = false;
float s_distanceDt = 1.0f / 60.0f;
float s_lockOnBase = 0.0f;
float s_lockOnWritten = 0.0f;
bool s_lockOnOverride = false;
double s_engageTime = -1.0;
double s_releaseTime = -1.0;
bool s_released = false;

std::array<glm::vec3, PLAYER_COUNT * 2> s_playerPoints;
std::size_t s_playerPointCount = 0;
std::array<glm::vec3, 50> s_enemyPoints;
std::size_t s_enemyPointCount = 0;
glm::vec3 s_mainPosition(0.0f);

struct TrackedTarget {
	uintptr_t owner;
	glm::vec3 position;
	double lastSeen;
};
std::array<TrackedTarget, 8> s_targets;
std::size_t s_targetCount = 0;
std::array<uintptr_t, 8> s_lastTargets;
std::size_t s_lastTargetCount = 0;

std::array<uintptr_t, PLAYER_COUNT * 2> s_members;
std::size_t s_memberCount = 0;
std::array<uintptr_t, PLAYER_COUNT * 2> s_lastMembers;
std::size_t s_lastMemberCount = 0;

bool ReadPosition(const vec4& position, glm::vec3& out) {
	out = glm::vec3(position.x, position.y, position.z);
	return std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z);
}

bool IsFiniteLockOnPoint(const float point[3]) {
	return std::isfinite(point[0]) && std::isfinite(point[1]) && std::isfinite(point[2]);
}

bool ReadLockOnEntryPosition(const byte8* entry, const byte8* owner, float out[3]) {
	if (!entry || !owner) {
		return false;
	}
	float point[3];
	__try {
		if (*reinterpret_cast<const byte8* const*>(entry + 0x8) != owner) {
			return false;
		}
		std::memcpy(point, entry + 0x20, sizeof(point));
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	if (!IsFiniteLockOnPoint(point)) {
		return false;
	}
	std::memcpy(out, point, sizeof(point));
	return true;
}

bool ReadLockOnTarget(const PlayerActorData& actor, uintptr_t& owner, glm::vec3& out) {
	if (!actor.lockOnData.targetBaseAddr60) {
		return false;
	}
	// targetBaseAddr60 covers hard and soft targets, owner is 0x60 back.
	const uintptr_t ownerAddr = reinterpret_cast<uintptr_t>(actor.lockOnData.targetBaseAddr60) - 0x60;
	owner = ownerAddr;
	float point[3];
	if (ReadLockOnEntryPosition(actor.lockOnData.targetEntry, reinterpret_cast<const byte8*>(ownerAddr), point)) {
		out = glm::vec3(point[0], point[1], point[2]);
		return true;
	}
	if (!CrimsonGameplay::IsEnemyActor(ownerAddr)) {
		return false;
	}
	return ReadPosition(reinterpret_cast<EnemyActorData*>(ownerAddr)->position, out);
}

void UpsertTarget(uintptr_t owner, const glm::vec3& position, double now) {
	for (std::size_t i = 0; i < s_targetCount; ++i) {
		if (s_targets[i].owner == owner) {
			s_targets[i].position = position;
			s_targets[i].lastSeen = now;
			return;
		}
	}
	std::size_t index = s_targetCount;
	if (index < s_targets.size()) {
		++s_targetCount;
	} else {
		index = 0;
		for (std::size_t i = 1; i < s_targetCount; ++i) {
			if (s_targets[i].lastSeen < s_targets[index].lastSeen) {
				index = i;
			}
		}
	}
	s_targets[index].owner = owner;
	s_targets[index].position = position;
	s_targets[index].lastSeen = now;
}

bool SyncTrackedTargets(double now, bool multiplayer) {
	if (multiplayer) {
		s_targetCount = 0;
	} else {
		std::size_t kept = 0;
		for (std::size_t i = 0; i < s_targetCount; ++i) {
			if (now - s_targets[i].lastSeen <= kTargetHoldTime) {
				if (kept != i) {
					s_targets[kept] = s_targets[i];
				}
				++kept;
			}
		}
		s_targetCount = kept;
	}

	bool changed = (s_targetCount != s_lastTargetCount);
	for (std::size_t i = 0; !changed && i < s_targetCount; ++i) {
		bool found = false;
		for (std::size_t j = 0; j < s_lastTargetCount; ++j) {
			if (s_targets[i].owner == s_lastTargets[j]) {
				found = true;
				break;
			}
		}
		changed = !found;
	}
	s_lastTargetCount = s_targetCount;
	for (std::size_t i = 0; i < s_targetCount; ++i) {
		s_lastTargets[i] = s_targets[i].owner;
	}
	return changed;
}

void ClearTrackedTargets() {
	s_targetCount = 0;
	s_lastTargetCount = 0;
	s_lastTargets.fill(0);
}

float BaseDistance() {
	return (activeCrimsonConfig.Camera.distance == 1) ? 350.0f : 430.0f;
}

float MaxDistance(bool shared) {
	const float base = BaseDistance();
	if (!shared) {
		return base * kPanoramicMaxScale;
	}
	return base * ((activeConfig.Actor.playerCount > 1) ? kSharedMultiplayerMaxScale : kSharedSinglePlayerMaxScale);
}

// The eye is on the far side of the focus, so a point ahead of the focus needs dot(o, forward) less distance.
float RequiredDistance(const CameraData& cameraData, const glm::vec3& frameFocus, const glm::vec3& rangeCenter, bool rangeFromPlayers) {
	const glm::vec3 eye(cameraData.data[0].x, cameraData.data[0].y, cameraData.data[0].z);
	const glm::vec3 lookat(cameraData.data[1].x, cameraData.data[1].y, cameraData.data[1].z);

	glm::vec3 forward = lookat - eye;
	const float forwardLength = glm::length(forward);
	if (forwardLength < 0.0001f) {
		return BaseDistance();
	}
	forward /= forwardLength;

	glm::vec3 right = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), forward);
	const float rightLength = glm::length(right);
	if (rightLength < 0.0001f) {
		right = glm::vec3(1.0f, 0.0f, 0.0f);
	} else {
		right /= rightLength;
	}
	const glm::vec3 up = glm::cross(forward, right);

	float fov = cameraData.fov * activeCrimsonConfig.Camera.fovMultiplier;
	if (!(fov > 0.05f)) {
		fov = 0.8f; // camera hasn't been filled in yet
	}
	fov = (std::clamp)(fov, 0.2f, 1.8f);
	const float tanY = tanf(fov * 0.5f);
	const float aspect = (g_uiSize.y > 1.0f) ? (g_uiSize.x / g_uiSize.y) : (16.0f / 9.0f);
	const float tanX = tanY * aspect;

	float required = BaseDistance();
	auto consider = [&](const glm::vec3& position) {
		const glm::vec3 offset = position - frameFocus;
		const float ahead = glm::dot(offset, forward);
		const float horizontal = fabsf(glm::dot(offset, right)) / (tanX * kFramingSafety);
		const float vertical = fabsf(glm::dot(offset, up)) / (tanY * kFramingSafety);
		required = (std::max)(required, (std::max)(horizontal, vertical) - ahead);
	};

	for (std::size_t i = 0; i < s_playerPointCount; ++i) {
		consider(s_playerPoints[i]);
	}
	if (s_mode == Mode::Shared && activeConfig.Actor.playerCount <= 1) {
		for (std::size_t i = 0; i < s_targetCount; ++i) {
			consider(s_targets[i].position);
		}
	} else {
		for (std::size_t i = 0; i < s_enemyPointCount; ++i) {
			bool inRange = glm::length(s_enemyPoints[i] - rangeCenter) < kEnemyFrameRange;
			for (std::size_t p = 0; rangeFromPlayers && !inRange && p < s_playerPointCount; ++p) {
				inRange = glm::length(s_enemyPoints[i] - s_playerPoints[p]) < kEnemyFrameRange;
			}
			if (inRange) {
				consider(s_enemyPoints[i]);
			}
		}
	}
	return required;
}

void StepDistance(float target, float minDistance, float maxDistance, float dt) {
	if (target > s_distance) {
		s_distance += (target - s_distance) * (1.0f - expf(-dt / kDistanceOutTau));
		s_distanceHold = 0.0f;
		s_pullingIn = false;
	} else if (target < s_distance) {
		if (!s_pullingIn) {
			if (target < s_distance * kDistanceDeadband) {
				s_distanceHold += dt;
				if (s_distanceHold >= kDistanceHoldTime) {
					s_pullingIn = true;
				}
			} else {
				s_distanceHold = 0.0f;
			}
		}
		if (s_pullingIn) {
			s_distance += (target - s_distance) * (1.0f - expf(-dt / kDistanceInTau));
			if (s_distance - target < kPullingInStop) {
				s_distance = target;
				s_pullingIn = false;
			}
		}
	}

	s_distance = (std::max)(s_distance, minDistance);
	if (s_distance > maxDistance) {
		// a preset or mode change can leave the old, longer distance behind, ease it in instead of snapping
		s_distance += (maxDistance - s_distance) * (1.0f - expf(-dt / kDistanceInTau));
	}
}

} // namespace

void UpdateMultiplayerCameraMode() {
	static uint8 s_lastDefault = UINT8_MAX;
	static uint8 s_lastPlayerCount = 0;

	const uint8 configured = (activeCrimsonConfig.Camera.multiplayerCameraMode < MULTIPLAYERCAMERA::COUNT) ?
		activeCrimsonConfig.Camera.multiplayerCameraMode : MULTIPLAYERCAMERA::SPLITSCREEN;
	if (configured != s_lastDefault || activeConfig.Actor.playerCount != s_lastPlayerCount) {
		s_lastDefault = configured;
		s_lastPlayerCount = activeConfig.Actor.playerCount;
		g_multiplayerCameraMode = configured;
	}
}

bool Wanted() {
	if (activeConfig.Actor.playerCount > 1) {
		return g_multiplayerCameraMode == MULTIPLAYERCAMERA::SHARED_CAM;
	}
	return activeCrimsonConfig.Camera.singlePlayerSharedCamera;
}

bool Active() {
	return s_mode != Mode::Off;
}

bool NeedsThirdPerson() {
	return activeConfig.Actor.playerCount > 1 && g_multiplayerCameraMode == MULTIPLAYERCAMERA::SHARED_CAM;
}

void Reset() {
	s_mode = Mode::Off;
	s_focusValid = false;
	s_blendStart = -1.0;
	s_engageTime = -1.0;
	s_releaseTime = -1.0;
	s_released = false;
	s_memberCount = 0;
	s_lastMemberCount = 0;
	s_playerPointCount = 0;
	s_enemyPointCount = 0;
	ClearTrackedTargets();
	s_distanceHold = 0.0f;
	s_pullingIn = false;
	g_isMPCamActive = false;
	g_isParanoramicCamActive = false;
	CrimsonDetours::ToggleCustomCameraPositioning(false);
	CrimsonPatches::DisableLockOnCamera(false);
}

void Update() {
	auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_10222 || !pool_10222[3] || !pool_10222[8]) {
		Reset();
		return;
	}
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);
	auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool_10222[8]);

	auto pool_events = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_events || !pool_events[8] || !pool_events[12]) {
		Reset();
		return;
	}
	auto& eventData = *reinterpret_cast<EventData*>(pool_events[8]);
	auto& nextEventData = *reinterpret_cast<NextEventData*>(pool_events[12]);
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	// M18 / M20 credits transitions break on a custom target, room 227 has fixed cameras.
	// Arkham pt2 only runs with single player Shared, Vergil is Dante's clone there.
	const bool arkhamPt2Shared = activeConfig.Actor.playerCount <= 1 && activeCrimsonConfig.Camera.singlePlayerSharedCamera;
	if (mainActorData.mode == ACTOR_MODE::MISSION_18 || (mainActorData.mode == ACTOR_MODE::MISSION_19 && !arkhamPt2Shared) ||
		(sessionData.mission == 20 && nextEventData.room == 12) ||
		(eventData.room == ROOM::ROUNDED_PATHWAY_4 && activeConfig.Actor.playerCount <= 1)) {
		Reset();
		return;
	}

	if (!ReadPosition(mainActorData.position, s_mainPosition)) {
		Reset();
		return;
	}

	static uint32 s_lastRoom = UINT32_MAX;
	if (eventData.room != s_lastRoom) {
		s_lastRoom = eventData.room;
		s_focusValid = false;
		s_blendStart = -1.0;
		ClearTrackedTargets();
	}

	s_playerPointCount = 0;
	s_enemyPointCount = 0;
	s_memberCount = 0;

	const bool multiplayer = activeConfig.Actor.playerCount > 1;
	const double now = CrimsonClock::Time();

	int alivePlayers = 0;
	bool clonePresent = false;
	bool enemyNearMain = false;
	const uint8 playerCount = (std::min)(activeConfig.Actor.playerCount, static_cast<uint8>(PLAYER_COUNT));

	for (uint8 playerIndex = 0; playerIndex < playerCount; ++playerIndex) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
		if (!newActorData.baseAddr) {
			continue;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

		glm::vec3 position;
		if (!ReadPosition(actorData.position, position)) {
			continue;
		}
		if (actorData.dead) {
			continue;
		}

		++alivePlayers;
		s_playerPoints[s_playerPointCount++] = position;
		s_members[s_memberCount++] = reinterpret_cast<uintptr_t>(newActorData.baseAddr);

		if (!multiplayer) {
			uintptr_t targetOwner = 0;
			glm::vec3 targetPosition;
			if (ReadLockOnTarget(actorData, targetOwner, targetPosition)) {
				UpsertTarget(targetOwner, targetPosition, now);
			}
		}

		if (actorData.doppelganger && actorData.cloneActorBaseAddr) {
			auto& cloneData = *reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr);
			glm::vec3 clonePosition;
			if (ReadPosition(cloneData.position, clonePosition)) {
				clonePresent = true;
				s_playerPoints[s_playerPointCount++] = clonePosition;
				s_members[s_memberCount++] = reinterpret_cast<uintptr_t>(actorData.cloneActorBaseAddr);

				if (!multiplayer) {
					uintptr_t targetOwner = 0;
					glm::vec3 targetPosition;
					if (ReadLockOnTarget(cloneData, targetOwner, targetPosition)) {
						UpsertTarget(targetOwner, targetPosition, now);
					}
				}
			}
		}
	}

	const bool targetsChanged = SyncTrackedTargets(now, multiplayer);

	// Bloody Palace and the big boss arenas get more room before we drop out of Shared.
	const bool largeArena = (eventData.room >= ROOM::BLOODY_PALACE_1 && eventData.room <= ROOM::BLOODY_PALACE_10) ||
		eventData.room == ROOM::DAMNED_CHESS_BOARD || eventData.room == ROOM::UNSACRED_HELLGATE;
	const float sharedRange = largeArena ? kSharedRangeLargeArena : kSharedRange;
	bool withinRange = true;
	for (std::size_t i = 0; i < s_playerPointCount; ++i) {
		if (glm::length(s_playerPoints[i] - s_mainPosition) >= sharedRange) {
			withinRange = false;
			break;
		}
	}

	for (std::size_t i = 0; i < enemyVectorData.count && i < 50; ++i) {
		auto& enemy = enemyVectorData.metadata[i];
		if (!enemy.baseAddr) {
			continue;
		}
		auto& enemyData = *reinterpret_cast<EnemyActorData*>(enemy.baseAddr);
		if (!enemyData.baseAddr) {
			continue;
		}

		glm::vec3 position;
		if (!ReadPosition(enemyData.position, position)) {
			continue;
		}
		s_enemyPoints[s_enemyPointCount++] = position;

		if (glm::length(position - s_mainPosition) < kPanoramicEnemyRange) {
			enemyNearMain = true;
		}
	}

	glm::vec3 focus(0.0f);
	float totalWeight = 0.0f;
	for (std::size_t i = 0; i < s_playerPointCount; ++i) {
		focus += s_playerPoints[i];
		totalWeight += 1.0f;
	}
	auto addFocusPoint = [&](const glm::vec3& point) {
		float nearest = FLT_MAX;
		for (std::size_t p = 0; p < s_playerPointCount; ++p) {
			nearest = (std::min)(nearest, glm::length(point - s_playerPoints[p]));
		}
		if (nearest < kEnemyFocusFar) {
			const float weight = kEnemyFocusWeight * (1.0f - CrimsonUtil::smoothstep(kEnemyFocusNear, kEnemyFocusFar, nearest));
			focus += point * weight;
			totalWeight += weight;
		}
	};
	if (multiplayer) {
		for (std::size_t i = 0; i < s_enemyPointCount; ++i) {
			addFocusPoint(s_enemyPoints[i]);
		}
	} else {
		for (std::size_t i = 0; i < s_targetCount; ++i) {
			addFocusPoint(s_targets[i].position);
		}
	}
	focus = (totalWeight > 0.0f) ? (focus / totalWeight) : s_mainPosition;

	const bool sharedReady = multiplayer ? (alivePlayers >= 2) : (clonePresent && !mainActorData.dead);
	const bool sharedWanted = Wanted();
	const bool sharedAllowed = sharedWanted && sharedReady && withinRange;

	const Mode previousMode = s_mode;

	if (sharedAllowed) {
		s_releaseTime = -1.0;
		if (s_mode != Mode::Shared) {
			if (!s_released) {
				s_mode = Mode::Shared;
				s_engageTime = -1.0;
			} else {
				if (s_engageTime < 0.0) {
					s_engageTime = now;
				}
				if (now - s_engageTime >= kEngageDwellTime) {
					s_mode = Mode::Shared;
					s_released = false;
					s_engageTime = -1.0;
				}
			}
		}
	} else {
		s_engageTime = -1.0;
		if (!sharedWanted || !sharedReady) {
			s_released = false;
		}
		if (s_mode == Mode::Shared) {
			if (!sharedWanted || !sharedReady) {
				s_mode = Mode::Off;
				s_releaseTime = -1.0;
			} else if (!withinRange) {
				if (s_releaseTime < 0.0) {
					s_releaseTime = now;
				}
				if (now - s_releaseTime >= kReleaseHoldTime) {
					s_mode = Mode::Off;
					s_released = true;
					s_releaseTime = -1.0;
				}
			} else {
				s_releaseTime = -1.0;
			}
		}
	}

	const bool panoramicWanted = !multiplayer && activeCrimsonConfig.Camera.panoramicCam && g_inCombat && enemyNearMain;
	if (s_mode != Mode::Shared) {
		if (panoramicWanted) {
			s_mode = Mode::Panoramic;
		} else if (s_mode == Mode::Panoramic) {
			s_mode = Mode::Off;
		}
	}

	bool membershipChanged = (s_memberCount != s_lastMemberCount);
	for (std::size_t i = 0; !membershipChanged && i < s_memberCount; ++i) {
		membershipChanged = (s_members[i] != s_lastMembers[i]);
	}
	s_lastMemberCount = s_memberCount;
	s_lastMembers = s_members;

	if (s_mode != previousMode) {
		s_distanceHold = 0.0f;
		s_pullingIn = false;
	}

	const glm::vec3 target = (s_mode == Mode::Shared) ? focus : s_mainPosition;
	if (!s_focusValid) {
		s_focus = target;
		s_focusValid = true;
		s_blendStart = -1.0;
	} else {
		if (s_mode != previousMode || (s_mode == Mode::Shared && membershipChanged) ||
			(s_mode == Mode::Shared && !multiplayer && targetsChanged)) {
			s_blendFrom = s_focus;
			s_blendStart = now;
		}
		if (s_blendStart >= 0.0) {
			const float t = static_cast<float>((now - s_blendStart) / kFocusBlendTime);
			if (t >= 1.0f) {
				s_focus = target;
				s_blendStart = -1.0;
			} else {
				const float blend = t * t * (3.0f - 2.0f * t);
				s_focus = s_blendFrom + (target - s_blendFrom) * blend;
			}
		} else {
			s_focus = target;
		}
	}

	g_customCameraPos[0] = s_focus.x;
	g_customCameraPos[1] = s_focus.y;
	g_customCameraPos[2] = s_focus.z;
	g_customCameraPos[3] = 1.0f;

	const bool sharedActive = s_mode == Mode::Shared;
	g_isMPCamActive = sharedActive;
	g_isParanoramicCamActive = s_mode == Mode::Panoramic;
	CrimsonDetours::ToggleCustomCameraPositioning(sharedActive);
	CrimsonPatches::DisableLockOnCamera(sharedActive && multiplayer);
}

bool ApplyDistance(CameraData& cameraData) {
	const int preset = activeCrimsonConfig.Camera.distance;
	const float baseDistance = BaseDistance();
	const bool shared = s_mode == Mode::Shared && activeConfig.Actor.enable;
	const bool panoramic = s_mode == Mode::Panoramic && preset == 2;

	const double now = CrimsonClock::Time();
	const float dt = (s_distanceTime > 0.0) ? static_cast<float>((std::clamp)(now - s_distanceTime, 0.0, 0.1)) : (1.0f / 60.0f);
	s_distanceTime = now;
	s_distanceDt = dt;

	if (!shared && !panoramic) {
		if (!s_distanceValid) {
			return false;
		}

		s_distance += (baseDistance - s_distance) * (1.0f - expf(-dt / kDistanceInTau));
		if (fabsf(s_distance - baseDistance) < 0.5f) {
			s_distance = baseDistance;
			s_distanceValid = false;
		}
		cameraData.distanceCam = s_distance;
		return true;
	}

	if ((panoramic || (shared && activeConfig.Actor.playerCount <= 1)) && cameraData.transitionToLockOnCam != 0) {
		return true; // ApplyLockOnDistance frames it
	}

	const float maxDistance = MaxDistance(shared);
	if (!s_distanceValid) {
		s_distance = (std::clamp)(cameraData.distanceCam, baseDistance, maxDistance);
		s_distanceValid = true;
		s_distanceHold = 0.0f;
		s_pullingIn = false;
	}

	const glm::vec3 focus = s_focusValid ? s_focus : s_mainPosition;
	// The game puts the lookat at +0xD0 above the target we write, so frame from there.
	const float required = RequiredDistance(cameraData, focus + glm::vec3(0.0f, cameraData.height, 0.0f), focus, shared);
	const float target = (std::clamp)(required, baseDistance, maxDistance);

	StepDistance(target, baseDistance, maxDistance, dt);
	cameraData.distanceCam = s_distance;
	return true;
}

// Panoramic and single player Shared, multiplayer Shared keeps lock-on cam off. Runs after CameraLockOnDistanceController applied its preset.
bool ApplyLockOnDistance(CameraData& cameraData) {
	// the preset controller may leave our last write alone, so remember the vanilla value ourselves
	const float base = (s_lockOnOverride && cameraData.distanceLockOn == s_lockOnWritten) ? s_lockOnBase : cameraData.distanceLockOn;
	s_lockOnBase = base;

	const bool sharedSP = s_mode == Mode::Shared && activeConfig.Actor.playerCount <= 1;
	const bool active = ((s_mode == Mode::Panoramic && activeCrimsonConfig.Camera.distance == 2) || sharedSP) &&
		cameraData.transitionToLockOnCam != 0 && cameraData.targetBaseAddr;
	glm::vec3 player, target, lookat;
	if (!active ||
		!ReadPosition(*reinterpret_cast<vec4*>(cameraData.targetBaseAddr + 0x80), player) ||
		!ReadPosition(cameraData.lockOnTargetPos, target) ||
		!ReadPosition(cameraData.camcoords1, lookat)) {
		if (s_lockOnOverride) {
			cameraData.distanceLockOn = base;
			s_lockOnOverride = false;
		}
		return false;
	}
	player.y += cameraData.height;

	// UpdateCameraLockOn_sub_1400572A0 adds a quarter of the player/target gap on top of distanceLockOn
	const float extra = 0.25f * glm::length(target - player);
	const float minDistance = base + extra;
	const float maxDistance = (std::max)(MaxDistance(sharedSP) + extra, minDistance);
	if (!s_distanceValid) {
		s_distance = minDistance;
		s_distanceValid = true;
		s_distanceHold = 0.0f;
		s_pullingIn = false;
	}

	const float required = RequiredDistance(cameraData, lookat, s_mainPosition, false);
	StepDistance((std::clamp)(required, minDistance, maxDistance), minDistance, maxDistance, s_distanceDt);

	s_lockOnWritten = s_distance - extra;
	s_lockOnOverride = true;
	cameraData.distanceLockOn = s_lockOnWritten;
	return true;
}

} // namespace CrimsonSharedCam
