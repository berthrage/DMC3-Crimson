// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <thread>
#include <atomic>
#include <chrono>
#include <bit>
#include <algorithm>
#include <math.h>
#include <cmath>
#include <limits>
#include <cstring>
#include "../ThirdParty/glm/glm.hpp"
#include "../ThirdParty/ImGui/imgui.h"
#include <ctime>
#include <iostream>
#include <cstdio>
#include "Utility/Detour.hpp"
#include "DebugDrawDX11.hpp"
#define DEBUG_DRAW_EXPLICIT_CONTEXT
#include "debug_draw.hpp"
#include "DMC3Input.hpp"
#include "File.hpp"
#include "Internal.hpp"
#include "ActorBase.hpp"
#include "Actor.hpp"

// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include "CrimsonGameplay.hpp"
#include "Core/Core.hpp"
#include "Memory.hpp"
#include "Model.hpp"
#include "ActorRelocations.hpp"
#include "Config.hpp"
#include "CrimsonProgression.hpp"
#include "Global.hpp"
#include "HUD.hpp"
#include "Sound.hpp"
#include "SoundRelocations.hpp"
#include "Speed.hpp"
#include "Vars.hpp"
#include "Core/Macros.h"
#include <deque>
#include <unordered_map>
#include "Training.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonSDL.hpp"
#include "CrimsonPatches.hpp"
#include "CrimsonTimers.hpp"
#include "CrimsonUtil.hpp"
#include "CrimsonEfk.hpp"
#include "CrimsonEfkPreload.hpp"
#include "CrimsonFX.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonRevive.hpp"
#include "CrimsonAnimation.hpp"
#include "CrimsonYamato.hpp"
#include "CrimsonShootingStar.hpp"
#include "CrimsonAerialTweaks.hpp"
#include "CrimsonOnTick.hpp"
#include "CrimsonGUI.hpp"

extern "C" bool g_ConsecutiveDirectionalMoves_Full;
extern "C" bool g_ConsecutiveDirectionalMoves_Bypassed;

namespace CrimsonGameplay {

bool IsActiveCharacterActor(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!activeConfig.Actor.enable) { // If Vanilla Mode is on instead of CCS, then we don't have to check for active actors.
		return true;
	}
	auto& newActorData = GetNewActorData(actorData.newPlayerIndex, actorData.newCharacterIndex, actorData.newEntityIndex);
	if (actorData.newIsClone && newActorData.visibility == 2) { // If you're a clone and invisible, you can't be an active character.
		return false;
	}
	auto& playerData = GetPlayerData(actorData.newPlayerIndex);
	if (actorData.newIsClone) {
		auto& mainActorDataRef = GetNewActorData(actorData.newPlayerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (mainActorDataRef.baseAddr) {
			auto& mainActorData = *reinterpret_cast<PlayerActorData*>(mainActorDataRef.baseAddr);
			if (mainActorData.doppelganger) {
				return true;
			}
		}
	}
	return (actorData.newCharacterIndex == playerData.activeCharacterIndex);
}

template <typename T> uint8 GetNextMeleeAction(T& activeActorData, T& actorData) {
	uint8 action = 0;

	auto& gamepad = GetGamepad(actorData.newGamepad);

	auto tiltDirection = GetRelativeTiltDirection(actorData);

	auto inAir = (activeActorData.state & STATE::IN_AIR);

	auto lockOn = (gamepad.buttons[0] & GetBinding(BINDING::LOCK_ON));

	switch (actorData.character) {
	case CHARACTER::DANTE: {
		using namespace ACTION_DANTE;

		// @Todo: Use GetMeleeWeapon.
		auto weapon = actorData.newWeapons[actorData.meleeWeaponIndex];

		switch (weapon) {
		case WEAPON::REBELLION: {
			if (inAir) {
				action = REBELLION_HELM_BREAKER;
			}
			else {
				action = REBELLION_COMBO_1_PART_1;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = REBELLION_STINGER_LEVEL_2;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = REBELLION_HIGH_TIME;
					}
				}
			}

			break;
		}
		case WEAPON::CERBERUS: {
			if (inAir) {
				action = CERBERUS_SWING;
			}
			else {
				action = CERBERUS_COMBO_1_PART_1;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = CERBERUS_REVOLVER_LEVEL_2;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = CERBERUS_WINDMILL;
					}
				}
			}

			break;
		}
		case WEAPON::AGNI_RUDRA: {
			if (inAir) {
				action = AGNI_RUDRA_AERIAL_CROSS;
			}
			else {
				action = AGNI_RUDRA_COMBO_1_PART_1;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = AGNI_RUDRA_JET_STREAM_LEVEL_3;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = AGNI_RUDRA_WHIRLWIND;
					}
				}
			}

			break;
		}
		case WEAPON::NEVAN: {
			if (inAir) {
				action = NEVAN_AIR_PLAY;
			}
			else {
				action = NEVAN_TUNE_UP;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = NEVAN_REVERB_SHOCK_LEVEL_2;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = NEVAN_BAT_RIFT_LEVEL_1;
					}
				}
			}

			break;
		}
		case WEAPON::BEOWULF_DANTE: {
			if (inAir) {
				action = BEOWULF_KILLER_BEE;
			}
			else {
				action = BEOWULF_COMBO_1_PART_1;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = BEOWULF_STRAIGHT_LEVEL_2;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = BEOWULF_RISING_DRAGON;
					}
				}
			}

			break;
		}
		}

		break;
	}
	case CHARACTER::VERGIL: {
		using namespace ACTION_VERGIL;

		// @Todo: Use GetMeleeWeapon.
		auto weapon = actorData.newWeapons[actorData.activeMeleeWeaponIndex];

		switch (weapon) {
		case WEAPON::YAMATO_VERGIL: {
			if (inAir) {
				action = YAMATO_AERIAL_RAVE_PART_1;
			}
			else {
				action = YAMATO_COMBO_PART_1;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = YAMATO_RAPID_SLASH_LEVEL_2;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = YAMATO_UPPER_SLASH_PART_1;
					}
				}
			}

			break;
		}
		case WEAPON::BEOWULF_VERGIL: {
			if (inAir) {
				action = BEOWULF_STARFALL_LEVEL_2;
			}
			else {
				action = BEOWULF_COMBO_PART_1;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = BEOWULF_LUNAR_PHASE_LEVEL_2;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = BEOWULF_RISING_SUN;
					}
				}
			}

			break;
		}
		case WEAPON::YAMATO_FORCE_EDGE: {
			if (inAir) {
				action = YAMATO_FORCE_EDGE_HELM_BREAKER_LEVEL_2;
			}
			else {
				action = YAMATO_FORCE_EDGE_COMBO_PART_1;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = YAMATO_FORCE_EDGE_STINGER_LEVEL_2;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = YAMATO_FORCE_EDGE_HIGH_TIME;
					}
				}
			}

			break;
		}
		}

		break;
	}
	}

	return action;
}

uint8 GetNextMeleeAction(
	CharacterData& activeCharacterData, NewActorData& activeNewActorData, CharacterData& characterData, NewActorData& newActorData) {
	if (!((activeCharacterData.character < CHARACTER::MAX) && (characterData.character < CHARACTER::MAX))) {
		return 0;
	}

	if (!activeNewActorData.baseAddr) {
		return 0;
	}
	auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
	if (!newActorData.baseAddr) {
		return 0;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

	return GetNextMeleeAction(activeActorData, actorData);
}

template <typename T> void SetNextMeleeAction(T& activeActorData, T& actorData) {
	auto action = GetNextMeleeAction(activeActorData, actorData);

	if (action > 0) {
		actorData.bufferedAction = action;
	}
}

void SetNextMeleeAction(
	CharacterData& activeCharacterData, NewActorData& activeNewActorData, CharacterData& characterData, NewActorData& newActorData) {
	if (!((activeCharacterData.character < CHARACTER::MAX) && (characterData.character < CHARACTER::MAX))) {
		return;
	}

	if (!activeNewActorData.baseAddr) {
		return;
	}
	auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
	if (!newActorData.baseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

	return SetNextMeleeAction(activeActorData, actorData);
}

template <typename T> uint8 GetNextStyleAction(T& activeActorData, T& actorData) {
	uint8 action = 0;

	auto& gamepad = GetGamepad(actorData.newGamepad);

	auto tiltDirection = GetRelativeTiltDirection(actorData);

	auto inAir = (activeActorData.state & STATE::IN_AIR);

	auto lockOn = (gamepad.buttons[0] & GetBinding(BINDING::LOCK_ON));

	if (actorData.character != CHARACTER::DANTE) {
		return 0;
	}

	using namespace ACTION_DANTE;

	if (actorData.style == STYLE::SWORDMASTER) {
		// @Todo: Use GetMeleeWeapon.
		auto weapon = actorData.newWeapons[actorData.meleeWeaponIndex];

		switch (weapon) {
		case WEAPON::REBELLION: {
			if (inAir) {
				action = REBELLION_AERIAL_RAVE_PART_1;
			}
			else {
				action = REBELLION_PROP;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = REBELLION_SWORD_PIERCE;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = REBELLION_DANCE_MACABRE_PART_1;
					}
				}
			}

			break;
		}
		case WEAPON::CERBERUS: {
			if (inAir) {
				action = CERBERUS_FLICKER;
			}
			else {
				action = CERBERUS_AIR_FLICKER;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = CERBERUS_CRYSTAL;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = CERBERUS_ICE_AGE;
					}
				}
			}

			break;
		}
		case WEAPON::AGNI_RUDRA: {
			if (inAir) {
				action = AGNI_RUDRA_SKY_DANCE_PART_1;
			}
			else {
				action = AGNI_RUDRA_CROSSED_SWORDS;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = AGNI_RUDRA_CRAWLER;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = AGNI_RUDRA_TWISTER;
					}
				}
			}

			break;
		}
		case WEAPON::NEVAN: {
			if (inAir) {
				action = NEVAN_AIR_SLASH_PART_1;
			}
			else {
				action = NEVAN_SLASH;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = NEVAN_FEEDBACK;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = NEVAN_DISTORTION;
					}
				}
			}

			break;
		}
		case WEAPON::BEOWULF_DANTE: {
			if (inAir) {
				action = BEOWULF_THE_HAMMER;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = BEOWULF_AIR_VOLCANO;
					}
				}
			}
			else {
				action = BEOWULF_ZODIAC;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = BEOWULF_VOLCANO;
					}
					else if (tiltDirection == TILT_DIRECTION::DOWN) {
						action = BEOWULF_REAL_IMPACT;
					}
				}
			}

			break;
		}
		}
	}
	else if (actorData.style == STYLE::GUNSLINGER) {
		// @Todo: Use GetRangedWeapon.
		auto weapon = actorData.newWeapons[actorData.rangedWeaponIndex];

		switch (weapon) {
		case WEAPON::EBONY_IVORY: {
			if (inAir) {
				action = EBONY_IVORY_RAIN_STORM;
			}
			else {
				action = EBONY_IVORY_TWOSOME_TIME;
			}

			break;
		}
		case WEAPON::SHOTGUN: {
			if (inAir) {
				action = SHOTGUN_AIR_FIREWORKS;
			}
			else {
				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = SHOTGUN_GUN_STINGER;
					}

					if (tiltDirection == TILT_DIRECTION::DOWN &&
						(activeCrimsonGameplay.Gameplay.General.extramoves && 
							ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::GUNSLINGER_MODDED_MOVES])) {
						action = SHOTGUN_POINT_BLANK;
					}
				}
				else {
					action = SHOTGUN_FIREWORKS;
				}
			}

			break;
		}
		case WEAPON::ARTEMIS: {
			if (inAir) {
				action = ARTEMIS_AIR_MULTI_LOCK_SHOT;
			}
			else {
				action = ARTEMIS_MULTI_LOCK_SHOT;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = ARTEMIS_SPHERE;
					}
				}
			}

			break;
		}
		case WEAPON::SPIRAL: {
			if (inAir) {
				action = 0;
			}
			else {
				action = SPIRAL_TRICK_SHOT;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = SPIRAL_SNIPER;
					}
				}
			}

			break;
		}
		case WEAPON::KALINA_ANN: {
			if (inAir) {
				action = 0;
			}
			else {
				action = KALINA_ANN_HYSTERIC;

				if (lockOn) {
					if (tiltDirection == TILT_DIRECTION::UP) {
						action = KALINA_ANN_GRAPPLE;
					}
				}
			}

			break;
		}
		}
	}
	else if (actorData.style == STYLE::TRICKSTER) {
		if (inAir) {

			action = TRICKSTER_SKY_STAR;

			if (lockOn) {

				if (tiltDirection == TILT_DIRECTION::UP) {
					action = TRICKSTER_AIR_TRICK;
				}
			}
		}
		else {
			if (lockOn) {
				if (tiltDirection == TILT_DIRECTION::UP) {
					action = TRICKSTER_AIR_TRICK;
				}
			}
		}

	}
	else if (actorData.style == STYLE::ROYALGUARD) {
		if (inAir) {

			if ((!(lockOn && tiltDirection == TILT_DIRECTION::UP))) {
				action = ROYAL_AIR_BLOCK;
			}

		}
		else {
			if ((!(lockOn && tiltDirection == TILT_DIRECTION::UP)) && (!(lockOn && tiltDirection == TILT_DIRECTION::DOWN))) {
				action = ROYAL_BLOCK;
			}
		}
	}


	return action;
}

uint8 GetNextStyleAction(
	CharacterData& activeCharacterData, NewActorData& activeNewActorData, CharacterData& characterData, NewActorData& newActorData) {
	if (!((activeCharacterData.character < CHARACTER::MAX) && (characterData.character < CHARACTER::MAX))) {
		return 0;
	}

	if (!activeNewActorData.baseAddr) {
		return 0;
	}
	auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
	if (!newActorData.baseAddr) {
		return 0;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

	return GetNextStyleAction(activeActorData, actorData);
}

template <typename T> void SetNextStyleAction(T& activeActorData, T& actorData) {
	auto action = GetNextStyleAction(activeActorData, actorData);

	if (action > 0) {
		actorData.bufferedAction = action;
	}
}

void SetNextStyleAction(
	CharacterData& activeCharacterData, NewActorData& activeNewActorData, CharacterData& characterData, NewActorData& newActorData) {
	if (!((activeCharacterData.character < CHARACTER::MAX) && (characterData.character < CHARACTER::MAX))) {
		return;
	}

	if (!activeNewActorData.baseAddr) {
		return;
	}
	auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
	if (!newActorData.baseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

	return SetNextStyleAction(activeActorData, actorData);
}



#pragma region CrimsonPlayers

void UpdateCrimsonPlayerData() {
    // crimsonPlayer data has a lot of copies from ActorData, we're using this so we can more easily access data from Actors
    // globally. It also serves to create new player data outside of DDMK legacy stuff or DMC3 itself (like Action/Anim Timers, or Mirage Gauge). 
    // Please note that assigning new values to crimsonPlayer directly might have no effect 
    // (you still need to call ActorData to change hit points, for exemple).
    // This function here and PreparePlayersDataBeforeSpawn() from CrimsonOnTick is also important to preserve Players Data in between rooms. - Mia

	old_for_all(uint8, playerIndex, PLAYER_COUNT) {
		auto& playerData = GetPlayerData(playerIndex);

		// auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

		auto& newActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, 0);
		auto actorBaseAddr = newActorData.baseAddr;

		if (!actorBaseAddr) {
			continue;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
		auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr);
		auto pool_10371 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
		if (!pool_10371 || !pool_10371[8]) {
			return;
		}
		auto& eventData = *reinterpret_cast<EventData*>(pool_10371[8]);
        auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
       

		auto& gamepad = GetGamepad(actorData.newGamepad);
		auto tiltDirection = GetRelativeTiltDirection(actorData);
		auto inAir = (actorData.state & STATE::IN_AIR);
		auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));

		crimsonPlayer[playerIndex].playerPtr = (uintptr_t)actorData.baseAddr;
		crimsonPlayer[playerIndex].action = actorData.action;
		crimsonPlayer[playerIndex].event = actorData.eventData[0].event;
		crimsonPlayer[playerIndex].lastEvent = actorData.eventData[0].lastEvent;
		crimsonPlayer[playerIndex].state = actorData.state;
		crimsonPlayer[playerIndex].lastState = actorData.lastState;
		crimsonPlayer[playerIndex].motion = actorData.motionData[0].index;
		crimsonPlayer[playerIndex].character = actorData.character;
		crimsonPlayer[playerIndex].gamepad = gamepad;
		crimsonPlayer[playerIndex].tiltDirection = tiltDirection;
		crimsonPlayer[playerIndex].lockOn = lockOn;
		crimsonPlayer[playerIndex].speed = actorData.speed;
        if (eventData.event != EVENT::DEATH) {
            crimsonPlayer[playerIndex].hitPoints = actorData.hitPoints;
			crimsonPlayer[playerIndex].style = actorData.style;
			crimsonPlayer[playerIndex].maxHitPoints = actorData.maxHitPoints;
			crimsonPlayer[playerIndex].magicPoints = actorData.magicPoints;
			crimsonPlayer[playerIndex].maxMagicPoints = actorData.maxMagicPoints;
        }
        else {
            actorData.hitPoints = sessionData.hitPoints;
            crimsonPlayer[playerIndex].hitPoints = sessionData.hitPoints;
        }
        crimsonPlayer[playerIndex].actorMode = actorData.mode;
        crimsonPlayer[playerIndex].royalguardReleaseDamage = actorData.royalguardReleaseDamage;
        if (eventData.event == EVENT::MAIN && actorData.dtExplosionCharge > 300 && g_inGameDelayed) {
            crimsonPlayer[playerIndex].dtExplosionCharge = actorData.dtExplosionCharge;
        }
        
        crimsonPlayer[playerIndex].styleData.rank = actorData.styleData.rank;
        crimsonPlayer[playerIndex].styleData.meter = actorData.styleData.meter;
        crimsonPlayer[playerIndex].styleData.quotient = actorData.styleData.quotient;
        crimsonPlayer[playerIndex].styleData.dividend = actorData.styleData.dividend;
        crimsonPlayer[playerIndex].styleData.divisor = actorData.styleData.divisor;

		crimsonPlayer[playerIndex].horizontalPull = actorData.horizontalPull;

		if (actorData.character == CHARACTER::DANTE || actorData.character == CHARACTER::VERGIL) {
			crimsonPlayer[playerIndex].clonePtr = (uintptr_t)actorData.cloneActorBaseAddr;
			crimsonPlayer[playerIndex].actionClone = cloneActorData.action;
			crimsonPlayer[playerIndex].lastActionClone = cloneActorData.lastAction;
			crimsonPlayer[playerIndex].motionClone = cloneActorData.motionData[0].index;
			crimsonPlayer[playerIndex].eventClone = cloneActorData.eventData[0].event;
			crimsonPlayer[playerIndex].lastEventClone = cloneActorData.eventData[0].lastEvent;
			crimsonPlayer[playerIndex].stateClone = cloneActorData.state;
			crimsonPlayer[playerIndex].lastStateClone = cloneActorData.lastState;
			crimsonPlayer[playerIndex].speedClone = cloneActorData.speed;
			crimsonPlayer[playerIndex].horizontalPullClone = cloneActorData.horizontalPull;
		}
	}
}

#pragma endregion


#pragma region Cancels

void StoreAirCounts(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto& storedAirCounts = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].storedAirCounts : crimsonPlayer[playerIndex].storedAirCountsClone;
	auto& airCounts = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].airCounts : crimsonPlayer[playerIndex].airCountsClone;

	storedAirCounts.trickUp = actorData.newTrickUpCount;
	storedAirCounts.skyStar = actorData.newSkyStarCount;
	storedAirCounts.airHike = actorData.newAirHikeCount;
	storedAirCounts.airTornado = airCounts.airTornado;
	storedAirCounts.airSwordAttack = actorData.airSwordAttackCount;
	storedAirCounts.airGunAttack = actorData.airGunAttackCount;
}

void AirCancelCountsTracker(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;
    auto& storedAirCounts = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].storedAirCounts : crimsonPlayer[playerIndex].storedAirCountsClone;
	auto& airCounts = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].airCounts : crimsonPlayer[playerIndex].airCountsClone;

    // This restores player counts back to what they were before the Royal Cancel
    storedAirCounts.cancelTrackerRunning = true;
    std::this_thread::sleep_for(std::chrono::milliseconds(20));

    actorData.newTrickUpCount = storedAirCounts.trickUp;
    actorData.newSkyStarCount = storedAirCounts.skyStar;
    actorData.newAirHikeCount = storedAirCounts.airHike;
	airCounts.airTornado = storedAirCounts.airTornado;
	actorData.airSwordAttackCount = storedAirCounts.airSwordAttack;
	actorData.airGunAttackCount = storedAirCounts.airGunAttack;

    storedAirCounts.cancelTrackerRunning = false;
}

void StoreAirCountsVergil(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto& storedAirCounts = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].storedAirCounts : crimsonPlayer[playerIndex].storedAirCountsClone;
	auto& airCounts = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].airCounts : crimsonPlayer[playerIndex].airCountsClone;

	storedAirCounts.trickUp = actorData.newTrickUpCount;
	storedAirCounts.trickDown = actorData.newTrickDownCount;
	storedAirCounts.airTrick = actorData.newAirTrickCount;
	storedAirCounts.airRisingSun = actorData.newAirRisingSunCount;
}

void AirCancelCountsTrackerVergil(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto& storedAirCounts = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].storedAirCounts : crimsonPlayer[playerIndex].storedAirCountsClone;
	auto& airCounts = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].airCounts : crimsonPlayer[playerIndex].airCountsClone;

	// This restores player counts back to what they were before the Royal Cancel
	storedAirCounts.cancelTrackerRunning = true;
	std::this_thread::sleep_for(std::chrono::milliseconds(20));


	actorData.newTrickUpCount = storedAirCounts.trickUp;
	actorData.newTrickDownCount = storedAirCounts.trickDown;
	actorData.newAirTrickCount = storedAirCounts.airTrick;
	actorData.newAirRisingSunCount = storedAirCounts.airRisingSun;
	
	storedAirCounts.cancelTrackerRunning = false;
}

void FixAirStingerCancelTime(byte8* actorBaseAddr) {
	using namespace ACTION_DANTE;
	using namespace ACTION_VERGIL;
	if (!actorBaseAddr) return;
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
   if (!IsActiveCharacterActor(actorData)) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
	auto& storedAirCounts = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].storedAirCounts : crimsonPlayer[playerIndex].storedAirCountsClone;
	auto& airCounts = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].airCounts : crimsonPlayer[playerIndex].airCountsClone;

    if (actorData.character == CHARACTER::DANTE) {
		if ((actorData.action == REBELLION_STINGER_LEVEL_2 || actorData.action == REBELLION_STINGER_LEVEL_1) && actorData.state & STATE::IN_AIR && actionTimer > 0.4f
			&& !storedAirCounts.cancelTrackerRunning) {

			storedAirCounts.trickUp = actorData.newTrickUpCount;
			storedAirCounts.skyStar = actorData.newSkyStarCount;
			storedAirCounts.airHike = actorData.newAirHikeCount;
            storedAirCounts.airTornado = airCounts.airTornado;

			actorData.action = ROYAL_AIR_BLOCK;

			std::thread aircountstracker(AirCancelCountsTracker, actorBaseAddr);
			aircountstracker.detach();
		}
        else {

        }
    }
    else if (actorData.character == CHARACTER::VERGIL) {
		if ((actorData.action == YAMATO_FORCE_EDGE_STINGER_LEVEL_2 || actorData.action == YAMATO_FORCE_EDGE_STINGER_LEVEL_1) && actorData.state & STATE::IN_AIR && actionTimer > 0.4f
			&& !storedAirCounts.cancelTrackerRunning) {

			storedAirCounts.trickUp = actorData.newTrickUpCount;
			storedAirCounts.skyStar = actorData.newSkyStarCount;
			storedAirCounts.airHike = actorData.newAirHikeCount;
            storedAirCounts.airTornado = airCounts.airTornado;

			actorData.action = ROYAL_AIR_BLOCK;

			std::thread aircountstracker(AirCancelCountsTracker, actorBaseAddr);
			aircountstracker.detach();
		}
    }
}

void DanteStingerInputCrazyCombo(byte8* actorBaseAddr) {
	using namespace ACTION_DANTE;
	if (!actorBaseAddr) return;
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;

	auto playerIndex = actorData.newPlayerIndex; // simply using actorData.newPlayerIndex also works here.
	auto entityIndex = actorData.newEntityIndex;

	auto tiltDirection = GetRelativeTiltDirection(actorData);

	auto& gamepad = GetGamepad(actorData.newGamepad);

	// if the player ptr we fetched is a Clone then we use action/animTimers Clone, if not then use the normal ones instead.
	auto actionTimer =
		(entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
	auto animTimer =
		(entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].motionTimer : crimsonPlayer[playerIndex].motionTimerClone;
	auto motionIndex = actorData.motionData[0].index;
	// --- Melee button hold timer ---
	auto& stingerInput = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].stingerInput : 
		crimsonPlayer[playerIndex].stingerInputClone;
	bool meleeDown = (gamepad.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) != 0;

	if (meleeDown) {
		stingerInput.meleeButtonHold += CrimsonClock::DeltaTime();
	}
	else {
		stingerInput.meleeButtonHold = 0.0f;
	}

	if (actorData.action == REBELLION_STINGER_LEVEL_1 ||
		actorData.action == REBELLION_STINGER_LEVEL_2) {
		if (!meleeDown && actionTimer > 0.05f) { // Short grace period
			stingerInput.meleeReleasedStinger = true;
		}
	}
	else if (actionTimer <= 0.0f) {
		stingerInput.meleeReleasedStinger = false;
	}
}

void ImprovedCancelsRoyalguardController(byte8* actorBaseAddr) {
    using namespace ACTION_DANTE;
    using namespace ACTION_VERGIL;
    using namespace NEXT_ACTION_REQUEST_POLICY;

    // This used to be Reset Permissions Controller, which we'll now use for Improved Cancels (Royalguard) - Berthrage

    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::DANTE) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto& playerData = GetPlayerData(playerIndex);

	if (actorData.newCharacterIndex != playerData.activeCharacterIndex) {
		return;
	}

    auto& gamepad = GetGamepad(actorData.newGamepad);

    auto tiltDirection = GetRelativeTiltDirection(actorData);

    auto inAir = (actorData.state & STATE::IN_AIR);

    auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));
    auto& actionTimer = (actorData.newEntityIndex == 0) ? 
        crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
	auto& motionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer : 
		crimsonPlayer[playerIndex].motionTimerClone;
	auto& eAndIShotTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].eAndIShotTimer :
		crimsonPlayer[playerIndex].eAndIShotTimerClone;
	auto& trickDashTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].trickDashTimer :
		crimsonPlayer[playerIndex].trickDashTimerClone;
	auto& actorCancels = (actorData.newEntityIndex == 0) ?
		crimsonPlayer[playerIndex].cancels : crimsonPlayer[playerIndex].cancelsClone;
    auto& storedAirCounts = (actorData.newEntityIndex == 0) ? 
        crimsonPlayer[playerIndex].storedAirCounts : crimsonPlayer[playerIndex].storedAirCountsClone;
	auto& airCounts = (actorData.newEntityIndex == 0) ?
		crimsonPlayer[playerIndex].airCounts : crimsonPlayer[playerIndex].airCountsClone;

	if ((actorData.action == CERBERUS_REVOLVER_LEVEL_1 || actorData.action == CERBERUS_REVOLVER_LEVEL_2) && actorCancels.revolverTimer < 1.1f) {
		if (inAir) {
			actorCancels.revolverTimerRunning = true;
		} else {
			actorCancels.revolverTimerRunning = false;
		}
	} else {
		actorCancels.revolverTimerRunning = false;
	}

    bool inCancellableBasicRebellion = (actorData.action == REBELLION_COMBO_1_PART_1 || actorData.action == REBELLION_COMBO_1_PART_1 ||
        actorData.action == REBELLION_COMBO_1_PART_1 || actorData.action == REBELLION_COMBO_1_PART_2 ||
        actorData.action == REBELLION_COMBO_1_PART_3 || actorData.action == REBELLION_COMBO_2_PART_2 ||
        actorData.action == REBELLION_COMBO_2_PART_3 || actorData.action == REBELLION_PROP || actorData.action == REBELLION_SHREDDER ||
		actorData.action == REBELLION_DRIVE_1 || actorData.action == REBELLION_DRIVE_2 || actorData.action == REBELLION_DANCE_MACABRE_PART_1 || actorData.action == REBELLION_DANCE_MACABRE_PART_2 ||
		actorData.action == REBELLION_DANCE_MACABRE_PART_3 || actorData.action == REBELLION_DANCE_MACABRE_PART_4 ||
		actorData.action == REBELLION_DANCE_MACABRE_PART_5 || actorData.action == REBELLION_DANCE_MACABRE_PART_6 ||
		actorData.action == REBELLION_DANCE_MACABRE_PART_7 || actorData.action == REBELLION_DANCE_MACABRE_PART_8);

    bool inCancellableActionRebellion =
        (actorData.action == REBELLION_MILLION_STAB ||
            actorData.action == REBELLION_CRAZY_DANCE || actorData.action == POLE_PLAY);

    bool inCancellableBasicCerberus = (actorData.action == CERBERUS_COMBO_1_PART_1 || actorData.action == CERBERUS_COMBO_1_PART_2 ||
        actorData.action == CERBERUS_COMBO_1_PART_3 || actorData.action == CERBERUS_COMBO_1_PART_4 ||
        actorData.action == CERBERUS_COMBO_1_PART_5 || actorData.action == CERBERUS_COMBO_2_PART_3 ||
        actorData.action == CERBERUS_COMBO_2_PART_4 || actorData.action == CERBERUS_WINDMILL || actorData.action == CERBERUS_FLICKER
        || (actorData.action == CERBERUS_SWING && !IsEcstasyLocked(actorData)));

    bool inCancellableActionCerberus =
        ((actorData.action == CERBERUS_REVOLVER_LEVEL_1 && actorCancels.revolverTimer > 1.1f) || (actorData.action == CERBERUS_REVOLVER_LEVEL_2 && actorCancels.revolverTimer > 1.1f)
            || actorData.action == CERBERUS_SATELLITE ||
            actorData.action == CERBERUS_CRYSTAL || actorData.action == CERBERUS_MILLION_CARATS || actorData.action == CERBERUS_ICE_AGE);

	bool inCancellableBasicAgni = (actorData.action == AGNI_RUDRA_COMBO_1_PART_1 || actorData.action == AGNI_RUDRA_COMBO_1_PART_2 ||
		actorData.action == AGNI_RUDRA_COMBO_1_PART_3 || actorData.action == AGNI_RUDRA_COMBO_1_PART_4 ||
		actorData.action == AGNI_RUDRA_COMBO_1_PART_5 || actorData.action == AGNI_RUDRA_COMBO_2_PART_2 ||
		actorData.action == AGNI_RUDRA_COMBO_2_PART_3 || actorData.action == AGNI_RUDRA_COMBO_3_PART_3 ||
		actorData.action == AGNI_RUDRA_JET_STREAM_LEVEL_1 || actorData.action == AGNI_RUDRA_JET_STREAM_LEVEL_2 ||
		actorData.action == AGNI_RUDRA_JET_STREAM_LEVEL_3);

    bool inCancellableActionAgni =
        (actorData.action == AGNI_RUDRA_MILLION_SLASH ||
            actorData.action == AGNI_RUDRA_TWISTER || actorData.action == AGNI_RUDRA_TEMPEST);

	bool inCancellableBasicNevan = (actorData.action == NEVAN_TUNE_UP || actorData.action == NEVAN_COMBO_1 || actorData.action == NEVAN_COMBO_2 ||
		actorData.action == NEVAN_BAT_RIFT_LEVEL_1 ||
		actorData.action == NEVAN_BAT_RIFT_LEVEL_2  || actorData.action == NEVAN_SLASH);

    bool inCancellableActionNevan =
        (actorData.action == NEVAN_JAM_SESSION || actorData.action == NEVAN_FEEDBACK ||
            actorData.action == NEVAN_CRAZY_ROLL || actorData.action == NEVAN_DISTORTION);

	bool inCancellableBasicBeowulf = (actorData.action == BEOWULF_COMBO_1_PART_1 || actorData.action == BEOWULF_COMBO_1_PART_2 ||
		actorData.action == BEOWULF_COMBO_1_PART_3 || actorData.action == BEOWULF_COMBO_2_PART_3 ||
		actorData.action == BEOWULF_COMBO_2_PART_4 || actorData.action == BEOWULF_BEAST_UPPERCUT);

    bool inCancellableActionBeowulf = (actorData.action == BEOWULF_HYPER_FIST);

    bool inCancellableActionGuns =
        (actorData.action == EBONY_IVORY_WILD_STOMP || actorData.action == ARTEMIS_ACID_RAIN || actorData.action == KALINA_ANN_GRAPPLE);


	// Royal Buffering 
	bool canBufferAirSwordState =
		((actorData.action == REBELLION_AERIAL_RAVE_PART_1 || actorData.action == REBELLION_AERIAL_RAVE_PART_2 ||
			actorData.action == REBELLION_AERIAL_RAVE_PART_3 || actorData.action == REBELLION_AERIAL_RAVE_PART_4) && actionTimer > 0.05f && actionTimer < 0.25f) ||
		(actorData.action == CERBERUS_AIR_FLICKER && actionTimer > 0.2f && actionTimer < 0.53f) ||
		((actorData.action == AGNI_RUDRA_SKY_DANCE_PART_1 || actorData.action == AGNI_RUDRA_SKY_DANCE_PART_2) && actionTimer > 0.1f && actionTimer < 0.4f) ||
		((actorData.action == NEVAN_AIR_SLASH_PART_1 || actorData.action == NEVAN_AIR_SLASH_PART_2) && actionTimer > 0.1f && actionTimer < 0.4f) ||
		(actorData.action == BEOWULF_TORNADO && actionTimer > 0.2f && actionTimer < 0.65f) ||
		(actorData.action == BEOWULF_THE_HAMMER && actionTimer > 0.05f && actionTimer < 0.3f) ||
		(actorData.action == EBONY_IVORY_AIR_NORMAL_SHOT && eAndIShotTimer > 0.03f && eAndIShotTimer < 0.05f);

	bool canExecuteAirSwordState =
		((actorData.action == REBELLION_AERIAL_RAVE_PART_1 || actorData.action == REBELLION_AERIAL_RAVE_PART_2 ||
			actorData.action == REBELLION_AERIAL_RAVE_PART_3 || actorData.action == REBELLION_AERIAL_RAVE_PART_4) && actionTimer >= 0.25f) ||
		(actorData.action == CERBERUS_AIR_FLICKER && actionTimer >= 0.54f) ||
		((actorData.action == AGNI_RUDRA_SKY_DANCE_PART_1 || actorData.action == AGNI_RUDRA_SKY_DANCE_PART_2) && actionTimer >= 0.4f) ||
		((actorData.action == NEVAN_AIR_SLASH_PART_1 || actorData.action == NEVAN_AIR_SLASH_PART_2) && actionTimer >= 0.4f) ||
		(actorData.action == BEOWULF_TORNADO && actionTimer >= 0.6f) ||
		(actorData.action == BEOWULF_THE_HAMMER && actionTimer >= 0.3f) ||
		(actorData.action == EBONY_IVORY_AIR_NORMAL_SHOT && eAndIShotTimer >= 0.05f);;


	bool canResetBufferAirSwordState =
		((actorData.action == REBELLION_AERIAL_RAVE_PART_1 || actorData.action == REBELLION_AERIAL_RAVE_PART_2 ||
			actorData.action == REBELLION_AERIAL_RAVE_PART_3 || actorData.action == REBELLION_AERIAL_RAVE_PART_4) && actionTimer <= 0.0f) ||
		(actorData.action == CERBERUS_AIR_FLICKER && actionTimer <= 0.0f) ||
		((actorData.action == AGNI_RUDRA_SKY_DANCE_PART_1 || actorData.action == AGNI_RUDRA_SKY_DANCE_PART_2) && actionTimer <= 0.0f) ||
		((actorData.action == NEVAN_AIR_SLASH_PART_1 || actorData.action == NEVAN_AIR_SLASH_PART_2) && actionTimer <= 0.0f) ||
		(actorData.action == BEOWULF_TORNADO && actionTimer <= 0.0f) ||
		(actorData.action == BEOWULF_THE_HAMMER && actionTimer <= 0.0f) ||
		(actorData.action == EBONY_IVORY_AIR_NORMAL_SHOT && eAndIShotTimer <= 0.0f);

	bool canBufferTricksterDash = 
		((actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_DASH) && trickDashTimer > 0.02f && trickDashTimer < 0.35f) ||
		((actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_SKY_STAR) && trickDashTimer > 0.02f && trickDashTimer < 0.29f);

	bool canExecuteTricksterDash = 
		((actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_DASH) && trickDashTimer >= 0.35f) ||
		((actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_SKY_STAR) && trickDashTimer >= 0.29f);

	bool canResetTricksterDash = 
		((actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_DASH) && trickDashTimer <= 0.01f) ||
		((actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_SKY_STAR) && trickDashTimer <= 0.01f);

    auto& policy = actorData.nextActionRequestPolicy[MELEE_ATTACK];
	auto& canRoyalMagnetism = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].canRoyalMagnetism : crimsonPlayer[playerIndex].canRoyalMagnetismClone;
	auto& bufferRoyal = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].bufferRoyal 
		: crimsonPlayer[playerIndex].bufferRoyalClone;

	auto ResetPermissionsCancelMethod = [](auto& storedAirCounts, byte8* actorBaseAddr, auto& airCounts) {
		if (!actorBaseAddr) {
			return;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
		storedAirCounts.trickUp = actorData.newTrickUpCount;
		storedAirCounts.skyStar = actorData.newSkyStarCount;
		storedAirCounts.airHike = actorData.newAirHikeCount;
		storedAirCounts.airTornado = airCounts.airTornado;

		actorData.permissions = 3080; // This is a softer version of Reset Permissions.

		std::thread royalcountstracker(AirCancelCountsTracker, actorBaseAddr);
		royalcountstracker.detach();
	};

	
    // What Royalguard Cancels Completely and at any frame (Not Basic Combos mainly Crazy Combos)
    if ((actorData.style == STYLE::ROYALGUARD) && (actorData.buttons[2] & GetBinding(BINDING::STYLE_ACTION)) &&
        actorData.eventData[0].event != ACTOR_EVENT::STAGGER && actorData.eventData[0].event != ACTOR_EVENT::NEVAN_KISS &&
        (inCancellableActionRebellion || inCancellableActionCerberus || inCancellableActionAgni || inCancellableActionNevan ||
            inCancellableActionBeowulf || inCancellableActionGuns) &&
        !storedAirCounts.cancelTrackerRunning) // The last condition prevents cancelling recovery
    {
		ResetPermissionsCancelMethod(storedAirCounts, actorBaseAddr, airCounts);
    }

    // Basic Combos and Moves should only cancellable if the player can do an attack
    if ((actorData.style == STYLE::ROYALGUARD) && (actorData.buttons[2] & GetBinding(BINDING::STYLE_ACTION)) &&
        actorData.eventData[0].event != ACTOR_EVENT::STAGGER && actorData.eventData[0].event != ACTOR_EVENT::NEVAN_KISS &&
        (inCancellableBasicRebellion || inCancellableBasicCerberus || inCancellableBasicAgni || inCancellableBasicNevan ||
            inCancellableBasicBeowulf) && (policy == EXECUTE) &&
        !storedAirCounts.cancelTrackerRunning) // The last condition prevents cancelling recovery
    {
		ResetPermissionsCancelMethod(storedAirCounts, actorBaseAddr, airCounts);
    }

    // Royal Cancelling Sky Star
    if ((actorData.style == STYLE::ROYALGUARD) && (actorData.buttons[2] & GetBinding(BINDING::STYLE_ACTION)) &&
        actorData.eventData[0].event == 23 && !storedAirCounts.cancelTrackerRunning) {


		ResetPermissionsCancelMethod(storedAirCounts, actorBaseAddr, airCounts);
    }

	// Reset ROYAL MAGNETISM availability when touching the ground or JCing.
	if (actorData.state == 65537 || actorData.eventData[0].event == ACTOR_EVENT::LANDING || 
		actorData.eventData[0].event == ACTOR_EVENT::JUMP_CANCEL || actorData.eventData[0].event == ACTOR_EVENT::JUMP ||
		actorData.eventData[0].event == 3 || actorData.eventData[0].event == ACTOR_EVENT::ROYALGUARD_BLOCK) {
		canRoyalMagnetism = true; 
	}


	// Royal Cancel Trickster Dash
	if (canBufferTricksterDash) {
		if (actorData.style == STYLE::ROYALGUARD && 
			(actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION))) {
			if (lockOn && tiltDirection == TILT_DIRECTION::UP) {
				bufferRoyal = BUFFER_ROYAL::ROYAL_RELEASE;
			}
			else {
				bufferRoyal = BUFFER_ROYAL::ROYAL_BLOCK;
			}
		}
	}
	else if (canExecuteTricksterDash) {

		if (bufferRoyal == BUFFER_ROYAL::ROYAL_RELEASE || (lockOn && tiltDirection == TILT_DIRECTION::UP && actorData.style == STYLE::ROYALGUARD &&
			(actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)))) {

			if (inAir) {
				actorData.action = ACTION_DANTE::ROYALGUARD_AIR_RELEASE_1;
				func_1E0800_TriggerEvent(actorData, ACTOR_EVENT::ATTACK, 0, 0);
			}
			else {
				actorData.action = ACTION_DANTE::ROYALGUARD_RELEASE_1;
				func_1E0800_TriggerEvent(actorData, ACTOR_EVENT::ATTACK, 0, 0);
			}
		}
		else if (bufferRoyal > BUFFER_ROYAL::ROYAL_BLOCK ||
			(actorData.style == STYLE::ROYALGUARD &&
				(actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)))) {

			func_1E0800_TriggerEvent(actorData, ACTOR_EVENT::ROYALGUARD_BLOCK, 0, 0);

			actorData.recoverState[0] = 1; // Prevents rebuffering bug into RG Ultimate
		}
	}
	else if (canResetTricksterDash) {
		bufferRoyal = BUFFER_ROYAL::NONE;
	}

	// AIR SWORDMASTER ROYAL CANCELLING / BUFFERING
	if (canBufferAirSwordState) {
		if (actorData.style == STYLE::ROYALGUARD && (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) && actorData.styleLevel >= 1 &&
			inAir) {
			// BUFFER ROYAL RELEASE
			if (lockOn && tiltDirection == TILT_DIRECTION::UP) {
				bufferRoyal = BUFFER_ROYAL::ROYAL_AIR_RELEASE;
			}
			else {
				bufferRoyal = BUFFER_ROYAL::ROYAL_AIR_BLOCK;
			}
		}
	}
	else if (canExecuteAirSwordState) {
		// IF ROYAL RELEASE IS BUFFERED
		if (bufferRoyal == BUFFER_ROYAL::ROYAL_AIR_RELEASE || (actorData.style == STYLE::ROYALGUARD 
			&& (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION) && lockOn && tiltDirection == TILT_DIRECTION::UP))) {
			actorData.action = ROYALGUARD_AIR_RELEASE_1;
			func_1E0800_TriggerEvent(actorData, ACTOR_EVENT::ATTACK, 0, 0);
		}
		else if (bufferRoyal == BUFFER_ROYAL::ROYAL_AIR_BLOCK ||
			actorData.style == STYLE::ROYALGUARD && (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) &&
			actorData.eventData[0].event != ACTOR_EVENT::LANDING) {
			if (actorData.action == EBONY_IVORY_AIR_NORMAL_SHOT && actorData.eventData[0].event != ACTOR_EVENT::ROYALGUARD_BLOCK) {
				actorData.airGunAttackCount += 5;
			}
			StoreAirCounts(actorData);
			func_1E0800_TriggerEvent(actorData, ACTOR_EVENT::ROYALGUARD_BLOCK, 0, 0);
			std::thread royalcountstracker(AirCancelCountsTracker, actorBaseAddr);
			actorData.permissions = 0x1C1B;
			royalcountstracker.detach();
		}
	}
	else if (canResetBufferAirSwordState) {
		bufferRoyal = BUFFER_ROYAL::NONE;
	}

	// Bugfix for cancelling out of Ebony & Ivory's Air Normal Shot with Royalguard when landing.
	if (actorData.action == EBONY_IVORY_AIR_NORMAL_SHOT && !inAir) {
		StoreAirCounts(actorData);
		actorData.action = ROYAL_AIR_BLOCK; // old "SetActionTo0" Cancel Method
		std::thread royalcountstracker(AirCancelCountsTracker, actorBaseAddr);
		actorData.permissions = 0x1C1B;
		royalcountstracker.detach();
	}

    /*if (actorData.buttons[2] & GetBinding(BINDING::TAUNT))  // old ddmk Reset Permissions -- Deprecated.
    {
            actorData.permissions = 0x1C1B;
    }*/
}


// Air Artemis shots hover and Trickster's air moves cancel them, so shot -> trick -> shot -> trick could be repeated forever.
// A shot right after an air trick is fine, but only once per ArtemisPostTrickShotCooldown in the air; landing resets it.
namespace {
struct ArtemisAirLoopState {
    bool airShotSeen     = false; // an air Artemis shot happened this airtime
    bool trickSinceShot  = false; // an Air Trick followed it
    bool inShotPrev      = false;
    std::chrono::steady_clock::time_point lastPostTrickShot = {};
};
ArtemisAirLoopState s_artemisAirLoop[PLAYER_COUNT][ENTITY_COUNT];
constexpr auto ArtemisPostTrickShotCooldown = std::chrono::milliseconds(1000);
} // namespace

void ArtemisAirLoopGuard(byte8* actorBaseAddr) {
    using namespace ACTION_DANTE;
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (actorData.character != CHARACTER::DANTE || actorData.newPlayerIndex >= PLAYER_COUNT || actorData.newEntityIndex >= ENTITY_COUNT) {
        return;
    }
    auto& state = s_artemisAirLoop[actorData.newPlayerIndex][actorData.newEntityIndex];

    if (!(actorData.state & STATE::IN_AIR)) {
        state = {};
        return;
    }

    const uint32 event = actorData.eventData[0].event;
    const bool inAirShot = (actorData.action == ARTEMIS_AIR_NORMAL_SHOT || actorData.action == ARTEMIS_AIR_MULTI_LOCK_SHOT) &&
                           event == ACTOR_EVENT::ATTACK;
    if (inAirShot && !state.inShotPrev) {
        if (state.trickSinceShot) {
            state.lastPostTrickShot = std::chrono::steady_clock::now();
        }
        state.trickSinceShot = false;
    }
    state.inShotPrev = inAirShot;

    if (inAirShot) {
        state.airShotSeen = true;
    }
    if (state.airShotSeen && event == ACTOR_EVENT::TRICKSTER_AIR_TRICK) {
        state.trickSinceShot = true;
    }
}

bool IsArtemisAirShotLocked(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return false;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (actorData.newPlayerIndex >= PLAYER_COUNT || actorData.newEntityIndex >= ENTITY_COUNT) {
        return false;
    }
    const auto& state = s_artemisAirLoop[actorData.newPlayerIndex][actorData.newEntityIndex];
    return state.trickSinceShot && (std::chrono::steady_clock::now() - state.lastPostTrickShot) < ArtemisPostTrickShotCooldown;
}

void ImprovedCancelsDanteController(byte8* actorBaseAddr) {
    using namespace ACTION_DANTE;
    using namespace NEXT_ACTION_REQUEST_POLICY;

    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsActiveCharacterActor(actorData)) return;
	if (actorData.character != CHARACTER::DANTE) return;
    auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));
    auto tiltDirection = GetRelativeTiltDirection(actorData);
    auto playerIndex = actorData.newPlayerIndex;
    auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
	auto& motionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer : crimsonPlayer[playerIndex].motionTimerClone;
    bool inCancellableActionRebellion =
        (actorData.action == REBELLION_COMBO_1_PART_1 || actorData.action == REBELLION_COMBO_1_PART_1 ||
            actorData.action == REBELLION_COMBO_1_PART_1 || actorData.action == REBELLION_COMBO_1_PART_2 ||
            actorData.action == REBELLION_COMBO_1_PART_3 || actorData.action == REBELLION_COMBO_2_PART_2 ||
            actorData.action == REBELLION_COMBO_2_PART_3 || actorData.action == REBELLION_PROP || actorData.action == REBELLION_SHREDDER ||
            actorData.action == REBELLION_DRIVE_1 || actorData.action == REBELLION_DRIVE_2 || actorData.action == REBELLION_MILLION_STAB ||
            actorData.action == REBELLION_DANCE_MACABRE_PART_1 || actorData.action == REBELLION_DANCE_MACABRE_PART_2 ||
            actorData.action == REBELLION_DANCE_MACABRE_PART_3 || actorData.action == REBELLION_DANCE_MACABRE_PART_4 ||
            actorData.action == REBELLION_DANCE_MACABRE_PART_5 || actorData.action == REBELLION_DANCE_MACABRE_PART_6 ||
            actorData.action == REBELLION_DANCE_MACABRE_PART_7 || actorData.action == REBELLION_DANCE_MACABRE_PART_8 ||
            actorData.action == REBELLION_CRAZY_DANCE || actorData.action == POLE_PLAY || actorData.action == REBELLION_SWORD_PIERCE);

    bool inCancellableActionCerberus =
        (actorData.action == CERBERUS_COMBO_1_PART_1 || actorData.action == CERBERUS_COMBO_1_PART_2 ||
            actorData.action == CERBERUS_COMBO_1_PART_3 || actorData.action == CERBERUS_COMBO_1_PART_4 ||
            actorData.action == CERBERUS_COMBO_1_PART_5 || actorData.action == CERBERUS_COMBO_2_PART_3 ||
            actorData.action == CERBERUS_COMBO_2_PART_4 || actorData.action == CERBERUS_WINDMILL ||
            (actorData.action == CERBERUS_REVOLVER_LEVEL_1 && actionTimer > 1.25f) || (actorData.action == CERBERUS_REVOLVER_LEVEL_2 && actionTimer > 1.25f) ||
            (actorData.action == CERBERUS_SWING && !IsEcstasyLocked(actorData)) || actorData.action == CERBERUS_SATELLITE || actorData.action == CERBERUS_FLICKER ||
            actorData.action == CERBERUS_CRYSTAL || actorData.action == CERBERUS_MILLION_CARATS);

    bool inCancellableActionAgni =
        (actorData.action == AGNI_RUDRA_COMBO_1_PART_1 || actorData.action == AGNI_RUDRA_COMBO_1_PART_2 ||
            actorData.action == AGNI_RUDRA_COMBO_1_PART_3 || actorData.action == AGNI_RUDRA_COMBO_1_PART_4 ||
            actorData.action == AGNI_RUDRA_COMBO_1_PART_5 || actorData.action == AGNI_RUDRA_COMBO_2_PART_2 ||
            actorData.action == AGNI_RUDRA_COMBO_2_PART_3 || actorData.action == AGNI_RUDRA_COMBO_3_PART_3 ||
            actorData.action == AGNI_RUDRA_JET_STREAM_LEVEL_1 || actorData.action == AGNI_RUDRA_JET_STREAM_LEVEL_2 ||
            actorData.action == AGNI_RUDRA_JET_STREAM_LEVEL_3 || actorData.action == AGNI_RUDRA_MILLION_SLASH ||
            actorData.action == AGNI_RUDRA_TWISTER || actorData.action == AGNI_RUDRA_TEMPEST ||
            actorData.action == AGNI_RUDRA_WHIRLWIND_LAUNCH);

    bool inCancellableActionNevan =
        (actorData.action == NEVAN_TUNE_UP || actorData.action == NEVAN_COMBO_1 || actorData.action == NEVAN_COMBO_2 ||
            actorData.action == NEVAN_JAM_SESSION || actorData.action == NEVAN_BAT_RIFT_LEVEL_1 ||
            actorData.action == NEVAN_BAT_RIFT_LEVEL_2 || actorData.action == NEVAN_REVERB_SHOCK_LEVEL_1 ||
            actorData.action == NEVAN_REVERB_SHOCK_LEVEL_2 || actorData.action == NEVAN_SLASH || actorData.action == NEVAN_FEEDBACK ||
            actorData.action == NEVAN_CRAZY_ROLL || actorData.action == NEVAN_DISTORTION);

    bool inCancellableActionBeowulf = (actorData.action == BEOWULF_COMBO_1_PART_1 || actorData.action == BEOWULF_COMBO_1_PART_2 ||
        actorData.action == BEOWULF_COMBO_1_PART_3 || actorData.action == BEOWULF_COMBO_2_PART_3 ||
        actorData.action == BEOWULF_COMBO_2_PART_4 || actorData.action == BEOWULF_BEAST_UPPERCUT ||
        actorData.action == BEOWULF_HYPER_FIST || actorData.action == BEOWULF_TORNADO);

    bool inCancellableActionGuns =
        (actorData.action == EBONY_IVORY_WILD_STOMP || actorData.action == ARTEMIS_ACID_RAIN || actorData.action == KALINA_ANN_GRAPPLE);

    bool inCancellableActionAirSwordmaster =
        ((actorData.action == REBELLION_AERIAL_RAVE_PART_1 || actorData.action == REBELLION_AERIAL_RAVE_PART_2 ||
            actorData.action == REBELLION_AERIAL_RAVE_PART_3 || actorData.action == REBELLION_AERIAL_RAVE_PART_4) ||
            (actorData.action == AGNI_RUDRA_SKY_DANCE_PART_1 || actorData.action == AGNI_RUDRA_SKY_DANCE_PART_2 ||
                actorData.action == AGNI_RUDRA_SKY_DANCE_PART_3) ||
            (actorData.action == NEVAN_AIR_SLASH_PART_1 || actorData.action == NEVAN_AIR_SLASH_PART_2) ||
            (actorData.action == CERBERUS_AIR_FLICKER) || (actorData.action == BEOWULF_TORNADO));

    bool inCancellableActionAirGunslinger = (actorData.action == SHOTGUN_AIR_FIREWORKS || actorData.action == ARTEMIS_AIR_NORMAL_SHOT ||
        actorData.action == ARTEMIS_AIR_MULTI_LOCK_SHOT);
    bool inGunsMove = (actorData.action == EBONY_IVORY_AIR_NORMAL_SHOT || actorData.action == SHOTGUN_AIR_NORMAL_SHOT ||
        actorData.action == ARTEMIS_AIR_NORMAL_SHOT || actorData.action == ARTEMIS_AIR_MULTI_LOCK_SHOT || actorData.action == SPIRAL_NORMAL_SHOT
        || actorData.action == SPIRAL_TRICK_SHOT || actorData.action == KALINA_ANN_NORMAL_SHOT);

    if (playerIndex >= PLAYER_COUNT) playerIndex = 0;
    auto characterIndex = actorData.newCharacterIndex;
    if (characterIndex >= CHARACTER_COUNT) characterIndex = 0;
    auto entityIndex = actorData.newEntityIndex;
    if (entityIndex >= ENTITY_COUNT) entityIndex = 0;

    auto& playerData = GetPlayerData(playerIndex);
    auto& gamepad = GetGamepad(actorData.newGamepad);
    auto& skyLaunch = crimsonPlayer[playerIndex].skyLaunch;

    // --- Button press detection arrays ---
    static bool prevStyleButton[PLAYER_COUNT][ENTITY_COUNT] = {};
    static bool prevShootButton[PLAYER_COUNT][ENTITY_COUNT] = {};
    static bool prevStyleButton2[PLAYER_COUNT][ENTITY_COUNT] = {};
	static bool prevMeleeButton[PLAYER_COUNT][ENTITY_COUNT] = {};

    // Buffer for style button press (per player/entity)
    static float styleButtonBuffer[PLAYER_COUNT][ENTITY_COUNT] = {};
    constexpr float STYLE_BUTTON_BUFFER_TIME = 0.2f; // 200ms buffer

    // Buffer for gunslinger style button (per player/entity)
    static float gunStyleButtonBuffer[PLAYER_COUNT][ENTITY_COUNT] = {};
    constexpr float GUN_STYLE_BUTTON_BUFFER_TIME = 0.2f;

    // Buffer for rainstorm style button (per player/entity)
    static float rainstormStyleButtonBuffer[PLAYER_COUNT][ENTITY_COUNT] = {};
    constexpr float RAINSTORM_STYLE_BUTTON_BUFFER_TIME = 0.2f;

    // Buffer for swordmaster cancel (per player/entity)
    static float swordmasterStyleButtonBuffer[PLAYER_COUNT][ENTITY_COUNT] = {};
    constexpr float SWORDMASTER_STYLE_BUTTON_BUFFER_TIME = 0.2f;

    // Buffer for gunshot cancel (per player/entity)
    static float gunshotButtonBuffer[PLAYER_COUNT][ENTITY_COUNT] = {};
    constexpr float GUNSHOT_BUTTON_BUFFER_TIME = 0.2f;

    // Detect button press (not hold)
    bool styleButtonDown = (gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) != 0;
    bool styleButtonPressed = styleButtonDown && !prevStyleButton[playerIndex][entityIndex];
    prevStyleButton[playerIndex][entityIndex] = styleButtonDown;

    bool shootButtonDown = (gamepad.buttons[0] & GetBinding(BINDING::SHOOT)) != 0;
    bool shootButtonPressed = shootButtonDown && !prevShootButton[playerIndex][entityIndex];
    prevShootButton[playerIndex][entityIndex] = shootButtonDown;

    // For buttons[2] (used in some cancels)
    bool styleButton2Down = (actorData.buttons[2] & GetBinding(BINDING::STYLE_ACTION)) != 0;
    bool styleButton2Pressed = styleButton2Down && !prevStyleButton2[playerIndex][entityIndex];
    prevStyleButton2[playerIndex][entityIndex] = styleButton2Down;

	bool meleeButtonDown = (gamepad.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) != 0;
	bool meleeButtonPressed = meleeButtonDown && !prevMeleeButton[playerIndex][entityIndex];
	prevMeleeButton[playerIndex][entityIndex] = meleeButtonDown;
    // -------------------------------------

    // Lambda for updating a buffer
    auto updateBuffer = [](bool pressed, float& buffer, float bufferTime, float deltaTime) {
        if (pressed) {
            buffer = bufferTime;
        } else if (buffer > 0.0f) {
            buffer -= deltaTime;
            if (buffer < 0.0f) buffer = 0.0f;
        }
        };

    // Update all buffers
    updateBuffer(styleButtonPressed, styleButtonBuffer[playerIndex][entityIndex], STYLE_BUTTON_BUFFER_TIME, CrimsonClock::DeltaTime());
    updateBuffer(styleButtonPressed, gunStyleButtonBuffer[playerIndex][entityIndex], GUN_STYLE_BUTTON_BUFFER_TIME, CrimsonClock::DeltaTime());
    updateBuffer(styleButton2Pressed, rainstormStyleButtonBuffer[playerIndex][entityIndex], RAINSTORM_STYLE_BUTTON_BUFFER_TIME, CrimsonClock::DeltaTime());
    updateBuffer(styleButton2Pressed, swordmasterStyleButtonBuffer[playerIndex][entityIndex], SWORDMASTER_STYLE_BUTTON_BUFFER_TIME, CrimsonClock::DeltaTime());
    updateBuffer((actorData.buttons[2] & GetBinding(BINDING::SHOOT)) && !prevShootButton[playerIndex][entityIndex],
        gunshotButtonBuffer[playerIndex][entityIndex], GUNSHOT_BUTTON_BUFFER_TIME, CrimsonClock::DeltaTime());

    static bool executes[PLAYER_COUNT][CHARACTER_COUNT][ENTITY_COUNT][4] = {};
    auto& cancels = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].cancels : crimsonPlayer[playerIndex].cancelsClone;
    bool doingAirTrick = (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)
        && actorData.style == STYLE::TRICKSTER && actorData.lockOn && tiltDirection == TILT_DIRECTION::UP);
	bool doingSkyStar = (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)
		&& actorData.style == STYLE::TRICKSTER);
    bool doingTricksterDash = (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION) && actorData.state & STATE::ON_FLOOR
        && actorData.style == STYLE::TRICKSTER && !doingAirTrick);
    bool doingJump = (actorData.buttons[0] & GetBinding(BINDING::JUMP));
    auto& closeToEnemy = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].isCloseToEnemy : crimsonPlayer[playerIndex].isCloseToEnemyClone;

    auto& policy = actorData.nextActionRequestPolicy[MELEE_ATTACK];
    auto& policyTrick = actorData.nextActionRequestPolicy[TRICKSTER_DARK_SLAYER];
	auto& policyJump = actorData.nextActionRequestPolicy[JUMP_ROLL];
	auto inAir = (actorData.state & STATE::IN_AIR);

    if (actorData.character == CHARACTER::DANTE) {

		if ((actorData.action == BEOWULF_RISING_DRAGON_LAUNCH ||
			actorData.action == AGNI_RUDRA_WHIRLWIND_LAUNCH) && inAir) {
			policyTrick = BUFFER;
			policyJump = BUFFER;
			policy = BUFFER;
            const bool customCancel = CrimsonAerialTweaks::HasCustomCancelForAction(actorData, actorData.action);
            const float cancelThreshold = CrimsonAerialTweaks::GetCancelThresholdForAction(actorData, actorData.action, 0.10f);
            const float cancelTime = customCancel
                ? CrimsonAerialTweaks::GetAerialExecutionAge(actorData, actorData.action)
                : actionTimer;
			if (cancelTime > cancelThreshold) {
				policyTrick = EXECUTE;
				policyJump = EXECUTE;
				policy = EXECUTE;
			}
		}

        // Improve Prop/Shredder Trick Buffering
        if (actorData.action == REBELLION_PROP || actorData.action == REBELLION_SHREDDER) {
            policyTrick = BUFFER;
            if (doingAirTrick && actionTimer > 0.47f) {
                policyTrick = EXECUTE;
            }
        }

        // Improve Twister/Tempest Trick Buffering
        if (actorData.action == AGNI_RUDRA_TWISTER || actorData.action == AGNI_RUDRA_TEMPEST) {
            policyTrick = BUFFER;
            if (doingAirTrick && actionTimer > 0.50f) {
                policyTrick = EXECUTE;
            }
        }

        // Improved Air Swordmaster Moves (and Air Stinger) Trick Buffering
        if (actorData.action == CERBERUS_AIR_FLICKER || actorData.action == AGNI_RUDRA_SKY_DANCE_PART_1
            || actorData.action == AGNI_RUDRA_SKY_DANCE_PART_2 || actorData.action == AGNI_RUDRA_SKY_DANCE_PART_3
            || actorData.action == BEOWULF_THE_HAMMER || actorData.action == BEOWULF_TORNADO || 
            (actorData.action == REBELLION_STINGER_LEVEL_1 || actorData.action == REBELLION_STINGER_LEVEL_2 && actorData.state & STATE::IN_AIR)) {
            policyTrick = BUFFER;
            if (actorData.action == BEOWULF_TORNADO &&
                CrimsonAerialTweaks::HasCustomCancelForAction(actorData, actorData.action)) {
                const float cancelThreshold = CrimsonAerialTweaks::GetCancelThresholdForAction(actorData, actorData.action, 0.13f);
                const float cancelTime = CrimsonAerialTweaks::GetAerialExecutionAge(actorData, actorData.action);
                if ((doingAirTrick || doingSkyStar) && cancelTime > cancelThreshold) {
                    policyTrick = EXECUTE;
                }
            } else if (doingAirTrick || doingSkyStar && actionTimer > 0.13f) {
                policyTrick = EXECUTE;
            }
        }
		

        // Improved Cerberus' Crystal/Million Carats Trick Buffering
        if (actorData.action == CERBERUS_CRYSTAL || actorData.action == CERBERUS_MILLION_CARATS) {
            policyTrick = BUFFER;
            if (doingAirTrick && actionTimer > 0.45f) {
                policyTrick = EXECUTE;
            }
        }

		if (actorData.action == SHOTGUN_GUN_STINGER) {
			if (actorData.recoverState[0] == 3 && motionTimer >= 0.15f) {
				if (actorData.style == STYLE::TRICKSTER && styleButtonPressed)
					actorData.state &= ~STATE::BUSY;
			}
		}

        // Dante's Trickster Actions Cancels Most Things (w/ cooldown)
        if ((actorData.style == STYLE::TRICKSTER) &&
            (actorData.eventData[0].event != ACTOR_EVENT::TRICKSTER_DASH &&
                (inCancellableActionRebellion || inCancellableActionCerberus || inCancellableActionAgni || inCancellableActionNevan ||
                    inCancellableActionBeowulf || inCancellableActionGuns || inCancellableActionAirSwordmaster ||
                    inCancellableActionAirGunslinger || actorData.action == EBONY_IVORY_RAIN_STORM) ||
                skyLaunch.executing || actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_SKY_STAR) && (policy == BUFFER || policy == EXECUTE)) {
            if (styleButtonBuffer[playerIndex][entityIndex] > 0.0f) { // previously gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION)
                if (cancels.canTrick) {
                    actorData.state &= ~STATE::BUSY;
                    cancels.canTrick = false;
                    styleButtonBuffer[playerIndex][entityIndex] = 0.0f; // consume buffer
                }
            }
        }

        // Gunslinger Cancels Most Things (w/ cooldown)
        //  They can also cancel themselves.
        if ((actorData.style == STYLE::GUNSLINGER) && (actorData.state == STATE::IN_AIR || actorData.state == 65538) &&
            (inCancellableActionAirSwordmaster || inCancellableActionAirGunslinger || actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_SKY_STAR ||
				actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_AIR_TRICK || actorData.eventData[0].event == ACTOR_EVENT::JUMP_CANCEL || 
                actorData.motionData[0].index == 15) &&
            actorData.action != EBONY_IVORY_RAIN_STORM) {
            if (gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) { // previously gunStyleButtonBuffer[playerIndex][entityIndex] > 0.0f
                if (cancels.canGun) {
                    actorData.state &= ~STATE::BUSY;
                    cancels.canGun = false;
                    //gunStyleButtonBuffer[playerIndex][entityIndex] = 0.0f; // consume buffer
                }
            }
        }

        // but Rainstorm is an exception here since I wanted it to have a longer CD.
        if ((actorData.style == STYLE::GUNSLINGER) && (actorData.state == STATE::IN_AIR || actorData.state == 65538) &&
            (crimsonPlayer[playerIndex].cancels.canRainstorm) && (actorData.action == EBONY_IVORY_RAIN_STORM)) {
            if (actorData.buttons[2] & GetBinding(BINDING::STYLE_ACTION)) {
                if (cancels.canRainstorm) {
                    actorData.state &= ~STATE::BUSY;
                    cancels.canRainstorm = false;
                    //rainstormStyleButtonBuffer[playerIndex][entityIndex] = 0.0f; // consume buffer
                }
            }
        }

        // This prevents the double Rainstorm from happening (but I still left it on Fireworks and Artemis Shots).
        if (actorData.action == EBONY_IVORY_RAIN_STORM && actorData.motionData[0].index == 15) {
            if (cancels.canRainstorm) {
                cancels.canRainstorm = false;
            }
        }

        // Reset Timers if you jump cancel
        if (actorData.eventData[0].event == ACTOR_EVENT::JUMP_CANCEL) {
            cancels.canTrick = true;
            cancels.canGun = true;
            cancels.canRainstorm = true;
        }
    }

    old_for_all(uint8, buttonIndex, 4) {
        auto& execute = executes[playerIndex][characterIndex][entityIndex][buttonIndex];
        auto& button = playerData.removeBusyFlagButtons[buttonIndex];

        if (actorData.character == CHARACTER::DANTE) {

            // Swordmaster moves cancel out Trickster dashes
            uint32 eventActor = actorData.eventData[0].event;

            if ((actorData.style == STYLE::SWORDMASTER) &&
                (eventActor == ACTOR_EVENT::TRICKSTER_SKY_STAR || eventActor == ACTOR_EVENT::TRICKSTER_DASH)) {
                if (actorData.buttons[2] & GetBinding(BINDING::STYLE_ACTION)) { // previously swordmasterStyleButtonBuffer[playerIndex][entityIndex] > 0.0f
                    if (execute) {
                        execute = false;
                        actorData.state &= ~STATE::BUSY;
                        swordmasterStyleButtonBuffer[playerIndex][entityIndex] = 0.0f; // consume buffer
                    }
                } else if (!styleButton2Down) {
                    execute = true;
                }
            }

            // Cancel Final Aerial Rave Knockback with Gunshot.
            if (actorData.action == REBELLION_AERIAL_RAVE_PART_4 && actorData.eventData[0].event == 17) {
                if (actorData.buttons[2] & GetBinding(BINDING::SHOOT)) { // previously gunshotButtonBuffer[playerIndex][entityIndex] > 0.0f
                    if (execute) {
                        execute = false;
                        actorData.state &= ~STATE::BUSY;
                        gunshotButtonBuffer[playerIndex][entityIndex] = 0.0f; // consume buffer
                    }
                } else if (!shootButtonDown) {
                    execute = true;
                }
            }

            /*if ((actorData.style == STYLE::ROYALGUARD) &&
                            (actorData.buttons[2] & GetBinding(BINDING::STYLE_ACTION)))
            {
                    if(actorData.action != SPIRAL_NORMAL_SHOT && actorData.action != KALINA_ANN_NORMAL_SHOT &&
                    actorData.action != EBONY_IVORY_AIR_NORMAL_SHOT && actorData.action != SHOTGUN_AIR_NORMAL_SHOT) { // Exceptions, these
            cancels are way too OP or buggy in the cases of E&I and Shotgun. if (execute)
                            {
                                    execute = false;

                                    actorData.state &= ~STATE::BUSY;

                            }

                            else
                            {
                                    execute = true;
                            }
                    }
            }*/
        }
    }
}

void DarkslayerCancelsVergilController(byte8* actorBaseAddr) {
	using namespace ACTION_VERGIL;
    using namespace NEXT_ACTION_REQUEST_POLICY;

	if (!actorBaseAddr || (actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
		return;
	}

	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsActiveCharacterActor(actorData)) return;
	if (actorData.character != CHARACTER::VERGIL) return;
	auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));
	auto tiltDirection = GetRelativeTiltDirection(actorData);

	auto playerIndex = actorData.newPlayerIndex;
	if (playerIndex >= PLAYER_COUNT) {
		playerIndex = 0;
	}

	auto characterIndex = actorData.newCharacterIndex;
	auto entityIndex = actorData.newEntityIndex;


	auto& playerData = GetPlayerData(playerIndex);
	auto& gamepad = GetGamepad(actorData.newGamepad);
    auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : 
        crimsonPlayer[playerIndex].actionTimerClone;

	static bool executes[PLAYER_COUNT][ENTITY_COUNT] = {};
	static bool prevStyleButton[PLAYER_COUNT][ENTITY_COUNT] = {};
	static float cancelTimers[PLAYER_COUNT][ENTITY_COUNT] = {};

	constexpr float COOLDOWN_MS = 700.0f;

	float deltaTime = CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier) * 1000.0f; // to ms

	// Detect button press (not hold)
	bool styleButtonDown = (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) != 0;
	bool styleButtonPressed = styleButtonDown && !prevStyleButton[playerIndex][entityIndex];
	prevStyleButton[playerIndex][entityIndex] = styleButtonDown;

	auto& execute = executes[playerIndex][entityIndex];
	auto& timer = cancelTimers[playerIndex][entityIndex];

	if (timer > 0.0f) {
		timer -= deltaTime;
		if (timer < 0.0f) timer = 0.0f;
	}

	// Aggregate all cancel conditions
	bool isStaggered = actorData.eventData[0].event == ACTOR_EVENT::STAGGER || actorData.eventData[0].event == ACTOR_EVENT::NEVAN_KISS;
	bool canCancel = false;

	if (actorData.character == CHARACTER::VERGIL) {
		// Darkslayer Trick Cancel (ground)
		// Only mid-action, if we can already walk the game does the trick itself, and B might be a statue/door interact eating the press
		if (actorData.state != STATE::IN_AIR && actorData.state != 65538 && styleButtonPressed &&
			!(actorData.permissions & PERMISSION::WALK_RUN)) {
			canCancel = true;
		}
		// TRICK UP (air)
		else if ((actorData.state & STATE::IN_AIR) && styleButtonPressed && lockOn && tiltDirection == TILT_DIRECTION::UP && actorData.trickUpCount > 0) {
			canCancel = true;
		}
		// TRICK DOWN (air)
		else if ((actorData.state & STATE::IN_AIR) && styleButtonPressed && lockOn && tiltDirection == TILT_DIRECTION::DOWN && actorData.trickDownCount > 0) {
			canCancel = true;
		}
		// AIR TRICK (air)
		else if ((actorData.state & STATE::IN_AIR) && styleButtonPressed &&
			(((lockOn && tiltDirection == TILT_DIRECTION::NEUTRAL) || !lockOn) && actorData.airTrickCount > 0)) {
			canCancel = true;
		}
	}

	if (isStaggered) canCancel = false;

	auto& policy = actorData.nextActionRequestPolicy[MELEE_ATTACK];
	auto& policyTrick = actorData.nextActionRequestPolicy[TRICKSTER_DARK_SLAYER];
	auto& policyJump = actorData.nextActionRequestPolicy[JUMP_ROLL];

	if (canCancel && execute && timer <= 0.0f) {
		execute = false;
		timer = COOLDOWN_MS;
		actorData.permissions = 3080; // This is a soft version of Reset Permissions.
		policyTrick = EXECUTE;
	} else if (!styleButtonDown) {
		execute = true;
	}

	bool doingJump = (actorData.buttons[0] & GetBinding(BINDING::JUMP));
	auto& closeToEnemy = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].isCloseToEnemy : crimsonPlayer[playerIndex].isCloseToEnemyClone;

	if ((actorData.action == YAMATO_FORCE_EDGE_STINGER_LEVEL_1 || actorData.action == YAMATO_FORCE_EDGE_STINGER_LEVEL_2 && actorData.state & STATE::IN_AIR)) {
		policyTrick = BUFFER;
        const bool customCancel = CrimsonAerialTweaks::HasCustomCancelForAction(actorData, actorData.action);
        const float cancelThreshold = CrimsonAerialTweaks::GetCancelThresholdForAction(actorData, actorData.action, 0.13f);
        const float cancelTime = customCancel
            ? CrimsonAerialTweaks::GetAerialExecutionAge(actorData, actorData.action)
            : actionTimer;
		if (styleButtonPressed && cancelTime > cancelThreshold && !isStaggered) {
			actorData.permissions = 3080; // This is a soft version of Reset Permissions.
			policyTrick = EXECUTE;
		}
	}
}

void AirStingerJumpCancel(byte8* actorBaseAddr) {
	using namespace ACTION_VERGIL;
	using namespace ACTION_DANTE;
	using namespace NEXT_ACTION_REQUEST_POLICY;

	if (!actorBaseAddr || (actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
		return;
	}
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
	if (!(actorData.state & STATE::IN_AIR)) return;

	auto playerIndex = actorData.newPlayerIndex;

	bool doingJump = (actorData.buttons[0] & GetBinding(BINDING::JUMP));
    auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;

	auto& policyJump = actorData.nextActionRequestPolicy[JUMP_ROLL];

    if (actorData.character == CHARACTER::DANTE) {
		if (actorData.action == REBELLION_STINGER_LEVEL_1 || (actorData.action == REBELLION_STINGER_LEVEL_2 && (actorData.state & STATE::IN_AIR))) {
			policyJump = BUFFER;
			const bool customCancel = CrimsonAerialTweaks::HasCustomCancelForAction(actorData, actorData.action);
			const float cancelThreshold = CrimsonAerialTweaks::GetCancelThresholdForAction(actorData, actorData.action, 0.19f);
			const float cancelTime = customCancel
				? CrimsonAerialTweaks::GetAerialExecutionAge(actorData, actorData.action)
				: actionTimer;
			if (doingJump && cancelTime > cancelThreshold) {
				actorData.permissions = 3080; // This cancels the ability
				policyJump = EXECUTE;
			}
		}
    } else if (actorData.character == CHARACTER::VERGIL) {
        if (actorData.action == YAMATO_FORCE_EDGE_STINGER_LEVEL_1 || actorData.action == YAMATO_FORCE_EDGE_STINGER_LEVEL_2) {
            policyJump = BUFFER;
            const bool customCancel = CrimsonAerialTweaks::HasCustomCancelForAction(actorData, actorData.action);
            const float cancelThreshold = CrimsonAerialTweaks::GetCancelThresholdForAction(actorData, actorData.action, 0.10f);
            const float cancelTime = customCancel
                ? CrimsonAerialTweaks::GetAerialExecutionAge(actorData, actorData.action)
                : actionTimer;
            if (doingJump && cancelTime > cancelThreshold) {
                actorData.permissions = 3080; // This cancels the ability
                policyJump = EXECUTE;
            }
        }
    }
}

// From the LandCPlayer_sub_1401E04A0 detour
void ResetAirStingerOnLanding(PlayerActorData* actor) {
	if (!actor) {
		return;
	}
	if ((actor->character == CHARACTER::DANTE) || (actor->character == CHARACTER::VERGIL)) {
		actor->newAirStingerCount = 0;
	}
	CrimsonShootingStar::OnLanding(*actor);
    CrimsonAerialTweaks::OnLanding(*actor);
}

uint16 GetRotationTowardsEnemy(byte8* actorBaseAddr) {
	if (!actorBaseAddr || (actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
		return 0;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	uint8 playerIndex = (activeConfig.Actor.enable) ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = (activeConfig.Actor.enable) ? actorData.newEntityIndex : (actorData.isClone ? 1 : 0);

	if (entityIndex == ENTITY::CLONE) {
		return crimsonPlayer[playerIndex].rotationCloneTowardsEnemy;
	}
	return crimsonPlayer[playerIndex].rotationTowardsEnemy;
}

#pragma endregion

#pragma region VergilGameplay

bool BlocksMirageCloneSummonedSwords(const PlayerActorData& actorData) {
	if (!activeConfig.Actor.enable || actorData.character != CHARACTER::VERGIL) {
		return false;
	}
	if (!actorData.newIsClone || actorData.newEntityIndex != ENTITY::CLONE) {
		return false;
	}
	return !(activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger &&
		activeCrimsonGameplay.Cheats.Vergil.mirageTriggerSummonedSwords &&
		activeCrimsonGameplay.GameMode.preset == GAMEMODEPRESETS::CUSTOM);
}

void VergilTrackSwordFormationBuffer(byte8* actorBaseAddr) {
	if (!actorBaseAddr || (uintptr_t)actorBaseAddr >= 0xFFFFFFFFFF) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
	if (actorData.character != CHARACTER::VERGIL) return;
	uint8 playerIndex = (activeConfig.Actor.enable) ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = (activeConfig.Actor.enable) ? actorData.newEntityIndex : (actorData.isClone ? 1 : 0);
	auto& sf = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].swordFormationTracker :
		crimsonPlayer[playerIndex].swordFormationTrackerClone;
	if (BlocksMirageCloneSummonedSwords(actorData)) {
		sf = {};
		return;
	}
	auto gamepad = GetGamepad(actorData.newGamepad);
	auto tiltDirection = GetRelativeTiltDirection(actorData);
	bool shootDown = (activeConfig.Actor.enable) ? (gamepad.buttons[0] & GetBinding(BINDING::SHOOT)) != 0 : 
		(actorData.buttons[0] & GetBinding(BINDING::SHOOT)) != 0;
	const float spiralHoldTimer = *reinterpret_cast<const float*>(actorBaseAddr + 0x68F8);
	const float GRACE_PERIOD = 0.2f; // 200 ms grace period after input to allow for formation change
	const float graceDelta = CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier);
	bool spiralSwordsActive = *reinterpret_cast<bool*>(actorBaseAddr + 0xB598);
	// This function processes the buffered formation request towards CheckSummonedSwordFormationShortcutInput at CrimsonDetours.cpp

	if (shootDown && sf.gracePeriodTimer < GRACE_PERIOD) {
		sf.gracePeriodTimer = (std::min)(GRACE_PERIOD, sf.gracePeriodTimer + graceDelta);
	}

 	// Reset timer: counts up while Spiral Swords is NOT active
	// When it reaches RESET_DELAY, the buffered formation is cleared.
	const float RESET_DELAY = 0.3f; // 100 ms
	if (spiralHoldTimer <= 0.0f) {
		sf.resetTimer += CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier);
		if (sf.resetTimer >= RESET_DELAY) {
			if (sf.formationBuffered) {
				sf.gracePeriodTimer = 0.0f;
				sf.formationBuffered = false;
				sf.resetTimer = 0.0f;
			}
		}
	} else {
		sf.resetTimer = 0.0f;
	}

	// case 2: Blistering Swords
	// case 1: Storm Swords
	// case 0: Spiral Swords
	if (sf.gracePeriodTimer < GRACE_PERIOD && !sf.formationBuffered) {
		if (actorData.lockOn && shootDown && tiltDirection == TILT_DIRECTION::UP) {
			sf.bufferedFormation =
				activeCrimsonGameplay.Gameplay.Vergil.swordFormationsShortcut == SWORDFORMATIONSHORTCUT::INVERTED ?
					1 : 2;
		}
		else if (actorData.lockOn && shootDown && tiltDirection == TILT_DIRECTION::DOWN) {
			sf.bufferedFormation =
				activeCrimsonGameplay.Gameplay.Vergil.swordFormationsShortcut == SWORDFORMATIONSHORTCUT::INVERTED ?
					2 : 1;
		}
		else  {
			sf.bufferedFormation = 0;
		}
	
		if (sf.gracePeriodTimer > 0.05f) {
			sf.formationBuffered = true;
		}
	}
	
}

void VergilRisingStar(byte8* actorBaseAddr) {
	using namespace ACTION_VERGIL;

	if (!actorBaseAddr || (actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
		return;
	}

	if (!ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::YAMATO_RISING_STAR] || !activeCrimsonGameplay.Gameplay.General.extramoves) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
   if (!IsActiveCharacterActor(actorData)) return;
    if (actorData.character != CHARACTER::VERGIL) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	auto& playerData = GetPlayerData(playerIndex);
	auto& gamepad = GetGamepad(actorData.newGamepad);
	auto& characterData = GetCharacterData(actorData);
	auto meleeWeaponEquipped = characterData.meleeWeapons[characterData.meleeWeaponIndex];
	auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer :
		crimsonPlayer[playerIndex].actionTimerClone;
	auto& motionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer :
		crimsonPlayer[playerIndex].motionTimerClone;
    auto& inRisingStar = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].inRisingStar :
        crimsonPlayer[playerIndex].inRisingStarClone;
	auto& inYamatoHighTime = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].inYamatoHighTime :
		crimsonPlayer[playerIndex].inYamatoHighTimeClone;
	auto& risingStarInput = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].risingStarInput :
		crimsonPlayer[playerIndex].risingStarInputClone;
	static bool applied[PLAYER_COUNT][ENTITY_COUNT] = { false };
	auto& apply = applied[playerIndex][entityIndex];
	auto tiltDirection = GetRelativeTiltDirection(actorData);
	static bool closeToEnemy[PLAYER_COUNT][ENTITY_COUNT] = { false };
	auto& closeEnemy = closeToEnemy[playerIndex][entityIndex];
	auto& vergilSword = *reinterpret_cast<Sword*>(actorData.nextBaseAddr);
	cDrawReverse* vergilSwordcDraw = reinterpret_cast<cDrawReverse*>(vergilSword.weaponCDraw); // first cDraw is the katana part
	Matrix44Ptr* swordMatrix = reinterpret_cast<Matrix44Ptr*>(vergilSwordcDraw[0].bonesMatrixesPtr); // index 1 is the hilt
	cDrawReverse playerVergilcDraw = actorData.newModelData[actorData.activeModelIndexMirror]; // activeModelIndex == which DT or Non-DT model
	Matrix44Ptr* boneMatrix = reinterpret_cast<Matrix44Ptr*>(playerVergilcDraw.bonesMatrixesPtr);

	static EffekseerHandle weaponParticleHandle[PLAYER_COUNT][ENTITY_COUNT] = { 0 };
	static EffekseerHandle risingStarParticleHandle[PLAYER_COUNT][ENTITY_COUNT] = { 0 };

	// --- Melee button hold timer ---
	constexpr float MELEE_HOLD_TIME = 0.2f; // 200 ms

	bool meleeDown = (gamepad.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) != 0;

	if (meleeDown) {
		risingStarInput.meleeButtonHold += CrimsonClock::DeltaTime();
	} else {
		risingStarInput.meleeButtonHold = 0.0f;
	}

	static bool meleeReleasedDuringRapidSlash[PLAYER_COUNT][ENTITY_COUNT] = { false };
	if (actorData.action == YAMATO_RAPID_SLASH_LEVEL_1 || actorData.action == YAMATO_RAPID_SLASH_LEVEL_2) {
		if (!meleeDown && actionTimer > 0.05f) { // Short grace period
			risingStarInput.meleeReleasedRisingStar = true;
		}
	} else if (actionTimer <= 0.0f) {
		risingStarInput.meleeReleasedRisingStar = false;
	}
	// ------------------------------

	// Reset closeEnemy each frame
	closeEnemy = false;

	if (actorData.lockOnData.targetBaseAddr60 != nullptr) {
		auto& targetActorData = *reinterpret_cast<ActorDataBase*>(actorData.lockOnData.targetBaseAddr60 - 0x60);

		glm::vec3 playerPos(actorData.position.x, actorData.position.y, actorData.position.z);
		glm::vec3 enemyPos(targetActorData.position.x, targetActorData.position.y, targetActorData.position.z);

		float distanceToPlayer = glm::distance(playerPos, enemyPos);

		if (distanceToPlayer <= 100.0f) {
			closeEnemy = true;
		}
	}

	// Improved transition logic:
	// Only allow transition if action is YAMATO_RAPID_SLASH_LEVEL_2 and timer is in the correct window
	// and either the button is held long enough OR player is close to an enemy and button is held long enough
	bool canTransition =
		(actorData.action == YAMATO_RAPID_SLASH_LEVEL_2 || actorData.action == YAMATO_RAPID_SLASH_LEVEL_1) &&
		actionTimer > 0.57f && actionTimer < 0.60f &&
		risingStarInput.meleeButtonHold >= MELEE_HOLD_TIME &&
		!risingStarInput.meleeReleasedRisingStar &&
		meleeWeaponEquipped == WEAPON::YAMATO_VERGIL;

	bool canTransitionClose =
		(actorData.action == YAMATO_RAPID_SLASH_LEVEL_2 || actorData.action == YAMATO_RAPID_SLASH_LEVEL_1) &&
		closeEnemy &&
		risingStarInput.meleeButtonHold >= MELEE_HOLD_TIME &&
		!risingStarInput.meleeReleasedRisingStar &&
		meleeWeaponEquipped == WEAPON::YAMATO_VERGIL;

	// TRIGGER RISING STAR
	// Only allow transition once per action
	if ((canTransition || canTransitionClose)) {
		actorData.action = BEOWULF_RISING_SUN;
        if (!inRisingStar) {
			CrimsonAnimation::SwapArchive(actorBaseAddr, MOTION_GROUP_VERGIL::BEOWULF, newRisingStar_pl021_00_4, { BEOWULF_RISING_SUN });
        }

		CrimsonAnimation::PlayOptions risingStarOptions;
		risingStarOptions.initialFrame = 20.0f;
		risingStarOptions.loopMode = 0;
		risingStarOptions.returnToIdle = false;
		CrimsonAnimation::Play(actorBaseAddr, MOTION_GROUP_VERGIL::BEOWULF, 11, nullptr, risingStarOptions);
		actorData.recoverState[0] = 1;
		CrimsonReversedCalls::ApplyNewYInertiaCPl_sub_1401FD110((uintptr_t)&actorData, 1, 1.0f, -1.15f);

		CrimsonEfkPreload::risingStar_PoseHit_Handle = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::risingStar_PoseHit_Handle, CrimsonEfkPreload::risingStar_PoseHit_Path, 40.0f);
		risingStarParticleHandle[playerIndex][entityIndex] = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::risingStar_PoseHit_Handle, boneMatrix->matrix1, &actorData);
		uint32_t vergilColor = CrimsonUtil::HexToAABBGGRR(0x522BFFFF);
		//CrimsonEfk::SetAllColor(risingStarParticleHandle[playerIndex][entityIndex], vergilColor);
        
		 inRisingStar = true;
		 CrimsonPatches::ToggleKillRisingSunEffects(true);
	}

	// Reset apply flag when action changes away from YAMATO_RAPID_SLASH_LEVEL_2
	if ((actorData.action == BEOWULF_RISING_SUN && actionTimer > 1.7f) || 
		(actorData.action != BEOWULF_RISING_SUN && actorData.action != YAMATO_RAPID_SLASH_LEVEL_2 &&
			actorData.action != YAMATO_RAPID_SLASH_LEVEL_1) ||
        (actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_AIR_TRICK ||
            actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_TRICK_DOWN ||
            actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_TRICK_UP ||
			actorData.eventData[0].event == ACTOR_EVENT::JUMP ||
			actorData.eventData[0].event == ACTOR_EVENT::JUMP_CANCEL
        ) || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1 ||
		actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2 && inRisingStar) {
		inRisingStar = false;
		CrimsonPatches::ToggleKillRisingSunEffects(false);
	}

	if (inRisingStar && actorData.newAirRisingSunCount > 0) {
		actorData.newAirRisingSunCount = 0; // Prevents Rising Star from consuming Air Rising Sun's counts.
	}


	
	if (inRisingStar) {
		// Apply Gravity
		if (actionTimer >= 1.03f) {
			CrimsonReversedCalls::TriggerCPlayerGravity_sub_1401FB300((uintptr_t)&actorData, actorData.inertiaRotation, 1.0f);
			actorData.verticalPullMultiplier = -1.15f;
			CrimsonReversedCalls::ApplyNewXInertiaCPl_sub_1401FD050((uintptr_t)&actorData, 0.0f, 0.0f);
		}
		if (actorData.verticalPull < 0.0f &&
			CrimsonReversedCalls::IsCPlGrounded_sub_1401E8470((uintptr_t)&actorData, actorData.verticalPull)) {

			CrimsonReversedCalls::LandCPlayer_sub_1401E04A0((uintptr_t)&actorData);
		}

		// Controlling Yamato's visibility and parenting during Rising Star.
		if (motionTimer >= 0.09f && motionTimer < 1.33f) {
			actorData.weaponMotionState[7] = 2;
			vergilSword.hideYamatoTip = false;
		}
		else {
			actorData.weaponMotionState[7] = 1;
			vergilSword.hideYamatoTip = true;
		}
	}

	// Complementing Guetto Yamato vfx by hiding the sword during Rising Star and Yamato High Time since the 
	// sword isn't parented to the hand's bone properly (and needs animation).
	// 	static bool shouldHide[PLAYER_COUNT][ENTITY_COUNT];
	// 	shouldHide[playerIndex][entityIndex] = inRisingStar || inYamatoHighTime;
	// 	vergilSwordcDraw[0].visible = !shouldHide[playerIndex][entityIndex];
}

void VergilYamatoHighTime(byte8* actorBaseAddr) {
	using namespace ACTION_VERGIL;

	if (!actorBaseAddr || (actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
		return;
	}

	if (!ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::YAMATO_HIGH_TIME] || !activeCrimsonGameplay.Gameplay.General.extramoves) {
		return;
	}

	//if (!ExpConfig::missionExpDataVergil.funnymodunlock[HIGH_TIME_ENUM_VALUE]) {
	//	return
	//}

	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
	if (actorData.character != CHARACTER::VERGIL) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	auto& playerData = GetPlayerData(playerIndex);
	auto& gamepad = GetGamepad(actorData.newGamepad);
	auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer :
		crimsonPlayer[playerIndex].actionTimerClone;
	auto& motionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer :
		crimsonPlayer[playerIndex].motionTimerClone;
	auto tiltDirection = GetRelativeTiltDirection(actorData);
	auto& characterData = GetCharacterData(actorData);
	auto meleeWeaponEquipped = characterData.meleeWeapons[characterData.meleeWeaponIndex];
	auto& vergilSword = *reinterpret_cast<Sword*>(actorData.nextBaseAddr);
	cDrawReverse* vergilSwordcDraw = reinterpret_cast<cDrawReverse*>(vergilSword.weaponCDraw); // first cDraw is the katana part
	Matrix44Ptr* swordMatrix = reinterpret_cast<Matrix44Ptr*>(vergilSwordcDraw[0].bonesMatrixesPtr); // index 1 is the hilt
	cDrawReverse playerVergilcDraw = actorData.newModelData[actorData.activeModelIndexMirror]; // activeModelIndex == which DT or Non-DT model
	Matrix44Ptr* playerBoneMatrix = reinterpret_cast<Matrix44Ptr*>(playerVergilcDraw.bonesMatrixesPtr);
	static EffekseerHandle weaponParticleHandle[PLAYER_COUNT][ENTITY_COUNT] = { 0 };
	auto& yamatoGroundedHighTimeHandle = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].yamatoGroundedHighTimeHandle :
		crimsonPlayer[playerIndex].yamatoGroundedHighTimeHandleClone;
	auto& inRisingStar = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].inRisingStar :
		crimsonPlayer[playerIndex].inRisingStarClone;
	auto& inYamatoHighTime = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].inYamatoHighTime :
		crimsonPlayer[playerIndex].inYamatoHighTimeClone;
	static bool playedGroundedHighTimeGuetto[PLAYER_COUNT][ENTITY_COUNT] = { false };

	static float meleeButtonHold[PLAYER_COUNT][ENTITY_COUNT] = {};
	constexpr float MELEE_HOLD_TIME = 0.3f;

	const bool meleeDown = (gamepad.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) != 0;

	if (meleeDown) {
		// Use the same clock as the Upper Slash window so DT/Turbo don't outrun the hold.
		meleeButtonHold[playerIndex][entityIndex] += CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier);
	}
	else {
		meleeButtonHold[playerIndex][entityIndex] = 0.0f;
	}

	static bool meleeReleasedDuringUpperSlash[PLAYER_COUNT][ENTITY_COUNT] = { false };
	if (actorData.action == YAMATO_UPPER_SLASH_PART_1) {
		if (!meleeDown && actionTimer > 0.05f) { // Short grace period
			meleeReleasedDuringUpperSlash[playerIndex][entityIndex] = true;
		}
	}
	else {
		meleeReleasedDuringUpperSlash[playerIndex][entityIndex] = false;
	}

	if (actorData.action == YAMATO_UPPER_SLASH_PART_1
		&& actionTimer > 0.36f && actionTimer < 0.4f && meleeDown
		&& meleeButtonHold[playerIndex][entityIndex] >= MELEE_HOLD_TIME
		&& !meleeReleasedDuringUpperSlash[playerIndex][entityIndex]
		&& meleeWeaponEquipped == WEAPON::YAMATO_VERGIL) {

		actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO_FORCE_EDGE] = newYamatoHighTime_pl021_00_5; // Swap Force Edge High Time animation
		actorData.action = YAMATO_FORCE_EDGE_HIGH_TIME;
		PlayAnimation_1EFB90(actorData, 5, 7, 20.0f, 0, 0, -1);
		actorData.recoverState[0] = 1;
		inYamatoHighTime = true;
	}

	//Swapback to regular Force Edge High Time animation if action is different
	if (actorData.action != YAMATO_FORCE_EDGE_HIGH_TIME &&
		actorData.action != YAMATO_UPPER_SLASH_PART_1 &&
		actorData.action != YAMATO_UPPER_SLASH_PART_2
		&& actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO_FORCE_EDGE] == newYamatoHighTime_pl021_00_5) {
		actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO_FORCE_EDGE] = File_staticFiles[pl021_00_5];
	}

	if ((actorData.action != YAMATO_FORCE_EDGE_HIGH_TIME_LAUNCH &&
		actorData.action != YAMATO_FORCE_EDGE_HIGH_TIME &&
		actorData.action != YAMATO_UPPER_SLASH_PART_1 && actorData.action != YAMATO_UPPER_SLASH_PART_2) ||
		actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {
		inYamatoHighTime = false;
	}

	CrimsonYamato::UpdateYamatoHighTime(actorBaseAddr, inYamatoHighTime);

// 	static bool shouldHide[PLAYER_COUNT][ENTITY_COUNT];
// 	shouldHide[playerIndex][entityIndex] = inRisingStar || inYamatoHighTime;
// 	vergilSwordcDraw[0].visible = !shouldHide[playerIndex][entityIndex];

	// GROUMDED Yamato High Time OUTSOURCED to SetAction(); in Actor.cpp
}

float ComputeDynamicJDCHoldTime(const PlayerActorData& actorData, bool inAir, bool inRisingStar, bool startedInAir) {
	using namespace ACTION_VERGIL;
	constexpr float MELEE_HOLD_TIME_GROUNDED = 0.6f;
	constexpr float MELEE_HOLD_TIME_AIR = 0.5f;
	auto& jCut = (actorData.newEntityIndex == 0) ? crimsonPlayer[actorData.newPlayerIndex].jCut : 
		crimsonPlayer[actorData.newPlayerIndex].jCutClone;

	if (actorData.action == YAMATO_COMBO_PART_3) {
		return 1.88f;
	}
	else if (actorData.action == YAMATO_RAPID_SLASH_LEVEL_1 || actorData.action == YAMATO_RAPID_SLASH_LEVEL_2) {
		return 1.0f; 
	}
	else if (actorData.action == YAMATO_UPPER_SLASH_PART_2) {
		return 2.07f; 
	}
	if (actorData.action == YAMATO_FORCE_EDGE_COMBO_PART_4) {
		return 2.89f;
	}
	else if (actorData.action == YAMATO_FORCE_EDGE_HIGH_TIME &&
		actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO_FORCE_EDGE] == newYamatoHighTime_pl021_00_5) {
		return 1.53f;
	}
	else if ((actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1 ||
		actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_2) &&
		jCut.state == JDC_STATE::NORMAL_GROUNDED) {
		return 1.4f;
	}
	else if ((actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1 ||
		actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_2) &&
		jCut.state == JDC_STATE::JUST_FRAME_GROUNDED) {
		return 0.5f;
	}
	else if ((actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1 ||
		actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_2) &&
		jCut.state == JDC_STATE::NORMAL_AIR) {
		return 0.5f;
	}
	else if ((actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1 ||
		actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_2) &&
		jCut.state == JDC_STATE::JUST_FRAME_AIR) {
		return 0.5f;
	}
	else if (inRisingStar) {
		return 1.0f; 
	}

	return startedInAir ? MELEE_HOLD_TIME_AIR : MELEE_HOLD_TIME_GROUNDED;
}

void AirJDCCancellingController(byte8* actorBaseAddr) {
	using namespace ACTION_VERGIL;
	using namespace NEXT_ACTION_REQUEST_POLICY;

	if (!actorBaseAddr || (actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
		return;
	}

	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
	if (actorData.character != CHARACTER::VERGIL) return;
	auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));
	auto tiltDirection = GetRelativeTiltDirection(actorData);

	auto playerIndex = actorData.newPlayerIndex;
	if (playerIndex >= PLAYER_COUNT) {
		playerIndex = 0;
	}

	auto characterIndex = actorData.newCharacterIndex;
	auto entityIndex = actorData.newEntityIndex;


	auto& playerData = GetPlayerData(playerIndex);
	auto& gamepad = GetGamepad(actorData.newGamepad);
	auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer :
		crimsonPlayer[playerIndex].actionTimerClone;
	auto& movePart = actorData.recoverState[0];

	static bool executes[PLAYER_COUNT][ENTITY_COUNT] = {};
	static bool prevStyleButton[PLAYER_COUNT][ENTITY_COUNT] = {};
	static float cancelTimers[PLAYER_COUNT][ENTITY_COUNT] = {};
	static float timerSinceMovePart2[PLAYER_COUNT][ENTITY_COUNT] = {};

	constexpr float COOLDOWN_MS = 700.0f;
	constexpr float MOVE_PART_2_CANCEL_WINDOW = 300.0f; // seconds

	float deltaTime = CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier) * 1000.0f; // to ms

	// Detect style button press (edge, not hold) for trick cancels
	bool styleButtonDown = (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) != 0;
	bool styleButtonPressed = styleButtonDown && !prevStyleButton[playerIndex][entityIndex];
	prevStyleButton[playerIndex][entityIndex] = styleButtonDown;

	// Detect melee button hold (NOT edge) for melee cancels —
	// the player is already holding melee to charge the next JDC,
	// so an edge detector would never fire.
	bool meleeButtonDown = (actorData.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) != 0;

	auto& execute = executes[playerIndex][entityIndex];
	auto& timer = cancelTimers[playerIndex][entityIndex];
	auto& timerMovePart2 = timerSinceMovePart2[playerIndex][entityIndex];

	if (timer > 0.0f) {
		timer -= deltaTime;
		if (timer < 0.0f) timer = 0.0f;
	}

	if (actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1 || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2) {
		if (movePart >= 2) {
			timerMovePart2 += deltaTime;
		}
		else {
			timerMovePart2 = 0.0f;
		}
	}
	else {
		timerMovePart2 = 0.0f;
	}

	// ── Style Trick Cancels (edge-based, share cooldown via execute flag) ──
	bool canCancel = false;

	if (actorData.character == CHARACTER::VERGIL) {
		// Darkslayer Trick Cancel (ground)
		if (actorData.state != STATE::IN_AIR && actorData.state != 65538 && styleButtonPressed) {
			canCancel = true;
		}
		// TRICK UP (air)
		else if ((actorData.state & STATE::IN_AIR) && styleButtonPressed && lockOn && tiltDirection == TILT_DIRECTION::UP && actorData.trickUpCount > 0) {
			canCancel = true;
		}
		// TRICK DOWN (air)
		else if ((actorData.state & STATE::IN_AIR) && styleButtonPressed && lockOn && tiltDirection == TILT_DIRECTION::DOWN && actorData.trickDownCount > 0) {
			canCancel = true;
		}
		// AIR TRICK (air)
		else if ((actorData.state & STATE::IN_AIR) && styleButtonPressed &&
			(((lockOn && tiltDirection == TILT_DIRECTION::NEUTRAL) || !lockOn) && actorData.airTrickCount > 0)) {
			canCancel = true;
		}
	}

	if (canCancel && execute && timer <= 0.0f) {
		execute = false;
		timer = COOLDOWN_MS;
	}
	else if (!styleButtonDown) {
		execute = true;
	}

	bool doingJump = (actorData.buttons[0] & GetBinding(BINDING::JUMP));
	auto& closeToEnemy = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].isCloseToEnemy : crimsonPlayer[playerIndex].isCloseToEnemyClone;

	auto& policyMelee = actorData.nextActionRequestPolicy[MELEE_ATTACK];
	auto& policyTrick = actorData.nextActionRequestPolicy[TRICKSTER_DARK_SLAYER];
	auto& policyJump = actorData.nextActionRequestPolicy[JUMP_ROLL];

	if ((actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1 || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2) && actorData.state & STATE::IN_AIR) {
		policyTrick = BUFFER;

		// ── Melee Cancel (hold-based, independent from style trick cooldown) ──
		if (timerMovePart2 >= MOVE_PART_2_CANCEL_WINDOW && meleeButtonDown) {
			policyMelee = EXECUTE;
		}
		else {
			policyMelee = BUFFER;
		}

		// ── Style Trick Cancel (edge-based, respects execute flag) ──
		if (timerMovePart2 >= MOVE_PART_2_CANCEL_WINDOW && execute) {
			actorData.permissions = 3080; // This is a soft version of Reset Permissions.
			if (styleButtonPressed)
				policyTrick = EXECUTE;
		}
	}
}

struct AerialJdcTuning {
	float popUpInertia;
	float popUpHoldFrame; // keeps re-applying the pop until this frame, 0 = single pop
	float floatMultiplier;
	float floatMultiplierEnd;
	float floatRampStartFrame;
	float freeFallMultiplier;
	float fallStartFrame;
	float xInertiaCap;
	float xInertiaDivisor;
	float xInertiaMultiplier;
};
struct AerialJdcPreset {
	const char* name;
	AerialJdcTuning jf;
	AerialJdcTuning regular;
	bool skipDivisorOnChain;
};
// Frames are actionTimer * 60
static constexpr AerialJdcPreset kAerialJdcPresets[] = {
	{ "Regular Inertia",
		{ 2.500f, 0.00f, -0.270f, -0.270f, 37.20f, -1.500f, 37.20f, 10.00f, 2.230f, 0.050f },
		{ 1.450f, 0.00f, -0.200f, -0.270f, 25.70f, -1.500f, 37.70f, 10.00f, 3.040f, 0.050f },
		true },
	{ "High Inertia",
		{ 2.500f, 0.00f, -0.270f, -0.270f, 37.20f, -1.500f, 37.20f, 10.00f, 1.750f, 0.050f },
		{ 1.450f, 0.00f, -0.200f, -0.270f, 25.70f, -1.500f, 37.70f, 10.00f, 1.870f, 0.050f },
		true },
};
static int s_aerialJdcPresetIndex = 1; // High Inertia equipped for now
static AerialJdcTuning s_aerialJdcJF = kAerialJdcPresets[1].jf;
static AerialJdcTuning s_aerialJdcRegular = kAerialJdcPresets[1].regular;
// Chained air JDCs (any JF/regular combo) keep their pull instead of dividing it again
static bool s_aerialJdcSkipDivisorOnChain = kAerialJdcPresets[1].skipDivisorOnChain;
static bool s_aerialJdcStartApplied[PLAYER_COUNT][ENTITY_COUNT] = {};
// ExecuteJDCMove_sub_14021C8A0's recovery overwrites horizontalPull with root motion through CPlSetMoveFromRootMotion_sub_1401FC4F0, so we keep our own
static float s_aerialJdcPull[PLAYER_COUNT][ENTITY_COUNT] = {};
static float s_aerialJdcPullMult[PLAYER_COUNT][ENTITY_COUNT] = {};
static bool s_aerialJdcPullActive[PLAYER_COUNT][ENTITY_COUNT] = {};
static uint8 s_aerialJdcLastMovePart[PLAYER_COUNT][ENTITY_COUNT] = {};

struct JdcChargeFeedbackTuning {
	bool elecOnWindowExit;   // false = elec starts with the glint, true = once the JF window has passed
	float startupDelayFrames;
	int fadeOutMs;
	float startupVolume;
	float chargeVolume;
	float loopVolume;
	int loopStartMs;
	int loopEndMs;           // 0 = file end
	float elecLoopStartFrame;
	float elecRestartFrame;  // 0 = when the effect ends
	float constLoopStartFrame;
	float constRestartFrame; // 0 = when the effect ends
	int constFadeOutMs;
	float dtOffset[3];       // local offset on the DT blade
};
static constexpr JdcChargeFeedbackTuning kJdcChargeFeedbackDefaults = { true, 8.00f, 256, 19.40f, 6.50f, 25.00f, 900, 4450, 0.00f, 50.00f, 30.00f, 50.00f, 256, { 0.00f, 0.00f, 0.00f } };
static JdcChargeFeedbackTuning s_jdcChargeFeedback = kJdcChargeFeedbackDefaults;

struct JdcPairedOverlap {
	CrimsonEfk::EffectVariantPair current;
	CrimsonEfk::EffectVariantPair tail;
};
static bool JdcPairAnyLive(const CrimsonEfk::EffectVariantPair& pair) {
	return (pair.primary >= 0 && CrimsonEfk::IsPlaying(pair.primary)) ||
		(pair.alternate >= 0 && CrimsonEfk::IsPlaying(pair.alternate));
}

// Temporary opt-in [JDC Trace] diagnostics, runtime-only toggle in Vergil Aerial Tweaks.
struct JdcInputTraceState {
	const PlayerActorData* owner = nullptr;
	bool seen = false;
	bool held = false;
	uint8 action = 0;
	uint32 event = 0;
	uint8 recover = 0;
	uint32 queuedWeapon = 0;
	uint32 activeWeapon = 0;
	bool weaponLocked = false;
};

struct JdcChargeTraceState {
	const PlayerActorData* owner = nullptr;
	bool seen = false;
	const char* reason = nullptr;
	bool melee = false;
	uint8 action = 0;
	uint32 event = 0;
	uint8 recover = 0;
	bool initialized = false;
	bool buffered = false;
	bool bufferedHold = false;
	bool jf = false;
	bool late = false;
	bool eligible = false;
	uint32 count = 0;
	uint32 limit = 0;
	uint8 jdcState = 0;
	uint32 queuedWeapon = 0;
	uint32 activeWeapon = 0;
	bool weaponLocked = false;
	bool dead = false;
	bool devil = false;
	bool inAir = false;
	std::chrono::steady_clock::time_point nextHeartbeat{};
};

struct JdcLoopTraceState {
	const PlayerActorData* owner = nullptr;
	bool seen = false;
	bool wanted = false;
	bool bone = false;
	bool live = false;
	bool shown = false;
};

static JdcInputTraceState s_jdcInputTrace[PLAYER_COUNT][ENTITY_COUNT];
static JdcChargeTraceState s_jdcChargeTrace[PLAYER_COUNT][ENTITY_COUNT];
static JdcLoopTraceState s_jdcConstTrace[PLAYER_COUNT][ENTITY_COUNT];
static JdcLoopTraceState s_jdcElecTrace[PLAYER_COUNT][ENTITY_COUNT];

static std::atomic_bool s_jdcTraceRequested{ false };
static bool s_jdcTraceActive = false;

static void ResetJdcTraceState() {
	for (int playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		for (int entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex) {
			s_jdcInputTrace[playerIndex][entityIndex] = {};
			s_jdcChargeTrace[playerIndex][entityIndex] = {};
			s_jdcConstTrace[playerIndex][entityIndex] = {};
			s_jdcElecTrace[playerIndex][entityIndex] = {};
		}
	}
}

static bool SyncJdcTraceEnabled() {
	const bool requested = s_jdcTraceRequested.load(std::memory_order_relaxed);
	if (requested != s_jdcTraceActive) {
		s_jdcTraceActive = requested;
		ResetJdcTraceState();
		Log("[JDC Trace] %s", requested ? "begin" : "end");
	}
	return requested;
}

static void TraceJdcLoop(const char* kind, PlayerActorData& actorData, int playerIndex, int entityIndex,
	JdcLoopTraceState& snap, bool wanted, EffekseerRefHandle asset, bool bone, bool shown,
	const JdcPairedOverlap& loop) {
	if (!s_jdcTraceActive) {
		return;
	}
	const EffekseerHandle current = loop.current.TimingHandle();
	const bool live = JdcPairAnyLive(loop.current);
	const auto* owner = &actorData;
	if (snap.seen && snap.owner == owner && snap.wanted == wanted && snap.bone == bone &&
		snap.live == live && snap.shown == shown) {
		return;
	}
	const EffekseerHandle tail = loop.tail.TimingHandle();
	const bool tailLive = JdcPairAnyLive(loop.tail);
	snap.owner = owner;
	snap.seen = true;
	snap.wanted = wanted;
	snap.bone = bone;
	snap.live = live;
	snap.shown = shown;
	Log("[JDC Trace] fx slot=%u/%u owner=%llX kind=%s wanted=%u asset=%llX bone=%u cur=%d curLive=%u tail=%d tailLive=%u shown=%u vis=%u",
		static_cast<unsigned>(playerIndex), static_cast<unsigned>(entityIndex),
		static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(owner)), kind,
		wanted ? 1u : 0u, static_cast<unsigned long long>(asset), bone ? 1u : 0u,
		current, live ? 1u : 0u, tail, tailLive ? 1u : 0u,
		shown ? 1u : 0u, (live && shown) ? 1u : 0u);
}

void TraceJdcInput(PlayerActorData& actorData) {
	const bool trace = SyncJdcTraceEnabled();
	if (!trace) {
		return;
	}
	if (actorData.character != CHARACTER::VERGIL) {
		return;
	}
	uint8 playerIndex = 0;
	uint8 entityIndex = ENTITY::MAIN;
	if (activeConfig.Actor.enable) {
		playerIndex = actorData.newPlayerIndex;
		entityIndex = actorData.newEntityIndex;
		if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) {
			return;
		}
		if (!IsActiveCharacterActor(actorData)) {
			auto& snap = s_jdcInputTrace[playerIndex][entityIndex];
			if (snap.owner == &actorData) {
				snap = {};
			}
			return;
		}
	} else if (actorData.isClone) {
		entityIndex = ENTITY::CLONE;
	}

	uint8 gamepadIndex = 0;
	if (activeConfig.Actor.enable) {
		gamepadIndex = actorData.newGamepad;
	}
	const bool clone = entityIndex == ENTITY::CLONE;
	const byte16 rawButtons = clone ? actorData.buttons[0] : GetGamepad(gamepadIndex).buttons[0];
	const byte16 meleeMask = GetBinding(BINDING::MELEE_ATTACK);
	const bool meleeDown = (rawButtons & meleeMask) != 0;
	const bool actorMelee = (actorData.buttons[0] & meleeMask) != 0;
	const uint32 event = actorData.eventData[0].event;
	const uint8 recover = actorData.recoverState[0];
	auto& snap = s_jdcInputTrace[playerIndex][entityIndex];

	auto logInput = [&](const char* edge) {
		Log("[JDC Trace] input slot=%u/%u owner=%llX edge=%s rawMelee=%u actorMelee=%u raw=0x%X action=%u event=%u recover=%u motion=%u/%u queuedW=%u activeW=%u lock=%u dead=%u devil=%u inAir=%u",
			static_cast<unsigned>(playerIndex), static_cast<unsigned>(entityIndex),
			static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&actorData)),
			edge, meleeDown ? 1u : 0u, actorMelee ? 1u : 0u,
			static_cast<unsigned>(rawButtons), static_cast<unsigned>(actorData.action),
			static_cast<unsigned>(event), static_cast<unsigned>(recover),
			static_cast<unsigned>(actorData.motionData[0].index), static_cast<unsigned>(actorData.motionData[0].group),
			static_cast<unsigned>(actorData.queuedMeleeWeaponIndex), static_cast<unsigned>(actorData.activeMeleeWeaponIndex),
			actorData.weaponSwitchLocked ? 1u : 0u, actorData.dead ? 1u : 0u, actorData.devil ? 1u : 0u,
			(actorData.state & STATE::IN_AIR) ? 1u : 0u);
	};

	if (!snap.seen || snap.owner != &actorData) {
		snap = {};
		snap.owner = &actorData;
		snap.seen = true;
		snap.held = meleeDown;
		snap.action = actorData.action;
		snap.event = event;
		snap.recover = recover;
		snap.queuedWeapon = actorData.queuedMeleeWeaponIndex;
		snap.activeWeapon = actorData.activeMeleeWeaponIndex;
		snap.weaponLocked = actorData.weaponSwitchLocked;
		if (!meleeDown) {
			return;
		}
		logInput("held");
		return;
	}

	const bool heldChanged = meleeDown != snap.held;
	const bool stateChanged = snap.action != actorData.action || snap.event != event ||
		snap.recover != recover || snap.queuedWeapon != actorData.queuedMeleeWeaponIndex ||
		snap.activeWeapon != actorData.activeMeleeWeaponIndex || snap.weaponLocked != actorData.weaponSwitchLocked;
	if (heldChanged) {
		logInput(meleeDown ? "press" : "release");
	} else if (meleeDown && stateChanged) {
		logInput("change");
	}
	snap.held = meleeDown;
	snap.action = actorData.action;
	snap.event = event;
	snap.recover = recover;
	snap.queuedWeapon = actorData.queuedMeleeWeaponIndex;
	snap.activeWeapon = actorData.activeMeleeWeaponIndex;
	snap.weaponLocked = actorData.weaponSwitchLocked;
}

static constexpr float kAerialJdcFrameMin   = -1.0f;
static constexpr float kAerialJdcFrameMax   = 200.0f;
static constexpr float kAerialJdcInertiaMin = -100.0f;
static constexpr float kAerialJdcInertiaMax = 100.0f;
static constexpr float kAerialJdcCapMin     = 0.0f;
static constexpr float kAerialJdcCapMax     = 1000.0f;
static constexpr float kAerialJdcDivisorMin = 0.01f;
static constexpr float kAerialJdcDivisorMax = 10.0f;

static float ClampAerialJdcFinite(float value, float minValue, float maxValue, float fallback) {
	if (!std::isfinite(value)) {
		value = fallback;
	}
	return (std::clamp)(value, minValue, maxValue);
}

static void ClampAerialJdcTuning(AerialJdcTuning& tuning, const AerialJdcTuning& defaults) {
	tuning.popUpInertia = ClampAerialJdcFinite(tuning.popUpInertia, kAerialJdcInertiaMin, kAerialJdcInertiaMax, defaults.popUpInertia);
	tuning.popUpHoldFrame = ClampAerialJdcFinite(tuning.popUpHoldFrame, kAerialJdcFrameMin, kAerialJdcFrameMax, defaults.popUpHoldFrame);
	tuning.floatMultiplier = ClampAerialJdcFinite(tuning.floatMultiplier, kAerialJdcInertiaMin, kAerialJdcInertiaMax, defaults.floatMultiplier);
	tuning.floatMultiplierEnd = ClampAerialJdcFinite(tuning.floatMultiplierEnd, kAerialJdcInertiaMin, kAerialJdcInertiaMax, defaults.floatMultiplierEnd);
	tuning.floatRampStartFrame = ClampAerialJdcFinite(tuning.floatRampStartFrame, kAerialJdcFrameMin, kAerialJdcFrameMax, defaults.floatRampStartFrame);
	tuning.freeFallMultiplier = ClampAerialJdcFinite(tuning.freeFallMultiplier, kAerialJdcInertiaMin, kAerialJdcInertiaMax, defaults.freeFallMultiplier);
	tuning.fallStartFrame = ClampAerialJdcFinite(tuning.fallStartFrame, kAerialJdcFrameMin, kAerialJdcFrameMax, defaults.fallStartFrame);
	tuning.xInertiaCap = ClampAerialJdcFinite(tuning.xInertiaCap, kAerialJdcCapMin, kAerialJdcCapMax, defaults.xInertiaCap);
	tuning.xInertiaDivisor = ClampAerialJdcFinite(tuning.xInertiaDivisor, kAerialJdcDivisorMin, kAerialJdcDivisorMax, defaults.xInertiaDivisor);
	tuning.xInertiaMultiplier = ClampAerialJdcFinite(tuning.xInertiaMultiplier, kAerialJdcInertiaMin, kAerialJdcInertiaMax, defaults.xInertiaMultiplier);
}

void ApplyJDCFlyingArc(byte8* actorBaseAddr) {
	using namespace ACTION_VERGIL;
	if (!actorBaseAddr || (actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer :
		crimsonPlayer[playerIndex].actionTimerClone;
	auto gamepad = GetGamepad(actorData.newGamepad);

	bool inNormalAirJdc =
		(actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1 || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2) &&
		(actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO] == newJudgementCutAir_pl021_00_3);

	bool inJFAirJdc =
		(actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1 || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2) &&
		(actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO] == newJudgementCutAirJF_pl021_00_3);

	bool inAnyAirJdc = inNormalAirJdc || inJFAirJdc;

	auto& policyMelee = actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::MELEE_ATTACK];
	auto& policyTrick = actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::TRICKSTER_DARK_SLAYER];

	if (actorData.action == DARK_SLAYER_TRICK_DOWN &&
		actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_TRICK_DOWN) {

		actorData.horizontalPull = 25.0f;

		int32 rotationDelta = static_cast<int32>(static_cast<uint16>(actorData.inertiaRotation - actorData.rotation));
		if (rotationDelta > 0x7FFF) {
			// Recenter to signed shortest-arc delta.
			rotationDelta -= 0x10000;
		}
		int32 rotationDeltaAbs = (rotationDelta >= 0) ? rotationDelta : -rotationDelta;

		// Only invert if currently moving forward (delta < 90°), so trick down always sends player backward.
		if (rotationDeltaAbs < 0x4000) {
			// 0x8000 is half-turn in uint16-space (180° = pi radians), so this inverts inertia direction.
			actorData.inertiaRotation = static_cast<uint16>(actorData.inertiaRotation + 0x8000);
		}
		
	}

	if (!inAnyAirJdc) {
		s_aerialJdcStartApplied[playerIndex][entityIndex] = false;
	}

	if (!(inAnyAirJdc && actorData.eventData[0].event == ACTOR_EVENT::ATTACK) && s_aerialJdcPullActive[playerIndex][entityIndex]) {
		if (s_aerialJdcLastMovePart[playerIndex][entityIndex] == 3 &&
			actorData.eventData[0].event == ACTOR_EVENT::JUMP &&
			(actorData.state & STATE::IN_AIR)) {
			// Recovery ended into the fall, carry our pull over
			actorData.horizontalPull = s_aerialJdcPull[playerIndex][entityIndex];
			actorData.horizontalPullMultiplier = s_aerialJdcPullMult[playerIndex][entityIndex];
		}
		s_aerialJdcPullActive[playerIndex][entityIndex] = false;
		s_aerialJdcLastMovePart[playerIndex][entityIndex] = 0;
	}

	if (inAnyAirJdc && actorData.eventData[0].event == ACTOR_EVENT::ATTACK) {

		auto& tuning = inJFAirJdc ? s_aerialJdcJF : s_aerialJdcRegular;
		ClampAerialJdcTuning(tuning, inJFAirJdc ? kAerialJdcPresets[s_aerialJdcPresetIndex].jf : kAerialJdcPresets[s_aerialJdcPresetIndex].regular);
		float frame = actionTimer * 60.0f;
		auto& startApplied = s_aerialJdcStartApplied[playerIndex][entityIndex];

		if (actionTimer <= 0.02f && !startApplied) {
			CrimsonReversedCalls::ApplyNewYInertiaCPl_sub_1401FD110((uintptr_t)&actorData, 1, tuning.popUpInertia, tuning.floatMultiplier);
			bool chained = s_aerialJdcPullActive[playerIndex][entityIndex];
			float source = chained ? s_aerialJdcPull[playerIndex][entityIndex] : actorData.horizontalPull;
			float pull = (std::min)(source, tuning.xInertiaCap);
			if (!(chained && s_aerialJdcSkipDivisorOnChain)) {
				pull /= tuning.xInertiaDivisor;
			}
			float mult = (std::fabs(pull) < 0.01f) ? 0.0f : -std::copysign(std::fabs(tuning.xInertiaMultiplier), pull);
			CrimsonReversedCalls::ApplyNewXInertiaCPl_sub_1401FD050((uintptr_t)&actorData, pull, mult);
			s_aerialJdcPull[playerIndex][entityIndex] = actorData.horizontalPull;
			s_aerialJdcPullMult[playerIndex][entityIndex] = actorData.horizontalPullMultiplier;
			s_aerialJdcPullActive[playerIndex][entityIndex] = true;
			startApplied = true;
		} else if (actionTimer > 0.02f) {
			startApplied = false;
			if (frame < tuning.popUpHoldFrame) {
				CrimsonReversedCalls::ApplyNewYInertiaCPl_sub_1401FD110((uintptr_t)&actorData, 1, tuning.popUpInertia, tuning.floatMultiplier);
			}
		}

		if (s_aerialJdcPullActive[playerIndex][entityIndex]) {
			actorData.horizontalPull = s_aerialJdcPull[playerIndex][entityIndex];
			actorData.horizontalPullMultiplier = s_aerialJdcPullMult[playerIndex][entityIndex];
		}

		CrimsonReversedCalls::TriggerCPlayerGravity_sub_1401FB300((uintptr_t)&actorData, actorData.inertiaRotation, 1.0f);

		if (actorData.horizontalPullMultiplier != 0.0f) {
			const float nextPull = actorData.horizontalPull + actorData.horizontalPullMultiplier * actorData.speed;
			if ((actorData.horizontalPull > 0.0f && nextPull <= 0.0f) ||
				(actorData.horizontalPull < 0.0f && nextPull >= 0.0f)) {
				actorData.horizontalPull = 0.0f;
				actorData.horizontalPullMultiplier = 0.0f;
			}
		}
		s_aerialJdcPull[playerIndex][entityIndex] = actorData.horizontalPull;
		s_aerialJdcPullMult[playerIndex][entityIndex] = actorData.horizontalPullMultiplier;

		if (frame >= tuning.fallStartFrame) {
			actorData.verticalPullMultiplier = tuning.freeFallMultiplier;
		} else if (frame >= tuning.floatRampStartFrame) {
			const float t = (std::clamp)((frame - tuning.floatRampStartFrame) / (std::max)(tuning.fallStartFrame - tuning.floatRampStartFrame, 1.0f), 0.0f, 1.0f);
			actorData.verticalPullMultiplier = tuning.floatMultiplier + (tuning.floatMultiplierEnd - tuning.floatMultiplier) * t;
		}

		if (actorData.verticalPull < 0.0f &&
			CrimsonReversedCalls::IsCPlGrounded_sub_1401E8470((uintptr_t)&actorData, actorData.verticalPull)) {

			CrimsonReversedCalls::LandCPlayer_sub_1401E04A0((uintptr_t)&actorData);
		}
		s_aerialJdcLastMovePart[playerIndex][entityIndex] = actorData.recoverState[0];
	}
}

void VergilAerialTweaksWindow(bool& open) {
	if (!open) {
		return;
	}
	ImGui::SetNextWindowSize(ImVec2(520, 640), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Vergil Aerial Tweaks", &open)) {
		ImGui::SetWindowFontScale(CrimsonGUI::scaleFactorY);
		ImGui::TextDisabled("Runtime tuning for Vergil's air Judgement Cuts and aerial moves. Frames are 60 FPS frames. Applies live.");
		ImGui::Separator();
		ImGui::PushItemWidth(220);
		const char* const inertiaPresets[] = { kAerialJdcPresets[0].name, kAerialJdcPresets[1].name };
		if (ImGui::Combo("Inertia preset", &s_aerialJdcPresetIndex, inertiaPresets, 2)) {
			const auto& preset = kAerialJdcPresets[s_aerialJdcPresetIndex];
			s_aerialJdcJF = preset.jf;
			s_aerialJdcRegular = preset.regular;
			s_aerialJdcSkipDivisorOnChain = preset.skipDivisorOnChain;
		}
		ImGui::Checkbox("Skip X divisor on chained JDC", &s_aerialJdcSkipDivisorOnChain);

		auto drawSection = [](const char* name, const char* codeName, AerialJdcTuning& tuning, const AerialJdcTuning& defaults) {
			ClampAerialJdcTuning(tuning, defaults);
			ImGui::PushID(name);
			ImGui::TextUnformatted(name);
			ImGui::TextUnformatted("Hop and fall");
			ImGui::DragFloat("Pop-up inertia", &tuning.popUpInertia, 0.05f, kAerialJdcInertiaMin, kAerialJdcInertiaMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragFloat("Pop-up hold frame", &tuning.popUpHoldFrame, 0.5f, kAerialJdcFrameMin, kAerialJdcFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragFloat("Float multiplier", &tuning.floatMultiplier, 0.01f, kAerialJdcInertiaMin, kAerialJdcInertiaMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragFloat("Float multiplier end", &tuning.floatMultiplierEnd, 0.01f, kAerialJdcInertiaMin, kAerialJdcInertiaMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragFloat("Float ramp start frame", &tuning.floatRampStartFrame, 0.5f, kAerialJdcFrameMin, kAerialJdcFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragFloat("Free-fall multiplier", &tuning.freeFallMultiplier, 0.01f, kAerialJdcInertiaMin, kAerialJdcInertiaMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragFloat("Fall start frame", &tuning.fallStartFrame, 0.5f, kAerialJdcFrameMin, kAerialJdcFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::TextUnformatted("Horizontal inertia");
			ImGui::DragFloat("Inertia cap", &tuning.xInertiaCap, 0.1f, kAerialJdcCapMin, kAerialJdcCapMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragFloat("Inertia divisor", &tuning.xInertiaDivisor, 0.01f, kAerialJdcDivisorMin, kAerialJdcDivisorMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
			ImGui::DragFloat("X Inertia Decay", &tuning.xInertiaMultiplier, 0.005f, kAerialJdcInertiaMin, kAerialJdcInertiaMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
			if (ImGui::Button("Reset section to defaults")) {
				tuning = defaults;
			}
			ImGui::SameLine();
			if (ImGui::Button("Copy section settings as code")) {
				char text[1024];
				snprintf(text, sizeof(text),
					"static constexpr AerialJdcTuning kAerialJdc_%s = { %.3ff, %.2ff, %.3ff, %.3ff, %.2ff, %.3ff, %.2ff, %.2ff, %.3ff, %.3ff };\n",
					codeName, tuning.popUpInertia, tuning.popUpHoldFrame, tuning.floatMultiplier, tuning.floatMultiplierEnd,
					tuning.floatRampStartFrame, tuning.freeFallMultiplier, tuning.fallStartFrame,
					tuning.xInertiaCap, tuning.xInertiaDivisor, tuning.xInertiaMultiplier);
				ImGui::SetClipboardText(text);
			}
			ImGui::PopID();
			ImGui::Separator();
		};

		drawSection("Just Frame Judgement Cut", "jf", s_aerialJdcJF, kAerialJdcPresets[s_aerialJdcPresetIndex].jf);
		drawSection("Regular Judgement Cut", "regular", s_aerialJdcRegular, kAerialJdcPresets[s_aerialJdcPresetIndex].regular);

		ImGui::PushID("Judgement Cut Charge FX");
		ImGui::TextUnformatted("Judgement Cut Charge FX");
		bool traceJdcCharge = s_jdcTraceRequested.load(std::memory_order_relaxed);
		if (ImGui::Checkbox("Trace JdC charge", &traceJdcCharge)) {
			s_jdcTraceRequested.store(traceJdcCharge, std::memory_order_relaxed);
		}
		int elecLoopMode = s_jdcChargeFeedback.elecOnWindowExit ? 1 : 0;
		const char* const elecLoopModes[] = { "With the glint", "After the JF window" };
		if (ImGui::Combo("Elec loop starts", &elecLoopMode, elecLoopModes, 2)) {
			s_jdcChargeFeedback.elecOnWindowExit = elecLoopMode != 0;
		}
		ImGui::DragFloat("Startup delay (frames)", &s_jdcChargeFeedback.startupDelayFrames, 0.5f, 0.0f, 60.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragInt("Fade out (ms)", &s_jdcChargeFeedback.fadeOutMs, 1.0f, 0, 1000, "%d", ImGuiSliderFlags_AlwaysClamp);
		ImGui::SliderFloat("Startup volume", &s_jdcChargeFeedback.startupVolume, 0.0f, 100.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::SliderFloat("Just Frame charge volume", &s_jdcChargeFeedback.chargeVolume, 0.0f, 100.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::SliderFloat("Loop volume", &s_jdcChargeFeedback.loopVolume, 0.0f, 100.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragInt("Loop wav start (ms)", &s_jdcChargeFeedback.loopStartMs, 1.0f, 0, 5000, "%d", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragInt("Loop wav end (ms, 0 = file end)", &s_jdcChargeFeedback.loopEndMs, 1.0f, 0, 10000, "%d", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Elec loop start frame", &s_jdcChargeFeedback.elecLoopStartFrame, 0.5f, 0.0f, 300.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Elec restart frame (0 = on end)", &s_jdcChargeFeedback.elecRestartFrame, 0.5f, 0.0f, 600.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Charge constant loop start frame", &s_jdcChargeFeedback.constLoopStartFrame, 0.5f, 0.0f, 300.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat("Charge constant restart frame (0 = on end)", &s_jdcChargeFeedback.constRestartFrame, 0.5f, 0.0f, 600.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragInt("Charge constant fade out (ms)", &s_jdcChargeFeedback.constFadeOutMs, 1.0f, 0, 1000, "%d", ImGuiSliderFlags_AlwaysClamp);
		ImGui::DragFloat3("DT scabbard offset", s_jdcChargeFeedback.dtOffset, 0.1f, -100.0f, 100.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::Button("Reset shared JDC/FX to defaults")) {
			s_aerialJdcSkipDivisorOnChain = kAerialJdcPresets[s_aerialJdcPresetIndex].skipDivisorOnChain;
			s_jdcChargeFeedback = kJdcChargeFeedbackDefaults;
		}
		ImGui::SameLine();
		if (ImGui::Button("Copy shared JDC/FX settings as code")) {
			char text[2048];
			snprintf(text, sizeof(text),
				"static constexpr bool kAerialJdcSkipDivisorOnChain = %s;\n"
				"static constexpr JdcChargeFeedbackTuning kJdcChargeFeedbackDefaults = { %s, %.2ff, %d, %.2ff, %.2ff, %.2ff, %d, %d, %.2ff, %.2ff, %.2ff, %.2ff, %d, { %.2ff, %.2ff, %.2ff } };\n",
				s_aerialJdcSkipDivisorOnChain ? "true" : "false",
				s_jdcChargeFeedback.elecOnWindowExit ? "true" : "false",
				s_jdcChargeFeedback.startupDelayFrames, s_jdcChargeFeedback.fadeOutMs,
				s_jdcChargeFeedback.startupVolume, s_jdcChargeFeedback.chargeVolume, s_jdcChargeFeedback.loopVolume,
				s_jdcChargeFeedback.loopStartMs, s_jdcChargeFeedback.loopEndMs, s_jdcChargeFeedback.elecLoopStartFrame, s_jdcChargeFeedback.elecRestartFrame,
				s_jdcChargeFeedback.constLoopStartFrame, s_jdcChargeFeedback.constRestartFrame, s_jdcChargeFeedback.constFadeOutMs,
				s_jdcChargeFeedback.dtOffset[0], s_jdcChargeFeedback.dtOffset[1], s_jdcChargeFeedback.dtOffset[2]);
			ImGui::SetClipboardText(text);
		}
		ImGui::PopID();
		ImGui::Separator();

		CrimsonAerialTweaks::DrawVergilMoveSections();
		ImGui::PopItemWidth();
		if (ImGui::Button("Reset to defaults")) {
			const auto& preset = kAerialJdcPresets[s_aerialJdcPresetIndex];
			s_aerialJdcJF = preset.jf;
			s_aerialJdcRegular = preset.regular;
			s_aerialJdcSkipDivisorOnChain = preset.skipDivisorOnChain;
			s_jdcChargeFeedback = kJdcChargeFeedbackDefaults;
			ClampAerialJdcTuning(s_aerialJdcJF, preset.jf);
			ClampAerialJdcTuning(s_aerialJdcRegular, preset.regular);
		}
	}
	ImGui::End();
}

void AirJDCJumpCancelVergil(byte8* actorBaseAddr) {
	using namespace ACTION_VERGIL;
	using namespace NEXT_ACTION_REQUEST_POLICY;

	if (!actorBaseAddr || (actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::VERGIL) return;
	auto playerIndex = actorData.newPlayerIndex;

	bool doingJump = (actorData.buttons[0] & GetBinding(BINDING::JUMP));
	auto& closeToEnemy = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].isCloseToEnemy : crimsonPlayer[playerIndex].isCloseToEnemyClone;

	auto& policy = actorData.nextActionRequestPolicy[MELEE_ATTACK];
	auto& policyTrick = actorData.nextActionRequestPolicy[TRICKSTER_DARK_SLAYER];
	auto& policyJump = actorData.nextActionRequestPolicy[JUMP_ROLL];

	// Air JDC Ghetto Jump Cancelling
	if ((actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2 && actorData.state & STATE::IN_AIR) && closeToEnemy) {
		policyJump = BUFFER;
		if (doingJump) {
			actorData.permissions = 3080; // This cancels the ability
			policyJump = EXECUTE;
		}
	}
}

struct JdcChargeFeedbackState {
	JdcPairedOverlap elecLoop;
	JdcPairedOverlap constLoop;
	JdcPairedOverlap constFading;
	CrimsonEfk::EffectVariantPair fire;
	bool elecLoopStarted = false;
	bool constLoopStarted = false;
	float dtMatrix[16] = {};
	float dtSheathRel[16] = {};
	bool dtSheathCached = false;
	uint8 dtScabbardBone = 0x33;
	float dtScabbardLocal[16] = {};
	bool startupPlaying = false;
	bool loopPlaying = false;
	byte8* owner = nullptr; // the inactive character on the same player runs this too, so stops only touch what this actor started
	bool baseFollowCached = false;
	const float* baseFollowBone = nullptr;
	bool baseFollowHasLocal = false;
	float baseFollowLocal[16] = {};
	bool fireFollowCached = false;
	const float* fireFollowMatrix = nullptr;
};
static JdcChargeFeedbackState s_jdcChargeFeedbackState[PLAYER_COUNT][ENTITY_COUNT];

static constexpr EffekseerRefHandle kInvalidJdcEfkRef = static_cast<EffekseerRefHandle>(-1);

// LoadEffect failures stay -1; index 0 is a real effect ref.
static bool IsJdcEfkRefLoaded(EffekseerRefHandle ref) {
	return ref != kInvalidJdcEfkRef;
}

static bool JdcOverlapHasAny(const JdcPairedOverlap& loop) {
	return loop.current.HasHandles() || loop.tail.HasHandles();
}

static bool JdcStateHasAnyHandles(const JdcChargeFeedbackState& state) {
	return JdcOverlapHasAny(state.elecLoop) || JdcOverlapHasAny(state.constLoop) ||
		JdcOverlapHasAny(state.constFading) || state.fire.HasHandles();
}

static bool JdcStateHasAnyBaseHandles(const JdcChargeFeedbackState& state) {
	return JdcOverlapHasAny(state.elecLoop) || JdcOverlapHasAny(state.constLoop) ||
		JdcOverlapHasAny(state.constFading);
}

static void StopJdcPairedOverlap(JdcPairedOverlap& loop) {
	CrimsonEfk::StopEffectVariantPair(loop.current);
	CrimsonEfk::StopEffectVariantPair(loop.tail);
}

static void ResetJdcFollowCache(JdcChargeFeedbackState& state) {
	state.baseFollowCached = false;
	state.baseFollowBone = nullptr;
	state.baseFollowHasLocal = false;
	state.fireFollowCached = false;
	state.fireFollowMatrix = nullptr;
}

static void UpdateJdcPairedLoop(JdcPairedOverlap& loop, bool& started, EffekseerRefHandle humanAsset, EffekseerRefHandle dtAsset,
	float* mat44, void* player, float loopStartFrame, float restartFrame, const float* localMat44) {
	const bool assetsAvailable = IsJdcEfkRefLoaded(humanAsset) || IsJdcEfkRefLoaded(dtAsset);
	if (!loop.current.HasHandles()) {
		if (mat44 && assetsAvailable) {
			const bool restart = started;
			if (restart) {
				CrimsonEfk::StopEffectVariantPair(loop.tail);
			}
			const int startFrame = restart ? static_cast<int>(loopStartFrame) : 0;
			loop.current = CrimsonEfk::PlayEffectVariantsWithBaseMatrix(humanAsset, dtAsset, mat44, player, startFrame, localMat44);
			if (loop.current.HasHandles()) {
				started = true;
			}
		}
		CrimsonEfk::PruneEffectVariantPair(loop.tail);
		return;
	}

	if (!CrimsonEfk::PruneEffectVariantPair(loop.current)) {
		if (mat44 && assetsAvailable) {
			CrimsonEfk::StopEffectVariantPair(loop.tail);
			const int startFrame = started ? static_cast<int>(loopStartFrame) : 0;
			loop.current = CrimsonEfk::PlayEffectVariantsWithBaseMatrix(humanAsset, dtAsset, mat44, player, startFrame, localMat44);
			if (loop.current.HasHandles()) {
				started = true;
			}
		}
		CrimsonEfk::PruneEffectVariantPair(loop.tail);
		return;
	}

	if (restartFrame > 0.0f) {
		const EffekseerHandle anchor = loop.current.TimingHandle();
		if (anchor >= 0 && CrimsonEfk::GetEffectFrame(anchor) >= restartFrame && mat44 && assetsAvailable) {
			CrimsonEfk::StopEffectVariantPair(loop.tail);
			loop.tail = loop.current;
			loop.current = CrimsonEfk::EffectVariantPair{};
			loop.current = CrimsonEfk::PlayEffectVariantsWithBaseMatrix(humanAsset, dtAsset, mat44, player, static_cast<int>(loopStartFrame), localMat44);
			if (loop.current.HasHandles()) {
				started = true;
			}
		}
	}

	CrimsonEfk::PruneEffectVariantPair(loop.tail);
}

static bool IsVergilYamatoDrawn(PlayerActorData& actorData) {
	return actorData.visibility != 0 && !(actorData.vanishTimer > 0.0f) && IsMeleeWeaponReady(actorData, WEAPON::YAMATO_VERGIL);
}

static float* GetVergilDevilJoint(PlayerActorData& actorData, uint8 bone) {
	if (bone < 0x32) {
		return nullptr;
	}
	auto* src = reinterpret_cast<DevilJointSource*>(actorData.devilJointSource);
	if (!src) {
		return nullptr;
	}
	const int32 idx = (int32)(bone - 0x32) + src->jointBase;
	auto* node = *(src->joints + idx);
	if (!node || !node->matrix) {
		return nullptr;
	}
	return node->matrix;
}

static float* GetVergilScabbardBone(PlayerActorData& actorData, JdcChargeFeedbackState& state, const float*& localMat) {
	localMat = nullptr;
	auto* weapon = actorData.newWeaponDataAddr[0];
	if (!weapon) {
		return nullptr;
	}
	if (actorData.activeModelIndex != 0) {
		// human sheath is hidden in DT, the blade hangs in the DT body's scabbard instead
		auto* bones = weapon->weaponCDraw ? reinterpret_cast<Matrix44Ptr*>(weapon->weaponCDraw->bonesMatrixesPtr) : nullptr;
		float* blade = bones ? bones[0].matrix1 : nullptr;
		if (!blade) {
			return nullptr;
		}

		// Seed from the game's DT sheathed attach so a blade drawn on DT entry still finds the scabbard
		if (!state.dtSheathCached) {
			YamatoAttachDef* def = CrimsonReversedCalls::YamatoAttachTable_14058F770()[YAMATO_POSE::DT_OFFSET + YAMATO_POSE::SHEATHED];
			if (def && def->bladeBone >= YAMATO_POSE::DT_OFFSET) {
				float local[16] = {
					1.0f, 0.0f, 0.0f, 0.0f,
					0.0f, 1.0f, 0.0f, 0.0f,
					0.0f, 0.0f, 1.0f, 0.0f,
					0.0f, 0.0f, 0.0f, 1.0f,
				};
				CrimsonReversedCalls::MatrixRotateEulerXYZ_sub_140330450(local, local, reinterpret_cast<const float*>(&def->bladeRotation));
				local[12] += def->bladeOffset.x;
				local[13] += def->bladeOffset.y;
				local[14] += def->bladeOffset.z;
				std::memcpy(state.dtSheathRel, local, sizeof(state.dtSheathRel));
				state.dtScabbardBone = def->bladeBone;
				state.dtSheathCached = true;
			}
		}

		// Sheathed DT poses put the blade on a DT body joint, so cache the relation while it's there.
		const uint8 bone = weapon->playerBoneAttachment;
		if (bone >= 0x32) {
			if (float* joint = GetVergilDevilJoint(actorData, bone)) {
				float inv[16];
				if (CrimsonFX::InvertMatrix(inv, joint)) {
					state.dtScabbardBone = bone;
					CrimsonFX::MultiplyMatrix(state.dtSheathRel, blade, inv);
					state.dtSheathCached = true;
				}
			}
		}

		float dtLocal[16] = {
			1.0f, 0.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 1.0f, 0.0f,
			s_jdcChargeFeedback.dtOffset[0], s_jdcChargeFeedback.dtOffset[1], s_jdcChargeFeedback.dtOffset[2], 1.0f,
		};
		if (state.dtSheathCached) {
			if (float* joint = GetVergilDevilJoint(actorData, state.dtScabbardBone)) {
				CrimsonFX::MultiplyMatrix(state.dtScabbardLocal, dtLocal, state.dtSheathRel);
				localMat = state.dtScabbardLocal;
				return joint;
			}
		}

		std::memcpy(state.dtScabbardLocal, dtLocal, sizeof(state.dtScabbardLocal));
		localMat = state.dtScabbardLocal;
		return blade;
	}
	if (!weapon->sheathCDraw) {
		return nullptr;
	}
	auto* bones = reinterpret_cast<ModelData*>(weapon->sheathCDraw)->bonesMatrixesPtr;
	return bones ? bones[0].matrix1 : nullptr;
}

static float* BuildVergilScabbardMatrix(PlayerActorData& actorData, JdcChargeFeedbackState& state, float* bone, const float* localMat) {
	if (!bone) {
		return nullptr;
	}
	if (actorData.activeModelIndex == 0) {
		return bone;
	}
	if (localMat) {
		CrimsonFX::MultiplyMatrix(state.dtMatrix, localMat, bone);
	} else {
		std::memcpy(state.dtMatrix, bone, sizeof(state.dtMatrix));
	}
	return state.dtMatrix;
}

static float* GetVergilScabbardMatrix(PlayerActorData& actorData, JdcChargeFeedbackState& state) {
	const float* localMat = nullptr;
	float* bone = GetVergilScabbardBone(actorData, state, localMat);
	return BuildVergilScabbardMatrix(actorData, state, bone, localMat);
}

static bool JdcBaseFollowMatches(const JdcChargeFeedbackState& state, const float* bone, const float* local) {
	if (!state.baseFollowCached || state.baseFollowBone != bone) {
		return false;
	}
	if (state.baseFollowHasLocal != (local != nullptr)) {
		return false;
	}
	if (local) {
		for (int i = 0; i < 16; ++i) {
			if (std::fabs(state.baseFollowLocal[i] - local[i]) > 0.0001f) {
				return false;
			}
		}
	}
	return true;
}

static void RememberJdcBaseFollow(JdcChargeFeedbackState& state, const float* bone, const float* local) {
	state.baseFollowCached = true;
	state.baseFollowBone = bone;
	state.baseFollowHasLocal = local != nullptr;
	if (local) {
		std::memcpy(state.baseFollowLocal, local, sizeof(state.baseFollowLocal));
	}
}

static bool JdcFireFollowMatches(const JdcChargeFeedbackState& state, const float* matrix) {
	return state.fireFollowCached && state.fireFollowMatrix == matrix;
}

static void RememberJdcFireFollow(JdcChargeFeedbackState& state, const float* matrix) {
	state.fireFollowCached = true;
	state.fireFollowMatrix = matrix;
}

static void ApplyJdcBaseFollow(JdcChargeFeedbackState& state, float* bone, const float* local) {
	CrimsonEfk::SetBaseMatrix(state.elecLoop.current, bone, local);
	CrimsonEfk::SetBaseMatrix(state.elecLoop.tail, bone, local);
	CrimsonEfk::SetBaseMatrix(state.constLoop.current, bone, local);
	CrimsonEfk::SetBaseMatrix(state.constLoop.tail, bone, local);
	CrimsonEfk::SetBaseMatrix(state.constFading.current, bone, local);
	CrimsonEfk::SetBaseMatrix(state.constFading.tail, bone, local);
}

static void HideAllJdcHandles(JdcChargeFeedbackState& state) {
	CrimsonEfk::SetEffectVariant(state.elecLoop.current, false, false);
	CrimsonEfk::SetEffectVariant(state.elecLoop.tail, false, false);
	CrimsonEfk::SetEffectVariant(state.constLoop.current, false, false);
	CrimsonEfk::SetEffectVariant(state.constLoop.tail, false, false);
	CrimsonEfk::SetEffectVariant(state.constFading.current, false, false);
	CrimsonEfk::SetEffectVariant(state.constFading.tail, false, false);
	CrimsonEfk::SetEffectVariant(state.fire, false, false);
}

static void ClearAllJdcFollows(JdcChargeFeedbackState& state) {
	CrimsonEfk::ClearEffectFollow(state.elecLoop.current);
	CrimsonEfk::ClearEffectFollow(state.elecLoop.tail);
	CrimsonEfk::ClearEffectFollow(state.constLoop.current);
	CrimsonEfk::ClearEffectFollow(state.constLoop.tail);
	CrimsonEfk::ClearEffectFollow(state.constFading.current);
	CrimsonEfk::ClearEffectFollow(state.constFading.tail);
	CrimsonEfk::ClearEffectFollow(state.fire);
	ResetJdcFollowCache(state);
}

static void FadeOutJdcChargeConstant(JdcChargeFeedbackState& state) {
	if (!state.constLoop.current.HasHandles() && !state.constLoop.tail.HasHandles()) {
		return;
	}
	StopJdcPairedOverlap(state.constFading);
	state.constFading.current = state.constLoop.current;
	state.constFading.tail = state.constLoop.tail;
	const float fadeMs = (float)s_jdcChargeFeedback.constFadeOutMs;
	CrimsonEfk::FadeOutEffect(state.constFading.current, fadeMs);
	CrimsonEfk::FadeOutEffect(state.constFading.tail, fadeMs);
	state.constLoop.current = CrimsonEfk::EffectVariantPair{};
	state.constLoop.tail = CrimsonEfk::EffectVariantPair{};
	state.constLoopStarted = false;
}

static void ClearJdcChargeFeedbackState(JdcChargeFeedbackState& state, int playerIndex, int entityIndex) {
	StopJdcPairedOverlap(state.elecLoop);
	StopJdcPairedOverlap(state.constLoop);
	StopJdcPairedOverlap(state.constFading);
	CrimsonEfk::StopEffectVariantPair(state.fire);
	state.elecLoopStarted = false;
	state.constLoopStarted = false;
	if (state.startupPlaying) {
		CrimsonSDL::StopJDCChargeStartup(playerIndex, entityIndex, s_jdcChargeFeedback.fadeOutMs);
		state.startupPlaying = false;
	}
	if (state.loopPlaying) {
		CrimsonSDL::StopJDCChargeLoop(playerIndex, entityIndex, s_jdcChargeFeedback.fadeOutMs);
		state.loopPlaying = false;
	}
	ResetJdcFollowCache(state);
}

static void StopJdcChargeLoops(PlayerActorData& actorData) {
	int playerIndex = actorData.newPlayerIndex;
	int entityIndex = actorData.newEntityIndex;
	if (playerIndex < 0 || playerIndex >= PLAYER_COUNT || entityIndex < 0 || entityIndex >= ENTITY_COUNT) {
		return;
	}
	auto& state = s_jdcChargeFeedbackState[playerIndex][entityIndex];
	if (state.owner != reinterpret_cast<byte8*>(&actorData)) {
		return;
	}
	FadeOutJdcChargeConstant(state);
	state.constLoopStarted = false;
	StopJdcPairedOverlap(state.elecLoop);
	state.elecLoopStarted = false;
	if (state.startupPlaying) {
		CrimsonSDL::StopJDCChargeStartup(playerIndex, entityIndex, s_jdcChargeFeedback.fadeOutMs);
		state.startupPlaying = false;
	}
	if (state.loopPlaying) {
		CrimsonSDL::StopJDCChargeLoop(playerIndex, entityIndex, s_jdcChargeFeedback.fadeOutMs);
		state.loopPlaying = false;
	}
}

static void StopJdcChargeFeedback(PlayerActorData& actorData) {
	int playerIndex = actorData.newPlayerIndex;
	int entityIndex = actorData.newEntityIndex;
	if (playerIndex < 0 || playerIndex >= PLAYER_COUNT || entityIndex < 0 || entityIndex >= ENTITY_COUNT) {
		return;
	}
	auto& state = s_jdcChargeFeedbackState[playerIndex][entityIndex];
	if (state.owner != reinterpret_cast<byte8*>(&actorData)) {
		return;
	}
	ClearJdcChargeFeedbackState(state, playerIndex, entityIndex);
	state.owner = nullptr;
}

static void StopJdcChargeFeedbackSlot(int playerIndex, int entityIndex) {
	if (playerIndex < 0 || playerIndex >= PLAYER_COUNT || entityIndex < 0 || entityIndex >= ENTITY_COUNT) {
		return;
	}
	auto& state = s_jdcChargeFeedbackState[playerIndex][entityIndex];
	ClearJdcChargeFeedbackState(state, playerIndex, entityIndex);
	state.owner = nullptr;
}

static void TakeOverJdcChargeFeedbackSlot(PlayerActorData& actorData, int playerIndex, int entityIndex, JdcChargeFeedbackState& state) {
	byte8* actorAddr = reinterpret_cast<byte8*>(&actorData);
	if (state.owner == actorAddr) {
		return;
	}
	ClearJdcChargeFeedbackState(state, playerIndex, entityIndex);
	state.owner = actorAddr;
}

static void PlayJdcFireScabbard(PlayerActorData& actorData, int playerIndex, int entityIndex, bool trace) {
	if (playerIndex < 0 || playerIndex >= PLAYER_COUNT || entityIndex < 0 || entityIndex >= ENTITY_COUNT) {
		return;
	}
	auto& state = s_jdcChargeFeedbackState[playerIndex][entityIndex];
	const bool drawn = IsVergilYamatoDrawn(actorData);
	const EffekseerRefHandle humanAsset = CrimsonEfkPreload::jdcFireScabbard_Handle;
	const EffekseerRefHandle dtAsset = CrimsonEfkPreload::jdcFireScabbard_DT_Handle;
	const bool anyAsset = IsJdcEfkRefLoaded(humanAsset) || IsJdcEfkRefLoaded(dtAsset);
	const EffekseerRefHandle logAsset = IsJdcEfkRefLoaded(humanAsset) ? humanAsset : dtAsset;
	auto traceFailure = [&](const char* reason, bool bone) {
		if (!trace) {
			return;
		}
		Log("[JDC Trace] fx slot=%u/%u owner=%llX kind=fire wanted=1 asset=%llX bone=%u spawn=-1 live=0 shown=%u reason=%s",
			static_cast<unsigned>(playerIndex), static_cast<unsigned>(entityIndex),
			static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&actorData)),
			static_cast<unsigned long long>(logAsset), bone ? 1u : 0u, drawn ? 1u : 0u, reason);
	};
	if (!drawn || !anyAsset) {
		traceFailure(!drawn ? "not-drawn" : "no-asset", false);
		return;
	}
	auto* scabbard = GetVergilScabbardMatrix(actorData, state);
	if (!scabbard) {
		traceFailure("no-bone", false);
		return;
	}
	TakeOverJdcChargeFeedbackSlot(actorData, playerIndex, entityIndex, state);
	CrimsonEfk::StopEffectVariantPair(state.fire);
	state.fire = CrimsonEfk::PlayEffectVariantsAtMatrix(humanAsset, dtAsset, scabbard, &actorData, 0);
	state.owner = reinterpret_cast<byte8*>(&actorData);
	if (trace) {
		const EffekseerHandle spawned = state.fire.TimingHandle();
		const bool live = JdcPairAnyLive(state.fire);
		Log("[JDC Trace] fx slot=%u/%u owner=%llX kind=fire wanted=1 asset=%llX bone=1 spawn=%d live=%u shown=%u",
			static_cast<unsigned>(playerIndex), static_cast<unsigned>(entityIndex),
			static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&actorData)),
			static_cast<unsigned long long>(logAsset), spawned, live ? 1u : 0u, drawn ? 1u : 0u);
	}
}

static void UpdateJdcChargeFeedback(PlayerActorData& actorData, VergilJudgementCut& jCut, bool meleeDown, bool canCharge,
	int playerIndex, int entityIndex, bool trace) {
	if (playerIndex < 0 || playerIndex >= PLAYER_COUNT || entityIndex < 0 || entityIndex >= ENTITY_COUNT) {
		return;
	}
	auto& state = s_jdcChargeFeedbackState[playerIndex][entityIndex];
	bool window = false;
	bool after = false;
	bool startup = false;
	if (canCharge) {
		window = meleeDown && jCut.isJustFrameCharged;
		after = meleeDown && jCut.isAfterJustFrameCharged && !window;
		startup = meleeDown && !window && !after && jCut.meleeButtonHold >= s_jdcChargeFeedback.startupDelayFrames / 60.0f;
	}
	const bool elecWanted = s_jdcChargeFeedback.elecOnWindowExit ? after : (window || after);
	const bool wantsCharge = startup || after || elecWanted;
	byte8* actorAddr = reinterpret_cast<byte8*>(&actorData);
	if (state.owner != nullptr && state.owner != actorAddr) {
		if (!wantsCharge) {
			return;
		}
		TakeOverJdcChargeFeedbackSlot(actorData, playerIndex, entityIndex, state);
	} else if (state.owner == nullptr && wantsCharge) {
		state.owner = actorAddr;
	}

	auto traceAudio = [&](const char* request) {
		if (!trace) {
			return;
		}
		Log("[JDC Trace] fx slot=%u/%u owner=%llX kind=audio request=%s startupReq=%u lateReq=%u startupFlag=%u loopFlag=%u canCharge=%u",
			static_cast<unsigned>(playerIndex), static_cast<unsigned>(entityIndex),
			static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&actorData)),
			request, startup ? 1u : 0u, after ? 1u : 0u,
			state.startupPlaying ? 1u : 0u, state.loopPlaying ? 1u : 0u, canCharge ? 1u : 0u);
	};

	if (startup && !state.startupPlaying) {
		CrimsonSDL::PlayJDCChargeStartup(playerIndex, entityIndex, s_jdcChargeFeedback.startupVolume);
		state.startupPlaying = true;
		state.owner = reinterpret_cast<byte8*>(&actorData);
		traceAudio("startup-start");
	} else if (!startup && state.startupPlaying) {
		CrimsonSDL::StopJDCChargeStartup(playerIndex, entityIndex, s_jdcChargeFeedback.fadeOutMs);
		state.startupPlaying = false;
		traceAudio("startup-stop");
	}

	if (after && !state.loopPlaying) {
		CrimsonSDL::PlayJDCChargeLoop(playerIndex, entityIndex, s_jdcChargeFeedback.loopVolume, s_jdcChargeFeedback.loopStartMs, s_jdcChargeFeedback.loopEndMs);
		state.loopPlaying = true;
		state.owner = reinterpret_cast<byte8*>(&actorData);
		traceAudio("late-start");
	} else if (!after && state.loopPlaying) {
		CrimsonSDL::StopJDCChargeLoop(playerIndex, entityIndex, s_jdcChargeFeedback.fadeOutMs);
		state.loopPlaying = false;
		traceAudio("late-stop");
	}

	if (startup) {
		if (!state.constLoop.current.HasHandles() && !state.constLoopStarted && JdcOverlapHasAny(state.constFading)) {
			StopJdcPairedOverlap(state.constFading);
		}
		const float* scabbardLocal = nullptr;
		auto* scabbard = GetVergilScabbardBone(actorData, state, scabbardLocal);
		UpdateJdcPairedLoop(state.constLoop, state.constLoopStarted,
			CrimsonEfkPreload::jdcChargeConstant_Handle, CrimsonEfkPreload::jdcChargeConstant_DT_Handle,
			scabbard, &actorData, s_jdcChargeFeedback.constLoopStartFrame, s_jdcChargeFeedback.constRestartFrame,
			scabbardLocal);
		const bool constShown = IsVergilYamatoDrawn(actorData);
		if (trace) {
			TraceJdcLoop("const", actorData, playerIndex, entityIndex, s_jdcConstTrace[playerIndex][entityIndex],
				true, CrimsonEfkPreload::jdcChargeConstant_Handle, scabbard != nullptr, constShown, state.constLoop);
		}
	} else {
		FadeOutJdcChargeConstant(state);
		if (trace) {
			TraceJdcLoop("const", actorData, playerIndex, entityIndex, s_jdcConstTrace[playerIndex][entityIndex],
				false, CrimsonEfkPreload::jdcChargeConstant_Handle, false, false, state.constLoop);
		}
	}

	if (elecWanted) {
		const float* scabbardLocal = nullptr;
		auto* scabbard = GetVergilScabbardBone(actorData, state, scabbardLocal);
		UpdateJdcPairedLoop(state.elecLoop, state.elecLoopStarted,
			CrimsonEfkPreload::jdcChargeElecConstant_Handle, CrimsonEfkPreload::jdcChargeElecConstant_DT_Handle,
			scabbard, &actorData, s_jdcChargeFeedback.elecLoopStartFrame, s_jdcChargeFeedback.elecRestartFrame,
			scabbardLocal);
		const bool elecShown = IsVergilYamatoDrawn(actorData);
		if (trace) {
			TraceJdcLoop("elec", actorData, playerIndex, entityIndex, s_jdcElecTrace[playerIndex][entityIndex],
				true, CrimsonEfkPreload::jdcChargeElecConstant_Handle, scabbard != nullptr, elecShown, state.elecLoop);
		}
	} else {
		StopJdcPairedOverlap(state.elecLoop);
		state.elecLoopStarted = false;
		if (trace) {
			TraceJdcLoop("elec", actorData, playerIndex, entityIndex, s_jdcElecTrace[playerIndex][entityIndex],
				false, CrimsonEfkPreload::jdcChargeElecConstant_Handle, false, false, state.elecLoop);
		}
	}
}

void RefreshJdcScabbardEffects() {
	for (int playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		for (int entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex) {
			auto& state = s_jdcChargeFeedbackState[playerIndex][entityIndex];
			if (state.owner == nullptr) {
				continue;
			}
			if (!JdcStateHasAnyHandles(state)) {
				ResetJdcFollowCache(state);
				continue;
			}
			auto& actorData = *reinterpret_cast<PlayerActorData*>(state.owner);
			const bool yamatoDrawn = IsVergilYamatoDrawn(actorData);
			const bool useDT = actorData.activeModelIndex != 0;

			if (!yamatoDrawn) {
				CrimsonEfk::StopEffectVariantPair(state.fire);
			} else {
				CrimsonEfk::PruneEffectVariantPair(state.fire);
			}
			CrimsonEfk::PruneEffectVariantPair(state.elecLoop.tail);
			CrimsonEfk::PruneEffectVariantPair(state.constLoop.tail);
			CrimsonEfk::PruneEffectVariantPair(state.constFading.current);
			CrimsonEfk::PruneEffectVariantPair(state.constFading.tail);
			if (!JdcStateHasAnyHandles(state)) {
				ResetJdcFollowCache(state);
				continue;
			}

			const float* scabbardLocal = nullptr;
			float* scabbardBone = GetVergilScabbardBone(actorData, state, scabbardLocal);
			if (!scabbardBone) {
				HideAllJdcHandles(state);
				ClearAllJdcFollows(state);
				continue;
			}

			if (JdcStateHasAnyBaseHandles(state)) {
				if (!JdcBaseFollowMatches(state, scabbardBone, scabbardLocal)) {
					ApplyJdcBaseFollow(state, scabbardBone, scabbardLocal);
					RememberJdcBaseFollow(state, scabbardBone, scabbardLocal);
				}
			}
			if (state.fire.HasHandles()) {
				float* scabbardMatrix = BuildVergilScabbardMatrix(actorData, state, scabbardBone, scabbardLocal);
				if (scabbardMatrix && !JdcFireFollowMatches(state, scabbardMatrix)) {
					CrimsonEfk::SetMatrix(state.fire, scabbardMatrix);
					RememberJdcFireFollow(state, scabbardMatrix);
				}
			}

			CrimsonEfk::SetEffectVariant(state.elecLoop.current, useDT, yamatoDrawn);
			CrimsonEfk::SetEffectVariant(state.elecLoop.tail, useDT, yamatoDrawn);
			CrimsonEfk::SetEffectVariant(state.constLoop.current, useDT, yamatoDrawn);
			CrimsonEfk::SetEffectVariant(state.constLoop.tail, useDT, yamatoDrawn);
			CrimsonEfk::SetEffectVariant(state.constFading.current, useDT, yamatoDrawn);
			CrimsonEfk::SetEffectVariant(state.constFading.tail, useDT, yamatoDrawn);
			CrimsonEfk::SetEffectVariant(state.fire, useDT, yamatoDrawn);
		}
	}
}

static bool s_jdcChargingFromRecovery[PLAYER_COUNT][ENTITY_COUNT] = { false };

void OnJdcActorsCleared() {
	for (int playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
		for (int entityIndex = 0; entityIndex < ENTITY_COUNT; ++entityIndex) {
			StopJdcChargeFeedbackSlot(playerIndex, entityIndex);
			s_jdcChargingFromRecovery[playerIndex][entityIndex] = false;
		}
	}
}

void VergilJudgementCutRework(byte8* actorBaseAddr) {
	using namespace ACTION_VERGIL;
	using namespace NEXT_ACTION_REQUEST_POLICY;
	const bool traceJdc = SyncJdcTraceEnabled();
	if (!actorBaseAddr || (actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) {
		StopJdcChargeFeedback(actorData);
		return;
	}

	if (!ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1]) {
		StopJdcChargeFeedback(actorData);
		return;
	}

	CrimsonDetours::ToggleJudgementCutDetours(activeCrimsonGameplay.Gameplay.Vergil.judgementCutRework);
	bool enable = activeCrimsonGameplay.Gameplay.Vergil.judgementCutRework;
	static bool run = false;
	// Messing with default Judgement Cut Counts to be new ones inside Crimson Mode.
	if (run != enable && enable) {
		defaultCrimsonGameplay.Cheats.Vergil.judgementCutCount[0] = 2;
		defaultCrimsonGameplay.Cheats.Vergil.judgementCutCount[1] = 3;
		run = enable;
	}
	else if (run != enable && !enable) {
		defaultCrimsonGameplay.Cheats.Vergil.judgementCutCount[0] = 2;
		defaultCrimsonGameplay.Cheats.Vergil.judgementCutCount[1] = 2;
		run = enable;
	}
	if (!enable || actorData.character != CHARACTER::VERGIL) {
		StopJdcChargeFeedback(actorData);
		return;
	}
	if (actorData.character != CHARACTER::VERGIL) {
		StopJdcChargeFeedback(actorData);
		return;
	}
	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	auto& playerData = GetPlayerData(playerIndex);
	auto& characterData = playerData.characterData[playerData.activeCharacterIndex];

	if (actorData.newEntityIndex == ENTITY::MAIN) {
		if (characterData[ENTITY::MAIN].character != CHARACTER::VERGIL) {
			StopJdcChargeFeedback(actorData);
			return; // Ensure the character is currently using Vergil
		}
	} else {
		if (characterData[ENTITY::CLONE].character != CHARACTER::VERGIL) {
			StopJdcChargeFeedback(actorData);
			return;
		}
	}

	auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer :
		crimsonPlayer[playerIndex].actionTimerClone;
	auto& actionTimerNotTrickChange = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimerNotTrickChange :
		crimsonPlayer[playerIndex].actionTimerNotTrickChangeClone;
	auto& actionTimerNotEventChange = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimerNotEventChange :
		crimsonPlayer[playerIndex].actionTimerNotEventChangeClone;
	bool inAir = (actorData.state & STATE::IN_AIR);

	// --- Melee button hold timer for charging Just Frame Judgement Cut ---
	static bool startedInAir[PLAYER_COUNT][ENTITY_COUNT] = { false };
	constexpr float MELEE_HOLD_TIME_GROUNDED = 0.8f;
	constexpr float MELEE_HOLD_TIME_AIR = 0.6f;
	constexpr float JUST_FRAME_WINDOW_GROUND = 0.07f; // ~4 frames at 60 FPS
	constexpr float JUST_FRAME_WINDOW_AIR = 0.075f; // ~4 frames at 60 FPS

	auto& jCut = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].jCut : crimsonPlayer[playerIndex].jCutClone;

	// Clone charge/release reads its delayed input, main stays live.
	const auto heldButtons = (entityIndex == ENTITY::CLONE) ? actorData.buttons[0] : GetGamepad(actorData.newGamepad).buttons[0];
	bool meleeDown = (heldButtons & GetBinding(BINDING::MELEE_ATTACK)) != 0;

	static float lockedHoldTime[PLAYER_COUNT][ENTITY_COUNT] = { 0 };
	static bool chargeInitialized[PLAYER_COUNT][ENTITY_COUNT] = { false };
	static bool indicatorFired[PLAYER_COUNT][ENTITY_COUNT] = { false };
	static bool rotatedWhileFiring[PLAYER_COUNT][ENTITY_COUNT] = { false };
	static bool pendingJustFrameJDC[PLAYER_COUNT][ENTITY_COUNT] = { false };

	// Consecutive Judgement Cuts are 1 at JDC level 1, and 3 (and 4 with DT) at level 2
	uint8 jdcLimit = (ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_2]) ?
		activeCrimsonGameplay.Cheats.Vergil.judgementCutCount[actorData.devil] + 1 : 1;

	auto traceCharge = [&](const char* traceReason, bool allowHeartbeat) {
		if (!traceJdc || playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) {
			return;
		}
		const bool isJdcAction = (actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1 || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2);
		const bool initialized = chargeInitialized[playerIndex][entityIndex];
		const bool buffered = s_jdcChargingFromRecovery[playerIndex][entityIndex];
		const bool bufferedHold = buffered && !initialized && isJdcAction;
		const bool jf = jCut.isJustFrameCharged;
		const bool late = jCut.isAfterJustFrameCharged;
		const bool eligible = jCut.consecutiveJdcCount < jdcLimit && !actorData.dead;
		const uint32 event = actorData.eventData[0].event;
		const uint8 recover = actorData.recoverState[0];
		auto& snap = s_jdcChargeTrace[playerIndex][entityIndex];
		const bool changed = !snap.seen || snap.owner != &actorData ||
			snap.reason != traceReason || snap.melee != meleeDown ||
			snap.action != actorData.action || snap.event != event || snap.recover != recover ||
			snap.initialized != initialized || snap.buffered != buffered || snap.bufferedHold != bufferedHold ||
			snap.jf != jf || snap.late != late || snap.eligible != eligible ||
			snap.count != jCut.consecutiveJdcCount || snap.limit != jdcLimit ||
			snap.jdcState != jCut.state || snap.queuedWeapon != actorData.queuedMeleeWeaponIndex ||
			snap.activeWeapon != actorData.activeMeleeWeaponIndex || snap.weaponLocked != actorData.weaponSwitchLocked ||
			snap.dead != actorData.dead || snap.devil != actorData.devil || snap.inAir != inAir;
		std::chrono::steady_clock::time_point now{};
		bool heartbeat = false;
		if (changed) {
			now = std::chrono::steady_clock::now();
			snap.owner = &actorData;
			snap.seen = true;
			snap.reason = traceReason;
			snap.melee = meleeDown;
			snap.action = actorData.action;
			snap.event = event;
			snap.recover = recover;
			snap.initialized = initialized;
			snap.buffered = buffered;
			snap.bufferedHold = bufferedHold;
			snap.jf = jf;
			snap.late = late;
			snap.eligible = eligible;
			snap.count = jCut.consecutiveJdcCount;
			snap.limit = jdcLimit;
			snap.jdcState = jCut.state;
			snap.queuedWeapon = actorData.queuedMeleeWeaponIndex;
			snap.activeWeapon = actorData.activeMeleeWeaponIndex;
			snap.weaponLocked = actorData.weaponSwitchLocked;
			snap.dead = actorData.dead;
			snap.devil = actorData.devil;
			snap.inAir = inAir;
		} else {
			if (!meleeDown || !allowHeartbeat) {
				snap.nextHeartbeat = {};
				return;
			}
			now = std::chrono::steady_clock::now();
			if (now < snap.nextHeartbeat) {
				return;
			}
			heartbeat = true;
		}
		snap.nextHeartbeat = (meleeDown && allowHeartbeat) ? now + std::chrono::milliseconds(250) : std::chrono::steady_clock::time_point{};
		Log("[JDC Trace] charge slot=%u/%u owner=%llX reason=%s hb=%u melee=%u init=%u buf=%u bufHold=%u jf=%u late=%u elig=%u count=%u/%u state=%u elapsed=%.3f min=%.3f max=%.3f age=%.3f trickAge=%.3f eventAge=%.3f action=%u event=%u recover=%u motion=%u/%u queuedW=%u activeW=%u lock=%u dead=%u devil=%u inAir=%u startAir=%u ind=%u pending=%u",
			static_cast<unsigned>(playerIndex), static_cast<unsigned>(entityIndex),
			static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&actorData)),
			traceReason, heartbeat ? 1u : 0u,
			meleeDown ? 1u : 0u, initialized ? 1u : 0u, buffered ? 1u : 0u, bufferedHold ? 1u : 0u,
			jf ? 1u : 0u, late ? 1u : 0u, eligible ? 1u : 0u,
			static_cast<unsigned>(jCut.consecutiveJdcCount), static_cast<unsigned>(jdcLimit),
			static_cast<unsigned>(jCut.state), jCut.meleeButtonHold, jCut.meleeHoldTime, jCut.meleeMaxHoldTime,
			actionTimer, actionTimerNotTrickChange, actionTimerNotEventChange,
			static_cast<unsigned>(actorData.action), static_cast<unsigned>(event), static_cast<unsigned>(recover),
			static_cast<unsigned>(actorData.motionData[0].index), static_cast<unsigned>(actorData.motionData[0].group),
			static_cast<unsigned>(actorData.queuedMeleeWeaponIndex), static_cast<unsigned>(actorData.activeMeleeWeaponIndex),
			actorData.weaponSwitchLocked ? 1u : 0u, actorData.dead ? 1u : 0u, actorData.devil ? 1u : 0u,
			inAir ? 1u : 0u, startedInAir[playerIndex][entityIndex] ? 1u : 0u,
			indicatorFired[playerIndex][entityIndex] ? 1u : 0u,
			pendingJustFrameJDC[playerIndex][entityIndex] ? 1u : 0u);
	};
	auto traceRelease = [&](const char* outcome, const char* denyReason) {
		if (!traceJdc || playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) {
			return;
		}
		const bool airArchive = actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO] == newJudgementCutAir_pl021_00_3;
		const bool isJdcAction = (actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1 || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2);
		Log("[JDC Trace] release slot=%u/%u owner=%llX outcome=%s reason=%s init=%u buf=%u bufHold=%u jf=%u late=%u count=%u/%u elapsed=%.3f min=%.3f max=%.3f dead=%u devil=%u jdcAction=%u airArchive=%u action=%u event=%u recover=%u state=%u age=%.3f ind=%u pending=%u",
			static_cast<unsigned>(playerIndex), static_cast<unsigned>(entityIndex),
			static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&actorData)),
			outcome, denyReason ? denyReason : "",
			chargeInitialized[playerIndex][entityIndex] ? 1u : 0u,
			s_jdcChargingFromRecovery[playerIndex][entityIndex] ? 1u : 0u,
			(s_jdcChargingFromRecovery[playerIndex][entityIndex] && !chargeInitialized[playerIndex][entityIndex] && isJdcAction) ? 1u : 0u,
			jCut.isJustFrameCharged ? 1u : 0u, jCut.isAfterJustFrameCharged ? 1u : 0u,
			static_cast<unsigned>(jCut.consecutiveJdcCount), static_cast<unsigned>(jdcLimit),
			jCut.meleeButtonHold, jCut.meleeHoldTime, jCut.meleeMaxHoldTime,
			actorData.dead ? 1u : 0u, actorData.devil ? 1u : 0u,
			isJdcAction ? 1u : 0u, airArchive ? 1u : 0u,
			static_cast<unsigned>(actorData.action), static_cast<unsigned>(actorData.eventData[0].event),
			static_cast<unsigned>(actorData.recoverState[0]), static_cast<unsigned>(jCut.state),
			actionTimer, indicatorFired[playerIndex][entityIndex] ? 1u : 0u,
			pendingJustFrameJDC[playerIndex][entityIndex] ? 1u : 0u);
	};

	// FIX: consume persistent AIR_TRICK_END state so it only triggers once
	static bool consumedAirTrickEnd[PLAYER_COUNT][ENTITY_COUNT] = { false };

	static EffekseerHandle chargeParticle[PLAYER_COUNT][ENTITY_COUNT] = { 0 };
	CharSettings2& charSettings2 = **reinterpret_cast<CharSettings2**>(actorBaseAddr + 0x3DF8); 
	DamageData& jdcDmgData = *reinterpret_cast<DamageData*>(appBaseAddr + 0x5CDF40);

	static bool triggerAirJDCOnce[PLAYER_COUNT][ENTITY_COUNT] = { false };

	ApplyJDCFlyingArc(actorData);
	AirJDCCancellingController(actorData);
	AirJDCJumpCancelVergil(actorData);

	if (actorData.neroAngelo && actorData.devil) {
		traceCharge("nelo", false);
		StopJdcChargeFeedback(actorData);
		return; // Disable Judgement Cuts in Nelo Angelo state
	}

	// FIX: reset latch only after AIR_TRICK_END fully exits
	if (actorData.eventData[0].event != ACTOR_EVENT::AIR_TRICK_END) {
		consumedAirTrickEnd[playerIndex][entityIndex] = false;
	}

	if (actorData.queuedMeleeWeaponIndex != 0 && actorData.action != YAMATO_FORCE_EDGE_COMBO_PART_4) {
		traceCharge("swap", false);
		chargeInitialized[playerIndex][entityIndex] = false;
		s_jdcChargingFromRecovery[playerIndex][entityIndex] = false;
		jCut.meleeButtonHold = 0.0f;
		jCut.isJustFrameCharged = false;
		jCut.isAfterJustFrameCharged = false;
		jCut.consecutiveJdcCount = 0;
       pendingJustFrameJDC[playerIndex][entityIndex] = false;
		indicatorFired[playerIndex][entityIndex] = false;

		if (meleeDown) {
			if (jCut.meleeButtonHold == 0.0f) {
				startedInAir[playerIndex][entityIndex] = inAir;
				jCut.actionWhenChargeStarted = actorData.action;
			}
		}

		jCut.meleeHoldTime = startedInAir[playerIndex][entityIndex] ? MELEE_HOLD_TIME_AIR : MELEE_HOLD_TIME_GROUNDED;

		StopJdcChargeLoops(actorData); // the fire stays, switching weapons after firing shouldn't cut it
		return; // Ensure the character is currently using Yamato
	}

	if (actorData.eventData[0].event == ACTOR_EVENT::STAGGER) {
		traceCharge("stagger", false);
		chargeInitialized[playerIndex][entityIndex] = false;
		s_jdcChargingFromRecovery[playerIndex][entityIndex] = false;
		jCut.meleeButtonHold = 0.0f;
		jCut.isJustFrameCharged = false;
		jCut.isAfterJustFrameCharged = false;
		jCut.consecutiveJdcCount = 0;
       pendingJustFrameJDC[playerIndex][entityIndex] = false;
		indicatorFired[playerIndex][entityIndex] = false;
		StopJdcChargeLoops(actorData);
		return;
	}

	auto& inRisingStar = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].inRisingStar :
		crimsonPlayer[playerIndex].inRisingStarClone;

	bool isJdcActionBeforeRelease = (actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1 || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2);

	// A press made while capped (any phase), or held into Normal Grounded final recovery,
	// waits and starts fresh after the JDC action
	if (meleeDown && !chargeInitialized[playerIndex][entityIndex] && isJdcActionBeforeRelease &&
		(jCut.consecutiveJdcCount >= jdcLimit ||
		 (actorData.recoverState[0] == 3 && jCut.state == JDC_STATE::NORMAL_GROUNDED))) {
		s_jdcChargingFromRecovery[playerIndex][entityIndex] = true;
	}
	const bool bufferedRecoveryHold = s_jdcChargingFromRecovery[playerIndex][entityIndex] &&
		!chargeInitialized[playerIndex][entityIndex] && isJdcActionBeforeRelease;

	if (bufferedRecoveryHold) {
		jCut.meleeButtonHold = 0.0f;
		if (!meleeDown) {
			if (traceJdc) {
				traceRelease("buffered-cancel", "released-in-recovery");
			}
			s_jdcChargingFromRecovery[playerIndex][entityIndex] = false;
		}
	}
	else if (meleeDown) {

		// DYNAMIC HOLD TIME
		// First-time initialization for computing the Dynamic Hold Time
		if (!chargeInitialized[playerIndex][entityIndex]) {
			if (!isJdcActionBeforeRelease) {
				jCut.consecutiveJdcCount = 0;
			}

			startedInAir[playerIndex][entityIndex] = inAir;
			jCut.actionWhenChargeStarted = actorData.action;

			lockedHoldTime[playerIndex][entityIndex] = ComputeDynamicJDCHoldTime(
				actorData, inAir, inRisingStar, startedInAir[playerIndex][entityIndex]);

			chargeInitialized[playerIndex][entityIndex] = true;
		}
		// Re-lock when action changes mid-hold
		else if (actorData.action != jCut.actionWhenChargeStarted) {
			jCut.actionWhenChargeStarted = actorData.action;

			lockedHoldTime[playerIndex][entityIndex] = ComputeDynamicJDCHoldTime(
				actorData, inAir, inRisingStar, startedInAir[playerIndex][entityIndex]);

			if (actorData.action != DARK_SLAYER_AIR_TRICK && 
				actorData.action != DARK_SLAYER_TRICK_DOWN && 
				actorData.action != DARK_SLAYER_TRICK_UP &&
				actorData.action != 0) {
				jCut.meleeButtonHold = 0.0f; // Reset hold time when action changes to prevent buffering to interfere with Just Frame timing
				jCut.isJustFrameCharged = false;
				jCut.isAfterJustFrameCharged = false;
				indicatorFired[playerIndex][entityIndex] = false;
				s_jdcChargingFromRecovery[playerIndex][entityIndex] = false;
			}
		}
		
		// Use locked value instead of recalculating every frame
		jCut.meleeHoldTime = lockedHoldTime[playerIndex][entityIndex];
		float speedFactor = actorData.speed / g_FrameRateTimeMultiplier;
		float JUST_FRAME_WINDOW = (startedInAir[playerIndex][entityIndex] ? JUST_FRAME_WINDOW_AIR : JUST_FRAME_WINDOW_GROUND) * speedFactor;
		jCut.meleeMaxHoldTime = jCut.meleeHoldTime + JUST_FRAME_WINDOW;

		jCut.meleeButtonHold += CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier);

		bool inJFWindow = (jCut.meleeButtonHold >= jCut.meleeHoldTime &&
			jCut.meleeButtonHold <= jCut.meleeMaxHoldTime &&
			(actionTimerNotTrickChange >= jCut.meleeHoldTime ||
				(s_jdcChargingFromRecovery[playerIndex][entityIndex] && actorData.action == 0)));

		// JUST FRAME WINDOW ENTER
		if (inJFWindow) {
			jCut.isJustFrameCharged = true;


			// INDICATOR
			if (!indicatorFired[playerIndex][entityIndex] && jCut.consecutiveJdcCount < jdcLimit) {
				indicatorFired[playerIndex][entityIndex] = true;
				//CrimsonDetours::CreateEffectDetour(actorData, 3, 143, 1, true, CrimsonUtil::HexToAABBGGRR(0x1fcbed), 1.2f); // Indicator

				auto& vergilSword = *reinterpret_cast<Sword*>(actorData.nextBaseAddr);
				cDrawReverse* vergilSwordcDraw = reinterpret_cast<cDrawReverse*>(vergilSword.weaponCDraw); // first cDraw is the katana part
				Matrix44Ptr* swordMatrix = reinterpret_cast<Matrix44Ptr*>(vergilSwordcDraw[0].bonesMatrixesPtr); // index 1 is the hilt
				CrimsonEfkPreload::jdcCharge_Handle = 
					CrimsonEfk::ReloadEffect(CrimsonEfkPreload::jdcCharge_Handle, CrimsonEfkPreload::jdcCharge_Path, 1.0f);
				chargeParticle[playerIndex][entityIndex] = 
					CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::jdcCharge_Handle, swordMatrix[0].matrix2, actorData); // using katana bone 2
				
				
				if (traceJdc) {
					const EffekseerHandle glintHandle = chargeParticle[playerIndex][entityIndex];
					Log("[JDC Trace] fx slot=%u/%u owner=%llX kind=glint asset=%llX spawn=%d live=%u count=%u/%u elapsed=%.3f age=%.3f",
						static_cast<unsigned>(playerIndex), static_cast<unsigned>(entityIndex),
						static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(&actorData)),
						static_cast<unsigned long long>(CrimsonEfkPreload::jdcCharge_Handle),
						glintHandle, (glintHandle >= 0 && CrimsonEfk::IsPlaying(glintHandle)) ? 1u : 0u,
						static_cast<unsigned>(jCut.consecutiveJdcCount), static_cast<unsigned>(jdcLimit),
						jCut.meleeButtonHold, actionTimer);
				}
				CrimsonSDL::PlayJDCCharge(playerIndex, s_jdcChargeFeedback.chargeVolume); // Charge sound
			}
		}

		if (jCut.meleeButtonHold > jCut.meleeMaxHoldTime) {
			jCut.isJustFrameCharged = false; // Discard charge if held for too long
			jCut.isAfterJustFrameCharged = true;
		}
	}
	else {
		const bool wasChargeInitialized = chargeInitialized[playerIndex][entityIndex];
		const bool meetsHeight = !wasChargeInitialized || CrimsonAerialTweaks::MeetsExecutionHeight(actorData);
		if (traceJdc && wasChargeInitialized) {
			const bool jf = jCut.isJustFrameCharged;
			const bool late = jCut.isAfterJustFrameCharged;
			const bool dead = actorData.dead;
			const bool cap = jCut.consecutiveJdcCount >= jdcLimit;
			const bool airArchive = actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO] == newJudgementCutAir_pl021_00_3;
			const bool isJdcAction = (actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1 || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2);
			const bool jfAccepted = jf && !dead && !cap && meetsHeight;
			const bool lateAccepted = !jfAccepted && late && !isJdcAction && !airArchive && !dead && !cap && meetsHeight;
			if (jfAccepted) {
				traceRelease("accepted-jf", "");
			} else if (lateAccepted) {
				traceRelease("accepted-normal", "");
			} else {
				const char* denyReason = "awaiting-jf";
				if (dead) {
					denyReason = "dead";
				} else if (cap) {
					denyReason = "cap";
				} else if (!jf && !late) {
					denyReason = "early-release";
				} else if (late && isJdcAction) {
					denyReason = "still-jdc-action";
				} else if (late && airArchive) {
					denyReason = "air-archive";
				} else if (!meetsHeight) {
					denyReason = "height";
				} else if (jf) {
					denyReason = "jf-guard";
				}
				traceRelease("denied", denyReason);
			}
		}
		s_jdcChargingFromRecovery[playerIndex][entityIndex] = false;
		chargeInitialized[playerIndex][entityIndex] = false;

		// JUST FRAME RELEASE LOGIC
		if (wasChargeInitialized && jCut.isJustFrameCharged && jCut.consecutiveJdcCount < jdcLimit && !actorData.dead && meetsHeight) {
			jCut.consecutiveJdcCount++;
			pendingJustFrameJDC[playerIndex][entityIndex] = true;

			actorData.action = YAMATO_JUDGEMENT_CUT_LEVEL_2;
			CrimsonAnimation::SwapArchive(actorBaseAddr, MOTION_GROUP_VERGIL::YAMATO,
				inAir ? newJudgementCutAirJF_pl021_00_3 : newJudgementCut_pl021_00_3,
				{ YAMATO_JUDGEMENT_CUT_LEVEL_1, YAMATO_JUDGEMENT_CUT_LEVEL_2 });
			jCut.state = inAir ? JDC_STATE::JUST_FRAME_AIR : JDC_STATE::JUST_FRAME_GROUNDED;
			
			CrimsonReversedCalls::TriggerCPlayerEvent_sub_1401E0800((uintptr_t)&actorData, ACTOR_EVENT::ATTACK, 0, -1);
			actionTimer = 0.0f;

			actorData.rotation = GetRotationTowardsEnemy(actorData); // Snap to auto-rotation on JF release for better consistency in direction

			jCut.isJustFrameCharged = false;
			jCut.isAfterJustFrameCharged = false;
			// back-to-back JFs restart the move without us seeing recoverState 0
			jCut.windupVFXPlayed = false;
			jCut.windupVFXRealigned = false;
			PlayJdcFireScabbard(actorData, playerIndex, entityIndex, traceJdc);
			
		}
		// REGULAR JDCS RELEASE LOGIC
		else if (wasChargeInitialized && jCut.isAfterJustFrameCharged && actorData.action != YAMATO_JUDGEMENT_CUT_LEVEL_2 &&
			actorData.action != YAMATO_JUDGEMENT_CUT_LEVEL_1 &&
			actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO] != newJudgementCutAir_pl021_00_3 &&
			jCut.consecutiveJdcCount < jdcLimit && !actorData.dead && meetsHeight) {
			jCut.consecutiveJdcCount++;
			pendingJustFrameJDC[playerIndex][entityIndex] = false;

			actorData.action = YAMATO_JUDGEMENT_CUT_LEVEL_2;
			if (inAir) {
				CrimsonAnimation::SwapArchive(actorBaseAddr, MOTION_GROUP_VERGIL::YAMATO, newJudgementCutAir_pl021_00_3,
					{ YAMATO_JUDGEMENT_CUT_LEVEL_1, YAMATO_JUDGEMENT_CUT_LEVEL_2 });
				jCut.state = JDC_STATE::NORMAL_AIR;
			}

			actorData.recoverState[0] = 0; 
			CrimsonReversedCalls::TriggerCPlayerEvent_sub_1401E0800((uintptr_t)&actorData, ACTOR_EVENT::ATTACK, 0, -1);
			actionTimer = 0.0f;
			
			actorData.rotation = GetRotationTowardsEnemy(actorData); // Snap to auto-rotation on J release for better consistency in direction
		}

		jCut.meleeButtonHold = 0.0f;
		jCut.isJustFrameCharged = false; // Reset charge when released
		jCut.isAfterJustFrameCharged = false;
		indicatorFired[playerIndex][entityIndex] = false;
	}

	const bool canCharge = jCut.consecutiveJdcCount < jdcLimit && !actorData.dead;
	UpdateJdcChargeFeedback(actorData, jCut, meleeDown && !bufferedRecoveryHold, canCharge, playerIndex, entityIndex, traceJdc);

	// JUDGEMENT CUT SFX
	// recoverState[0] == 2 is the release part of ExecuteJDCMove_sub_14021C8A0, chained cuts loop inside it
	// and only bump the chain count at 0x3E1A, so we re-arm on that instead of the motion index
	if (actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2 ||
		actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1) {
		const int16 chainCount = *reinterpret_cast<int16*>(&actorData.recoverState[0xA]);
		if (actorData.recoverState[0] != 2 || chainCount != jCut.fireSoundChainCount) {
			jCut.fireSound = true;
			jCut.fireSoundChainCount = chainCount;
		}

		if (actorData.recoverState[0] == 0) {
			jCut.windupVFXPlayed = false;
			jCut.windupVFXRealigned = false;
		}
		const auto* yamatoArchive = actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO];
		// Our custom archives (air + JF) lack the windup event so we fire 0x8D ourselves, the CEfcPub_Init hook moves it onto the target and hides dupes
		if (actorData.recoverState[0] == 1 && !jCut.windupVFXPlayed &&
			(yamatoArchive == newJudgementCutAir_pl021_00_3 || yamatoArchive == newJudgementCutAirJF_pl021_00_3 ||
				yamatoArchive == newJudgementCut_pl021_00_3)) {
			CrimsonFX::PlayVanillaEffect(0x8D, CrimsonFX::GetModelPhysicsMatrix(actorData), actorData);
			jCut.windupVFXPlayed = true;
		}

		// JF ones play at SetJDCPositionAtMatrix in CrimsonDetours.cpp
		if (actorData.recoverState[0] == 2 && jCut.fireSound &&
			actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO] == newJudgementCutAir_pl021_00_3) {
			CrimsonReversedCalls::PlaySFXWithPos_ByType_sub_140339930((uintptr_t)appBaseAddr + 0xD6DC90,
				8, (uintptr_t)&actorData.position, 11);
			jCut.fireSound = false;
		}
	}
	else {
		jCut.fireSound = true;
		jCut.windupVFXPlayed = false;
		jCut.windupVFXRealigned = false;
	}

    bool isJudgementCutAction = (actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2 || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1);

	// An in-flight charge keeps its chain budget after leaving the JDC action
	if (!isJudgementCutAction && !meleeDown) {
		jCut.consecutiveJdcCount = 0;
	}

	if (pendingJustFrameJDC[playerIndex][entityIndex] && isJudgementCutAction) {
		pendingJustFrameJDC[playerIndex][entityIndex] = false;
	}

	if (pendingJustFrameJDC[playerIndex][entityIndex] &&
		(actionTimerNotEventChange > 0.20f || actorData.eventData[0].event == ACTOR_EVENT::STAGGER)) {
		pendingJustFrameJDC[playerIndex][entityIndex] = false;
	}

	bool isJustFrameJdcState = (jCut.state == JDC_STATE::JUST_FRAME_GROUNDED || jCut.state == JDC_STATE::JUST_FRAME_AIR);
	jCut.inJustFrameJDC = (isJudgementCutAction && isJustFrameJdcState);

	if (actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2 && actionTimer > 0.7f) {
		jCut.inJustFrameJDC = false;
	}

  static bool jdcDefaultsApplied = false;

	if (jCut.inJustFrameJDC) {
		jdcDefaultsApplied = false;
		charSettings2.jdcRadius = 220.0f;
		charSettings2.jdcDelay1 = 10.0f;
	}
	else if (jCut.state == JDC_STATE::NORMAL_AIR) {
		jdcDefaultsApplied = false;
		charSettings2.jdcDelay1 = 12.0f;
	}
	else if (!isJudgementCutAction) {
		bool anyJustFrameJdcActive = false;
		old_for_all(uint8, idx, PLAYER_COUNT) {
			if (crimsonPlayer[idx].jCut.inJustFrameJDC || crimsonPlayer[idx].jCutClone.inJustFrameJDC) {
				anyJustFrameJdcActive = true;
				break;
			}
		}

       if (!anyJustFrameJdcActive && !jdcDefaultsApplied) {
			charSettings2.jdcRadius = 160.0f;
			charSettings2.jdcDelay1 = 35.0f;
			
           jdcDefaultsApplied = true;
		}
	}

	if (actorData.action != YAMATO_JUDGEMENT_CUT_LEVEL_2 &&
		actorData.action != YAMATO_JUDGEMENT_CUT_LEVEL_1 &&
		jCut.state != JDC_STATE::NORMAL_GROUNDED) {
		jCut.state = JDC_STATE::NORMAL_GROUNDED;
		rotatedWhileFiring[playerIndex][entityIndex] = false;
	}

	if (actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_2 || actorData.action == YAMATO_JUDGEMENT_CUT_LEVEL_1) {
		if (!rotatedWhileFiring[playerIndex][entityIndex] && actorData.motionData[0].index == 14) {
			actorData.rotation = GetRotationTowardsEnemy(actorData); // Continuously snap to auto-rotation while performing Judgement Cut for better directional consistency
			rotatedWhileFiring[playerIndex][entityIndex] = true;
		}
	}
	traceCharge("tick", true);
}

bool startingFromGround[PLAYER_COUNT] = { true };
bool risingSunActive[PLAYER_COUNT] = { false };

void VergilAdjustAirMovesPos(byte8* actorBaseAddr) {
    // This is for adjusting DDMK's Vergil's Air Moves positions, so that their startup position is more correct. - Mia

    using namespace ACTION_VERGIL;

    if (!actorBaseAddr) {
        return;
    }
    auto& actorData  = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
    if (actorData.character != CHARACTER::VERGIL) return;
    auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
    auto& gamepad    = GetGamepad(actorData.newGamepad);

    auto* v     = (actorData.newEntityIndex == 0) ? &crimsonPlayer[playerIndex].vergilMoves : &crimsonPlayer[playerIndex].vergilMovesClone;
	auto action = actorData.action;
	auto event = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].event : crimsonPlayer[playerIndex].eventClone;
    auto motion = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motion : crimsonPlayer[playerIndex].motionClone;
    auto state  = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].state : crimsonPlayer[playerIndex].stateClone;
    auto actionTimer =
        (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
    auto animTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer : crimsonPlayer[playerIndex].motionTimerClone;
    auto lastAction = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastAction : crimsonPlayer[playerIndex].lastActionClone;
    auto& lastActionTime = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastActionTime : crimsonPlayer[playerIndex].lastActionTimeClone;
	auto& tweak = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].lunarPhaseTweak :
		crimsonPlayer[playerIndex].lunarPhaseTweakClone;

	auto& inAirLunarPhase = (entityIndex == 0) ? crimsonPlayer[playerIndex].inAirLunarPhase :
		crimsonPlayer[playerIndex].inAirLunarPhaseClone;

	auto& movePart = actorData.recoverState[0];

	// Air Lunar Phase Detection Reset
	if (inAirLunarPhase && ((action != BEOWULF_LUNAR_PHASE_LEVEL_1 && action != BEOWULF_LUNAR_PHASE_LEVEL_2))) {
		inAirLunarPhase = false;
	}

	// Storing the pos
	if (!(action == BEOWULF_RISING_SUN && event == ACTOR_EVENT::ATTACK)) {
		v->storedRisingSunPosY = actorData.position.y;
	}
    
	if (action != BEOWULF_RISING_SUN) {
		if (!(state & STATE::IN_AIR)) {
			v->startingRisingSunFromGround = true;
		}
		else {
			v->startingRisingSunFromGround = false;
		}
	}

	// Fix for the weird carry over to air hike/jump cancel from Rising Sun
	if ((event == ACTOR_EVENT::JUMP_CANCEL) &&
		(action == ACTION_VERGIL::BEOWULF_RISING_SUN)) {
		actorData.verticalPullMultiplier = -1.5f;
		return;
	}
    
}

void VergilDownertia(byte8* actorBaseAddr) {
	using namespace ACTION_VERGIL;

	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::VERGIL) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto& gamepad = GetGamepad(actorData.newGamepad);

	auto* v = (actorData.newEntityIndex == 0) ? &crimsonPlayer[playerIndex].vergilMoves : &crimsonPlayer[playerIndex].vergilMovesClone;
	auto action = actorData.action;
	auto event = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].event : crimsonPlayer[playerIndex].eventClone;
	auto motion = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motion : crimsonPlayer[playerIndex].motionClone;
	auto state = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].state : crimsonPlayer[playerIndex].stateClone;
	auto actionTimer =
		(actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
	auto animTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer : crimsonPlayer[playerIndex].motionTimerClone;
	auto lastAction = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastAction : crimsonPlayer[playerIndex].lastActionClone;
	auto& lastActionTime = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastActionTime : crimsonPlayer[playerIndex].lastActionTimeClone;
	auto& lunarPhaseTweak = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].lunarPhaseTweak :
		crimsonPlayer[playerIndex].lunarPhaseTweakClone;

	if (actorData.character != CHARACTER::VERGIL || !activeCrimsonGameplay.Gameplay.Vergil.downertia) {
		return;
	}

	// LUNAR PHASE DOWNERTIA
	if ((action != BEOWULF_LUNAR_PHASE_LEVEL_1 || action != BEOWULF_LUNAR_PHASE_LEVEL_2) &&
		(lastAction == BEOWULF_LUNAR_PHASE_LEVEL_1 || lastAction == BEOWULF_LUNAR_PHASE_LEVEL_2) &&
		lastActionTime < 0.35f && !lunarPhaseTweak.hasAppliedVerticalPullMultiplier) {
		actorData.verticalPullMultiplier = -2.0f; 
		lunarPhaseTweak.hasAppliedVerticalPullMultiplier = true;
	}

	if ((action != BEOWULF_LUNAR_PHASE_LEVEL_1 || action != BEOWULF_LUNAR_PHASE_LEVEL_2) || event != ACTOR_EVENT::ATTACK ||
		((action != BEOWULF_LUNAR_PHASE_LEVEL_1 || action != BEOWULF_LUNAR_PHASE_LEVEL_2) &&
			(lastAction != BEOWULF_LUNAR_PHASE_LEVEL_1 || lastAction != BEOWULF_LUNAR_PHASE_LEVEL_2))) {
		// Reset flag if not in the action or the attack event
		lunarPhaseTweak.hasAppliedVerticalPullMultiplier = false;
	}
}

// Round Trip copies roundTripDuration into its lifetime on spawn, RoundTripUpdate_sub_1401D85D0
void VergilRoundTripDuration(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::VERGIL) return;
	auto charSettings2 = reinterpret_cast<CharSettings2*>(actorData.actionData[5]);
	if (!charSettings2) return;

	// Keyed by pointer so we never capture an already scaled value as vanilla
	static std::unordered_map<CharSettings2*, float> s_vanillaDuration;
	auto it = s_vanillaDuration.find(charSettings2);
	if (it == s_vanillaDuration.end()) {
		it = s_vanillaDuration.emplace(charSettings2, charSettings2->roundTripDuration).first;
	}
	charSettings2->roundTripDuration = activeCrimsonGameplay.Gameplay.Vergil.roundTripTweaks ? it->second * 1.5f : it->second;
}

void FasterDarkslayerTricks() {
    auto pool_12311 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
    if (!pool_12311 || !pool_12311[3]) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_12311[3]);


    if (actorData.character == CHARACTER::VERGIL) {
        float storedspeedVergil = activeCrimsonGameplay.Cheats.Speed.human;

        if ((actorData.motionData[0].index == 51 || actorData.motionData[0].index == 2) &&
            !(actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_AIR_TRICK ||
                actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_TRICK_UP ||
                actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_TRICK_DOWN)) {
            // Storing the original speeds
            fasterDarkslayer.storedSpeedHuman    = activeCrimsonGameplay.Cheats.Speed.human;
            fasterDarkslayer.storedSpeedDevil[0] = activeCrimsonGameplay.Cheats.Speed.dTVergil[0];
            fasterDarkslayer.storedSpeedDevil[1] = activeCrimsonGameplay.Cheats.Speed.dTVergil[1];
            fasterDarkslayer.storedSpeedDevil[2] = activeCrimsonGameplay.Cheats.Speed.dTVergil[2];
            fasterDarkslayer.storedSpeedDevil[3] = activeCrimsonGameplay.Cheats.Speed.dTVergil[3];
        }

        if ((actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_AIR_TRICK ||
                actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_TRICK_UP ||
                actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_TRICK_DOWN) &&
            !fasterDarkslayer.newSpeedSet) {


            // Setting the new speed
            activeCrimsonGameplay.Cheats.Speed.human = fasterDarkslayer.newSpeed;
            activeCrimsonGameplay.Cheats.Speed.dTVergil[0] = fasterDarkslayer.newSpeed;
            activeCrimsonGameplay.Cheats.Speed.dTVergil[1] = fasterDarkslayer.newSpeed;
            activeCrimsonGameplay.Cheats.Speed.dTVergil[2] = fasterDarkslayer.newSpeed;
            activeCrimsonGameplay.Cheats.Speed.dTVergil[3] = fasterDarkslayer.newSpeed;

            fasterDarkslayer.newSpeedSet = true;
        } else if (!(actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_AIR_TRICK ||
                       actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_TRICK_UP ||
                       actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_TRICK_DOWN) &&
                   fasterDarkslayer.newSpeedSet) {

            // Restoring the original speeds
            activeCrimsonGameplay.Cheats.Speed.human = fasterDarkslayer.storedSpeedHuman;
            activeCrimsonGameplay.Cheats.Speed.dTVergil[0] = fasterDarkslayer.storedSpeedDevil[0];
            activeCrimsonGameplay.Cheats.Speed.dTVergil[1] = fasterDarkslayer.storedSpeedDevil[1];
            activeCrimsonGameplay.Cheats.Speed.dTVergil[2] = fasterDarkslayer.storedSpeedDevil[2];
            activeCrimsonGameplay.Cheats.Speed.dTVergil[3] = fasterDarkslayer.storedSpeedDevil[3];


            fasterDarkslayer.newSpeedSet = false;
        }
    }
}

float DrainDTBar(float currentDT, float maxDT, float elapsedTime, bool dtOn, float drainTimeDTOn, float drainTimeDTOff) {
	float drainTime = dtOn ? drainTimeDTOn : drainTimeDTOff;


	// Calculate the proportion of the total drain time that has passed
	float timeRatio = elapsedTime / drainTime;

	// Clamp timeRatio between 0.0 and 1.0 to ensure it doesn't exceed the intended range
	timeRatio = glm::clamp(timeRatio, 0.0f, 1.0f);

	// Calculate the new DT based on the ratio
	float newDT = maxDT * (1.0f - timeRatio);

	return (newDT > 0.0f) ? newDT : 0.0f;
}

float DrainMirageGauge(float currentMP, float elapsedTime, float totalDrainTime) {

	// Calculate the proportion of the total drain time that has passed
	float timeRatio = elapsedTime / totalDrainTime;

	// Clamp timeRatio between 0.0 and 1.0 to ensure it doesn't exceed the intended range
	timeRatio = glm::clamp(timeRatio, 0.0f, 1.0f);

	// Calculate the new DT based on the ratio
	float newMP = maxMiragePointsAmount * (1.0f - timeRatio);

	return (newMP > 0.0f) ? newMP : 0.0f;
}

#pragma endregion

#pragma region InertiaThings


void LastEventStateQueue(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData  = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsActiveCharacterActor(actorData)) return;
    auto playerIndex = actorData.newPlayerIndex;


    auto lastEvent = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastEvent : crimsonPlayer[playerIndex].lastEventClone;
    auto lastState = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastState : crimsonPlayer[playerIndex].lastStateClone;

    auto* lastEvents =
        (actorData.newEntityIndex == 0) ? &crimsonPlayer[playerIndex].lastEvents : &crimsonPlayer[playerIndex].lastEventsClone;
    auto* lastStates =
        (actorData.newEntityIndex == 0) ? &crimsonPlayer[playerIndex].lastStates : &crimsonPlayer[playerIndex].lastStatesClone;


    if (lastEvents->back() != lastEvent) {
        lastEvents->push_back(lastEvent);
    }
    if (lastEvents->size() > 2) {
        crimsonPlayer[playerIndex].lastLastEvent = lastEvents->at(lastEvents->size() - 2);
    }

    if (lastEvents->size() > 4) {
        lastEvents->erase(lastEvents->begin());
    }

    if (lastStates->back() != lastState) {
        lastStates->push_back(lastState);
    }
    if (lastStates->size() > 2) {
        crimsonPlayer[playerIndex].lastLastState = lastStates->at(lastStates->size() - 2);
    }

    if (lastStates->size() > 4) {
        lastStates->erase(lastStates->begin());
    }
}

void FreeformSoftLockController(byte8* actorBaseAddr) {
	using namespace ACTION_DANTE;
	using namespace ACTION_VERGIL;
	using namespace ACTOR_EVENT;
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
	auto playerIndex = actorData.newPlayerIndex;

	auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));
	auto& gamepad = GetGamepad(actorData.newGamepad);
	auto tiltDirection = GetRelativeTiltDirection(actorData);
	auto radius = gamepad.leftStickRadius;
	uint16 relativeTilt = 0;
	relativeTilt = (actorData.cameraDirection + actorData.leftStickPosition);
	uint16 rotationStick = (relativeTilt - 0x8000);
	auto& backslide = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[actorData.newPlayerIndex].backslide
		: crimsonPlayer[actorData.newPlayerIndex].backslideClone;


	auto* i = &crimsonPlayer[playerIndex].inertia;

	bool inAerialRave = (actorData.action == REBELLION_AERIAL_RAVE_PART_1 || actorData.action == REBELLION_AERIAL_RAVE_PART_2 ||
		actorData.action == REBELLION_AERIAL_RAVE_PART_3 || actorData.action == REBELLION_AERIAL_RAVE_PART_4);

	bool inSkyDance = (actorData.action == AGNI_RUDRA_SKY_DANCE_PART_1 || actorData.action == AGNI_RUDRA_SKY_DANCE_PART_2 ||
		actorData.action == AGNI_RUDRA_SKY_DANCE_PART_3);

	bool inAir = (actorData.state & STATE::IN_AIR);
	bool lastInAir = (actorData.lastState & STATE::IN_AIR);
	static uint8 currentMovePlayer[PLAYER_COUNT] = { 0 };
	static uint8 currentMoveClone[PLAYER_COUNT] = { 0 };
	uint8& currentMove = (actorData.newEntityIndex == 0) ? currentMovePlayer[playerIndex] : currentMoveClone[playerIndex];

	static uint16 cachedRotationPlayer[PLAYER_COUNT] = { 0 };
	static uint16 cachedRotationClone[PLAYER_COUNT] = { 0 };
	uint16& cachedRotation = (actorData.newEntityIndex == 0) ? cachedRotationPlayer[playerIndex] : cachedRotationClone[playerIndex];

	auto& actionTimer =
		(actorData.newEntityIndex == 1) ? crimsonPlayer[playerIndex].actionTimerClone : crimsonPlayer[playerIndex].actionTimer;

	// We add Backslide here as a way to always guarantee Freeform Soft Lock Helper is on during it. So that it may behave in a similar fashion to 
	// Royal Release which the default Point Blank move does not. (disables the game's own rotation set when executing the move) - Mia
	CrimsonDetours::ToggleFreeformSoftLockHelper(activeCrimsonGameplay.Gameplay.General.freeformSoftLock || backslide.performing);

	float reversalWindow = (activeCrimsonGameplay.Gameplay.General.bufferlessReversals) ?
		std::clamp(activeCrimsonGameplay.Gameplay.General.reversalWindow, 100.0f, 300.0f) / 1000.0f
		: 0.02f;

	if (!activeCrimsonGameplay.Gameplay.General.freeformSoftLock && !backslide.performing) {
		// Crimson's Air Dragon and Air Whirlwind only swap the action mid-air, and the game copies the facing at
		// the first frame of the move as its launch direction. With Freeform on, the controller faces the enemy
		// at that point; with it off nothing does, so the move launches along a stale (reversed) facing.
		// lastAction can't tell these overrides apart (it ends up equal to action), so we record whether the
		// action began airborne, which excludes the vanilla grounded Rising Dragon / Whirlwind launches.
		static uint8 trackedAction[PLAYER_COUNT][ENTITY_COUNT] = {};
		static bool startedInAir[PLAYER_COUNT][ENTITY_COUNT] = {};
		auto entityIndex = actorData.newEntityIndex;

		if (actorData.action != trackedAction[playerIndex][entityIndex]) {
			trackedAction[playerIndex][entityIndex] = actorData.action;
			startedInAir[playerIndex][entityIndex] = inAir;
		}

		bool inAirLaunchMove = actorData.character == CHARACTER::DANTE && startedInAir[playerIndex][entityIndex] &&
			(actorData.action == BEOWULF_RISING_DRAGON_LAUNCH || actorData.action == AGNI_RUDRA_WHIRLWIND_LAUNCH);

		if (inAirLaunchMove && lockOn && actionTimer < 0.1f && actorData.eventData[0].event == ACTOR_EVENT::ATTACK) {
			actorData.rotation = (entityIndex == 0)
				? crimsonPlayer[playerIndex].rotationTowardsEnemy
				: crimsonPlayer[playerIndex].rotationCloneTowardsEnemy;
		}
		return;
	}

	auto GetAutoRotation = [&]() -> uint16 {
		return (actorData.newEntityIndex == 0)
			? crimsonPlayer[playerIndex].rotationTowardsEnemy
			: crimsonPlayer[playerIndex].rotationCloneTowardsEnemy;
		};

	auto HandleRotationForMultiPartMove = [&](std::initializer_list<int> moveParts, uint16 stickRotation) {
		// First part of the move
		if (actorData.action == *moveParts.begin()) {
			actorData.rotation = (stickRotation != static_cast<uint16>(-1)) ? stickRotation : GetAutoRotation();
			cachedRotation = actorData.rotation;  // Cache rotation for subsequent parts
		}
		// For all subsequent parts of the multi-part move
		else if (std::find(moveParts.begin() + 1, moveParts.end(), actorData.action) != moveParts.end()) {
			actorData.rotation = cachedRotation;
		}
		// For all other moves
		else {
			actorData.rotation = (stickRotation != static_cast<uint16>(-1)) ? stickRotation : GetAutoRotation();;
		}
		};

	if (actorData.eventData[0].event == ACTOR_EVENT::ATTACK) {

		if (!lockOn && actionTimer < reversalWindow) {
			uint16 stickRotation = (radius >= RIGHT_STICK_DEADZONE) ? rotationStick : static_cast<uint16>(-1);  // Use -1 as a flag for neutral stick

			if (currentMove != actorData.action) {
				// Character-specific handling for multi-part moves
				if (actorData.character == CHARACTER::DANTE) {

					if (actorData.action == EBONY_IVORY_AIR_NORMAL_SHOT || actorData.action == ROYALGUARD_RELEASE_1 ||
						actorData.action == ROYALGUARD_RELEASE_2 || actorData.action == ROYALGUARD_RELEASE_3 ||
						actorData.action == ROYALGUARD_RELEASE_4 || actorData.action == ROYALGUARD_AIR_RELEASE_1 ||
						actorData.action == ROYALGUARD_AIR_RELEASE_2 || actorData.action == ROYALGUARD_AIR_RELEASE_3 ||
						actorData.action == ROYALGUARD_AIR_RELEASE_4) return;

					HandleRotationForMultiPartMove({ ROYALGUARD_RELEASE_1, ROYALGUARD_RELEASE_2 }, stickRotation);
					HandleRotationForMultiPartMove({ ROYALGUARD_AIR_RELEASE_1, ROYALGUARD_AIR_RELEASE_2 }, stickRotation);
					HandleRotationForMultiPartMove({ REBELLION_HIGH_TIME, REBELLION_HIGH_TIME_LAUNCH }, stickRotation);
				} else if (actorData.character == CHARACTER::VERGIL) {
					HandleRotationForMultiPartMove({ YAMATO_FORCE_EDGE_HIGH_TIME, YAMATO_FORCE_EDGE_HIGH_TIME_LAUNCH }, stickRotation);
				} else {
					// Default handling for other characters
					actorData.rotation = (stickRotation != static_cast<uint16>(-1)) ? stickRotation : GetAutoRotation();
				}

				currentMove = actorData.action;  // Update current move
			}

			cachedRotation = actorData.rotation;  // Keep cached rotation updated
		} else if (lockOn && actionTimer < 0.1f) {

			// Exceptions
            // Royal Release as Exception to AutoRotation towards enemy
			if (actorData.character == CHARACTER::DANTE && (
				actorData.action == ROYALGUARD_RELEASE_2 || actorData.action == ROYALGUARD_RELEASE_3 ||
				actorData.action == ROYALGUARD_RELEASE_4 ||
				actorData.action == ROYALGUARD_AIR_RELEASE_2 || actorData.action == ROYALGUARD_AIR_RELEASE_3 ||
				actorData.action == ROYALGUARD_AIR_RELEASE_4 ||
				actorData.action == REBELLION_STINGER_LEAP ||
				(actorData.action == SHOTGUN_POINT_BLANK && backslide.performing))) return;

			actorData.rotation = GetAutoRotation();

			cachedRotation = actorData.rotation;  // Keep cached rotation updated
		}
	} else {
		if (actorData.eventData[0].lastEvent == ACTOR_EVENT::ATTACK) {
			currentMove = 0;  // Reset move tracking after the attack
		}
	}
}

namespace {

struct DirectionalMoveFamily {
	uint8 character;
	uint8 firstAction;
	uint8 lastAction;
	uint8 word;
	byte32 mask;
};

constexpr byte32 DirectionalMoveFamilyMask(int firstAction, int lastAction) {
	const int firstBit = firstAction % 32;
	const int lastBit = lastAction % 32;
	const byte32 lowMask = (1u << firstBit) - 1u;
	const byte32 highMask = 0xFFFFFFFFu >> (31 - lastBit);
	return highMask & ~lowMask;
}

// Action ids line up with the expertise bit ids for these families.
constexpr DirectionalMoveFamily MakeDirectionalMoveFamily(int character, int firstAction, int lastAction) {
	return { static_cast<uint8>(character), static_cast<uint8>(firstAction), static_cast<uint8>(lastAction),
		static_cast<uint8>(firstAction / 32), DirectionalMoveFamilyMask(firstAction, lastAction) };
}

constexpr DirectionalMoveFamily kDirectionalMoveFamilies[] = {
	MakeDirectionalMoveFamily(CHARACTER::DANTE, ACTION_DANTE::REBELLION_STINGER_LEVEL_1, ACTION_DANTE::REBELLION_STINGER_LEVEL_2),
	MakeDirectionalMoveFamily(CHARACTER::DANTE, ACTION_DANTE::CERBERUS_REVOLVER_LEVEL_1, ACTION_DANTE::CERBERUS_REVOLVER_LEVEL_2),
	MakeDirectionalMoveFamily(CHARACTER::DANTE, ACTION_DANTE::AGNI_RUDRA_JET_STREAM_LEVEL_1, ACTION_DANTE::AGNI_RUDRA_JET_STREAM_LEVEL_3),
	MakeDirectionalMoveFamily(CHARACTER::DANTE, ACTION_DANTE::NEVAN_REVERB_SHOCK_LEVEL_1, ACTION_DANTE::NEVAN_REVERB_SHOCK_LEVEL_2),
	MakeDirectionalMoveFamily(CHARACTER::DANTE, ACTION_DANTE::BEOWULF_STRAIGHT_LEVEL_1, ACTION_DANTE::BEOWULF_STRAIGHT_LEVEL_2),
	MakeDirectionalMoveFamily(CHARACTER::VERGIL, ACTION_VERGIL::YAMATO_RAPID_SLASH_LEVEL_1, ACTION_VERGIL::YAMATO_RAPID_SLASH_LEVEL_2),
	MakeDirectionalMoveFamily(CHARACTER::VERGIL, ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_1, ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_2),
	MakeDirectionalMoveFamily(CHARACTER::VERGIL, ACTION_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_1, ACTION_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_2),
};

const DirectionalMoveFamily* FindDirectionalMoveFamily(uint8 character, uint8 action) {
	for (const auto& family : kDirectionalMoveFamilies) {
		if (family.character == character && action >= family.firstAction && action <= family.lastAction) {
			return &family;
		}
	}
	return nullptr;
}

constexpr byte32 AlternateDirectionalMoveWord(byte32 activeWord, byte32 ownedWord, byte32 familyMask, bool alternate) {
	byte32 word = activeWord & ~familyMask;
	const byte32 highest = std::bit_floor(activeWord & familyMask);
	if (highest == 0) {
		return word;
	}
	word |= highest;
	if (alternate) {
		word |= std::bit_floor(ownedWord & familyMask & (highest - 1));
	}
	return word;
}

static_assert(AlternateDirectionalMoveWord(0x00000100u, 0x00000180u, 0x00000180u, true) == 0x00000180u);
static_assert(AlternateDirectionalMoveWord(0x00000080u, 0x00000180u, 0x00000180u, true) == 0x00000080u);
static_assert(AlternateDirectionalMoveWord(0x00000100u, 0x00000100u, 0x00000180u, true) == 0x00000100u);
static_assert(AlternateDirectionalMoveWord(0x10000000u, 0x1C000000u, 0x1C000000u, true) == 0x18000000u);
static_assert(AlternateDirectionalMoveWord(0x1C000000u, 0x1C000000u, 0x1C000000u, true) == 0x18000000u);
static_assert(AlternateDirectionalMoveWord(0x18000000u, 0x1C000000u, 0x1C000000u, false) == 0x10000000u);
static_assert(AlternateDirectionalMoveWord(0x00000102u, 0x00000180u, 0x00000180u, true) == 0x00000182u);

uint8 TriggerTieredDirectionalMoves(byte8* actorBaseAddr, uint8(__fastcall* trampoline)(byte8*)) {
	if (!actorBaseAddr) {
		return trampoline(actorBaseAddr);
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	const bool alternate = activeCrimsonGameplay.Gameplay.General.consecutiveDirectionalMoves == CONSECUTIVEDIRECTIONALMOVES::ALTERNATING;
	// Vanilla already filters lower tiers; CCS still needs the scoped busy mask when alternation is off.
	if (!activeConfig.Actor.enable && !alternate) {
		return trampoline(actorBaseAddr);
	}
	if (!(actorData.state & STATE::BUSY) || (actorData.state & STATE::IN_AIR)) {
		return trampoline(actorBaseAddr);
	}
	const auto* family = FindDirectionalMoveFamily(actorData.character, actorData.action);
	if (!family) {
		return trampoline(actorBaseAddr);
	}

	auto& activeWord = actorData.activeExpertise[family->word];
	const byte32 originalWord = activeWord;
	// CCS projects ownership into activeExpertise; vanilla reads the native ownership bank.
	const byte32 ownedWord = activeConfig.Actor.enable ? originalWord : actorData.ownedExpertise[family->word];
	const byte32 effectiveWord = AlternateDirectionalMoveWord(originalWord, ownedWord, family->mask, alternate);
	if (effectiveWord == originalWord) {
		return trampoline(actorBaseAddr);
	}

	// Scope the temporary word to the native call, then restore only the family bits.
	activeWord = effectiveWord;
	const uint8 result = trampoline(actorBaseAddr);
	activeWord = (activeWord & ~family->mask) | (originalWord & family->mask);
	return result;
}

} // namespace

uint8 TriggerDirectionalMoves(byte8* actorBaseAddr, uint8(__fastcall* trampoline)(byte8*)) {
	g_ConsecutiveDirectionalMoves_Full = activeCrimsonGameplay.Gameplay.General.consecutiveDirectionalMoves == CONSECUTIVEDIRECTIONALMOVES::FULL;
	g_ConsecutiveDirectionalMoves_Bypassed = false;
	if (!actorBaseAddr) {
		return trampoline(actorBaseAddr);
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	const uint8 previousAction = actorData.action;
	const uint8 result = TriggerTieredDirectionalMoves(actorBaseAddr, trampoline);
	if (result == 1 && g_ConsecutiveDirectionalMoves_Bypassed && actorData.action == previousAction && actorData.lastAction == previousAction) {
		// The action doesn't change, so our timers wouldn't restart on their own
		if (IsActiveCharacterActor(actorData) && actorData.newPlayerIndex < PLAYER_COUNT) {
			const auto playerIndex = actorData.newPlayerIndex;
			const bool isMain = actorData.newEntityIndex == ENTITY::MAIN;
			auto& actionTimer = isMain ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
			auto& stingerInput = isMain ? crimsonPlayer[playerIndex].stingerInput : crimsonPlayer[playerIndex].stingerInputClone;
			auto& risingStarInput = isMain ? crimsonPlayer[playerIndex].risingStarInput : crimsonPlayer[playerIndex].risingStarInputClone;
			actionTimer = 0;
			stingerInput.meleeReleasedStinger = false;
			risingStarInput.meleeReleasedRisingStar = false;
		}
	}
	g_ConsecutiveDirectionalMoves_Bypassed = false;
	return result;
}

void BulletMagnetism(byte8* actorBaseAddr) {
	using namespace ACTION_DANTE;
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
	if (actorData.character != CHARACTER::DANTE) return;
	if (!activeCrimsonGameplay.Gameplay.General.inertia) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));
	auto& gamepad = GetGamepad(actorData.newGamepad);
	auto& bulletMagnetism = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].bulletMagnetism : 
		crimsonPlayer[playerIndex].bulletMagnetismClone;
	
	// Bullet Magnetism
	static bool prevShootButton[PLAYER_COUNT][ENTITY_COUNT] = {};
	auto entityIndex = actorData.newEntityIndex;
	bool shootButtonDown = (gamepad.buttons[0] & GetBinding(BINDING::SHOOT)) != 0;
	bool shootButtonPressed = shootButtonDown && !prevShootButton[playerIndex][entityIndex];
	prevShootButton[playerIndex][entityIndex] = shootButtonDown;
	bool inEbonyAirShot = (actorData.action == EBONY_IVORY_AIR_NORMAL_SHOT);

	if (inEbonyAirShot) {
		if (shootButtonPressed) {
			bulletMagnetism.gunButtonTimer = 0.0f;
		}
		else {
			bulletMagnetism.gunButtonTimer += CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier);
		}
	}
	else {
		bulletMagnetism.gunButtonTimer = 0.0f;
	}
	// gunButtonTimer only runs in E&I Air Normal Shot and resets on shoot press.

	if (inEbonyAirShot && bulletMagnetism.gunButtonTimer >= 0.22667f) {
		// Rotations use uint16 angle-space: 0..65535 maps to 0..2pi radians.
		// Subtract in uint16-space first to preserve wraparound (modular angle subtraction).
		int32 rotationDelta = static_cast<int32>(static_cast<uint16>(actorData.inertiaRotation - actorData.rotation));
		if (rotationDelta > 0x7FFF) {
			// Recenter to signed shortest-arc delta.
			rotationDelta -= 0x10000;
		}
		int32 rotationDeltaAbs = (rotationDelta >= 0) ? rotationDelta : -rotationDelta;

		// Now we detect if player is going backwards relative to their inertia direction, 
		// which would be indicated by a rotation delta greater than 90� (0x4000 in uint16-space).

		if (rotationDeltaAbs > 0x4000) {
			// 0x8000 is half-turn in uint16-space (180� = pi radians), so this inverts inertia direction.
			actorData.inertiaRotation = static_cast<uint16>(actorData.inertiaRotation + 0x8000);
		}
	}
}

void StoreInertia(byte8* actorBaseAddr) {
	// Here we store Momentum (Horizontal Pull) for Inertia to work. - Mia
	using namespace ACTION_DANTE;
	using namespace ACTION_VERGIL;

	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto playerIndex = actorData.newPlayerIndex;

	if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) {
		return;
	}

	auto* i = (actorData.newEntityIndex == 0) ? &crimsonPlayer[playerIndex].inertia : &crimsonPlayer[playerIndex].inertiaClone;
	auto action = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].action : crimsonPlayer[playerIndex].actionClone;
	auto motion = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motion : crimsonPlayer[playerIndex].motionClone;
	auto event = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].event : crimsonPlayer[playerIndex].eventClone;
    auto lastEvent = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastEvent : crimsonPlayer[playerIndex].lastEventClone;
    auto& skyLaunch = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].skyLaunch : crimsonPlayer[playerIndex].skyLaunchClone;
	auto state = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].state : crimsonPlayer[playerIndex].stateClone;
	auto horizontalPull =
		(actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].horizontalPull : crimsonPlayer[playerIndex].horizontalPullClone;

	bool inAerialRave = (action == REBELLION_AERIAL_RAVE_PART_1 || action == REBELLION_AERIAL_RAVE_PART_2 ||
		action == REBELLION_AERIAL_RAVE_PART_3 || action == REBELLION_AERIAL_RAVE_PART_4);

	bool inSkyDance =
		(action == AGNI_RUDRA_SKY_DANCE_PART_1 || action == AGNI_RUDRA_SKY_DANCE_PART_2 || action == AGNI_RUDRA_SKY_DANCE_PART_3);

	auto& animTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer : crimsonPlayer[playerIndex].motionTimerClone;
    auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
	auto& guardflyTimer = i->guardflyTimer;


	// Part on an idea for a bufferless high time reversal - discarded
	// 		if (!(actorData.action == REBELLION_HIGH_TIME ||
	// 			actorData.action == REBELLION_HIGH_TIME_LAUNCH)) {
	// 			highTimeRotation = actorData.rotation;
	// 		}


	if (!(event == ACTOR_EVENT::JUMP_CANCEL && motion == 33)) {

		if (!inAerialRave || event != ACTOR_EVENT::ATTACK) {
			i->aerialRave.cachedPull = horizontalPull;
			i->aerialRave.cachedRotation = actorData.rotation;
		}

		if (action != CERBERUS_AIR_FLICKER || event != ACTOR_EVENT::ATTACK) {
			i->airFlicker.cachedPull = horizontalPull;
			i->airFlicker.cachedRotation = actorData.rotation;
		}

		if (action != CERBERUS_SWING || event != ACTOR_EVENT::ATTACK) {
			i->swing.cachedPull = horizontalPull;
		}

		if (!inSkyDance || event != ACTOR_EVENT::ATTACK) {
			i->skyDance.cachedPull = horizontalPull;
			i->skyDance.cachedRotation = actorData.rotation;
		}

		if (!(action == NEVAN_AIR_SLASH_PART_1 || action == NEVAN_AIR_SLASH_PART_2) || event != ACTOR_EVENT::ATTACK) {

			i->airSlash.cachedPull = horizontalPull;
			i->airSlash.cachedRotation = actorData.rotation;
		}

// 		if (action != BEOWULF_THE_HAMMER) {
// 			i->theHammer.cachedPull = horizontalPull;
// 			i->theHammer.cachedRotation = actorData.rotation;
// 		}

		if (action != BEOWULF_TORNADO || event != ACTOR_EVENT::ATTACK) {
			i->tornado.cachedPull = horizontalPull;
		}

		if (action != EBONY_IVORY_RAIN_STORM || event != ACTOR_EVENT::ATTACK) {
			i->rainstorm.cachedPull = horizontalPull;
		}


		if (action != SHOTGUN_AIR_FIREWORKS || event != ACTOR_EVENT::ATTACK) {
			i->fireworks.cachedPull = horizontalPull;
		}

		if (action != EBONY_IVORY_AIR_NORMAL_SHOT || event != ACTOR_EVENT::ATTACK) {
			i->ebonyShot.cachedPull = horizontalPull;
		}

		if (action != SHOTGUN_AIR_NORMAL_SHOT || event != ACTOR_EVENT::ATTACK) {
			i->shotgunShot.cachedPull = horizontalPull;
		}

		if (action != ARTEMIS_AIR_NORMAL_SHOT || event != ACTOR_EVENT::ATTACK) {
			i->artemisShot.cachedPull = horizontalPull;
		}

		if (action != ARTEMIS_AIR_MULTI_LOCK_SHOT || event != ACTOR_EVENT::ATTACK) {
			i->artemisMultiLockShot.cachedPull = horizontalPull;
		}

		if (!actorData.airGuard) {
			i->airGuard.cachedRotation = actorData.rotation;
		}

		bool inGuardFlyableMoves = ((action == BEOWULF_KILLER_BEE && actorData.horizontalPull > 05.0f) || 
            (action == NEVAN_VORTEX && actorData.horizontalPull > 20.0f && actionTimer < 0.95f) ||
            ((action == ROYALGUARD_AIR_RELEASE_2 || action == ROYALGUARD_RELEASE_2) && actorData.horizontalPull > 20.0f) ||
			(action == REBELLION_STINGER_LEAP && actorData.horizontalPull >= 18.0f));

		bool inSlowerGuarflyableMoves = (action == NEVAN_AIR_PLAY && actorData.horizontalPull > 4.0f);

		// Important for Guardflying.
		if (!actorData.airGuard && event != ACTOR_EVENT::JUMP_CANCEL && event != ACTOR_EVENT::AIR_HIKE) {
			if (event == ACTOR_EVENT::TRICKSTER_SKY_STAR) {
				i->airGuard.cachedPull = 28.0f;
			}
			else if (event == ACTOR_EVENT::ATTACK) {
				if (inGuardFlyableMoves) {

					i->airGuard.cachedPull = 28.0f;
				}

				if (inSlowerGuarflyableMoves) {
					i->airGuard.cachedPull = 17.0f;  // A lower pull for moves that should be guardflyable but not as fast as the others, like Nevan Air Play.
				}
			} else {
				i->airGuard.cachedPull = 3.0f;
			}
			
		} 

        if (action == NEVAN_VORTEX && i->airGuard.cachedPull == 28.0f && actionTimer > 0.95f) {
			i->airGuard.cachedPull = 3.0f;  // Reset pull after 0.95s to cut the end of Vortex, preventing Vortex guardfly out of thin air - Berth.
        }

		if ((action == ROYALGUARD_RELEASE_2 ||
            action == ROYALGUARD_AIR_RELEASE_2 ) && i->airGuard.cachedPull == 28.0f && actionTimer > 0.4f) {
			i->airGuard.cachedPull = 3.0f;  // Same reasoning as Vortex.
		}

		if ((action == ROYALGUARD_RELEASE_2 ||
			action == ROYALGUARD_AIR_RELEASE_2) && i->airGuard.cachedPull == 28.0f && skyLaunch.executing) {
			i->airGuard.cachedPull = 3.0f;  // Prevent Sky Launch from being guardflyable.
		}
	}


	// GUARDFLY TIMING
	float timing = 0.14f;
	if (i->airGuard.cachedPull >= 17.0f && event == ACTOR_EVENT::JUMP_CANCEL && 
		(actorData.eventData[0].lastEvent == ACTOR_EVENT::ATTACK || actorData.eventData[0].lastEvent == ACTOR_EVENT::TRICKSTER_SKY_STAR ||
		actorData.eventData[0].lastEvent == ACTOR_EVENT::JUMP_CANCEL)) {

		if (guardflyTimer > timing) {
			i->airGuard.cachedPull = 3.0f;  // Reset pull 
		}

		if (actorData.horizontalPull >= 17.0f && event != ACTOR_EVENT::AIR_HIKE) {
			CrimsonTimers::ResetGuardflyTimer(guardflyTimer);
		}
	}
	// Handle Air Hike Event (Separate from Jump Cancel)
	else if (i->airGuard.cachedPull >= 17.0f && event == ACTOR_EVENT::AIR_HIKE) {

		if (animTimer < 0.01f) {
			CrimsonTimers::ResetGuardflyTimer(guardflyTimer);
		}

		if (guardflyTimer > timing) {
			i->airGuard.cachedPull = 3.0f;  // Reset pull after 0.3s
		}

		if (actorData.horizontalPull >= 17.0f) {
			CrimsonTimers::ResetGuardflyTimer(guardflyTimer);
		}
	} 
	else if (action == REBELLION_STINGER_LEAP) { // Leap is an exception to the timing rule. Its guardfly timer will only proceed on air hike instead of move start.
		CrimsonTimers::ResetGuardflyTimer(guardflyTimer); // Prevent the timer from starting / accumulating.
	}
}

void InertiaController(byte8* actorBaseAddr) {
    // Inertia implementation. Momentum (or Pull) is stored before a certain move is executed, then
    // when it's executed the stored pull is applied and may carry over to the next; some moves had their overall momentum
    // increased a bit as well.

    using namespace ACTION_DANTE;
    using namespace ACTION_VERGIL;
    using namespace ACTOR_EVENT;

    if (!actorBaseAddr) {
        return;
    }
    auto& actorData  = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;
    auto* i = (actorData.newEntityIndex == 0) ? &crimsonPlayer[playerIndex].inertia : &crimsonPlayer[playerIndex].inertiaClone;
	auto& action = actorData.action;
	auto& lastAction = actorData.lastAction;
	auto& motion = actorData.motionData[0].index;
	auto& event = actorData.eventData[0].event;
	auto& state = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].state : crimsonPlayer[playerIndex].stateClone;

	bool inAttack = event == ACTOR_EVENT::ATTACK;

    bool inAerialRave = (action == REBELLION_AERIAL_RAVE_PART_1 || action == REBELLION_AERIAL_RAVE_PART_2 ||
                         action == REBELLION_AERIAL_RAVE_PART_3 || action == REBELLION_AERIAL_RAVE_PART_4) &&
						inAttack;

    bool inSkyDance =
        (action == AGNI_RUDRA_SKY_DANCE_PART_1 || action == AGNI_RUDRA_SKY_DANCE_PART_2 || action == AGNI_RUDRA_SKY_DANCE_PART_3);
    auto& animTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer : crimsonPlayer[playerIndex].motionTimerClone;
    auto& guarflyTimer = i->guardflyTimer;
	auto gamepad = GetGamepad(actorData.newGamepad);

    if (actorData.character == CHARACTER::DANTE) {

        // Guardfly
        if (motion == 5 && actorData.airGuard && (event == JUMP_CANCEL || event == AIR_HIKE)) {

			actorData.horizontalPull = i->airGuard.cachedPull;
			actorData.verticalPullMultiplier = -2;
			// Drop the jump lift on a guardfly, even if jump is still held.
			if (i->airGuard.cachedPull >= 17.0f && actorData.verticalPull > 0.0f) {
				actorData.verticalPull = 0.0f;
			}
        }

        if (event == 17 && state & STATE::IN_AIR) { // Attacking in Air

            // Rainstorm
            if (action == EBONY_IVORY_RAIN_STORM) {

                if (i->rainstorm.cachedPull < 0) {
                    i->rainstorm.cachedPull = i->rainstorm.cachedPull * -1.0f;
                }

                float momentum = glm::clamp(i->rainstorm.cachedPull, -9.0f, 9.0f);

                actorData.horizontalPull = momentum / 2.0;
            }

            // E&I Normal Shot
            else if (action == EBONY_IVORY_AIR_NORMAL_SHOT) {
               
                if (i->ebonyShot.cachedPull < 0) {
                    i->ebonyShot.cachedPull = i->ebonyShot.cachedPull * -1.0f;
                }

                i->ebonyShot.cachedPull = glm::clamp(i->ebonyShot.cachedPull, -4.0f, 4.0f);

                actorData.horizontalPull           = i->ebonyShot.cachedPull;
                actorData.horizontalPullMultiplier = 0.03f;
            }

            // Shotgun Normal Shot
            else if (action == SHOTGUN_AIR_NORMAL_SHOT) {
                if (i->shotgunShot.cachedPull < 0) {
                    i->shotgunShot.cachedPull = i->shotgunShot.cachedPull * -1.0f;
                }

                i->shotgunShot.cachedPull = glm::clamp(i->shotgunShot.cachedPull, -5.0f, 5.0f);

                actorData.horizontalPull           = i->shotgunShot.cachedPull;
                actorData.horizontalPullMultiplier = 0.05f;
            }

            // Artemis Normal Shot
            else if (action == ARTEMIS_AIR_NORMAL_SHOT) {
                if (i->artemisShot.cachedPull < 0) {
                    i->artemisShot.cachedPull = i->artemisShot.cachedPull * -1.0f;
                }

                i->artemisShot.cachedPull = glm::clamp(i->artemisShot.cachedPull, -5.0f, 5.0f);

                actorData.horizontalPull           = i->artemisShot.cachedPull;
                actorData.horizontalPullMultiplier = 0.05f;
            }

            // Artemis Multi-Lock Shot
            else if (action == ARTEMIS_AIR_MULTI_LOCK_SHOT) {
                if (i->artemisMultiLockShot.cachedPull < 0) {
                    i->artemisMultiLockShot.cachedPull = i->artemisMultiLockShot.cachedPull * -1.0f;
                }

                i->artemisMultiLockShot.cachedPull = glm::clamp(i->artemisMultiLockShot.cachedPull, -5.0f, 5.0f);

                actorData.horizontalPull           = i->artemisMultiLockShot.cachedPull;
                actorData.horizontalPullMultiplier = 0.05f;

            }

            // Fireworks
            else if (action == SHOTGUN_AIR_FIREWORKS) {
                if (i->fireworks.cachedPull < 0) {
                    i->fireworks.cachedPull = i->fireworks.cachedPull * -1.0f;
                }

                i->fireworks.cachedPull  = glm::clamp(i->fireworks.cachedPull, -9.0f, 9.0f);
                actorData.horizontalPull = i->fireworks.cachedPull / 1.5f;
            }

            // Aerial Rave
            else if (inAerialRave) {
                if (i->aerialRave.cachedPull < 0) {
                    i->aerialRave.cachedPull = i->aerialRave.cachedPull * -1.0f;
                }


                i->aerialRave.cachedPull = glm::clamp(i->aerialRave.cachedPull, -9.0f, 9.0f);
                // If this is any weapon air shot then inertia transfers (almost) completely
                if (lastAction != EBONY_IVORY_AIR_NORMAL_SHOT && lastAction != SHOTGUN_AIR_NORMAL_SHOT &&
                    lastAction != ARTEMIS_AIR_NORMAL_SHOT && lastAction != ARTEMIS_AIR_MULTI_LOCK_SHOT &&
                    lastAction != AGNI_RUDRA_SKY_DANCE_PART_1 && lastAction != AGNI_RUDRA_SKY_DANCE_PART_2 &&
                    lastAction != AGNI_RUDRA_SKY_DANCE_PART_3) {

                    actorData.horizontalPull = (i->aerialRave.cachedPull / 3.0) * 1.0f;

                } else {
                    actorData.horizontalPull = (i->aerialRave.cachedPull / 1.2f) * 1.0f;
                }
            }

            // Cerberus Flicker
            else if (action == CERBERUS_AIR_FLICKER) {

                if (i->airFlicker.cachedPull < 0) {
                    i->airFlicker.cachedPull = i->airFlicker.cachedPull * -1.0f;
                }

                i->airFlicker.cachedPull = glm::clamp(i->airFlicker.cachedPull, 2.0f, 9.0f);
                actorData.horizontalPull = (i->airFlicker.cachedPull / 2.0) * 1.0f;
            }

            // Cerberus Swing
            else if (action == CERBERUS_SWING && !IsInEcstasySwing(actorData)) {
                actorData.horizontalPull = (std::min)(std::fabs(i->swing.cachedPull), 4.0f);
            }

            // Sky Dance
            else if (inSkyDance) {

                if (i->skyDance.cachedPull < 0) {
                    i->skyDance.cachedPull = i->skyDance.cachedPull * -1.0f;
                }

                i->skyDance.cachedPull = glm::clamp(i->skyDance.cachedPull, 3.0f, 9.0f);

                if (lastAction != EBONY_IVORY_AIR_NORMAL_SHOT && lastAction != SHOTGUN_AIR_NORMAL_SHOT &&
                    lastAction != ARTEMIS_AIR_NORMAL_SHOT && lastAction != ARTEMIS_AIR_MULTI_LOCK_SHOT &&
                    lastAction != REBELLION_AERIAL_RAVE_PART_1 && lastAction != REBELLION_AERIAL_RAVE_PART_2 &&
                    lastAction != REBELLION_AERIAL_RAVE_PART_3) {

                    actorData.horizontalPull = (i->skyDance.cachedPull / 4.0f) * 1.0f;
                } else {
                    actorData.horizontalPull = (i->skyDance.cachedPull / 1.2f) * 1.0f;
                }
            }

            // Air Slash
            else if (action == NEVAN_AIR_SLASH_PART_1 || action == NEVAN_AIR_SLASH_PART_2) {

                if (i->airSlash.cachedPull < 0) {
                    i->airSlash.cachedPull = i->airSlash.cachedPull * -1.0f;
                }

                i->airSlash.cachedPull = glm::clamp(i->airSlash.cachedPull, -9.0f, 9.0f);

                actorData.horizontalPull = (i->airSlash.cachedPull / 1.5f) * 1.0f;
            }

            // The Hammer
            else if (action == BEOWULF_THE_HAMMER) {
                   actorData.horizontalPull = 0;  // Having inertia on Hammer makes it hard to use with the new input (lock on + back + style)
            }

            // Tornado
            else if (action == BEOWULF_TORNADO) {
                if (i->tornado.cachedPull < 0) {
                    i->tornado.cachedPull = i->tornado.cachedPull * -1.0f;
                }

                i->tornado.cachedPull    = glm::clamp(i->tornado.cachedPull, -9.0f, 9.0f);
                actorData.horizontalPull = (i->tornado.cachedPull / 1.5f) * 1.0f;

            }

            // Making Killer Bee's inertia be constant may lead to inconsistent speeds
            // therefore we generate guardflying inertia "artificially" so to speak.

        }
    }
}

void GravityCorrections(byte8* actorBaseAddr) {
	using namespace ACTION_DANTE;

	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;
    auto entityIndex = actorData.newEntityIndex;
	auto& action = actorData.action;
	auto& event = actorData.eventData[0].event;
	auto& state = actorData.state;
	auto& animTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer : crimsonPlayer[playerIndex].motionTimerClone;
    static bool setSkyStarGravityPlayer[PLAYER_COUNT][ENTITY_COUNT] = { false };
    auto& setSkyStarGravity = setSkyStarGravityPlayer[playerIndex][entityIndex];

	// Air Hike Resets weights
    if (event == ACTOR_EVENT::AIR_HIKE) {
		actorData.airSwordAttackCount = 0;
	}

    // Sky Star Gravity remains consistent regardless of weights
    if (event == ACTOR_EVENT::TRICKSTER_SKY_STAR && !setSkyStarGravity && animTimer < 0.2f) {
        actorData.verticalPullMultiplier = 0.0f;
        setSkyStarGravity = true;
    }
    else if (event != ACTOR_EVENT::TRICKSTER_SKY_STAR) {
        setSkyStarGravity = false;
    }
}

void ShotgunAirShotTweaks(byte8* actorBaseAddr) {
    // Reduces Shotgun Air Shot Gravity
	using namespace ACTION_DANTE;

	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto& action = actorData.action;

    if (action == SHOTGUN_AIR_NORMAL_SHOT) {
        actorData.verticalPullMultiplier = -1.6f; // Experimental: tweaking Shotgun Gravity to be lower.
    }
}

void AerialRaveGravityTweaks(byte8* actorBaseAddr) {
    // Increases gravity while air raving, while also adding weights into the equation. - Mia
    using namespace ACTION_DANTE;

    if (!actorBaseAddr) {
        return;
    }
    auto& actorData  = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;

    auto* tweak    = &crimsonPlayer[playerIndex].airFlickerTweak;
    auto& action    = actorData.action;
    auto& event     = actorData.eventData[0].event;
    auto& state     = actorData.state;
    auto& animTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer 
		: crimsonPlayer[playerIndex].motionTimerClone;
	auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer 
		: crimsonPlayer[playerIndex].actionTimerClone;

    bool inAerialRave = (action == REBELLION_AERIAL_RAVE_PART_1 || action == REBELLION_AERIAL_RAVE_PART_2 ||
                         action == REBELLION_AERIAL_RAVE_PART_3 || action == REBELLION_AERIAL_RAVE_PART_4);

    if (actorData.character == CHARACTER::DANTE) {
        if (state & STATE::ON_FLOOR || event == ACTOR_EVENT::JUMP_CANCEL) {
            tweak->gravity            = 0;
            tweak->gravityPre4Changed = false;
            tweak->gravity4Changed    = false;
        }
    }

    if (event == ACTOR_EVENT::ATTACK && state & STATE::IN_AIR && actorData.character == CHARACTER::DANTE) {


        if (inAerialRave && animTimer < 0.25f) { 
            if (action != REBELLION_AERIAL_RAVE_PART_4) {
                if (actorData.airSwordAttackCount == 1) {
					if (actionTimer <= 0.08667f) {
						actorData.verticalPull = 0;
						actorData.verticalPullMultiplier = 0;
					}
					else {
						actorData.verticalPullMultiplier = -0.14f;
					}
                    
                } else if (actorData.airSwordAttackCount > 1) {
                    if (!tweak->gravityPre4Changed) {

                        tweak->gravity += -1.0f;
                        tweak->gravityPre4Changed = true;
                    }
                    actorData.verticalPull           = tweak->gravity + (-0.3f * actorData.airSwordAttackCount);
                    actorData.verticalPullMultiplier = -0.5 * actorData.airSwordAttackCount;
                    tweak->gravity4Changed           = false;
                }
            } else if (action == REBELLION_AERIAL_RAVE_PART_4) {
                if (!tweak->gravity4Changed) {

                    tweak->gravity += -1.0f;
                    tweak->gravity4Changed = true;
                }
                actorData.verticalPull           = tweak->gravity + (-0.2f * actorData.airSwordAttackCount);
                actorData.verticalPullMultiplier = -0.1 * actorData.airSwordAttackCount;
            }
        }
    }
}

void AirFlickerGravityTweaks(byte8* actorBaseAddr) {
	// Reduces gravity while air flickering, while also adding weights into account.
	// Take into account that Vanilla gravity fall off is VericalPullMultiplier = -1.5f. - Mia
	using namespace ACTION_DANTE;

	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto& gamepad = GetGamepad(actorData.newGamepad);

	auto* tweak = (actorData.newEntityIndex == ENTITY::MAIN) ? &crimsonPlayer[playerIndex].airFlickerTweak : 
        &crimsonPlayer[playerIndex].airFlickerTweakClone;
	auto action = actorData.action;
	auto lastAction = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastAction : crimsonPlayer[playerIndex].lastActionClone;
	auto event =  actorData.eventData[0].event;
    auto motion = actorData.motionData[0].index;
	auto& state = actorData.state;
	auto actionTimer =
		(actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
    auto& lastActionTime = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastActionTime : crimsonPlayer[playerIndex].lastActionTimeClone;

	if (event == ACTOR_EVENT::ATTACK && event != ACTOR_EVENT::AIR_HIKE && event != ACTOR_EVENT::JUMP_CANCEL && event != ACTOR_EVENT::JUMP && state & STATE::IN_AIR && actorData.character == CHARACTER::DANTE) {

		if (action == CERBERUS_AIR_FLICKER) {
			if (!tweak->hasAppliedVerticalPullMultiplier) {
				if (motion == 7) {
					// Reduces Gravity Fall-off
                    if (actorData.airSwordAttackCount <= 1) {
                        actorData.verticalPullMultiplier = -0.22f; // Vanilla value is -0.27f
                    } else {
                        actorData.verticalPullMultiplier = -0.22f + (-0.05f * actorData.airSwordAttackCount);
                    }
					

// 					if ((actorData.style == STYLE::SWORDMASTER) && (gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION))) {
// 						actorData.state &= ~STATE::BUSY; // Allows you to cancel into another Flicker during the falling animation.
// 					}
				} else {
					
					// Reduces Gravity Fall-off
					//actorData.verticalPullMultiplier = -1.5f;
				}
				tweak->hasAppliedVerticalPullMultiplier = true;
			}
		} else {
			tweak->hasAppliedVerticalPullMultiplier = false; // Reset flag when not in flicker
		}

	} 
    if (action != CERBERUS_AIR_FLICKER || event != ACTOR_EVENT::ATTACK || (action != CERBERUS_AIR_FLICKER && lastAction != CERBERUS_AIR_FLICKER)) {
		// Reset flag if not in the action or the attack event
		tweak->hasAppliedVerticalPullMultiplier = false;
	}


}

void SkyDanceGravityTweaks(byte8* actorBaseAddr) {
	// Reduces gravity while sky dancing, while also adding weights into account.
	// This is also combined with the SkyDanceTweak in SetAction,
	// which separates Sky Dance Part 3 into its own ability, triggered by lock on + forward + style. - Mia
	using namespace ACTION_DANTE;

	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto& gamepad = GetGamepad(actorData.newGamepad);

	auto* tweak = (actorData.newEntityIndex == ENTITY::MAIN) ? &crimsonPlayer[playerIndex].skyDanceTweak :
		&crimsonPlayer[playerIndex].skyDanceTweakClone;
    auto action = actorData.action;
	auto lastAction = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastAction : crimsonPlayer[playerIndex].lastActionClone;
    auto event = actorData.eventData[0].event;
    auto motion = actorData.motionData[0].index;
	auto& state = actorData.state;
	auto actionTimer =
		(actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;

	bool inSkyDance = (action == AGNI_RUDRA_SKY_DANCE_PART_1 || action == AGNI_RUDRA_SKY_DANCE_PART_2);
	bool inSkyDanceLastAction = (lastAction == AGNI_RUDRA_SKY_DANCE_PART_1 || lastAction == AGNI_RUDRA_SKY_DANCE_PART_2);
    auto& lastActionTime = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastActionTime : crimsonPlayer[playerIndex].lastActionTimeClone;

	if (event == ACTOR_EVENT::ATTACK && event != ACTOR_EVENT::AIR_HIKE && event != ACTOR_EVENT::JUMP_CANCEL && event != ACTOR_EVENT::JUMP
		&& state & STATE::IN_AIR && actorData.character == CHARACTER::DANTE) {

		if (inSkyDance) {
			if (!tweak->hasAppliedVerticalPullMultiplier) {

				actorData.verticalPullMultiplier = (-0.04f * (actorData.airSwordAttackCount * 1.6f)); // Vanilla value is -0.04f

				tweak->hasAppliedVerticalPullMultiplier = true;
			}
		} else {
			tweak->hasAppliedVerticalPullMultiplier = false; // Reset flag when not in Sky Dance
		}
	}    

    if (!inSkyDance || event != ACTOR_EVENT::ATTACK) {
		// Reset flag if not in the action or the attack event
		tweak->hasAppliedVerticalPullMultiplier = false;
	}
}

void EbonyAndIvoryAerialTweaks(byte8* actorBaseAddr) {
	// Reduces gravity while sky dancing, while also adding weights into account.
	// This is also combined with the SkyDanceTweak in SetAction,
	// which separates Sky Dance Part 3 into its own ability, triggered by lock on + forward + style. - Mia
	using namespace ACTION_DANTE;

	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto& gamepad = GetGamepad(actorData.newGamepad);

	auto* tweak = (actorData.newEntityIndex == ENTITY::MAIN) ? &crimsonPlayer[playerIndex].ebonyIvoryTweak :
		&crimsonPlayer[playerIndex].ebonyIvoryTweakClone;
	auto action = actorData.action;
	auto lastAction = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastAction : crimsonPlayer[playerIndex].lastActionClone;
	auto event = actorData.eventData[0].event;
	auto motion = actorData.motionData[0].index;
	auto& state = actorData.state;
	auto actionTimer =
		(actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;

	bool inEbonyAndIvoryAirShot = (action == EBONY_IVORY_AIR_NORMAL_SHOT);
	auto& lastActionTime = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastActionTime : crimsonPlayer[playerIndex].lastActionTimeClone;

	if (event == ACTOR_EVENT::ATTACK && event != ACTOR_EVENT::AIR_HIKE && event != ACTOR_EVENT::JUMP_CANCEL && event != ACTOR_EVENT::JUMP
		&& state & STATE::IN_AIR && actorData.character == CHARACTER::DANTE) {

        if (inEbonyAndIvoryAirShot) {
			if (!tweak->hasAppliedVerticalPullMultiplier) {

                actorData.verticalPullMultiplier = (-1.2f - (0.3f * actorData.airSwordAttackCount));  // Vanilla value is -1.25f

				tweak->hasAppliedVerticalPullMultiplier = true;
			}
		} else {
			tweak->hasAppliedVerticalPullMultiplier = false; // Reset flag when not in Sky Dance
		}
	}

	if (!inEbonyAndIvoryAirShot || event != ACTOR_EVENT::ATTACK) {
		// Reset flag if not in the action or the attack event
		tweak->hasAppliedVerticalPullMultiplier = false;
	}
}

void DanteDownertia(byte8* actorBaseAddr) {
	using namespace ACTION_DANTE;

	if (!activeCrimsonGameplay.Gameplay.Dante.downertiaD) {
		return;
	}

	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto& gamepad = GetGamepad(actorData.newGamepad);

	auto& airFlickerTweak = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].airFlickerTweak :
		crimsonPlayer[playerIndex].airFlickerTweakClone;
	auto& skyDanceTweak = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].skyDanceTweak :
		crimsonPlayer[playerIndex].skyDanceTweakClone;
	auto action = actorData.action;
	auto lastAction = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastAction : crimsonPlayer[playerIndex].lastActionClone;
	auto event = actorData.eventData[0].event;
	auto motion = actorData.motionData[0].index;
	auto& state = actorData.state;
	auto actionTimer =
		(actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;

	bool inSkyDance = (action == AGNI_RUDRA_SKY_DANCE_PART_1 || action == AGNI_RUDRA_SKY_DANCE_PART_2);
	bool inSkyDanceLastAction = (lastAction == AGNI_RUDRA_SKY_DANCE_PART_1 || lastAction == AGNI_RUDRA_SKY_DANCE_PART_2);
	auto& lastActionTime = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastActionTime : crimsonPlayer[playerIndex].lastActionTimeClone;

	if (event != ACTOR_EVENT::ATTACK) {
		return;
	}

	// AIR FLICKER DOWNERTIA
	if (action != CERBERUS_AIR_FLICKER && lastAction == CERBERUS_AIR_FLICKER && lastActionTime < 0.30f && !airFlickerTweak.hasAppliedVerticalPullMultiplier) {
		actorData.verticalPullMultiplier = -0.05f + (-0.15f * (actorData.airSwordAttackCount + 6)); // Vanilla value is -0.27f
		airFlickerTweak.hasAppliedVerticalPullMultiplier = true;
	}

	if (action != CERBERUS_AIR_FLICKER || event != ACTOR_EVENT::ATTACK || (action != CERBERUS_AIR_FLICKER && lastAction != CERBERUS_AIR_FLICKER)) {
		// Reset flag if not in the action or the attack event
		airFlickerTweak.hasAppliedVerticalPullMultiplier = false;
	}


	// SKY DANCE DOWNERTIA
	if (!inSkyDance && (lastAction == AGNI_RUDRA_SKY_DANCE_PART_1 || lastAction == AGNI_RUDRA_SKY_DANCE_PART_2) && lastActionTime < 0.30f
		&& !skyDanceTweak.hasAppliedVerticalPullMultiplier) {
		actorData.verticalPullMultiplier = (-0.04f * ((actorData.airSwordAttackCount + 6) * 1.6f)); // Vanilla value is -0.04f
		skyDanceTweak.hasAppliedVerticalPullMultiplier = true;
	}

	if (!inSkyDance || event != ACTOR_EVENT::ATTACK) {
		// Reset flag if not in the action or the attack event
		skyDanceTweak.hasAppliedVerticalPullMultiplier = false;
	}
}

#pragma endregion

#pragma region GeneralGameplay

void DMC4Mobility(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	auto& event = actorData.eventData[0].event;
	auto& state = actorData.state;
	auto& airTrickCount = actorData.newAirTrickCount;
	static uint8 savedAirTrickCounts[PLAYER_COUNT][ENTITY_COUNT] = { 0 };
	auto& savedAirTrickCount = savedAirTrickCounts[playerIndex][entityIndex];
	bool enable = activeCrimsonGameplay.Gameplay.Dante.dmc4Mobility;
	static bool run = false;
	// Messing with default Mobility Settings to be equivalent to DMC4 counts.
	if (run != enable && enable) {
		defaultCrimsonGameplay.Cheats.Mobility.airHikeCount[1] = 2;
		defaultCrimsonGameplay.Cheats.Mobility.wallHikeCount[1] = 2;
		defaultCrimsonGameplay.Cheats.Mobility.skyStarCount[1] = 2;
		defaultCrimsonGameplay.Cheats.Mobility.danteAirTrickCount[1] = 2;
		run = enable;
	} else if (run != enable && !enable) {
		defaultCrimsonGameplay.Cheats.Mobility.airHikeCount[1] = 1;
		defaultCrimsonGameplay.Cheats.Mobility.wallHikeCount[1] = 1;
		defaultCrimsonGameplay.Cheats.Mobility.skyStarCount[1] = 1;
		defaultCrimsonGameplay.Cheats.Mobility.danteAirTrickCount[1] = 1;
		if (!activeCrimsonGameplay.Cheats.General.customMobility) {
			queuedCrimsonGameplay.Cheats.Mobility.airHikeCount[1] = 1;
			queuedCrimsonGameplay.Cheats.Mobility.wallHikeCount[1] = 1;
			queuedCrimsonGameplay.Cheats.Mobility.skyStarCount[1] = 1;
			queuedCrimsonGameplay.Cheats.Mobility.danteAirTrickCount[1] = 1;
			activeCrimsonGameplay.Cheats.Mobility.airHikeCount[1] = 1;
			activeCrimsonGameplay.Cheats.Mobility.wallHikeCount[1] = 1;
			activeCrimsonGameplay.Cheats.Mobility.skyStarCount[1] = 1;
			activeCrimsonGameplay.Cheats.Mobility.danteAirTrickCount[1] = 1;
		}
		run = enable;
	}
	if (!activeCrimsonGameplay.Gameplay.Dante.dmc4Mobility) {
		return;
	}
	// The Reset portion
	if (actorData.state & STATE::ON_FLOOR && event == ACTOR_EVENT::TRICKSTER_AIR_TRICK) {
		airTrickCount = savedAirTrickCount;
	} else {
		savedAirTrickCount = airTrickCount;
	}
}

void AdjustDMC4MobilitySettings() {
	if (activeCrimsonGameplay.Gameplay.Dante.dmc4Mobility) {
		queuedCrimsonGameplay.Cheats.Mobility.airHikeCount[1] = 2;
		queuedCrimsonGameplay.Cheats.Mobility.wallHikeCount[1] = 2;
		queuedCrimsonGameplay.Cheats.Mobility.skyStarCount[1] = 2;
		queuedCrimsonGameplay.Cheats.Mobility.danteAirTrickCount[1] = 2;
		activeCrimsonGameplay.Cheats.Mobility.airHikeCount[1] = 2;
		activeCrimsonGameplay.Cheats.Mobility.wallHikeCount[1] = 2;
		activeCrimsonGameplay.Cheats.Mobility.skyStarCount[1] = 2;
		activeCrimsonGameplay.Cheats.Mobility.danteAirTrickCount[1] = 2;
	} else {
		queuedCrimsonGameplay.Cheats.Mobility.airHikeCount[1] = 1;
		queuedCrimsonGameplay.Cheats.Mobility.wallHikeCount[1] = 1;
		queuedCrimsonGameplay.Cheats.Mobility.skyStarCount[1] = 1;
		queuedCrimsonGameplay.Cheats.Mobility.danteAirTrickCount[1] = 1;
		activeCrimsonGameplay.Cheats.Mobility.airHikeCount[1] = 1;
		activeCrimsonGameplay.Cheats.Mobility.wallHikeCount[1] = 1;
		activeCrimsonGameplay.Cheats.Mobility.skyStarCount[1] = 1;
		activeCrimsonGameplay.Cheats.Mobility.danteAirTrickCount[1] = 1;
	}
}


void StyleMeterDoppelganger(byte8* actorBaseAddr) {

    // This allows Doppelgangers to actually fill your style meter with their attacks (but not increase your ranks).
    auto pool_12119 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
    if (!pool_12119 || !pool_12119[3]) {
        return;
    }
    auto& actorData      = *reinterpret_cast<PlayerActorData*>(pool_12119[3]);
    auto& characterData  = GetCharacterData(actorData);
    auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr);

    if (actorData.doppelganger) {
        cloneActorData.styleData.rank = actorData.styleData.rank;

        if (actorData.styleData.meter > 50) {
            actorData.styleData.meter = glm::max(actorData.styleData.meter, cloneActorData.styleData.meter);
        }
    }

//     actorData.styleData.rank = 7;
//     actorData.styleData.meter = 699.0f;

//     if (actorData.royalguardBlockType == 2) {
//         PlayDevilTriggerReady(playerIndex);
//     }
}


void InCombatDetection() {
    auto inCombatDetector = *reinterpret_cast<int*>(appBaseAddr + 0xD23A80);
    auto inBossfightDetector = *reinterpret_cast<int*>(appBaseAddr + 0xD5BA88);

	if (inBossfightDetector > 10) {
		g_inBossfight = true;
	}
	else {
		g_inBossfight = false;
	}
    
    if (inCombatDetector == 1 || g_inBossfight) {
        g_inCombat = true;
    }
    else {
        g_inCombat = false;
    }

    g_bossQuantity = inBossfightDetector - 10;
}


constexpr float kB2FWindow = 15.0f / 60.0f; // 15 frames at 60
constexpr uint16 kB2FRadius = 100;

void BackToForwardInputs(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

    if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) {
        return;
    }

    // Standby characters share crimsonPlayer's b2F, they'd reset it every frame
    if (!IsActiveCharacterActor(actorBaseAddr)) {
        return;
    }

    auto playerIndex = actorData.newPlayerIndex;
    auto& b2F = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].b2F : crimsonPlayer[playerIndex].b2FClone;
    float dt = CrimsonClock::DeltaTime() * (g_FrameRateTimeMultiplier > 0 ? actorData.speed / g_FrameRateTimeMultiplier : 1.0f); // windows scale with this character's speed

    auto tiltDirection = GetTargetRelativeTiltDirection(actorData);
    bool fullTilt = GetActorLeftStickRadius(actorData) > kB2FRadius;

    if (!actorData.lockOn) {
        b2F = {};
        return;
    }
    if (b2F.activeTimer > 0) { // no new matching while live
        b2F.activeTimer -= dt;
        if (b2F.activeTimer <= 0) {
            b2F.activeTimer = 0;
        }
        return;
    }
    if (b2F.step == 2) {
        b2F.stepTimer -= dt;
        if (b2F.stepTimer <= 0) {
            b2F = {}; // took too long, needs neutral again
        }
    }

    if (b2F.step == 0) {
        if (tiltDirection == TILT_DIRECTION::NEUTRAL) {
            b2F.step = 1;
        }
    } else if (b2F.step == 1) {
        if (tiltDirection == TILT_DIRECTION::DOWN && fullTilt) {
            b2F.step = 2;
            b2F.stepTimer = kB2FWindow;
        }
    } else if (b2F.step == 2) {
        if (tiltDirection == TILT_DIRECTION::UP && fullTilt) {
            b2F = {};
            b2F.activeTimer = kB2FWindow;
        }
    }
}

bool IsBackToForward(PlayerActorData& actorData) {
    auto& b2F = (actorData.newEntityIndex == 0) ? crimsonPlayer[actorData.newPlayerIndex].b2F :
        crimsonPlayer[actorData.newPlayerIndex].b2FClone;
    return b2F.activeTimer > 0;
}

void ConsumeBackToForward(PlayerActorData& actorData) {
    auto& b2F = (actorData.newEntityIndex == 0) ? crimsonPlayer[actorData.newPlayerIndex].b2F :
        crimsonPlayer[actorData.newPlayerIndex].b2FClone;
    b2F = {};
}


// The sprint archive carries the sprint animation without the run's motion-sound events, so the
// engine never fires its footfalls. Mirror the run motion's step events (frames 10 and 36 of its
// 48-frame cycle) onto whichever sprint animation is playing.
void UpdateSprintFootsteps(PlayerActorData& actorData, Sprint& sprintData) {

    auto& motion         = actorData.newModelData[actorData.activeModelIndexMirror].Motion;
    const float duration = motion.duration[0];
    const float frame    = motion.timer[0];

    if (duration <= 0.0f) {
        sprintData.footstepFrame = 0.0f;
        return;
    }

    float previous           = sprintData.footstepFrame;
    sprintData.footstepFrame = frame;

    if (frame < previous) {
        previous = 0.0f; // cycle restarted, the last pass' steps are behind us
    }

    constexpr float runCycleFrames  = 48.0f;
    constexpr float runStepFrames[] = {10.0f, 36.0f};

    for (float runStepFrame : runStepFrames) {
        const float stepFrame = runStepFrame * (duration / runCycleFrames);
        if (previous < stepFrame && frame >= stepFrame) {
            CrimsonReversedCalls::PlayStepSound_sub_1403389B0(
                (uintptr_t)appBaseAddr + 0xD6DC90, 2, 1, (uintptr_t)&actorData.position);
            break;
        }
    }
}

void SprintAbility(byte8* actorBaseAddr) {

    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;
    auto& sprintData = crimsonPlayer[playerIndex].sprint;
    auto& playerData = GetPlayerData(actorData);
	if (!IsActiveCharacterActor(actorData))
        return;

    bool playerRunning = ((actorData.eventData[0].event == 3) && (actorData.motionData[0].index == 2 || actorData.motionData[0].index == 51 || actorData.motionData[0].index == 30));

    if ((actorData.newCharacterIndex == playerData.activeCharacterIndex) && (actorData.newEntityIndex == ENTITY::MAIN)) {

        // Storing the actor's set speed when not sprinting for us to calculate sprintSpeed.
        if (!sprintData.isSprinting) {
           
            sprintData.storedSpeedHuman = activeCrimsonGameplay.Cheats.Speed.human;

            if (actorData.character == CHARACTER::DANTE) {
                for (int i = 0; i < 6; i++) {
                    sprintData.storedSpeedDevilDante[i] = activeCrimsonGameplay.Cheats.Speed.dTDante[i];
                }
  
            } else if (actorData.character == CHARACTER::VERGIL) {
				for (int i = 0; i < 5; i++) {
					sprintData.storedSpeedDevilVergil[i] = activeCrimsonGameplay.Cheats.Speed.dTVergil[i];
				}
            }

            // Resets FX state
            sprintData.SFXPlayed = false;
            sprintData.VFXPlayed = false;
            sprintData.footstepFrame = 0.0f;
        }


        // This ties the ability only to the main actor.
        // 	if ((actorData.newPlayerIndex == 0) &&
        // 		(actorData.newCharacterIndex == playerData.activeCharacterIndex) &&
        // 		(actorData.newEntityIndex == ENTITY::MAIN)) {

        // Set time before sprint sets in
        if (playerRunning) {

            if (!sprintData.runTimer) {
                if (!g_inCombat) {
                    sprintData.timer = sprintData.duration / (actorData.speed / g_FrameRateTimeMultiplier); // Out of combat sprint is nearly instant
                }
                else {
					if (!actorData.devil) {
						sprintData.timer = sprintData.durationCombatHuman / (actorData.speed / g_FrameRateTimeMultiplier); // In combat it has more wind-up
					}
					else {
						sprintData.timer = sprintData.durationCombatDevil / (actorData.speed / g_FrameRateTimeMultiplier);
					}
                }

            }
            
            if (!sprintData.canSprint) {
                sprintData.runTimer = true;
            }


        } 
        else {
            sprintData.canSprint = false;
            sprintData.runTimer  = false;
        }

		auto gameSpeedValue = GetCurrentGameSpeed();

        if (sprintData.canSprint) {

            // Setting the sprint speed. Increasing by 30%.
            float sprintMultiplier = 1.3f;

            // Calculating sprint speed
            float sprintSpeed      = crimsonPlayer[playerIndex].sprint.storedSpeedHuman * sprintMultiplier;
            float sprintSpeedDevilDante[6] = {};
            float sprintSpeedDevilVergil[5] = {};
            if (actorData.character == CHARACTER::DANTE) {
                for (int i = 0; i < 6; i++) {
                    sprintSpeedDevilDante[i] = sprintData.storedSpeedDevilDante[i] * sprintMultiplier;
                }

            } else if (actorData.character == CHARACTER::VERGIL) {
				for (int i = 0; i < 5; i++) {
					sprintSpeedDevilVergil[i] = sprintData.storedSpeedDevilVergil[i] * sprintMultiplier;
				}
            }


            // Applying the new Speed
            if (!actorData.devil) {
                actorData.speed = sprintSpeed * gameSpeedValue;

            } else {
                switch (actorData.character) {
                case CHARACTER::DANTE: {
                    auto devilIndex = actorData.meleeWeaponIndex;
                    if (devilIndex > 4) {
                        devilIndex = 0;
                    }

                    if (actorData.sparda) {
                        devilIndex = DEVIL_SPEED::DANTE_SPARDA;
                    }

                    actorData.speed = sprintSpeedDevilDante[devilIndex] * gameSpeedValue;

                    break;
                }
                case CHARACTER::VERGIL: {
                    auto devilIndex = actorData.queuedMeleeWeaponIndex;
                    if (devilIndex > 2) {
                        devilIndex = 0;
                    }

                    if (actorData.neroAngelo) {
                        if (devilIndex > 1) {
                            devilIndex = 0;
                        }

                        devilIndex += 3;
                    }

                    actorData.speed = sprintSpeedDevilVergil[devilIndex] * gameSpeedValue;

                    break;
                }
                }
            }

            // FX
			if (!sprintData.SFXPlayed) {
				CrimsonSDL::PlaySprint(playerIndex);
				sprintData.SFXPlayed = true;
				if (actorData.character == CHARACTER::DANTE ||
					(actorData.character == CHARACTER::VERGIL && !actorData.neroAngelo)) {
					actorData.motionArchives[MOTION_GROUP_DANTE::BASE] = newBaseDanteAnims_pl000_00_0; // Change Sprint Animation
					PlayAnimation_1EFB90(actorData, 0, 20, 20.0f, 0, 0, -1); // Play the anim
				}
			}


            if (!sprintData.VFXPlayed) {
                uint8 vfxColor[4] = { 35, 35, 35, 255 };
                uint32 actualColor = CrimsonUtil::Uint8toAABBGGRR(vfxColor);
                CrimsonDetours::CreateEffectDetour(actorBaseAddr, sprintVFX.bank, sprintVFX.id, 1, true, actualColor, 0.3f);

                sprintData.VFXPlayed = true;
            }

            UpdateSprintFootsteps(actorData, sprintData);

            sprintData.isSprinting = true;
            sprintData.runTimer    = false;


		} else {
			// Restore the original Actor's speed when you can't sprint (either in or out of it).
			if (sprintData.isSprinting) {
				// restore the anim when not sprinting
				if (actorData.character == CHARACTER::DANTE) {
					actorData.motionArchives[MOTION_GROUP_DANTE::BASE] = File_staticFiles[pl000_00_0]; 
				} else if (actorData.character == CHARACTER::VERGIL) {
					actorData.motionArchives[MOTION_GROUP_VERGIL::BASE] = File_staticFiles[pl021_00_0];
				}
			}
			sprintData.isSprinting = false;
		}
    }
}

void StopSprintAbility(byte8* actorBaseAddr) {

	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto& sprintData = crimsonPlayer[playerIndex].sprint;
	auto& playerData = GetPlayerData(actorData);
	if (!IsActiveCharacterActor(actorData)) {
		return;
	}

	if ((actorData.newCharacterIndex != playerData.activeCharacterIndex) || (actorData.newEntityIndex != ENTITY::MAIN)) {
		return;
	}

	if (sprintData.isSprinting) {
		if (actorData.character == CHARACTER::DANTE) {
			actorData.motionArchives[MOTION_GROUP_DANTE::BASE] = File_staticFiles[pl000_00_0];
		} else if (actorData.character == CHARACTER::VERGIL) {
			actorData.motionArchives[MOTION_GROUP_VERGIL::BASE] = File_staticFiles[pl021_00_0];
		}
	}

	sprintData.canSprint = false;
	sprintData.runTimer = false;
	sprintData.isSprinting = false;
	sprintData.SFXPlayed = false;
	sprintData.VFXPlayed = false;
	sprintData.footstepFrame = 0.0f;
}

#include <chrono>

void DTInfusedRoyalguardController(byte8* actorBaseAddr) {
	// This makes normal block consume DT instead of health, when DT is above 0,
	// guard breaks occur only when DT is exhausted

	if (!actorBaseAddr) {
		return;
	}

    CrimsonDetours::ToggleDTInfusedRoyalguardDetours((activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::ROYALGUARD_MODDED_MOVES]));
    if (!(activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::ROYALGUARD_MODDED_MOVES])) {
        return;
    }

	using namespace std::chrono;

	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto& event = actorData.eventData[0].event;
	auto& motionDataIndex = actorData.motionData[0].index;
	auto& playerData = GetPlayerData(actorData);
	bool inNormalBlock = (actorData.royalBlock == 0 || actorData.royalBlock == 4);
	bool inUltimate = (actorData.royalBlock == 5);
	bool inGuardBreak = ((event == 20 && motionDataIndex == 3) && !inNormalBlock);
	bool ensureIsMainPlayer = ((actorData.newCharacterIndex == playerData.activeCharacterIndex) && (actorData.newEntityIndex == ENTITY::MAIN));
	auto& currentDT = actorData.magicPoints;
	auto& currentReleaseDamage = actorData.royalguardReleaseDamage;

	static bool guardPlayed[PLAYER_COUNT] = { false };
	static bool guardBroke[PLAYER_COUNT] = { false };
	static bool normalBlocked[PLAYER_COUNT] = { false };
	static bool toggledCheats[PLAYER_COUNT] = { false };
	static float storedDT[PLAYER_COUNT] = {};
	static float storedReleaseDamage[PLAYER_COUNT] = {};
	static time_point<high_resolution_clock> blockResetTimes[PLAYER_COUNT];

	// This makes it so Guard Breaks have a different anim and vfx - unused since GuardBreaks are now converted to 
    // Normal Blocks through the detours.
	if (actorData.royalBlock != 3 && !inNormalBlock && actorData.royalBlock != 6 && event == 20) {
		actorData.royalBlock = 1;
	}

	if (ensureIsMainPlayer && currentDT > 0) {
		if (inNormalBlock) {
			if (!normalBlocked[playerIndex]) {
				storedDT[playerIndex] = std::max(storedDT[playerIndex] - 2000, 0.0f);
				storedReleaseDamage[playerIndex] = std::min(storedReleaseDamage[playerIndex] + 100, 9000.0f);
				currentReleaseDamage = storedReleaseDamage[playerIndex];
				if (!activeCrimsonGameplay.Cheats.Training.infiniteDT) {
					currentDT = storedDT[playerIndex];
				}
                normalBlocked[playerIndex] = true;

                // VFX
				uint8 vfxColor[4] = { 48, 0, 10, 255 };
				uint32 actualColor = CrimsonUtil::Uint8toAABBGGRR(vfxColor);
				CrimsonDetours::CreateEffectDetour(actorBaseAddr, 3, 61, 15, true, actualColor, 1.3f);

                // SFX
                CrimsonSDL::PlayNormalBlock(playerIndex);
				blockResetTimes[playerIndex] = high_resolution_clock::now() + milliseconds(30); // Set reset time for normal block
			}
		}
		else {
			storedReleaseDamage[playerIndex] = currentReleaseDamage;
			storedDT[playerIndex] = currentDT;
			normalBlocked[playerIndex] = false;
		}


		// UNLIKELY TO FIRE
// 		if (actorData.royalBlock == 1) {
// 			if (!guardBroke[playerIndex]) {
// 				storedDT[playerIndex] = std::max(storedDT[playerIndex] - 1000, 0.0f);
// 				storedReleaseDamage[playerIndex] = std::min(storedReleaseDamage[playerIndex] + 700, 9000.0f);
// 				currentReleaseDamage = storedReleaseDamage[playerIndex];
// 				if (!activeCrimsonGameplay.Cheats.Training.infiniteDT) {
// 					currentDT = storedDT[playerIndex];
// 				}
// 				guardBroke[playerIndex] = true;
// 				uint8 vfxColor[4] = { 48, 0, 10, 255 };
//                 uint32 actualColor = CrimsonUtil::Uint8toAABBGGRR(vfxColor);
// 				CrimsonDetours::CreateEffectDetour(actorBaseAddr, 3, 61, 15, true, actualColor, 1.3f);
// 				blockResetTimes[playerIndex] = high_resolution_clock::now() + milliseconds(30); // Set reset time for guard break
// 			}
// 		}
// 		else {
// 			storedReleaseDamage[playerIndex] = currentReleaseDamage;
// 			storedDT[playerIndex] = currentDT;
// 			guardBroke[playerIndex] = false;
// 		}

		// Reset royalBlock to 6 if the timer has passed for both normal blocks and guard breaks
		if ((inNormalBlock || actorData.royalBlock == 1) && high_resolution_clock::now() >= blockResetTimes[playerIndex]) {
			actorData.royalBlock = 6; // Reset to neutral guard
		}
	}
}


void CalculateRotationTowardsEnemy(byte8* actorBaseAddr) {
	if (!actorBaseAddr || (uintptr_t)actorBaseAddr >= 0xFFFFFFFFFF) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
    if(actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;
	uint8 playerIndex = (activeConfig.Actor.enable) ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = (activeConfig.Actor.enable) ? actorData.newEntityIndex : (actorData.isClone ? 1 : 0);
	auto& rotationTowardsEnemy = (entityIndex == 0) ? crimsonPlayer[playerIndex].rotationTowardsEnemy : crimsonPlayer[playerIndex].rotationCloneTowardsEnemy;

	uint16 currentRotation = actorData.rotation;
	uint16 rotationUncalculated = actorData.lockOnData.rotationTowardsTarget;
	uint16 rotationOffset = actorData.rotationOffset;
	double rotationOffsetInverted = static_cast<double>(rotationOffset) * -1.0;
	double rotationPreppedForCalc = 0.0;
	uint16 finalRotationTowardsEnemy = 0;

	// Calculating rotation difference
	double rotationDifference = static_cast<double>(rotationUncalculated) - static_cast<double>(currentRotation);
	double rotationDifferenceInverted = rotationDifference * -1.0;

	// Correcting the logic
	if (rotationDifference <= 0) {
		rotationPreppedForCalc = (rotationDifferenceInverted <= rotationOffset) ? rotationDifferenceInverted : rotationOffsetInverted;
	}
	else {
		rotationPreppedForCalc = (rotationDifference <= rotationOffset) ? rotationDifference : static_cast<double>(rotationOffset);
	}

	// Start calculations
	rotationPreppedForCalc *= 360.0;
	rotationPreppedForCalc *= 0.00001525878906; // normalize to range 0.0 - 0.1
	rotationPreppedForCalc *= static_cast<double>(actorData.speed);
	rotationPreppedForCalc *= 65536.0;
	rotationPreppedForCalc /= 360.0;
	rotationPreppedForCalc += 0.5;

	finalRotationTowardsEnemy = static_cast<uint16>(rotationUncalculated);
	rotationTowardsEnemy = finalRotationTowardsEnemy;
}

bool IsEnemyActor(uintptr_t owner) {
	if (!owner) {
		return false;
	}
	auto pool_2128 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_2128 || !pool_2128[8]) {
		return false;
	}
	auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool_2128[8]);

	for (auto enemy : enemyVectorData.metadata) {
		if (reinterpret_cast<uintptr_t>(enemy.baseAddr) == owner) {
			return true;
		}
	}
	return false;
}

void GetLockedOnEnemyHitPoints(byte8* actorBaseAddr, byte8* targetActorBase) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;
	uint8 playerIndex = activeConfig.Actor.enable ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = activeConfig.Actor.enable ? actorData.newEntityIndex : 0;
	auto& lockedOnEnemyHP = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyHP : crimsonPlayer[playerIndex].lockedOnEnemyHPClone;
	auto& lockedOnEnemyMaxHP = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyMaxHP : crimsonPlayer[playerIndex].lockedOnEnemyMaxHPClone;

	if (targetActorBase) {
		uintptr_t owner = reinterpret_cast<uintptr_t>(targetActorBase);
		if (!IsEnemyActor(owner)) {
			float hp = 0.0f;
			float maxHp = 0.0f;
			if (!CrimsonReversedCalls::LockOnTarget_GetHitPoints(owner, hp, maxHp) || hp < 0.0f || maxHp <= 0.0f) {
				hp = 1.0f;
				maxHp = 1.0f;
			}
			lockedOnEnemyHP = hp;
			lockedOnEnemyMaxHP = maxHp;
			return;
		}
		auto& enemyActorData = *reinterpret_cast<EnemyActorData*>(targetActorBase);
		auto& enemyId = enemyActorData.enemy;
		bool isHell = (enemyId >= ENEMY::PRIDE_1 && enemyId <= ENEMY::HELL_VANGUARD);
		bool isChess = (enemyId >= ENEMY::DAMNED_CHESSMEN_PAWN && enemyId <= ENEMY::DAMNED_CHESSMEN_KING);
		bool isAgniAndRudra = (enemyId >= ENEMY::AGNI_RUDRA_ALL && enemyId <= ENEMY::AGNI_RUDRA_BLUE);

        if (isHell) {
            lockedOnEnemyHP = enemyActorData.hitPointsHells;
            lockedOnEnemyMaxHP = enemyActorData.maxHitPointsHells;
        } else if (enemyId == ENEMY::ARACHNE) {
            lockedOnEnemyHP = enemyActorData.hitPointsArachne;
            lockedOnEnemyMaxHP = enemyActorData.maxHitPointsArachne;
		} else if (enemyId == ENEMY::THE_FALLEN) {
			lockedOnEnemyHP = enemyActorData.hitPointsTheFallen;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsTheFallen;
		} else if (enemyId == ENEMY::DULLAHAN) {
			lockedOnEnemyHP = enemyActorData.hitPointsDullahan;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsDullahan;
        } else if (enemyId == ENEMY::ENIGMA) {
            lockedOnEnemyHP = enemyActorData.hitPointsEnigma;
            lockedOnEnemyMaxHP = enemyActorData.maxHitPointsEnigma;
		} else if (enemyId == ENEMY::BLOOD_GOYLE) {
			lockedOnEnemyHP = enemyActorData.hitPointsBloodgoyle;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsBloodgoyle;
		} else if (enemyId == ENEMY::SOUL_EATER) {
			lockedOnEnemyHP = enemyActorData.hitPointsSoulEater;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsSoulEater;
		} else if (isChess) {
			lockedOnEnemyHP = enemyActorData.hitPointsChess;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsChess;
        } else if (enemyId == ENEMY::GIGAPEDE) {
            if (enemyActorData.gigapedePartAddr == 0) {
                lockedOnEnemyHP = enemyActorData.hitPointsGigapede;
                lockedOnEnemyMaxHP = enemyActorData.maxHitPointsGigapede;
            } else {
                auto& currentHitPointsGigapede = *reinterpret_cast<float*>(enemyActorData.gigapedePartAddr + 0x9BC0);
                auto& maxHitPointsGigapede = *reinterpret_cast<float*>(enemyActorData.gigapedePartAddr + 0x95E4);
                lockedOnEnemyHP = currentHitPointsGigapede;
                lockedOnEnemyMaxHP = maxHitPointsGigapede;
            }
		} else if (enemyId == ENEMY::CERBERUS) {
			auto& maxHitPointsCerberusRed = *reinterpret_cast<float*>(appBaseAddr + 0x5728F4); // 1650
			auto& maxHitPointsCerberusPart1 = *reinterpret_cast<float*>(appBaseAddr + 0x5728F0); // 2400
			auto& maxHitPointsCerberusGreen = *reinterpret_cast<float*>(appBaseAddr + 0x5728F8); // 1600
			auto& maxHitPointsCerberusBlue = *reinterpret_cast<float*>(appBaseAddr + 0x5728FC); // 1550
			float totalMaxHP = maxHitPointsCerberusRed + maxHitPointsCerberusPart1 + maxHitPointsCerberusRed + maxHitPointsCerberusRed; // 7200
			lockedOnEnemyHP = enemyActorData.hitPointsCerberusTotal;
			lockedOnEnemyMaxHP = totalMaxHP;
            
		} else if (isAgniAndRudra) {
			lockedOnEnemyHP = enemyActorData.hitPointsAgniRudra;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsAgniRudra;
		} else if (enemyId == ENEMY::NEVAN) {
			lockedOnEnemyHP = enemyActorData.hitPointsNevan;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsNevan;
          
        } else if (enemyId == ENEMY::GERYON) {
            // aiming at carriage
            if (enemyActorData.hitPointsGeryonCarriage != 0) {
				lockedOnEnemyHP = enemyActorData.hitPointsGeryonCarriage;
				lockedOnEnemyMaxHP = enemyActorData.maxHitPointsGeryonCarriage;
            } else {
				lockedOnEnemyHP = enemyActorData.hitPointsGeryon;
				lockedOnEnemyMaxHP = enemyActorData.maxHitPointsGeryon;
            }
        } else if (enemyId == ENEMY::BEOWULF) {
			lockedOnEnemyHP = enemyActorData.hitPointsBeowulf;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsBeowulf;
		} else if (enemyId == ENEMY::DOPPELGANGER) {
			lockedOnEnemyHP = enemyActorData.hitPointsDoppelganger;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsDoppelganger;
        } else if (enemyId == ENEMY::ARKHAM) {
			lockedOnEnemyHP = enemyActorData.hitPointsArkham;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsArkham;
		} else if (enemyId == ENEMY::ARKHAM_LEECHES) {
			lockedOnEnemyHP = enemyActorData.hitPointsArkhamLeech;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsArkhamLeech;
		} else if (enemyId == ENEMY::LADY) {
			lockedOnEnemyHP = enemyActorData.hitPointsLady;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsLady;
		} else if (enemyId == ENEMY::VERGIL) {
			lockedOnEnemyHP = enemyActorData.hitPointsVergil;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsVergil;
		} else if (enemyId == ENEMY::JESTER) {
			lockedOnEnemyHP = enemyActorData.hitPointsJester;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsJester;
		} else if (enemyId == ENEMY::LEVIATHAN_HEART) {
			lockedOnEnemyHP = enemyActorData.hitPointsLeviathan;
			lockedOnEnemyMaxHP = enemyActorData.maxHitPointsLeviathan;

        } else {
			float hp = 0.0f;
			float maxHp = 0.0f;
			if (CrimsonReversedCalls::LockOnTarget_GetHitPoints(owner, hp, maxHp) && hp >= 0.0f && maxHp > 0.0f) {
				lockedOnEnemyHP = hp;
				lockedOnEnemyMaxHP = maxHp;
			} else {
				lockedOnEnemyHP = 1000.0f;
				lockedOnEnemyMaxHP = 1000.0f;
			}
        }
	} else {
        lockedOnEnemyHP = 0;
        lockedOnEnemyMaxHP = 0;
	}
}

void GetLockedOnEnemyStunDisplacement(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;
	uint8 playerIndex = activeConfig.Actor.enable ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = activeConfig.Actor.enable ? actorData.newEntityIndex : 0;
    if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;
	auto& lockedOnEnemyStun = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyStun : crimsonPlayer[playerIndex].lockedOnEnemyStunClone;
	auto& lockedOnEnemyDisplacement = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyDisplacement : crimsonPlayer[playerIndex].lockedOnEnemyDisplacementClone;
	auto& lockedOnEnemyMaxStun = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyMaxStun : crimsonPlayer[playerIndex].lockedOnEnemyMaxStunClone;
	auto& lockedOnEnemyMaxDisplacement = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyMaxDisplacement : crimsonPlayer[playerIndex].lockedOnEnemyMaxDisplacementClone;

	// Set base values assuming no valid enemy is locked on
	lockedOnEnemyStun = lockedOnEnemyMaxStun;
	lockedOnEnemyDisplacement = lockedOnEnemyMaxDisplacement;

	if (actorData.lockOnData.targetBaseAddr60 == 0) {
		return;
	}

	// Adjust pointer back to get correct enemy base
	uintptr_t targetAddr = static_cast<uintptr_t>((uintptr_t)actorData.lockOnData.targetBaseAddr60 - 0x60);
	if (targetAddr == 0 || targetAddr == 0xFFFFFFFFFFFFFFA0 || targetAddr < 0x10000) {
		return;
	}
	if (!IsEnemyActor(targetAddr)) {
		return;
	}

	auto* enemyActorData = reinterpret_cast<EnemyActorData*>(targetAddr);
	if (!enemyActorData) {
		return;
	}
	auto& enemyId = enemyActorData->enemy;
	bool isHell = (enemyId >= ENEMY::PRIDE_1 && enemyId <= ENEMY::HELL_VANGUARD);
	bool isArachne = (enemyId == ENEMY::ARACHNE);
	bool isEnigma = (enemyId == ENEMY::ENIGMA);
	bool isFallen = (enemyId == ENEMY::THE_FALLEN);
	bool isBloodgoyle = (enemyId == ENEMY::BLOOD_GOYLE);
	bool isSoulEater = (enemyId == ENEMY::SOUL_EATER);
	bool isJester = (enemyId == ENEMY::JESTER);
	bool isBeowulf = (enemyId == ENEMY::BEOWULF);
	
	// Shield the triple pointer fetch with SEH to prevent crashes from invalid enemy types
	void* stunDisplacementPtr = nullptr;
	void* maxStunDisplacementPtr = nullptr;

	// A released target leaves stale but non-null values behind (a leftover 0x5B1 in CDamageAddr is
	// the known one), and the reads below are already inside __try, so a range/alignment test is all
	// the guarding this needs; a VirtualQuery per read cost ~10% of the frame.
	__try {
		uintptr_t CDamageAddr = reinterpret_cast<uintptr_t>(enemyActorData->CDamageAddr);
		if (CDamageAddr < 0x10000 || (CDamageAddr & 0x7) != 0) __leave;
		CDamage& cDamage = *reinterpret_cast<CDamage*>(CDamageAddr);

		uintptr_t cDamageCalcAddr = reinterpret_cast<uintptr_t>(cDamage.CDamageCalcAddr);
		if (cDamageCalcAddr < 0x10000 || (cDamageCalcAddr & 0x7) != 0) __leave;
		CDamageCalc& cDamageCalc = *reinterpret_cast<CDamageCalc*>(cDamageCalcAddr);

		// Fetch current stun/displacement pointer
		void* rawPtr = cDamageCalc.stunDisplacementData;
		uintptr_t ptrValue = reinterpret_cast<uintptr_t>(rawPtr);
		if (rawPtr &&
			ptrValue != 0xFFFFFFFFFFFFFFFF &&
			ptrValue != 0xFFFFFFFFFFFFFFEF &&
			ptrValue > 0x10000) {
			stunDisplacementPtr = rawPtr;
		}

		// Fetch max stun/displacement pointer (CDamageCalc + 0x08)
		void* rawMaxPtr = cDamageCalc.maxStunDisplacementData;
		uintptr_t maxPtrValue = reinterpret_cast<uintptr_t>(rawMaxPtr);
		if (rawMaxPtr &&
			maxPtrValue != 0xFFFFFFFFFFFFFFFF &&
			maxPtrValue != 0xFFFFFFFFFFFFFFEF &&
			maxPtrValue > 0x10000) {
			maxStunDisplacementPtr = rawMaxPtr;
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		stunDisplacementPtr = nullptr;
		maxStunDisplacementPtr = nullptr;
	}
	
	// Buggy enemies: use hardcoded max values instead of memory-based approach
	if (isArachne) {
		lockedOnEnemyMaxStun = 400.0f;
		lockedOnEnemyMaxDisplacement = 1000.0f;
	}
	else if (isFallen) {
		lockedOnEnemyMaxStun = 800.0f;
		lockedOnEnemyMaxDisplacement = 200.0f;
	}
	else if (isJester) {
		lockedOnEnemyMaxStun = 30.0f;
		lockedOnEnemyMaxDisplacement = 1000.0f;
	}
	else if (isBeowulf) {
		lockedOnEnemyMaxStun = 60.0f;
		lockedOnEnemyMaxDisplacement = 150.0f;
	}
	else if (enemyId == ENEMY::HELL_VANGUARD) {
		lockedOnEnemyMaxStun = 300.0f;
		lockedOnEnemyMaxDisplacement = 1000.0f;
	}
	else if (enemyId >= ENEMY::GLUTTONY_1 && enemyId <= ENEMY::GLUTTONY_4) {
		lockedOnEnemyMaxStun = 20.0f;
		lockedOnEnemyMaxDisplacement = 60.0f;
	}
	// For all other enemies, read max values from game memory
	else if (maxStunDisplacementPtr) {
		__try {
			auto* safeMaxPtr = static_cast<StunDisplacementMaxData*>(maxStunDisplacementPtr);
			lockedOnEnemyMaxStun = safeMaxPtr->maxStun;
			lockedOnEnemyMaxDisplacement = safeMaxPtr->maxDisplacement;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			// Fallback: keep whatever values were set at the top of the function
		}
	}
	else {
		lockedOnEnemyMaxStun = 1.0f;
		lockedOnEnemyMaxDisplacement = 1.0f;
	}

	// Read actual stun/displacement values if we have a valid pointer
	if (stunDisplacementPtr) {
		__try {
			auto* safePtr = static_cast<StunDisplacementData*>(stunDisplacementPtr);
			lockedOnEnemyStun = safePtr->stun;
			lockedOnEnemyDisplacement = safePtr->displacement;
		}
		__except (EXCEPTION_EXECUTE_HANDLER) {
			// Fallback to max values already set at the top of the function
		}
	}
}

void CalculateLockedOnEnemyLastStunDisplacementValue(byte8* actorBaseAddr) {
	if (!actorBaseAddr) return;

	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	uint8 playerIndex = activeConfig.Actor.enable ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = activeConfig.Actor.enable ? actorData.newEntityIndex : 0;

    if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;

	auto& lockedOnEnemyStun = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyStun : crimsonPlayer[playerIndex].lockedOnEnemyStunClone;
	auto& lockedOnEnemyDisplacement = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyDisplacement : crimsonPlayer[playerIndex].lockedOnEnemyDisplacementClone;
	auto& lockedOnEnemyMinusStun = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyMinusStun : crimsonPlayer[playerIndex].lockedOnEnemyMinusStunClone;
	auto& lockedOnEnemyMinusDisplacement = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyMinusDisplacement : crimsonPlayer[playerIndex].lockedOnEnemyMinusDisplacementClone;

	static float lastStun[4][2] = {};
	static float lastDisplacement[4][2] = {};
	static bool firstFrame[4][2] = { true };
	static std::chrono::steady_clock::time_point lastCheck[4][2] = {};

	auto now = std::chrono::steady_clock::now();
	if (now - lastCheck[playerIndex][entityIndex] < std::chrono::milliseconds(200)) {
		return;
	}
	lastCheck[playerIndex][entityIndex] = now;

	float currentStun = lockedOnEnemyStun;
	float currentDisplacement = lockedOnEnemyDisplacement;

	float stunDiff = lastStun[playerIndex][entityIndex] - currentStun;
	float displacementDiff = lastDisplacement[playerIndex][entityIndex] - currentDisplacement;

	if (stunDiff > 0.0f) {
		lockedOnEnemyMinusStun = stunDiff;
	}
	if (displacementDiff > 0.0f) {
		lockedOnEnemyMinusDisplacement = displacementDiff;
	}

	lastStun[playerIndex][entityIndex] = currentStun;
	lastDisplacement[playerIndex][entityIndex] = currentDisplacement;
}

void GetLockedOnEnemyShield(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	uint8 playerIndex = activeConfig.Actor.enable ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = activeConfig.Actor.enable ? actorData.newEntityIndex : 0;
	auto& lockedOnEnemyShield = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyShield : crimsonPlayer[playerIndex].lockedOnEnemyShieldClone;
	auto& lockedOnEnemyMaxShield = (entityIndex == 0) ? crimsonPlayer[playerIndex].lockedOnEnemyMaxShield : crimsonPlayer[playerIndex].lockedOnEnemyMaxShieldClone;

    if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;

	if (actorData.lockOnData.targetBaseAddr60 != 0) {
		uintptr_t owner = reinterpret_cast<uintptr_t>(actorData.lockOnData.targetBaseAddr60) - 0x60;
		if (!IsEnemyActor(owner)) {
			lockedOnEnemyShield = 0;
			lockedOnEnemyMaxShield = 0;
			return;
		}
		auto& enemyActorData = *reinterpret_cast<EnemyActorData*>(actorData.lockOnData.targetBaseAddr60 - 0x60); // -0x60 very important don't forget
		auto& enemyId = enemyActorData.enemy;

        if (enemyId == ENEMY::CERBERUS) {
			
			auto& maxHitPointsCerberusPart1 = *reinterpret_cast<float*>(appBaseAddr + 0x5728F0);
			lockedOnEnemyShield = enemyActorData.hitPointsCerberusPart1;
			lockedOnEnemyMaxShield = maxHitPointsCerberusPart1;
			
		} else if (enemyId == ENEMY::NEVAN) {
			auto& shieldedNevanData = *reinterpret_cast<ShieldedNevanData*>(enemyActorData.shieldedNevanAddr);
			if (!enemyActorData.shieldedNevanAddr) {
				lockedOnEnemyShield = 0;
				lockedOnEnemyMaxShield = 0;
			} else {
				lockedOnEnemyShield = shieldedNevanData.currentShield;
				lockedOnEnemyMaxShield = 350.0f;
			}

		} else {
            lockedOnEnemyShield = 0;
			lockedOnEnemyMaxShield = 0;
		}
	} else {
		lockedOnEnemyShield = 0;
		lockedOnEnemyMaxShield = 0;
	}
}

void DetectCloseToEnemy(byte8* actorBaseAddr) {
	if (!actorBaseAddr || (uintptr_t)actorBaseAddr >= 0xFFFFFFFFFF) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsActiveCharacterActor(actorData)) return;
	if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto& closeToEnemy = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].isCloseToEnemy : crimsonPlayer[playerIndex].isCloseToEnemyClone;
	auto pool_2128 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_2128 || !pool_2128[8]) {
		closeToEnemy = false;
		return;
	}
	auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool_2128[8]);

	bool foundCloseEnemy = false;

	// Loop through enemy data
	for (auto enemy : enemyVectorData.metadata) {
		if (!enemy.baseAddr) continue;
		auto& enemyData = *reinterpret_cast<EnemyActorData*>(enemy.baseAddr);
		if (!enemyData.baseAddr) continue;

		glm::vec3 playerPos(actorData.position.x, actorData.position.y, actorData.position.z);
		glm::vec3 enemyPos(enemyData.position.x, enemyData.position.y, enemyData.position.z);

		float distanceToPlayer = glm::distance(playerPos, enemyPos);

		if (distanceToPlayer <= 150.0f) {
			foundCloseEnemy = true;
			break;
		}
	}

	closeToEnemy = foundCloseEnemy;
}

#pragma endregion

#pragma region DanteAirTaunt

static constexpr float ECSTASY_CANCEL_TIME = 0.3f;

// Input the lock swallowed during the first 0.3s. Pending is the press waiting to be replayed,
// replayHeld is what got replayed into held and still owes its release. One slot per player and entity.
struct EcstasyCancelInput {
	const PlayerActorData* owner = nullptr;
	byte16 pending = 0;
	byte16 replayHeld = 0;
	static EcstasyCancelInput slots[PLAYER_COUNT][ENTITY_COUNT];
};
EcstasyCancelInput EcstasyCancelInput::slots[PLAYER_COUNT][ENTITY_COUNT]{};

static byte16 GetEcstasyCancelButtons() {
	return GetBinding(BINDING::MELEE_ATTACK) | GetBinding(BINDING::JUMP) |
		GetBinding(BINDING::STYLE_ACTION) | GetBinding(BINDING::SHOOT);
}

// Only the actors WeaponSwitchController runs for, so the lock, the replay and the policy override agree.
static bool UsesEcstasyCancelWindow(PlayerActorData& actorData) {
	if (!activeConfig.Actor.enable || InCutscene()) return false;
	if (actorData.character != CHARACTER::DANTE) return false;
	// The list is empty before the first player actor is introduced and again on teardown.
	if (g_playerActorBaseAddrs.count < 2) return false;
	auto actorBaseAddr = reinterpret_cast<byte8*>(&actorData);
	if (actorBaseAddr == g_playerActorBaseAddrs[0] || actorBaseAddr == g_playerActorBaseAddrs[1]) return false;
	// Mission 18 bypasses the switch lock there too.
	return actorData.mode == ACTOR_MODE::MISSION_18 || !actorData.weaponSwitchLocked;
}

static bool IsEcstasyAttackSwing(PlayerActorData& actorData) {
	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) return false;
	if (actorData.action != ACTION_DANTE::CERBERUS_SWING) return false;
	if (actorData.eventData[0].event != ACTOR_EVENT::ATTACK) return false;
	return (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].inAirTauntRose
		: crimsonPlayer[playerIndex].inAirTauntRoseClone;
}

// Ecstasy is locked in for its opening frames so it can't be cancelled into another move.
bool IsEcstasyLocked(PlayerActorData& actorData) {
	if (actorData.character != CHARACTER::DANTE) return false;
	static constexpr float ECSTASY_LOCK_TIME = 0.2f;

	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) return false;
	auto& inAirTauntRose = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].inAirTauntRose
		: crimsonPlayer[playerIndex].inAirTauntRoseClone;
	auto& actionTimer = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer
		: crimsonPlayer[playerIndex].actionTimerClone;
	// The buffered Ecstasy keeps its input locked for the whole 0.3s window, mod checks included.
	bool bufferedSwing = UsesEcstasyCancelWindow(actorData) && actorData.action == ACTION_DANTE::CERBERUS_SWING &&
		actorData.eventData[0].event == ACTOR_EVENT::ATTACK;
	return inAirTauntRose && actionTimer < (bufferedSwing ? ECSTASY_CANCEL_TIME : ECSTASY_LOCK_TIME);
}

// inAirTauntRose clears before the swing animation ends, so this holds on until the Cerberus swing motion stops.
bool IsInEcstasySwing(PlayerActorData& actorData) {
	static bool active[PLAYER_COUNT][ENTITY_COUNT] = {};

	if (actorData.character != CHARACTER::DANTE) return false;
	uint8 playerIndex = activeConfig.Actor.enable ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = activeConfig.Actor.enable ? actorData.newEntityIndex : (actorData.isClone ? 1 : 0);
	if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) return false;

	auto& inAirTauntRose = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].inAirTauntRose
		: crimsonPlayer[playerIndex].inAirTauntRoseClone;
	auto& motionData = actorData.motionData[UPPER_BODY];
	if (inAirTauntRose) {
		active[playerIndex][entityIndex] = true;
	} else if (actorData.action != ACTION_DANTE::CERBERUS_SWING || motionData.index == 0 ||
		motionData.group != MOTION_GROUP_DANTE::CERBERUS) {
		active[playerIndex][entityIndex] = false;
	}
	return active[playerIndex][entityIndex];
}

// Ecstasy plays on the Cerberus swing, so the game would show the nunchaku instead of the equipped melee weapon.
// Devil Trigger already decides the shown weapon from the devil form.
bool IsEcstasyWeaponModelActive(PlayerActorData& actorData) {
	return IsInEcstasySwing(actorData) && !actorData.devil;
}

namespace {

constexpr float kEcstasyRoseSpeedScaleMin  = 0.05f;
constexpr float kEcstasyRoseSpeedScaleMax  = 5.0f;
constexpr float kEcstasyYInertiaCapMin     = 0.0f;
constexpr float kEcstasyYInertiaCapMax     = 20.0f;
constexpr float kEcstasyYInertiaDecayMin   = -10.0f;
constexpr float kEcstasyYInertiaDecayMax   = 0.0f;
constexpr float kEcstasyXInertiaCapMin     = 0.0f;
constexpr float kEcstasyXInertiaCapMax     = 50.0f;
constexpr float kEcstasyXInertiaDivisorMin = 0.01f;
constexpr float kEcstasyXInertiaDivisorMax = 10.0f;
constexpr float kEcstasyXInertiaDecayMin   = -1.0f;
constexpr float kEcstasyXInertiaDecayMax   = 1.0f;
constexpr float kEcstasyFloatMultiplierMin = -10.0f;
constexpr float kEcstasyFloatMultiplierMax = 10.0f;
constexpr float kEcstasyFrameMin           = 0.0f;
constexpr float kEcstasyFrameMax           = 120.0f;
constexpr float kEcstasyFallMultiplierMin  = -10.0f;
constexpr float kEcstasyFallMultiplierMax  = 0.0f;

struct EcstasyTuning {
	float roseSpeedScale        = 1.3f;
	float yInertiaCap           = 3.0f;
	float yInertiaDecay         = -1.5f;
	float xInertiaCap           = 10.0f;
	float xInertiaDivisor       = 1.15f;
	float xInertiaDecay         = -0.05f;
	float floatMultiplierStart  = -0.405f;
	float floatMultiplierEnd    = -0.865f;
	float floatRampStartFrame   = 11.0f;
	float floatRampEndFrame     = 30.0f;
	bool  useCustomFallTiming   = false;
	float fallStartFrame        = 19.5f;
	float fallMultiplier        = -1.5f;
};

struct EcstasyPhaseState {
	uintptr_t owner      = 0;
	bool      confirmed  = false;
	bool      markerSeen = false;
};

EcstasyTuning g_ecstasyTuning{};
EcstasyPhaseState s_ecstasyPhaseStates[PLAYER_COUNT][ENTITY_COUNT]{};

static float ClampFinite(float value, float minValue, float maxValue, float fallback) {
	if (!std::isfinite(value)) {
		value = fallback;
	}
	return (std::clamp)(value, minValue, maxValue);
}

static void ClampTuning(EcstasyTuning& tuning) {
	constexpr EcstasyTuning defaults{};
	tuning.roseSpeedScale = ClampFinite(tuning.roseSpeedScale, kEcstasyRoseSpeedScaleMin, kEcstasyRoseSpeedScaleMax, defaults.roseSpeedScale);
	tuning.yInertiaCap = ClampFinite(tuning.yInertiaCap, kEcstasyYInertiaCapMin, kEcstasyYInertiaCapMax, defaults.yInertiaCap);
	tuning.yInertiaDecay = ClampFinite(tuning.yInertiaDecay, kEcstasyYInertiaDecayMin, kEcstasyYInertiaDecayMax, defaults.yInertiaDecay);
	tuning.xInertiaCap = ClampFinite(tuning.xInertiaCap, kEcstasyXInertiaCapMin, kEcstasyXInertiaCapMax, defaults.xInertiaCap);
	tuning.xInertiaDivisor = ClampFinite(tuning.xInertiaDivisor, kEcstasyXInertiaDivisorMin, kEcstasyXInertiaDivisorMax, defaults.xInertiaDivisor);
	tuning.xInertiaDecay = ClampFinite(tuning.xInertiaDecay, kEcstasyXInertiaDecayMin, kEcstasyXInertiaDecayMax, defaults.xInertiaDecay);
	tuning.floatMultiplierStart = ClampFinite(tuning.floatMultiplierStart, kEcstasyFloatMultiplierMin, kEcstasyFloatMultiplierMax, defaults.floatMultiplierStart);
	tuning.floatMultiplierEnd = ClampFinite(tuning.floatMultiplierEnd, kEcstasyFloatMultiplierMin, kEcstasyFloatMultiplierMax, defaults.floatMultiplierEnd);
	tuning.floatRampStartFrame = ClampFinite(tuning.floatRampStartFrame, kEcstasyFrameMin, kEcstasyFrameMax, defaults.floatRampStartFrame);
	tuning.floatRampEndFrame = ClampFinite(tuning.floatRampEndFrame, kEcstasyFrameMin, kEcstasyFrameMax, defaults.floatRampEndFrame);
	tuning.fallStartFrame = ClampFinite(tuning.fallStartFrame, kEcstasyFrameMin, kEcstasyFrameMax, defaults.fallStartFrame);
	tuning.fallMultiplier = ClampFinite(tuning.fallMultiplier, kEcstasyFallMultiplierMin, kEcstasyFallMultiplierMax, defaults.fallMultiplier);
	if (tuning.floatRampEndFrame < tuning.floatRampStartFrame) {
		tuning.floatRampEndFrame = tuning.floatRampStartFrame;
	}
}

static const EcstasyTuning& GetEcstasyTuning(const PlayerActorData& actorData) {
	if (actorData.character == CHARACTER::DANTE) {
		ClampTuning(g_ecstasyTuning);
		return g_ecstasyTuning;
	}
	static const EcstasyTuning defaults = [] {
		EcstasyTuning tuning{};
		// Non-Dante runs the shared startup call, keep its legacy multiplier.
		tuning.floatMultiplierStart = -0.865f;
		ClampTuning(tuning);
		return tuning;
	}();
	return defaults;
}

static EcstasyPhaseState* GetEcstasyPhaseState(PlayerActorData& actorData) {
	uint8 playerIndex = activeConfig.Actor.enable ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = activeConfig.Actor.enable ? actorData.newEntityIndex : (actorData.isClone ? 1 : 0);
	if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) {
		return nullptr;
	}
	return &s_ecstasyPhaseStates[playerIndex][entityIndex];
}

static bool IsValidEcstasyActorAddr(uintptr_t actorBaseAddr) {
	return actorBaseAddr != 0 && actorBaseAddr < 0xFFFFFFFFFF;
}

// Resets per-move phase on every startup; only Dante's confirmed swing owns it.
static void BeginEcstasyMove(PlayerActorData& actorData, uintptr_t actorAddr) {
	auto* state = GetEcstasyPhaseState(actorData);
	if (!state) {
		return;
	}
	*state = {};
	state->owner = actorAddr;
	state->confirmed = actorData.character == CHARACTER::DANTE &&
		actorData.action == ACTION_DANTE::CERBERUS_SWING;
}

static void ClearEcstasyMove(PlayerActorData& actorData) {
	if (auto* state = GetEcstasyPhaseState(actorData)) {
		*state = {};
	}
}

static bool IsConfirmedEcstasyActive(PlayerActorData& actorData) {
	if (actorData.character != CHARACTER::DANTE) {
		return false;
	}
	if (actorData.action != ACTION_DANTE::CERBERUS_SWING) {
		return false;
	}
	auto* state = GetEcstasyPhaseState(actorData);
	if (!state || state->owner != reinterpret_cast<uintptr_t>(&actorData) || !state->confirmed) {
		return false;
	}
	return IsInEcstasySwing(actorData);
}

static void EcstasyTooltip(const char* text) {
	if (ImGui::IsItemHovered()) {
		ImGui::SetTooltip("%s", text);
	}
}

} // namespace

void EcstasyStartX(uintptr_t actorBaseAddr) {
	if (!IsValidEcstasyActorAddr(actorBaseAddr)) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character == CHARACTER::DANTE) {
		BeginEcstasyMove(actorData, actorBaseAddr);
	} else {
		ClearEcstasyMove(actorData);
	}
	const auto& tuning = GetEcstasyTuning(actorData);
	float pull = actorData.horizontalPull;
	// Keep the signed pull; only clamp values above the cap.
	if (pull > tuning.xInertiaCap) {
		pull = tuning.xInertiaCap;
	}
	CrimsonReversedCalls::ApplyNewXInertiaCPl_sub_1401FD050(
		actorBaseAddr, pull / tuning.xInertiaDivisor, tuning.xInertiaDecay);
}

bool EcstasyStartY(uintptr_t actorBaseAddr, bool isRose) {
	if (!IsValidEcstasyActorAddr(actorBaseAddr)) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!isRose) {
		ClearEcstasyMove(actorData);
		return false;
	}
	if (actorData.character == CHARACTER::DANTE) {
		BeginEcstasyMove(actorData, actorBaseAddr);
	} else {
		ClearEcstasyMove(actorData);
	}
	const auto& tuning = GetEcstasyTuning(actorData);
	const int count = static_cast<int>(actorData.airSwordAttackCount);
	const int priorCount = count > 0 ? count - 1 : 0;
	const float base = actorData.sumAttackCount == 1 ? 11.0f : 7.0f;
	float startupY = base + static_cast<float>(priorCount) * tuning.yInertiaDecay;
	if (startupY > tuning.yInertiaCap) {
		startupY = tuning.yInertiaCap;
	}
	CrimsonReversedCalls::ApplyNewYInertiaCPl_sub_1401FD110(
		actorBaseAddr, 1, startupY, tuning.floatMultiplierStart);
	return true;
}

void EcstasyGravityUpdate(uintptr_t actorBaseAddr) {
	if (!IsValidEcstasyActorAddr(actorBaseAddr)) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsConfirmedEcstasyActive(actorData)) {
		return;
	}
	auto* state = GetEcstasyPhaseState(actorData);
	if (!state) {
		return;
	}
	ClampTuning(g_ecstasyTuning);
	const auto& tuning = g_ecstasyTuning;

	// Latch the native cue even while custom timing is on.
	if (actorData.weaponMotionState[6] == 1) {
		state->markerSeen = true;
	}

	const float frame = CrimsonAnimation::GetMotionFrame(reinterpret_cast<byte8*>(&actorData), UPPER_BODY);
	const bool frameAvailable = std::isfinite(frame) && frame >= 0.0f;
	if (!tuning.useCustomFallTiming) {
		if (state->markerSeen) {
			actorData.verticalPullMultiplier = tuning.fallMultiplier;
			return;
		}
		if (!frameAvailable) {
			return;
		}
	} else {
		if (!frameAvailable) {
			return;
		}
		// Custom fall frame wins over the float ramp once reached.
		if (frame >= tuning.fallStartFrame) {
			actorData.verticalPullMultiplier = tuning.fallMultiplier;
			return;
		}
	}

	float floatMultiplier = tuning.floatMultiplierStart;
	if (tuning.floatRampEndFrame <= tuning.floatRampStartFrame) {
		// Equal ramp frames step to the end multiplier at the start frame.
		floatMultiplier = frame >= tuning.floatRampStartFrame ? tuning.floatMultiplierEnd : tuning.floatMultiplierStart;
	} else {
		const float t = (std::clamp)(
			(frame - tuning.floatRampStartFrame) / (tuning.floatRampEndFrame - tuning.floatRampStartFrame), 0.0f, 1.0f);
		floatMultiplier = tuning.floatMultiplierStart + (tuning.floatMultiplierEnd - tuning.floatMultiplierStart) * t;
	}
	actorData.verticalPullMultiplier = floatMultiplier;
}

void PrepareEcstasyFallTransition(uintptr_t actorBaseAddr, float* arg5Slot) {
	if (!arg5Slot || !IsValidEcstasyActorAddr(actorBaseAddr)) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsConfirmedEcstasyActive(actorData)) {
		return;
	}
	ClampTuning(g_ecstasyTuning);
	*arg5Slot = g_ecstasyTuning.fallMultiplier;
}

void ScaleEcstasyRoseTravelVelocity(uintptr_t shlBaseAddr) {
	if (!IsValidEcstasyActorAddr(shlBaseAddr)) {
		return;
	}
	ClampTuning(g_ecstasyTuning);
	const float scale = g_ecstasyTuning.roseSpeedScale;
	if (scale == 1.0f) {
		return;
	}
	auto& shl = *reinterpret_cast<CPl000Shl10eActor*>(shlBaseAddr);
	shl.travelVelocity.x *= scale;
	shl.travelVelocity.y *= scale;
	shl.travelVelocity.z *= scale;
}

void EcstasyDebugWindow(bool& open) {
	if (!open) {
		return;
	}
	ClampTuning(g_ecstasyTuning);
	auto& tuning = g_ecstasyTuning;

	ImGui::SetNextWindowSize(ImVec2(560, 560), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Ecstasy", &open)) {
		ImGui::SetWindowFontScale(CrimsonGUI::scaleFactorY);
		ImGui::TextDisabled("Runtime tuning for Dante's Ecstasy air taunt. Applies live; Reset restores the defaults.");
		ImGui::Separator();
		ImGui::PushItemWidth(220);

		ImGui::TextUnformatted("Rose trajectory");
		ImGui::DragFloat("Speed scale", &tuning.roseSpeedScale, 0.01f, kEcstasyRoseSpeedScaleMin, kEcstasyRoseSpeedScaleMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("Multiplies the rose's launch travel velocity once after normalization; 1x is stock speed, not the reset default.");
		ImGui::Separator();

		ImGui::TextUnformatted("Startup Y inertia");
		ImGui::DragFloat("Y inertia cap", &tuning.yInertiaCap, 0.1f, kEcstasyYInertiaCapMin, kEcstasyYInertiaCapMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("Caps the startup upward inertia.");
		ImGui::DragFloat("Y decay per prior attack", &tuning.yInertiaDecay, 0.05f, kEcstasyYInertiaDecayMin, kEcstasyYInertiaDecayMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("Applied per prior air sword attack; 0 disables the decay.");
		ImGui::Separator();

		ImGui::TextUnformatted("Startup X inertia");
		ImGui::DragFloat("X inertia cap", &tuning.xInertiaCap, 0.1f, kEcstasyXInertiaCapMin, kEcstasyXInertiaCapMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("Clamps horizontalPull above the cap; negative pull keeps its original sign and value.");
		ImGui::DragFloat("X inertia divisor", &tuning.xInertiaDivisor, 0.01f, kEcstasyXInertiaDivisorMin, kEcstasyXInertiaDivisorMax, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("Positive divisor applied after the cap clamp.");
		ImGui::DragFloat("X inertia decay", &tuning.xInertiaDecay, 0.005f, kEcstasyXInertiaDecayMin, kEcstasyXInertiaDecayMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("Multiplier sent to the game's X inertia setter; negative bleeds the pull.");
		ImGui::Separator();

		ImGui::TextUnformatted("Float and fall");
		ImGui::DragFloat("Float start multiplier", &tuning.floatMultiplierStart, 0.005f, kEcstasyFloatMultiplierMin, kEcstasyFloatMultiplierMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("Vertical pull multiplier at the start of the float ramp and startup.");
		ImGui::DragFloat("Float end multiplier", &tuning.floatMultiplierEnd, 0.005f, kEcstasyFloatMultiplierMin, kEcstasyFloatMultiplierMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("Vertical pull multiplier at the end of the float ramp.");
		ImGui::DragFloat("Float ramp start frame", &tuning.floatRampStartFrame, 0.5f, kEcstasyFrameMin, kEcstasyFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("UPPER_BODY motion frame where the float ramp begins.");
		ImGui::DragFloat("Float ramp end frame", &tuning.floatRampEndFrame, 0.5f, kEcstasyFrameMin, kEcstasyFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("UPPER_BODY frame where the float ramp ends; kept >= start, equal steps to the end multiplier.");
		ImGui::Checkbox("Custom fall timing", &tuning.useCustomFallTiming);
		EcstasyTooltip("Off: uses the native weaponMotionState[6] cue. On: fallStartFrame replaces the cue and wins over the float ramp.");
		ImGui::DragFloat("Fall start frame", &tuning.fallStartFrame, 0.5f, kEcstasyFrameMin, kEcstasyFrameMax, "%.1f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("UPPER_BODY motion frame where the fall starts when custom fall timing is on.");
		ImGui::DragFloat("Fall multiplier", &tuning.fallMultiplier, 0.01f, kEcstasyFallMultiplierMin, kEcstasyFallMultiplierMax, "%.3f", ImGuiSliderFlags_AlwaysClamp);
		EcstasyTooltip("Vertical pull multiplier once falling; also sent to the normal fall transition.");
		ImGui::PopItemWidth();
		ImGui::Separator();

		ClampTuning(tuning);
		if (ImGui::Button("Reset Defaults")) {
			tuning = EcstasyTuning{};
			ClampTuning(tuning);
		}
		ImGui::SameLine();
		if (ImGui::Button("Copy Values")) {
			char text[1024];
			snprintf(text, sizeof(text),
				"float roseSpeedScale = %.2ff;\n"
				"float yInertiaCap = %.2ff;\n"
				"float yInertiaDecay = %.2ff;\n"
				"float xInertiaCap = %.2ff;\n"
				"float xInertiaDivisor = %.2ff;\n"
				"float xInertiaDecay = %.3ff;\n"
				"float floatMultiplierStart = %.3ff;\n"
				"float floatMultiplierEnd = %.3ff;\n"
				"float floatRampStartFrame = %.1ff;\n"
				"float floatRampEndFrame = %.1ff;\n"
				"bool useCustomFallTiming = %s;\n"
				"float fallStartFrame = %.1ff;\n"
				"float fallMultiplier = %.3ff;\n",
				tuning.roseSpeedScale, tuning.yInertiaCap, tuning.yInertiaDecay,
				tuning.xInertiaCap, tuning.xInertiaDivisor, tuning.xInertiaDecay,
				tuning.floatMultiplierStart, tuning.floatMultiplierEnd,
				tuning.floatRampStartFrame, tuning.floatRampEndFrame,
				tuning.useCustomFallTiming ? "true" : "false",
				tuning.fallStartFrame, tuning.fallMultiplier);
			ImGui::SetClipboardText(text);
		}
	}
	ImGui::End();
}

// The swing animation only opens its action window near the end, Ecstasy opens it early.
static void OpenEcstasyCancelWindow(PlayerActorData& actorData) {
	using namespace NEXT_ACTION_REQUEST_POLICY;

	auto playerIndex = actorData.newPlayerIndex;
	auto& actionTimer = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer
		: crimsonPlayer[playerIndex].actionTimerClone;
	if (actorData.action != ACTION_DANTE::CERBERUS_SWING || actionTimer < ECSTASY_CANCEL_TIME) return;

	for (auto index : { MELEE_ATTACK, SWORDMASTER_GUNSLINGER, JUMP_ROLL, ROYALGUARD, TRICKSTER_DARK_SLAYER, RANGED_ATTACK }) {
		actorData.nextActionRequestPolicy[index] = EXECUTE;
	}
	if (actorData.buttons[2] & GetEcstasyCancelButtons()) {
		actorData.permissions = 3080; // soft Reset Permissions, lets the new move take over
	}
}

// Presses swallowed by the lock are handed back here, before the game decodes the buttons into commands.
void BufferEcstasyCancelInput(PlayerActorData& actorData) {
	const auto playerIndex = actorData.newPlayerIndex;
	const auto entityIndex = actorData.newEntityIndex;
	if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) return;

	auto& slot = EcstasyCancelInput::slots[playerIndex][entityIndex];
	if (!UsesEcstasyCancelWindow(actorData)) {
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
	const byte16 cancelButtons = GetEcstasyCancelButtons() & ~GetBinding(BINDING::JUMP);
	auto& actionTimer = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer
		: crimsonPlayer[playerIndex].actionTimerClone;
	const bool isEcstasy = IsEcstasyAttackSwing(actorData);

	// Last frame's replay lasted a single frame, tell the game it came back up.
	if (slot.replayHeld) {
		slot.replayHeld &= ~actorData.buttons[0];
		actorData.buttons[3] |= slot.replayHeld;
		slot.replayHeld = 0;
	}

	if (actionTimer < ECSTASY_CANCEL_TIME) {
		if (!isEcstasy) {
			slot.pending = 0;
			return;
		}
		// Keep the latest press, the chord itself is left to the game's priority when it replays.
		const byte16 pressed = actorData.buttons[2] & cancelButtons;
		if (pressed) slot.pending = pressed;
		// Shoot stays held so the gun charge carries through, only its press/release get eaten
		const byte16 heldCancelButtons = cancelButtons & ~GetBinding(BINDING::SHOOT);
		actorData.buttons[0] &= ~heldCancelButtons;
		actorData.buttons[1] &= ~heldCancelButtons;
		actorData.buttons[2] &= ~cancelButtons;
		actorData.buttons[3] &= ~cancelButtons;
		return;
	}

	if (!isEcstasy || !slot.pending) {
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

void ResetEcstasyCancelInput(PlayerActorData& actorData) {
	const auto playerIndex = actorData.newPlayerIndex;
	const auto entityIndex = actorData.newEntityIndex;
	if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) return;

	auto& slot = EcstasyCancelInput::slots[playerIndex][entityIndex];
	slot.pending = 0;
	slot.replayHeld = 0;
	slot.owner = &actorData;
}

// Eats the cancel inputs while the lock lasts. Must run before the game reads them (see WeaponSwitchController).
void EcstasyLockController(byte8* actorBaseAddr) {
	if (!actorBaseAddr || (uintptr_t)actorBaseAddr >= 0xFFFFFFFFFF) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (actorData.character != CHARACTER::DANTE) return;
	if (!IsEcstasyLocked(actorData)) {
		if (IsInEcstasySwing(actorData)) {
			OpenEcstasyCancelWindow(actorData);
		}
		return;
	}

	// 0 is NEXT_ACTION_REQUEST_POLICY::IGNORE, shadowed by the Win32 IGNORE macro.
	// Jump keeps its policy, jump cancelling stays available the whole swing, it just won't throw the rose.
	for (uint8 i = NEXT_ACTION_REQUEST_POLICY::MELEE_ATTACK; i < NEXT_ACTION_REQUEST_POLICY::END; ++i) {
		if (i == NEXT_ACTION_REQUEST_POLICY::JUMP_ROLL) {
			continue;
		}
		actorData.nextActionRequestPolicy[i] = 0;
	}
	actorData.bufferedAction = 0;
	actorData.buttons[0] &= ~GetBinding(BINDING::MELEE_ATTACK);
	actorData.buttons[0] &= ~GetBinding(BINDING::STYLE_ACTION);
	// Style attacks are gated on this permission bit, so clearing it refuses the cancel outright.
	actorData.permissions &= ~PERMISSION::INTERACTION_STYLE_ATTACK;
}

// Drops the queued rose — Ecstasy only throws it while the move is left running.
void CancelPendingRoseSpawn(byte8* actorBaseAddr) {
	if (!actorBaseAddr || (uintptr_t)actorBaseAddr >= 0xFFFFFFFFFF) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto& roseSpawnPending = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].roseSpawnPending
		: crimsonPlayer[playerIndex].roseSpawnPendingClone;
	auto& roseSpawnTimer = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].roseSpawnTimer
		: crimsonPlayer[playerIndex].roseSpawnTimerClone;
	roseSpawnPending = false;
	roseSpawnTimer = 0;
}

void TrackRoyalReleaseAndSkyLaunch(byte8* actorBaseAddr) {
	using namespace ACTION_DANTE;
	if (!actorBaseAddr || (uintptr_t)actorBaseAddr >= 0xFFFFFFFFFF) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (actorData.character != CHARACTER::DANTE) return;
	if (!IsActiveCharacterActor(actorData)) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto& royalRelease = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].royalRelease : crimsonPlayer[playerIndex].royalReleaseClone;
	auto& skyLaunch = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].skyLaunch : crimsonPlayer[playerIndex].skyLaunchClone;

	bool isAirReleaseAction = (actorData.action == 195 || actorData.action == 194 || actorData.action == 196 || actorData.action == 197);
	bool isSkyLaunchAction = (actorData.action == 195 || actorData.action == 194 || actorData.action == 212);
	bool isInAir = (actorData.state & STATE::IN_AIR);
	bool isCorrectMotionIndex = (actorData.motionData[0].index == 20 || actorData.motionData[0].index == 19);
	bool isSkyLaunchButtonPressed = (actorData.buttons[0] & GetBinding(BINDING::TAUNT));
	bool isRoyalReleaseButtonPressed = (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION));
	auto& inAirTauntRose = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].inAirTauntRose : crimsonPlayer[playerIndex].inAirTauntRoseClone;
	auto& actionTimer = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;

	// Reset apply flag when action changes away from CERBERUS_SWING
	bool cancelledByTrickOrJump = (actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_AIR_TRICK ||
		actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_GROUND_TRICK ||
		actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_SKY_STAR ||
		actorData.eventData[0].event == ACTOR_EVENT::JUMP ||
		actorData.eventData[0].event == ACTOR_EVENT::JUMP_CANCEL ||
		actorData.eventData[0].event == ACTOR_EVENT::AIR_HIKE);
	if ((actorData.action == CERBERUS_SWING && actionTimer > 0.7f) ||
		(actorData.action != CERBERUS_SWING) ||
		cancelledByTrickOrJump) {
		if (cancelledByTrickOrJump) {
			CancelPendingRoseSpawn(actorBaseAddr);
		}
		inAirTauntRose = false;
	}

	// Sky Launch conditions
	if (isInAir && isCorrectMotionIndex && isSkyLaunchAction && isSkyLaunchButtonPressed && !skyLaunch.trackerRunning && !royalRelease.executing) {
		skyLaunch.executing = true;
		skyLaunch.trackerRunning = true;
	}

	// Royal Release conditions
	if (isAirReleaseAction && isCorrectMotionIndex && isRoyalReleaseButtonPressed && !royalRelease.trackerRunning && !skyLaunch.executing) {
		royalRelease.executing = true;
		royalRelease.trackerRunning = true;
	}

	// Reset Royal Release if conditions are not met
	if (!(isAirReleaseAction && isCorrectMotionIndex)) {
		royalRelease.executing = false;
		royalRelease.trackerRunning = false;
	}

	// Reset Sky Launch if conditions are not met
	if (!(isSkyLaunchAction && isCorrectMotionIndex)) {
		skyLaunch.executing = false;
		skyLaunch.trackerRunning = false;
	}

	// Ensure Royal Release is false if Sky Launch is active
	if (skyLaunch.executing) {
		royalRelease.executing = false;
	}

	// Ensure Sky Launch is false if Royal Release is active
	if (royalRelease.executing) {
		skyLaunch.executing = false;
	}
}

void CheckRoyalReleaseAndSkyLaunch(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;

	// Centralized tracking function to handle both states
	TrackRoyalReleaseAndSkyLaunch(actorData);
}


void StoreSkyLaunchProperties(PlayerActorData& actorData) {
    auto playerIndex = actorData.newPlayerIndex;
    auto& skyLaunch = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].skyLaunch : crimsonPlayer[playerIndex].skyLaunchClone;
	if (!IsActiveCharacterActor(actorData)) return;
    auto& event = actorData.eventData[0].event;
    auto& state = actorData.state;

    if (!(actorData.action == 195 && event == ACTOR_EVENT::ATTACK && state & STATE::IN_AIR)) {

        skyLaunch.storedPos.x = actorData.position.x;
        skyLaunch.storedPos.y = actorData.position.y;
        skyLaunch.storedPos.z = actorData.position.z;
        skyLaunch.storedRank = actorData.styleData.rank;
        skyLaunch.storedReleaseLevel = actorData.royalguardReleaseLevel;
        skyLaunch.storedDevilTrigger = actorData.magicPoints;
        skyLaunch.appliedProperties = false;
    }
}


void ApplySkyLaunchProperties(byte8* actorBaseAddr) {
    if (!actorBaseAddr || (uintptr_t)actorBaseAddr >= 0xFFFFFFFFFF) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!IsActiveCharacterActor(actorData)) return;
    if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return;
    auto playerIndex = actorData.newPlayerIndex;
    auto& action      = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].action : crimsonPlayer[playerIndex].actionClone;
    auto& state       = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].state : crimsonPlayer[playerIndex].stateClone;
	auto& royalRelease = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].royalRelease : crimsonPlayer[playerIndex].royalReleaseClone;
	auto& skyLaunch = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].skyLaunch : crimsonPlayer[playerIndex].skyLaunchClone;
    static vec3 storedSkyLaunchPos[PLAYER_COUNT];
 

    if (skyLaunch.executing) {

        actorData.position.x     = skyLaunch.storedPos.x;
        actorData.position.z     = skyLaunch.storedPos.z;
        actorData.styleData.rank = skyLaunch.storedRank;
        actorData.magicPoints = skyLaunch.storedDevilTrigger;

        if (!skyLaunch.appliedProperties) {
            skyLaunch.forceJustFrameReleaseToggledOff = false;
            
            actorData.royalguardReleaseLevel = skyLaunch.storedReleaseLevel; // Important for RG Gauge Restoration at KillRGConsumpDetour2
            
            skyLaunch.appliedProperties = true;
        }

        actorData.horizontalPull         = 0;
        actorData.verticalPullMultiplier = -0.2f;

		actorData.position.x = skyLaunch.storedPos.x;
		actorData.position.z = skyLaunch.storedPos.z;

		actorData.position.x = skyLaunch.storedPos.x;
		actorData.position.z = skyLaunch.storedPos.z;

    } else {
        StoreSkyLaunchProperties(actorData);
        if (!skyLaunch.forceJustFrameReleaseToggledOff) {

            SetVolume(2, activeCrimsonConfig.Sound.channelVolumes[2] / 100.0f);
            //CrimsonPatches::ToggleRoyalguardForceJustFrameRelease(activeConfig.Royalguard.forceJustFrameRelease);
            skyLaunch.forceJustFrameReleaseToggledOff = true;
        }
        skyLaunch.setVolume = false;
    }

}

// Deprecated since 0.6: Sky Launch was replaced by Ecstasy.
void SkyLaunchAirTauntController(byte8* actorBaseAddr) {
    CheckRoyalReleaseAndSkyLaunch(actorBaseAddr);
	ApplySkyLaunchProperties(actorBaseAddr);
}

#pragma endregion

#pragma region DanteGameplay

void ToggleRebellionHoldDrive(bool enable) {
	LogFunction(enable);

	static bool run = false;

	{
		auto addr = (appBaseAddr + 0x211581);
		auto dest = (appBaseAddr + 0x211583);
		constexpr new_size_t size = 2;
		/*
		dmc3.exe+211581 - 74 15             - je dmc3.exe+211598
		dmc3.exe+211583 - 80 BE 133E0000 00 - cmp byte ptr [rsi+00003E13],00
		*/

		if (!run) {
			backupHelper.Save(addr, size);
		}

		if (enable) {
			WriteAddress(addr, dest, size);
		}
		else {
			backupHelper.Restore(addr);
		}
	}

	run = true;
}

void DanteDriveRework(byte8* actorBaseAddr) {
    // This function alters some of Drive, it alters its damage to accommodate new "Charge Levels", mimicing DMC4/5 Drive behaviour.
	// Custom new Drive Collision logic present in HandleDriveCollision in CrimsonDetours.cpp
    using namespace ACTION_DANTE;

    if (!actorBaseAddr) {
        return;
    }
    auto& actorData  = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
	
    CrimsonDetours::ToggleDisableDriveHold(activeCrimsonGameplay.Gameplay.Dante.driveRework);
	CrimsonPatches::DriveProjectileThroughWalls(activeCrimsonGameplay.Gameplay.Dante.driveRework);
    if (!activeCrimsonGameplay.Gameplay.Dante.driveRework || actorData.character != CHARACTER::DANTE) return;
    auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	auto& drive = (entityIndex == 0) ?
		crimsonPlayer[playerIndex].drive :
		crimsonPlayer[playerIndex].driveClone;
    int vfxBank = 3;
    int vfxId = 144;

    // Drive damage is now handled per-instance in ApplyDamageCalc_sub_140088190
    // using the shlActorData.damageLevel cache (see CrimsonFastcallDetours.cpp). - Berthrage
    auto& motionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].motionTimer : crimsonPlayer[playerIndex].motionTimerClone;
	auto gamepad = GetGamepad(actorData.newGamepad);

	bool meleeDown = (gamepad.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) != 0;

	auto& danteSword = *reinterpret_cast<Sword*>(actorData.nextBaseAddr);
	cDrawReverse* danteSwordcDraw = reinterpret_cast<cDrawReverse*>(danteSword.weaponCDraw);
	Matrix44Ptr* swordMatrix = reinterpret_cast<Matrix44Ptr*>(danteSwordcDraw[0].bonesMatrixesPtr); // index 1 is the hilt

	static bool prevMeleeButton[PLAYER_COUNT][ENTITY_COUNT] = {};
	bool meleePressed = meleeDown && !prevMeleeButton[playerIndex][entityIndex];
	prevMeleeButton[playerIndex][entityIndex] = meleeDown;


	// Reset motion19Timer when entering motion 19
	if (actorData.motionData[0].index == 19 && !drive.resetMotion19Timer) {
		drive.motion19Timer = 0.0f;
		drive.resetMotion19Timer = true;
	}

	// Increment timer while in motion 19
	if (actorData.motionData[0].index == 19 && actorData.action == REBELLION_DRIVE_1) {
		drive.motion19Timer += CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier);
	}


    // Triggering the Drive Level Timer
    if ((actorData.action == REBELLION_DRIVE_1) && !drive.inQuickDrive &&
        (actorData.motionData[0].index == 17 || actorData.motionData[0].index == 18)) {
        drive.runLevelTimer = true;
	} else if (actorData.action != REBELLION_DRIVE_1) {
		drive.runLevelTimer = false;
	}

	// Reset the charge Effect bool
    if (actorData.action != REBELLION_DRIVE_1) {
		drive.chargeEffectPlayed = false;
		drive.level1EffectPlayed = false;
		drive.level2EffectPlayed = false;
		drive.level3EffectPlayed = false;
		drive.inPart2 = false;
		drive.inPart3 = false;

		// Reset QuickDrive charge state
		drive.quickChargeTimer = 0.0f;
		drive.quickChargeComplete = false;
		drive.quickLevelUpEffectPlayed = false;
		drive.quickChargeSfxPlayed = false;
		drive.quickDriveEffectPlayed = false;
		drive.quickMeleePressedForOverdrive = false;
		drive.quickPart2Played = false;
		drive.quickPart3Played = false;
		drive.quickInPart2 = false;
		drive.quickInPart3 = false;
		if (drive.quickChargeVfxPlaying) {
			CrimsonEfk::StopEffect(drive.quickChargeVfxHandle);
			drive.quickChargeVfxPlaying = false;
		}
    }

	// Incrementing level timer
	if (drive.runLevelTimer && (actorData.motionData[0].index == 17 || actorData.motionData[0].index == 18)) {
		drive.levelTimer += CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier);
	}
	else if (!drive.runLevelTimer) {
		drive.levelTimer = 0.0f;
	}


	// Interrupting Charge Effect
	if ((actorData.action == REBELLION_DRIVE_1 &&
		actorData.motionData[0].index == 19 && drive.motion19Timer >= drive.effectInterruptTime &&
		!drive.inQuickDrive) || actorData.action != REBELLION_DRIVE_1 || 
		actorData.eventData[0].event != ACTOR_EVENT::ATTACK) {

		CrimsonEfk::StopEffect(drive.chargeEffectHandle);
	}

	// Stop QuickDrive looping VFX when charge completes, swing starts, or action changes
	if (drive.quickChargeVfxPlaying && (drive.quickChargeComplete || 
		actorData.motionData[0].index == 19 ||
		actorData.action != REBELLION_DRIVE_1 || actorData.eventData[0].event != ACTOR_EVENT::ATTACK)) {

		CrimsonEfk::StopEffect(drive.quickChargeVfxHandle);
		drive.quickChargeVfxPlaying = false;
	}

	// Interrupting SFX. What a pain to get right as well.
	if ((actorData.motionData[0].index != 17
		&& actorData.motionData[0].index != 18 && ((drive.motion19Timer >= (drive.effectInterruptTime - 0.1f)) ||
			(actorData.action != REBELLION_DRIVE_1 && drive.part3Played))) ||
		actorData.motionData[0].index == 1 || actorData.motionData[0].index == 2) {
		CrimsonSDL::InterruptDriveSFX(playerIndex, entityIndex);
	}

	// Buffering input for Overdrive (requires OverDrive unlock)
	if (ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::REBELLION_OVERDRIVE] &&
		actorData.action == REBELLION_DRIVE_1 &&
		actorData.motionData[0].index == 19 &&
		!drive.inQuickDrive && 
		motionTimer >= 0.25f &&
		motionTimer <= 0.59f) {

		if (meleePressed) {
			drive.meleePressedForOverdrive = true;
		}
	}

	// Triggering Overdrive (Drive Part 2 & Part 3) (requires OverDrive unlock)
	if (ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::REBELLION_OVERDRIVE] &&
		actorData.action == REBELLION_DRIVE_1 &&
		actorData.motionData[0].index == 19 && 
		!drive.inQuickDrive) {
	

		if (drive.meleePressedForOverdrive && !drive.part2Played && motionTimer >= 0.55f && motionTimer <= 0.79f) {
			CrimsonGameplay::ToggleRebellionHoldDrive(false);
			drive.resetMotion19Timer = false;
			CrimsonAnimation::SwapArchive(actorBaseAddr, MOTION_GROUP_DANTE::REBELLION, newDrivePart2_pl000_00_3, { REBELLION_DRIVE_1, REBELLION_DRIVE_2 });
			actorData.action = REBELLION_DRIVE_1;
			func_1E0800_TriggerEvent(actorBaseAddr, 17, 0, 0);
			actorData.rotation = GetRotationTowardsEnemy(actorData);
			drive.inPart2 = true;
			drive.part2Played = true;
			
		}
		else if (drive.part2Played && !drive.part3Played && motionTimer >= 0.41f) {
			drive.effectInterruptTime = 1.4f;
			CrimsonGameplay::ToggleRebellionHoldDrive(false);
			drive.resetMotion19Timer = false;
			CrimsonAnimation::SwapArchive(actorBaseAddr, MOTION_GROUP_DANTE::REBELLION, newDrivePart3_pl000_00_3, { REBELLION_DRIVE_1, REBELLION_DRIVE_2 });
			actorData.action = REBELLION_DRIVE_1;
			func_1E0800_TriggerEvent(actorBaseAddr, 17, 0, 0);
			actorData.rotation = GetRotationTowardsEnemy(actorData);
			drive.inPart3 = true;
			drive.part3Played = true;
		}
	}

	// ── QuickDrive OverDrive Buffering ── (requires OverDrive unlock)
	if (ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::REBELLION_OVERDRIVE] &&
		actorData.action == REBELLION_DRIVE_1 &&
		actorData.motionData[0].index == 19 &&
		drive.inQuickDrive && drive.quickChargeComplete &&
		motionTimer >= 0.25f &&
		motionTimer <= 0.59f) {

		if (meleePressed) {
			drive.quickMeleePressedForOverdrive = true;
		}
	}

	// ── QuickDrive OverDrive Triggering (Part 2 & Part 3) ── (requires OverDrive unlock)
	if (ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::REBELLION_OVERDRIVE] &&
		actorData.action == REBELLION_DRIVE_1 &&
		actorData.motionData[0].index == 19 && 
		drive.inQuickDrive && drive.quickChargeComplete) {

		if (drive.quickMeleePressedForOverdrive && !drive.quickPart2Played && motionTimer >= 0.55f && motionTimer <= 0.79f) {
			CrimsonGameplay::ToggleRebellionHoldDrive(false);
			drive.resetMotion19Timer = false;
			CrimsonAnimation::SwapArchive(actorBaseAddr, MOTION_GROUP_DANTE::REBELLION, newDrivePart2_pl000_00_3, { REBELLION_DRIVE_1, REBELLION_DRIVE_2 });
			actorData.action = REBELLION_DRIVE_1;
			func_1E0800_TriggerEvent(actorBaseAddr, 17, 0, 0);
			actorData.rotation = GetRotationTowardsEnemy(actorData);
			drive.quickInPart2 = true;
			drive.quickPart2Played = true;
		}
		else if (drive.quickPart2Played && !drive.quickPart3Played && motionTimer >= 0.41f) {
			CrimsonGameplay::ToggleRebellionHoldDrive(false);
			drive.resetMotion19Timer = false;
			CrimsonAnimation::SwapArchive(actorBaseAddr, MOTION_GROUP_DANTE::REBELLION, newDrivePart3_pl000_00_3, { REBELLION_DRIVE_1, REBELLION_DRIVE_2 });
			actorData.action = REBELLION_DRIVE_1;
			func_1E0800_TriggerEvent(actorBaseAddr, 17, 0, 0);
			actorData.rotation = GetRotationTowardsEnemy(actorData);
			drive.quickInPart3 = true;
			drive.quickPart3Played = true;
		}
	}

	if (actorData.action == 1) {
		drive.quickDriveEffectPlayed = false;
		drive.quickChargeTimer = 0.0f;
		drive.quickChargeComplete = false;
		drive.quickLevelUpEffectPlayed = false;
		drive.quickChargeSfxPlayed = false;
		drive.quickMeleePressedForOverdrive = false;
		drive.quickPart2Played = false;
		drive.quickPart3Played = false;
		drive.quickInPart2 = false;
		drive.quickInPart3 = false;
		if (drive.quickChargeVfxPlaying) {
			CrimsonEfk::StopEffect(drive.quickChargeVfxHandle);
			drive.quickChargeVfxPlaying = false;
		}
	}

    // ── QuickDrive VFX & Charging Logic ──
    if ((actorData.action == REBELLION_DRIVE_1) && drive.inQuickDrive && actorData.eventData[0].event == 17) {

		// OverDrive transitioned 
		if (drive.quickInPart2 || drive.quickInPart3) {
			// Damage handled in ApplyDamageCalc detour via shlActorData.damageLevel
		} else {
			// Initial QuickDrive

			// Always play the original QuickDrive spark effect once when QuickDrive fires (regardless of OverDrive unlock)
			if (!drive.quickDriveEffectPlayed) {
				CrimsonEfkPreload::drive_QuickCharge_Handle = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::drive_QuickCharge_Handle, CrimsonEfkPreload::drive_QuickCharge_Path, 1.0f);
				drive.quickDriveChargeEffectHandle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::drive_QuickCharge_Handle, swordMatrix[0].matrix2, actorData);
				drive.quickDriveEffectPlayed = true;
			}

			// Only run QuickDrive charging if OverDrive unlock is owned
			bool hasOverDrive = ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::REBELLION_OVERDRIVE];
			if (hasOverDrive) {
				// QuickDrive charge timer: runs during charging (not in motion 19 swing)
				if (actorData.motionData[0].index != 19 && !drive.quickChargeComplete) {
					drive.quickChargeTimer += CrimsonClock::DeltaTime() * (actorData.speed / g_FrameRateTimeMultiplier);

					// Start looping VFX (regular Drive's charge VFX)
					if (!drive.quickChargeVfxPlaying) {
						CrimsonEfkPreload::drive_Charge_Handle = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::drive_Charge_Handle, CrimsonEfkPreload::drive_Charge_Path, 1.0f);
						drive.quickChargeVfxHandle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::drive_Charge_Handle, swordMatrix[0].matrix2, actorData);
						drive.quickChargeVfxPlaying = true;
					}

					// Charge complete at 1.0s — only once
					if (drive.quickChargeTimer >= 1.0f && !drive.quickChargeComplete) {
						drive.quickChargeComplete = true;

						// Stop looping VFX
						CrimsonEfk::StopEffect(drive.quickChargeVfxHandle);
						drive.quickChargeVfxPlaying = false;

						// Play level-up VFX (like regular Drive level 2)
						if (!drive.quickLevelUpEffectPlayed) {
							CrimsonEfkPreload::drive_Level2_Handle = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::drive_Level2_Handle, CrimsonEfkPreload::drive_Level2_Path, 1.0f);
							drive.level2EffectHandle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::drive_Level2_Handle, swordMatrix[0].matrix2, actorData);
							drive.quickLevelUpEffectPlayed = true;
						}

						// Play JDC Charge SFX (only after charge is complete)
						if (!drive.quickChargeSfxPlayed) {
							CrimsonSDL::PlayJDCCharge(playerIndex, s_jdcChargeFeedback.chargeVolume);
							drive.quickChargeSfxPlayed = true;
						}
					}
				}
			}
		}

		drive.chargeEffectPlayed = false;
    }

    // Regular Drive Logic Starts here
    if ((actorData.action == REBELLION_DRIVE_1) && !drive.inQuickDrive && actorData.eventData[0].event == 17) {

		if (!drive.chargeEffectPlayed) {
			drive.resetMotion19Timer = false;
			drive.meleePressedForOverdrive = false;
			drive.part2Played = false;
			drive.part3Played = false;
			drive.effectInterruptTime = 1.1f;
			drive.sfxLooped = false;

			CrimsonEfkPreload::drive_Charge_Handle = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::drive_Charge_Handle, CrimsonEfkPreload::drive_Charge_Path, 1.0f);
			drive.chargeEffectHandle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::drive_Charge_Handle, swordMatrix[0].matrix2, actorData); // using sword bone 2
			
			CrimsonSDL::PlayDriveStart(playerIndex, entityIndex); // Charge sound

			drive.chargeEffectPlayed = true;
		}

		if (!CrimsonSDL::DriveStartIsPlaying(playerIndex, entityIndex) && drive.chargeEffectPlayed && !drive.sfxLooped) {
			CrimsonSDL::PlayDriveLoop(playerIndex, entityIndex);
			drive.sfxLooped = true;
		}
		

        uint32 vfxColor = CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[0]);

        if (drive.levelTimer >= 2.0 && drive.levelTimer < 5.0) {
            if (!drive.level2EffectPlayed) {
				CrimsonEfkPreload::drive_Level2_Handle = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::drive_Level2_Handle, CrimsonEfkPreload::drive_Level2_Path, 1.0f);
				drive.level2EffectHandle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::drive_Level2_Handle, swordMatrix[0].matrix2, actorData); // using sword bone 2
				CrimsonSDL::PlayDriveLevelUp(playerIndex, entityIndex);
                drive.level2EffectPlayed = true;
            }
        }

        if (drive.levelTimer >= 5.0) {
            if (!drive.level3EffectPlayed) {
				CrimsonEfkPreload::drive_Level3_Handle = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::drive_Level3_Handle, CrimsonEfkPreload::drive_Level3_Path, 1.0f);
				drive.level3EffectHandle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::drive_Level3_Handle, swordMatrix[0].matrix2, actorData); // using sword bone 2
				CrimsonSDL::PlayDriveLevelUp(playerIndex, entityIndex);

                drive.level3EffectPlayed = true;
            }
        }
    }
}

static constexpr uintptr_t SHOTGUN_SHL_FIRE_OFFSET() { return 0x1CA390; }

using ShotgunShlFire_t = void(__fastcall*)(PlayerActorData* actorData, vec4* pos, vec4* pos2, uint8 mode, uint16 shotType);

static void CallShotgunShlFire(PlayerActorData& actorData, vec4& pos, vec4& pos2, uint8 mode = 0, uint16 shotType = 8) {
	// This func fires only the projectiles, without muzzle flash or sound effects. 
	auto shotgunShlFire = reinterpret_cast<ShotgunShlFire_t>(appBaseAddr + SHOTGUN_SHL_FIRE_OFFSET());
	if (!shotgunShlFire) {
		return;
	}

	shotgunShlFire(&actorData, &pos, &pos2, mode, shotType);
}


bool CanBeRevived(uint8 playerIndex) {
	if (!InGame())
		return false;

	auto name_6975 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_6975) {
		return false;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(name_6975);

	auto& playerData = GetPlayerData(playerIndex);
	auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

	if (!activeNewActorData.baseAddr) {
		return false;
	}
	auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);

	if (!activeActorData.dead) {
		return false;
	}
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	if (!sessionData.useGoldOrb) {
		return false;
	}

	//Can't revive cuz no gorb.
	if (!(missionData.itemCounts[ITEM::GOLD_ORB] > 0))
		return false;
	if (CrimsonRevive::IsReviveRequested(playerIndex)) {
		return false;
	}

	return true;
}

void RevivePlayer(uint8 playerIndex, bool ignoreGorbCost) {

	auto name_6975 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_6975) {
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(name_6975);

	Log("Calling Revive Player");
	if (!InGame())
		return;
	if (!(activeConfig.Actor.playerCount > playerIndex)) {
		DebugLog("%s playercount %u is lower than targeted player %u", FUNC_NAME, activeConfig.Actor.playerCount, playerIndex);
		return;
	}
	auto& playerData = GetPlayerData(playerIndex);
	auto& mainNewActorData = GetNewActorData(0, 0, ENTITY::MAIN);
	auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
	if (!activeNewActorData.baseAddr) {
		Log("Invalid actor base address");
		return;
	}

	auto& actorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);

	if (!actorData.dead) {
		return;
	}
	if (!ignoreGorbCost) {
		auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
		if (!sessionData.useGoldOrb) {
			return;
		}
	}
	if (missionData.itemCounts[ITEM::GOLD_ORB] > 0 || ignoreGorbCost) {
		if (!CrimsonRevive::MarkReviveRequested(playerIndex, actorData)) {
			return;
		}
		Log("Calling revive function!");
		CrimsonReversedCalls::RevivePlayerActor_sub_1401E1510(actorData, true);

		//subtract gorb if not ignoring
		if (missionData.itemCounts[ITEM::GOLD_ORB] > 0 && !ignoreGorbCost)
			missionData.itemCounts[ITEM::GOLD_ORB] = missionData.itemCounts[ITEM::GOLD_ORB] - 1;
	}
	else {
		Log("Not enough gorb");
	}

}

static bool s_reviveStartHeld[PLAYER_COUNT] = {};

void UpdateRevivePlayer(byte8* actorBaseAddr) {
	CrimsonRevive::Update();
	if (!actorBaseAddr || (actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	auto& playerData = GetPlayerData(playerIndex);
	auto& characterData = playerData.characterData[playerData.activeCharacterIndex];

	auto& gamepad = GetGamepad(playerIndex);
	bool startDown = (gamepad.buttons[0] & GAMEPAD::START) != 0;

	if (startDown && entityIndex == 0 && actorData.dead) {
		s_reviveStartHeld[playerIndex] = true;
	}
	if (!startDown) {
		s_reviveStartHeld[playerIndex] = false;
	}

	if (startDown && entityIndex == 0) {
		if (CanBeRevived(playerIndex)) {
			RevivePlayer(playerIndex,false);
		}
		Log("Player %u start down", playerIndex);
	}
}

bool IsMultiplayerDeathRules() {
	return activeConfig.Actor.enable && activeConfig.Actor.playerCount > 1;
}

// Vanilla rolls the game over the moment P1 drops, in multiplayer we wait until everyone's down.
// P1 still gets the prompt and can revive with Start + a gold orb like the others.
uint8 ShouldTriggerGameOver(byte8* mainActorBaseAddr) {
	if (IsMultiplayerDeathRules()) {
		return CrimsonOnTick::CheckAllDead();
	}

	if (!mainActorBaseAddr) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(mainActorBaseAddr);
	return actorData.status == 1 && actorData.eventData[0].event == ACTOR_EVENT::DEATH && actorData.recoverState[0] == 2;
}

bool AreAllPlayersDead() {
	for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (!activeNewActorData.baseAddr) {
			return false;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
		if (!actorData.dead) {
			return false;
		}
	}
	return true;
}

uint8 ShouldSkipRoomUpdates(byte8* mainActorBaseAddr) {
	if (IsMultiplayerDeathRules()) {
		return AreAllPlayersDead();
	}

	if (!mainActorBaseAddr) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(mainActorBaseAddr);
	return actorData.dead;
}

uint8 ShouldSkipPauseCheck(byte8* mainActorBaseAddr) {
	if (IsMultiplayerDeathRules()) {
		return AreAllPlayersDead();
	}

	if (!mainActorBaseAddr) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(mainActorBaseAddr);
	return actorData.dead;
}

// The revive press must not also pause, so START from a dead/just-revived player is held back until released.
bool ShouldBlockPauseStart(uint8 playerIndex) {
	if (!IsMultiplayerDeathRules() || playerIndex >= activeConfig.Actor.playerCount || playerIndex >= PLAYER_COUNT) {
		return false;
	}

	if (!(GetGamepad(playerIndex).buttons[0] & GAMEPAD::START)) {
		s_reviveStartHeld[playerIndex] = false;
	}

	if (s_reviveStartHeld[playerIndex]) {
		return true;
	}

	auto& playerData = GetPlayerData(playerIndex);
	auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
	if (!activeNewActorData.baseAddr) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
	return actorData.dead;
}

// Living player that stands in for a dead P1 during the enemy update, nullptr when there's nothing to swap.
byte8* GetEnemyStandInForDeadP1() {
	if (!IsMultiplayerDeathRules()) {
		return nullptr;
	}
	auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool || !pool[3] || !reinterpret_cast<PlayerActorData*>(pool[3])->dead) {
		return nullptr;
	}
	for (uint8 playerIndex = 1; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (!activeNewActorData.baseAddr) {
			continue;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
		if (!actorData.dead) {
			return activeNewActorData.baseAddr;
		}
	}
	return nullptr;
}

void ReviveFallenPartners() {
	if (!IsMultiplayerDeathRules()) {
		return;
	}

	for (uint8 playerIndex = 1; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (!activeNewActorData.baseAddr) {
			continue;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
		if (actorData.dead) {
			RevivePlayer(playerIndex, true);
		}
	}
}

// In multiplayer gold orbs are only spent through the START revive, the vanilla Yes would revive everyone.
void SkipGoldOrbPrompt(byte8* goldOrbUI) {
	if (!goldOrbUI) {
		return;
	}
	if (IsMultiplayerDeathRules()) {
		goldOrbUI[0x18FC] = 0;
	}
}

static constexpr uintptr_t SHOTGUN_FIRE_OFFSET() { return 0x217FF0; }

using ShotgunFire_t = void(__fastcall*)(PlayerActorData* actorData, uint8 mode, uint32 unk3);

static void CallShotgunFire(PlayerActorData& actorData, uint8 mode=8, uint32 unk3=0) {
	// Fire Mode 8 is Charged Shot, Fire Mode is 0 is normal shot
	auto shotgunFire = reinterpret_cast<ShotgunFire_t>(appBaseAddr + SHOTGUN_FIRE_OFFSET());
	if (!shotgunFire) {
		return;
	}

	shotgunFire(&actorData, mode, unk3);
}


void DanteShotgunBackslide(byte8* actorBaseAddr) {
	using namespace ACTION_DANTE;
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
	if (actorData.character != CHARACTER::DANTE) return;

	if (!(activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::GUNSLINGER_MODDED_MOVES]))
		return;
	CrimsonDetours::ToggleShotgunShlSpawnAnglePointBlank(true);
	auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
	bool inAir = (actorData.state & STATE::IN_AIR);
	auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));
	auto& gamepad = GetGamepad(actorData.newGamepad);
	auto tiltDirection = GetRelativeTiltDirection(actorData);
	auto& characterData = GetCharacterData(actorData);
	auto rangedWeaponEquipped = characterData.rangedWeapons[characterData.rangedWeaponIndex];
	static bool prevStyleButton[PLAYER_COUNT][ENTITY_COUNT] = {};
	bool styleButtonDown = (gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) != 0;
	bool styleButtonPressed = styleButtonDown && !prevStyleButton[playerIndex][entityIndex];
	prevStyleButton[playerIndex][entityIndex] = styleButtonDown;
	auto& backslide = (entityIndex == 0) ? crimsonPlayer[playerIndex].backslide : crimsonPlayer[playerIndex].backslideClone;
    auto& actionTimer = (entityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
	using namespace NEXT_ACTION_REQUEST_POLICY;
	auto& policyMelee = actorData.nextActionRequestPolicy[MELEE_ATTACK];
	auto& policyStyle = actorData.nextActionRequestPolicy[SWORDMASTER_GUNSLINGER];

	// Triggering the move
	if (!inAir && lockOn && tiltDirection == TILT_DIRECTION::DOWN && styleButtonPressed
      && (actorData.action != SHOTGUN_POINT_BLANK && actorData.style == STYLE::GUNSLINGER && 
		rangedWeaponEquipped == WEAPON::SHOTGUN && 
		(!(actorData.state & STATE::BUSY) || CanQueueStyleAction(actorData)))) {

		actorData.motionArchives[MOTION_GROUP_DANTE::GUNSLINGER_SHOTGUN] = newBackslide_pl000_00_19;
		actorData.action = SHOTGUN_POINT_BLANK;

		backslide.performing = true;
		CrimsonReversedCalls::TriggerCPlayerEvent_sub_1401E0800((uintptr_t)actorBaseAddr, 17, 0, 0);
		CrimsonPatches::ToggleKillPointBlankCCEffects(true);
	}

	// Let's fire the goddamn shotgun (with a delay queued up from the detour)
	if (backslide.pendingFire && actorData.action == SHOTGUN_POINT_BLANK && actionTimer >= 0.1f) {
		CrimsonReversedCalls::ShotgunFire_sub_140217FF0(actorData, 0, 0);
		backslide.pendingFire = false;
	}
	// Resetting stuff
	else if (actorData.action != SHOTGUN_POINT_BLANK) {
		actorData.motionArchives[MOTION_GROUP_DANTE::GUNSLINGER_SHOTGUN] = File_staticFiles[pl000_00_19];
		CrimsonPatches::ToggleKillPointBlankCCEffects(false);
		backslide.performing = false;
		backslide.pendingFire = false;
	}

	// Buffering logic
	if (backslide.performing && actionTimer > 0.5f && actionTimer < 0.83f) {
		policyMelee = BUFFER;
		policyStyle = BUFFER;

		if (CanQueueMeleeAttack(actorData) && (gamepad.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) &&
			(GetNextMeleeAction(actorData, actorData) > 0)) {
			SetNextMeleeAction(actorData, actorData);
		}
		else if (CanQueueStyleAction(actorData) && (gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) &&
			(GetNextStyleAction(actorData, actorData) > 0)) {
			SetNextStyleAction(actorData, actorData);
		}
	}
	else if (backslide.performing && actionTimer >= 0.83f && actorData.bufferedAction != 0) {
		policyMelee = EXECUTE;
		policyStyle = EXECUTE;
	}
}

void GroundTrickFlagSet(byte8* actorBaseAddr) {
    // Works in tandem with DanteTrickAlterations Detour in CrimsonDetours (requirement)
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	if (!IsActiveCharacterActor(actorData)) return;
	
	auto playerIndex = actorData.newPlayerIndex;
	auto& playerData = GetPlayerData(playerIndex);
	auto entityIndex = actorData.newEntityIndex; 
    auto& newActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, entityIndex);
	
	if (actorData.character != CHARACTER::DANTE) return;

    if (actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_AIR_TRICK && IsBackToForward(actorData)) {
		if (!(activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::TRICKSTER_MODDED_MOVES])) return;
        ConsumeBackToForward(actorData);
        actorData.eventData[0].event = ACTOR_EVENT::TRICKSTER_GROUND_TRICK; // set g. trick flag for the detour
        newActorData.visibility = 2; // hide dante's model
    }

    if (actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_GROUND_TRICK) { // guarantee attack buffer will come through
        auto& policyMelee = actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::MELEE_ATTACK];
		auto& policySword = actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::SWORDMASTER_GUNSLINGER];
        policyMelee = NEXT_ACTION_REQUEST_POLICY::BUFFER;
		policySword = NEXT_ACTION_REQUEST_POLICY::BUFFER; 
        //actorData.state &= ~STATE::BUSY;
    }

    if (actorData.eventData[0].event == ACTOR_EVENT::LANDING) {
        actorData.verticalPull = -150.0f;
		auto& policyMelee = actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::MELEE_ATTACK];
		auto& policySword = actorData.nextActionRequestPolicy[NEXT_ACTION_REQUEST_POLICY::SWORDMASTER_GUNSLINGER];
		policyMelee = NEXT_ACTION_REQUEST_POLICY::BUFFER;
		policySword = NEXT_ACTION_REQUEST_POLICY::BUFFER;

        if (actorData.state & STATE::ON_FLOOR) {
			policyMelee = NEXT_ACTION_REQUEST_POLICY::EXECUTE;
			policySword = NEXT_ACTION_REQUEST_POLICY::EXECUTE;
			actorData.permissions = 3080; // This is a softer version of Reset Permissions.
			actorData.state &= ~STATE::BUSY;
        }
    }

    if (actorData.newEntityIndex == 1 && !actorData.doppelganger) return; // visibility set with doppel fix

    // Unhide Dante once the ground trick is complete (event transitions away from TRICKSTER_GROUND_TRICK).
    // Previously only checked LANDING/STAGGER/ATTACK, but the event can change to other values
    // (e.g. NONE/idle, JUMP) leaving Dante permanently invisible.
    if (newActorData.visibility == 2 && actorData.eventData[0].event != ACTOR_EVENT::TRICKSTER_GROUND_TRICK) {
        newActorData.visibility = 0; // unhide
    }
}
void TeleportToPlayer(PlayerActorData& actorData, PlayerActorData& targetData) {
	if (!actorData || !targetData) {
		return;
	}
	
	auto TeleportToLeftOfMain = [&](float offsetDist = 150.0f) {
		float mainAngle = targetData.rotation * (3.14159265f / 32768.0f);
		actorData.position.x = targetData.position.x + (-std::cos(mainAngle) * offsetDist);
		actorData.position.y = targetData.position.y + 50.0f;
		actorData.position.z = targetData.position.z + (std::sin(mainAngle) * offsetDist);
		};

	if (actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_AIR_TRICK && actorData.recoverState[0] == 0x2 && actorData.character == CHARACTER::DANTE) {
		TeleportToLeftOfMain();
	}

	if (actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_AIR_TRICK && actorData.recoverState[0] == 0x3 && actorData.character == CHARACTER::DANTE) {
		actorData.position.y = targetData.position.y;
	}

	if (actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_AIR_TRICK && actorData.recoverState[0] == 0x2 && actorData.character == CHARACTER::VERGIL) {
		TeleportToLeftOfMain();
	}

	if (actorData.eventData[0].event == ACTOR_EVENT::DARK_SLAYER_AIR_TRICK && actorData.recoverState[0] == 0x3 && actorData.character == CHARACTER::VERGIL) {
		actorData.position.y = targetData.position.y;
	}
}

void TeleportToPartyLeader(byte8* actorBaseAddr) {
	// Works in tandem with DanteTrickAlterations Detour in CrimsonDetours (requirement)
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	//if not the active character return
	if (!IsActiveCharacterActor(actorData)) return;
	//if not in arkham bob fight in singleplayer, return
	if (!(activeConfig.Actor.playerCount > 1)) return;
	auto playerIndex = actorData.newPlayerIndex;
	//if not the partner character, return
	if (playerIndex == 0) return;



	
	auto& playerData = GetPlayerData(playerIndex);
	//get mainPlayerData
	auto& mainPlayerData = GetPlayerData(0);
	auto entityIndex = actorData.newEntityIndex;
	auto& mainNewActorData = GetNewActorData(0, mainPlayerData.activeCharacterIndex, 0);
	if (!mainNewActorData.baseAddr) {
		return;
	}
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(mainNewActorData.baseAddr);
	auto& newActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, entityIndex);

	auto& gamepad = GetGamepad(actorData.newGamepad);
		if (actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_AIR_TRICK && (gamepad.buttons[0] & GAMEPAD::START) !=0) {
			TeleportToPlayer(actorData, mainActorData);
			//newActorData.visibility = 2; // hide dante's model
		}

		uint8 vergilNeutralTrickEvent = activeCrimsonGameplay.Gameplay.Vergil.trickUpNoLockOn ? 
			ACTOR_EVENT::DARK_SLAYER_TRICK_UP : ACTOR_EVENT::DARK_SLAYER_AIR_TRICK;

		if (actorData.eventData[0].event == vergilNeutralTrickEvent && (gamepad.buttons[0] & GAMEPAD::START) != 0) {
			TeleportToPlayer(actorData, mainActorData);
			//newActorData.visibility = 2; // hide dante's model
		}

	//bool storeevent = false;
	//if (actorData.eventData[0].event == ACTOR_EVENT::PARTNER_TELEPORT)
	//{
	//	if(actorData.character == CHARACTER::DANTE)
	//		actorData.eventData[0].event = ACTOR_EVENT::TRICKSTER_AIR_TRICK;
	//	if (actorData.character == CHARACTER::VERGIL)
	//		actorData.eventData[0].event = ACTOR_EVENT::DARK_SLAYER_AIR_TRICK;
	//	storeevent = true;
	//}

	//if (storeevent) {
	//	
	//	actorData.eventData[0].event = ACTOR_EVENT::PARTNER_TELEPORT;
	//}
		
}

void BoBPartnerTeleport(byte8* actorBaseAddr) {
	// Works in tandem with DanteTrickAlterations Detour in CrimsonDetours (requirement)
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	//if not the active character return
	if (!IsActiveCharacterActor(actorData)) return;
	//if not in arkham bob fight in singleplayer, return
	if (!(activeConfig.Actor.playerCount == 1 && arkhamFightData.fightActive)) return;
	auto playerIndex = actorData.newPlayerIndex;
	//if not the partner character, return
	if (playerIndex != 1) return;
	
	auto& playerData = GetPlayerData(playerIndex);
	//get mainPlayerData
	auto& mainPlayerData = GetPlayerData(0);
	auto entityIndex = actorData.newEntityIndex;
	auto& mainNewActorData = GetNewActorData(0, mainPlayerData.activeCharacterIndex, 0);
	if (!mainNewActorData.baseAddr) {
		return;
	}
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(mainNewActorData.baseAddr);
	auto& newActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, entityIndex);

	TeleportToPlayer(actorData, mainActorData);
}

void CharSwitchTeleportController(byte8* actorBaseAddr) {
	// When a character switch happens, the incoming character (B) does an Air Trick
	// to teleport to the previous character's (A) location.
	// Runs once per frame (frame-guarded) and iterates all players so that
	// pending teleports are never missed due to per-actor loop ordering.

	old_for_all(uint8, playerIndex, PLAYER_COUNT) {
		auto& playerData = GetPlayerData(playerIndex);

		// Check main entity
		{
			auto& tpData = crimsonPlayer[playerIndex].charSwitchTeleport;
			if (tpData.pending) {
				auto& newActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
				if (newActorData.baseAddr) {
					auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

					if (!tpData.setupDone) {
						// Store air counts BEFORE triggering the trick.
						// The trick will consume mobility counts (trickUp, airTrick, etc.);
						// we capture the fresh values now so they can be restored after reset.
						if (actorData.character == CHARACTER::DANTE) {
							StoreAirCounts(newActorData.baseAddr);
						} else if (actorData.character == CHARACTER::VERGIL) {
							StoreAirCountsVergil(newActorData.baseAddr);
						}

						// Position the incoming character near the target
						actorData.position.x = tpData.targetX + 100.0f;
						actorData.position.y = tpData.targetY + 50.0f;
						actorData.position.z = tpData.targetZ;

						// Trigger Air Trick based on character.
						// If the outgoing character was grounded, Dante uses Ground Trick
						// (tricks into the ground) instead of the normal Air Trick.
						if (actorData.character == CHARACTER::DANTE) {
							actorData.action = ACTION_DANTE::TRICKSTER_AIR_TRICK;
							CrimsonReversedCalls::TriggerCPlayerEvent_sub_1401E0800(
								(uintptr_t)newActorData.baseAddr, ACTOR_EVENT::TRICKSTER_AIR_TRICK, 0, 0);
							if (tpData.outgoingWasGrounded) {
								actorData.eventData[0].event = ACTOR_EVENT::TRICKSTER_GROUND_TRICK;
								newActorData.visibility = 2;
							}
						}
						else if (actorData.character == CHARACTER::VERGIL) {
							actorData.action = ACTION_VERGIL::DARK_SLAYER_AIR_TRICK;
							CrimsonReversedCalls::TriggerCPlayerEvent_sub_1401E0800(
								(uintptr_t)newActorData.baseAddr, ACTOR_EVENT::DARK_SLAYER_AIR_TRICK, 0, 0);
						}

						// Reset permissions after the trick so the character can act immediately.
						actorData.permissions = 3080;
						actorData.state &= ~STATE::BUSY;
						
						// Restore air counts that were stored before the trick started.
						if (actorData.character == CHARACTER::DANTE) {
							std::thread t(AirCancelCountsTracker, newActorData.baseAddr);
							t.detach();
						} else if (actorData.character == CHARACTER::VERGIL) {
							std::thread t(AirCancelCountsTrackerVergil, newActorData.baseAddr);
							t.detach();
						}

						tpData.setupDone = true;

					} else {
						// Snap position to exact target every frame while trick is active
						actorData.position.x = tpData.targetX;
						actorData.position.y = tpData.targetY;
						actorData.position.z = tpData.targetZ;

						// Clear pending once the trick event is no longer active.
						uint32 ev = actorData.eventData[0].event;
						bool inTrickEvent = (ev == ACTOR_EVENT::TRICKSTER_AIR_TRICK
							|| ev == ACTOR_EVENT::DARK_SLAYER_AIR_TRICK
							|| ev == ACTOR_EVENT::TRICKSTER_GROUND_TRICK
							|| ev == ACTOR_EVENT::LANDING);

						// Transfer horizontal inertia from the outgoing character.
						if (tpData.hasStoredInertia && inTrickEvent) {
							actorData.horizontalPull = tpData.storedHorizontalPull;
							actorData.horizontalPullMultiplier = tpData.storedHorizontalPullMultiplier;
							actorData.inertiaRotation = tpData.storedInertiaRotation;
						}

						if (!inTrickEvent) {
							tpData.pending = false;
						}
					}
				}
			}
		}
	}
}

bool HasFastShotgunCharge(const PlayerActorData& actorData) {
	if (actorData.character != CHARACTER::DANTE) {
		return false;
	}
	const bool actorEnabled = activeConfig.Actor.enable;
	const uint8* weapons = actorEnabled ? actorData.newWeapons : actorData.weapons;
	const size_t weaponCount = actorEnabled
		? std::size(actorData.newWeapons)
		: std::size(actorData.weapons);

	return activeCrimsonGameplay.Gameplay.Dante.chargedShotgunLaunches &&
		actorData.rangedWeaponIndex < weaponCount &&
		weapons[actorData.rangedWeaponIndex] == WEAPON::SHOTGUN;
}

void SyncShotgunChargeFlash(CEfcPub_t* pub) {
	if (!pub || (pub->kind != 0x19 && pub->kind != 0x6B) ||
		!pub->owner || !HasFastShotgunCharge(*pub->owner)) {
		return;
	}
	if ((pub->owner->inputData[7].flags[5] & 1) == 0) {
		return;
	}
	CValue_t* effect = pub->firstEffect;
	if (!effect || effect->group != 3 || effect->index != 0x15B || !effect->dataRecord ||
		effect->state != 1) {
		return;
	}
	// Second child is the visible flash; native ticks it on a strict elapsed > delay, so land just past it
	int16 delayFrames = 0;
	std::memcpy(&delayFrames, static_cast<const uint8*>(effect->dataRecord) + 0x34, sizeof(delayFrames));
	const float delay = static_cast<float>(delayFrames);
	if (effect->elapsed <= delay) {
		effect->elapsed = std::nextafter(delay, std::numeric_limits<float>::infinity());
	}
}

} // namespace CrimsonGameplay

