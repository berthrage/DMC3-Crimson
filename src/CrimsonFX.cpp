// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include <algorithm>
#include <thread>
#include <chrono>
#include <cstring>
#include <math.h>
#include "../ThirdParty/glm/glm.hpp"
#include "../ThirdParty/ImGui/imgui.h"
#include <ctime>
#include <iostream>
#include <cstdio>
#include "Utility/Detour.hpp"
#include "DebugDrawDX11.hpp"
#define DEBUG_DRAW_EXPLICIT_CONTEXT
#include "debug_draw.hpp"
#include "CrimsonDetours.hpp"
#include "DMC3Input.hpp"
#include "File.hpp"
#include "Internal.hpp"
#include "Actor.hpp"
#include "ActorBase.hpp"
#include "CrimsonGameplay.hpp"
#include "Core/Core.hpp"
#include "CrimsonSDL.hpp"
#include "Memory.hpp"
#include "Model.hpp"
#include "CrimsonSDL.hpp"
#include "Config.hpp"
#include "CrimsonProgression.hpp"
#include "Global.hpp"
#include "Vars.hpp"

#include "Core/Macros.h"
#include <deque>
#include "Training.hpp"
#include "CrimsonUtil.hpp"
#include "CrimsonCDraw.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonEfk.hpp"
#include "CrimsonEfkPreload.hpp"
#include "CrimsonSplitscreen.hpp"

namespace CrimsonFX {

#pragma region GeneralFX


void DTReadySFX() {
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

    auto pool_12405 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
    if (!pool_12405 || !pool_12405[3]) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_12405[3]);
    auto playerIndex = actorData.newPlayerIndex;


    if (actorData.magicPoints >= 3000 && !devilTriggerReadyPlayed) {
        CrimsonSDL::PlayDevilTriggerReady(playerIndex);
        devilTriggerReadyPlayed = true;
    } else if (actorData.magicPoints < 3000) {
        devilTriggerReadyPlayed = false;
    }
}

bool IsInactiveCharacterEffectOwner(byte8* actorBaseAddr) {
    if (!activeConfig.Actor.enable || !actorBaseAddr) {
        return false;
    }

    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;
    auto characterIndex = actorData.newCharacterIndex;
    if (actorData.newEntityIndex != ENTITY::MAIN || playerIndex >= PLAYER_COUNT ||
        characterIndex >= CHARACTER_COUNT) {
        return false;
    }

    if (GetNewActorData(playerIndex, characterIndex, ENTITY::MAIN).baseAddr != actorBaseAddr) {
        return false;
    }

    return GetPlayerData(playerIndex).activeCharacterIndex != characterIndex;
}

static bool IsFiniteLockOnPoint(const float point[3]) {
	return std::isfinite(point[0]) && std::isfinite(point[1]) && std::isfinite(point[2]);
}

// Crystals/wheels can have a separate entry for the cursor.
static void ReadLockOnEntryPosition(const byte8* entry, const byte8* owner, float out[3]) {
	if (!entry || !owner) {
		return;
	}
	float point[3];
	__try {
		if (*reinterpret_cast<const byte8* const*>(entry + 0x8) != owner) {
			return;
		}
		std::memcpy(point, entry + 0x20, sizeof(point));
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return;
	}
	if (IsFiniteLockOnPoint(point)) {
		std::memcpy(out, point, sizeof(point));
	}
}

struct LockOnAnchor {
	byte8* enemy = nullptr;
	float world[3] = {};
	bool hasWorld = false;
	float offsetX = 0.0f;
	float offsetY = 0.0f;
	bool hasOffset = false;
	int frame = -1;
	glm::vec3 smoothedAttachment = { 0.0f, 0.0f, 0.0f };
	glm::vec3 correction = { 0.0f, 0.0f, 0.0f };
	int correctionFrame = -1;
	bool hasCorrection = false;
};
static LockOnAnchor s_lockOnAnchor[PLAYER_COUNT];

// The lock-on point and enemy root can move independently, so ease the world-space attachment between them.
static glm::vec3 UpdateLockOnWorldCorrection(LockOnAnchor& anchor, byte8* owner) {
	const int frame = ImGui::GetFrameCount();
	if (anchor.correctionFrame == frame) {
		return anchor.correction;
	}
	const int previousFrame = anchor.correctionFrame;
	anchor.correctionFrame = frame;

	glm::vec3 rawAttachment = { 0.0f, 0.0f, 0.0f };
	const bool isEnemy = owner && CrimsonGameplay::IsEnemyActor(reinterpret_cast<uintptr_t>(owner));
	if (isEnemy) {
		const EnemyActorData* enemy = reinterpret_cast<const EnemyActorData*>(owner);
		const glm::vec3 root = { enemy->position.x, enemy->position.y, enemy->position.z };
		rawAttachment = glm::vec3(anchor.world[0], anchor.world[1], anchor.world[2]) - root;
	}
	if (!isEnemy || !std::isfinite(rawAttachment.x) || !std::isfinite(rawAttachment.y) || !std::isfinite(rawAttachment.z)) {
		anchor.smoothedAttachment = { 0.0f, 0.0f, 0.0f };
		anchor.correction = { 0.0f, 0.0f, 0.0f };
		anchor.hasCorrection = false;
		return anchor.correction;
	}

	const float snapDistance = 8.0f;
	const glm::vec3 delta = rawAttachment - anchor.smoothedAttachment;
	const bool snap = !anchor.hasCorrection || previousFrame != frame - 1 || glm::dot(delta, delta) >= snapDistance * snapDistance;
	if (snap) {
		anchor.smoothedAttachment = rawAttachment;
	} else {
		const float t = 1.0f - expf(-24.0f * ImGui::GetIO().DeltaTime);
		anchor.smoothedAttachment += delta * t;
	}
	anchor.hasCorrection = true;
	anchor.correction = anchor.smoothedAttachment - rawAttachment;
	return anchor.correction;
}

byte8* ComputeLockOnScreenData(PlayerActorData& actorData, const CameraData& cameraData, uint8 playerIndex) {
	float lockOnWorld[3] = { actorData.lockOnData.targetPosition.x, actorData.lockOnData.targetPosition.y, actorData.lockOnData.targetPosition.z };
	byte8* selected = actorData.lockOnData.targetBaseAddr60 ? actorData.lockOnData.targetBaseAddr60 - 0x60 : nullptr;
	ReadLockOnEntryPosition(actorData.lockOnData.targetEntry, selected, lockOnWorld);
	const bool hasWorld = selected && IsFiniteLockOnPoint(lockOnWorld);

	// The reticle can stay on a dying enemy after lock-on moves on. Keep its HP and last point together.
	byte8* ringEnemy = nullptr;
	float screenX = 0.0f;
	float screenY = 0.0f;
	byte8* anchorActor = nullptr;
	LockOnAnchor& anchor = s_lockOnAnchor[playerIndex];
	const bool reticleOk = HUD_LockOnScreenPoint(playerIndex, hasWorld ? lockOnWorld : nullptr, g_uiSize.x, g_uiSize.y, screenX, screenY, &anchorActor);
	if (reticleOk) {
		ringEnemy = anchorActor ? anchorActor : selected;
	}

	if (reticleOk && ringEnemy != anchor.enemy) {
		anchor = {};
		anchor.enemy = ringEnemy;
	}
	if (hasWorld && anchor.enemy == selected) {
		std::memcpy(anchor.world, lockOnWorld, sizeof(anchor.world));
		anchor.hasWorld = true;
	}

	bool hasFinal = false;
	float finalX = 0.0f;
	float finalY = 0.0f;
	if (reticleOk) {
		finalX = screenX;
		finalY = screenY;
		float projectedRawX = 0.0f;
		float projectedRawY = 0.0f;
		if (anchor.hasWorld && HUD_LockOnProjectWorld(playerIndex, anchor.world, g_uiSize.x, g_uiSize.y, projectedRawX, projectedRawY)) {
			// Keep the residual measured against the raw projection, the world correction is applied separately below
			const float targetOffsetX = screenX - projectedRawX;
			const float targetOffsetY = screenY - projectedRawY;
			// The three ring passes all call this each frame, so only ease once per frame
			if (!anchor.hasOffset) {
				anchor.offsetX = targetOffsetX;
				anchor.offsetY = targetOffsetY;
			} else if (anchor.frame != ImGui::GetFrameCount()) {
				const float smoothing = HUD_LockOnDebug().anchorSmoothing;
				const float t = smoothing > 0.0f ? 1.0f - expf(-smoothing * ImGui::GetIO().DeltaTime) : 1.0f;
				anchor.offsetX += (targetOffsetX - anchor.offsetX) * t;
				anchor.offsetY += (targetOffsetY - anchor.offsetY) * t;
			}
			anchor.frame = ImGui::GetFrameCount();
			anchor.hasOffset = true;
			finalX = projectedRawX + anchor.offsetX;
			finalY = projectedRawY + anchor.offsetY;
			if (hasWorld && ringEnemy == selected && HUD_LockOnDebug().anchorOnReticle) {
				const glm::vec3 correction = UpdateLockOnWorldCorrection(anchor, selected);
				if (correction.x != 0.0f || correction.y != 0.0f || correction.z != 0.0f) {
					const float correctedWorld[3] = {
						anchor.world[0] + correction.x,
						anchor.world[1] + correction.y,
						anchor.world[2] + correction.z
					};
					float correctedX = 0.0f;
					float correctedY = 0.0f;
					if (HUD_LockOnProjectWorld(playerIndex, correctedWorld, g_uiSize.x, g_uiSize.y, correctedX, correctedY)) {
						finalX = correctedX + anchor.offsetX;
						finalY = correctedY + anchor.offsetY;
					}
				}
			}
		}
		hasFinal = true;
	} else if (anchor.hasWorld && anchor.hasOffset) {
		float projectedX = 0.0f;
		float projectedY = 0.0f;
		if (HUD_LockOnProjectWorld(playerIndex, anchor.world, g_uiSize.x, g_uiSize.y, projectedX, projectedY)) {
			finalX = projectedX + anchor.offsetX;
			finalY = projectedY + anchor.offsetY;
			hasFinal = true;
		}
	}
	if (hasFinal) {
		crimsonPlayer[playerIndex].lockedEnemyScreenPosition = { finalX, finalY, 0.0f };
	}

	if (!anchor.hasWorld) {
		return ringEnemy;
	}
	glm::vec3 lockedEnemyPosition = { anchor.world[0], anchor.world[1], anchor.world[2] };
	glm::vec3 cameraPosition = { cameraData.data[0].x, cameraData.data[0].y, cameraData.data[0].z };
	{
		float splitEye[3];
		if (CrimsonSplitscreen::CameraEye(playerIndex, splitEye)) {
			cameraPosition = { splitEye[0], splitEye[1], splitEye[2] };
		}
	}
	crimsonPlayer[playerIndex].cameraLockedEnemyDistance = glm::distance(lockedEnemyPosition, cameraPosition);
	int distanceLockedEnemy = (int)crimsonPlayer[playerIndex].cameraLockedEnemyDistance / 20;
	crimsonPlayer[playerIndex].cameraLockedEnemyDistanceClamped = glm::clamp(distanceLockedEnemy, 0, 255);
	return ringEnemy;
}

void CalculateViewProperties(byte8* actorBaseAddr) {
	if (!actorBaseAddr) return;

	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!actorData.cloneActorBaseAddr) return;
	auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr);

	auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_10222 || !pool_10222[3]) return;
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);

	auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
	if (!pool_4449 || !pool_4449[147]) return;
	auto& cameraData = *reinterpret_cast<CameraData*>(pool_4449[147]);

	auto pool_11962 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_11962 || !pool_11962[8]) return;
	auto& eventData = *reinterpret_cast<EventData*>(pool_11962[8]);

	static bool doppelActive[PLAYER_COUNT] = { false };

    auto playerIndex = actorData.newPlayerIndex;
	auto indexToAssign = playerIndex * 2;
	auto cloneIndexToAssign = playerIndex * 2 + 1;
    
	glm::vec3 playerPosition = { actorData.position.x, actorData.position.y, actorData.position.z };
	glm::vec3 clonePosition = { cloneActorData.position.x, cloneActorData.position.y, cloneActorData.position.z };
	glm::vec3 mainActorPosition = { mainActorData.position.x, mainActorData.position.y, mainActorData.position.z };
	glm::vec3 cameraPosition = { cameraData.data[0].x, cameraData.data[0].y, cameraData.data[0].z };
	{
		float splitEye[3];
		if (CrimsonSplitscreen::CameraEye(playerIndex, splitEye)) {
			cameraPosition = { splitEye[0], splitEye[1], splitEye[2] };
		}
	}
	glm::vec3 cloneLockedEnemyPosition = { cloneActorData.lockOnData.targetPosition.x, cloneActorData.lockOnData.targetPosition.y, cloneActorData.lockOnData.targetPosition.z };

	auto& playerTo1PDistance = crimsonPlayer[playerIndex].playerTo1PDistance;
	auto& cloneTo1PDistance = crimsonPlayer[playerIndex].cloneTo1PDistance;
	auto& playerScreenPosition = crimsonPlayer[playerIndex].playerScreenPosition;
	auto& cloneScreenPosition = crimsonPlayer[playerIndex].cloneScreenPosition;

	auto& cloneLockedEnemyScreenPosition = crimsonPlayer[playerIndex].cloneLockedEnemyScreenPosition;
    auto& cameraPlayerDistance = crimsonPlayer[playerIndex].cameraPlayerDistance;
	auto& cameraCloneDistance = crimsonPlayer[playerIndex].cameraCloneDistance;
	auto& cameraCloneLockedEnemyDistance = crimsonPlayer[playerIndex].cameraCloneLockedEnemyDistance;
	auto& playerOutOfView = crimsonPlayer[playerIndex].playerOutOfView;
	auto& cloneOutOfView = crimsonPlayer[playerIndex].cloneOutOfView;

	playerTo1PDistance = glm::distance(playerPosition, mainActorPosition);
	cloneTo1PDistance = glm::distance(clonePosition, mainActorPosition);

	playerScreenPosition = debug_draw_world_to_screen_for_player((const float*)&actorData.position, 1.0f, playerIndex);
	cloneScreenPosition = debug_draw_world_to_screen_for_player((const float*)&cloneActorData.position, 1.0f, playerIndex);
	cloneLockedEnemyScreenPosition = debug_draw_world_to_screen_for_player((const float*)&cloneActorData.lockOnData.targetPosition, 1.0f, playerIndex);
	
    cameraPlayerDistance = glm::distance(playerPosition, cameraPosition);
	int distancePlayer = (int)cameraPlayerDistance / 20;
	crimsonPlayer[playerIndex].cameraPlayerDistanceClamped = glm::clamp(distancePlayer, 0, 255);
	g_plEntityCameraDistances[indexToAssign] = cameraPlayerDistance;

	cameraCloneDistance = glm::distance(clonePosition, cameraPosition);
	int distanceClone = (int)cameraCloneDistance / 20;
	crimsonPlayer[playerIndex].cameraCloneDistanceClamped = glm::clamp(distanceClone, 0, 255);
	g_plEntityCameraDistances[cloneIndexToAssign] = cameraCloneDistance;

	cameraCloneLockedEnemyDistance = glm::distance(cloneLockedEnemyPosition, cameraPosition);
	int distanceCloneLockedEnemy = (int)cameraCloneLockedEnemyDistance / 20;
	crimsonPlayer[playerIndex].cameraCloneLockedEnemyDistanceClamped = glm::clamp(distanceCloneLockedEnemy, 0, 255);

	// Calculate screen-relative angle for audio positioning
	float screenCenterX = g_uiSize.x * 0.5f;
	float screenOffsetX = playerScreenPosition.x - screenCenterX;
	float normalizedOffset = screenOffsetX / (g_uiSize.x * 0.5f); // Range: -1.0 to 1.0

	// Convert to the angle convention used by the custom SFX panning (0 = center, 90 = right)
	float angle = normalizedOffset * 90.0f; // Scale to -90 to +90 degrees

	// Apply deadzone for center audio positioning
	const float AUDIO_DEADZONE_ANGLE = 15.0f;
	if (std::abs(angle) < AUDIO_DEADZONE_ANGLE) {
		angle = 0.0f; // Force center audio
	}

	// Same calculation for clone
	float cloneScreenOffsetX = cloneScreenPosition.x - screenCenterX;
	float cloneNormalizedOffset = cloneScreenOffsetX / (g_uiSize.x * 0.5f);
	float angleClone = cloneNormalizedOffset * 90.0f;

	if (std::abs(angleClone) < AUDIO_DEADZONE_ANGLE) {
		angleClone = 0.0f; 
	}

	crimsonPlayer[playerIndex].playerScreenAngle = static_cast<int>(std::round(angle));
	crimsonPlayer[playerIndex].cloneScreenAngle = static_cast<int>(std::round(angleClone));


	float screenWidth = g_uiSize.x;
	float screenHeight = g_uiSize.y;
	const float screenMargin = 50.0f;

	if (playerScreenPosition.x < screenMargin || playerScreenPosition.x > screenWidth - screenMargin ||
		playerScreenPosition.y < screenMargin || playerScreenPosition.y > screenHeight - screenMargin) {

		playerOutOfView = true;
		g_plEntityOutOfView[indexToAssign] = true;
	}
	else {
		playerOutOfView = false;
		g_plEntityOutOfView[indexToAssign] = false;
	}


	if (cloneScreenPosition.x < screenMargin || cloneScreenPosition.x > screenWidth - screenMargin ||
		cloneScreenPosition.y < screenMargin || cloneScreenPosition.y > screenHeight - screenMargin) {

		cloneOutOfView = true;
		g_plEntityOutOfView[cloneIndexToAssign] = true;
	}
	else {
		cloneOutOfView = false;
		g_plEntityOutOfView[cloneIndexToAssign] = false;
	}

	g_plEntityPositions[indexToAssign].x = actorData.position.x;
	g_plEntityPositions[indexToAssign].y = actorData.position.y;
	g_plEntityPositions[indexToAssign].z = actorData.position.z;

	g_plEntityPositions[cloneIndexToAssign].x = cloneActorData.position.x;
	g_plEntityPositions[cloneIndexToAssign].y = cloneActorData.position.y;
	g_plEntityPositions[cloneIndexToAssign].z = cloneActorData.position.z;

	if (actorData.doppelganger == 1 && !doppelActive[playerIndex]) {
		g_activeClonesCount++;
		doppelActive[playerIndex] = true;
	}
	
	
	if (doppelActive[playerIndex] && actorData.doppelganger == 0) {
		g_activeClonesCount--;
		doppelActive[playerIndex] = false;
	}
}

void DTExplosionFXController(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto pool_10298 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_10298 || !pool_10298[8]) {
		return;
	}
	auto& eventData = *reinterpret_cast<EventData*>(pool_10298[8]);

    auto playerIndex = actorData.newPlayerIndex;
    auto& maxDT = actorData.maxMagicPoints;
    auto&sfxStarted = crimsonPlayer[playerIndex].dTESFX.started;
    auto& sfxLooped = crimsonPlayer[playerIndex].dTESFX.looped;
    auto& sfxFinished = crimsonPlayer[playerIndex].dTESFX.finished;
    auto& releaseVolumeMult = crimsonPlayer[playerIndex].dTESFX.releaseVolumeMult;
    auto& vfxStarted = crimsonPlayer[playerIndex].dTEVFX.started;
    auto& vfxFinished = crimsonPlayer[playerIndex].dTEVFX.finished;
    auto& gamepad = GetGamepad(actorData.newGamepad);
    auto& distance = crimsonPlayer[playerIndex].cameraPlayerDistanceClamped;
	static bool pausedSFX = false;

	// INTERRUPT ON DEATH
	if (actorData.dead && sfxStarted) {
		CrimsonSDL::StopDevilTriggerLoop(playerIndex);
		return;
	}

    // SET RELEASE VOLUME MULTIPLIER
    if (actorData.dtExplosionCharge > 3000) {
        releaseVolumeMult = actorData.dtExplosionCharge / 10000;
    }
    else if (actorData.dtExplosionCharge > 200 &&  actorData.dtExplosionCharge < 3000) {
        releaseVolumeMult = 0;
    }
    
    // SFX START
	if (actorData.dtExplosionCharge > 500 && !sfxStarted) {
		CrimsonSDL::PlayDTExplosionStart(playerIndex);

        sfxStarted = true;
	}

    // SFX LOOP
    if (!CrimsonSDL::DTEStartIsPlaying(playerIndex) && sfxStarted && !sfxLooped) {
		CrimsonSDL::PlayDTExplosionLoop(playerIndex);
        sfxLooped = true;
    }

    // SFX FINISH
	if (actorData.dtExplosionCharge >= maxDT) {
		CrimsonSDL::InterruptDTExplosionSFX(playerIndex);
		if (!sfxFinished) {
			CrimsonSDL::PlayDTExplosionFinish(playerIndex);
		}
        
		sfxFinished = true;
	}

	// We handle SFX Loop Pause in CrimsonOnTick::PauseSFXWhenPaused().

	uint8 vfxColorDante[4] = { 48, 0, 10, 255 };
	uint8 vfxColorVergil[4] = { 2, 16, 43, 255 };
	uint32 actualColor = (actorData.character == CHARACTER::DANTE) ? CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.VFX.dtExplosionColorDante) :
		CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.VFX.dtExplosionColorVergil);
	// VFX START
	if (actorData.dtExplosionCharge > 2500 && !vfxStarted && !vfxFinished) {
        crimsonPlayer[playerIndex].dTEVFX.time = 0;
		auto pPlayer = (void*)crimsonPlayer[playerIndex].playerPtr;
		
		if (activeCrimsonConfig.VFX.dtExplosionVFX) CrimsonDetours::CreateEffectDetour(pPlayer, 3, 61, 1, true, actualColor, 0.4f);

		vfxStarted = true;
	}

	// VFX FINISH
	if (actorData.dtExplosionCharge >= maxDT && !vfxFinished) {
		auto pPlayer = (void*)crimsonPlayer[playerIndex].playerPtr;
		if (activeCrimsonConfig.VFX.dtExplosionVFX) CrimsonDetours::CreateEffectDetour(pPlayer, 3, 41, 1, true, actualColor, 1.0f);

		vfxFinished = true;
	}
    
    // RELEASE
    if (!(gamepad.buttons[0] & GetBinding(BINDING::DEVIL_TRIGGER)) && sfxStarted && !actorData.dead) {
		CrimsonSDL::InterruptDTExplosionSFX(playerIndex);
		if (actorData.dtExplosionCharge > 0) {
			CrimsonSDL::PlayDTEExplosionRelease(playerIndex, releaseVolumeMult);
		}

        if (releaseVolumeMult > 0.4f) {
            CrimsonSDL::VibrateController(actorData.newPlayerIndex, 0, 0x5555 * releaseVolumeMult, 800);
        }
        
        if (releaseVolumeMult > 0.4f && actorData.dtExplosionCharge > 0) {
			auto pPlayer = (void*)crimsonPlayer[playerIndex].playerPtr;
			if (activeCrimsonConfig.VFX.dtExplosionVFX) CrimsonDetours::CreateEffectDetour(pPlayer, 3, 61, 1,true, actualColor, 1.0f);
        }

        sfxStarted = false;
        sfxLooped = false;
        sfxFinished = false;
        vfxStarted = false;
        vfxFinished = false;
    }
}

void StyleRankHudFadeoutController() {
	// This function exists so that the fadeout still occurs if you're D Rank, even with "Disable Style Rank Fadeout" enabled.

	 // IntroduceMainActorData
	auto pool_12857 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_12857 || !pool_12857[3]) {
		return;
	}


	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_12857[3]);


	if (activeCrimsonConfig.HudOptions.disableStyleRankHudFadeout) {
		if (mainActorData.styleData.rank <= 0) {
			CrimsonDetours::ToggleStyleRankHudNoFadeout(false);
		}
		else {
			CrimsonDetours::ToggleStyleRankHudNoFadeout(true);
		}
	}

}

#pragma endregion

#pragma region DanteSpecificFX

void RoyalBlockFX(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto& event = actorData.eventData[0].event;
	auto& motionDataIndex = actorData.motionData[0].index;
	auto& playerData = GetPlayerData(actorData);
	bool inRoyalBlock = (actorData.royalBlock == 3);
	bool inNormalBlock = (actorData.royalBlock == 0 || actorData.royalBlock == 4);
	bool inStaggeredGuardBreak = (actorData.royalBlock == 2 || (actorData.royalBlock == 6 && event == 44 && actorData.guard));
	bool inGuardBreak = ((event == 20 && motionDataIndex == 2) && !inNormalBlock);
	bool ensureIsMainPlayer = ((actorData.newCharacterIndex == playerData.activeCharacterIndex) && (actorData.newEntityIndex == ENTITY::MAIN));

	// Convert static variables to arrays
	static bool guardPlayed[PLAYER_COUNT] = { false };
	static bool royalBlockPlayed[PLAYER_COUNT] = { false };
	static bool normalBlockPlayed[PLAYER_COUNT] = { false };

	// GUARD SFX -- SCRAPPED
// 	if (actorData.guard) {
// 		if (!guardPlayed) {
// 			PlayGuard(playerIndex);
// 			guardPlayed = true;
// 		}
// 		// Reset the debounce timer when guard is active
// 		guardLastChangedTime = now;
// 	}
// 	else {
// 		auto durationSinceGuardChanged = std::chrono::duration_cast<std::chrono::milliseconds>(now - guardLastChangedTime).count();
// 		if (durationSinceGuardChanged > guardDebounceTimeMs) {
// 			if (guardPlayed) {
// 				guardPlayed = false;
// 			}
// 		}
// 	}

	if (ensureIsMainPlayer) {

		// ROYAL BLOCK SFX
		if (inRoyalBlock) {
			if (!royalBlockPlayed[playerIndex] && activeCrimsonConfig.VFX.royalBlockVFX) {
				//std::cout << "royal block played" << std::endl;
				CrimsonSDL::PlayRoyalBlock(playerIndex);
				uint32 actualColor = CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.VFX.royalBlockColor);
				CrimsonDetours::CreateEffectDetour(actorBaseAddr, 3, 61, 15, true, actualColor, 1.7f);
				royalBlockPlayed[playerIndex] = true;
			}
		}
		else {
			royalBlockPlayed[playerIndex] = false;
		}

		if (actorData.magicPoints >= 2000) {
			// NORMAL BLOCK SFX
			if (inNormalBlock) {
				if (!normalBlockPlayed[playerIndex]) {
					
					normalBlockPlayed[playerIndex] = true;
				}
			}
			else {
				normalBlockPlayed[playerIndex] = false;
			}

		}

		if (actorData.magicPoints >= 2000) {
			// GUARD BREAK
			// for DT-Infused Royalguard only
			if (actorData.royalBlock == 1) {
				if (!guardPlayed[playerIndex]) {
					CrimsonSDL::PlayNormalBlock(playerIndex);
					guardPlayed[playerIndex] = true;
				}
			}
			else {
				guardPlayed[playerIndex] = false;
			}


		}



	}
}

template <typename T> auto GetMeleeWeapon(T& actorData) {
	auto& characterData = GetCharacterData(actorData);

	return characterData.meleeWeapons[characterData.meleeWeaponIndex];
}

void DelayedComboFXController(byte8* actorBaseAddr) {
	using namespace ACTION_DANTE;

	if (!actorBaseAddr) {
		return;
	}

	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!CrimsonGameplay::IsActiveCharacterActor(actorData)) return;
	if (!activeCrimsonConfig.VFX.delayedComboVFX) return;
	if (actorData.character != CHARACTER::DANTE) return;
	auto& motionIndex = actorData.motionData[0].index;

	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	auto weapon = GetMeleeWeapon(actorData);
	auto& gamepad = GetGamepad(actorData.newGamepad);
	auto inAttack = (actorData.eventData[0].event == 17);
	auto inRebellionCombo1 = (actorData.action == REBELLION_COMBO_1_PART_1 && motionIndex == 3 && inAttack);
	auto inRebellionCombo2 = (actorData.action == REBELLION_COMBO_2_PART_2 && motionIndex == 6 && inAttack);
	auto inCerberusCombo2 = (actorData.action == CERBERUS_COMBO_1_PART_2 && motionIndex == 4 && inAttack);
	auto inAgniCombo1 = (actorData.action == AGNI_RUDRA_COMBO_1_PART_1 && motionIndex == 3 && inAttack);
	auto inAgniCombo2 = (actorData.action == AGNI_RUDRA_COMBO_2_PART_2 && motionIndex == 8 && inAttack);
	auto inBeoCombo1 = (actorData.action == BEOWULF_COMBO_1_PART_2 &&
		(motionIndex == 4 || motionIndex == 43 || motionIndex == 44) && inAttack);
	auto inBeoCombo2 = (actorData.action == BEOWULF_COMBO_2_PART_3 &&
		(motionIndex == 7 || motionIndex == 47 || motionIndex == 48) && inAttack);
	auto meleeWeapon = actorData.newWeapons[actorData.meleeWeaponIndex];
	auto& delayedComboFX = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].delayedComboFX :
		crimsonPlayer[playerIndex].delayedComboFXClone;
	auto& actionTimer = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer :
		crimsonPlayer[playerIndex].actionTimerClone;
	auto& motionTimer = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].motionTimer :
		crimsonPlayer[playerIndex].motionTimerClone;

	bool meleeDown = (gamepad.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) != 0;

	if (!actorData.newWeaponDataAddr[weapon]) {
		return;
	}
	static const wchar_t* delayedComboFXPath[6] = {
			CrimsonEfkPreload::delayedCombo_Rebellion_Path,
			CrimsonEfkPreload::delayedCombo_Cerberus_Path,
			CrimsonEfkPreload::delayedCombo_AgniRudra1_Path,
			CrimsonEfkPreload::delayedCombo_AgniRudra2_Path,
			CrimsonEfkPreload::delayedCombo_BeowulfArms_Path,
			CrimsonEfkPreload::delayedCombo_BeowulfLegs_Path,
	};

	static EffekseerRefHandle* delayedComboRefs[6] = {
		&CrimsonEfkPreload::delayedCombo_Rebellion_Handle,
		&CrimsonEfkPreload::delayedCombo_Cerberus_Handle,
		&CrimsonEfkPreload::delayedCombo_AgniRudra1_Handle,
		&CrimsonEfkPreload::delayedCombo_AgniRudra2_Handle,
		&CrimsonEfkPreload::delayedCombo_BeowulfArms_Handle,
		&CrimsonEfkPreload::delayedCombo_BeowulfLegs_Handle,
	};

	cDrawReverse playerDanteCDraw = actorData.newModelData[actorData.activeModelIndexMirror]; // activeModelIndex == which DT or Non-DT model
	Matrix44Ptr* playerBoneMatrix = reinterpret_cast<Matrix44Ptr*>(playerDanteCDraw.bonesMatrixesPtr);

	if (inRebellionCombo1) {
		delayedComboFX.duration = 0.485f;
		delayedComboFX.weaponThatStartedMove = WEAPON::REBELLION;
	}
	else if (inRebellionCombo2) {
		delayedComboFX.duration = 0.85f;
		delayedComboFX.weaponThatStartedMove = WEAPON::REBELLION;
	}
	else if (inCerberusCombo2) {
		delayedComboFX.duration = 0.55f;
		delayedComboFX.weaponThatStartedMove = WEAPON::CERBERUS;
	}
	else if (inAgniCombo1) {
		delayedComboFX.duration = 0.53f;
		delayedComboFX.weaponThatStartedMove = WEAPON::AGNI_RUDRA;
	}
	else if (inAgniCombo2) {
		delayedComboFX.duration = 0.70f;
		delayedComboFX.weaponThatStartedMove = WEAPON::AGNI_RUDRA;
	}
	else if (inBeoCombo1) {
		delayedComboFX.duration = 0.5f; // Beowulf's time can be very inconsistent due to charge time (the more you charge the less you
		// need to wait between delays)
		delayedComboFX.weaponThatStartedMove = WEAPON::BEOWULF_DANTE;
	}
	else if (inBeoCombo2 && motionIndex == 7) {
		delayedComboFX.duration = 1.1f;
		delayedComboFX.weaponThatStartedMove = WEAPON::BEOWULF_DANTE;
	}
	else if (inBeoCombo2 && (motionIndex == 47 || motionIndex == 48)) {
		delayedComboFX.duration = 0.60f;
		delayedComboFX.weaponThatStartedMove = WEAPON::BEOWULF_DANTE;
	}

	if ((inRebellionCombo1 || inRebellionCombo2 || inCerberusCombo2 || inAgniCombo1 || inAgniCombo2 || inBeoCombo1 || inBeoCombo2) &&
		delayedComboFX.playCount == 0 && weapon == delayedComboFX.weaponThatStartedMove) {
		bool playedEffect = false;

		// VFX
		// uint32 actualColor = CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.VFX.delayedComboColor);
		// CrimsonDetours::CreateEffectDetour(pPlayer, delayedComboFX.bank, delayedComboFX.id, 1, true, actualColor, 1.2f);
		auto& danteWeapon = *reinterpret_cast<WeaponData*>(actorData.newWeaponDataAddr[weapon]);
		cDrawReverse* danteWeaponCDraw = reinterpret_cast<cDrawReverse*>(danteWeapon.weaponCDraw);
		Matrix44Ptr* weaponBoneMatrix = reinterpret_cast<Matrix44Ptr*>(danteWeaponCDraw[0].bonesMatrixesPtr);


		if (weapon == WEAPON::REBELLION && actionTimer >= delayedComboFX.duration) {
			*delayedComboRefs[weapon] = CrimsonEfk::ReloadEffect(*delayedComboRefs[weapon], delayedComboFXPath[weapon], 1.0f);
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon], weaponBoneMatrix[0].matrix1, actorData);
			playedEffect = true;
		}
		else if (weapon == WEAPON::CERBERUS && actionTimer >= delayedComboFX.duration) {
			*delayedComboRefs[weapon] = CrimsonEfk::ReloadEffect(*delayedComboRefs[weapon], delayedComboFXPath[weapon], 1.0f);
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon], weaponBoneMatrix[0].matrix2, actorData);
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon], weaponBoneMatrix[0].matrix9, actorData);
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon], weaponBoneMatrix[0].matrix10, actorData);
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon], weaponBoneMatrix[0].matrix11, actorData);

			// INCLUDE 2 (additional for extra brightness), 9 (held rod), 10 (rod 2), 11 (rod 3)
			playedEffect = true;
		}
		else if (weapon == WEAPON::AGNI_RUDRA && actionTimer >= delayedComboFX.duration) {
			*delayedComboRefs[weapon] = CrimsonEfk::ReloadEffect(*delayedComboRefs[weapon], delayedComboFXPath[weapon], 1.0f);
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon], weaponBoneMatrix[0].matrix2, actorData);
			*delayedComboRefs[weapon + 1] = CrimsonEfk::ReloadEffect(*delayedComboRefs[weapon + 1], delayedComboFXPath[weapon + 1], 1.0f);
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon + 1], weaponBoneMatrix[0].matrix3, actorData);
			playedEffect = true;
		}
		else if (weapon == WEAPON::BEOWULF_DANTE && (inBeoCombo1 || inBeoCombo2) && motionTimer >= delayedComboFX.duration) {
			if (inBeoCombo2 && delayedComboFX.transitioningToHyperFist) {
				return;
			}
			*delayedComboRefs[weapon] = CrimsonEfk::ReloadEffect(*delayedComboRefs[weapon], delayedComboFXPath[weapon], 1.0f);
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon], playerBoneMatrix[0].matrix10, actorData); // right hand
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon], playerBoneMatrix[0].matrix14, actorData); // left hand
			*delayedComboRefs[weapon + 1] = CrimsonEfk::ReloadEffect(*delayedComboRefs[weapon + 1], delayedComboFXPath[weapon + 1], 1.0f);
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon + 1], playerBoneMatrix[0].matrix19, actorData); // right foot
			delayedComboFX.efkHandle = CrimsonEfk::PlayEffectAtMatrix(*delayedComboRefs[weapon + 1], playerBoneMatrix[0].matrix23, actorData); // left foot
			playedEffect = true;
		}

		if (playedEffect) {
			// SFX
			if (activeCrimsonConfig.SFX.delayedComboEffectType == DELAYEDCOMBOSFX::TYPE_A) {
				CrimsonSDL::PlayDelayedCombo2(actorData.newPlayerIndex);
			}
			else {
				CrimsonSDL::PlayDelayedCombo1(actorData.newPlayerIndex);
			}

			// VIBRATION
			CrimsonSDL::VibrateController(playerIndex, 0, 0x5555, 130);
			delayedComboFX.playCount++;
		}
	}
	else if (actionTimer < 0.485f) {
		delayedComboFX.playCount = 0;
		delayedComboFX.transitioningToHyperFist = false;
	}

	if (!(inRebellionCombo1 || inRebellionCombo2 || inCerberusCombo2 || inAgniCombo1 || inAgniCombo2 || inBeoCombo1 || inBeoCombo2)) {
		CrimsonEfk::StopEffect(delayedComboFX.efkHandle);
	}
}

void StyleSwitchFluxCrimson(byte8* actorBaseAddr, EffekseerHandle* styleSwitchHandles, EffekseerHandle* swooshHandles, 
	uint8 style, uint32_t color, uint32_t customSwooshColor) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

	uint8 handleId = 0;

	for (uint8 i = 0; i < 10; i++) {
		if (CrimsonEfk::IsPlaying(styleSwitchHandles[i])) {
			if (i == 9) {
				handleId = 0;
			}
			else {
				handleId++;
			}
		}
	}

	cDrawReverse playerDantecDraw = actorData.newModelData[actorData.activeModelIndexMirror]; // activeModelIndex == which DT or Non-DT model
	Matrix44Ptr* boneMatrix = reinterpret_cast<Matrix44Ptr*>(playerDantecDraw.bonesMatrixesPtr); 

    
	CrimsonEfkPreload::styleSwitchCrimson_Main_Handle[style] = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::styleSwitchCrimson_Main_Handle[style], CrimsonEfkPreload::styleSwitchCrimson_Main_Path[style], 40.0f);
	styleSwitchHandles[handleId] = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::styleSwitchCrimson_Main_Handle[style], boneMatrix->matrix3, &actorData);

	CrimsonEfkPreload::styleSwitchCrimson_Swoosh_Handle[style] = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::styleSwitchCrimson_Swoosh_Handle[style], CrimsonEfkPreload::styleSwitchCrimson_Swoosh_Path[style], 40.0f);
	swooshHandles[handleId] = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::styleSwitchCrimson_Swoosh_Handle[style], boneMatrix->matrix3, &actorData);
	CrimsonEfk::SetAllColor(styleSwitchHandles[handleId], color);
	if (activeCrimsonConfig.StyleSwitchFX.Flux.customSwooshColors) {
		CrimsonEfk::SetAllColor(swooshHandles[handleId], customSwooshColor);
	}
	else {
		CrimsonEfk::SetAllColor(swooshHandles[handleId], color);
	}
}

void StyleSwitchFluxNS(byte8* actorBaseAddr, EffekseerHandle* styleSwitchHandles, EffekseerHandle* swooshHandles, uint8 style, uint32_t color) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

	uint8 handleId = 0;

	for (uint8 i = 0; i < 10; i++) {
		if (CrimsonEfk::IsPlaying(styleSwitchHandles[i])) {
			if (i == 9) {
				handleId = 0;
			}
			else {
				handleId++;
			}
		}
	}

	cDrawReverse playerDantecDraw = actorData.newModelData[actorData.activeModelIndexMirror]; // activeModelIndex == which DT or Non-DT model
	Matrix44Ptr* boneMatrix = reinterpret_cast<Matrix44Ptr*>(playerDantecDraw.bonesMatrixesPtr);


	CrimsonEfkPreload::styleSwitchNS_Main_Handle[style] = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::styleSwitchNS_Main_Handle[style], CrimsonEfkPreload::styleSwitchNS_Main_Path[style], 40.0f);
	styleSwitchHandles[handleId] = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::styleSwitchNS_Main_Handle[style], boneMatrix->matrix3, &actorData);

	CrimsonEfkPreload::styleSwitchNS_Swoosh_Handle[style] = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::styleSwitchNS_Swoosh_Handle[style], CrimsonEfkPreload::styleSwitchNS_Swoosh_Path[style], 40.0f);
	swooshHandles[handleId] = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::styleSwitchNS_Swoosh_Handle[style], boneMatrix->matrix3, &actorData);
	CrimsonEfk::SetAllColor(styleSwitchHandles[handleId], color);
}

void StyleSwitchFlux(byte8* actorBaseAddr) {
	// Deprecated, goodbye buggy DevilFlux, we had good times. - Mia
    if (!actorBaseAddr) {   
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;
    auto* fluxtime = &crimsonPlayer[playerIndex].fluxtime;
    auto* style = &actorData.style;
	auto* canStart = &crimsonPlayer[playerIndex].fluxCanStart;
	auto* canEnd = &crimsonPlayer[playerIndex].fluxCanEnd;
    auto& gamepad = GetGamepad(actorData.newGamepad);
    
    if (*fluxtime > 0) {
		
		

		float delayTime1 = 0.006f;
		float delayTime2 = 0.05f;
		//auto speedValue = (IsTurbo()) ? activeConfig.Speed.turbo : activeConfig.Speed.mainSpeed;
        if (*canStart) {
			styleVFXCount++;
			styleChanged[*style] = true;
            DevilFluxVFX_1F94D0(actorData, DEVIL_FLUX::START);
            *canStart = false;
            *canEnd = true;
        }
		

		if (*fluxtime < 0.08f && *canEnd) {
			styleVFXCount--;
			DevilFluxVFX_1F94D0(actorData, 4);
			styleChanged[*style] = false;
			*canEnd = false;
            *fluxtime = 0;
            
		}

	}

    if (*fluxtime <= 0 && !*canStart) {
		for (int i = 0; i < 6; i++) {
			if (*fluxtime <= 0 && styleChanged[i] == true) {
				DevilFluxVFX_1F94D0(actorData, 4);
                // This guarantess FluxEffects color will be gone by the time the effect ends
				styleChanged[i] = false;
			}
		}

        *canStart = true;
    }


    // This guarantees FluxEffect won't 'leak' if it plays in conjunction with DT In/Out
    // but it can also fuck up with the "Sphere Out" vfx when exiting DT,
    // if the condition is fluxtime > 0, DTout plays normally, but 2P's flux will play on 1P
    // if the condition is fluxtime < 0.05f, DTOut doesn't play at all, but each player will have its flux play correctly.
    // fluxtime > 0.095f seems to be the most effective solution, both things work normally.

	// UPDATE: New checks to ensure leaks or fluxes playing on other players occur as least as possible.
	if (activeConfig.Actor.playerCount == 1){
		if (*fluxtime > 0) {

			if (actorData.devil == 0 && !(gamepad.buttons[2] & GetBinding(BINDING::DEVIL_TRIGGER))) {
				DevilFluxVFX_1F94D0(actorData, DEVIL_FLUX::GLOW_OFF);
			}

		}
	}
	else {
		if (actorData.character == CHARACTER::VERGIL && activeCrimsonGameplay.Cheats.Vergil.quicksilverStyle) {
			if (*fluxtime < 0.05f) {

				if (actorData.devil == 0 && !(gamepad.buttons[2] & GetBinding(BINDING::DEVIL_TRIGGER))) {
					DevilFluxVFX_1F94D0(actorData, DEVIL_FLUX::GLOW_OFF);
				}

			}
		}
		else {
			if (*fluxtime > 0.092f) {


				if (actorData.devil == 0 && !(gamepad.buttons[2] & GetBinding(BINDING::DEVIL_TRIGGER))) {
					DevilFluxVFX_1F94D0(actorData, DEVIL_FLUX::GLOW_OFF);
				}

			}
		}
	}
	

}

// Display style id -> legacy text colour index: {SWORD, GUN, TRICK, ROYAL, QUICK, DOPPEL}.
static constexpr int kStyleTextColorIndex[6] = { 1, 2, 0, 3, 4, 5 };
// Old 1080p overlay pixels per tanHalf unit (400 * 2 / 1080).
static constexpr float kTextSidePixelsToWorld = 0.7407f;
// World units per effect unit at 1:1 screen scale, old 250px footprint over a 5.69 unit wide target.
static constexpr float kTextUnitsToWorld = 39.06f;
// The text is fully faded out by frame 21, the rest of the effect is just an idle scale node.
static constexpr float kStyleTextVisibleFrames = 21.0f;
// Pushes every text in front of Dante, otherwise they sit behind his model.
static constexpr float kStyleTextTowardCamera = 75.0f;
static constexpr float kRotationToRadians = 6.2831853f / 65536.0f;

static bool GetStyleTextEye(int playerIndex, float eye[3], float* tanHalf) {
    auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
    if (!pool || !pool[147]) {
        return false;
    }
    auto& cameraData = *reinterpret_cast<CameraData*>(pool[147]);
    eye[0] = cameraData.data[0].x;
    eye[1] = cameraData.data[0].y;
    eye[2] = cameraData.data[0].z;
    CrimsonSplitscreen::CameraEye(playerIndex, eye);
    if (tanHalf) {
        *tanHalf = tanf(cameraData.fov * 0.5f);
    }
    return true;
}

static void UpdateStyleTextMatrix(PlayerActorData& actorData, StyleSwitchTextEntry& entry, const float* eye) {
    auto& draw = actorData.newModelData[actorData.activeModelIndexMirror];
    auto* bones = reinterpret_cast<Matrix44Ptr*>(draw.bonesMatrixesPtr);

    const float root[3] = {
        bones ? bones->matrix1[12] : actorData.position.x,
        bones ? bones->matrix1[13] : actorData.position.y,
        bones ? bones->matrix1[14] : actorData.position.z,
    };

    float right[3] = { 1.0f, 0.0f, 0.0f };
    float toCam[3] = { 0.0f, 0.0f, 0.0f };
    if (eye) {
        float fwd[3] = { root[0] - eye[0], 0.0f, root[2] - eye[2] };
        const float fwdLen = sqrtf(fwd[0] * fwd[0] + fwd[2] * fwd[2]);
        if (fwdLen >= 0.0001f) {
            fwd[0] /= fwdLen;
            fwd[2] /= fwdLen;
            right[0] = -fwd[2];
            right[2] = fwd[0];
            toCam[0] = -fwd[0];
            toCam[1] = 0.0f;
            toCam[2] = -fwd[2];
        }
    }
    const float probe[3] = {
        root[0] + right[0] * 10.0f,
        root[1],
        root[2] + right[2] * 10.0f,
    };
    const auto rootScreen = debug_draw_world_to_screen_for_player(root, 1.0f, actorData.newPlayerIndex);
    const auto probeScreen = debug_draw_world_to_screen_for_player(probe, 1.0f, actorData.newPlayerIndex);
    if (probeScreen.x < rootScreen.x) {
        right[0] = -right[0];
        right[2] = -right[2];
    }
    if (activeCrimsonConfig.StyleSwitchFX.Text.followCharacterRotation) {
        const float yaw = actorData.rotation * kRotationToRadians;
        right[0] = -cosf(yaw);
        right[1] = 0.0f;
        right[2] = sinf(yaw);
    }

    const float pos[3] = {
        root[0] + right[0] * entry.side + toCam[0] * kStyleTextTowardCamera,
        root[1] + entry.height,
        root[2] + right[2] * entry.side + toCam[2] * kStyleTextTowardCamera,
    };
    const float scale = entry.scale;

    for (int i = 0; i < 16; i++) {
        entry.matrix[i] = 0.0f;
    }
    entry.matrix[0] = scale;
    entry.matrix[5] = scale;
    entry.matrix[10] = scale;
    entry.matrix[12] = pos[0];
    entry.matrix[13] = pos[1];
    entry.matrix[14] = pos[2];
    entry.matrix[15] = 1.0f;
}

static void StopStyleTextEntry(StyleSwitchTextEntry& entry) {
    if (entry.handle >= 0) {
        CrimsonEfk::StopEffect(entry.handle);
        entry.handle = -1;
    }
}

// Returns true while the entry is still live and should be updated.
static bool PruneStyleTextEntry(StyleSwitchTextEntry& entry) {
    if (entry.handle < 0) {
        return false;
    }
    if (!CrimsonEfk::IsPlaying(entry.handle)) {
        entry.handle = -1;
        return false;
    }
    if (CrimsonEfk::GetEffectFrame(entry.handle) >= kStyleTextVisibleFrames) {
        StopStyleTextEntry(entry);
        return false;
    }
    return true;
}

void UpdateStyleSwitchText(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;
    if (actorData.newEntityIndex != ENTITY::MAIN || playerIndex >= PLAYER_COUNT) {
        return;
    }

    float eye[3];
    const float* eyePtr = GetStyleTextEye(playerIndex, eye, nullptr) ? eye : nullptr;
    for (auto& entry : crimsonPlayer[playerIndex].styleSwitchText.entries) {
        if (PruneStyleTextEntry(entry)) {
            UpdateStyleTextMatrix(actorData, entry, eyePtr);
        }
    }
}

void StopStyleSwitchText() {
    for (int playerIndex = 0; playerIndex < PLAYER_COUNT; playerIndex++) {
        for (auto& entry : crimsonPlayer[playerIndex].styleSwitchText.entries) {
            StopStyleTextEntry(entry);
        }
    }
}

// Spawned on every switch, follows Dante's root bone, laid out relative to the camera so Sword is always on screen right etc.
void SetStyleSwitchDrawTextTime(int style, byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;
    if (actorData.character != CHARACTER::DANTE || actorData.newEntityIndex != ENTITY::MAIN ||
        style < 0 || style >= STYLE_DISPLAY::MAX || playerIndex >= PLAYER_COUNT) {
        return;
    }

    auto& entries = crimsonPlayer[playerIndex].styleSwitchText.entries;
    for (auto& entry : entries) {
        PruneStyleTextEntry(entry);
    }

    if (activeCrimsonConfig.StyleSwitchFX.Text.interruptPreviousText) {
        for (auto& entry : entries) {
            StopStyleTextEntry(entry);
        }
    }

    auto refHandle = CrimsonEfkPreload::styleSwitchText_Handle[style];
    if (refHandle == static_cast<EffekseerRefHandle>(-1)) {
        return;
    }

    float eye[3];
    float tanHalf = 0.0f;
    if (!GetStyleTextEye(playerIndex, eye, &tanHalf)) {
        return;
    }

    const float size = activeCrimsonConfig.StyleSwitchFX.Text.size * 1.2f;

    // Royal/Quick sit just above the feet, any lower and the floor's depth eats them.
    static constexpr float kRoyalTextHeight = 80.0f;
    static constexpr float kQuickTextHeight = 55.0f;

    float anchorY = 130.0f;
    float sidePixels = 0.0f;
    if (style == STYLE::TRICKSTER) {
        anchorY = 200.0f;
    }
    else if (style == STYLE::ROYALGUARD) {
        anchorY = kRoyalTextHeight;
    }
    else if (style == STYLE::QUICKSILVER) {
        anchorY = kQuickTextHeight;
    }
    else if (style == STYLE::SWORDMASTER) {
        sidePixels = 200.0f;
    }
    else if (style == STYLE::GUNSLINGER) {
        sidePixels = -200.0f;
    }
    else if (style == STYLE::DOPPELGANGER) {
        sidePixels = -250.0f;
    }
    else if (style == STYLE_DISPLAY::DANTE_DARKSLAYER) {
        sidePixels = 250.0f;
    }

    StyleSwitchTextEntry* entry = nullptr;
    for (auto& candidate : entries) {
        if (candidate.handle < 0) {
            entry = &candidate;
            break;
        }
    }
    if (!entry) {
        entry = &entries[0];
        float oldestFrame = CrimsonEfk::GetEffectFrame(entry->handle);
        for (auto& candidate : entries) {
            const float frame = CrimsonEfk::GetEffectFrame(candidate.handle);
            if (frame > oldestFrame) {
                oldestFrame = frame;
                entry = &candidate;
            }
        }
        StopStyleTextEntry(*entry);
    }

    auto& draw = actorData.newModelData[actorData.activeModelIndexMirror];
    auto* bones = reinterpret_cast<Matrix44Ptr*>(draw.bonesMatrixesPtr);
    const float rootY = bones ? bones->matrix1[13] : actorData.position.y;

    entry->style = style;
    entry->side = sidePixels * size * tanHalf * kTextSidePixelsToWorld;
    entry->height = actorData.position.y + anchorY - rootY;
    entry->scale = kTextUnitsToWorld * tanHalf * size;
    UpdateStyleTextMatrix(actorData, *entry, eye);

    auto h = CrimsonEfk::PlayEffectWithBaseMatrix(refHandle, entry->matrix, &actorData);
    if (h < 0) {
        return;
    }

    uint8 r = 255;
    uint8 g = 255;
    uint8 b = 255;
    if (style < 6) {
        const auto& styleColor = activeCrimsonConfig.StyleSwitchFX.Text.color[kStyleTextColorIndex[style]];
        r = styleColor[0];
        g = styleColor[1];
        b = styleColor[2];
    }
    uint32 alpha = static_cast<uint32>(std::clamp(activeCrimsonConfig.StyleSwitchFX.Text.maxAlpha, 0.0f, 1.0f) * 255.0f);
    uint32 color = (alpha << 24) | (static_cast<uint32>(b) << 16) | (static_cast<uint32>(g) << 8) | r;
    CrimsonEfk::SetAllColor(h, color);
    entry->handle = h;
}

static constexpr uint32 kModelEffectModeIdle = 7;
static constexpr uint32 kNeutralDrawColor    = 0x80808080;

struct StyleSwitchOverlayState {
	bool active = false;
	std::chrono::steady_clock::time_point start = {};
	uint32 rgba = 0;
};

static StyleSwitchOverlayState g_styleSwitchOverlay[PLAYER_COUNT][CHARACTER_COUNT];

static StyleSwitchOverlayState* GetStyleSwitchOverlayState(const PlayerActorData& actorData) {
	if (actorData.newEntityIndex != ENTITY::MAIN || actorData.newPlayerIndex >= PLAYER_COUNT ||
		actorData.newCharacterIndex >= CHARACTER_COUNT) {
		return nullptr;
	}
	return &g_styleSwitchOverlay[actorData.newPlayerIndex][actorData.newCharacterIndex];
}

static float OverlayPhaseSeconds(float seconds) {
	return (std::max)(seconds, 0.01f);
}

static float OverlayElapsedSeconds(const StyleSwitchOverlayState& state) {
	return std::chrono::duration<float>(std::chrono::steady_clock::now() - state.start).count();
}

bool HasActiveStyleSwitchOverlay(const PlayerActorData& actorData) {
	if (actorData.modelEffectMode != kModelEffectModeIdle || !activeCrimsonConfig.StyleSwitchFX.Overlay.enable) {
		return false;
	}
	const auto* state = GetStyleSwitchOverlayState(actorData);
	const auto& tint = activeCrimsonConfig.StyleSwitchFX.Overlay;
	return state && state->active &&
		OverlayElapsedSeconds(*state) < OverlayPhaseSeconds(tint.attackSeconds) + OverlayPhaseSeconds(tint.releaseSeconds);
}

// The overlay multiplies the model colour: style colour channels 0..1 scale the neutral colour by 0.4..1.6.
static uint32 BuildStyleSwitchOverlayColor(const uint8 (&color)[4]) {
	uint32 result = kNeutralDrawColor & 0xFF000000;
	for (uint32 channel = 0; channel < 3; channel++) {
		float baseChannel = static_cast<float>((kNeutralDrawColor >> (8 * channel)) & 0xFF);
		float scale       = 0.4f + 1.6f * (color[channel] / 255.0f);
		uint32 value      = static_cast<uint32>(std::clamp(baseChannel * scale, 0.0f, 255.0f));
		result |= value << (8 * channel);
	}
	return result;
}

// Shared start for the model tint overlays, takes the packed colour to fade.
static void StartActorTintOverlay(PlayerActorData& actorData, uint32 rgba, bool allowVergil) {
	const auto& tint = activeCrimsonConfig.StyleSwitchFX.Overlay;
	bool characterAllowed = (actorData.character == CHARACTER::DANTE) || (allowVergil && actorData.character == CHARACTER::VERGIL);
	auto* state = GetStyleSwitchOverlayState(actorData);
	if (!tint.enable || !activeConfig.Actor.enable || !characterAllowed || !state) {
		return;
	}
	// A vanilla model effect (cutscene colour, clone overlay) owns the blocks, leave it alone.
	if (actorData.modelEffectMode != kModelEffectModeIdle) {
		return;
	}
	state->rgba   = rgba;
	state->start  = std::chrono::steady_clock::now();
	state->active = true;
}

void StartStyleSwitchOverlay(PlayerActorData& actorData, int styleColorIndex) {
	if (styleColorIndex < 0 || styleColorIndex >= STYLE_DISPLAY::MAX) {
		return;
	}
	StartActorTintOverlay(actorData, BuildStyleSwitchOverlayColor(activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[styleColorIndex]), false);
}

void StartLoadoutSwitchOverlay(PlayerActorData& actorData) {
	const uint8 white[4] = {255, 255, 255, 255};
	StartActorTintOverlay(actorData, BuildStyleSwitchOverlayColor(white), true);
}

// Fades in real time, the engine's own overlay fade is a fixed 30 ticks.
void UpdateStyleSwitchOverlay(PlayerActorData& actorData) {
	auto* state = GetStyleSwitchOverlayState(actorData);
	if (!state || !state->active) {
		return;
	}

	const auto& tint     = activeCrimsonConfig.StyleSwitchFX.Overlay;
	const float attack   = OverlayPhaseSeconds(tint.attackSeconds);
	const float release  = OverlayPhaseSeconds(tint.releaseSeconds);
	const float seconds  = OverlayElapsedSeconds(*state);
	const bool finished  = seconds >= attack + release;
	const bool takenOver = actorData.modelEffectMode != kModelEffectModeIdle;
	if (finished || takenOver) {
		CrimsonCDraw::ClearActorOverlay(actorData, state->rgba);
		state->active = false;
		return;
	}

	float blend = 0.0f;
	if (seconds < attack) {
		blend = seconds / attack;
	} else {
		float remaining = 1.0f - (seconds - attack) / release;
		blend           = remaining * remaining;
	}
	CrimsonCDraw::SetActorOverlay(actorData, state->rgba, blend * std::clamp(tint.intensity, 0.0f, 1.0f));
}

#pragma endregion

namespace {

// The pub creates its effect objects on its own first tick, after PlayVFX2 returns.
constexpr uintptr_t CEFC_PUB_EFFECTS      = 0xA8; // up to 3 effect object pointers, 0 when empty
constexpr int       CEFC_PUB_EFFECT_COUNT = 3;
constexpr uintptr_t EFFECT_LIFE_STATE     = 0x1C; // 1 or 2 while alive
constexpr uintptr_t EFFECT_STATE          = 0x08; // 0 until the first update sets it up, 1 while running
constexpr uintptr_t EFFECT_GROUP          = 0x68; // 3 = CValue, a container that starts children on a delay
constexpr uintptr_t EFFECT_SPEED          = 0x14; // frames advanced per update
constexpr uintptr_t CVALUE_CHILDREN       = 0xF8; // 8 child effect pointers
constexpr int       CVALUE_CHILD_COUNT    = 8;

bool IsEffectAlive(uintptr_t effect) {
	uint32 lifeState = *reinterpret_cast<uint32*>(effect + EFFECT_LIFE_STATE);
	return lifeState == 1 || lifeState == 2;
}

// Update (vtable slot 1) on the effect and its live children
void StepEffectTree(uintptr_t effect) {
	auto update = *reinterpret_cast<void(**)(uintptr_t)>(*reinterpret_cast<uintptr_t*>(effect) + 8);
	update(effect);
	if (*reinterpret_cast<int32*>(effect + EFFECT_GROUP) != 3) {
		return;
	}
	for (int i = 0; i < CVALUE_CHILD_COUNT; i++) {
		uintptr_t child = *reinterpret_cast<uintptr_t*>(effect + CVALUE_CHILDREN + i * sizeof(uintptr_t));
		if (child && IsEffectAlive(child)) {
			StepEffectTree(child);
		}
	}
}

// Steps the whole tree so children spawn as they would over those frames
void AdvanceEffect(uintptr_t effect, float frames) {
	float advanced = 0.0f;
	for (int i = 0; i < 256 && advanced < frames && IsEffectAlive(effect); i++) {
		float speed = *reinterpret_cast<float*>(effect + EFFECT_SPEED);
		if (speed <= 0.0f) {
			break;
		}
		StepEffectTree(effect);
		advanced += speed;
	}
}

} // namespace

static float s_identityMatrix[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f,
};

float* IdentityMatrix() {
    return s_identityMatrix;
}

void MultiplyMatrix(float* out, const float* a, const float* b) {
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            out[row * 4 + col] = a[row * 4 + 0] * b[0 * 4 + col] + a[row * 4 + 1] * b[1 * 4 + col] +
                a[row * 4 + 2] * b[2 * 4 + col] + a[row * 4 + 3] * b[3 * 4 + col];
        }
    }
}

bool InvertMatrix(float* out, const float* m) {
    float inv[16];

    inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] +
        m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
    inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] -
        m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
    inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] +
        m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
    inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] -
        m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] -
        m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
    inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] +
        m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
    inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] -
        m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
    inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] +
        m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
    inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] +
        m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
    inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] -
        m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
    inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] +
        m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
    inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] -
        m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
    inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] -
        m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
    inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] +
        m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
    inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] -
        m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
    inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] +
        m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];

    float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
    if (fabsf(det) < 1e-8f) {
        return false;
    }
    det = 1.0f / det;
    for (int i = 0; i < 16; i++) {
        out[i] = inv[i] * det;
    }
    return true;
}

void StopEfkEffect(EffekseerHandle& handle) {
    if (handle) {
        CrimsonEfk::StopEffect(handle);
        handle = 0;
    }
}

void PlayVanillaEffect(uint32 id, float* matrix, PlayerActorData& actorData) {
    if (matrix) {
        CrimsonReversedCalls::PlayVFX2_sub_14008BF30(id, (uintptr_t)matrix, (uintptr_t)&actorData);
    }
}

// Same guard as PlayVanillaEffect, but the pub pointer has to be kept.
uintptr_t PlayVanillaEffectPub(uint32 id, float* matrix, PlayerActorData& actorData) {
    if (!matrix) {
        return 0;
    }
    return CrimsonReversedCalls::PlayVFX2_sub_14008BF30(id, (uintptr_t)matrix, (uintptr_t)&actorData);
}

bool AdvanceVanillaEffectPub(uintptr_t pub, float frames) {
    bool advanced = false;
    for (int i = 0; i < CEFC_PUB_EFFECT_COUNT; i++) {
        uintptr_t effect = *reinterpret_cast<uintptr_t*>(pub + CEFC_PUB_EFFECTS + i * sizeof(uintptr_t));
        if (!effect || !IsEffectAlive(effect)) {
            continue;
        }
        if (*reinterpret_cast<int32*>(effect + EFFECT_GROUP) == 3 && *reinterpret_cast<uint8*>(effect + EFFECT_STATE) == 1) {
            AdvanceEffect(effect, frames);
            advanced = true;
        }
    }
    return advanced;
}

void* GetActorEffectMatrix(PlayerActorData& actorData) {
    auto& draw      = actorData.newModelData[actorData.activeModelIndexMirror];
    auto boneMatrix = reinterpret_cast<Matrix44Ptr*>(draw.bonesMatrixesPtr);
    return boneMatrix ? boneMatrix->matrix3 : nullptr;
}

float* GetModelPhysicsMatrix(PlayerActorData& actorData) {
    const bool newPool = activeConfig.Actor.enable;
    auto index         = CrimsonReversedCalls::CPlGetActiveModelIndex_sub_1401FAA50((uintptr_t)&actorData);
    auto* pool         = newPool ? &actorData.newModelPhysicsMetadataPool[0][0]
                                 : &actorData.modelPhysicsMetadataPool[0][0];
    if (index >= (newPool ? 7u * 24u : 4u * 24u)) {
        return nullptr;
    }
    auto metadata = pool[index];
    return metadata && metadata->physicsData ? reinterpret_cast<float*>(metadata->physicsData) : nullptr;
}

void UpdateYawEffectMatrix(PlayerActorData& actorData);

float* StartYawEffectMatrix(PlayerActorData& actorData) {
    actorData.effectMatrixIndex = (actorData.effectMatrixIndex - 1) & 1;
    auto matrix                 = actorData.effectMatrices[actorData.effectMatrixIndex];
    auto source                 = GetModelPhysicsMatrix(actorData);
    if (source) {
        std::memcpy(matrix, source, sizeof(float) * 16);
    } else {
        Log("Darkslayer: Rave model matrix is unavailable, using the actor position.");
        actorData.effectAnchor[0] = actorData.position.x;
        actorData.effectAnchor[1] = actorData.position.y;
        actorData.effectAnchor[2] = actorData.position.z;
        UpdateYawEffectMatrix(actorData);
        return matrix;
    }
    actorData.effectAnchor[0] = matrix[12];
    actorData.effectAnchor[1] = matrix[13];
    actorData.effectAnchor[2] = matrix[14];
    return matrix;
}

void UpdateYawEffectMatrix(PlayerActorData& actorData) {
    auto matrix = actorData.effectMatrices[actorData.effectMatrixIndex];
    std::memcpy(matrix, s_identityMatrix, sizeof(float) * 16);
    CrimsonReversedCalls::MatrixRotateY_sub_140030FC0(
        matrix, matrix, (float)(int16)actorData.rotation * (1.0f / 65536.0f) * 6.283185f);
    matrix[12] = actorData.effectAnchor[0];
    matrix[13] = actorData.effectAnchor[1];
    matrix[14] = actorData.effectAnchor[2];
}

namespace {

constexpr int FLUX_SLOT_COUNT = PLAYER_COUNT * CHARACTER_COUNT;
constexpr int FLUX_MAX_MATCHES = 16;
constexpr int FLUX_GROUP = 3;
constexpr uint16 FLUX_INDEX = 0x3C;
constexpr uintptr_t CVALUE_VTABLE_RVA = 0x508680;
constexpr uintptr_t CGENERATOR_VTABLE_RVA = 0x5073F8;
constexpr uint32 FLUX_DIRECT_EFFECT_A = 0x609;
constexpr uint32 FLUX_DIRECT_EFFECT_B = 0x60A;
constexpr uint32 FLUX_EMITTED_EFFECT = 0x14F;
constexpr uintptr_t WORK_LAYER_HEAD_OFFSET = 0xB * sizeof(uintptr_t);
constexpr uintptr_t WORK_NEXT_OFFSET = 0x30;

struct DoppelgangerFluxSlot {
    alignas(16) float anchor[16];
    uint32 color = 0;
    bool desired = false;
    bool hadEffect = false;
    bool loggedFailure = false;
};

DoppelgangerFluxSlot s_fluxSlots[FLUX_SLOT_COUNT];

bool IsFluxCloneVisible(const PlayerActorDataBase& clone) {
    return clone.visibility != 0 && !clone.dead;
}

} // namespace

// Sustained electric layer on the Doppelganger clone, coloured by cloneRate.
void UpdateDoppelgangerFlux() {
    for (auto& slot : s_fluxSlots) {
        slot.desired = false;
    }

    if (g_scene == SCENE::GAME && !InCutscene()) {
        if (activeConfig.Actor.enable) {
            ForEachSpawnedPlayerActor([&](PlayerActorData& owner, NewActorData&, uint8 playerIndex, uint8 characterIndex, uint8 entityIndex) {
                if (entityIndex != ENTITY::MAIN || playerIndex >= PLAYER_COUNT || characterIndex >= CHARACTER_COUNT) return;
                if (!owner.cloneActorBaseAddr) return;

                bool active = false;
                if (owner.character == CHARACTER::DANTE) {
                    active = activeCrimsonConfig.VisualStyle.doppelgangerFlux &&
                        (owner.doppelganger || owner.cloneStatus == CLONE_STATUS::ACTIVE);
                } else if (owner.character == CHARACTER::VERGIL) {
                    active = activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger && owner.doppelganger;
                }
                if (!active || owner.cloneRate > 2) return;

                auto& clone = *reinterpret_cast<PlayerActorData*>(owner.cloneActorBaseAddr);
                if (!IsFluxCloneVisible(clone)) return;
                if (clone.newPlayerIndex >= PLAYER_COUNT || clone.newCharacterIndex >= CHARACTER_COUNT || clone.newEntityIndex >= ENTITY_COUNT) return;
                auto& cloneNewActorData = GetNewActorData(clone.newPlayerIndex, clone.newCharacterIndex, clone.newEntityIndex);
                if (cloneNewActorData.baseAddr != reinterpret_cast<byte8*>(&clone) || cloneNewActorData.visibility == Visibility_Hide) return;

                auto* metadata = CREATE_EFFECT_BONE_LOOKUP::GetBoneMetadataFromNewPool(clone,
                    CREATE_EFFECT_BONE_LOOKUP::GetCreateEffectBoneSlot(clone, 1));
                auto* physics = CREATE_EFFECT_BONE_LOOKUP::GetBonePhysicsData(metadata);
                if (!physics) return;

                auto& slot = s_fluxSlots[playerIndex * CHARACTER_COUNT + characterIndex];
                std::memcpy(slot.anchor, physics, sizeof(float) * 16);
                slot.color = CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.VFX.doppelgangerFluxColors[owner.cloneRate]);
                slot.desired = (slot.color >> 24) != 0;
            });
        } else {
            auto* owner = GetVanillaPlayerActor();
            if (owner && owner->character == CHARACTER::DANTE && activeCrimsonConfig.VisualStyle.doppelgangerFlux &&
                (owner->doppelganger || owner->cloneStatus == CLONE_STATUS::ACTIVE) &&
                owner->cloneRate <= 2 && owner->cloneActorBaseAddr) {
                auto& clone = *reinterpret_cast<PlayerActorDataBase*>(owner->cloneActorBaseAddr);
                if (IsFluxCloneVisible(clone)) {
                    uint32 boneSlot = CrimsonReversedCalls::CPlGetActiveModelIndex_sub_1401FAA50(reinterpret_cast<uintptr_t>(&clone)) + 1;
                    auto* metadata = CREATE_EFFECT_BONE_LOOKUP::GetBoneMetadataFromBasePool(clone, boneSlot);
                    auto* physics = CREATE_EFFECT_BONE_LOOKUP::GetBonePhysicsData(metadata);
                    if (physics) {
                        auto& slot = s_fluxSlots[0];
                        std::memcpy(slot.anchor, physics, sizeof(float) * 16);
                        slot.color = CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.VFX.doppelgangerFluxColors[owner->cloneRate]);
                        slot.desired = (slot.color >> 24) != 0;
                    }
                }
            }
        }
    }

    bool anyDesired = false;
    bool anyPrior = false;
    for (auto& slot : s_fluxSlots) {
        anyDesired |= slot.desired;
        anyPrior |= slot.hadEffect;
        if (!slot.desired) {
            slot.loggedFailure = false;
        }
    }
    if (!anyDesired && !anyPrior) return;

    uintptr_t matches[FLUX_SLOT_COUNT][FLUX_MAX_MATCHES] = {};
    uint8 matchCounts[FLUX_SLOT_COUNT] = {};

    auto* manager = CrimsonReversedCalls::sCWorkManager();
    if (!manager) return;
    const uintptr_t cValueVtable = reinterpret_cast<uintptr_t>(appBaseAddr + CVALUE_VTABLE_RVA);
    uintptr_t object = *reinterpret_cast<uintptr_t*>(manager + WORK_LAYER_HEAD_OFFSET);
    int visited = 0;
    while (object && visited++ < 4096) {
        uintptr_t next = *reinterpret_cast<uintptr_t*>(object + WORK_NEXT_OFFSET);
        if (*reinterpret_cast<uintptr_t*>(object) == cValueVtable) {
            auto& value = *reinterpret_cast<CValue_t*>(object);
            if ((value.lifeState == 1 || value.lifeState == 2) && value.group == FLUX_GROUP && value.index == FLUX_INDEX) {
                for (int slotIndex = 0; slotIndex < FLUX_SLOT_COUNT; ++slotIndex) {
                    if (value.parentMatrix != static_cast<void*>(&s_fluxSlots[slotIndex].anchor[0])) continue;
                    if (matchCounts[slotIndex] < FLUX_MAX_MATCHES) {
                        matches[slotIndex][matchCounts[slotIndex]++] = object;
                    }
                    break;
                }
            }
        }
        object = next;
    }

    for (int slotIndex = 0; slotIndex < FLUX_SLOT_COUNT; ++slotIndex) {
        auto& slot = s_fluxSlots[slotIndex];
        int keep = -1;
        if (slot.desired) {
            for (int i = 0; i < matchCounts[slotIndex]; ++i) {
                auto& value = *reinterpret_cast<CValue_t*>(matches[slotIndex][i]);
                if (value.colorMode == 2 && value.color == slot.color) {
                    keep = i;
                    break;
                }
            }
        }
        for (int i = 0; i < matchCounts[slotIndex]; ++i) {
            if (i == keep) continue;
            CrimsonReversedCalls::Destroy_sub_1403261E0(reinterpret_cast<void*>(matches[slotIndex][i]));
        }
        if (!slot.desired) {
            slot.hadEffect = false;
            continue;
        }
        if (keep >= 0) {
            slot.hadEffect = true;
            slot.loggedFailure = false;
            continue;
        }
        uintptr_t effectAddr = CrimsonReversedCalls::PlayVFX_sub_1402E7CA0(FLUX_GROUP, FLUX_INDEX, 0, 8);
        if (!effectAddr) {
            slot.hadEffect = false;
            if (!slot.loggedFailure) {
                slot.loggedFailure = true;
                Log("Doppelganger flux effect allocation failed (slot %u)", (uint32)slotIndex);
            }
            continue;
        }
        auto& effect = *reinterpret_cast<CValue_t*>(effectAddr);
        effect.parentMatrix = static_cast<void*>(&slot.anchor[0]);
        effect.ownerFlag = 1;
        effect.attachFlag = 1;
        effect.colorMode = 2;
        effect.color = slot.color;
        slot.hadEffect = true;
        slot.loggedFailure = false;
    }
}

uint32 ScaleDoppelgangerFluxAlpha(const void* owner, uint32 alpha, uint32 effectIndex) {
    if (!owner || alpha == 0) return alpha;

    uintptr_t expectedVtable;
    if (effectIndex == FLUX_EMITTED_EFFECT) {
        expectedVtable = reinterpret_cast<uintptr_t>(appBaseAddr + CGENERATOR_VTABLE_RVA);
    } else if (effectIndex == FLUX_DIRECT_EFFECT_A || effectIndex == FLUX_DIRECT_EFFECT_B) {
        expectedVtable = reinterpret_cast<uintptr_t>(appBaseAddr + CVALUE_VTABLE_RVA);
    } else {
        return alpha;
    }
    if (*reinterpret_cast<const uintptr_t*>(owner) != expectedVtable) return alpha;

    const void* anchor = effectIndex == FLUX_EMITTED_EFFECT
        ? reinterpret_cast<const CGenerator*>(owner)->matrixPtr
        : reinterpret_cast<const CValue_t*>(owner)->parentMatrix;
    if (!anchor) return alpha;

    for (const auto& slot : s_fluxSlots) {
        if (static_cast<const void*>(&slot.anchor[0]) != anchor) continue;
        return (alpha * (slot.color >> 24) + 127) / 255;
    }
    return alpha;
}

}