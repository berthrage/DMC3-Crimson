#include "CrimsonYamato.hpp"

#include "Config.hpp"
#include "CrimsonAnimation.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonConfigGameplay.hpp"
#include "CrimsonFX.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonUtil.hpp"
#include "DMC3Input.hpp"
#include "CrimsonProgression.hpp"
#include "File.hpp"
#include "Global.hpp"
#include "Internal.hpp"

namespace CrimsonYamato {

namespace {

enum {
	YAMATO_UPPER_SLASH_1_FX = 0x87, // Upper Slash part 1, kept alive by action 7
	YAMATO_UPPER_SLASH_2_FX = 0x88, // Upper Slash part 2, kept alive by action 8
	YAMATO_SHEATH_FX        = 0x89, // sheath slash played as Upper Slash enters its tail
};

constexpr uintptr_t WEAPON_MOTION_PART = 0x1D80; // weapon's BodyPartData, plays the blade pose clips

} // namespace

// Baked in-game. Frames are the High Time clip's own.
static const float HIGH_TIME_DRAW_FRAME           = 15.0f;
static const float HIGH_TIME_SHEATH_POSE_FRAME    = 60.0f;
static const float HIGH_TIME_SHEATH_FX_FRAME      = 82.0f;
static const float HIGH_TIME_SHEATH_SOUND_FRAME   = 95.0f; // Combo 3 clicks the sheath 13 frames after its flash
static const float HIGH_TIME_SHEATH_END_FRAME     = 102.0f;
static const float HIGH_TIME_SHEATH_KEY_END_FRAME = 101.0f;
static const int   HIGH_TIME_SHEATH_SEEK_FRAME    = 155;
static const uint8 HIGH_TIME_BLADE_POSES[3]       = { 0x05, 0x10, 0x01 }; // draw, sheath pose, sheathed
static const float HIGH_TIME_DRAW_POSITION[3]         = { 0.0f, 0.0f, 0.0f };
static const float HIGH_TIME_DRAW_ROTATION_DEGREES[3] = { -2.5f, -14.5f, -0.5f };
// Stage 1 root, blended from the sheath pose frame to the end key frame.
static const float HIGH_TIME_SHEATH_KEY_POSITION[2][3]         = { { -12.5f, 0.0f, -5.3f }, { -3.75f, 0.0f, -0.25f } };
static const float HIGH_TIME_SHEATH_KEY_ROTATION_DEGREES[2][3] = { { 15.0f, -113.5f, -206.5f }, { 9.0f, -131.0f, -203.0f } };
static const uint8 HIGH_TIME_RISING_DRAW_POSE     = 0x10;
static const uint8 HIGH_TIME_RISING_SHEATHED_POSE = 0x01;

static uintptr_t s_yamatoHighTimePubs[PLAYER_COUNT][ENTITY_COUNT][2] = {}; // 0 = Upper Slash slash, 1 = sheath
static uint32 s_yamatoHighTimeLastAction[PLAYER_COUNT][ENTITY_COUNT] = {};
static bool s_yamatoHighTimeSheathFxPlayed[PLAYER_COUNT][ENTITY_COUNT] = {};
static bool s_yamatoHighTimeSheathSoundPlayed[PLAYER_COUNT][ENTITY_COUNT] = {};
static bool s_yamatoHighTimeFxAdvancePending[PLAYER_COUNT][ENTITY_COUNT] = {};
static int s_yamatoHighTimeSeekedStage[PLAYER_COUNT][ENTITY_COUNT] = {};    // -1 for none
static int s_yamatoHighTimeBladeStage[PLAYER_COUNT][ENTITY_COUNT] = {};
static float s_yamatoHighTimeFrame[PLAYER_COUNT][ENTITY_COUNT];
static bool s_yamatoHighTimeBladeFlipped[PLAYER_COUNT][ENTITY_COUNT] = {};

// Combo 3's sheath award, style + DT when the enemy is close. ExecuteYamatoCombo3Move_sub_14021B650
void AwardSheathStyle(PlayerActorData& actorData, byte8* characterSettings) {
	auto pool = CrimsonReversedCalls::GetActorPool();
	auto settings = reinterpret_cast<uintptr_t>(characterSettings); // actor+0x3DF8
	if (!pool || !pool[8] || !settings) return;
	float searchRange = CrimsonReversedCalls::GetSheathStyleSearchRange();
	uintptr_t closest = CrimsonReversedCalls::FindClosestActorInRange_sub_1401A5070(pool[8], &actorData.position, searchRange);
	if (!closest) return;
	vec4 enemyPos = {};
	CrimsonReversedCalls::ActorSetEntry_GetPosition(closest, &enemyPos);
	if (*reinterpret_cast<float*>(settings + 0x228) <= CrimsonReversedCalls::CalcDistanceVec4_sub_14032E5F0(&enemyPos, &actorData.position)) return;
	CrimsonReversedCalls::StyleAwardMoveKey_sub_140279D30(reinterpret_cast<uintptr_t>(&actorData.styleData), 0x13E,
		*reinterpret_cast<float*>(settings + 0x1A0), *reinterpret_cast<float*>(settings + 0x1A4));
	CrimsonReversedCalls::CPlAddDTGauge_sub_1401EC2E0(reinterpret_cast<uintptr_t>(&actorData), *reinterpret_cast<float*>(settings + 0x1A8));
}

bool SoftenYamatoHighTimeShake(PlayerActorData& actorData, uint8 preset) {
	using namespace ACTION_VERGIL;

	if (actorData.character != CHARACTER::VERGIL) {
		return false;
	}

	auto& inYamatoHighTime = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[actorData.newPlayerIndex].inYamatoHighTime
		: crimsonPlayer[actorData.newPlayerIndex].inYamatoHighTimeClone;
	if (!inYamatoHighTime || (actorData.action != YAMATO_FORCE_EDGE_HIGH_TIME)) {
		return false;
	}

	auto sceneState = CrimsonReversedCalls::GetSceneState();
	if (!sceneState) {
		return true;
	}

	// Grounded High Time borrows Force Edge's shake, we let the game set it then tone it down
	static const float SHAKE_AMPLITUDE_SCALE = 0.3f;
	static const float SHAKE_DURATION_SCALE = 0.5f;
	CrimsonReversedCalls::WeaponScreenShake_sub_140325970(sceneState, preset);
	*reinterpret_cast<float*>(sceneState + 0x230) *= SHAKE_AMPLITUDE_SCALE;
	auto duration = reinterpret_cast<uint16*>(sceneState + 0x238);
	duration[0] = (uint16)(duration[0] * SHAKE_DURATION_SCALE);
	duration[1] = (uint16)(duration[1] * SHAKE_DURATION_SCALE);
	return true;
}

// Per frame from CrimsonGameplay::VergilYamatoHighTime, FX/blade pose/sheath
void UpdateYamatoHighTime(byte8* actorBaseAddr, bool inYamatoHighTime) {
	using namespace ACTION_VERGIL;

	if (!actorBaseAddr) return;

	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	auto& motionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer :
		crimsonPlayer[playerIndex].motionTimerClone;
	auto& vergilSword = *reinterpret_cast<Sword*>(actorData.nextBaseAddr);
	constexpr float HIGH_TIME_LAUNCH_FX_FRAME = 23.0f;
	constexpr float HIGH_TIME_LAUNCH_FX_ADVANCE = 21.0f; // effect's own lead-in, skipped after it spawns

	// Upper Slash effects stand in for Force Edge's 0xAB/0xAC, which the owner-action detour kills.
	auto& yamatoPubs = s_yamatoHighTimePubs[playerIndex][entityIndex];
	if (!inYamatoHighTime || actorData.action != s_yamatoHighTimeLastAction[playerIndex][entityIndex]) {
		yamatoPubs[0] = 0;
		yamatoPubs[1] = 0;
		s_yamatoHighTimeSheathFxPlayed[playerIndex][entityIndex] = false;
		s_yamatoHighTimeSheathSoundPlayed[playerIndex][entityIndex] = false;
		s_yamatoHighTimeFxAdvancePending[playerIndex][entityIndex] = false;
		s_yamatoHighTimeSeekedStage[playerIndex][entityIndex] = -1;
		s_yamatoHighTimeBladeStage[playerIndex][entityIndex] = -1;
	}
	if (inYamatoHighTime && actorData.action != s_yamatoHighTimeLastAction[playerIndex][entityIndex]) {
		if (actorData.action == YAMATO_FORCE_EDGE_HIGH_TIME) {
			yamatoPubs[0] = CrimsonFX::PlayVanillaEffectPub(YAMATO_UPPER_SLASH_1_FX,
				CrimsonFX::GetModelPhysicsMatrix(actorData), actorData);
		}
	}
	s_yamatoHighTimeLastAction[playerIndex][entityIndex] = actorData.action;

	if (inYamatoHighTime) {
		if (actorData.action == YAMATO_FORCE_EDGE_HIGH_TIME) {
			// Upper Slash's frame can still be bound on the first tick.
			bool highTimeClip = actorData.motionData[0].group == MOTION_GROUP_VERGIL::YAMATO_FORCE_EDGE && actorData.motionData[0].index == 7;
			float highTimeFrame = highTimeClip ? CrimsonAnimation::GetMotionFrame(actorBaseAddr) : -1.0f;
			int stage = -1;
			if (highTimeFrame >= HIGH_TIME_SHEATH_END_FRAME) {
				stage = 2;
			}
			else if (highTimeFrame >= HIGH_TIME_SHEATH_POSE_FRAME) {
				stage = 1;
			}
			else if (highTimeFrame >= HIGH_TIME_DRAW_FRAME) {
				stage = 0;
			}
			s_yamatoHighTimeBladeStage[playerIndex][entityIndex] = stage;
			s_yamatoHighTimeFrame[playerIndex][entityIndex] = highTimeFrame;
			if (stage >= 0) {
				uintptr_t part = reinterpret_cast<uintptr_t>(&vergilSword) + WEAPON_MOTION_PART;
				auto& partData = *reinterpret_cast<BodyPartData*>(part);
				uint8 pose = HIGH_TIME_BLADE_POSES[stage];
				actorData.weaponMotionState[7] = pose;
				vergilSword.hideYamatoTip = stage != 0;
				// Seeking past 0x10's reverse-grip hold keeps the blade lined up with the scabbard.
				if (stage == 1) {
					int& seekedStage = s_yamatoHighTimeSeekedStage[playerIndex][entityIndex];
					if (seekedStage != stage || partData.index != (uint32)pose ||
						partData.frame < (float)HIGH_TIME_SHEATH_SEEK_FRAME - 1.0f) {
						CrimsonReversedCalls::SetMotion_sub_14005A290(part, 0, pose, (int16)HIGH_TIME_SHEATH_SEEK_FRAME, 0xFF, 0, 0);
						seekedStage = stage;
					}
					// Keep the weapon update from restarting the clip from its first frame.
					actorData.lastWeaponMotionState7 = pose;
					vergilSword.appliedBladePose = pose;
				}
			}
			if (highTimeFrame >= HIGH_TIME_SHEATH_FX_FRAME && !s_yamatoHighTimeSheathFxPlayed[playerIndex][entityIndex]) {
				if (auto anchor = vergilSword.anchors[1]) {
					yamatoPubs[1] = CrimsonFX::PlayVanillaEffectPub(YAMATO_SHEATH_FX, anchor->matrix, actorData);
				}
				s_yamatoHighTimeSheathFxPlayed[playerIndex][entityIndex] = true;
			}
			if (highTimeFrame >= HIGH_TIME_SHEATH_SOUND_FRAME &&
				!s_yamatoHighTimeSheathSoundPlayed[playerIndex][entityIndex]) {
				// Combo 3's sheath click, Yamato sound type 11 index 2
				CrimsonReversedCalls::PlaySFXWithPos_ByType_sub_140339930(CrimsonReversedCalls::GetSFXContext(),
					2, (uintptr_t)&actorData.position, 11);
				AwardSheathStyle(actorData, actorData.actionData[5]);
				s_yamatoHighTimeSheathSoundPlayed[playerIndex][entityIndex] = true;
			}
		}
		else if (actorData.action == YAMATO_FORCE_EDGE_HIGH_TIME_LAUNCH) {
			// Upper Slash part 2's effect spawns once the launch clip reaches it, not on action entry.
			bool launchClip = actorData.motionData[0].group == MOTION_GROUP_VERGIL::YAMATO_FORCE_EDGE && actorData.motionData[0].index == 8;
			float launchFrame = launchClip ? CrimsonAnimation::GetMotionFrame(actorBaseAddr) : -1.0f;
			if (launchFrame >= HIGH_TIME_LAUNCH_FX_FRAME && yamatoPubs[0] == 0) {
				yamatoPubs[0] = CrimsonFX::PlayVanillaEffectPub(YAMATO_UPPER_SLASH_2_FX,
					CrimsonFX::GetModelPhysicsMatrix(actorData), actorData);
				s_yamatoHighTimeFxAdvancePending[playerIndex][entityIndex] = true;
			}
			// Fast-forward after the first update, it skips the effect's slow lead-in.
			if (s_yamatoHighTimeFxAdvancePending[playerIndex][entityIndex] && yamatoPubs[0] != 0) {
				if (CrimsonFX::AdvanceVanillaEffectPub(yamatoPubs[0], HIGH_TIME_LAUNCH_FX_ADVANCE)) {
					s_yamatoHighTimeFxAdvancePending[playerIndex][entityIndex] = false;
				}
			}
			actorData.weaponMotionState[7] = (motionTimer < 0.4f) ? HIGH_TIME_RISING_DRAW_POSE : HIGH_TIME_RISING_SHEATHED_POSE;
			vergilSword.hideYamatoTip = false;
		}
	}
}

// From InterceptingCollisions; the model/joint address isn't attack identity.
float ScaleHighTimeHitboxRadius(const CollisionDataMetadata& collision, float radius) {
	if (!activeConfig.Actor.enable) {
		return radius;
	}
	if (collision.dmgDataAddr != appBaseAddr + damageDataOffsets.forceEdgeHighTimeHit) {
		return radius;
	}
	if (!collision.owner) {
		return radius;
	}

	for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
		auto& playerData = GetPlayerData(playerIndex);
		for (uint8 entityIndex = 0; entityIndex < ENTITY_COUNT; entityIndex++) {
			auto& newActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, entityIndex);
			if (!newActorData.baseAddr || newActorData.baseAddr != collision.owner) {
				continue;
			}

			auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
			if (collision.collisionDataAddr != &actorData.collisionData ||
				actorData.character != CHARACTER::VERGIL ||
				(actorData.action != ACTION_VERGIL::YAMATO_FORCE_EDGE_HIGH_TIME &&
					actorData.action != ACTION_VERGIL::YAMATO_FORCE_EDGE_HIGH_TIME_LAUNCH)) {
				continue;
			}

			auto& inYamatoHighTime = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].inYamatoHighTime :
				crimsonPlayer[playerIndex].inYamatoHighTimeClone;
			if (inYamatoHighTime) {
				return radius * 3.5f;
			}
		}
	}

	return radius;
}

// Kills Force Edge's 0xAB/0xAC during Yamato High Time and keeps the Yamato effects spawned for it alive by pointer.
bool GetYamatoHighTimeEffectAlive(PlayerActorData& actorData, uintptr_t pub, uint8 expectedAction, bool& alive) {
	using namespace ACTION_VERGIL;

	if (actorData.character != CHARACTER::VERGIL || actorData.newPlayerIndex >= PLAYER_COUNT ||
		actorData.newEntityIndex >= ENTITY_COUNT || actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {
		return false;
	}
	if (actorData.action != YAMATO_FORCE_EDGE_HIGH_TIME && actorData.action != YAMATO_FORCE_EDGE_HIGH_TIME_LAUNCH) {
		return false;
	}
	auto& inYamatoHighTime = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[actorData.newPlayerIndex].inYamatoHighTime :
		crimsonPlayer[actorData.newPlayerIndex].inYamatoHighTimeClone;
	if (!inYamatoHighTime) {
		return false;
	}

	auto& pubs = s_yamatoHighTimePubs[actorData.newPlayerIndex][actorData.newEntityIndex];
	if (pub && (pub == pubs[0] || pub == pubs[1])) {
		alive = true;
		return true;
	}
	if (expectedAction == YAMATO_FORCE_EDGE_HIGH_TIME || expectedAction == YAMATO_FORCE_EDGE_HIGH_TIME_LAUNCH) {
		alive = false;
		return true;
	}
	return false;
}

// Runs after the Yamato weapon update, which resets the blade root to identity
// 0x10's neutral section has the edge facing the other way.
void ApplyYamatoHighTimeBladeTurn(byte8* weaponAddr) {
	auto& weapon = *reinterpret_cast<WeaponData*>(weaponAddr);
	if (!weapon.actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(weapon.actorBaseAddr);
	if (actorData.character != CHARACTER::VERGIL || actorData.newPlayerIndex >= PLAYER_COUNT ||
		actorData.newEntityIndex >= ENTITY_COUNT || actorData.nextBaseAddr != weaponAddr) {
		return;
	}
	bool& flipped = s_yamatoHighTimeBladeFlipped[actorData.newPlayerIndex][actorData.newEntityIndex];
	int stage = s_yamatoHighTimeBladeStage[actorData.newPlayerIndex][actorData.newEntityIndex];
	bool inHighTime = actorData.action == ACTION_VERGIL::YAMATO_FORCE_EDGE_HIGH_TIME;
	// Combo 3 also runs 0x10, so a stage left over from a cut-short High Time must not move its blade.
	bool poseMatches = inHighTime && stage >= 0 && stage < 3 && actorData.weaponMotionState[7] == HIGH_TIME_BLADE_POSES[stage];
	bool useKeys = poseMatches && stage == 1;
	bool apply = poseMatches && (stage == 0 || useKeys);
	if (!apply && !flipped) {
		return;
	}
	auto anchor = weapon.anchors[0];
	if (!anchor || !anchor->parentMatrix) {
		return;
	}
	float* m = anchor->parentMatrix;
	for (int i = 0; i < 16; i++) {
		m[i] = (i % 5 == 0) ? 1.0f : 0.0f;
	}
	if (useKeys) {
		float span = HIGH_TIME_SHEATH_KEY_END_FRAME - HIGH_TIME_SHEATH_POSE_FRAME;
		float frame = s_yamatoHighTimeFrame[actorData.newPlayerIndex][actorData.newEntityIndex];
		float t = span > 0.0f ? (frame - HIGH_TIME_SHEATH_POSE_FRAME) / span : 1.0f;
		t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
		t = t * t * (3.0f - 2.0f * t);
		float a[16], b[16];
		CrimsonUtil::BuildRootMatrix(a, HIGH_TIME_SHEATH_KEY_POSITION[0], HIGH_TIME_SHEATH_KEY_ROTATION_DEGREES[0]);
		CrimsonUtil::BuildRootMatrix(b, HIGH_TIME_SHEATH_KEY_POSITION[1], HIGH_TIME_SHEATH_KEY_ROTATION_DEGREES[1]);
		CrimsonUtil::QuatToMat(CrimsonUtil::QuatSlerp(CrimsonUtil::MatToQuat(a), CrimsonUtil::MatToQuat(b), t), m);
		m[12] = a[12] + (b[12] - a[12]) * t;
		m[13] = a[13] + (b[13] - a[13]) * t;
		m[14] = a[14] + (b[14] - a[14]) * t;
	}
	else {
		CrimsonUtil::BuildRootMatrix(m, HIGH_TIME_DRAW_POSITION, HIGH_TIME_DRAW_ROTATION_DEGREES);
	}
	flipped = apply;
}

}