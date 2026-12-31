#include "CrimsonCameraController.hpp"
#include "Utility/Detour.hpp"
#include "../Core/Core.hpp"
#include <memory>
#include <array>
#include <algorithm>
#include <cmath>
#include "imgui.h"
#include <cassert>
#include "Vars.hpp"
#include "CrimsonConfig.hpp"
#include "CrimsonPatches.hpp"
#include "CrimsonSharedCam.hpp"
#include "Config.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonSplitscreen.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonMouseCamera.hpp"
#include "DMC3Input.hpp"
#include "Global.hpp"

static std::unique_ptr<Utility::Detour_t> cameraControllerConstructionHook;
static std::unique_ptr<Utility::Detour_t> cameraWallCheckHook;
static std::unique_ptr<Utility::Detour_t> cameraSweepEyeHook;
static std::unique_ptr<Utility::Detour_t> cameraSwitchAccessHook;
static constexpr auto CTRL_PROC_OFFSET() { return 0x23EEF0; }
static constexpr auto CAM_SWITCH_OFFSET() { return 0x055880; }
static constexpr auto CAM_WALL_OFFSET() { return 0x2CD340; }
static constexpr auto CAM_SWEEP_EYE_OFFSET() { return 0x0567E0; }
static constexpr auto COLLISION_SET_LAYER_OFFSET() { return 0x05EBC0; }
static constexpr auto COLLISION_SLIDE_OFFSET() { return 0x0601E0; }

static bool s_cameraEnable{ true };


//this variable is to be removed
static bool s_cameraEnableOld{ true };

static bool s_tpsException{ false };

static PlayerActorData* GetPlayerActor() {
	const auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool || !pool[3]) {
		return nullptr;
	}
	return reinterpret_cast<PlayerActorData*>(pool[3]);
}

static bool IsGameplayActive() {
	return InGame() && !InCutscene() && !g_inGameCutscene && !g_inGUIPause;
}

static bool HasGameplayInput(PlayerActorData& actor) {
	if (GetActorLeftStickRadius(actor) >= LEFT_STICK_DEADZONE) {
		return true;
	}
	auto& pad = GetGamepad(actor.newGamepad);
	const uint32 actions = GetBinding(BINDING::MELEE_ATTACK)
		| GetBinding(BINDING::JUMP)
		| GetBinding(BINDING::STYLE_ACTION)
		| GetBinding(BINDING::SHOOT)
		| GetBinding(BINDING::DEVIL_TRIGGER)
		| GetBinding(BINDING::TAUNT)
		| GetBinding(BINDING::LOCK_ON);
	return (static_cast<uint32>(pad.buttons[0]) & actions) != 0;
}

struct RoomEntryPitch {
	CameraData* camera = nullptr;
	float startOffset = 0.0f;
	float offset = 0.0f;
	float elapsed = 0.0f;
	double lastUpdate = 0.0;
	bool released = false;
};
static RoomEntryPitch s_roomEntryPitch;

struct RoomEntryFront {
	CameraData* camera = nullptr;
	bool seeded = false;
};
static RoomEntryFront s_roomEntryFront;

namespace CrimsonCameraController {
	uint32 g_currentCameraIndex = 0;
	uint32 g_currentCameraType = 0;
	static CAMERA_UPDATE_TYPE s_updateStatus{ ON_THIRD_PERSON };
	/// <summary>
	/// The function that determines whether the third person camera should have an exception.
	/// Controls logic for ANY exception. (or it will, we'll worry about the boss stuff later).
	/// If you want to toggle TPS off for something, PUT THE LOGIC HERE. DON'T PUT IT ANYWHERE ELSE.
	/// ESPECIALLY DON'T TRY TO TURN OFF THE TPS CAMERA IN THE GUI.
	/// </summary>
	/// <returns>true if we should ignore forced TPS cam at time of function call</returns>
	bool CheckInternalException() {

		//get event & nextevent
		auto pool_10298 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
		if (!pool_10298 || !pool_10298[8]) {
			return false;
		}
		auto& eventData = *reinterpret_cast<EventData*>(pool_10298[8]);

		auto pool_12959 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
		if (!pool_12959 || !pool_12959[12]) {
			return false;
		}
		auto& nextEventData = *reinterpret_cast<NextEventData*>(pool_12959[12]);

		auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);



		bool exceptions = ((false

			//MISSION 1:
			
			//MISSION 2:

			//MISSION 3:
			//|| (eventData.room == ROOM::SLUM_66_AVENUE)
			//CERBERUS
			|| (eventData.room == ROOM::ICE_GUARDIANS_CHAMBER && sessionData.mission == 3)
			//MISSION 4:
			//|| (eventData.room == ROOM::CHAMBER_OF_ECHOES
			//fun little angle when you enter this room for the first time
			|| (eventData.room == ROOM::SILENCE_STATUARY && CrimsonCameraController::g_currentCameraIndex == 1)
			//GIGAPEDE
			|| (eventData.room == ROOM::GIANTWALKER_CHAMBER && sessionData.mission == 4)
			|| (eventData.room == ROOM::INCANDESCENT_SPACE && CrimsonCameraController::g_currentCameraIndex == 1)
			//MISSION 5:
			//JESTER 1
			|| (eventData.room == ROOM::DEMON_CLOWN_CHAMBER && sessionData.mission == 5)
			//AGNI RUDRA
			|| (eventData.room == ROOM::FIRESTORM_CHAMBER && sessionData.mission == 5)
			//MISSION 6:
			
			//MISSION 7:
			
			//Elevator
			|| (eventData.room == ROOM::CHAMBER_OF_ECHOES && CrimsonCameraController::g_currentCameraIndex == 26)
			|| (eventData.room == ROOM::CHAMBER_OF_ECHOES && CrimsonCameraController::g_currentCameraIndex == 23)

			//camera kinda cramped
			|| (sessionData.mission == 7 && eventData.room == ROOM::CURSED_SKULL_CHAMBER && CrimsonCameraController::g_currentCameraIndex == 0)
			//vergil approach
			|| (sessionData.mission == 7 && eventData.room == ROOM::MOONLIGHT_MILE)
			|| (sessionData.mission == 7 && eventData.room == ROOM::PEAK_OF_DARKNESS)
			//VERGIL 1
			|| (sessionData.mission == 7 && eventData.room == ROOM::PEAK_OF_DARKNESS_2)
			
			//MISSION 8:
			//half covered up shop statue in leviathan, might prevent people missing it idk
			|| (eventData.room == ROOM::LEVIATHANS_INTESTINES && CrimsonCameraController::g_currentCameraIndex == 2)
			
			//pre-fight boss room.
			//Camera goes back to third person after moving around a bit once the bossfight starts! Kinda jarring but maybe ok?
			|| (eventData.room == ROOM::LEVIATHANS_HEARTCORE && CrimsonCameraController::g_currentCameraIndex == 0)
			|| (eventData.room == ROOM::LEVIATHANS_HEARTCORE && CrimsonCameraController::g_currentCameraIndex == 1)
			//LEVIATHAN HEARTCORE:
			|| (eventData.room == ROOM::LEVIATHANS_HEARTCORE)
			
			//gigapede chase 1
			|| (eventData.room == ROOM::LEVIATHANS_INTESTINES_2)
			//gigapede chase 2
			|| (eventData.room == ROOM::LEVIATHANS_INTESTINES_5)

			//half covered up shop statue in leviathan, might prevent people missing it idk (dark mode)
			|| (eventData.room == ROOM::LEVIATHANS_INTESTINES_6 && CrimsonCameraController::g_currentCameraIndex == 2)
			//MISSION 9:
			//laser puzzle gets fixed cam in mission
			|| eventData.room == ROOM::SUBTERRANEAN_GARDEN && CrimsonCameraController::g_currentCameraIndex == 2)
			//lake room (camera highlights progression + free cam gets stuck on a wall trying to reach a secret area
			//Weird behavior entering lake from the caverns where entire room is fixed cam.
			// Might be due to the fact that the room is just loading in?
			|| (eventData.room == ROOM::SUBTERRANEAN_LAKE && CrimsonCameraController::g_currentCameraIndex == 0)
			|| (eventData.room == ROOM::SUBTERRANEAN_LAKE && CrimsonCameraController::g_currentCameraIndex == 5)
			|| (eventData.room == ROOM::SUBTERRANEAN_LAKE && CrimsonCameraController::g_currentCameraIndex == 11)
			//added to make some platforming less goofy
			|| (eventData.room == ROOM::SUBTERRANEAN_LAKE && CrimsonCameraController::g_currentCameraIndex == 2)
			
			//NEVAN
			|| (eventData.room == ROOM::SUNKEN_OPERA_HOUSE && sessionData.mission == 9)
			// || evaluateRoomCameraException(sessionData, eventData, nextEventData, ROOM::SUNKEN_OPERA_HOUSE, 9, 0)
			//MISSION 10:
			//this should only happen in position 2 on the other side of the cave where you collect the m10 mask
			|| (eventData.room == ROOM::LIMESTONE_CAVERN && CrimsonCameraController::g_currentCameraIndex == 6)
			|| (eventData.room == ROOM::LIMESTONE_CAVERN && CrimsonCameraController::g_currentCameraIndex == 8)

			//MISSION 11:
			// This room has a weird puzzle. 
			//|| (eventData.room == ROOM::ALTAR_OF_EVIL)
			//room edges.
			|| (eventData.room == ROOM::ALTAR_OF_EVIL && CrimsonCameraController::g_currentCameraIndex == 7)
			|| (eventData.room == ROOM::ALTAR_OF_EVIL && CrimsonCameraController::g_currentCameraIndex == 8)
			//hey break this wall dumbass
			|| (sessionData.mission == 11 && eventData.room == ROOM::ALTAR_OF_EVIL && CrimsonCameraController::g_currentCameraIndex == 16)
			//Platform 1 of the train with the agni rudra adjudicator.
			//|| (eventData.room == ROOM::TEMPERANCE_WAGON_2)

			//I love hifi rush!
			|| (eventData.room == ROOM::TEMPERANCE_WAGON)
			//Beowulf approach (but only for m11 because you need to leave in a hurry)
			|| (sessionData.mission == 11 && eventData.room == ROOM::TEMPERANCE_WAGON_3 && CrimsonCameraController::g_currentCameraIndex == 0)
			|| (sessionData.mission == 11 && eventData.room == ROOM::TEMPERANCE_WAGON_3 && CrimsonCameraController::g_currentCameraIndex == 2)
			//BEOWULF:
			|| (sessionData.mission == 12 && eventData.room == ROOM::TORTURE_CHAMBER)
			//MISSION 12:
			// 218 spiral corridor camera index 0
			|| (eventData.room == ROOM::SPIRAL_CORRIDOR && CrimsonCameraController::g_currentCameraIndex == 0)

			//JESTER 2 GOES HERE
			|| (sessionData.mission == 12 && eventData.room == ROOM::DEMON_CLOWN_CHAMBER)
			//GERYON
			|| (sessionData.mission == 12 && eventData.room == ROOM::UNDERGROUND_ARENA)
			//MISSION 13:
			//230 spiral staircase camera index 0
			|| (eventData.room == ROOM::SPIRAL_STAIRCASE && CrimsonCameraController::g_currentCameraIndex == 0)
			//233 laser puzzle camera index 0
			//but only for this mission bc we come back here later
			|| (sessionData.mission == 13 && eventData.room == ROOM::VESTIBULE && CrimsonCameraController::g_currentCameraIndex == 0)
			//hidden room
			|| (sessionData.mission == 13 && eventData.room == ROOM::VESTIBULE && CrimsonCameraController::g_currentCameraIndex == 2)
			|| (sessionData.mission == 13 && eventData.room == ROOM::LAIR_OF_JUDGEMENT && CrimsonCameraController::g_currentCameraIndex == 2)
			//MISSION 14:
			//back to the lake, we might want to indicate you can go behind the elevator so you can pick up spiral.
			|| (eventData.room == ROOM::SUBTERRAN_LAKE && CrimsonCameraController::g_currentCameraIndex == 0)
			//its honestly harder to see in this room with TPS.
			|| (eventData.room == ROOM::TOP_OBSIDIAN_PATH)
			
			//|| (eventData.room == ROOM::SUBTERRAN_LAKE && CrimsonCameraController::g_currentCameraIndex == 0)
			//MISSION 15:
			//there's one of those red orb crystals up there and you'll never see it unless the camera indicates it.
			|| (eventData.room == ROOM::FORBIDDEN_LAND_FRONT && CrimsonCameraController::g_currentCameraIndex == 0)
			
			//whoever decided you needed to go through this room sideways should go to hell
			|| (eventData.room == ROOM::ROUNDED_PATHWAY_4 && CrimsonCameraController::g_currentCameraIndex == 2)
			|| (eventData.room == ROOM::ROUNDED_PATHWAY_4 && CrimsonCameraController::g_currentCameraIndex == 4)
			//cool view
			|| (eventData.room == ROOM::TOP_SUBTERRIA_LACK && CrimsonCameraController::g_currentCameraIndex == 1)
			//thing you can get stuck on again
			|| (eventData.room == ROOM::TOP_SUBTERRIA_LACK && CrimsonCameraController::g_currentCameraIndex == 0)
			//blorb hint
			|| (sessionData.mission == 15 && eventData.room == ROOM::ALTAR_OF_EVIL_PATHWAY && CrimsonCameraController::g_currentCameraIndex == 0)
			|| (sessionData.mission == 15 && eventData.room == ROOM::ALTAR_OF_EVIL_PATHWAY && CrimsonCameraController::g_currentCameraIndex == 2)
			//elevator ride up
			|| (sessionData.mission == 15 && eventData.room == ROOM::DEVILSPROUT_LIFT && CrimsonCameraController::g_currentCameraIndex == 2)
			//MISSION 16:
			//LADY
			|| (sessionData.mission == 16 && eventData.room == ROOM::THE_DIVINE_LIBRARY)
			//MISSION 17:
			//cool view at start
			|| (eventData.room == ROOM::THE_DARK_CORRIDOR_2 && CrimsonCameraController::g_currentCameraIndex == 2)
			|| (eventData.room == ROOM::TRIAL_OF_SKILL_2 && CrimsonCameraController::g_currentCameraIndex == 1)
			//JESTER 3
			|| (sessionData.mission == 17 && eventData.room == ROOM::DEMON_CLOWN_CHAMBER_3)
			//jump pad outside tower
			|| (eventData.room == ROOM::PITCH_BLACK_VOID_2 && CrimsonCameraController::g_currentCameraIndex == 1)
			//moonlight mile happens again
			|| (sessionData.mission == 17 && eventData.room == ROOM::MOONLIGHT_MILE)
			|| (sessionData.mission == 17 && eventData.room == ROOM::DARK_PACT_CHAMBER)
			//doppelganger fight
			|| (sessionData.mission == 17 && eventData.room == ROOM::APPARITION_INCARNATE)
			
			//MISSION 18:
			//intro room has some cool cameras
			// || (sessionData.mission == 18 && eventData.room == ROOM::UNSACRED_HELLGATE) // Experimenting with taking this off, I like the freedom of looking around this area. - Berth
			//feet (cam 0 only, bc we have to fight fallen in this room and we don't need to make that harder than it already is)
			|| (sessionData.mission == 18 && eventData.room == ROOM::ROAD_TO_DESPAIR && CrimsonCameraController::g_currentCameraIndex == 0)
			
			//OK. So in all seriousness. We could *try* and do something where we make each individual camera in the room a player tracker 
			// and see if it will orient properly, but like
			// it'd defeat the purpose of this room.
			//anyway exception given to the boss rush room because the camera is like that.
			|| (eventData.room == ROOM::LOST_SOULS_NIRVANA)
			//I am gigapeding out
			|| (sessionData.mission == 18 && eventData.room == ROOM::GIANTWALKER_REBORN)
			|| (sessionData.mission == 18 && eventData.room == ROOM::ICE_GUARDIAN_REBORN)
			|| (sessionData.mission == 18 && eventData.room == ROOM::FIRESTORM_REBORN)
			|| (sessionData.mission == 18 && eventData.room == ROOM::LIGHTNING_WITCH_REBORN)
			|| (sessionData.mission == 18 && eventData.room == ROOM::LIGHTBEAST_REBORN)
			|| (sessionData.mission == 18 && eventData.room == ROOM::TIMESTEED_REBORN)
			|| (sessionData.mission == 18 && eventData.room == ROOM::FIRESTORM_REBORN)
			|| (sessionData.mission == 18 && eventData.room == ROOM::DEATHVOID_REBORN)
			|| (sessionData.mission == 18 && eventData.room == ROOM::EVIL_GOD_BEAST_REBORN)
			//MISSION 19:
			//approach to arkham
			|| (eventData.room == ROOM::END_OF_THE_LINE)

			|| (sessionData.mission == 19 && eventData.room == ROOM::FORBIDDEN_NIRVANA_2)
			//MISSION 20:
			|| (eventData.room == ROOM::UNSACRED_HELLGATE_2)
			//It's literally the vergil fight

			//I HATE GIGAPEDE
			|| (sessionData.mission == MISSION::BLOODY_PALACE && eventData.room == ROOM::BLOODY_PALACE_BOSS_2)
			);
		return exceptions && activeConfig.Actor.playerCount <= 1;
	}

	/// <summary>
	/// This is basically a glorified wrapper for simplifying the camera change logic.
	/// It uses 3 variables:
	/// activeCrimsonConfig.Camera.thirdPersonCamera, the state of the TPS mod in gui
	/// s_cameraEnable, whether this file is currently forcing the TPS camera
	/// and s_tpsException, whether something in game is overriding the TPS preferences to make the camera fixed
	/// 
	/// and returns an enum value which corresponds to 1 of 4 behaviors in the sub_140055880 function.
	/// 
	/// THIS LOGIC IS NOT WHERE YOU SHOULD EDIT SPECIAL CONDITIONS FOR OVERRIDING TPS. 
	/// THOSE SHOULD BE DONE IN CheckInternalException function above.
	/// Thank you. -Hitch
	/// </summary>
	/// <returns></returns>
	CAMERA_UPDATE_TYPE UpdateCrimsonCameraState() {

		//get the TPS camera gui state
		auto& cameraConfig = activeCrimsonConfig.Camera;

		// The multiplayer shared camera frames every player itself, so it can never fall back to a room camera.
		const bool thirdPersonWanted = cameraConfig.thirdPersonCamera || CrimsonSharedCam::NeedsThirdPerson();

		//if TPS is off, we're either turning the camera off or it's already off.
		if (!thirdPersonWanted){
			// TPS disabled, pending entry holds no longer apply.
			s_roomEntryPitch = {};
			s_roomEntryFront = {};

			if (!s_cameraEnable) {
				return CAMERA_UPDATE_TYPE::ON_FIXED;
			}

			//tps just turned off in options
			if (s_cameraEnable) {
				s_cameraEnable = false;
				return CAMERA_UPDATE_TYPE::THIRD_PERSON_TO_FIXED;
			}
		}

		//from this point, we are dealing with scenarios where the third person camera is wanted
		else {
			//this variable will have a value of true whenever we want to override third person camera without turning the mod off.
			s_tpsException = CheckInternalException();
			//if internal camera is enabled at this point, we know that we're either maintaining TPS or about to turn it off bc of exception. 
			if (s_cameraEnable) {
				//turning off bc of exception
				if (s_tpsException) {
					s_cameraEnable = false;
					return CAMERA_UPDATE_TYPE::THIRD_PERSON_TO_FIXED;
				}
				//maintaining tps camera on
				else {
					return CAMERA_UPDATE_TYPE::ON_THIRD_PERSON;
				}
			}
			//if internal camera disabled, we're either keeping it off due to an exception or about to turn it on. 
			else {
				//keeping TPS off due to exception
				if (s_tpsException) {
					return CAMERA_UPDATE_TYPE::ON_FIXED;
				}

				//no exception, about to turn on third person camera again.
				else {
					s_cameraEnable = true;
					return CAMERA_UPDATE_TYPE::FIXED_TO_THIRD_PERSON;
				}
			}
		}

		Log("Third Person Camera UpdateCrimsonCameraState() function broke horribly! invalid return!");
		//THIS SHOULD NEVER CALL
		return CAMERA_UPDATE_TYPE::ON_FIXED;
	}



}



uint32 SUBTERRANEAN_LAKECamNum = 13;
/// <summary>
/// A detour that occurs on the Camera change function.
/// This function is called when the game wants to update the current camera being used.
/// By adjusting the properties of CameraSwitchArrayData, we can change how cameras in the room behave,
/// or outright prevent the game from using any of them and forcing the game to use the default third person camera.
/// </summary>
/// <param name="cameraSwitchArrayDataAddress">ingame address of the CameraSwitchArrayData data type.</param>
/// <param name="a2">unknown</param>
/// <returns></returns>
static uintptr_t __fastcall sub_140055880(int64_t cameraSwitchArrayDataAddress, char a2) {
	typedef int64_t(__fastcall* sub_140055880)(int64_t, char);
	auto& cameraConfig = activeCrimsonConfig.Camera;

	uintptr_t trampoline_raw = cameraSwitchAccessHook->GetTrampoline();
	sub_140055880 trampoline = (sub_140055880)trampoline_raw;

	uintptr_t res; //will store function result when we calculate it

	//getting the camera switch info
	auto& cameraswitchInfo = *reinterpret_cast<CameraSwitchArrayData*>(cameraSwitchArrayDataAddress);

	//store the current index and type for the debug cam.
	CrimsonCameraController::g_currentCameraIndex = cameraswitchInfo.currentCamIndex;
	//only access the camera type if we have a valid camera index.
	if (CrimsonCameraController::g_currentCameraIndex != 255) {
		//we need to multiply the index by 4 to get the actual camera. 
		CrimsonCameraController::g_currentCameraType = cameraswitchInfo.switches[cameraswitchInfo.currentCamIndex * 4]->type;
	}
	//if camera index is 255 then perform vanilla behavior and bail.
	else {
		res = trampoline(cameraSwitchArrayDataAddress, a2);
		return res;
	}

	//Past this point, the camera is trying to change to valid camera.
	//That unfortunately means it's now our problem.

	/*
	Explaining what I'm doing here.
	The idea is simple: siyan figured out we could force the first person cam by saying that every attempt to transition to fixed cam was invalid.
	This worked but broke when trying to re-enable freecam. Once the game had fround a valid fixed cam, 
	it would no longer default to the third person camera it used when it couldn't find anything else.
	However, it wouldn't transition to any new fixed cameras either, so it would just be stuck on the current camera as you moved further and further away.
	To resolve this, we can access the new cam the game is trying to switch to, and make that a first person camera. 
	This works, but now we've permanently made that camera third person instead of fixed. Not good.
	So, let's try changing the camera type, running the camera switch function, then changing the camera type back
	*/


	//first we evaluate what behavior we want.

	CrimsonCameraController::s_updateStatus = CrimsonCameraController::UpdateCrimsonCameraState();

	//Then we perform one of four behaviors. 
	//First 2 should just be vanilla behavior,
	//third one makes the camera index invalid so the controller can't try swapping to a new camera, 
	//the fourth one is the complicated one and restores TPS mid room.
	switch (CrimsonCameraController::s_updateStatus) {
		//vanilla behavior, no changes required.
		case CrimsonCameraController::CAMERA_UPDATE_TYPE::ON_FIXED:
		case CrimsonCameraController::CAMERA_UPDATE_TYPE::THIRD_PERSON_TO_FIXED:
			res = trampoline(cameraSwitchArrayDataAddress, a2);
			break;

		//This scenario is used when TPS is already on. We just maintain the invalid camera pointer like so.
		case CrimsonCameraController::CAMERA_UPDATE_TYPE::ON_THIRD_PERSON:
			cameraswitchInfo.currentCamIndex = 255;
			res = trampoline(cameraSwitchArrayDataAddress, a2);
			break;

		//if camera was just turned on and there's a valid camera ID we're trying to swap to,
		case CrimsonCameraController::CAMERA_UPDATE_TYPE::FIXED_TO_THIRD_PERSON:
			//we make the new camera we're switching to third person.
			{
				CameraSwitchData* entry = cameraswitchInfo.switches[cameraswitchInfo.currentCamIndex * 4];
				const uint8 originalType = entry->type;
				// At room entry vanilla already placed the camera, type 5 keeps its pose.
				// Pending entry pitch/front also needs the pose kept across a switch.
				const uintptr_t playerCamera = cameraswitchInfo.playerCamera;
				const bool entryPending = playerCamera != 0
					&& (reinterpret_cast<uintptr_t>(s_roomEntryPitch.camera) == playerCamera
						|| reinterpret_cast<uintptr_t>(s_roomEntryFront.camera) == playerCamera);
				const bool keepPose = a2 == 0
					&& playerCamera != 0
					&& playerCamera == cameraswitchInfo.currentCamera
					&& (cameraswitchInfo.prevCamIndex == 0xFF || entryPending);

				entry->type = keepPose ? CAMERA_TYPE::THIRD_PERSON_KEEP_POSE : CAMERA_TYPE::THIRD_PERSON;
				res = trampoline(cameraSwitchArrayDataAddress, a2);
				entry->type = originalType;
			}
			break;

		//should literally never call
		default:
			Log("Third Person Camera sub_140055880 function broke horribly! invalid case state!");
			res = trampoline(cameraSwitchArrayDataAddress, a2);
			break;
	};

	//We're currently running into an issue where dante's direction doesn't update as the camera turns. I'm not sure why, so we're going to try and restore camera index
	//see if that helps
	cameraswitchInfo.currentCamIndex = CrimsonCameraController::g_currentCameraIndex;

	//return the result of the run function, and boom! Dynamic camera swap between TPS and Fixed.
	return res;
}

/// <summary>
/// Does logic for camera exceptions to handle intricacies of room transitions
/// </summary>
/// <param name="room">room the camera should be disabled in </param>
/// <param name="mission">mission the room should have the camera disabled for</param>
/// <param name="position">position you enter the room from that the camera should be disabled for</param>
/// <returns>true/false on tic depending on that camera exception</returns>
bool evaluateRoomCameraException(SessionData& sessionData, EventData& eventData, NextEventData& nextEventData, uint32 room, uint32 mission = 0, uint32 position = 0)
{
	////hackjob optimization 
	if (sessionData.mission != mission)
		return false;
	//technically all we need here is the nextEvent info. Make sure it matches and we're good.
	bool nextroom = (sessionData.mission == mission && nextEventData.room == room && nextEventData.position == position);
	return nextroom;
}

/// <summary>
/// This function is in the process of being phased out, it used to toggle tps patch based on room exceptions, 
/// but that logic is being moved to the detour above which is per camera.
/// </summary>
/// <param name="a1"></param>
/// <returns></returns>
static uintptr_t  __fastcall sub_14023EEF0(int64_t a1) {
	//new addition, only for scenario where the first part of this patch is removed
	//CrimsonPatches::ForceThirdPersonCamera(true);	
	typedef int64_t(__fastcall* sub_14023EEF0)(int64_t);
	uintptr_t trampoline_raw = cameraControllerConstructionHook->GetTrampoline();
	sub_14023EEF0 trampoline = (sub_14023EEF0)trampoline_raw;

	uintptr_t res = trampoline(a1);
	return res;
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

static bool __fastcall sub_1402CD340(int64_t a1, float *a2, int64_t a3) {
	typedef bool(__fastcall* sub_1402CD340)(int64_t,float*, int64_t);
	uintptr_t trampoline_raw = cameraWallCheckHook->GetTrampoline();
	sub_1402CD340 trampoline = (sub_1402CD340)trampoline_raw;

	bool res = trampoline(a1,a2,a3);
	static float accessed_floats[12] = { 0.0f,0.0f,0.0f,0.0f, 0.0f,0.0f, 0.0f,0.0f, 0.0f,0.0f, 0.0f,0.0f};
	for (int i = 0;i < 12;i++) {
		accessed_floats[i] = a2[i + 1];
	}

	//get the camera data
	CameraData* cameraData = GetSafeCameraData();
	if (!cameraData) {
		return res;
	}
	//metadata if we need it
	auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
	if (!pool_4449) return res;
	auto& cameraControlMetadata = *reinterpret_cast<CameraControlMetadata*>(pool_4449);
	//simple concept: drop distance the closer we get to the wall.
	if (res) {
		//cameraData->distance = cameraData->distance - 1.0f;
	}
	else {
		//cameraData->distance = cameraData->distance + 1.0f;
	};
	return res;
}

namespace CrimsonCameraController {
	WallPullInReadout g_wallPullIn;
}

// Per player view (splitscreen swaps the camera memory between players).
// The game derives next tick's eye from the eye it ends with, so the pulled-in eye must not be what it sees:
// freeEye is what vanilla would have ended with without walls, pulledEye is what the player sees.
struct WallPullInState {
	bool valid = false;
	bool touched = false;
	float freeEye[3] = {};
	float pulledEye[3] = {};
	bool limitValid = false;
	float limit = 0.0f;
	float clearTime = 0.0f;
	float lastFocus[3] = {};
	double lastTime = 0.0;
};
static WallPullInState s_wallPullIn[4];

static WallPullInState& WallPullInView() {
	return s_wallPullIn[(std::clamp)(CrimsonSplitscreen::CameraPlayer(), 0, 3)];
}

namespace CrimsonCameraController {
	uintptr_t RoomEntryCameraUpdate(CameraData* cameraData, float yaw, const EventData* eventData) {
		s_roomEntryPitch = {};
		s_roomEntryFront = {};
		if (!activeCrimsonConfig.Camera.thirdPersonCamera || CrimsonSharedCam::NeedsThirdPerson()) {
			return CrimsonReversedCalls::UpdateCamera_sub_140056F20(cameraData, yaw);
		}

		constexpr float pi = 3.1415926535f;
		const auto& session = *reinterpret_cast<const SessionData*>(appBaseAddr + 0xC8F250);
		const bool missionOneStart = session.mission == 1 && eventData->room == ROOM::DANTES_OFFICE;
		const bool heavenrise = eventData->room == ROOM::HEAVENRISE_CHAMBER;
		// Upward spawn pitch, only for these mission openings.
		const bool introPitch =
			(session.mission == 3 && eventData->room == ROOM::SLUM_66_AVENUE)
			|| (session.mission == 4 && eventData->room == ROOM::CHAMBER_OF_ECHOES);
		const PlayerActorData* actor = GetPlayerActor();
		yaw += pi;
		if (actor) {
			if (heavenrise) {
				// Native facing angle puts the camera in front.
				yaw = actor->facingAngle;
				if (!CrimsonSplitscreen::Enabled()) {
					s_roomEntryFront.camera = cameraData;
				}
			} else {
				const float actorYaw = actor->rotation * (2.0f * pi / 65536.0f);
				const bool behind = std::cos(yaw - actorYaw) < 0.0f;
				if (missionOneStart && !behind) {
					yaw += pi;
				}
			}
		} else if (missionOneStart || heavenrise) {
			yaw -= pi;
		}

		CrimsonPatches::ApplyPlayerCameraDistancePreset(*cameraData);
		CrimsonPatches::ApplyPlayerCameraTiltPreset(*cameraData);
		for (auto& state : s_wallPullIn) {
			state = {};
		}

		const float baseTilt = cameraData->tilt;
		if (introPitch && !CrimsonSplitscreen::Enabled()) {
			constexpr float entryTilt = -0.21f;
			const float offset = entryTilt - baseTilt;
			s_roomEntryPitch = { cameraData, offset, offset };
			cameraData->tilt = entryTilt;
		}

		const auto result = CrimsonReversedCalls::UpdateCamera_sub_140056F20(cameraData, yaw);
		cameraData->tilt = baseTilt;
		return result;
	}

	// Only checked while the native hold or one of the room entry states is up.
	bool HasRoomEntryCameraInput(const CameraData& camera) {
		const bool entryPending = s_roomEntryPitch.camera == &camera || s_roomEntryFront.camera == &camera;
		if (!camera.holdUntilTargetMoves && !entryPending) {
			return false;
		}
		if (!IsGameplayActive() || CrimsonSplitscreen::Enabled() || CrimsonSharedCam::NeedsThirdPerson()) {
			return false;
		}
		return CrimsonMouseCamera::HasOrbitInput(0);
	}

	bool ApplyRoomEntryPitch(CameraData& camera, bool cameraInput, bool& holdPose) {
		auto& pitch = s_roomEntryPitch;
		if (pitch.camera != &camera) {
			return false;
		}
		if (!activeCrimsonConfig.Camera.thirdPersonCamera || CrimsonSharedCam::NeedsThirdPerson() || CrimsonSplitscreen::Enabled()) {
			pitch = {};
			return false;
		}
		if (!IsGameplayActive()) {
			pitch.lastUpdate = 0.0;
			if (!pitch.released) {
				holdPose = true;
			}
			camera.tilt += pitch.offset;
			return true;
		}
		if (!pitch.released) {
			PlayerActorData* actor = GetPlayerActor();
			const bool gameplayInput = actor && HasGameplayInput(*actor);
			if (!gameplayInput && !cameraInput) {
				pitch.lastUpdate = 0.0;
				// Keep the entry tilt up while we wait, even if the native hold clears.
				holdPose = true;
				camera.tilt += pitch.offset;
				return true;
			}
			pitch.released = true;
			// In-place actions do not move the target enough to clear the native hold.
			camera.holdUntilTargetMoves = false;
		}

		const double now = CrimsonClock::Time();
		if (pitch.lastUpdate > 0.0) {
			pitch.elapsed += static_cast<float>((std::clamp)(now - pitch.lastUpdate, 0.0, 0.1));
		}
		pitch.lastUpdate = now;
		constexpr float duration = 1.2f;
		const float t = (std::min)(pitch.elapsed / duration, 1.0f);
		const float offset = pitch.startOffset * (1.0f - t * t * (3.0f - 2.0f * t));
		CrimsonMouseCamera::PitchEye(camera.data[0], camera.data[1], offset - pitch.offset);
		camera.tilt += offset;
		pitch.offset = offset;
		if (t >= 1.0f) {
			pitch = {};
		}
		return true;
	}

	void PrepareRoomEntryCamera(CameraData& camera, bool cameraInput) {
		auto& front = s_roomEntryFront;
		if (front.camera != &camera) {
			return;
		}
		if (!activeCrimsonConfig.Camera.thirdPersonCamera || CrimsonSharedCam::NeedsThirdPerson() || CrimsonSplitscreen::Enabled()) {
			front = {};
			return;
		}
		if (!IsGameplayActive()) {
			return;
		}
		PlayerActorData* actor = GetPlayerActor();
		if (!actor) {
			return;
		}
		const bool input = HasGameplayInput(*actor) || cameraInput;
		if (front.seeded && input) {
			front = {};
			return;
		}
		if (front.seeded && std::cos(camera.orbitYaw - actor->facingAngle) > 0.0f) {
			return;
		}

		CrimsonPatches::ApplyPlayerCameraDistancePreset(camera);
		CrimsonPatches::ApplyPlayerCameraTiltPreset(camera);
		WallPullInView() = {};
		CrimsonReversedCalls::UpdateCamera_sub_140056F20(&camera, actor->facingAngle);
		front.seeded = true;
		if (input) {
			front = {};
		}
	}
}

static bool SamePoint(const vec4& point, const float* other) {
	return fabsf(point.x - other[0]) < 0.05f && fabsf(point.y - other[1]) < 0.05f && fabsf(point.z - other[2]) < 0.05f;
}

static void SetPoint(vec4& point, const float* value) {
	point.x = value[0];
	point.y = value[1];
	point.z = value[2];
}

// Called from the eye sweep, after the orbit moved the eye. Pulls the eye in along its own line to the lookat
// when a wall is in the way and remembers the unobstructed eye for the next tick. Returns false when it could
// not run and the vanilla sweep has to do the job.
static bool PullEyeInFromWall(CameraData& camera) {
	constexpr float probePadding = 24.0f;
	constexpr float margin = 4.0f;
	// A wall this close wins over keeping the eye out of the character's back, or the eye would sit inside it.
	constexpr float minDistance = 12.0f;
	constexpr float sideRadius = 30.0f;
	// Floors and stairs are closer than ceilings, a full down probe would pull the eye in on low camera angles.
	constexpr float verticalRadius = 12.0f;
	constexpr float holdTime = 0.2f;
	constexpr float releaseRate = 5.0f;
	constexpr float releaseMinSpeed = 120.0f;
	constexpr float noWall = 1.0e6f;

	auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool || !pool[5]) {
		return false;
	}
	auto collision = pool[5] + 0x710;
	const auto& session = *reinterpret_cast<const SessionData*>(appBaseAddr + 0xC8F250);
	// The cogs use stage-object cylinders, not the room polygons.
	const auto cogCollisionLists = session.room == ROOM::GEARS_OF_MADNESS
		? *reinterpret_cast<const uintptr_t*>(collision + 0x18)
		: 0;
	constexpr int cogCollisionList = 0xE;

	// CollisionMoveSlide_sub_1400601E0 loads its points as aligned vectors.
	alignas(16) float focus[4] = { camera.camcoords1.x, camera.camcoords1.y, camera.camcoords1.z, 1.0f };
	// Lock-on's lookat sits between player and enemy and can be on the far side of a wall, so we probe from the player.
	if (camera.transitionToLockOnCam != 0 && camera.targetBaseAddr) {
		const vec4 head = *reinterpret_cast<vec4*>(camera.targetBaseAddr + 0x80);
		focus[0] = head.x;
		focus[1] = head.y + camera.height;
		focus[2] = head.z;
	}
	alignas(16) float freeEye[4] = { camera.camcoords1b.x, camera.camcoords1b.y, camera.camcoords1b.z, 1.0f };

	const float dx = freeEye[0] - focus[0];
	const float dy = freeEye[1] - focus[1];
	const float dz = freeEye[2] - focus[2];
	const float freeDistance = sqrtf(dx * dx + dy * dy + dz * dz);
	if (freeDistance <= 0.001f) {
		return false;
	}
	const float dir[3] = { dx / freeDistance, dy / freeDistance, dz / freeDistance };

	// The centre line alone slips past corners and walls the near plane clips at the screen edge, so probe a small
	// disc around the eye too and keep the closest wall. The offsets taper to nothing at the lookat.
	float side[3] = { -dir[2], 0.0f, dir[0] };
	const float sideLength = sqrtf(side[0] * side[0] + side[2] * side[2]);
	if (sideLength > 0.001f) {
		side[0] /= sideLength;
		side[2] /= sideLength;
	} else {
		side[0] = 1.0f;
		side[2] = 0.0f;
	}
	const float up[3] = {
		dir[1] * side[2] - dir[2] * side[1],
		dir[2] * side[0] - dir[0] * side[2],
		dir[0] * side[1] - dir[1] * side[0]
	};
	const float probes[5][3] = {
		{ 0.0f, 0.0f, 0.0f },
		{ side[0] * sideRadius, side[1] * sideRadius, side[2] * sideRadius },
		{ -side[0] * sideRadius, -side[1] * sideRadius, -side[2] * sideRadius },
		{ up[0] * verticalRadius, up[1] * verticalRadius, up[2] * verticalRadius },
		{ -up[0] * verticalRadius, -up[1] * verticalRadius, -up[2] * verticalRadius },
	};

	// Same collision query as the vanilla sweep. It clips the segment at the first polygon and
	// then pushes the end point out of the polygons it overlaps.
	using CollisionSetLayer_t = char(__fastcall*)(byte8*, int);
	using CollisionMoveSlide_t = char(__fastcall*)(byte8*, float*, const float*);
	auto setLayer = reinterpret_cast<CollisionSetLayer_t>(appBaseAddr + COLLISION_SET_LAYER_OFFSET());
	auto moveSlide = reinterpret_cast<CollisionMoveSlide_t>(appBaseAddr + COLLISION_SLIDE_OFFSET());

	// Every ray is padded past the eye, so the pulled-in eye keeps a margin from the wall instead of touching it.
	float wallLimit = noWall;
	float closestHit = -1.0f;
	// World layer, not the camera layer (1) the vanilla sweep uses. The TPS patch at dmc3.exe+5EBC6 blocks layer
	// switches, so this is what it got tuned on.
	setLayer(collision, 0);
	for (const auto& offset : probes) {
		const float rayX = freeEye[0] + offset[0] - focus[0];
		const float rayY = freeEye[1] + offset[1] - focus[1];
		const float rayZ = freeEye[2] + offset[2] - focus[2];
		const float rayLength = sqrtf(rayX * rayX + rayY * rayY + rayZ * rayZ);
		if (rayLength <= 0.001f) {
			continue;
		}

		const float reach = rayLength + probePadding;
		alignas(16) float probe[4] = {
			focus[0] + rayX / rayLength * reach,
			focus[1] + rayY / rayLength * reach,
			focus[2] + rayZ / rayLength * reach,
			1.0f
		};
		alignas(16) float cogHit[4];
		const bool hitCog = cogCollisionLists && CrimsonReversedCalls::CollisionClipSegmentToShapeList_sub_14005BCF0(
			cogCollisionLists, focus, probe, cogHit, cogCollisionList);
		moveSlide(collision, probe, focus);

		const float hx = probe[0] - focus[0];
		const float hy = probe[1] - focus[1];
		const float hz = probe[2] - focus[2];
		float hitDistance = sqrtf(hx * hx + hy * hy + hz * hz);
		if (hitCog) {
			const float cx = cogHit[0] - focus[0];
			const float cy = cogHit[1] - focus[1];
			const float cz = cogHit[2] - focus[2];
			hitDistance = (std::min)(hitDistance, sqrtf(cx * cx + cy * cy + cz * cz));
		}
		if (hitDistance >= reach - 0.5f) {
			continue;
		}

		// An off-centre ray is longer than the centre line it stands in for, so scale its hit back down.
		const float lineHit = hitDistance * freeDistance / rayLength;
		closestHit = (closestHit < 0.0f) ? lineHit : (std::min)(closestHit, lineHit);
		const float limit = (std::max)(lineHit - margin, minDistance);
		if (limit < wallLimit) {
			wallLimit = limit;
		}
	}

	const bool hit = wallLimit < noWall;

	auto& state = WallPullInView();
	const double now = CrimsonClock::Time();
	const float dt = state.limitValid ? static_cast<float>((std::clamp)(now - state.lastTime, 0.0, 0.1)) : 0.0f;
	state.lastTime = now;

	const float focusJump = state.limitValid ? sqrtf(
		(focus[0] - state.lastFocus[0]) * (focus[0] - state.lastFocus[0]) +
		(focus[1] - state.lastFocus[1]) * (focus[1] - state.lastFocus[1]) +
		(focus[2] - state.lastFocus[2]) * (focus[2] - state.lastFocus[2])) : 0.0f;
	state.lastFocus[0] = focus[0];
	state.lastFocus[1] = focus[1];
	state.lastFocus[2] = focus[2];

	// Instant in, eased out after a short hold so the camera does not pump along uneven walls.
	if (!state.limitValid || focusJump > 300.0f) {
		state.limitValid = true;
		state.limit = (std::min)(wallLimit, freeDistance * 2.0f);
		state.clearTime = 0.0f;
	}
	else if (wallLimit < state.limit) {
		state.limit = wallLimit;
		state.clearTime = 0.0f;
	}
	else {
		state.clearTime += dt;
		if (state.clearTime > holdTime) {
			const float target = (std::min)(wallLimit, freeDistance * 2.0f);
			const float step = (std::max)((target - state.limit) * (1.0f - expf(-releaseRate * dt)), releaseMinSpeed * dt);
			state.limit = (std::min)(state.limit + step, target);
		}
	}

	const float distance = (std::min)(freeDistance, state.limit);
	const bool pulledIn = distance < freeDistance - 0.01f;

	auto& readout = CrimsonCameraController::g_wallPullIn;
	readout.active = pulledIn;
	readout.wantedDistance = freeDistance;
	readout.hitDistance = hit ? closestHit : -1.0f;
	readout.resolvedDistance = distance;

	state.freeEye[0] = freeEye[0];
	state.freeEye[1] = freeEye[1];
	state.freeEye[2] = freeEye[2];
	state.pulledEye[0] = pulledIn ? focus[0] + dir[0] * distance : freeEye[0];
	state.pulledEye[1] = pulledIn ? focus[1] + dir[1] * distance : freeEye[1];
	state.pulledEye[2] = pulledIn ? focus[2] + dir[2] * distance : freeEye[2];
	state.valid = true;
	state.touched = true;

	SetPoint(camera.camcoords1b, state.pulledEye);
	camera.camcoords1b.a = 1.0f;
	return true;
}

// CameraSweepEye_sub_1400567E0
static void __fastcall sub_1400567E0(int64_t a1) {
	typedef void(__fastcall* sub_1400567E0)(int64_t);
	uintptr_t trampoline_raw = cameraSweepEyeHook->GetTrampoline();
	sub_1400567E0 trampoline = (sub_1400567E0)trampoline_raw;

	auto& camera = *reinterpret_cast<CameraData*>(a1);
	if (activeCrimsonConfig.Camera.wallPullIn) {
		if (PullEyeInFromWall(camera)) {
			return;
		}
	}

	trampoline(a1);
}

// Gives the orbit the eye it would have without walls, so a wall never changes where the camera is turning to.
// UpdateCameraOrbit_sub_140057520 is hooked by CrimsonSplitscreen, which calls these around it.
bool CrimsonCameraController::OrbitBegin(int64_t a1) {
	auto& camera = *reinterpret_cast<CameraData*>(a1);
	if (!activeCrimsonConfig.Camera.wallPullIn) {
		return false;
	}

	auto& state = WallPullInView();
	state.touched = false;
	const bool restored = state.valid && SamePoint(camera.data[0], state.pulledEye);
	if (restored) {
		SetPoint(camera.data[0], state.freeEye);
	}
	return restored;
}

void CrimsonCameraController::OrbitEnd(int64_t a1, bool restored) {
	if (!restored) {
		return;
	}

	// The orbit skipped its update (idle until the target moves), the view has to keep the pulled-in eye.
	auto& camera = *reinterpret_cast<CameraData*>(a1);
	auto& state = WallPullInView();
	if (!state.touched && SamePoint(camera.data[0], state.freeEye)) {
		SetPoint(camera.data[0], state.pulledEye);
	}
}


/// <summary>
/// Creates a hook I hope
/// </summary>
void CameraCtrlInitDetour() {
	cameraControllerConstructionHook =
		std::make_unique<Utility::Detour_t>(
			(uintptr_t)appBaseAddr + CTRL_PROC_OFFSET(),
			(uintptr_t)&sub_14023EEF0,
			NULL, "camera_ctr_detour");
	bool res = cameraControllerConstructionHook->Toggle();
	assert(res);
}

/// <summary>
/// Camera wall distance updater
/// </summary>
void CameraWallCheckDetour() {
	cameraWallCheckHook =
		std::make_unique<Utility::Detour_t>(
			(uintptr_t)appBaseAddr + CAM_WALL_OFFSET(),
			(uintptr_t)&sub_1402CD340,
			NULL, "camera_wall_detour");
	bool res = cameraWallCheckHook->Toggle();
	assert(res);
}

void CameraSweepEyeDetour() {
	cameraSweepEyeHook =
		std::make_unique<Utility::Detour_t>(
			(uintptr_t)appBaseAddr + CAM_SWEEP_EYE_OFFSET(),
			(uintptr_t)&sub_1400567E0,
			NULL, "camera_sweep_eye_detour");
	bool res = cameraSweepEyeHook->Toggle();
	assert(res);
}


void CameraSwitchInitDetour() {
	cameraSwitchAccessHook =
		std::make_unique<Utility::Detour_t>(
			(uintptr_t)appBaseAddr + CAM_SWITCH_OFFSET(),
			(uintptr_t)&sub_140055880,
			NULL, "camera_switch_detour");
	bool res = cameraSwitchAccessHook->Toggle();
	assert(res);
}

namespace CrimsonCameraController {
	// From the CameraRecenterYaw detour, "To Nearest Side" swings to whichever side of the player the camera is already closer to.
	float NearestSideRecenterYaw(CameraData* camera, float behindYaw) {
		if (activeCrimsonConfig.Camera.rightStickCameraCentering != RIGHTSTICKCENTERCAM::TO_NEAREST_SIDE) {
			return behindYaw;
		}

		constexpr float PI = 3.1415926535f;
		constexpr float TWO_PI = 6.283185307f;

		// Same yaw the orbit itself reads off the camera, eye minus lookat
		float camYaw = atan2f(camera->camcoords1b.x - camera->camcoords1.x, camera->camcoords1b.z - camera->camcoords1.z);
		float diff = camYaw - behindYaw;
		while (diff > PI) diff -= TWO_PI;
		while (diff < -PI) diff += TWO_PI;

		float target = behindYaw + (diff > 0.0f ? PI / 2.0f : -PI / 2.0f);
		while (target > PI) target -= TWO_PI;
		while (target < -PI) target += TWO_PI;
		return target;
	}
}
