#include <stdio.h>
#include <string.h>

#include "Core/RapidJSON.h"
#define RAPIDJSON_HAS_STDSTRING 1

#include "CrimsonProgression.hpp"
#include "Config.hpp"
#include "Global.hpp"
#include <iostream>

#include "Core/Macros.h"
#include "Core/DebugSwitch.hpp"
#include "CrimsonFileHandling.hpp"

namespace JSON {
void CreateMembers_ProfileDataContent(rapidjson::Value& member, PlayerProfileData& profile);
void ToJSON_ProfileData(rapidjson::Value& member, PlayerProfileData& config);
void ToConfig_ProfileData(PlayerProfileData& config, rapidjson::Value& member);
}

void ToJSON_ProfileData(rapidjson::Value& member, PlayerProfileData(&profileDataArray)[SAVE_COUNT+1][PLAYER_COUNT]) {
    for_all(saveIndex, SAVE_COUNT+1) {
        for_all(playerIndex, PLAYER_COUNT) {
            JSON::ToJSON_ProfileData(member[saveIndex][playerIndex], profileDataArray[saveIndex][playerIndex]);
        }
    }
}

void ToExp_ProfileData(PlayerProfileData(&profileDataArray)[SAVE_COUNT+1][PLAYER_COUNT], rapidjson::Value& member) {
    for_all(saveIndex, SAVE_COUNT+1) {
        for_all(playerIndex, PLAYER_COUNT) {
            JSON::ToConfig_ProfileData(profileDataArray[saveIndex][playerIndex], member[saveIndex][playerIndex]);
        }
    }
}

namespace ExpConfig {
inline const char* directoryName = Paths::config;
inline const char* fileName      = "CrimsonExp.json";

char location[64] = {};

ExpData missionExpDataDante           = {};
ExpData sessionExpDataDante           = {};
ExpData savedExpDataDante[SAVE_COUNT] = {};

ExpData missionExpDataVergil           = {};
ExpData sessionExpDataVergil           = {};
ExpData savedExpDataVergil[SAVE_COUNT] = {};

PlayerProfileData missionProfileData[PLAYER_COUNT] = {};
PlayerProfileData sessionProfileData[PLAYER_COUNT] = {};
PlayerProfileData profiles[SAVE_COUNT+1][PLAYER_COUNT] = {};

bool g_newGamePending = false;

inline bool Enable() {
    return activeConfig.Actor.enable;
}

bool Max() {
    return (activeConfig.absoluteUnit || activeConfig.Arcade.enable);
}

#pragma region JSON

namespace JSON {

#include "Core/JSON.h"


#pragma region CreateMembers

/// <summary>
/// Creates the JSON fields for the ExpData structs for each save file.
/// </summary>
/// <param name="member"></param>
/// <param name="expData"></param>
void CreateMembers_ExpData(rapidjson::Value& member, ExpData (&expData)[SAVE_COUNT]) {
    for_all(saveIndex, SAVE_COUNT) {
        auto& savefile_json  = member[saveIndex];
        auto& expData2 = expData[saveIndex];

        CreateArray<uint32, STYLE::MAX>(savefile_json, "styleLevels", expData2.styleLevels);
        CreateArray<float, STYLE::MAX>(savefile_json, "styleExpPoints", expData2.styleExpPoints);
        CreateArray<bool, 64>(savefile_json, "unlocks", expData2.unlocks);
        Create<bool>(savefile_json, "hasPairedWithActorSystem", expData2.hasPairedWithActorSystem);
        //CreateArray<struct_t, PLAYER_COUNT>(savefile_json, "profileData");
        //for_all(playerIndex, PLAYER_COUNT) {
        //    auto& player_profile_json = savefile_json["profileData"][playerIndex];
        //    auto& config3 = expData2.profileData[playerIndex];
        //    //auto& playerData = JSON::CreateArray<struct_t, PLAYER_COUNT>(member, "playerData");
        //    CreateProfile(player_profile_json, config3);
        //}

    }
}

void CreateMembers_ProfileData(rapidjson::Value& member, PlayerProfileData(&profileDataArray)[SAVE_COUNT+1][PLAYER_COUNT]) {
    for_all(saveIndex, SAVE_COUNT+1) {
        for_all(playerIndex, PLAYER_COUNT) {
            auto& profile_json = member[saveIndex][playerIndex];
            auto& profileData = profileDataArray[saveIndex][playerIndex];
            ::JSON::CreateMembers_ProfileDataContent(profile_json, profileData);
        }
    }
}

void CreateMembers() {
    DebugLogFunction();

    CreateArray<struct_t, SAVE_COUNT>(crimsonConfigRoot, "Dante");
    CreateMembers_ExpData(crimsonConfigRoot["Dante"], savedExpDataDante);

    CreateArray<struct_t, SAVE_COUNT>(crimsonConfigRoot, "Vergil");
    CreateMembers_ExpData(crimsonConfigRoot["Vergil"], savedExpDataVergil);

    CreateArray2<struct_t, SAVE_COUNT+1, PLAYER_COUNT>(crimsonConfigRoot, "profiles");
    CreateMembers_ProfileData(crimsonConfigRoot["profiles"], profiles);
}

#pragma endregion


#pragma region ToJSON


void ToJSON_ExpData(rapidjson::Value& member, ExpData (&expData)[SAVE_COUNT]) {
    for_all(index, SAVE_COUNT) {
        auto& member2  = member[index];
        auto& expData2 = expData[index];

        SetArray<uint32, STYLE::MAX>(member2["styleLevels"], expData2.styleLevels);
        SetArray<float, STYLE::MAX>(member2["styleExpPoints"], expData2.styleExpPoints);
        SetArray<bool, 64>(member2["unlocks"], expData2.unlocks);
        Set<bool>(member2["hasPairedWithActorSystem"], expData2.hasPairedWithActorSystem);
    }
}

void ToJSON() {
    DebugLogFunction();
    ToJSON_ExpData(crimsonConfigRoot["Dante"], savedExpDataDante);
    ToJSON_ExpData(crimsonConfigRoot["Vergil"], savedExpDataVergil);
    ToJSON_ProfileData(crimsonConfigRoot["profiles"], profiles);
}

#pragma endregion


#pragma region ToExpData

void ToExp_ExpData(ExpData (&expData)[SAVE_COUNT], rapidjson::Value& member) {
    for_all(index, SAVE_COUNT) {
        auto& member2  = member[index];
        auto& expData2 = expData[index];

        GetArray<uint32, STYLE::MAX>(expData2.styleLevels, member2["styleLevels"]);
        GetArray<float, STYLE::MAX>(expData2.styleExpPoints, member2["styleExpPoints"]);
        GetArray<bool, 64>(expData2.unlocks, member2["unlocks"]);
        expData2.hasPairedWithActorSystem = Get<bool>(member2["hasPairedWithActorSystem"]);
       
    }
}

void ToExp() {
    DebugLogFunction();

    ToExp_ExpData(savedExpDataDante, crimsonConfigRoot["Dante"]);
    ToExp_ExpData(savedExpDataVergil, crimsonConfigRoot["Vergil"]);
    ToExp_ProfileData(profiles, crimsonConfigRoot["profiles"]);
}

#pragma endregion


}; // namespace JSON

#pragma endregion

void ApplyCampaignProfile(PlayerProfileData& profile, uint32 character, bool force) {
    if (force) {
        profile.profileChosen = false;
    }
    else if (profile.profileChosen) {
        return;
    }

    profile.profileIndex = (character == CHARACTER::VERGIL) ? PROFILE::VERGIL : PROFILE::DANTE;
}

void ApplyCampaignProfileAll(uint32 character, bool force) {
    for_all(playerIndex, PLAYER_COUNT) {
        ApplyCampaignProfile(sessionProfileData[playerIndex], character, force);
        ApplyCampaignProfile(missionProfileData[playerIndex], character, force);
        ApplyCampaignProfile(queuedConfig.Actor.playerProfileData[playerIndex], character, force);
        ApplyCampaignProfile(activeConfig.Actor.playerProfileData[playerIndex], character, force);
    }
}

static void WriteExpFile() {
    using namespace rapidjson;
    using namespace JSON;


    ToJSON();


    StringBuffer stringBuffer;
    PrettyWriter<StringBuffer> prettyWriter(stringBuffer);

    crimsonConfigRoot.Accept(prettyWriter);


    auto name = stringBuffer.GetString();
    auto size = strlen(name);

    if (!SaveFile(location, name, size)) {
        Log("SaveFile failed.");
    }
}

void SaveArcadeProfile() {
    // Arcade has no game save, so its slot is written on change.
    WriteExpFile();
}

void SaveExp() {
    g_newGamePending = false;

    if (!Enable() || Max()) {
        return;
    }

    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

    LogFunction();


    auto saveIndex = g_saveIndex;
    if (saveIndex >= SAVE_COUNT) {
        return;
    }

    if (g_scene == SCENE::GAME) {
        sessionExpDataDante  = missionExpDataDante;
        sessionExpDataVergil = missionExpDataVergil;


        //If we're saving mid-game, that means we want to update the mission
        for_all(playerIndex, PLAYER_COUNT) {
            missionProfileData[playerIndex] = queuedConfig.Actor.playerProfileData[playerIndex];
            sessionProfileData[playerIndex] = missionProfileData[playerIndex];
        }
        
    }
    //If saving on boot, we are (most likely) generating expData for the first time, and thus do not want to overwrite it with blank sessionExpData.
    if (g_scene != SCENE::BOOT) {
        savedExpDataDante[saveIndex] = sessionExpDataDante;
        savedExpDataVergil[saveIndex] = sessionExpDataVergil;

        //Saves the queuedActor playerData to the sessionProfileData for the profile currently in use for all players.  
        for_all(playerIndex, PLAYER_COUNT) {
            auto& profileData = sessionProfileData[playerIndex] = queuedConfig.Actor.playerProfileData[playerIndex];
        }

        //saves the sessionProfileData to the relevant save slot for each player. 
        for_all(playerIndex, PLAYER_COUNT) {
            
            profiles[saveIndex][playerIndex] = sessionProfileData[playerIndex];
        }
    }


// 	if (sessionData.character == CHARACTER::DANTE) {
// 		sessionData.expertise[0] = 0xFFFF5E7F;
//         sessionData.expertise[1] = 0xA7FFAF5F;
//         sessionData.expertise[2] = 0xAF1FFFF3;
//         sessionData.expertise[3] = 0xCB9FFFF9;
//         sessionData.expertise[4] = 0xFBFBFFFE;
//         sessionData.expertise[5] = 0xFFFFEFFD;
//         sessionData.expertise[6] = 0xFFE3FEFF;
//         sessionData.expertise[7] = 0xFFFFFFFF;
// 	}

    WriteExpFile();
}

void LoadExp() {
    g_newGamePending = false;

    LogFunction();

    using namespace rapidjson;
    using namespace JSON;


    auto file = LoadFile(location);
    if (!file) {
        Log("LoadFile failed.");

        CreateMembers();

        SaveExp();

        return;
    }


    auto name = const_cast<const char*>(reinterpret_cast<char*>(file));

    if (crimsonConfigRoot.Parse(name).HasParseError()) {
        Log("Parse failed.");

        return;
    }

    CreateMembers();

    // At this point all file members have been applied. Extra or obsolete file members can exist.
    // If members were missing in the file they were created and have their default values.


    // The actual configs are still untouched though.
    // Let's update them!

    ToExp();


    // Boot shows the global config, no save slot is in use yet.
    if (g_scene == SCENE::BOOT) {
        return;
    }

    if (activeConfig.Arcade.enable) {
        for_all(playerIndex, PLAYER_COUNT) {
            sessionProfileData[playerIndex] = profiles[SAVE_COUNT][playerIndex];
            activeConfig.Actor.playerProfileData[playerIndex] = sessionProfileData[playerIndex];
            queuedConfig.Actor.playerProfileData[playerIndex] = sessionProfileData[playerIndex];
        }

        return;
    }

    auto saveIndex = g_saveIndex;
    if (saveIndex >= SAVE_COUNT) {
        return;
    }

    sessionExpDataDante  = savedExpDataDante[saveIndex];
    sessionExpDataVergil = savedExpDataVergil[saveIndex];

    for_all(playerIndex, PLAYER_COUNT) {
        sessionProfileData[playerIndex] = profiles[saveIndex][playerIndex];
        activeConfig.Actor.playerProfileData[playerIndex] = sessionProfileData[playerIndex];
        queuedConfig.Actor.playerProfileData[playerIndex] = sessionProfileData[playerIndex];
    }

    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

    ApplyCampaignProfileAll(sessionData.character);
}

void InitExp() {
    LogFunction();

    using namespace rapidjson;
    using namespace JSON;

    CreateDirectoryA(directoryName, 0);

    snprintf(location, sizeof(location), "%s/%s", directoryName, fileName);

    crimsonConfigRoot.SetObject();

    g_allocator = &crimsonConfigRoot.GetAllocator();

    for_all(saveIndex, SAVE_COUNT+1) {
        for_all(playerIndex, PLAYER_COUNT) {
            old_for_all(uint8, profileIndex, PROFILE_COUNT) {
                ApplyDefaultPlayerData(profiles[saveIndex][playerIndex].playerData[profileIndex], profileIndex);
            }
        }
    }
}

ExpertiseHelper expertiseHelpersDanteSwordmasterLevel2[] = {
    {0, 0x8000}, // Sword Pierce (0x4000)
    {1, 0x1000}, // Crystal
    {2, 0x10000004 }, // Crawler and Feedback
    {3, 0x30000000}, // Ground and Air Volcano (0x20000000)
};

ExpertiseHelper expertiseHelpersDanteSwordmasterLevel3[] = {
    {0, 0x8000}, // Sword Pierce (0x4000)
    {1, 0x5000}, // Crystal and Ice Age (0x4000)
    {2, 0x5000000C}, // Distortion (0x20000000) and Feedback (0x4000000); Crawler (0x4) and Tempest (0x8)
    {3, 0x30000000}, // Ground and Air Volcano
    {4, 0x1}, // Real Impact
    {6, 0x100}, // Dance Macabre
};

ExpertiseHelper expertiseHelpersDanteGunslingerLevel2[] = {
    {4, 0x4000000}, // Sphere (0x4000000)
    {5, 0x1000}, // Grapple (0x1000)
};

ExpertiseHelper expertiseHelpersDanteGunslingerLevel3[] = {
    {4, 0x4040000}, // Sphere and Shotgun Stinger (0x40000)
    {5, 0x1002}, // Grapple and Sniper (0x20)
};

ExpertiseHelper expertiseHelpersDante[] = {
    {0, 0x80},  // Stinger Level 1
    {0, 0x100}, // Stinger Level 2
    {0, 0x2000}, // Drive
    {6, 0x40000}, // Rebellion Air Hike

    {1, 0x40}, // Revolver Level 2
    {1, 0x20}, // Windmill

    {1, 0x4000000}, // Jet-Stream Level 2
    {1, 0x8000000}, // Jet-Stream Level 3
    {1, 0x40000000}, // Whirlwind
    {6, 0x80000}, // Agni and Rudra Air Hike

    {2, 0x400000}, // Reverb Shock Level 1
    {2, 0x800000}, // Reverb Shock Level 2
    {2, 0x200000}, // Bat-Rift Level 2
    {3, 4}, // Air Raid
    {3, 2}, // Volume Up

    {3, 0x2000000}, // Straight Level 2
    {3, 0x200000}, // Beast Uppercut
    {3, 0x400000}, // Rising Dragon
    {6, 0x100000}, // Beowulf Air Hike
};

ExpertiseHelper expertiseHelpersVergil[] = {
    {0, 0x10}, // Rapid Slash Level 1
    {0, 0x20}, // Rapid Slash Level 2
    {0, 0x200}, // Judgement Cut Level 1
    {0, 0x400}, // Judgement Cut Level 2

    {0, 0x800000}, // Starfall Level 2
    {0, 0x2000000}, // Rising Sun
    {0, 0x4000000}, // Lunar Phase Level 2

    {1, 4}, // Helm Breaker Level 2
    {1, 0x40}, // Stinger Level 1
    {1, 0x80}, // Stinger Level 2
    {1, 0x100}, // Round Trip

    {1, 0x40000}, // Summoned Swords Level 2
    {1, 0xC0000}, // Summoned Sword Level 3
    {1, 0x200000}, // Spiral Swords
};

// Documenting this shit has been a real pain the ass. - Mia
// here's how the bits are layed out for Danter:

// activeExpertise[0] - Most Rebellion moves
//                   |||| |||| |||| |||| |||| |||| +--------- Bit 7: Stinger Level 1
//                   |||| |||| |||| |||| |||| |||+----------- Bit 8: Stinger Level 2
//                   |||| |||| |||| ||+--------------------- Bit 13: Unknown (likely Drive (?))
//                   |||| |||| |||| +----------------------- Bit 15: Sword Pierce

// activeExpertise[1] - Mostost Cerberus moves and start of Agni and Rudra
//                   |||| |||| |||| |||| |||| |||| ||+------- Bit 5: Windmill
//                   |||| |||| |||| |||| |||| |||| +--------- Bit 7: Revolver Level 2
//                   |||| |||| |||| |||+-------------------- Bit 12: Crystal / Million Carats
//                   |||| |||| |||| |+---------------------- Bit 14: Ice Age
//                   |||| +--------------------------------- Bit 27: Jet Stream Level 2
//                   |||+----------------------------------- Bit 28: Jet Stream Level 3
//                   |+------------------------------------- Bit 30: Whirlwind

// activeExpertise[2] - Agni and Rudra Swordmaster moves and Nevan
//                   |||| |||| |||| |||| |||| |||| |||| |+---- Bit 2: Crawler
//                   |||| |||| |||| |||| |||| |||| |||| +---- Bit 3: Twister / Tempest
//                   |||| |||| ||+-------------------------- Bit 20: Bat Rift Level 2
//                   |||| |||| |+--------------------------- Bit 21: Reverb Shock Level 1
//                   |||| |||| +---------------------------- Bit 22: Reverb Shock Level 2
//                   |||+----------------------------------- Bit 27: Feedback / Crazy Roll
//                   |+------------------------------------- Bit 29: Distortion

// activeExpertise[3] - Rest of Nevan and Beowulf moves
//                   |||| |||| |||| |||| |||| |||| |||| ||+--- Bit 1: Volume Up
//                   |||| |||| |||| |||| |||| |||| |||| |+---- Bit 2: Air Raid
//                   |||| |||| ||+-------------------------- Bit 21: Beast Uppercut
//                   |||| |||| |+--------------------------- Bit 22: Rising Dragon
//                   |||| |+-------------------------------- Bit 26: Straight Level 2
//                   |||+----------------------------------- Bit 28: Ground Volcano
//                   ||+------------------------------------ Bit 29: Mid-Air Volcano

// activeExpertise[4] - Real Impact and Gunslinger Moves
//                   |||| |||| |||| |||| |||| |||| |||| |||+-- Bit 0: Real Impact
//                   |||| |||| |||| |+---------------------- Bit 18: Shotgun Stinger
//                   |||| |+-------------------------------- Bit 26: Sphere

// activeExpertise[5] - More Gunslinger Moves
//                   |||| |||| |||| |||| |||| |||| ||+------- Bit 5: Sniper / Reflector
//                   |||| |||| |||| |||| |||+--------------- Bit 12: Grapple

// activeExpertise[6] - Dance Macabre and Air Hikes
//                   |||| |||| |||| |||| |||| |||+----------- Bit 8: Dance Macabre 
//                   |||| |||| |||| |+---------------------- Bit 18: Rebellion Air Hike
//                   |||| |||| |||| +----------------------- Bit 19: Agni and Rudra Air Hike
//                   |||| |||| |||+------------------------- Bit 20: Beowulf Air Hike

struct LevelHelper {
    new_size_t index;
    uint32 level;
};

LevelHelper levelHelpers[] = {
    {WEAPON::EBONY_IVORY, 1},
    {WEAPON::EBONY_IVORY, 2},
    {WEAPON::SHOTGUN, 1},
    {WEAPON::SHOTGUN, 2},
    {WEAPON::ARTEMIS, 1},
    {WEAPON::ARTEMIS, 2},
    {WEAPON::SPIRAL, 1},
    {WEAPON::SPIRAL, 2},
    {WEAPON::KALINA_ANN, 1},
    {WEAPON::KALINA_ANN, 2},
};

std::vector<byte32> originalExpertise = {
	0b1111'1111'1111'1111'0101'1110'0111'1111, // 0xffff5e7f  // lacking sword pierce
	0b1010'0111'1111'1111'1010'1111'0101'1111, // 0xa7ffaf5f  // lacking cerberus abilities
	0b1010'1111'0001'1111'1111'1111'1111'0011, // 0xaf1ffff3  // lacking nevan and agni
	0b1100'1011'1001'1111'1111'1111'1111'1001, // 0xcb9ffff9  // lacking beowulf forward
	0b1111'1011'1111'1011'1111'1111'1111'1110, // 0xfbfbfffe  // lacking gunslinger artemis
	0b1111'1111'1111'1111'1110'1111'1101'1111, // 0xffffefdf  // lacking Trick lvl 2 and rest of the gunslinger abilities
	0b1111'1111'1110'0011'1111'1110'1111'1111, // 0xffe3feff  // lacking real impact and dance macabre
	0b1111'1111'1111'1111'1111'1111'1111'1111  // 0xffffffff  
};


void RefundMoveExpertise(uint8 charId, int unlock)
{
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
    if (charId == CHARACTER::DANTE) {
        const ExpertiseHelper& helper = expertiseHelpersDante[unlock];
        sessionData.expertise[helper.index] &= ~helper.flags;
        
    }
    else if (charId == CHARACTER::VERGIL) {
        const ExpertiseHelper& helper = expertiseHelpersVergil[unlock];
        sessionData.expertise[helper.index] &= ~helper.flags;
    }
    else {
        return;
    }
}

void SavePlayerActorExp() {
    if (!Enable() || Max()) {
        return;
    }

	auto missionDataAddr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);

	auto& missionData = *reinterpret_cast<MissionData*>(missionDataAddr);
	auto& queuedMissionActorData = *reinterpret_cast<QueuedMissionActorData*>(missionDataAddr + 0xC0);
	auto& activeMissionActorData = *reinterpret_cast<ActiveMissionActorData*>(missionDataAddr + 0x16C);

    // Only player 1's active actor can accumulate exp.
    // Default actors are not updated.

    auto& playerData = GetPlayerData(0);

    auto& characterData = GetCharacterData(0, playerData.characterIndex, ENTITY::MAIN);
    auto& newActorData  = GetNewActorData(0, playerData.characterIndex, ENTITY::MAIN);

    auto& activeCharacterData = GetCharacterData(0, playerData.activeCharacterIndex, ENTITY::MAIN);
    auto& activeNewActorData  = GetNewActorData(0, playerData.activeCharacterIndex, ENTITY::MAIN);

    auto& leadCharacterData = GetCharacterData(0, 0, ENTITY::MAIN);
    auto& leadNewActorData  = GetNewActorData(0, 0, ENTITY::MAIN);

    auto& mainCharacterData = GetCharacterData(0, playerData.characterIndex, ENTITY::MAIN);
    auto& mainNewActorData  = GetNewActorData(0, playerData.characterIndex, ENTITY::MAIN);


    if (!activeNewActorData.baseAddr) {
        return;
	}
	auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);

	auto character = activeActorData.character;
	if (character >= CHARACTER::MAX) {
		return;
	}

	auto style = activeActorData.style;
	if (style >= STYLE::MAX) {
		return;
	}

	ExpData* expDataAddr = (character == CHARACTER::DANTE) ? &missionExpDataDante
                           : (character == CHARACTER::VERGIL) ? &missionExpDataVergil
                                                              : 0;

    if (!expDataAddr) {
        return;
    }

    auto& expData = *expDataAddr;

    DebugLogFunction();

	HeldStyleExpData& heldStyleExpData = (character == CHARACTER::DANTE)
		? heldStyleExpDataDante
		: heldStyleExpDataVergil;

    expData.styleLevels[style] = heldStyleExpData.accumulatedStyleLevels[style];
    expData.styleExpPoints[style] = heldStyleExpData.accumulatedStylePoints[style];
}


void UpdatePlayerActorExp(byte8* actorBaseAddr) {
    if (!Enable()) {
        return;
    }

    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

    auto character = actorData.character;
    if (character >= CHARACTER::MAX) {
        return;
    }

    auto style = actorData.style;
    if (style >= STYLE::MAX) {
        return;
    }

    ExpData* expDataAddr = (character == CHARACTER::DANTE)    ? &missionExpDataDante
                           : (character == CHARACTER::VERGIL) ? &missionExpDataVergil
                                                              : 0;

    if (!expDataAddr) {
        return;
    }
    

    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

    auto& expData = *expDataAddr;

    auto& styleLevel     = actorData.styleLevel;
    auto& styleExpPoints = actorData.styleExpPoints;

    DebugLogFunction(actorBaseAddr);


	//Reset
	{
			actorData.styleLevel = 0;
			actorData.styleExpPoints = 0;

			if (character == CHARACTER::DANTE) {
					actorData.activeExpertise[0] = 0xFFFF5E7F;
					actorData.activeExpertise[1] = 0xA7FFAF5F;
					actorData.activeExpertise[2] = 0xAF1FFFF3;
					actorData.activeExpertise[3] = 0xCB9FFFF9;
					actorData.activeExpertise[4] = 0xFBFBFFFE;
					actorData.activeExpertise[5] = 0xFFFFEFFD;
					actorData.activeExpertise[6] = 0xFFE3FEFF;
					actorData.activeExpertise[7] = 0xFFFFFFFF;
			}
			else if (character == CHARACTER::VERGIL) {
					actorData.activeExpertise[0] = 0xF4FFF9CF;
					actorData.activeExpertise[1] = 0xFFC7FE37;
					actorData.activeExpertise[2] = 0xFFFFFFFF;
					actorData.activeExpertise[3] = 0xFFFFFFFF;
					actorData.activeExpertise[4] = 0xFFFFFFFF;
					actorData.activeExpertise[5] = 0xFFFFFFFF;
					actorData.activeExpertise[6] = 0xFFFFFFFF;
					actorData.activeExpertise[7] = 0xFFFFFFFF;
			}

			SetMemory
			(
					actorData.newWeaponLevels,
					0,
					sizeof(actorData.newWeaponLevels)
			);
	}


    if (Max()) {
        if ((actorData.style >= STYLE::SWORDMASTER) && (actorData.style <= STYLE::ROYALGUARD)) {
            actorData.styleLevel     = 2;
            actorData.styleExpPoints = 100000;
        }

        // flag ExpData as unlocked in Arcade 
        SetMemory(actorData.activeExpertise, 0xFF, sizeof(actorData.activeExpertise));
		SetMemory(ExpConfig::missionExpDataDante.unlocks, 1, sizeof(ExpConfig::missionExpDataDante.unlocks));
        SetMemory(ExpConfig::missionExpDataVergil.unlocks, 1, sizeof(ExpConfig::missionExpDataVergil.unlocks));
        for (size_t i = 0; i < 4; i++) {
            ExpConfig::missionExpDataDante.styleLevels[i] = 2;
            ExpConfig::missionExpDataVergil.styleLevels[i] = 2;
        }

        if (actorData.character == CHARACTER::DANTE) {
            for_each(index, WEAPON::EBONY_IVORY, WEAPON_COUNT) {
                actorData.newWeaponLevels[index] = 2;
            }
        }

        return;
    }
    
    if (sessionData.character == actorData.character) { // if Current Main character equates to the campaign being played.
        styleLevel = expData.styleLevels[actorData.style]; // Then we fetch possibly higher Style Level already saved (without Actor System enabled)
    }
    else {
        styleLevel = expData.styleLevels[actorData.style];
    }
	
	if (styleLevel >= 3) {
		styleExpPoints = 100000;
	}
	else {
		styleExpPoints = expData.styleExpPoints[style];
	}

	

    auto UpdateOnce = [&](ExpertiseHelper& helper) {
        actorData.activeExpertise[helper.index] += helper.flags; // Plus instead of or, because a custom bit size is used.
    };

    auto UpdateLoop = [&](ExpertiseHelper* helpers, new_size_t helperCount) {
        for_all(helperIndex, helperCount) {
            auto& helper = helpers[helperIndex];

            UpdateOnce(helper);
        }
    };


     
    if (character == CHARACTER::DANTE) {
        
		switch (style) {
		case STYLE::SWORDMASTER:
		{
			if (styleLevel == 1) {
				UpdateLoop(expertiseHelpersDanteSwordmasterLevel2, countof(expertiseHelpersDanteSwordmasterLevel2));
			}
			else if (styleLevel == 2) {
				UpdateLoop(expertiseHelpersDanteSwordmasterLevel3, countof(expertiseHelpersDanteSwordmasterLevel3));
			}

			break;
		}
		case STYLE::GUNSLINGER:
		{
			if (styleLevel == 1) {
				UpdateLoop(expertiseHelpersDanteGunslingerLevel2, countof(expertiseHelpersDanteGunslingerLevel2));
			}
			else if (styleLevel == 2) {
				UpdateLoop(expertiseHelpersDanteGunslingerLevel3, countof(expertiseHelpersDanteGunslingerLevel3));
			}

			break;
		}
		}


        using namespace UNLOCK_DANTE;

        for_each(index, REBELLION_STINGER_LEVEL_1, EBONY_IVORY_LEVEL_2) {
            auto& unlock = expData.unlocks[index];
            if (!unlock) {
                continue;
            }

            auto& helper = expertiseHelpersDante[index];

            UpdateOnce(helper);
        }


        for_each(index, EBONY_IVORY_LEVEL_2, COUNT) {
            auto& unlock = expData.unlocks[index];
            if (!unlock) {
                continue;
            }

            auto& helper = levelHelpers[(index - EBONY_IVORY_LEVEL_2)];

            actorData.newWeaponLevels[helper.index] = helper.level;
        }
    } else if (character == CHARACTER::VERGIL) {
        using namespace UNLOCK_VERGIL;

        for_all(index, COUNT) {
            auto& unlock = expData.unlocks[index];
            if (!unlock) {
                continue;
            }

            auto& helper = expertiseHelpersVergil[index];

            UpdateOnce(helper);
        }
    }
}


void UpdatePlayerActorExps() {
    if (!Enable()) {
        return;
    }


    DebugLogFunction();

    old_for_all(uint8, playerIndex, PLAYER_COUNT) {
        old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
            old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                auto& playerData = GetPlayerData(playerIndex);

                auto& characterData = GetCharacterData(playerIndex, characterIndex, entityIndex);
                auto& newActorData  = GetNewActorData(playerIndex, characterIndex, entityIndex);

                auto& activeCharacterData = GetCharacterData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
                auto& activeNewActorData  = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

                auto& leadCharacterData = GetCharacterData(playerIndex, 0, ENTITY::MAIN);
                auto& leadNewActorData  = GetNewActorData(playerIndex, 0, ENTITY::MAIN);

                auto& mainCharacterData = GetCharacterData(playerIndex, characterIndex, ENTITY::MAIN);
                auto& mainNewActorData  = GetNewActorData(playerIndex, characterIndex, ENTITY::MAIN);


                if (!newActorData.baseAddr) {
                    continue;
                }
                auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

                UpdatePlayerActorExp(actorData);
            }
        }
    }
}

void TransferUnlocksToActorSystem() {
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
    // This is to be called when saving the game on Vanilla, so that unlocks you may have bought in Vanilla get transferred to the Actor System.

    // If not in Actor System
    if (activeConfig.Actor.enable) {
        return;
    }
	auto saveIndex = g_saveIndex;
	if (saveIndex >= SAVE_COUNT) {
		return;
	}

	if (sessionData.character == CHARACTER::DANTE) {

		// Unlock Moves from Vanilla
		for (int index = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1; index < UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; ++index) {
			const ExpertiseHelper& helper = expertiseHelpersDante[index];

			// Check if the specific bit in the expertise array is set and if the unlock array does not have it set to true
			if (sessionData.expertise[helper.index] & helper.flags && !savedExpDataDante[saveIndex].unlocks[index]) {

				// Set the corresponding unlock flag to true
                savedExpDataDante[saveIndex].unlocks[index] = true;
			}
		}

		// Unlock Weapon Levels from Vanilla
		for (int index = UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; index < UNLOCK_DANTE::COUNT; ++index) {
			const LevelHelper& helper = levelHelpers[(index - UNLOCK_DANTE::EBONY_IVORY_LEVEL_2)];
			uint8 weaponLevel = 0;

			if (index % 2) {
				weaponLevel = 1;
			}
			else {
				weaponLevel = 2;
			}

			// Check if the current weapon level matches the helper's level
			if (sessionData.rangedWeaponLevels[(helper.index - 5)] >= weaponLevel && !savedExpDataDante[saveIndex].unlocks[index]) {
                savedExpDataDante[saveIndex].unlocks[index] = true;
			}
		}


	}
	else if (sessionData.character == CHARACTER::VERGIL) {

		// Unlock Moves from Vanilla Vergil Edition
		for (int index = 0; index < UNLOCK_VERGIL::COUNT; ++index) {
			const ExpertiseHelper& helper = expertiseHelpersVergil[index];


			if (sessionData.expertise[helper.index] & helper.flags && !savedExpDataVergil[saveIndex].unlocks[index]) {

                savedExpDataVergil[saveIndex].unlocks[index] = true;
			}
		}
	}

	using namespace rapidjson;
	using namespace JSON;


	ToJSON();


	StringBuffer stringBuffer;
	PrettyWriter<StringBuffer> prettyWriter(stringBuffer);

    crimsonConfigRoot.Accept(prettyWriter);


	auto name = stringBuffer.GetString();
	auto size = strlen(name);

	if (!SaveFile(location, name, size)) {
		Log("SaveFile failed.");
	}
    
}

void TransferUnlocksToVanilla() {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	// Only apply this when the Actor System is enabled
	if (!activeConfig.Actor.enable) {
		return;
	}

	auto saveIndex = g_saveIndex;
	if (saveIndex >= SAVE_COUNT) {
		return;
	}

    // SESSION DATA
	if (sessionData.character == CHARACTER::DANTE) {
		// Sync Move Unlocks (Crimson to Vanilla)
		for (int index = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1; index < UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; ++index) {
			const ExpertiseHelper& helper = expertiseHelpersDante[index];

			if (sessionExpDataDante.unlocks[index]) {
				sessionData.expertise[helper.index] |= helper.flags;
			} else {
				sessionData.expertise[helper.index] &= ~helper.flags;
			}
		}

		// Sync Weapon Levels (Crimson to Vanilla)
		for (int index = UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; index < UNLOCK_DANTE::COUNT; index += 2) {
			const LevelHelper& helper = levelHelpers[(index - UNLOCK_DANTE::EBONY_IVORY_LEVEL_2)];
			uint32& weaponLevel = sessionData.rangedWeaponLevels[(helper.index - 5)];

			if (sessionExpDataDante.unlocks[index + 1]) {
				weaponLevel = 2;
			} else if (sessionExpDataDante.unlocks[index]) {
				weaponLevel = 1;
			} else {
				weaponLevel = 0;
			}
		}

		// Sync Style EXP (Crimson to Vanilla)
		for (int style = STYLE::SWORDMASTER; style <= STYLE::ROYALGUARD; ++style) {
			sessionData.styleLevels[style] = sessionExpDataDante.styleLevels[style];
			sessionData.styleExpPoints[style] = sessionExpDataDante.styleExpPoints[style];
		}
	}

	else if (sessionData.character == CHARACTER::VERGIL) {
		// Sync Move Unlocks (Crimson to Vanilla)
		for (int index = 0; index < UNLOCK_VERGIL::COUNT; ++index) {
			const ExpertiseHelper& helper = expertiseHelpersVergil[index];

			if (sessionExpDataVergil.unlocks[index]) {
				sessionData.expertise[helper.index] |= helper.flags;
			} else {
				sessionData.expertise[helper.index] &= ~helper.flags;
			}
		}

		// Sync Style EXP (Crimson to Vanilla)
		for (int style = STYLE::DARK_SLAYER; style <= STYLE::DARK_SLAYER; ++style) {
			sessionData.styleLevels[style] = sessionExpDataVergil.styleLevels[style];
			sessionData.styleExpPoints[style] = sessionExpDataVergil.styleExpPoints[style];
		}
	}

	auto savingInGameDataAddr = *reinterpret_cast<byte8**>(appBaseAddr + 0xCF2548);
	if (!savingInGameDataAddr) {
		return;
	}
	auto& savingInGameData = *reinterpret_cast<SavingInGameData*>(savingInGameDataAddr);

    // SAVING-IN-GAME DATA
	if (sessionData.character == CHARACTER::DANTE) {
		// Sync Move Unlocks (Crimson to Vanilla)
		for (int index = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1; index < UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; ++index) {
			const ExpertiseHelper& helper = expertiseHelpersDante[index];

			if (sessionExpDataDante.unlocks[index]) {
				savingInGameData.expertise[helper.index] |= helper.flags;
			} else {
				sessionData.expertise[helper.index] &= ~helper.flags;
				savingInGameData.expertise[helper.index] &= ~helper.flags;
			}
		}
	}
    else if (sessionData.character == CHARACTER::VERGIL) {
        // Sync Move Unlocks (Crimson to Vanilla)
        for (int index = 0; index < UNLOCK_VERGIL::COUNT; ++index) {
            const ExpertiseHelper& helper = expertiseHelpersVergil[index];

            if (sessionExpDataVergil.unlocks[index]) {
                savingInGameData.expertise[helper.index] |= helper.flags;
            } else {
                savingInGameData.expertise[helper.index] &= ~helper.flags;
            }
        }
    }
}

void InitializeCrimsonExpFromVanilla() {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	if (sessionData.character == CHARACTER::DANTE) {
        for (int i = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1; i < UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; ++i) {
			const auto& helper = expertiseHelpersDante[i];
			if (sessionData.expertise[helper.index] & helper.flags)
				sessionExpDataDante.unlocks[i] = true;
		}

		for (int i = STYLE::SWORDMASTER; i <= STYLE::ROYALGUARD; ++i) {
			sessionExpDataDante.styleExpPoints[i] = sessionData.styleExpPoints[i];
			sessionExpDataDante.styleLevels[i] = sessionData.styleLevels[i];
		}

		for (int index = UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; index < UNLOCK_DANTE::COUNT; ++index) {
			const LevelHelper& helper = levelHelpers[(index - UNLOCK_DANTE::EBONY_IVORY_LEVEL_2)];
			uint8 weaponLevel = 0;

			if (index % 2) {
				weaponLevel = 1;
			} else {
				weaponLevel = 2;
			}

			// Check if the current weapon level matches the helper's level
			if (sessionData.rangedWeaponLevels[(helper.index - 5)] >= weaponLevel && !sessionExpDataDante.unlocks[index]) {
				sessionExpDataDante.unlocks[index] = true;
			}
		}

		sessionExpDataDante.hasPairedWithActorSystem = true;
	} else if (sessionData.character == CHARACTER::VERGIL) {
		for (int i = 0; i < UNLOCK_VERGIL::COUNT; ++i) {
			const auto& helper = expertiseHelpersVergil[i];
			if (sessionData.expertise[helper.index] & helper.flags)
				sessionExpDataVergil.unlocks[i] = true;
		}

		sessionExpDataVergil.styleExpPoints[STYLE::DARK_SLAYER] = sessionData.styleExpPoints[STYLE::DARK_SLAYER];
		sessionExpDataVergil.styleLevels[STYLE::DARK_SLAYER] = sessionData.styleLevels[STYLE::DARK_SLAYER];

		sessionExpDataVergil.hasPairedWithActorSystem = true;
	}
}

void MaintainUnlockAndExpertiseParity() {
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
    // This is to be called when loading the save to maintain parity between the Vanilla System and Actor System unlocks

	if (activeConfig.Actor.enable &&
		((sessionData.character == CHARACTER::DANTE && !sessionExpDataDante.hasPairedWithActorSystem) ||
			(sessionData.character == CHARACTER::VERGIL && !sessionExpDataVergil.hasPairedWithActorSystem))) {

		std::cout << "[Crimson] Initializing from Vanilla due to missing or reset session data.\n";
		InitializeCrimsonExpFromVanilla();
	}

    if (activeConfig.Actor.enable) {
        if (sessionData.character == CHARACTER::DANTE) {
            
            // Unlock Moves from Vanilla
			for (int index = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1; index < UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; ++index) {
                const ExpertiseHelper& helper = expertiseHelpersDante[index];

				// Check if the specific bit in the expertise array is set and if the unlock array does not have it set to true
				if (sessionData.expertise[helper.index] & helper.flags && !sessionExpDataDante.unlocks[index]) {

					// Set the corresponding unlock flag to true
					//sessionExpDataDante.unlocks[index] = true;
				}
			}

            // Unlock Weapon Levels from Vanilla
            for (int index = UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; index < UNLOCK_DANTE::COUNT; ++index) {
                const LevelHelper& helper = levelHelpers[(index - UNLOCK_DANTE::EBONY_IVORY_LEVEL_2)];
                uint8 weaponLevel = 0;

                if (index % 2) {
                    weaponLevel = 1;
                }
                else {
                    weaponLevel = 2;
                }

                // Check if the current weapon level matches the helper's level
                if (sessionData.rangedWeaponLevels[(helper.index - 5)] >= weaponLevel  && !sessionExpDataDante.unlocks[index]) {
                    //sessionExpDataDante.unlocks[index] = true;
                }
            }

            // Sync Style EXP and Levels
            for (int style = STYLE::SWORDMASTER; style <= STYLE::ROYALGUARD; ++style) {

				sessionExpDataDante.styleExpPoints[style] = (std::max)(sessionExpDataDante.styleExpPoints[style], sessionData.styleExpPoints[style]);
				sessionExpDataDante.styleLevels[style] = (std::max)(sessionExpDataDante.styleLevels[style], sessionData.styleLevels[style]);
            }

            // hasPairedWithActorSystem guarantees the pairing with the actor has occurred at least once 
            // before pairing the moves from the Actor System to vanilla, so that the moves from vanilla
            // won't get suddenly erased if someone has started Crimson from Vanilla.
            sessionExpDataDante.hasPairedWithActorSystem = true;

            TransferUnlocksToVanilla();
        }
        else if (sessionData.character == CHARACTER::VERGIL) {
			
			// Unlock Moves from Vanilla Vergil Edition
			for (int index = 0; index < UNLOCK_VERGIL::COUNT; ++index) {
				const ExpertiseHelper& helper = expertiseHelpersVergil[index];

				
				if (sessionData.expertise[helper.index] & helper.flags && !sessionExpDataVergil.unlocks[index]) {

					sessionExpDataVergil.unlocks[index] = true;
				}
			}

            sessionExpDataVergil.styleExpPoints[STYLE::DARK_SLAYER] = (std::max)(sessionExpDataVergil.styleExpPoints[STYLE::DARK_SLAYER], sessionData.styleExpPoints[STYLE::DARK_SLAYER]);
            sessionExpDataVergil.styleLevels[STYLE::DARK_SLAYER] = (std::max)(sessionExpDataVergil.styleLevels[STYLE::DARK_SLAYER], sessionData.styleLevels[STYLE::DARK_SLAYER]);

            sessionExpDataVergil.hasPairedWithActorSystem = true;
        }
		
   
    }
    else { // Not in actor System

        if (sessionData.character == CHARACTER::DANTE && sessionExpDataDante.hasPairedWithActorSystem) {

			// Reverse operation: Set expertise flags based on unlocked moves 
			for (int index = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1; index < UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; ++index) {
				const ExpertiseHelper& helper = expertiseHelpersDante[index];

				// Check if the unlock flag is set to true and if the expertise does not already have that unlock
				// if it's true, unlock move on Vanilla from the Actor System
				if (sessionExpDataDante.unlocks[index] && !(sessionData.expertise[helper.index] & helper.flags)) {

					sessionData.expertise[helper.index] += helper.flags;
				}
				else if (!sessionExpDataDante.unlocks[index] && (sessionData.expertise[helper.index] & helper.flags)) {

					// if you've sold the move on the Actor System, disable it on vanilla
					sessionData.expertise[helper.index] -= helper.flags;
				}

			}

			// Reverse operation: Set weapon levels based on unlocked weapon levels
			for (int index = UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; index < UNLOCK_DANTE::COUNT; index += 2) {
				const LevelHelper& helper = levelHelpers[(index - UNLOCK_DANTE::EBONY_IVORY_LEVEL_2)];
				uint32& weaponLevel = sessionData.rangedWeaponLevels[(helper.index - 5)];

				// Check if the next index is within bounds
				if (index + 1 < UNLOCK_DANTE::COUNT && sessionExpDataDante.unlocks[index + 1]) {
					weaponLevel = 2; 
				}
				else if (sessionExpDataDante.unlocks[index]) {
					weaponLevel = 1; 
				}
				else {
					weaponLevel = 0; 
				}
			}


			for (int style = STYLE::SWORDMASTER; style <= STYLE::ROYALGUARD; ++style) {

                sessionData.styleExpPoints[style] = sessionExpDataDante.styleExpPoints[style];
                sessionData.styleLevels[style] = sessionExpDataDante.styleLevels[style];
			}
        }
        else if (sessionData.character == CHARACTER::VERGIL && sessionExpDataVergil.hasPairedWithActorSystem) {

//          // Reverse Operation: Vergil Edition
			for (int index = 0; index < UNLOCK_VERGIL::COUNT; ++index) {
				const ExpertiseHelper& helper = expertiseHelpersVergil[index];

				if (sessionExpDataVergil.unlocks[index] && !(sessionData.expertise[helper.index] & helper.flags)) {

					sessionData.expertise[helper.index] += helper.flags;
				}
				else if (!sessionExpDataVergil.unlocks[index] && (sessionData.expertise[helper.index] & helper.flags)) {

					// if you've sold the move on the Actor System, disable it on vanilla
					sessionData.expertise[helper.index] -= helper.flags;
				}

			}

            sessionData.styleExpPoints[STYLE::DARK_SLAYER] = sessionExpDataVergil.styleExpPoints[STYLE::DARK_SLAYER];
            sessionData.styleLevels[STYLE::DARK_SLAYER] = sessionExpDataVergil.styleLevels[STYLE::DARK_SLAYER];

        }

    }

 	std::cout << "Exp Paired! " << std::endl;

}

void MarkAsPairedWithActorSystem() {
	// This function serves to guarantee new saves will be marked as hasPairedWithActorSystem

	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	if (!activeConfig.Actor.enable) {
		return;
	}

	auto& sessionExpData =
		(sessionData.character == CHARACTER::DANTE)
		? ExpConfig::sessionExpDataDante
		: ExpConfig::sessionExpDataVergil;

	sessionExpData.hasPairedWithActorSystem = true;

    std::cout << "Marked" << std::endl;

}



namespace Exp {

void InitSession() {
    if (!Enable()) {
        return;
    }

    LogFunction();

    // SetCharacter can fire before this, so read the campaign character here too.
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
    for_all(playerIndex, PLAYER_COUNT) {
        // Arcade keeps its own loadout in the extra profile slot, story uses the queued profile.
        if (activeConfig.Arcade.enable) {
            ApplyCampaignProfile(ExpConfig::profiles[SAVE_COUNT][playerIndex], activeConfig.Arcade.character);
            sessionProfileData[playerIndex] = ExpConfig::profiles[SAVE_COUNT][playerIndex];
        } else {
            // New game starts from defaults, it isn't attached to a slot until the first save.
            g_newGamePending = true;
            PlayerProfileData fresh = {};
            old_for_all(uint8, profileIndex, PROFILE_COUNT) {
                ApplyDefaultPlayerData(fresh.playerData[profileIndex], profileIndex);
            }
            ApplyCampaignProfile(fresh, sessionData.character);
            sessionProfileData[playerIndex] = fresh;
        }
        missionProfileData[playerIndex] = sessionProfileData[playerIndex];
        queuedConfig.Actor.playerProfileData[playerIndex] = missionProfileData[playerIndex];
        activeConfig.Actor.playerProfileData[playerIndex] = missionProfileData[playerIndex];
    }
    sessionExpDataDante  = {};
    sessionExpDataVergil = {};
    //Hitch says he doesn't know if these are necessary yet.
    //JSON::CreateDefaultProfile(sessionExpDataDante.profileData);
    //JSON::CreateDefaultProfile(sessionExpDataVergil.profileData);
}

void SceneMain() {
    if (!Enable()) {
        return;
    }

    LogFunction();
    Exp::InitSession();
    //missionExpDataDante = sessionExpDataDante;
    //missionExpDataVergil = sessionExpDataVergil;
    //makes arcade mode not scuffed.

}

void SceneMissionStart() {
    if (!Enable()) {
        return;
    }

    LogFunction();

    missionExpDataDante  = sessionExpDataDante;
    missionExpDataVergil = sessionExpDataVergil;
    //makes arcade mode not scuffed.
    if (Max())
        return;

    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
    ApplyCampaignProfileAll(sessionData.character, g_newGamePending);
    g_newGamePending = false;
    for_all(playerIndex, PLAYER_COUNT) {
        missionProfileData[playerIndex] = queuedConfig.Actor.playerProfileData[playerIndex];
    }
}

void SceneMissionResult() {
    if (!Enable()) {
        return;
    }

    LogFunction();

    sessionExpDataDante  = missionExpDataDante;
    sessionExpDataVergil = missionExpDataVergil;

    for_all(playerIndex, PLAYER_COUNT) {
        missionProfileData[playerIndex] = queuedConfig.Actor.playerProfileData[playerIndex];
        sessionProfileData[playerIndex] = missionProfileData[playerIndex];
    }


}

void IncStyleExpPoints(byte8* actorBaseAddr) {
    if (!Enable()) {
        return;
    }

    DebugLogFunction(actorBaseAddr);

    SavePlayerActorExp();
}

}; // namespace Exp
} // namespace ExpConfig
