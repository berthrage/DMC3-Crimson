#include <thread>
#include <chrono>
#include <algorithm>
#include <atomic>
#include "CrimsonEnemyAITarget.hpp"
#include "../ThirdParty/glm/glm.hpp"
#include "../ThirdParty/ImGui/imgui.h"

// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include "Core/Core.hpp"
#include "Graphics.hpp"
#include "Actor.hpp"
#include "ActorBase.hpp"
#include "ActorRelocations.hpp"
#include "Config.hpp"
#include "CrimsonProgression.hpp"
#include "Global.hpp"
#include "Vars.hpp"
#include "Speed.hpp"
#include "Utility/Detour.hpp"

#include "Core/Macros.h"
#include "Sound.hpp"
#include "CrimsonSDL.hpp"
#include "CrimsonVibration.hpp"
#include "CrimsonMusicSwitcher.hpp"
#include "CrimsonPatches.hpp"
#include "Camera.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonUtil.hpp"
#include "CrimsonTimers.hpp"
#include "DMC3Input.hpp"
#include "CrimsonGameModes.hpp"
#include "CrimsonCameraController.hpp"
#include "CrimsonSharedCam.hpp"
#include "CrimsonSplitscreen.hpp"
#include "CrimsonHighFPSFixes.hpp"
#include "HUD.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonFX.hpp"
#include "CrimsonDarkslayer.hpp"
#include "CrimsonBlendingEffects.hpp"


namespace CrimsonOnTick {

extern "C" {
	// PlaytimeOnTick
	std::uint64_t g_PlaytimeOnTick_ReturnAddr;
	void PlaytimeOnTickDetour();
	std::uint64_t g_PlaytimeOnTickMovAddr;
	void* g_TriggerOnTickFuncsCall;
}

bool inputtingFPS = false;

CameraData* GetSafeCameraData();

void FrameResponsiveGameSpeed() {
	// Independent QPC timer — measures actual game-tick delta.
	static LARGE_INTEGER s_freq = {};
	static LARGE_INTEGER s_last = {};
	static bool s_init = false;
	if (!s_init) {
		QueryPerformanceFrequency(&s_freq);
		QueryPerformanceCounter(&s_last);
		s_init = true;
		return;
	}
	LARGE_INTEGER s_now;
	QueryPerformanceCounter(&s_now);
	float deltaTime = (float)(s_now.QuadPart - s_last.QuadPart) / (float)s_freq.QuadPart;
	s_last = s_now;

	if (deltaTime <= 0.0f) {
		return;
	}

	float hitchThreshold = 0.06f;

	if (g_scene == SCENE::BOOT) {
		// Boot and loading screens have no game speed pipeline, but their UI and particle work
		// still steps from the master speed channel. Nothing else writes it there, so it stays
		// at 1.0 and the loading icon spin / now-loading blink advance once per rendered frame.
		if (deltaTime <= hitchThreshold) {
			float measuredFrameRate = 1.0f / deltaTime;
			g_FrameRate = measuredFrameRate;
			g_FrameRateTimeMultiplier = 60.0f / measuredFrameRate;
		}

		// Startup frames are hitches, so the multiplier can still be at its zero initialiser.
		reinterpret_cast<float*>(appBaseAddr + 0xCF2D90)[SPEED::GLOBAL] = (g_FrameRateTimeMultiplier > 0.0f) ? g_FrameRateTimeMultiplier : 1.0f;

		static bool s_loggedBoot = false;

		if (!s_loggedBoot) {
			s_loggedBoot = true;
			Log("Boot frame scale %.3f (%.1f fps)", g_FrameRateTimeMultiplier, 1.0f / deltaTime);
		}

		return;
	}

	if (deltaTime > hitchThreshold || g_inGUIPause) {
		return;
	}

	g_deltaTime = deltaTime;

	float measuredFrameRate = 1.0f / deltaTime;
	g_FrameRate = measuredFrameRate;
	g_FrameRateTimeMultiplier = 60.0f / measuredFrameRate;

	// Exponential smoothing for the rounded multiplier stability
	static float smoothedMultiplier = g_FrameRateTimeMultiplier;
	float smoothingFactor = 0.02f; // Lower = smoother, higher = more responsive
	smoothedMultiplier = smoothingFactor * g_FrameRateTimeMultiplier + (1.0f - smoothingFactor) * smoothedMultiplier;

	// Round to nearest 0.1
	float step = 0.05f;
	g_FrameRateTimeMultiplierRounded = std::round(smoothedMultiplier / step) * step;

	// Frame responsive speed is always applied; global speed values are treated as user-facing base speeds.
	// Effective runtime scaling is applied in Speed::Toggle using g_FrameRateTimeMultiplier.
	UpdateFrameRate();

	Speed::Toggle(true);
	Speed::UpdateEffectiveSpeeds();
	Speed::ApplyRuntimeGlobalSpeed();
	
}

void LevelFullyLoadedDelay() {
	auto pool_10298 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_10298 || !pool_10298[8]) {
		return;
	}
	auto& eventData = *reinterpret_cast<EventData*>(pool_10298[8]);

	auto name_10723 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_10723) {
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(name_10723);

	auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_10222 || !pool_10222[3]) {
		return;
	}
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);

	if (g_inGameCutscene || !activeCrimsonConfig.GUI.pauseWhenOpened) {
		return;
	}

	static float levelFullyLoadedTimer = 0.5f;

	// We add this timer so we can safely (aka no crash) say when we can pause the game by setting speed to 0.
	if (g_scene != SCENE::GAME || eventData.event != EVENT::MAIN) {
		levelFullyLoadedTimer = 0.5f;
		g_levelFullyLoadedDelay = false;
		g_inGameDelayed = false;
	} else {
		g_inGameDelayed = true;

		if (levelFullyLoadedTimer > 0) {
			levelFullyLoadedTimer -= ImGui::GetIO().DeltaTime;
		}
	}

}

void GameTrackDetection() {
	g_gameTrackPlaying = (std::string)reinterpret_cast<char*>(appBaseAddr + 0xD23906);
}

static constexpr uintptr_t REGISTERMISSIONDATAUNLOCK_OFFSET() { return 0x1AA6E0; }

using RegisterMissionDataUnlock_t = uintptr_t(__fastcall*)(uintptr_t CEventMissionAddr, uint32 index, uint32_t flags);

static uintptr_t RegisterMissionDataUnlock_sub_1401AA6E0(uintptr_t CEventMissionAddr, uint32 index, uint32_t flags) {
	RegisterMissionDataUnlock_t RegisterMissionDataUnlockFunc = reinterpret_cast<RegisterMissionDataUnlock_t>(appBaseAddr + REGISTERMISSIONDATAUNLOCK_OFFSET());
	if (!RegisterMissionDataUnlockFunc) {
		return NULL;
	}

	return RegisterMissionDataUnlockFunc(CEventMissionAddr, index, flags);
}

void FixWeaponUnlocksDante() {
	static bool cerberusExists = false;
	static bool agniRudraExists = false;
	static bool nevanExists = false;
	static bool geryonExists = false;
	static bool ladyExists = false;
	static bool doppelExists = false;
	if (!activeConfig.Actor.enable) {
		cerberusExists = agniRudraExists = nevanExists = false;
		geryonExists = ladyExists = doppelExists = false;
		return;
	}
	if (!InGame()) return;

	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	auto  name_10723 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_10723) return;
	auto& missionData = *reinterpret_cast<MissionData*>(name_10723);

	auto  pool_10298 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_10298 || !pool_10298[8]) return;
	auto& eventData = *reinterpret_cast<EventData*>(pool_10298[8]);

	auto  pool_2128 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_2128 || !pool_2128[8]) return;
	auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool_2128[8]);

	// Cerberus state
	bool cerberusAlive = false;
	bool cerberusMissionContext = sessionData.mission == 3 &&
		eventData.room == ROOM::ICE_GUARDIANS_CHAMBER;

	// Agni & Rudra state
	bool agniRudraAlive = false;
	bool agniRudraMissionContext = sessionData.mission == 5 &&
		eventData.room == ROOM::FIRESTORM_CHAMBER;

	// Nevan state
	bool nevanAlive = false;
	bool nevanMissionContext = sessionData.mission == 9 &&
		eventData.room == ROOM::SUNKEN_OPERA_HOUSE;

	// Geryon state
	bool geryonAlive = false;
	bool geryonMissionContext = sessionData.mission == 12 &&
		eventData.room == ROOM::UNDERGROUND_ARENA;

	// Lady state
	bool ladyAlive = false;
	bool ladyMissionContext = sessionData.mission == 16 &&
		eventData.room == ROOM::THE_DIVINE_LIBRARY;

	// Doppel state
	bool doppelAlive = false;
	bool doppelMissionContext = sessionData.mission == 17 &&
		eventData.room == ROOM::APPARITION_INCARNATE;

	for (auto enemy : enemyVectorData.metadata) {
		if (!enemy.baseAddr) continue;
		auto& enemyData = *reinterpret_cast<EnemyActorData*>(enemy.baseAddr);
		if (!enemyData.baseAddr) continue;

		// Detect initial spawn of Bossfight
		if (enemyData.enemy == ENEMY::CERBERUS &&
			enemyData.hitPointsCerberusTotal >= 7150 &&
			sessionData.mission == 3 && cerberusMissionContext) {
			cerberusExists = true;
		}

		if (enemyData.enemy == ENEMY::AGNI_RUDRA_ALL &&
			enemyData.hitPointsAgniRudra >= enemyData.maxHitPointsAgniRudra - 50 &&
			agniRudraMissionContext) {
			agniRudraExists = true;
		}

		if (enemyData.enemy == ENEMY::NEVAN &&
			enemyData.hitPointsNevan >= enemyData.maxHitPointsNevan - 50 &&
			nevanMissionContext) {
			nevanExists = true;
		}

		if (enemyData.enemy == ENEMY::GERYON &&
			enemyData.hitPointsGeryon >= enemyData.maxHitPointsGeryon - 50 &&
			geryonMissionContext) {
			geryonExists = true;
		}

		if (enemyData.enemy == ENEMY::LADY &&
			enemyData.hitPointsLady >= enemyData.maxHitPointsLady - 50 &&
			ladyMissionContext) {
			ladyExists = true;
		}

		if (enemyData.enemy == ENEMY::DOPPELGANGER &&
			enemyData.hitPointsDoppelganger >= enemyData.maxHitPointsDoppelganger - 50 &&
			doppelMissionContext) {
			doppelExists = true;
		}

		// Check if boss is still alive this frame
		if (enemyData.enemy == ENEMY::CERBERUS) {
			cerberusAlive = true;
		}

		if (enemyData.enemy == ENEMY::AGNI_RUDRA ||
			enemyData.enemy == ENEMY::AGNI_RUDRA_RED ||
			enemyData.enemy == ENEMY::AGNI_RUDRA_BLUE ||
			enemyData.enemy == ENEMY::AGNI_RUDRA_BLACK ||
			enemyData.enemy == ENEMY::AGNI_RUDRA_ALL) {
			agniRudraAlive = true;
		}

		if (enemyData.enemy == ENEMY::NEVAN) {
			nevanAlive = true;
		}

		if (enemyData.enemy == ENEMY::GERYON) {
			geryonAlive = true;
		}

		if (enemyData.enemy == ENEMY::LADY) {
			ladyAlive = true;
		}

		if (enemyData.enemy == ENEMY::DOPPELGANGER) {
			doppelAlive = true;
		}
	}

	// If we saw the boss before and now they're gone, unlock the weapon
	if (cerberusExists && !cerberusAlive && cerberusMissionContext) {
		if (missionData.itemCounts[ITEM::CERBERUS] < 1) {
			Log("Unlocking Cerberus for Dante in CCS.");
			missionData.itemCounts[ITEM::CERBERUS] = 1;
			RegisterMissionDataUnlock_sub_1401AA6E0(missionData.CEventMissionAddr, ITEM::CERBERUS, -1);
		}
		cerberusExists = false;
	} else if (!cerberusMissionContext) {
		cerberusExists = false; 
	}

	if (agniRudraExists && !agniRudraAlive && agniRudraMissionContext) {
		if (missionData.itemCounts[ITEM::AGNI_RUDRA] < 1) {
			Log("Unlocking Agni & Rudra for Dante in CCS.");
			missionData.itemCounts[ITEM::AGNI_RUDRA] = 1;
			RegisterMissionDataUnlock_sub_1401AA6E0(missionData.CEventMissionAddr, ITEM::AGNI_RUDRA, -1);
		}
		agniRudraExists = false; 
	} else if (!agniRudraMissionContext) {
		agniRudraExists = false;
	}

	if (nevanExists && !nevanAlive && nevanMissionContext) {
		if (missionData.itemCounts[ITEM::NEVAN] < 1) {
			Log("Unlocking Nevan for Dante in CCS.");
			missionData.itemCounts[ITEM::NEVAN] = 1;
			RegisterMissionDataUnlock_sub_1401AA6E0(missionData.CEventMissionAddr, ITEM::NEVAN, -1);
		}
		nevanExists = false;
	} else if (!nevanMissionContext) {
		nevanExists = false;
	}

	if (geryonExists && !geryonAlive && geryonMissionContext) {
		sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::QUICKSILVER] = 1;
		geryonExists = false;
	} else if (!geryonMissionContext) {
		geryonExists = false;
	}

	if (ladyExists && !ladyAlive && ladyMissionContext) {
		if (missionData.itemCounts[ITEM::KALINA_ANN] < 1) {
			Log("Unlocking Kalina Ann for Dante in CCS.");
			missionData.itemCounts[ITEM::KALINA_ANN] = 1;
			RegisterMissionDataUnlock_sub_1401AA6E0(missionData.CEventMissionAddr, ITEM::KALINA_ANN, -1);
		}
		ladyExists = false;
	} else if (!ladyMissionContext) {
		ladyExists = false;
	}

	if (doppelExists && !doppelAlive && doppelMissionContext) {
		sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::DOPPELGANGER] = 1;
		doppelExists = false;
	} else if (!doppelMissionContext) {
		doppelExists = false;
	}
}

void InCreditsDetection() {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	auto pool_19326 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_19326 || !pool_19326[12]) {
		return;
	}
	auto& nextEventData = *reinterpret_cast<NextEventData*>(pool_19326[12]);
	g_inCredits = (sessionData.mission == 20) && (nextEventData.room == 12);
}

void PreparePlayersDataBeforeSpawn() {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	auto pool_10371 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_10371 || !pool_10371[8]) {
		return;
	}
	auto& eventData = *reinterpret_cast<EventData*>(pool_10371[8]);

	auto missionDataPtr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!missionDataPtr) {
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(missionDataPtr);
	auto& queuedMissionActorData = *reinterpret_cast<QueuedMissionActorData*>(missionDataPtr + 0xC0);
	auto& activeMissionActorData = *reinterpret_cast<ActiveMissionActorData*>(missionDataPtr + 0x16C);

	//if we're in game
	if (g_scene == SCENE::GAME) {
		//see if we can grab chracter1 for actor1
		auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
		if (!pool_10222 || !pool_10222[3]) {} else {

			if (!g_playerActorBaseAddrs[0]) {
				return;
			}
			//get the default character.
			auto& vanillaActorData = *reinterpret_cast<PlayerActorData*>(g_playerActorBaseAddrs[0]);
			//Log(vanillaActorData.maxHitPoints);
			//get the one actually used in game
			auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);
			//if the actor's one exceeds the default, we picked up a blorb.
			//therefore, we update the default, along with active & queued mission data.
			//Don't write to session, that'll save when it shouldn't.
			if (actorData.maxHitPoints > vanillaActorData.maxHitPoints) {
				vanillaActorData.maxHitPoints = actorData.maxHitPoints;
				//vanillaActorData.hitPoints = actorData.hitPoints;
				//not sure if these ones are necessary. 
				activeMissionActorData.maxHitPoints = actorData.maxHitPoints;
				queuedMissionActorData.hitPoints = actorData.maxHitPoints;
				//basically does the crimsonPlayer update when this orb collection happens
				for (int playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
					crimsonPlayer[playerIndex].hitPoints = activeMissionActorData.maxHitPoints;
					crimsonPlayer[playerIndex].maxHitPoints = activeMissionActorData.maxHitPoints;
				}
			}


			// HAYWIRE FIX FOR HORSE BOSS RESPAWNING
			if (sessionData.mission == 12 && activeConfig.Actor.enable) {
				if (!g_haywireNeoGenerator) {
					if (vanillaActorData.hitPoints != vanillaActorData.maxHitPoints) {
						vanillaActorData.hitPoints = vanillaActorData.maxHitPoints;
					}

					if (vanillaActorData.magicPoints != vanillaActorData.maxMagicPoints) {
						vanillaActorData.magicPoints = vanillaActorData.maxMagicPoints;
					}

				} else {
					vanillaActorData.hitPoints = vanillaActorData.maxHitPoints;
				}

				vanillaActorData.devil = false;
				DeactivateDevilHaywire(vanillaActorData);
			}

		}
	}


	if ((g_scene != SCENE::GAME && g_scene != SCENE::CUTSCENE) || (g_scene == SCENE::GAME && eventData.event == EVENT::DEATH) && eventData.subevent == 1) {
		for (int playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
			//write from active missiondata here instead of session so that we can use purchased but unsaved blorbs
			crimsonPlayer[playerIndex].hitPoints = activeMissionActorData.hitPoints;
			crimsonPlayer[playerIndex].maxHitPoints = activeMissionActorData.maxHitPoints;
			//stop breaking the style shop you bastards
			//by skipping the style override on secret mission start, we prevent dante's current style level from becoming desynced with its original style.
			if (g_secretMission == 0) {
				crimsonPlayer[playerIndex].style = sessionData.style;
				crimsonPlayer[playerIndex].darkslayer.active = false;
				crimsonPlayer[playerIndex].darkslayerClone.active = false;
			}
			//write from active missiondata here instead of session so that we can use purchased but unsaved porbs
			crimsonPlayer[playerIndex].magicPoints = activeMissionActorData.magicPoints;
			crimsonPlayer[playerIndex].maxMagicPoints = activeMissionActorData.maxMagicPoints;
			crimsonPlayer[playerIndex].vergilDoppelganger.miragePoints = 2000;
			//max mirage points should now use latest purchased porbs
			crimsonPlayer[playerIndex].vergilDoppelganger.maxMiragePoints = activeMissionActorData.magicPoints;
			crimsonPlayer[playerIndex].royalguardReleaseDamage = 0;
		}
	}

	// Reset all StyleData between missions
	if (g_scene != SCENE::GAME) {
		for (int playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
			crimsonPlayer[playerIndex].styleData.rank = 0;
			crimsonPlayer[playerIndex].styleData.quotient = 0;
			crimsonPlayer[playerIndex].styleData.dividend = 0;
			crimsonPlayer[playerIndex].styleData.divisor = 0;

		}
	}
}

bool CheckAllDead() {
	if (!InGame())
		return false;

	bool alldead = true;
	old_for_all(uint8, playerIndex, activeConfig.Actor.playerCount) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (activeNewActorData.baseAddr == nullptr) {
			alldead = alldead && false;
			continue;
		}
		auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
		if (activeActorData.eventData[0].event == ACTOR_EVENT::DEATH && activeActorData.recoverState[0] == 0x2) {
			alldead = alldead && true;
		}
		else {
			alldead = alldead && false;
		}
	}
	return alldead;
}

void ManageDeathScreen() {
	if (!InGame())
		return;
	auto pool_10371 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_10371 || !pool_10371[8]) {
		return;
	}
	auto& eventData = *reinterpret_cast<EventData*>(pool_10371[8]);
	if (g_scene != SCENE::GAME) {
		return;
	}
	if (eventData.event == EVENT::MAIN) {
		if (CheckAllDead()) {
			eventData.event = EVENT::DEATH;
		}

	}
}

void CrimsonMissionClearSong() {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	if (!activeCrimsonConfig.Sound.crimsonModeChangesMusic) {
		return;
	}

	// Complement inTotalResultsScreen detection
	if (g_scene != SCENE::MISSION_RESULT && g_inTotalResultsScreen) {
		g_inTotalResultsScreen = false;
	}

	// Only play the song if we're in the mission result screen and not inside totalResultsScreen
	if (g_scene == SCENE::MISSION_RESULT && !g_inTotalResultsScreen &&
		!missionClearSongPlayed) {

		// Mute Music Channel Volume
		SetVolume(9, 0);

		// Play song
		CrimsonSDL::PlayNewMissionClearSong();
		missionClearSongPlayed = true;

	} else if ((g_scene != SCENE::MISSION_RESULT || g_inTotalResultsScreen) && missionClearSongPlayed) {
		// Fade it out
		CrimsonSDL::FadeOutMusic(1000);

		// Restore original Channnel Volume
		SetVolume(9, activeCrimsonConfig.Sound.channelVolumes[9] / 100.0f);

		missionClearSongPlayed = false;
	}
}

void DivinityStatueSong() {
	static bool songPlayed = false;
	if (g_showShop && !songPlayed
		&& (gameModeData.missionResultGameMode == GAMEMODEPRESETS::CRIMSON
			|| gameModeData.missionResultGameMode == GAMEMODEPRESETS::CUSTOM)) {
		// Mute Music Channel Volume
		if (g_scene == SCENE::MISSION_START && !activeCrimsonConfig.Sound.overrideMissionStartSong) {
			return;
		}
		Sound::SetVolumeGradually(9, 0);

		// Play song
		CrimsonSDL::PlayDivinityStatueSong();
		songPlayed = true;
	} else if (!g_showShop && songPlayed) {
		// Fade it out
		CrimsonSDL::FadeOutMusic(2000);

		// Restore original Channnel Volume
		Sound::SetVolumeGradually(9, activeCrimsonConfig.Sound.channelVolumes[9] / 100.0f);

		songPlayed = false;
	}
}

void DisableBlendingEffectsController() {
	// Disables PS2 Ghosting among other PostProcessFX.

	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	auto pool_C90E10 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_C90E10 || !pool_C90E10[5]) {
		return;
	}
	auto& eventData = *reinterpret_cast<CSceneGameMain*>(pool_C90E10[5]);
	if (g_scene != SCENE::GAME) {
		return;
	}

	if (eventData.event == EVENT::INIT || eventData.event == EVENT::MAIN || eventData.event == EVENT::PAUSE ||
		eventData.event == EVENT::ITEM || eventData.event == EVENT::DEATH || eventData.event == EVENT::MESSAGE ||
		eventData.event == EVENT::STATUS) {
		CrimsonPatches::DisableGhostingEffect(!CrimsonBlendingEffects::GhostingOn());
		CrimsonPatches::DisableColorFilterEffect(!activeCrimsonConfig.System.BlendingEffects.colorFilter);
		CrimsonPatches::DisableBloomEffect(!activeCrimsonConfig.System.BlendingEffects.bloom);
		CrimsonPatches::DisableWarpingEffect(!activeCrimsonConfig.System.BlendingEffects.warp);
		CrimsonPatches::DisableAllBlendingEffects(activeCrimsonConfig.System.BlendingEffects.disableAll);
		CrimsonBlendingEffects::Apply(true);
	}
	else {
		CrimsonPatches::DisableGhostingEffect(false);
		CrimsonPatches::DisableColorFilterEffect(false);
		CrimsonPatches::DisableBloomEffect(false);
		CrimsonPatches::DisableWarpingEffect(false);
		CrimsonPatches::DisableAllBlendingEffects(false);
		CrimsonBlendingEffects::Apply(false);
	}
}

void NewUpdateMotionArchives(PlayerActorData& actorData) {
	 uint8 count = (actorData.character == CHARACTER::DANTE) ? static_cast<uint8>(countof(motionArchiveHelperDante))
		: (actorData.character == CHARACTER::BOB) ? static_cast<uint8>(countof(motionArchiveHelperBob))
		: (actorData.character == CHARACTER::LADY) ? static_cast<uint8>(countof(motionArchiveHelperLady))
		: (actorData.character == CHARACTER::VERGIL) ? static_cast<uint8>(countof(motionArchiveHelperVergil))
		: 0;

	const MotionArchiveHelper* motionArchiveHelper = (actorData.character == CHARACTER::DANTE) ? motionArchiveHelperDante
		: (actorData.character == CHARACTER::BOB) ? motionArchiveHelperBob
		: (actorData.character == CHARACTER::LADY) ? motionArchiveHelperLady
		: (actorData.character == CHARACTER::VERGIL) ? motionArchiveHelperVergil
		: 0;

	// Update motion archives
	old_for_all(uint8, index, count) {
		auto& group = motionArchiveHelper[index].group;
		auto& cacheFileId = motionArchiveHelper[index].cacheFileId;

		actorData.motionArchives[group] = File_staticFiles[cacheFileId];
	}
}

void UpdateMainPlayerMotionArchives() {
	auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_10222 || !pool_10222[3]) return;
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);
	if (activeConfig.Actor.enable) {
		return;
	}
	// We apply this to only Vanilla Mode to fix
	// the animation bug caused by the CrimsonPatches::M6CrashFix
	NewUpdateMotionArchives(mainActorData);
	if (mainActorData.cloneActorBaseAddr) {
		PlayerActorData& doppelgangerActorData = *reinterpret_cast<PlayerActorData*>(mainActorData.cloneActorBaseAddr);
		NewUpdateMotionArchives(doppelgangerActorData);
	}
}

// Per player Stylish Pts (styleData.quotient * 100, the value the HUD shows). Kept after the mission ends so the
// mission result screen can list every player's total.
static float s_playerStylishPts[PLAYER_COUNT] = {};

float GetPlayerStylishPts(uint8 playerIndex) {
	return (playerIndex < PLAYER_COUNT) ? s_playerStylishPts[playerIndex] : 0.0f;
}

void TrackMultiplayerStylishPts() {
	if (activeConfig.Actor.playerCount < 2) {
		return;
	}

	auto name_10723 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_10723) {
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(name_10723);

	if (g_scene == SCENE::MISSION_START || (g_scene == SCENE::GAME && missionData.frameCount == 0)) {
		for (int playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
			s_playerStylishPts[playerIndex] = 0.0f;
		}
	}

	if (g_scene != SCENE::GAME) {
		return;
	}

	for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; ++playerIndex) {
		auto& playerData    = GetPlayerData(playerIndex);
		auto& newActorData  = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (!newActorData.baseAddr) {
			continue;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
		s_playerStylishPts[playerIndex] = actorData.styleData.quotient * 100.0f;
	}
}

// The mission result (sub_1402A27D0) shows Stylish Pts as (mission data + 0x1E0) / (+ 0x1E4) * 100, the style average
// of the player whose mission data was committed. In multiplayer that is one player, so put the average of all of them
// in its place before the screen reads it.
void ApplyMultiplayerStylishPtsAverage() {
	if (activeConfig.Actor.playerCount < 2) {
		return;
	}

	auto gameData = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!gameData) {
		return;
	}

	float total = 0.0f;
	int playerCount = 0;
	for (int playerIndex = 0; playerIndex < activeConfig.Actor.playerCount && playerIndex < PLAYER_COUNT; ++playerIndex) {
		total += s_playerStylishPts[playerIndex];
		++playerCount;
	}
	if (playerCount == 0) {
		return;
	}

	auto divisor  = reinterpret_cast<float*>(gameData + 0x1E4);
	auto dividend = reinterpret_cast<float*>(gameData + 0x1E0);
	float scale = (*divisor > 0.0f) ? *divisor : 1.0f;
	*divisor  = scale;
	*dividend = (total / (playerCount * 100.0f)) * scale;
}

void DetermineActiveEntitiesCount() {
	auto pool_2128 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_2128 || !pool_2128[8]) return;
	auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool_2128[8]);

	g_activePlayableEntitiesCount = activeConfig.Actor.playerCount + g_activeClonesCount;
	g_activeAllEntitiesCount = g_activePlayableEntitiesCount + enemyVectorData.count;
}


// Splitscreen camera: one target per player instead of the centroid camera.
// Secondary players come from the actor system (GetNewActorData), not pool_10222[3].
void SplitscreenCameraPositioningController() {
	static glm::vec3 s_smoothed[8] = {};
	static bool s_initialized[8] = {};

	float deltaTime = ImGui::GetIO().DeltaTime;
	float smoothXZ = 1.0f - std::exp(-15.0f * deltaTime);
	float smoothY = 1.0f - std::exp(-3.0f * deltaTime);

	// The smoothed targets are in the old room's coordinates after a room change; snap instead of gliding.
	static uint32 s_lastRoom = UINT32_MAX;
	uint32 currentRoom = UINT32_MAX;
	auto pool_events = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (pool_events && pool_events[8]) {
		currentRoom = reinterpret_cast<EventData*>(pool_events[8])->room;
	}
	if (currentRoom != s_lastRoom || !InGame()) {
		s_lastRoom = currentRoom;
		for (bool& initialized : s_initialized) {
			initialized = false;
		}
	}
	for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; ++playerIndex) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& newActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (!newActorData.baseAddr) continue;
		auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

		glm::vec3 pos(actorData.position.x, actorData.position.y, actorData.position.z);
		if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z)) continue;
		if (!s_initialized[playerIndex] || !std::isfinite(s_smoothed[playerIndex].x + s_smoothed[playerIndex].y + s_smoothed[playerIndex].z)) {
			s_smoothed[playerIndex] = pos;
			s_initialized[playerIndex] = true;
		} else {
			s_smoothed[playerIndex].x = CrimsonUtil::lerp(s_smoothed[playerIndex].x, pos.x, smoothXZ);
			s_smoothed[playerIndex].y = CrimsonUtil::lerp(s_smoothed[playerIndex].y, pos.y, smoothY);
			s_smoothed[playerIndex].z = CrimsonUtil::lerp(s_smoothed[playerIndex].z, pos.z, smoothXZ);
		}

		g_splitscreenPlayerPos[playerIndex][0] = s_smoothed[playerIndex].x;
		g_splitscreenPlayerPos[playerIndex][1] = s_smoothed[playerIndex].y;
		g_splitscreenPlayerPos[playerIndex][2] = s_smoothed[playerIndex].z;
		g_splitscreenPlayerPos[playerIndex][3] = 1.0f;
		if (playerIndex == 1) {
			g_customCameraPos2[0] = s_smoothed[1].x;
			g_customCameraPos2[1] = s_smoothed[1].y;
			g_customCameraPos2[2] = s_smoothed[1].z;
			g_customCameraPos2[3] = 1.0f;
		}
		if (playerIndex == g_viewedCameraPlayer) {
			g_customCameraPos[0] = s_smoothed[playerIndex].x;
			g_customCameraPos[1] = s_smoothed[playerIndex].y;
			g_customCameraPos[2] = s_smoothed[playerIndex].z;
			g_customCameraPos[3] = 1.0f;
		}
	}

	// No position override, UpdateCameraForPlayer already points pool_10222[3] at the frame player, so each view follows its raw position like single player.
	const bool multiplex = CrimsonSplitscreen::ViewCount() >= 2;
	if (!multiplex) {
		// Splitscreen is paused (loading, cutscene, menus): back to the normal camera.
		g_viewedCameraPlayer = 0;
	}
	// Each splitscreen camera keeps its own lock-on camera.
	CrimsonSharedCam::Reset();
}

// Shared/panoramic camera lives in CrimsonSharedCam. Splitscreen keeps its own per-view targets.
void MultiplayerCameraPositioningController() {
	CrimsonSharedCam::UpdateMultiplayerCameraMode();

	// Camera swapping for splitscreen happens in CrimsonSplitscreen.cpp.
	if (!CrimsonSplitscreen::Enabled() || g_viewedCameraPlayer >= activeConfig.Actor.playerCount) {
		g_viewedCameraPlayer = 0;
	}

	if (CrimsonSplitscreen::Enabled()) {
		SplitscreenCameraPositioningController();
		return;
	}

	CrimsonSharedCam::Update();
}

CameraData* GetSafeCameraData() {
	auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
	if (!pool_4449 || !pool_4449[147]) {
		return nullptr;
	}

	auto cameraDataPtr = reinterpret_cast<CameraData*>(pool_4449[147]);

	// Check for known invalid pointers
	if (!cameraDataPtr || reinterpret_cast<uintptr_t>(cameraDataPtr) & 0xFFF0000000000000) {
		return nullptr;
	}

	return cameraDataPtr;
}

///// <summary>
///// Does logic for camera exceptions to handle intricacies of room transitions
///// </summary>
///// <param name="room">room the camera should be disabled in </param>
///// <param name="mission">mission the room should have the camera disabled for</param>
///// <param name="position">position you enter the room from that the camera should be disabled for</param>
///// <returns>true/false on tic depending on that camera exception</returns>
//bool evaluateRoomCameraException(SessionData& sessionData, EventData& eventData, NextEventData& nextEventData, uint32 room, uint32 mission = 0, uint32 position = 0)
//{
//	////hackjob optimization 
//	if (sessionData.mission != mission)
//		return false;
//	//true in states for which we are exiting the current room but haven't left yet.
//	bool isRoomTransition = (eventData.event == EVENT::TELEPORT || eventData.event == EVENT::DELETE || eventData.event == EVENT::END);
//	//basically this check will turn off the camera as we transition to the new room
//	bool nextroom = (sessionData.mission == mission && nextEventData.room == room && nextEventData.position == position && isRoomTransition);
//	//this will keep the camera off in the room its disabled for.
//	bool currentroom = (sessionData.mission == mission && eventData.room == room && eventData.position == position) && !isRoomTransition;
//	
//	return nextroom || currentroom;
//}

void CameraShakeController() {
	if (activeCrimsonConfig.Camera.cameraShake == CAMERASHAKE::OFF) {
		CrimsonPatches::DisableScreenShake(true);
	} else if (activeCrimsonConfig.Camera.cameraShake == CAMERASHAKE::ALWAYS_ON) {
		CrimsonPatches::DisableScreenShake(false);
	} else if (activeCrimsonConfig.Camera.cameraShake == CAMERASHAKE::ONLY_IN_SINGLE_PLAYER_CAM) {
		if (g_isMPCamActive) {
			CrimsonPatches::DisableScreenShake(true);
		} else {
			CrimsonPatches::DisableScreenShake(false);
		}
	}
}

void ForceThirdPersonCameraController() {
	auto pool_10298 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_10298 || !pool_10298[8]) {
		return;
	}
	auto& eventData = *reinterpret_cast<EventData*>(pool_10298[8]);

	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	//get event & nextevent
	auto pool_12959 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_12959 || !pool_12959[12]) {
		return;
	}
	auto& nextEventData = *reinterpret_cast<NextEventData*>(pool_12959[12]);

	auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	static bool checkIfGameHasAlreadyLoaded2 = false;
	

	if (!checkIfGameHasAlreadyLoaded2) {
		if (eventData.event == EVENT::MAIN && g_inGameDelayed) {
			checkIfGameHasAlreadyLoaded2 = true;
		}
	} else {
		if (!pool_10222 || !pool_10222[3]) {
			return;
		}
		auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);

		CameraData* cameraData = GetSafeCameraData();
		if (!cameraData) {
			return;
		}
	}

	if (activeCrimsonConfig.Camera.thirdPersonCamera || CrimsonSharedCam::NeedsThirdPerson()) {
		// Disable Boss Camera Exceptions

		if (activeConfig.Actor.playerCount <= 1 || g_multiplayerCameraMode != MULTIPLAYERCAMERA::SHARED_CAM) { // SINGLE PLAYER, or a multiplayer camera that does not frame every player (splitscreen, single player cam)
			if (!(eventData.room == 228 && eventData.position == 0)
				&& !(eventData.room == ROOM::ICE_GUARDIANS_CHAMBER && sessionData.mission == 3)
				&& !(eventData.room == ROOM::GIANTWALKER_CHAMBER && sessionData.mission == 4)
				&& !(eventData.room == ROOM::DEMON_CLOWN_CHAMBER && sessionData.mission == 5)
				&& !(eventData.room == ROOM::FIRESTORM_CHAMBER && sessionData.mission == 5)
				&& !(eventData.room == ROOM::PEAK_OF_DARKNESS_2 && sessionData.mission == 7)
				&& !(eventData.room == ROOM::LEVIATHANS_HEARTCORE && sessionData.mission == 8)
				&& !(eventData.room == ROOM::SUNKEN_OPERA_HOUSE && sessionData.mission == 9)
				//&& !(eventData.room == ROOM::TORTURE_CHAMBER && sessionData.mission == 11)
				&& !(eventData.room == ROOM::DEMON_CLOWN_CHAMBER_2 && sessionData.mission == 12)
				&& !(eventData.room == ROOM::UNDERGROUND_ARENA && sessionData.mission == 12)
				&& !(eventData.room == ROOM::LAIR_OF_JUDGEMENT && sessionData.mission == 13)
				&& !(eventData.room == ROOM::THE_DIVINE_LIBRARY && sessionData.mission == 16)
				&& !(eventData.room == ROOM::DEMON_CLOWN_CHAMBER_3 && sessionData.mission == 17)
				&& !(eventData.room == ROOM::APPARITION_INCARNATE && sessionData.mission == 17)
				&& !(eventData.room == ROOM::ICE_GUARDIAN_REBORN && sessionData.mission == 18)
				&& !(eventData.room == ROOM::GIANTWALKER_REBORN && sessionData.mission == 18)
				&& !(eventData.room == ROOM::FIRESTORM_REBORN && sessionData.mission == 18)
				&& !(eventData.room == ROOM::LIGHTNING_WITCH_REBORN && sessionData.mission == 18)
				//&& !(eventData.room == ROOM::LIGHTBEAST_REBORN && sessionData.mission == 18)
				&& !(eventData.room == ROOM::TIMESTEED_REBORN && sessionData.mission == 18)
				&& !(eventData.room == ROOM::DEATHVOID_REBORN && sessionData.mission == 18)
				&& !(eventData.room == ROOM::EVIL_GOD_BEAST_REBORN && sessionData.mission == 18)
				//&& !(eventData.room == ROOM::FORBIDDEN_NIRVANA_2 && sessionData.mission == 19)
				&& !(eventData.room == ROOM::UNSACRED_HELLGATE_2 && sessionData.mission == 20)) {
				Camera::ToggleDisableBossCamera(true);
				CrimsonPatches::ForceThirdPersonCamera(true);
			} else {
				Camera::ToggleDisableBossCamera(false);
				CrimsonPatches::ForceThirdPersonCamera(true);
			}
		} else { // IN MULTIPLAYER
			if (!(eventData.room == 228 && eventData.position == 0)) {
				Camera::ToggleDisableBossCamera(true);
				CrimsonPatches::ForceThirdPersonCamera(true);
			} else {
				Camera::ToggleDisableBossCamera(false);
				CrimsonPatches::ForceThirdPersonCamera(true);
			}
		}
	} else {
		CrimsonPatches::ForceThirdPersonCamera(false);
		Camera::ToggleDisableBossCamera(activeCrimsonConfig.Camera.disableBossCamera);
	}
}

void FixInitialCameraRotation(EventData& eventData, PlayerActorData& mainActorData, CameraData* cameraData, CameraControlMetadata& cameraControlMetadata, bool& setCamPos) {
	if (!activeCrimsonConfig.Camera.thirdPersonCamera) {
		return;
	}
	if (!cameraData) {
		return;
	}
	// cameraData is the fixed camera object here, and placing the eye later when the free cam takes over would snap it
	if (cameraControlMetadata.fixedCameraAddr != 0) {
		setCamPos = true;
		return;
	}
	if (!setCamPos) {
		if (!g_inGameCutscene) {
			constexpr float TWO_PI = 6.283185307f;
			constexpr float PI = 3.1415926535f;
			float radius = 5.0f;
			float radiusZ = 5.0f;
			float verticalOffset = 140.0f;

			float angle = (mainActorData.rotation / 65535.0f) * TWO_PI;
			angle += PI;

			// Exceptions to the flip
			if (eventData.room != ROOM::HEAVENRISE_CHAMBER &&
				eventData.room != ROOM::HIGH_FLY_ZONE &&
				eventData.room != ROOM::SUN_MOON_CHAMBER
				) {
				angle += PI;
			}

			vec3 offset;
			offset.x = -sinf(angle) * radius;
			offset.z = -cosf(angle) * radiusZ;
			offset.y = verticalOffset;

			cameraData->data[0].x = mainActorData.position.x + offset.x;
			cameraData->data[0].y = mainActorData.position.y + offset.y;
			cameraData->data[0].z = mainActorData.position.z + offset.z;
			mainActorData.position.x = mainActorData.position.x + 3;

			setCamPos = true;
		}
	}
}

void VajuraBugFix(CameraData* cameraData, EventData& eventData) {
	static bool wasInCutscene = false;
	static bool restoreCamData1 = false;
	static bool restoreCamData2 = false;
	static vec3 fixCamData1Vec = { 0.0f, 0.0f, 0.0f };
	static vec3 fixCamData2Vec = { 0.0f, 0.0f, 0.0f };

	if (eventData.room == ROOM::LIVING_STATUE_ROOM) {
		if (g_inGameCutscene) {
			if (!wasInCutscene) {
				restoreCamData1 = true;
			}
			wasInCutscene = true;
		} else {
			if (restoreCamData1) {
				cameraData->data[1].x = fixCamData1Vec.x;
				cameraData->data[1].y = fixCamData1Vec.y;
				cameraData->data[1].z = fixCamData1Vec.z;
				restoreCamData1 = false;
			} else {
				fixCamData1Vec.x = cameraData->data[1].x;
				fixCamData1Vec.y = cameraData->data[1].y;
				fixCamData1Vec.z = cameraData->data[1].z;
			}
			wasInCutscene = false;
		}
	}
}

void GeneralCameraOptionsController() {
	static bool setCamPos = false;
	auto pool_C90E10 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_C90E10 || !pool_C90E10[5]) {
		return;
	}
	auto& eventData = *reinterpret_cast<CSceneGameMain*>(pool_C90E10[5]);
	CameraData* cameraData = GetSafeCameraData();
	auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
	if (!pool_4449) return;
	auto& cameraControlMetadata = *reinterpret_cast<CameraControlMetadata*>(pool_4449);

	auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_10222 || !pool_10222[3]) {
		return;
	}
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);
	if (eventData.event != EVENT::MAIN && eventData.event != EVENT::PAUSE && 
		eventData.event != EVENT::MESSAGE && eventData.event != EVENT::ITEM && 
		eventData.event != EVENT::STATUS) {
		setCamPos = false;
		return;
	}
	if (g_inGameCutscene) {
		setCamPos = false;
	}

	g_disableRightStickCenterCamera = (activeCrimsonConfig.Camera.rightStickCameraCentering == RIGHTSTICKCENTERCAM::OFF) ? true : false;

	FixInitialCameraRotation(eventData, mainActorData, cameraData, cameraControlMetadata, setCamPos);
	VajuraBugFix(cameraData, eventData);

	CrimsonPatches::CameraSensController();
	
	//CrimsonDetours::ToggleCustomCameraSensitivity(activeConfig.Actor.playerCount == 1);

	if (cameraData != nullptr) {
		CrimsonPatches::CameraFollowUpSpeedController(*cameraData, cameraControlMetadata);
		CrimsonPatches::CameraDistanceController(cameraControlMetadata);
		CrimsonPatches::CameraTiltController(cameraData, cameraControlMetadata);
	}

	CrimsonPatches::ToggleLockedOffCamera(g_disableCameraRotation ? false : activeCrimsonConfig.Camera.orbitMode == ORBITMODE::LOCKED_OFF, activeCrimsonConfig.Camera.invertY);
	CrimsonPatches::CameraLockOnDistanceController();
}

void ReloadHUDController() {
	// Tracks whether the HUD has already been reloaded for this game session entry.
	// Reset only when leaving the game state, so the reload fires exactly once on re-entry.
	static bool hudReloaded = false;

	auto pool_C90E10 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_C90E10 || !pool_C90E10[5]) {
		return;
	}
	auto& eventData = *reinterpret_cast<CSceneGameMain*>(pool_C90E10[5]);
	auto name = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
	if (!name) {
		return;
	}
	name -= 0x180;
	auto hudTop = *reinterpret_cast<byte8**>(name + 0x1B070);
	if (!hudTop) {
		return;
	}


	// When outside valid gameplay events or in a cutscene, reset the flag and bail out.
	// No HUD reload should happen in these states.
	if ((eventData.event != EVENT::MAIN && eventData.event != EVENT::PAUSE &&
		eventData.event != EVENT::MESSAGE && eventData.event != EVENT::ITEM)) {
		hudReloaded = false;
		return;
	}

	// Already reloaded this session — nothing to do.
	if (hudReloaded) {
		return;
	}

	// Fetch Player 1's currently active character.
	// CCS route: GetNewActorData — direct lookup via the Crimson config system.
	// Vanilla route: GetVanillaPlayerActor — mirrors GetNewActorData for vanilla actors.
	PlayerActorData* actorDataPtr = nullptr;
	auto& playerData = GetPlayerData(0);

	if (activeConfig.Actor.enable) {
		auto& activeNewActorData = GetNewActorData(0, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (activeNewActorData.baseAddr) {
			actorDataPtr = reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
		}
	}
	else {
		actorDataPtr = GetVanillaPlayerActor();
	}
	static bool actorNotFoundLogged = false;
	if (!actorDataPtr) {
		if (!actorNotFoundLogged) {
			Log("Player actor not found, cannot reload HUD");
			actorNotFoundLogged = true;
		}
		return;
	}
	actorNotFoundLogged = false;
	auto& actorData = *actorDataPtr;
	uint8 character = actorData.character;

	// Re-apply style icons for all styles
	HUD_UpdateStyleIcon(actorData.style, character, CrimsonDarkslayer::IsActive(actorData));

	// Re-apply HP bar frame and fill
	HUD_UpdateHPBar(character);

	// Re-apply DT gauge, lightning, and explosion
	HUD_UpdateDevilTriggerGauge(character);
	HUD_UpdateDevilTriggerLightning(character);
	HUD_UpdateDevilTriggerExplosion(character);

	// Re-apply lock-on icon
	HUD_UpdateLockOn(character);

	hudReloaded = true;
}


void AirTauntDetoursController() {
	if (activeConfig.Actor.enable) {
		CrimsonDetours::AirTauntDetours(true);
	}
	else {
		CrimsonDetours::AirTauntDetours(false);
	}
}

void PauseSFXWhenPaused() {
	auto name_10723 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_10723) {
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(name_10723);
	auto pool_10298 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_10298 || !pool_10298[8]) {
		return;
	}
	auto& eventData = *reinterpret_cast<EventData*>(pool_10298[8]);

	for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& characterData = GetCharacterData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
		auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);

		if (!newActorData.baseAddr) {
			continue;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

		if (eventData.event == EVENT::PAUSE || actorData.dead || eventData.event != EVENT::MAIN) {
			CrimsonSDL::PauseDTExplosionSFX(playerIndex);
			CrimsonSDL::PauseJDCChargeSFX(playerIndex);
		}
		else {
			CrimsonSDL::ResumeDTExplosionSFX(playerIndex);
			CrimsonSDL::ResumeJDCChargeSFX(playerIndex);
		}
	}
}

void TrackMissionStyleLevels() {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	auto name_10723 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_10723) {
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(name_10723);
	
	if (!activeConfig.Arcade.enable) {
		if (missionData.frameCount <= 0 && g_scene != SCENE::MISSION_START && g_scene != SCENE::GAME && g_scene != SCENE::CUTSCENE) {
			for (int style = 0; style < STYLE::MAX; style++) {
				heldStyleExpDataDante.missionStyleLevels[style] = ExpConfig::sessionExpDataDante.styleLevels[style];
				heldStyleExpDataVergil.missionStyleLevels[style] = ExpConfig::sessionExpDataVergil.styleLevels[style];
				heldStyleExpDataDante.accumulatedStyleLevels[style] = ExpConfig::sessionExpDataDante.styleLevels[style];
				heldStyleExpDataVergil.accumulatedStyleLevels[style] = ExpConfig::sessionExpDataVergil.styleLevels[style];
			}
		}
	} else {
		for (int style = 0; style < STYLE::MAX; style++) {
			heldStyleExpDataDante.missionStyleLevels[style] = 2;
			heldStyleExpDataVergil.missionStyleLevels[style] = 2;
			heldStyleExpDataDante.accumulatedStyleLevels[style] = 2;
			heldStyleExpDataVergil.accumulatedStyleLevels[style] = 2;
		}
	}
	
}

#pragma endregion

void UpdateDevilArmProgression(uint8 unlockId, uint8 gameData, uint8 weaponId, std::string weaponName) {
	weaponProgression.devilArmUnlocks[unlockId] = gameData;

	auto& names = weaponProgression.meleeWeaponNames;
	auto& ids = weaponProgression.meleeWeaponIds;

	auto nameIt = std::find(names.begin(), names.end(), weaponName);
	auto idIt = std::find(ids.begin(), ids.end(), weaponId);

	if (gameData) {
		if (nameIt == names.end()) {
			names.push_back(weaponName);
		}
		if (idIt == ids.end()) {
			ids.push_back(weaponId);
		}

	} else {
		if (nameIt != names.end()) {
			names.erase(nameIt);
		}
		if (idIt != ids.end()) {
			ids.erase(idIt);
		}

	}
}

void UpdateGunProgression(uint8 unlockId, uint8 gameData, uint8 weaponId, std::string weaponName) {
	weaponProgression.gunUnlocks[unlockId] = gameData;

	auto& names = weaponProgression.rangedWeaponNames;
	auto& ids = weaponProgression.rangedWeaponIds;

	auto nameIt = std::find(names.begin(), names.end(), weaponName);
	auto idIt = std::find(ids.begin(), ids.end(), weaponId);

	if (gameData) {
		if (nameIt == names.end()) {
			names.push_back(weaponName);
		}
		if (idIt == ids.end()) {
			ids.push_back(weaponId);
		}

	} else {
		if (nameIt != names.end()) {
			names.erase(nameIt);
		}
		if (idIt != ids.end()) {
			ids.erase(idIt);
		}
	}
}

bool CheckIfWeaponIdIsUnlocked(uint8 weaponId) {
	auto& names = weaponProgression.meleeWeaponNames;
	auto& ids = weaponProgression.meleeWeaponIds;
	auto idIt = std::find(ids.begin(), ids.end(), weaponId);
	if (idIt != ids.end()) {
		return true;
	}
	return false;
}

namespace {
struct WeaponRewardTraceState {
	uint8 missionCounts[ITEM::COUNT] = {};
	uint8 sessionUnlocks[WEAPONANDSTYLEUNLOCKS::COUNT] = {};
	bool missionInitialized = false;
	bool sessionInitialized = false;
};

WeaponRewardTraceState weaponRewardTraceState;

constexpr uint8 kWeaponRewardMissionItems[] = {
	ITEM::CERBERUS,
	ITEM::AGNI_RUDRA,
	ITEM::NEVAN,
	ITEM::BEOWULF,
	ITEM::SHOTGUN,
	ITEM::ARTEMIS,
	ITEM::SPIRAL,
	ITEM::KALINA_ANN,
};

void TraceMissionWeaponRewardState(const SessionData& sessionData, const MissionData& missionData) {
	auto& state = weaponRewardTraceState;
	if (!state.missionInitialized) {
		for (uint8 itemId : kWeaponRewardMissionItems) {
			state.missionCounts[itemId] = missionData.itemCounts[itemId];
		}
		state.missionInitialized = true;
		return;
	}
	for (uint8 itemId : kWeaponRewardMissionItems) {
		const uint8 oldValue = state.missionCounts[itemId];
		const uint8 newValue = missionData.itemCounts[itemId];
		if (oldValue == newValue) {
			continue;
		}
		Log("ProgressionTrace weapon source=mission field=missionData.itemCounts[%u] itemId=%u old=%u new=%u campaign=%u mission=%u scene=%u",
			static_cast<unsigned>(itemId), static_cast<unsigned>(itemId), static_cast<unsigned>(oldValue), static_cast<unsigned>(newValue),
			static_cast<unsigned>(sessionData.character), sessionData.mission, static_cast<unsigned>(g_scene));
		state.missionCounts[itemId] = newValue;
	}
}

void TraceSessionWeaponRewardState(const SessionData& sessionData) {
	auto& state = weaponRewardTraceState;
	if (!state.sessionInitialized) {
		for (int unlockId = 0; unlockId < WEAPONANDSTYLEUNLOCKS::COUNT; ++unlockId) {
			state.sessionUnlocks[unlockId] = sessionData.weaponAndStyleUnlocks[unlockId] ? 1 : 0;
		}
		state.sessionInitialized = true;
		return;
	}
	for (int unlockId = 0; unlockId < WEAPONANDSTYLEUNLOCKS::COUNT; ++unlockId) {
		const uint8 oldValue = state.sessionUnlocks[unlockId];
		const uint8 newValue = sessionData.weaponAndStyleUnlocks[unlockId] ? 1 : 0;
		if (oldValue == newValue) {
			continue;
		}
		Log("ProgressionTrace weapon source=session field=sessionData.weaponAndStyleUnlocks[%u] itemId=%u old=%u new=%u campaign=%u mission=%u scene=%u",
			static_cast<unsigned>(unlockId), static_cast<unsigned>(unlockId), static_cast<unsigned>(oldValue), static_cast<unsigned>(newValue),
			static_cast<unsigned>(sessionData.character), sessionData.mission, static_cast<unsigned>(g_scene));
		state.sessionUnlocks[unlockId] = newValue;
	}
}
}


void WeaponProgressionTracking() {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	if (g_scene == SCENE::GAME || g_scene == SCENE::MISSION_RESULT) {
		for (size_t i = 0; i < ITEM::COUNT; i++) {
			auto name_10723 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
			if (!name_10723) {
				return;
			}
			auto& missionData = *reinterpret_cast<MissionData*>(name_10723);
			switch (i) {
			case ITEM::CERBERUS:
				UpdateDevilArmProgression(DEVILARMUNLOCKS::CERBERUS, missionData.itemCounts[i], WEAPON::CERBERUS, "Cerberus");
				break;
			case ITEM::AGNI_RUDRA:
				UpdateDevilArmProgression(DEVILARMUNLOCKS::AGNI_RUDRA, missionData.itemCounts[i], WEAPON::AGNI_RUDRA, "Agni & Rudra");
				break;
			case ITEM::NEVAN:
				UpdateDevilArmProgression(DEVILARMUNLOCKS::NEVAN, missionData.itemCounts[i], WEAPON::NEVAN, "Nevan");
				break;
			case ITEM::BEOWULF:
				UpdateDevilArmProgression(DEVILARMUNLOCKS::BEOWULF, missionData.itemCounts[i], WEAPON::BEOWULF_DANTE, "Beowulf");
				break;
			case ITEM::SHOTGUN:
				UpdateGunProgression(GUNUNLOCKS::SHOTGUN, missionData.itemCounts[i], WEAPON::SHOTGUN, "Shotgun");
				break;
			case ITEM::ARTEMIS:
				UpdateGunProgression(GUNUNLOCKS::ARTEMIS, missionData.itemCounts[i], WEAPON::ARTEMIS, "Artemis");
				break;
			case ITEM::SPIRAL:
				UpdateGunProgression(GUNUNLOCKS::SPIRAL, missionData.itemCounts[i], WEAPON::SPIRAL, "Spiral");
				break;
			case ITEM::KALINA_ANN:
				UpdateGunProgression(GUNUNLOCKS::KALINA_ANN, missionData.itemCounts[i], WEAPON::KALINA_ANN, "Kalina Ann");
				break;
			}
		}
		auto name_10723 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
		if (name_10723) {
			TraceMissionWeaponRewardState(sessionData, *reinterpret_cast<MissionData*>(name_10723));
		}
	} else if (g_scene == SCENE::MISSION_SELECT || g_scene == SCENE::MAIN || g_scene == SCENE::MISSION_START) {
		for (size_t i = 0; i < WEAPONANDSTYLEUNLOCKS::COUNT; i++) {
			switch (i) {
			case WEAPONANDSTYLEUNLOCKS::CERBERUS:
				UpdateDevilArmProgression(DEVILARMUNLOCKS::CERBERUS, sessionData.weaponAndStyleUnlocks[i], WEAPON::CERBERUS, "Cerberus");
				break;
			case WEAPONANDSTYLEUNLOCKS::AGNI_RUDRA:
				UpdateDevilArmProgression(DEVILARMUNLOCKS::AGNI_RUDRA, sessionData.weaponAndStyleUnlocks[i], WEAPON::AGNI_RUDRA, "Agni & Rudra");
				break;
			case WEAPONANDSTYLEUNLOCKS::NEVAN:
				UpdateDevilArmProgression(DEVILARMUNLOCKS::NEVAN, sessionData.weaponAndStyleUnlocks[i], WEAPON::NEVAN, "Nevan");
				break;
			case WEAPONANDSTYLEUNLOCKS::BEOWULF:
				UpdateDevilArmProgression(DEVILARMUNLOCKS::BEOWULF, sessionData.weaponAndStyleUnlocks[i], WEAPON::BEOWULF_DANTE, "Beowulf");
				break;
			case WEAPONANDSTYLEUNLOCKS::SHOTGUN:
				UpdateGunProgression(GUNUNLOCKS::SHOTGUN, sessionData.weaponAndStyleUnlocks[i], WEAPON::SHOTGUN, "Shotgun");
				break;
			case WEAPONANDSTYLEUNLOCKS::ARTEMIS:
				UpdateGunProgression(GUNUNLOCKS::ARTEMIS, sessionData.weaponAndStyleUnlocks[i], WEAPON::ARTEMIS, "Artemis");
				break;
			case WEAPONANDSTYLEUNLOCKS::SPIRAL:
				UpdateGunProgression(GUNUNLOCKS::SPIRAL, sessionData.weaponAndStyleUnlocks[i], WEAPON::SPIRAL, "Spiral");
				break;
			case WEAPONANDSTYLEUNLOCKS::KALINA_ANN:
				UpdateGunProgression(GUNUNLOCKS::KALINA_ANN, sessionData.weaponAndStyleUnlocks[i], WEAPON::KALINA_ANN, "Kalina Ann");
				break;
			}
		}
		TraceSessionWeaponRewardState(sessionData);
	}
	
	// Track Unlocked Weapon Quantity
	int previousDevilArmUnlockedQtt = weaponProgression.devilArmsUnlockedQtt;
	int previousGunsUnlockedQtt = weaponProgression.gunsUnlockedQtt;

	// Track Current Weapon Quantity
	weaponProgression.devilArmsUnlockedQtt = 0;
	for (size_t i = 0; i < DEVILARMUNLOCKS::COUNT; ++i) {
		if (weaponProgression.devilArmUnlocks[i]) {
			weaponProgression.devilArmsUnlockedQtt++;
		}
	}

	weaponProgression.gunsUnlockedQtt = 0;
	for (size_t i = 0; i < GUNUNLOCKS::COUNT; ++i) {
		if (weaponProgression.gunUnlocks[i]) {
			weaponProgression.gunsUnlockedQtt++;
		}
	}

	for (size_t playerIndex = 0; playerIndex < PLAYER_COUNT; playerIndex++) {
		for (size_t characterIndex = 0; characterIndex < CHARACTER_COUNT; characterIndex++) {
			//we're going to break this pretty hard, so disabling for the moment while I swap things over.
			auto& activeCharacterData = GetActivePlayerData((uint8)playerIndex).characterData[characterIndex][ENTITY::MAIN];
			auto& queuedCharacterData = GetQueuedPlayerData((uint8)playerIndex).characterData[characterIndex][ENTITY::MAIN];

			auto& lastMaxMeleeWeaponCount = queuedCrimsonConfig.CachedSettings.lastMaxMeleeWeaponCount[playerIndex][characterIndex];
			auto& lastMaxRangedWeaponCount = queuedCrimsonConfig.CachedSettings.lastMaxRangedWeaponCount[playerIndex][characterIndex];
			auto& lastMaxMeleeWeaponCountVergil = queuedCrimsonConfig.CachedSettings.lastMaxMeleeWeaponCountVergil[playerIndex][characterIndex];
			auto& lastEquippedMeleeWeapons = queuedCrimsonConfig.CachedSettings.lastEquippedMeleeWeapons[playerIndex][characterIndex];
			auto& lastEquippedRangedWeapons = queuedCrimsonConfig.CachedSettings.lastEquippedRangedWeapons[playerIndex][characterIndex];
			auto& lastEquippedMeleeWeaponsVergil = queuedCrimsonConfig.CachedSettings.lastEquippedMeleeWeaponsVergil[playerIndex][characterIndex];

			// Caching lastMaxWeaponCounts and equippedWeapons for GUI usability and for maintaining the Weapon Progression System.
			if (activeCharacterData.character == CHARACTER::VERGIL) {
				if (activeCharacterData.meleeWeaponCount > 1) {
					lastMaxMeleeWeaponCountVergil = activeCharacterData.meleeWeaponCount;
					for (size_t i = 0; i < MELEE_WEAPON_COUNT_DANTE; i++) {
						lastEquippedMeleeWeaponsVergil[i] = activeCharacterData.meleeWeapons[i];
					}
				}
			}

			if (activeCharacterData.character == CHARACTER::VERGIL && activeCharacterData.meleeWeaponCount > WEAPON_COUNT_VERGIL)
				activeCharacterData.meleeWeaponCount = WEAPON_COUNT_VERGIL;
			if (queuedCharacterData.character == CHARACTER::VERGIL && queuedCharacterData.meleeWeaponCount > WEAPON_COUNT_VERGIL)
				queuedCharacterData.meleeWeaponCount = WEAPON_COUNT_VERGIL;

			if (activeCharacterData.character == CHARACTER::VERGIL && activeCharacterData.meleeWeaponCount == 0)
				activeCharacterData.meleeWeaponCount = 1;
			if (queuedCharacterData.character == CHARACTER::VERGIL && queuedCharacterData.meleeWeaponCount == 0)
				queuedCharacterData.meleeWeaponCount = 1;

			if (activeCharacterData.character != CHARACTER::DANTE) {
				break;
			}

			if (activeCharacterData.meleeWeaponCount > 1) {
				lastMaxMeleeWeaponCount = activeCharacterData.meleeWeaponCount;
				for (size_t i = 0; i < MELEE_WEAPON_COUNT_DANTE; i++) {
					lastEquippedMeleeWeapons[i] = activeCharacterData.meleeWeapons[i];
				}
			}

			if (activeCharacterData.rangedWeaponCount > 1) {
				lastMaxRangedWeaponCount = activeCharacterData.rangedWeaponCount;
				for (size_t i = 0; i < RANGED_WEAPON_COUNT_DANTE; i++) {
					lastEquippedRangedWeapons[i] = activeCharacterData.rangedWeapons[i];
				}
			}

			// Only update weaponCount when the unlocked quantity has changed
			// DEVIL ARMS
			if (weaponProgression.devilArmsUnlockedQtt != previousDevilArmUnlockedQtt) {

				if (g_scene == SCENE::GAME) {
					// If the player is in a mission, set the melee weapon count to the max unlocked quantity
					activeCharacterData.meleeWeaponCount = weaponProgression.devilArmsUnlockedQtt + 1;
					queuedCharacterData.meleeWeaponCount = weaponProgression.devilArmsUnlockedQtt + 1;
					lastMaxMeleeWeaponCount = weaponProgression.devilArmsUnlockedQtt + 1;
				} else {
					// If the player is not in a mission, set the melee weapon count to the last max melee weapon count
					if (lastMaxMeleeWeaponCount > weaponProgression.devilArmsUnlockedQtt + 1) {
						activeCharacterData.meleeWeaponCount = weaponProgression.devilArmsUnlockedQtt + 1;
						queuedCharacterData.meleeWeaponCount = weaponProgression.devilArmsUnlockedQtt + 1;
					} else {
						activeCharacterData.meleeWeaponCount = lastMaxMeleeWeaponCount;
						queuedCharacterData.meleeWeaponCount = lastMaxMeleeWeaponCount;
					}
				}

				// Replace invalid melee weapons
				for (size_t i = 0; i < activeCharacterData.meleeWeaponCount; ++i) {
					uint8_t equippedId = activeCharacterData.meleeWeapons[i];

					// If the equipped weapon is not in the unlocked list
					if (std::find(weaponProgression.meleeWeaponIds.begin(), weaponProgression.meleeWeaponIds.end(), equippedId) == weaponProgression.meleeWeaponIds.end()) {
						// Try to find a replacement weapon that is unlocked and not already equipped
						for (size_t j = 0; j < weaponProgression.meleeWeaponIds.size(); ++j) {
							uint8_t replacementId = weaponProgression.meleeWeaponIds[j];
							bool alreadyEquipped = false;

							// Skip if this replacement is already equipped
							for (size_t k = 0; k < activeCharacterData.meleeWeaponCount; ++k) {
								if (activeCharacterData.meleeWeapons[k] == replacementId) {
									alreadyEquipped = true;
									break;
								}
							}
							if (!alreadyEquipped) {
								activeCharacterData.meleeWeapons[i] = replacementId;
								queuedCharacterData.meleeWeapons[i] = replacementId;

								// Keep meleeWeaponNames in sync
								if (i < weaponProgression.meleeWeaponNames.size()) {
									weaponProgression.meleeWeaponNames[i] = CrimsonUtil::GetWeaponNameById(replacementId); // j matches unlocked ID
								} else {
									// Pad the vector to make space if needed
									while (weaponProgression.meleeWeaponNames.size() <= i)
										weaponProgression.meleeWeaponNames.push_back("");
									weaponProgression.meleeWeaponNames[i] = CrimsonUtil::GetWeaponNameById(replacementId);
								}
								break;
							}
						}
					}
				}
			}

			// Safety check: ensure count never becomes 0
			if (activeCharacterData.meleeWeaponCount == 0)
				activeCharacterData.meleeWeaponCount = 1;
			if (queuedCharacterData.meleeWeaponCount == 0)
				queuedCharacterData.meleeWeaponCount = 1;

			if (activeCharacterData.character == CHARACTER::DANTE && activeCharacterData.meleeWeaponCount > weaponProgression.devilArmsUnlockedQtt + 1)
				activeCharacterData.meleeWeaponCount = weaponProgression.devilArmsUnlockedQtt + 1;
			if (queuedCharacterData.character == CHARACTER::DANTE && queuedCharacterData.meleeWeaponCount > weaponProgression.devilArmsUnlockedQtt + 1)
				queuedCharacterData.meleeWeaponCount = weaponProgression.devilArmsUnlockedQtt + 1;
			

			// GUNS
			if (weaponProgression.gunsUnlockedQtt != previousGunsUnlockedQtt) {

				if (g_scene == SCENE::GAME) {
					// If the player is in a mission, set the melee weapon count to the max unlocked quantity
					activeCharacterData.rangedWeaponCount = weaponProgression.gunsUnlockedQtt + 1;
					queuedCharacterData.rangedWeaponCount = weaponProgression.gunsUnlockedQtt + 1;
					lastMaxRangedWeaponCount = weaponProgression.gunsUnlockedQtt + 1;
				} else {
					// If the player is not in a mission, set the melee weapon count to the last max melee weapon count
					if (lastMaxRangedWeaponCount > weaponProgression.gunsUnlockedQtt + 1) {
						activeCharacterData.rangedWeaponCount = weaponProgression.gunsUnlockedQtt + 1;
						queuedCharacterData.rangedWeaponCount = weaponProgression.gunsUnlockedQtt + 1;
					} else {
						activeCharacterData.rangedWeaponCount = lastMaxRangedWeaponCount;
						queuedCharacterData.rangedWeaponCount = lastMaxRangedWeaponCount;
					}
				}

				// Replace invalid melee weapons
				for (size_t i = 0; i < activeCharacterData.rangedWeaponCount; ++i) {
					uint8_t equippedId = activeCharacterData.rangedWeapons[i];

					// If the equipped weapon is not in the unlocked list
					if (std::find(weaponProgression.rangedWeaponIds.begin(), weaponProgression.rangedWeaponIds.end(), equippedId) == weaponProgression.rangedWeaponIds.end()) {
						// Try to find a replacement weapon that is unlocked and not already equipped
						for (size_t j = 0; j < weaponProgression.rangedWeaponIds.size(); ++j) {
							uint8_t replacementId = weaponProgression.rangedWeaponIds[j];
							bool alreadyEquipped = false;

							// Skip if this replacement is already equipped
							for (size_t k = 0; k < activeCharacterData.rangedWeaponCount; ++k) {
								if (activeCharacterData.rangedWeapons[k] == replacementId) {
									alreadyEquipped = true;
									break;
								}
							}
							if (!alreadyEquipped) {
								activeCharacterData.rangedWeapons[i] = replacementId;
								queuedCharacterData.rangedWeapons[i] = replacementId;

								// Keep meleeWeaponNames in sync
								if (i < weaponProgression.rangedWeaponNames.size()) {
									weaponProgression.rangedWeaponNames[i] = CrimsonUtil::GetWeaponNameById(replacementId); // j matches unlocked ID
								} else {
									// Pad the vector to make space if needed
									while (weaponProgression.rangedWeaponNames.size() <= i)
										weaponProgression.rangedWeaponNames.push_back("");
									weaponProgression.rangedWeaponNames[i] = CrimsonUtil::GetWeaponNameById(replacementId);
								}
								break;
							}
						}
					}
				}
			}

			if (activeCharacterData.character == CHARACTER::DANTE) {
				if (activeCharacterData.rangedWeaponCount == 0)
					activeCharacterData.rangedWeaponCount = 1;
				if (queuedCharacterData.rangedWeaponCount == 0)
					queuedCharacterData.rangedWeaponCount = 1;

				if (activeCharacterData.rangedWeaponCount > weaponProgression.gunsUnlockedQtt + 1)
					activeCharacterData.rangedWeaponCount = weaponProgression.gunsUnlockedQtt + 1;
				if (queuedCharacterData.rangedWeaponCount > weaponProgression.gunsUnlockedQtt + 1)
					queuedCharacterData.rangedWeaponCount = weaponProgression.gunsUnlockedQtt + 1;
			}
		}
	}
}

void FixM7DevilTriggerUnlocking() {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	if ((g_scene == SCENE::MISSION_RESULT && sessionData.mission == 8) || 
		(g_scene == SCENE::MISSION_START && sessionData.mission == 8)) {
		if (!sessionData.unlockDevilTrigger && sessionData.magicPoints == 0) {
			sessionData.unlockDevilTrigger = true;
			sessionData.magicPoints = 3000;
		}
	}
}

void ForceDifficultyController() {
	auto& forceDifficultyMode = activeCrimsonGameplay.Gameplay.ExtraDifficulty.forceDifficultyMode;
	static bool difficultySaved = false;
	static uint32 originalDifficulty;
	static bool originalOneHitKill = false;

	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	if (g_scene == SCENE::MISSION_START) {
		// Save original difficulty before game starts
		if (!difficultySaved) {
			originalDifficulty = sessionData.difficultyMode;
			originalOneHitKill = sessionData.oneHitKill;
			difficultySaved = true;
		}
	} else if (g_scene == SCENE::GAME) {
		if (forceDifficultyMode == DIFFICULTY_MODE::FORCE_DIFFICULTY_OFF) {
			return; 
		}
		// Apply forced difficulty
		if (sessionData.difficultyMode != forceDifficultyMode)
			if (forceDifficultyMode == DIFFICULTY_MODE::HEAVEN_OR_HELL) {
				forceDifficultyMode = DIFFICULTY_MODE::HARD;
				sessionData.difficultyMode = forceDifficultyMode;
				sessionData.oneHitKill = true;
			} else {
				sessionData.difficultyMode = forceDifficultyMode;
				sessionData.oneHitKill = originalOneHitKill;
			}
	} else if (g_scene == SCENE::MISSION_RESULT || g_scene == SCENE::MISSION_SELECT) {
		// Restore original difficulty
		if (difficultySaved) {
			sessionData.difficultyMode = originalDifficulty;
			sessionData.oneHitKill = originalOneHitKill;
			difficultySaved = false;
		}
	} 
}

void MultiplayerDamageScaling() {

	if (!activeCrimsonGameplay.Cheats.General.customDamage && 
		activeCrimsonGameplay.Gameplay.General.multiplayerDamageScaling
		&& activeConfig.Actor.enable) {

		if (activeConfig.Actor.playerCount == 2) {
			queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 0.7f;
			activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 0.7f;
		} else if (activeConfig.Actor.playerCount == 3) {
			queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 0.5f;
			activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 0.5f;
		} else if (activeConfig.Actor.playerCount == 4) {
			queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 0.4f;
			activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 0.4f;
		} else {
			queuedCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 1.0f;
			activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult = 1.0f;
		}
	}
}

bool GetGigapedeMoment() {
	//get event & nextevent
	if (!InGame())
		return false;
	auto pool_C90E10 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_C90E10 || !pool_C90E10[5]) {
		return false;
	}
	auto& eventData = *reinterpret_cast<CSceneGameMain*>(pool_C90E10[5]);

	auto pool_12959 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_12959 || !pool_12959[12]) {
		return false;
	}
	auto& nextEventData = *reinterpret_cast<NextEventData*>(pool_12959[12]);

	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	if (&sessionData == nullptr || &eventData == nullptr)
		return false;

	bool condition = false;
	condition = condition || (eventData.room == ROOM::GIANTWALKER_CHAMBER && sessionData.mission == 4);
	condition = condition || (eventData.room == ROOM::GIANTWALKER_REBORN && sessionData.mission == 18);
	return condition;
}

void ControlMenuFadeouts() {
	if (g_scene != SCENE::GAME) {
		CrimsonPatches::DisableScreenFadeOuts(activeCrimsonConfig.System.disableMenuFadeouts);
	}
	auto pool_C90E10 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_C90E10 || !pool_C90E10[5]) {
		return;
	}
	auto& eventData = *reinterpret_cast<CSceneGameMain*>(pool_C90E10[5]);

	if (g_scene == SCENE::GAME && 
		eventData.event != EVENT::STATUS &&
		eventData.event != EVENT::OPTIONS &&
		eventData.event != EVENT::SAVE) {
		CrimsonPatches::DisableScreenFadeOuts(false);
	}
	else {
		CrimsonPatches::DisableScreenFadeOuts(activeCrimsonConfig.System.disableMenuFadeouts);
	}
}

void CallGameplayFuncs() {
	// Here we will call gameplay functions that need to work for both CCS and Vanilla.

	if (activeConfig.Actor.enable) {
		ForEachSpawnedPlayerActor([&](PlayerActorData& playerActor, NewActorData&, uint8, uint8, uint8) {
			CrimsonGameplay::CalculateRotationTowardsEnemy(playerActor);
			// Once per frame, UpdateActorSpeed also runs per weapon and would drain the timers several times
			CrimsonGameplay::BackToForwardInputs(reinterpret_cast<byte8*>(&playerActor));
			CrimsonGameplay::VergilTrackSwordFormationBuffer(playerActor);
			CrimsonGameplay::TraceJdcInput(playerActor);
		});
		CharacterSwitchController();
	}
	else {
		PlayerActorData* playerActorDataPtr = GetVanillaPlayerActor();
		if (!playerActorDataPtr) {
			return;
		} 
		auto& playerActor = *playerActorDataPtr;
		CrimsonDetours::ToggleDisableDriveHold(false);
		CrimsonGameplay::CalculateRotationTowardsEnemy(playerActor);
		CrimsonGameplay::CalculateRotationTowardsEnemy(playerActor.cloneActorBaseAddr);
		CrimsonGameplay::VergilTrackSwordFormationBuffer(playerActor);
		CrimsonGameplay::TraceJdcInput(playerActor);
	}

	CrimsonDetours::FasterSummonedSwords(activeCrimsonGameplay.Gameplay.General.extramoves &&
		ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::SUMMON_SWORDS_LEVEL_4]);
	CrimsonDetours::SummonedSwordsFormationShortcuts(activeCrimsonGameplay.Gameplay.Vergil.swordFormationsShortcut >=
		SWORDFORMATIONSHORTCUT::ON);
	CrimsonDetours::StormSwordsDownedEnemyFix(activeCrimsonGameplay.Gameplay.Vergil.stormSwordsDownedEnemyFix);
}

namespace {

enum class VergilUnlockReconcileAction : uint8 {
	None,
	ClearReportedGameClear,
	ClearNoticeSeen,
};

constexpr VergilUnlockReconcileAction DecideVergilUnlockReconciliation(bool reportedGameClear, bool noticeSeen, bool nativeSystemLoaded, bool nativeVergilUnlocked) {
	if (reportedGameClear && noticeSeen && nativeSystemLoaded && nativeVergilUnlocked) {
		return VergilUnlockReconcileAction::ClearReportedGameClear;
	}
	if (!reportedGameClear && !nativeVergilUnlocked && noticeSeen) {
		return VergilUnlockReconcileAction::ClearNoticeSeen;
	}
	return VergilUnlockReconcileAction::None;
}

constexpr bool TestVergilUnlockReconciliation() {
	if (DecideVergilUnlockReconciliation(true, true, true, false) != VergilUnlockReconcileAction::None) return false;
	if (DecideVergilUnlockReconciliation(true, true, true, true) != VergilUnlockReconcileAction::ClearReportedGameClear) return false;
	if (DecideVergilUnlockReconciliation(false, true, true, false) != VergilUnlockReconcileAction::ClearNoticeSeen) return false;
	if (DecideVergilUnlockReconciliation(false, false, true, false) != VergilUnlockReconcileAction::None) return false;
	if (DecideVergilUnlockReconciliation(false, false, true, true) != VergilUnlockReconcileAction::None) return false;
	if (DecideVergilUnlockReconciliation(true, false, true, true) != VergilUnlockReconcileAction::None) return false;
	if (DecideVergilUnlockReconciliation(true, false, true, false) != VergilUnlockReconcileAction::None) return false;
	return DecideVergilUnlockReconciliation(true, true, false, true) == VergilUnlockReconcileAction::None;
}
static_assert(TestVergilUnlockReconciliation());

std::atomic<bool> s_vergilUnlockTitleReconciled{ false };

} // namespace

// Render thread, from GUI_Render once the title is up
void ReconcileVergilUnlockAtTitle() {
	if (s_vergilUnlockTitleReconciled.load(std::memory_order_acquire)) return;
	if (g_scene != SCENE::MAIN || !g_inMainMenu) return;

	auto& unlockFlags = *reinterpret_cast<uint8*>(appBaseAddr + 0x564595);
	constexpr uint8 vergilUnlockBit = 0x10;
	const bool systemLoaded = *reinterpret_cast<uint8*>(appBaseAddr + 0x56458C) != 0;
	const auto& onboarding = activeCrimsonConfig.Onboarding;
	const auto decision = DecideVergilUnlockReconciliation(
		onboarding.reportedGameClear,
		onboarding.darkslayerUnlockNoticeSeen,
		systemLoaded,
		(unlockFlags & vergilUnlockBit) != 0);

	if (decision == VergilUnlockReconcileAction::ClearReportedGameClear) {
		activeCrimsonConfig.Onboarding.reportedGameClear = false;
		queuedCrimsonConfig.Onboarding.reportedGameClear = false;
		SaveConfig();
	} else if (decision == VergilUnlockReconcileAction::ClearNoticeSeen) {
		activeCrimsonConfig.Onboarding.darkslayerUnlockNoticeSeen = false;
		queuedCrimsonConfig.Onboarding.darkslayerUnlockNoticeSeen = false;
		SaveConfig();
	}

	s_vergilUnlockTitleReconciled.store(true, std::memory_order_release);
}

void TriggerOnTickFuncs() {
	// These functions run OnTick globally (in game and in menus) through Game Thread

	// Reapply the onboarding grant once the title boundary has reconciled it with the native save.
	auto& unlockFlags = *reinterpret_cast<uint8*>(appBaseAddr + 0x564595);
	constexpr uint8 vergilUnlockBit = 0x10;
	if (s_vergilUnlockTitleReconciled.load(std::memory_order_acquire) &&
		activeCrimsonConfig.Onboarding.reportedGameClear &&
		!(unlockFlags & vergilUnlockBit)) {
		unlockFlags |= vergilUnlockBit;
	}
	g_VergilUnlocked = (unlockFlags & vergilUnlockBit) != 0;

	CallGameplayFuncs();
	CrimsonFX::UpdateDoppelgangerFlux();
	ForceDifficultyController();
	MultiplayerDamageScaling();
	ControlMenuFadeouts();
	ReloadHUDController();
	CrimsonPatches::DanteQuickGrapple(activeCrimsonGameplay.Gameplay.Dante.quickGrapple);
	CrimsonHighFPSFixes::ClothPhysicsFixesController();
	bool gigapedemoment = GetGigapedeMoment();
	CrimsonHighFPSFixes::LookAtBossCamFixes(!gigapedemoment);
	CrimsonOnTick::InCreditsDetection();
	CrimsonOnTick::WeaponProgressionTracking();
	CrimsonOnTick::PreparePlayersDataBeforeSpawn();
	CrimsonOnTick::FixM7DevilTriggerUnlocking();
	CrimsonDetours::ToggleDMC4LockOnDirection(activeCrimsonGameplay.Gameplay.General.dmc4LockOnDirection);
	CrimsonDetours::ToggleHoldToCrazyCombo(activeCrimsonGameplay.Gameplay.General.holdToCrazyCombo);
	CrimsonDetours::ToggleEnsureAirRisingDragonLaunch(activeConfig.Actor.enable && 
		ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::BEOWULF_RISING_DRAGON_AIR] && 
		activeCrimsonGameplay.Gameplay.General.extramoves);
	CrimsonDetours::ToggleAdjustAirRisingDragonLaunchHeight(activeConfig.Actor.enable &&
		ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::BEOWULF_RISING_DRAGON_AIR] &&
		activeCrimsonGameplay.Gameplay.General.extramoves);
	CrimsonDetours::AdjustAirWhirlwindLaunchHeight(activeConfig.Actor.enable &&
		ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::AGNI_RUDRA_WHIRLWIND_AIR] &&
		activeCrimsonGameplay.Gameplay.General.extramoves);
	CrimsonOnTick::UpdateMainPlayerMotionArchives();
 	CrimsonOnTick::TrackMissionStyleLevels();
 	CrimsonOnTick::TrackMultiplayerStylishPts();
	HUD_SyncVanillaStyleMeters();
	HUD_SyncWeaponHUDVisibility();
	CrimsonGameModes::TrackGameMode();
	CrimsonGameModes::TrackCheats();
	CrimsonGameModes::TrackMissionResultGameMode();
    CrimsonOnTick::CrimsonMissionClearSong();
	//Not ready yet.
	//CrimsonOnTick::ManageDeathScreen();
	CrimsonOnTick::DivinityStatueSong();
	CrimsonOnTick::CameraShakeController();
	CrimsonPatches::MenuScrollTapSpeedFix(true);
	CrimsonSDL::CheckAndOpenControllers();
	CrimsonSDL::UpdateJoysticks();
	CrimsonVibration::Tick();
	Sound::UpdateVolumeTransition();
	CrimsonMusicSwitcher::OnTick();
}


void ToggleOnTickFuncs(bool enable) {
	using namespace Utility;
	static bool run = false;
	// If the function has already run in the current state, return early
	if (run == enable) {
		return;
	}

	// We detour here for the call since this instruct gets triggered every frame and we can use it to call our stuff
	// dmc3.exe+4F23B - 69 C8 40 7E 05 00        - imul ecx,eax,00057E40 { 360000 }
	//dmc3.exe + 4F24F - 89 05 3B 53 51 00 - mov[dmc3.exe + 564590], eax{ Playtime increment }
	static std::unique_ptr<Utility::Detour_t> PlaytimeOnTickHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x4F23B, &PlaytimeOnTickDetour, 6);
	g_PlaytimeOnTick_ReturnAddr = PlaytimeOnTickHook->GetReturnAddress();
	g_PlaytimeOnTickMovAddr = (uintptr_t)appBaseAddr + 0x564590;
	g_TriggerOnTickFuncsCall = &TriggerOnTickFuncs;
	PlaytimeOnTickHook->Toggle(enable);

	run = enable;
}
}