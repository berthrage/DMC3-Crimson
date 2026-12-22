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
#include "CrimsonReversedCalls.hpp"
#include "Utility/Detour.hpp"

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

static uint32 s_sessionDanteDoppelgangerDelays[PLAYER_COUNT] = {};
static uint32 s_savedDanteDoppelgangerDelays[SAVE_COUNT][PLAYER_COUNT] = {};

bool g_newGamePending = false;

inline bool Enable() {
    return activeConfig.Actor.enable;
}

bool Max() {
    return (activeConfig.absoluteUnit || activeConfig.Arcade.enable);
}

uint32 GetDanteDoppelgangerDelay(uint8 playerIndex) {
    if (playerIndex >= PLAYER_COUNT) {
        Log("Invalid Dante Doppelganger player index %u", static_cast<unsigned>(playerIndex));
        return 0;
    }

    return s_sessionDanteDoppelgangerDelays[playerIndex];
}

void SetDanteDoppelgangerDelay(uint8 playerIndex, uint32 delay) {
    if (playerIndex >= PLAYER_COUNT || delay >= DANTE_DOPPELGANGER_DELAY_COUNT) {
        Log("Invalid Dante Doppelganger selection: player=%u delay=%u", static_cast<unsigned>(playerIndex), delay);
        return;
    }

    s_sessionDanteDoppelgangerDelays[playerIndex] = delay;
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

    uint32 defaultDelays[SAVE_COUNT][PLAYER_COUNT] = {};
    CreateArray2<uint32, SAVE_COUNT, PLAYER_COUNT>(crimsonConfigRoot, "danteDoppelgangerDelays", defaultDelays);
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
    SetArray2<uint32, SAVE_COUNT, PLAYER_COUNT>(crimsonConfigRoot["danteDoppelgangerDelays"], s_savedDanteDoppelgangerDelays);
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

    auto& delays = crimsonConfigRoot["danteDoppelgangerDelays"];
    for_all(saveIndex, SAVE_COUNT) {
        for_all(playerIndex, PLAYER_COUNT) {
            auto delay = Get<uint32>(delays[saveIndex][playerIndex]);
            if (delay >= DANTE_DOPPELGANGER_DELAY_COUNT) {
                Log("Invalid saved Dante Doppelganger delay %u: slot=%llu player=%llu", delay, saveIndex, playerIndex);
                delay = 0;
            }
            s_savedDanteDoppelgangerDelays[saveIndex][playerIndex] = delay;
        }
    }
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

static bool WriteExpFile() {
    using namespace rapidjson;
    using namespace JSON;


    ToJSON();


    StringBuffer stringBuffer;
    PrettyWriter<StringBuffer> prettyWriter(stringBuffer);

    crimsonConfigRoot.Accept(prettyWriter);


    auto name = stringBuffer.GetString();
    auto size = strlen(name);

    char tempLocation[sizeof(location) + 5] = {};
    snprintf(tempLocation, sizeof(tempLocation), "%s.tmp", location);

    if (!SaveFile(tempLocation, name, size)) {
        byte32 error = GetLastError();

        Log("SaveFile failed. %X", error);

        if (!DeleteFileA(tempLocation)) {
            byte32 cleanupError = GetLastError();

            Log("DeleteFileA failed. %X", cleanupError);
        }

        SetLastError(error);

        return false;
    }

    if (!MoveFileExA(tempLocation, location, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        byte32 error = GetLastError();

        Log("MoveFileExA failed. %X", error);

        if (!DeleteFileA(tempLocation)) {
            byte32 cleanupError = GetLastError();

            Log("DeleteFileA failed. %X", cleanupError);
        }

        SetLastError(error);

        return false;
    }

    return true;
}

void SaveArcadeProfile() {
    // Arcade has no game save, so its slot is written on change.
    WriteExpFile();
}

// Mid-mission shop edits live in missionExpData, sync them before we publish to the native payload
void SyncSessionExpFromMission() {
    if (!Enable() || Max() || g_scene != SCENE::GAME) {
        return;
    }

    sessionExpDataDante  = missionExpDataDante;
    sessionExpDataVergil = missionExpDataVergil;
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
        SyncSessionExpFromMission();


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
        CopyMemory(s_savedDanteDoppelgangerDelays[saveIndex], s_sessionDanteDoppelgangerDelays, sizeof(s_sessionDanteDoppelgangerDelays));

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

    const bool wroteExpFile = WriteExpFile();

    Log("ProgressionTrace saveExp scene=%u saveIndex=%llu campaign=%u mission=%u companionWrite=%s",
        static_cast<unsigned>(g_scene), saveIndex, static_cast<unsigned>(sessionData.character), sessionData.mission, wroteExpFile ? "ok" : "fail");
}

static void LogCompanionRead(const char* status) {
    if (g_scene == SCENE::BOOT) {
        Log("ProgressionTrace companionRead status=%s scene=%u path=%s", status, static_cast<unsigned>(g_scene), location);
    } else {
        Log("ProgressionTrace companionRead status=%s scene=%u saveIndex=%llu path=%s", status, static_cast<unsigned>(g_scene), g_saveIndex, location);
    }
}

void LoadExp() {
    g_newGamePending = false;
    SetMemory(s_sessionDanteDoppelgangerDelays, 0, sizeof(s_sessionDanteDoppelgangerDelays));

    LogFunction();

    using namespace rapidjson;
    using namespace JSON;


    auto file = LoadFile(location);
    if (!file) {
        Log("LoadFile failed.");
        LogCompanionRead("missing");

        CreateMembers();

        SaveExp();

        return;
    }


    auto name = const_cast<const char*>(reinterpret_cast<char*>(file));

    if (crimsonConfigRoot.Parse(name).HasParseError()) {
        Log("Parse failed.");
        LogCompanionRead("parse-failed");

        return;
    }

    LogCompanionRead("loaded");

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
    CopyMemory(s_sessionDanteDoppelgangerDelays, s_savedDanteDoppelgangerDelays[saveIndex], sizeof(s_sessionDanteDoppelgangerDelays));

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

struct DerivedStyleMask {
    uint8 word;
    byte32 mask;
};

// Actor-only style masks, not stored purchase bits.
constexpr DerivedStyleMask kDanteSwordmasterLevel2[] = {
    {0, 0x8000}, // Sword Pierce
    {1, 0x1000}, // Crystal
    {2, 0x10000004}, // Crawler and Feedback
    {3, 0x30000000}, // Ground and Air Volcano
};

constexpr DerivedStyleMask kDanteSwordmasterLevel3[] = {
    {0, 0x8000}, // Sword Pierce
    {1, 0x5000}, // Crystal and Ice Age
    {2, 0x5000000C}, // Crawler and Tempest; Feedback and Distortion
    {3, 0x30000000}, // Ground and Air Volcano
    {4, 0x1}, // Real Impact
    {6, 0x100}, // Dance Macabre
};

constexpr DerivedStyleMask kDanteGunslingerLevel2[] = {
    {4, 0x4000000}, // Artemis Sphere
    {5, 0x1000}, // Kalina Ann Grapple
};

constexpr DerivedStyleMask kDanteGunslingerLevel3[] = {
    {4, 0x4040000}, // Artemis Sphere and Shotgun Gun Stinger
    {5, 0x1002}, // Kalina Ann Grapple and Spiral Sniper
};

template <size_t N>
constexpr void ApplyDerivedMasks(const DerivedStyleMask (&masks)[N], byte32 (&words)[8]) {
    for (size_t index = 0; index < N; ++index) {
        words[masks[index].word] |= masks[index].mask;
    }
}

constexpr void ApplyDanteStyleMasks(uint8 style, uint32 styleLevel, byte32 (&words)[8]) {
    if (style == STYLE::SWORDMASTER) {
        if (styleLevel == 1) ApplyDerivedMasks(kDanteSwordmasterLevel2, words);
        else if (styleLevel == 2) ApplyDerivedMasks(kDanteSwordmasterLevel3, words);
    }
    else if (style == STYLE::GUNSLINGER) {
        if (styleLevel == 1) ApplyDerivedMasks(kDanteGunslingerLevel2, words);
        else if (styleLevel == 2) ApplyDerivedMasks(kDanteGunslingerLevel3, words);
    }
}

constexpr byte32 kDanteDefaultExpertise[8] = {
    0xFFFF5E7F, 0xA7FFAF5F, 0xAF1FFFF3, 0xCB9FFFF9,
    0xFBFBFFFE, 0xFFFFEFFD, 0xFFE3FEFF, 0xFFFFFFFF,
};

constexpr byte32 kVergilDefaultExpertise[8] = {
    0xF4FFF9CF, 0xFFC7FE37, 0xFFFFFFFF, 0xFFFFFFFF,
    0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
};

constexpr ShopUnlockEntry kDanteDevilArms[] = {
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::SPRINT, .name = "Sprint",
        .description = "Sprints out of combat, similar to DMC4 and 5's Speed Ability.",
        .price = 3000, .extraMoveGated = true,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::ECSTASY_AIR_TAUNT, .name = "Ecstasy Air Taunt",
        .description = "With any Weapon or Style: Press Taunt button while in air.",
        .price = 10000, .extraMoveGated = true,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1, .name = "Rebellion Stinger Level 1",
        .description = "", .price = 2500, .nextTier = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_2,
        .children = { UNLOCK_DANTE::REBELLION_STINGER_AIR, -1, -1, -1, -1 },
        .native = NativeUnlock::Expertise(7), // activeExpertise[0], Bit 7: Rebellion Stinger Level 1 (0x00000080)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_2, .name = "Rebellion Stinger Level 2",
        .description = "", .price = 10000, .prerequisite = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1,
        .native = NativeUnlock::Expertise(8), // activeExpertise[0], Bit 8: Rebellion Stinger Level 2 (0x00000100)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::REBELLION_STINGER_AIR, .name = "Rebellion Air Stinger",
        .description = "Lock On + Forward + Melee while in air.",
        .price = 5000, .prerequisite = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1,
        .extraMoveGated = true,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::REBELLION_DRIVE, .name = "Rebellion Drive",
        .description = "", .price = 10000, .nextTier = UNLOCK_DANTE::REBELLION_OVERDRIVE,
        .native = NativeUnlock::Expertise(13), // activeExpertise[0], Bit 13: Rebellion Drive (0x00002000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::REBELLION_OVERDRIVE, .name = "Rebellion Overdrive",
        .description = "Hold Melee during Drive to charge, then while releasing the projectile, press Melee again to perform Overdrive.\nQuick Drive can also be held to charge for 1s, then press Melee during the swing for Overdrive.",
        .price = 10000, .prerequisite = UNLOCK_DANTE::REBELLION_DRIVE,
        .extraMoveGated = true,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::REBELLION_AIR_HIKE, .name = "Air Hike",
        .description = "", .price = 20000,
        .native = NativeUnlock::Expertise(210), // activeExpertise[6], Bit 18: Rebellion Air Hike (0x00040000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::CERBERUS_REVOLVER_LEVEL_2, .name = "Cerberus Revolver Level 2",
        .description = "", .price = 15000, .devilArm = DEVILARMUNLOCKS::CERBERUS,
        .native = NativeUnlock::Expertise(39), // activeExpertise[1], Bit 7: Cerberus Revolver Level 2 (0x00000080)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::CERBERUS_REVOLVER_AIR, .name = "Cerberus Air Revolver",
        .description = "Lock On + Forward + Melee while in air.",
        .price = 5000, .devilArm = DEVILARMUNLOCKS::CERBERUS,
        .extraMoveGated = true,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::CERBERUS_WINDMILL, .name = "Cerberus Windmill",
        .description = "", .price = 7500, .devilArm = DEVILARMUNLOCKS::CERBERUS,
        .native = NativeUnlock::Expertise(37), // activeExpertise[1], Bit 5: Cerberus Windmill (0x00000020)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::AGNI_RUDRA_JET_STREAM_LEVEL_2, .name = "Agni & Rudra Jet-Stream Level 2",
        .description = "", .price = 10000, .nextTier = UNLOCK_DANTE::AGNI_RUDRA_JET_STREAM_LEVEL_3,
        .devilArm = DEVILARMUNLOCKS::AGNI_RUDRA,
        .native = NativeUnlock::Expertise(59), // activeExpertise[1], Bit 27: Agni & Rudra Jet-Stream Level 2 (0x08000000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::AGNI_RUDRA_JET_STREAM_LEVEL_3, .name = "Agni & Rudra Jet-Stream Level 3",
        .description = "", .price = 15000, .prerequisite = UNLOCK_DANTE::AGNI_RUDRA_JET_STREAM_LEVEL_2,
        .devilArm = DEVILARMUNLOCKS::AGNI_RUDRA,
        .native = NativeUnlock::Expertise(60), // activeExpertise[1], Bit 28: Agni & Rudra Jet-Stream Level 3 (0x10000000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::AGNI_RUDRA_WHIRLWIND, .name = "Agni & Rudra Whirlwind",
        .description = "", .price = 7500, .nextTier = UNLOCK_DANTE::AGNI_RUDRA_WHIRLWIND_AIR,
        .devilArm = DEVILARMUNLOCKS::AGNI_RUDRA,
        .native = NativeUnlock::Expertise(62), // activeExpertise[1], Bit 30: Agni & Rudra Whirlwind (0x40000000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::AGNI_RUDRA_WHIRLWIND_AIR, .name = "Agni & Rudra Air Whirlwind",
        .description = "LockOn + Back + Melee while in air",
        .price = 10000, .prerequisite = UNLOCK_DANTE::AGNI_RUDRA_WHIRLWIND,
        .devilArm = DEVILARMUNLOCKS::AGNI_RUDRA,
        .extraMoveGated = true,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::AGNI_RUDRA_AIR_HIKE, .name = "Agni & Rudra Air Hike",
        .description = "", .price = 20000, .devilArm = DEVILARMUNLOCKS::AGNI_RUDRA,
        .native = NativeUnlock::Expertise(211), // activeExpertise[6], Bit 19: Agni & Rudra Air Hike (0x00080000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::NEVAN_REVERB_SHOCK_LEVEL_1, .name = "Nevan Reverb Shock Level 1",
        .description = "", .price = 7500, .nextTier = UNLOCK_DANTE::NEVAN_REVERB_SHOCK_LEVEL_2,
        .devilArm = DEVILARMUNLOCKS::NEVAN,
        .native = NativeUnlock::Expertise(86), // activeExpertise[2], Bit 22: Nevan Reverb Shock Level 1 (0x00400000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::NEVAN_REVERB_SHOCK_LEVEL_2, .name = "Nevan Reverb Shock Level 2",
        .description = "", .price = 15000, .prerequisite = UNLOCK_DANTE::NEVAN_REVERB_SHOCK_LEVEL_1,
        .devilArm = DEVILARMUNLOCKS::NEVAN,
        .native = NativeUnlock::Expertise(87), // activeExpertise[2], Bit 23: Nevan Reverb Shock Level 2 (0x00800000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::NEVAN_BAT_RIFT_LEVEL_2, .name = "Nevan Bat Rift Level 2",
        .description = "", .price = 10000, .devilArm = DEVILARMUNLOCKS::NEVAN,
        .native = NativeUnlock::Expertise(85), // activeExpertise[2], Bit 21: Nevan Bat Rift Level 2 (0x00200000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::NEVAN_AIR_RAID, .name = "Nevan Air Raid",
        .description = "", .price = 20000, .devilArm = DEVILARMUNLOCKS::NEVAN,
        .native = NativeUnlock::Expertise(98), // activeExpertise[3], Bit 2: Nevan Air Raid (0x00000004)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::NEVAN_VOLUME_UP, .name = "Nevan Volume Up",
        .description = "", .price = 20000, .devilArm = DEVILARMUNLOCKS::NEVAN,
        .native = NativeUnlock::Expertise(97), // activeExpertise[3], Bit 1: Nevan Volume Up (0x00000002)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::BEOWULF_STRAIGHT_LEVEL_2, .name = "Beowulf Straight Level 2",
        .description = "", .price = 10000, .devilArm = DEVILARMUNLOCKS::BEOWULF,
        .native = NativeUnlock::Expertise(122), // activeExpertise[3], Bit 26: Beowulf Straight Level 2 (0x04000000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::BEOWULF_BEAST_UPPERCUT, .name = "Beowulf Beast Uppercut",
        .description = "", .price = 7500, .nextTier = UNLOCK_DANTE::BEOWULF_RISING_DRAGON,
        .devilArm = DEVILARMUNLOCKS::BEOWULF,
        .native = NativeUnlock::Expertise(117), // activeExpertise[3], Bit 21: Beowulf Beast Uppercut (0x00200000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::BEOWULF_RISING_DRAGON, .name = "Beowulf Rising Dragon",
        .description = "", .price = 15000, .prerequisite = UNLOCK_DANTE::BEOWULF_BEAST_UPPERCUT,
        .nextTier = UNLOCK_DANTE::BEOWULF_RISING_DRAGON_AIR,
        .devilArm = DEVILARMUNLOCKS::BEOWULF,
        .native = NativeUnlock::Expertise(118), // activeExpertise[3], Bit 22: Beowulf Rising Dragon (0x00400000)
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::BEOWULF_RISING_DRAGON_AIR, .name = "Beowulf Air Dragon",
        .description = "LockOn + Back + Melee while in air",
        .price = 20000, .prerequisite = UNLOCK_DANTE::BEOWULF_RISING_DRAGON,
        .devilArm = DEVILARMUNLOCKS::BEOWULF,
        .extraMoveGated = true,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteDevilArms,
        .unlockId = UNLOCK_DANTE::BEOWULF_AIR_HIKE, .name = "Beowulf Air Hike",
        .description = "", .price = 20000, .devilArm = DEVILARMUNLOCKS::BEOWULF,
        .native = NativeUnlock::Expertise(212), // activeExpertise[6], Bit 20: Beowulf Air Hike (0x00100000)
    },
};

constexpr ShopUnlockEntry kDanteGuns[] = {
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteGuns,
        .unlockId = UNLOCK_DANTE::EBONY_IVORY_LEVEL_2, .name = "Ebony & Ivory Level 2",
        .description = "", .price = 5000, .nextTier = UNLOCK_DANTE::EBONY_IVORY_LEVEL_3,
        .native = NativeUnlock::Ranged(WEAPON::EBONY_IVORY, 1),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteGuns,
        .unlockId = UNLOCK_DANTE::EBONY_IVORY_LEVEL_3, .name = "Ebony & Ivory Level 3",
        .description = "", .price = 10000, .prerequisite = UNLOCK_DANTE::EBONY_IVORY_LEVEL_2,
        .native = NativeUnlock::Ranged(WEAPON::EBONY_IVORY, 2),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteGuns,
        .unlockId = UNLOCK_DANTE::SHOTGUN_LEVEL_2, .name = "Shotgun Level 2",
        .description = "", .price = 10000, .nextTier = UNLOCK_DANTE::SHOTGUN_LEVEL_3,
        .gun = GUNUNLOCKS::SHOTGUN,
        .native = NativeUnlock::Ranged(WEAPON::SHOTGUN, 1),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteGuns,
        .unlockId = UNLOCK_DANTE::SHOTGUN_LEVEL_3, .name = "Shotgun Level 3",
        .description = "", .price = 20000, .prerequisite = UNLOCK_DANTE::SHOTGUN_LEVEL_2,
        .gun = GUNUNLOCKS::SHOTGUN,
        .native = NativeUnlock::Ranged(WEAPON::SHOTGUN, 2),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteGuns,
        .unlockId = UNLOCK_DANTE::ARTEMIS_LEVEL_2, .name = "Artemis Level 2",
        .description = "", .price = 10000, .nextTier = UNLOCK_DANTE::ARTEMIS_LEVEL_3,
        .gun = GUNUNLOCKS::ARTEMIS,
        .native = NativeUnlock::Ranged(WEAPON::ARTEMIS, 1),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteGuns,
        .unlockId = UNLOCK_DANTE::ARTEMIS_LEVEL_3, .name = "Artemis Level 3",
        .description = "", .price = 20000, .prerequisite = UNLOCK_DANTE::ARTEMIS_LEVEL_2,
        .gun = GUNUNLOCKS::ARTEMIS,
        .native = NativeUnlock::Ranged(WEAPON::ARTEMIS, 2),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteGuns,
        .unlockId = UNLOCK_DANTE::SPIRAL_LEVEL_2, .name = "Spiral Level 2",
        .description = "", .price = 7500, .nextTier = UNLOCK_DANTE::SPIRAL_LEVEL_3,
        .gun = GUNUNLOCKS::SPIRAL,
        .native = NativeUnlock::Ranged(WEAPON::SPIRAL, 1),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteGuns,
        .unlockId = UNLOCK_DANTE::SPIRAL_LEVEL_3, .name = "Spiral Level 3",
        .description = "", .price = 15000, .prerequisite = UNLOCK_DANTE::SPIRAL_LEVEL_2,
        .gun = GUNUNLOCKS::SPIRAL,
        .native = NativeUnlock::Ranged(WEAPON::SPIRAL, 2),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteGuns,
        .unlockId = UNLOCK_DANTE::KALINA_ANN_LEVEL_2, .name = "Kalina Ann Level 2",
        .description = "", .price = 5000, .nextTier = UNLOCK_DANTE::KALINA_ANN_LEVEL_3,
        .gun = GUNUNLOCKS::KALINA_ANN,
        .native = NativeUnlock::Ranged(WEAPON::KALINA_ANN, 1),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteGuns,
        .unlockId = UNLOCK_DANTE::KALINA_ANN_LEVEL_3, .name = "Kalina Ann Level 3",
        .description = "", .price = 10000, .prerequisite = UNLOCK_DANTE::KALINA_ANN_LEVEL_2,
        .gun = GUNUNLOCKS::KALINA_ANN,
        .native = NativeUnlock::Ranged(WEAPON::KALINA_ANN, 2),
    },
};

constexpr ShopStyleEntry kDanteStyles[] = {
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::SWORDMASTER, .styleLevel = STYLE_LEVEL::LEVEL_TWO,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_TWO,
        .name = "Swordmaster Level 2", .description = "", .price = 20000,
        .native = NativeUnlock::StyleLevel(STYLE::SWORDMASTER, STYLE_LEVEL::LEVEL_TWO),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::SWORDMASTER, .styleLevel = STYLE_LEVEL::LEVEL_THREE,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_THREE,
        .moddedChildId = UNLOCK_DANTE::SWORDMASTER_MODDED_MOVES,
        .name = "Swordmaster Level 3", .description = "", .price = 30000,
        .native = NativeUnlock::StyleLevel(STYLE::SWORDMASTER, STYLE_LEVEL::LEVEL_THREE),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::SWORDMASTER, .styleLevel = STYLE_LEVEL::LEVEL_THREE,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_THREE,
        .moddedUnlockId = UNLOCK_DANTE::SWORDMASTER_MODDED_MOVES,
        .name = "Swordmaster Level 4",
        .description = "Air Tornado: With Beowulf: Neutral + Style while in air. Reduces Tornado damage across the board. Carries inertia.",
        .price = 15000,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::GUNSLINGER, .styleLevel = STYLE_LEVEL::LEVEL_TWO,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_TWO,
        .name = "Gunslinger Level 2", .description = "", .price = 20000,
        .native = NativeUnlock::StyleLevel(STYLE::GUNSLINGER, STYLE_LEVEL::LEVEL_TWO),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::GUNSLINGER, .styleLevel = STYLE_LEVEL::LEVEL_THREE,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_THREE,
        .moddedChildId = UNLOCK_DANTE::GUNSLINGER_MODDED_MOVES,
        .name = "Gunslinger Level 3", .description = "", .price = 30000,
        .native = NativeUnlock::StyleLevel(STYLE::GUNSLINGER, STYLE_LEVEL::LEVEL_THREE),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::GUNSLINGER, .styleLevel = STYLE_LEVEL::LEVEL_THREE,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_THREE,
        .moddedUnlockId = UNLOCK_DANTE::GUNSLINGER_MODDED_MOVES,
        .name = "Gunslinger Level 4",
        .description = "Backslide: With Coyote-A: Lock On + Back + Style. Dante performs backslide, hitting enemies behind him.",
        .price = 15000,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::TRICKSTER, .styleLevel = STYLE_LEVEL::LEVEL_TWO,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_TWO,
        .name = "Trickster Level 2", .description = "", .price = 20000,
        .native = NativeUnlock::StyleLevel(STYLE::TRICKSTER, STYLE_LEVEL::LEVEL_TWO),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::TRICKSTER, .styleLevel = STYLE_LEVEL::LEVEL_THREE,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_THREE,
        .moddedChildId = UNLOCK_DANTE::TRICKSTER_MODDED_MOVES,
        .name = "Trickster Level 3", .description = "", .price = 30000,
        .native = NativeUnlock::StyleLevel(STYLE::TRICKSTER, STYLE_LEVEL::LEVEL_THREE),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::TRICKSTER, .styleLevel = STYLE_LEVEL::LEVEL_THREE,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_THREE,
        .moddedUnlockId = UNLOCK_DANTE::TRICKSTER_MODDED_MOVES,
        .name = "Trickster Level 4",
        .description = "Ground Trick: Lock On + Back to Forward + Style.\nDante Teleports to the Ground near the enemy.",
        .price = 15000,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::ROYALGUARD, .styleLevel = STYLE_LEVEL::LEVEL_TWO,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_TWO,
        .name = "Royal Guard Level 2", .description = "", .price = 20000,
        .native = NativeUnlock::StyleLevel(STYLE::ROYALGUARD, STYLE_LEVEL::LEVEL_TWO),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::ROYALGUARD, .styleLevel = STYLE_LEVEL::LEVEL_THREE,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_THREE,
        .moddedChildId = UNLOCK_DANTE::ROYALGUARD_MODDED_MOVES,
        .name = "Royal Guard Level 3", .description = "", .price = 30000,
        .native = NativeUnlock::StyleLevel(STYLE::ROYALGUARD, STYLE_LEVEL::LEVEL_THREE),
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::ROYALGUARD, .styleLevel = STYLE_LEVEL::LEVEL_THREE,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_THREE,
        .moddedUnlockId = UNLOCK_DANTE::ROYALGUARD_MODDED_MOVES,
        .name = "Royal Guard Level 4",
        .description = "DT-Infused Royalguard: Normal Blocks will consume DT instead, until you're low on DT. This will also prevent Guard Breaks by converting them into Normal Blocks.",
        .price = 15000,
    },
    {
        .character = CHARACTER::DANTE, .category = ShopCategory::DanteStyles,
        .styleId = STYLE::DARK_SLAYER,
        .moddedUnlockId = UNLOCK_DANTE::DARKSLAYER_STYLE,
        .name = "Darkslayer Style",
        .description = "Double-tap D-pad Right to enter Darkslayer and use Yamato with the Style button.",
    },
};

constexpr ShopStyleEntry kVergilStyles[] = {
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilStyle,
        .styleId = STYLE::DARK_SLAYER, .styleLevel = STYLE_LEVEL::LEVEL_TWO,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_TWO,
        .name = "Dark Slayer Level 2", .description = "", .price = 20000,
        .native = NativeUnlock::StyleLevel(STYLE::DARK_SLAYER, STYLE_LEVEL::LEVEL_TWO),
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilStyle,
        .styleId = STYLE::DARK_SLAYER, .styleLevel = STYLE_LEVEL::LEVEL_THREE,
        .styleExp = STYLE_LEVEL_EXP::LEVEL_THREE,
        .moddedChildId = UNLOCK_VERGIL::DARK_SLAYER_MODDED_MOVES,
        .name = "Dark Slayer Level 3", .description = "", .price = 30000,
        .native = NativeUnlock::StyleLevel(STYLE::DARK_SLAYER, STYLE_LEVEL::LEVEL_THREE),
    },
};

constexpr ShopUnlockEntry kVergilDevilArms[] = {
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::SPRINT, .name = "Sprint",
        .description = "Sprints out of combat, similar to DMC4 and 5's Speed Ability.",
        .price = 3000, .extraMoveGated = true,
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::SHOOTING_STAR_AIR_TAUNT, .name = "Shooting Star Air Taunt",
        .description = "With any Weapon or Style: Press Taunt button while in air.",
        .price = 10000, .extraMoveGated = true,
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_1, .name = "Yamato Rapid Slash Level 1",
        .description = "", .price = 5000, .nextTier = UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_2,
        .children = { UNLOCK_VERGIL::YAMATO_RISING_STAR, -1, -1, -1, -1 },
        .native = NativeUnlock::Expertise(4), // activeExpertise[0], Bit 4: Yamato Rapid Slash Level 1 (0x00000010)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_2, .name = "Yamato Rapid Slash Level 2",
        .description = "", .price = 15000, .prerequisite = UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_1,
        .gateStyle = STYLE::DARK_SLAYER, .gateLevel = STYLE_LEVEL::LEVEL_THREE,
        .native = NativeUnlock::Expertise(5), // activeExpertise[0], Bit 5: Yamato Rapid Slash Level 2 (0x00000020)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_RISING_STAR, .name = "Yamato Rising Star",
        .description = "During Rapid Slash HOLD Melee.",
        .price = 10000, .prerequisite = UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_1,
        .extraMoveGated = true,
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_HIGH_TIME, .name = "Yamato High Time",
        .description = "Lock On + Back + HOLD Melee",
        .price = 7500, .extraMoveGated = true,
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1, .name = "Yamato Judgement Cut Level 1",
        .description = "", .price = 10000, .nextTier = UNLOCK_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_2,
        .native = NativeUnlock::Expertise(9), // activeExpertise[0], Bit 9: Yamato Judgement Cut Level 1 (0x00000200)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_2, .name = "Yamato Judgement Cut Level 2",
        .description = "", .price = 20000, .prerequisite = UNLOCK_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1,
        .gateStyle = STYLE::DARK_SLAYER, .gateLevel = STYLE_LEVEL::LEVEL_TWO,
        .native = NativeUnlock::Expertise(10), // activeExpertise[0], Bit 10: Yamato Judgement Cut Level 2 (0x00000400)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::BEOWULF_STARFALL_LEVEL_2, .name = "Beowulf Starfall Level 2",
        .description = "", .price = 7500,
        .gateStyle = STYLE::DARK_SLAYER, .gateLevel = STYLE_LEVEL::LEVEL_TWO,
        .native = NativeUnlock::Expertise(24), // activeExpertise[0], Bit 24: Beowulf Starfall Level 2 (0x01000000)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::BEOWULF_RISING_SUN, .name = "Beowulf Rising Sun",
        .description = "", .price = 5000, .nextTier = UNLOCK_VERGIL::BEOWULF_RISING_SUN_AIR,
        .native = NativeUnlock::Expertise(25), // activeExpertise[0], Bit 25: Beowulf Rising Sun (0x02000000)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::BEOWULF_RISING_SUN_AIR, .name = "Beowulf Air Rising Sun",
        .description = "Lock On + Back + Melee while in air",
        .price = 10000, .prerequisite = UNLOCK_VERGIL::BEOWULF_RISING_SUN,
        .extraMoveGated = true,
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_2, .name = "Beowulf Lunar Phase Level 2",
        .description = "", .price = 15000,
        .gateStyle = STYLE::DARK_SLAYER, .gateLevel = STYLE_LEVEL::LEVEL_THREE,
        .native = NativeUnlock::Expertise(27), // activeExpertise[0], Bit 27: Beowulf Lunar Phase Level 2 (0x08000000)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::BEOWULF_LUNAR_PHASE_AIR, .name = "Beowulf Air Lunar Phase",
        .description = "Lock On + Forward + Melee while in air.",
        .price = 20000, .extraMoveGated = true,
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_FORCE_EDGE_HELM_BREAKER_LEVEL_2, .name = "Yamato & Force Edge Helm Breaker Level 2",
        .description = "", .price = 13000,
        .gateStyle = STYLE::DARK_SLAYER, .gateLevel = STYLE_LEVEL::LEVEL_THREE,
        .native = NativeUnlock::Expertise(35), // activeExpertise[1], Bit 3: Yamato & Force Edge Helm Breaker Level 2 (0x00000008)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_1, .name = "Yamato & Force Edge Stinger Level 1",
        .description = "", .price = 5000, .nextTier = UNLOCK_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_2,
        .children = { UNLOCK_VERGIL::YAMATO_FORCE_EDGE_STINGER_AIR, -1, -1, -1, -1 },
        .native = NativeUnlock::Expertise(38), // activeExpertise[1], Bit 6: Yamato & Force Edge Stinger Level 1 (0x00000040)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_2, .name = "Yamato & Force Edge Stinger Level 2",
        .description = "", .price = 10000, .prerequisite = UNLOCK_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_1,
        .gateStyle = STYLE::DARK_SLAYER, .gateLevel = STYLE_LEVEL::LEVEL_TWO,
        .native = NativeUnlock::Expertise(39), // activeExpertise[1], Bit 7: Yamato & Force Edge Stinger Level 2 (0x00000080)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_FORCE_EDGE_STINGER_AIR, .name = "Yamato & Force Edge Air Stinger",
        .description = "Lock On + Forward + Melee while in air.",
        .price = 7500, .prerequisite = UNLOCK_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_1,
        .extraMoveGated = true,
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilDevilArms,
        .unlockId = UNLOCK_VERGIL::YAMATO_FORCE_EDGE_ROUND_TRIP, .name = "Yamato & Force Edge Round Trip",
        .description = "", .price = 10000,
        .native = NativeUnlock::Expertise(40), // activeExpertise[1], Bit 8: Yamato & Force Edge Round Trip (0x00000100)
    },
};

constexpr ShopUnlockEntry kVergilSummonedSwords[] = {
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilSummonedSwords,
        .unlockId = UNLOCK_VERGIL::SUMMONED_SWORDS_LEVEL_2, .name = "Summoned Swords Level 2",
        .description = "", .price = 7500, .nextTier = UNLOCK_VERGIL::SUMMONED_SWORDS_LEVEL_3,
        .native = NativeUnlock::Expertise(51), // activeExpertise[1], Bit 19: Summoned Swords Level 2 (0x00080000)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilSummonedSwords,
        .unlockId = UNLOCK_VERGIL::SUMMONED_SWORDS_LEVEL_3, .name = "Summoned Swords Level 3",
        .description = "", .price = 15000, .prerequisite = UNLOCK_VERGIL::SUMMONED_SWORDS_LEVEL_2,
        .nextTier = UNLOCK_VERGIL::SUMMON_SWORDS_LEVEL_4,
        .native = NativeUnlock::Expertise(52), // activeExpertise[1], Bit 20: Summoned Swords Level 3 (0x00100000)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilSummonedSwords,
        .unlockId = UNLOCK_VERGIL::SUMMON_SWORDS_LEVEL_4, .name = "Summoned Swords Level 4",
        .description = "Increases the speed of summoned swords by 2x, decreases their damage by half and increases hitstop from 3.0 to 8.0.\nExtra Speed DOES NOT apply to Blistering Swords.",
        .price = 20000, .prerequisite = UNLOCK_VERGIL::SUMMONED_SWORDS_LEVEL_3,
        .extraMoveGated = true,
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilSummonedSwords,
        .unlockId = UNLOCK_VERGIL::SPIRAL_SWORDS, .name = "Spiral Swords Level 1",
        .description = "", .price = 20000, .nextTier = UNLOCK_VERGIL::STORM_SWORDS_MODDED,
        .native = NativeUnlock::Expertise(53), // activeExpertise[1], Bit 21: Spiral Swords Level 1 (0x00200000)
    },
    {
        .character = CHARACTER::VERGIL, .category = ShopCategory::VergilSummonedSwords,
        .unlockId = UNLOCK_VERGIL::STORM_SWORDS_MODDED, .name = "Storm Swords Level 2",
        .description = "Makes Storm Swords Launch Enemies. 60.0 displacement damage per sword hit.\nDisplacement damage changes to 60.0 per sword from 0.0.",
        .price = 10000, .prerequisite = UNLOCK_VERGIL::SPIRAL_SWORDS,
        .extraMoveGated = true,
    },
};

template <size_t N>
constexpr bool ContainsUnlockEntry(const ShopUnlockEntry (&entries)[N], const ShopUnlockEntry& entry) {
    for (size_t index = 0; index < N; ++index) {
        if (&entries[index] == &entry) return true;
    }
    return false;
}

template <size_t N>
constexpr bool ContainsStyleEntry(const ShopStyleEntry (&entries)[N], const ShopStyleEntry& entry) {
    for (size_t index = 0; index < N; ++index) {
        if (&entries[index] == &entry) return true;
    }
    return false;
}

constexpr bool IsAcceptedUnlockEntry(const ShopUnlockEntry& entry) {
    switch (entry.category) {
    case ShopCategory::DanteDevilArms: return ContainsUnlockEntry(kDanteDevilArms, entry);
    case ShopCategory::DanteGuns: return ContainsUnlockEntry(kDanteGuns, entry);
    case ShopCategory::VergilDevilArms: return ContainsUnlockEntry(kVergilDevilArms, entry);
    case ShopCategory::VergilSummonedSwords: return ContainsUnlockEntry(kVergilSummonedSwords, entry);
    default: return false;
    }
}

constexpr bool IsAcceptedStyleEntry(const ShopStyleEntry& entry) {
    switch (entry.category) {
    case ShopCategory::DanteStyles: return ContainsStyleEntry(kDanteStyles, entry);
    case ShopCategory::VergilStyle: return ContainsStyleEntry(kVergilStyles, entry);
    default: return false;
    }
}

constexpr const ShopUnlockEntry* FindUnlockEntry(uint8 character, int16 unlockId) {
    if (character == CHARACTER::DANTE) {
        for (const auto& entry : kDanteDevilArms) if (entry.unlockId == unlockId) return &entry;
        for (const auto& entry : kDanteGuns) if (entry.unlockId == unlockId) return &entry;
    } else if (character == CHARACTER::VERGIL) {
        for (const auto& entry : kVergilDevilArms) if (entry.unlockId == unlockId) return &entry;
        for (const auto& entry : kVergilSummonedSwords) if (entry.unlockId == unlockId) return &entry;
    }
    return nullptr;
}

constexpr const ShopStyleEntry* FindStyleEntry(uint8 character, uint8 styleId, uint8 styleLevel) {
    if (character == CHARACTER::DANTE) {
        for (const auto& entry : kDanteStyles) {
            if (entry.moddedUnlockId < 0 && entry.styleId == styleId && entry.styleLevel == styleLevel) return &entry;
        }
    } else if (character == CHARACTER::VERGIL) {
        for (const auto& entry : kVergilStyles) {
            if (entry.moddedUnlockId < 0 && entry.styleId == styleId && entry.styleLevel == styleLevel) return &entry;
        }
    }
    return nullptr;
}

constexpr bool GetRangedWeaponSlot(uint8 weapon, uint8& slot) {
    if (weapon < WEAPON::EBONY_IVORY || weapon > WEAPON::KALINA_ANN) return false;
    const uint8 index = static_cast<uint8>(weapon - WEAPON::EBONY_IVORY);
    if (index >= RANGED_WEAPON_COUNT_DANTE) return false;
    slot = index;
    return true;
}

constexpr uint32 kMaxRangedWeaponLevel = 2u;

constexpr uint32 GetShopStyleDiscountPercentPure(const ShopStyleEntry& entry, const float* styleExpPoints) {
    if (entry.styleExp == 0) return 0;
    const float ratio = (100.0f * styleExpPoints[entry.styleId]) / static_cast<float>(entry.styleExp);
    if (!(ratio > 0.0f)) return 0;
    if (ratio > 100.0f) return 100;
    return static_cast<uint32>(ratio);
}

constexpr uint32 GetShopStylePricePure(const ShopStyleEntry& entry, const float* styleExpPoints) {
    const uint32 discount = GetShopStyleDiscountPercentPure(entry, styleExpPoints);
    return entry.price - (entry.price / 100) * discount;
}

template <size_t N>
constexpr bool HasOwnedStyleGateDependentIn(const ShopUnlockEntry (&entries)[N], uint8 styleId, uint32 newLevel, const bool* unlocks) {
    for (size_t index = 0; index < N; ++index) {
        const ShopUnlockEntry& entry = entries[index];
        if (entry.gateStyle != styleId) continue;
        if (static_cast<uint32>(entry.gateLevel) <= newLevel) continue;
        if (unlocks[entry.unlockId]) return true;
    }
    return false;
}

constexpr bool HasOwnedStyleGateDependent(uint8 character, uint8 styleId, uint32 newLevel, const bool* unlocks) {
    if (character == CHARACTER::DANTE) {
        return HasOwnedStyleGateDependentIn(kDanteDevilArms, styleId, newLevel, unlocks) ||
               HasOwnedStyleGateDependentIn(kDanteGuns, styleId, newLevel, unlocks);
    }
    if (character == CHARACTER::VERGIL) {
        return HasOwnedStyleGateDependentIn(kVergilDevilArms, styleId, newLevel, unlocks) ||
               HasOwnedStyleGateDependentIn(kVergilSummonedSwords, styleId, newLevel, unlocks);
    }
    return false;
}

struct ShopValidationContext {
    bool actorSystemEnabled;
    bool maxMode;
    bool extraMoves;
    uint32 redOrbs;
    const bool* unlocks;
    const uint32* styleLevels;
    const float* styleExpPoints;
    const bool* devilArmUnlocks;
    const bool* gunUnlocks;
    bool vergilUnlocked;
};

constexpr ShopResult ValidateUnlockEntryPure(const ShopUnlockEntry& entry, ShopAction action, const ShopValidationContext& context) {
    if (!context.actorSystemEnabled || context.maxMode) return ShopResult::Disabled;
    if (!IsAcceptedUnlockEntry(entry)) return ShopResult::InvalidEntry;

    const bool owned = context.unlocks[entry.unlockId];
    if (action == ShopAction::Purchase) {
        if (owned) return ShopResult::AlreadyOwned;
        if (entry.extraMoveGated && !context.extraMoves) return ShopResult::ExtraMovesDisabled;
        if (entry.devilArm >= 0 && !context.devilArmUnlocks[entry.devilArm]) return ShopResult::WeaponLocked;
        if (entry.gun >= 0 && !context.gunUnlocks[entry.gun]) return ShopResult::WeaponLocked;
        if (entry.prerequisite >= 0 && !context.unlocks[entry.prerequisite]) return ShopResult::PrerequisiteMissing;
        if (entry.gateStyle != 0xFF && context.styleLevels[entry.gateStyle] < entry.gateLevel) return ShopResult::StyleGateMissing;
        if (context.redOrbs < entry.price) return ShopResult::InsufficientFunds;
        return ShopResult::Ok;
    }

    if (!owned) return ShopResult::NotOwned;
    if (entry.nextTier >= 0 && context.unlocks[entry.nextTier]) return ShopResult::HasDependents;
    for (size_t index = 0; index < 5; ++index) {
        const int16 child = entry.children[index];
        if (child >= 0 && context.unlocks[child]) return ShopResult::HasDependents;
    }
    if (context.redOrbs > 0xFFFFFFFFu - entry.price) return ShopResult::CreditOverflow;
    return ShopResult::Ok;
}

constexpr ShopResult ValidateStyleEntryPure(const ShopStyleEntry& entry, ShopAction action, const ShopValidationContext& context) {
    if (!context.actorSystemEnabled || context.maxMode) return ShopResult::Disabled;
    if (!IsAcceptedStyleEntry(entry)) return ShopResult::InvalidEntry;
    if (entry.styleId >= STYLE::MAX) return ShopResult::InvalidEntry;

    if (entry.moddedUnlockId >= 0) {
        if (entry.moddedUnlockId == UNLOCK_DANTE::DARKSLAYER_STYLE && action == ShopAction::Purchase) {
            if (context.unlocks[entry.moddedUnlockId]) return ShopResult::AlreadyOwned;
            if (!context.vergilUnlocked) return ShopResult::PrerequisiteMissing;
            if (!context.extraMoves) return ShopResult::ExtraMovesDisabled;
            return ShopResult::Ok;
        }
        if (action == ShopAction::Purchase) {
            if (context.unlocks[entry.moddedUnlockId]) return ShopResult::AlreadyOwned;
            if (!context.extraMoves) return ShopResult::ExtraMovesDisabled;
            if (context.styleLevels[entry.styleId] != entry.styleLevel) return ShopResult::PrerequisiteMissing;
            if (context.redOrbs < entry.price) return ShopResult::InsufficientFunds;
            return ShopResult::Ok;
        }
        if (!context.unlocks[entry.moddedUnlockId]) return ShopResult::NotOwned;
        if (context.redOrbs > 0xFFFFFFFFu - entry.price) return ShopResult::CreditOverflow;
        return ShopResult::Ok;
    }

    const uint32 currentLevel = context.styleLevels[entry.styleId];
    if (action == ShopAction::Purchase) {
        if (currentLevel >= entry.styleLevel) return ShopResult::AlreadyOwned;
        if (currentLevel + 1 != entry.styleLevel) return ShopResult::PrerequisiteMissing;
        if (context.redOrbs < GetShopStylePricePure(entry, context.styleExpPoints)) return ShopResult::InsufficientFunds;
        return ShopResult::Ok;
    }

    if (currentLevel != entry.styleLevel) return ShopResult::NotOwned;
    if (entry.moddedChildId >= 0 && context.unlocks[entry.moddedChildId]) return ShopResult::HasDependents;
    const uint32 newLevel = static_cast<uint32>(entry.styleLevel) - 1;
    if (HasOwnedStyleGateDependent(entry.character, entry.styleId, newLevel, context.unlocks)) return ShopResult::HasDependents;
    if (context.redOrbs > 0xFFFFFFFFu - entry.price) return ShopResult::CreditOverflow;
    return ShopResult::Ok;
}

template <size_t N>
constexpr void ImportNativeUnlocksFrom(const ShopUnlockEntry (&entries)[N], const byte32* expertise, const uint32* rangedWeaponLevels, bool* unlocks, bool authoritative = false) {
    for (size_t index = 0; index < N; ++index) {
        const ShopUnlockEntry& entry = entries[index];
        bool owned = false;

        if (entry.native.kind == NativeUnlockKind::ExpertiseBit) {
            owned = (expertise[entry.native.Word()] & entry.native.Mask()) != 0;
        } else if (entry.native.kind == NativeUnlockKind::RangedLevel) {
            uint8 slot = 0;
            if (GetRangedWeaponSlot(entry.native.weapon, slot)) {
                const uint32 level = rangedWeaponLevels[slot];
                owned = (level <= kMaxRangedWeaponLevel && level >= entry.native.tier);
            }
        } else {
            continue;
        }

        // Authoritative refresh only clears native-backed entries, mod-only rows aren't touched.
        if (owned) {
            unlocks[entry.unlockId] = true;
        } else if (authoritative) {
            unlocks[entry.unlockId] = false;
        }
    }
}

constexpr void ImportNativeUnlocks(uint8 character, const byte32* expertise, const uint32* rangedWeaponLevels, bool* unlocks, bool authoritative = false) {
    if (character == CHARACTER::DANTE) {
        ImportNativeUnlocksFrom(kDanteDevilArms, expertise, rangedWeaponLevels, unlocks, authoritative);
        ImportNativeUnlocksFrom(kDanteGuns, expertise, rangedWeaponLevels, unlocks, authoritative);
    } else if (character == CHARACTER::VERGIL) {
        ImportNativeUnlocksFrom(kVergilDevilArms, expertise, rangedWeaponLevels, unlocks, authoritative);
        ImportNativeUnlocksFrom(kVergilSummonedSwords, expertise, rangedWeaponLevels, unlocks, authoritative);
    }
}

template <size_t N>
constexpr void ProjectExpertiseBitsFrom(const ShopUnlockEntry (&entries)[N], const bool* unlocks, byte32 (&words)[8]) {
    for (size_t index = 0; index < N; ++index) {
        const ShopUnlockEntry& entry = entries[index];
        if (entry.native.kind == NativeUnlockKind::ExpertiseBit && unlocks[entry.unlockId]) {
            words[entry.native.Word()] |= entry.native.Mask();
        }
    }
}

constexpr void ProjectPurchasedExpertise(uint8 character, const bool* unlocks, byte32 (&words)[8]) {
    if (character == CHARACTER::DANTE) {
        ProjectExpertiseBitsFrom(kDanteDevilArms, unlocks, words);
        ProjectExpertiseBitsFrom(kDanteGuns, unlocks, words);
    } else if (character == CHARACTER::VERGIL) {
        ProjectExpertiseBitsFrom(kVergilDevilArms, unlocks, words);
        ProjectExpertiseBitsFrom(kVergilSummonedSwords, unlocks, words);
    }
}

template <size_t N>
constexpr void ProjectRangedLevelsFrom(const ShopUnlockEntry (&entries)[N], const bool* unlocks, uint32 (&levels)[WEAPON_COUNT]) {
    for (size_t index = 0; index < N; ++index) {
        const ShopUnlockEntry& entry = entries[index];
        if (entry.native.kind != NativeUnlockKind::RangedLevel || !unlocks[entry.unlockId]) continue;
        uint8 slot = 0;
        if (!GetRangedWeaponSlot(entry.native.weapon, slot)) continue;
        if (levels[entry.native.weapon] < entry.native.tier) levels[entry.native.weapon] = entry.native.tier;
    }
}

constexpr void ProjectRangedLevels(uint8 character, const bool* unlocks, uint32 (&levels)[WEAPON_COUNT]) {
    if (character != CHARACTER::DANTE) return;
    ProjectRangedLevelsFrom(kDanteGuns, unlocks, levels);
}

const ShopUnlockEntry* GetShopUnlockEntries(ShopCategory category, uint32& count) {
    switch (category) {
    case ShopCategory::DanteDevilArms: count = static_cast<uint32>(countof(kDanteDevilArms)); return kDanteDevilArms;
    case ShopCategory::DanteGuns: count = static_cast<uint32>(countof(kDanteGuns)); return kDanteGuns;
    case ShopCategory::VergilDevilArms: count = static_cast<uint32>(countof(kVergilDevilArms)); return kVergilDevilArms;
    case ShopCategory::VergilSummonedSwords: count = static_cast<uint32>(countof(kVergilSummonedSwords)); return kVergilSummonedSwords;
    default: count = 0; return nullptr;
    }
}

const ShopStyleEntry* GetShopStyleEntries(ShopCategory category, uint32& count) {
    switch (category) {
    case ShopCategory::DanteStyles: count = static_cast<uint32>(countof(kDanteStyles)); return kDanteStyles;
    case ShopCategory::VergilStyle: count = static_cast<uint32>(countof(kVergilStyles)); return kVergilStyles;
    default: count = 0; return nullptr;
    }
}

uint32 GetShopStyleDiscountPercent(const ShopStyleEntry& entry, const ExpData& expData) {
    return GetShopStyleDiscountPercentPure(entry, expData.styleExpPoints);
}

uint32 GetShopStylePrice(const ShopStyleEntry& entry, const ExpData& expData) {
    return GetShopStylePricePure(entry, expData.styleExpPoints);
}

ExpData* GetMissionExpDataForCharacter(uint8 character) {
    if (character == CHARACTER::DANTE) return &missionExpDataDante;
    if (character == CHARACTER::VERGIL) return &missionExpDataVergil;
    return nullptr;
}

ShopValidationContext BuildShopValidationContext(const ExpData& expData, uint32 redOrbs) {
    ShopValidationContext context{};
    context.actorSystemEnabled = activeConfig.Actor.enable;
    context.maxMode = Max();
    context.extraMoves = activeCrimsonGameplay.Gameplay.General.extramoves;
    context.redOrbs = redOrbs;
    context.unlocks = expData.unlocks;
    context.styleLevels = expData.styleLevels;
    context.styleExpPoints = expData.styleExpPoints;
    context.devilArmUnlocks = weaponProgression.devilArmUnlocks;
    context.gunUnlocks = weaponProgression.gunUnlocks;
    context.vergilUnlocked = g_VergilUnlocked;
    return context;
}

ShopResult ValidateShopUnlockEntry(const ShopUnlockEntry& entry, ShopAction action, const ExpData& expData, uint32 redOrbs) {
    return ValidateUnlockEntryPure(entry, action, BuildShopValidationContext(expData, redOrbs));
}

ShopResult ValidateShopStyleEntry(const ShopStyleEntry& entry, ShopAction action, const ExpData& expData, uint32 redOrbs) {
    return ValidateStyleEntryPure(entry, action, BuildShopValidationContext(expData, redOrbs));
}

const char* GetShopResultName(ShopResult result) {
    switch (result) {
    case ShopResult::Ok: return "Ok";
    case ShopResult::Disabled: return "Disabled";
    case ShopResult::InvalidEntry: return "InvalidEntry";
    case ShopResult::AlreadyOwned: return "AlreadyOwned";
    case ShopResult::NotOwned: return "NotOwned";
    case ShopResult::PrerequisiteMissing: return "PrerequisiteMissing";
    case ShopResult::StyleGateMissing: return "StyleGateMissing";
    case ShopResult::WeaponLocked: return "WeaponLocked";
    case ShopResult::ExtraMovesDisabled: return "ExtraMovesDisabled";
    case ShopResult::InsufficientFunds: return "InsufficientFunds";
    case ShopResult::CreditOverflow: return "CreditOverflow";
    case ShopResult::HasDependents: return "HasDependents";
    }
    return "Unknown";
}

ShopResult ExecuteShopUnlockTransaction(const ShopUnlockEntry& entry, ShopAction action) {
    auto missionDataAddr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
    if (!missionDataAddr) {
        Log("Shop transaction rejected: mission data missing");
        return ShopResult::InvalidEntry;
    }
    auto& missionData = *reinterpret_cast<MissionData*>(missionDataAddr);
    ExpData* expData = GetMissionExpDataForCharacter(entry.character);
    if (!expData) {
        Log("Shop transaction rejected: invalid character for %s", entry.name ? entry.name : "");
        return ShopResult::InvalidEntry;
    }

    const ShopResult result = ValidateShopUnlockEntry(entry, action, *expData, missionData.redOrbs);
    if (result != ShopResult::Ok) {
        Log("Shop transaction rejected (%s): %s", GetShopResultName(result), entry.name ? entry.name : "");
        return result;
    }

    if (action == ShopAction::Purchase) {
        missionData.redOrbs -= entry.price;
        expData->unlocks[entry.unlockId] = true;
    } else {
        missionData.redOrbs += entry.price;
        expData->unlocks[entry.unlockId] = false;
    }
    UpdatePlayerActorExps();
    return ShopResult::Ok;
}

ShopResult ExecuteShopStyleTransaction(const ShopStyleEntry& entry, ShopAction action) {
    auto missionDataAddr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
    if (!missionDataAddr) {
        Log("Shop transaction rejected: mission data missing");
        return ShopResult::InvalidEntry;
    }
    auto& missionData = *reinterpret_cast<MissionData*>(missionDataAddr);
    ExpData* expData = GetMissionExpDataForCharacter(entry.character);
    if (!expData) {
        Log("Shop transaction rejected: invalid character for %s", entry.name ? entry.name : "");
        return ShopResult::InvalidEntry;
    }

    const ShopResult result = ValidateShopStyleEntry(entry, action, *expData, missionData.redOrbs);
    if (result != ShopResult::Ok) {
        Log("Shop transaction rejected (%s): %s", GetShopResultName(result), entry.name ? entry.name : "");
        return result;
    }

    const uint32 price = (entry.moddedUnlockId >= 0)
        ? entry.price
        : (action == ShopAction::Purchase ? GetShopStylePrice(entry, *expData) : entry.price);
    if (action == ShopAction::Purchase) {
        missionData.redOrbs -= price;
    } else {
        missionData.redOrbs += price;
    }

    if (entry.moddedUnlockId >= 0) {
        expData->unlocks[entry.moddedUnlockId] = (action == ShopAction::Purchase);
    } else {
        HeldStyleExpData& heldStyleExpData = (entry.character == CHARACTER::DANTE)
            ? heldStyleExpDataDante
            : heldStyleExpDataVergil;
        const uint8 newLevel = (action == ShopAction::Purchase)
            ? entry.styleLevel
            : static_cast<uint8>(entry.styleLevel - 1);
        expData->styleLevels[entry.styleId] = newLevel;
        expData->styleExpPoints[entry.styleId] = 0;
        heldStyleExpData.missionStyleLevels[entry.styleId] = newLevel;
        heldStyleExpData.accumulatedStylePoints[entry.styleId] = 0;
    }
    UpdatePlayerActorExps();
    return ShopResult::Ok;
}

namespace LegacyNativePublisher {

// Legacy native publisher mapping, kept unchanged; catalog projections do not use these tables.
struct LegacyExpertiseHelper {
    uint8 index;
    byte32 flags;
};

struct LegacyLevelHelper {
    uint8 index;
    uint32 level;
};

constexpr LegacyExpertiseHelper kExpertiseDante[] = {
    {0, 0x80},
    {0, 0x100},
    {0, 0x2000},
    {6, 0x40000},

    {1, 0x40},
    {1, 0x20},

    {1, 0x4000000},
    {1, 0x8000000},
    {1, 0x40000000},
    {6, 0x80000},

    {2, 0x400000},
    {2, 0x800000},
    {2, 0x200000},
    {3, 4},
    {3, 2},

    {3, 0x2000000},
    {3, 0x200000},
    {3, 0x400000},
    {6, 0x100000},
};

constexpr LegacyExpertiseHelper kExpertiseVergil[] = {
    {0, 0x10},
    {0, 0x20},
    {0, 0x200},
    {0, 0x400},

    {0, 0x800000},
    {0, 0x2000000},
    {0, 0x4000000},

    {1, 4},
    {1, 0x40},
    {1, 0x80},
    {1, 0x100},

    {1, 0x40000},
    {1, 0xC0000},
    {1, 0x200000},
};

constexpr LegacyLevelHelper kLevelHelpers[] = {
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

void TransferUnlocksToVanilla() {
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

    if (!activeConfig.Actor.enable) {
        return;
    }

    auto saveIndex = g_saveIndex;
    if (saveIndex >= SAVE_COUNT) {
        return;
    }

    if (sessionData.character == CHARACTER::DANTE) {
        for (int index = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1; index < UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; ++index) {
            const LegacyExpertiseHelper& helper = kExpertiseDante[index];

            if (sessionExpDataDante.unlocks[index]) {
                sessionData.expertise[helper.index] |= helper.flags;
            } else {
                sessionData.expertise[helper.index] &= ~helper.flags;
            }
        }

        for (int index = UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; index < UNLOCK_DANTE::COUNT; index += 2) {
            const LegacyLevelHelper& helper = kLevelHelpers[(index - UNLOCK_DANTE::EBONY_IVORY_LEVEL_2)];
            uint32& weaponLevel = sessionData.rangedWeaponLevels[(helper.index - 5)];

            if (sessionExpDataDante.unlocks[index + 1]) {
                weaponLevel = 2;
            } else if (sessionExpDataDante.unlocks[index]) {
                weaponLevel = 1;
            } else {
                weaponLevel = 0;
            }
        }

        for (int style = STYLE::SWORDMASTER; style <= STYLE::ROYALGUARD; ++style) {
            sessionData.styleLevels[style] = sessionExpDataDante.styleLevels[style];
            sessionData.styleExpPoints[style] = sessionExpDataDante.styleExpPoints[style];
        }
    }
    else if (sessionData.character == CHARACTER::VERGIL) {
        for (int index = 0; index < UNLOCK_VERGIL::COUNT; ++index) {
            const LegacyExpertiseHelper& helper = kExpertiseVergil[index];

            if (sessionExpDataVergil.unlocks[index]) {
                sessionData.expertise[helper.index] |= helper.flags;
            } else {
                sessionData.expertise[helper.index] &= ~helper.flags;
            }
        }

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

    if (sessionData.character == CHARACTER::DANTE) {
        for (int index = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1; index < UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; ++index) {
            const LegacyExpertiseHelper& helper = kExpertiseDante[index];

            if (sessionExpDataDante.unlocks[index]) {
                savingInGameData.expertise[helper.index] |= helper.flags;
            } else {
                sessionData.expertise[helper.index] &= ~helper.flags;
                savingInGameData.expertise[helper.index] &= ~helper.flags;
            }
        }
    }
    else if (sessionData.character == CHARACTER::VERGIL) {
        for (int index = 0; index < UNLOCK_VERGIL::COUNT; ++index) {
            const LegacyExpertiseHelper& helper = kExpertiseVergil[index];

            if (sessionExpDataVergil.unlocks[index]) {
                savingInGameData.expertise[helper.index] |= helper.flags;
            } else {
                savingInGameData.expertise[helper.index] &= ~helper.flags;
            }
        }
    }
}

void ApplyReverseParity(SessionData& sessionData, const ExpData& danteExpData, const ExpData& vergilExpData) {
    if (sessionData.character == CHARACTER::DANTE) {
        for (int index = UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1; index < UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; ++index) {
            const LegacyExpertiseHelper& helper = kExpertiseDante[index];

            if (danteExpData.unlocks[index] && !(sessionData.expertise[helper.index] & helper.flags)) {
                sessionData.expertise[helper.index] += helper.flags;
            } else if (!danteExpData.unlocks[index] && (sessionData.expertise[helper.index] & helper.flags)) {
                sessionData.expertise[helper.index] -= helper.flags;
            }
        }

        for (int index = UNLOCK_DANTE::EBONY_IVORY_LEVEL_2; index < UNLOCK_DANTE::COUNT; index += 2) {
            const LegacyLevelHelper& helper = kLevelHelpers[(index - UNLOCK_DANTE::EBONY_IVORY_LEVEL_2)];
            uint32& weaponLevel = sessionData.rangedWeaponLevels[(helper.index - 5)];

            if (index + 1 < UNLOCK_DANTE::COUNT && danteExpData.unlocks[index + 1]) {
                weaponLevel = 2;
            } else if (danteExpData.unlocks[index]) {
                weaponLevel = 1;
            } else {
                weaponLevel = 0;
            }
        }

        for (int style = STYLE::SWORDMASTER; style <= STYLE::ROYALGUARD; ++style) {
            sessionData.styleExpPoints[style] = danteExpData.styleExpPoints[style];
            sessionData.styleLevels[style] = danteExpData.styleLevels[style];
        }
    } else if (sessionData.character == CHARACTER::VERGIL) {
        for (int index = 0; index < UNLOCK_VERGIL::COUNT; ++index) {
            const LegacyExpertiseHelper& helper = kExpertiseVergil[index];

            if (vergilExpData.unlocks[index] && !(sessionData.expertise[helper.index] & helper.flags)) {
                sessionData.expertise[helper.index] += helper.flags;
            } else if (!vergilExpData.unlocks[index] && (sessionData.expertise[helper.index] & helper.flags)) {
                sessionData.expertise[helper.index] -= helper.flags;
            }
        }

        sessionData.styleExpPoints[STYLE::DARK_SLAYER] = vergilExpData.styleExpPoints[STYLE::DARK_SLAYER];
        sessionData.styleLevels[STYLE::DARK_SLAYER] = vergilExpData.styleLevels[STYLE::DARK_SLAYER];
    }
}

} // namespace LegacyNativePublisher

static byte8* ActivePlayerActor(uint8 playerIndex) {
    if (playerIndex >= PLAYER_COUNT) {
        return nullptr;
    }
    auto& playerData = GetPlayerData(playerIndex);
    return GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN).baseAddr;
}

bool IsAnyPlayerActiveActor(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return false;
    }
    for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
        if (ActivePlayerActor(playerIndex) == actorBaseAddr) {
            return true;
        }
    }
    return false;
}

bool IsStyleExpOwner(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return false;
    }
    for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
        if (ActivePlayerActor(playerIndex) != actorBaseAddr) {
            continue;
        }
        const auto character = reinterpret_cast<PlayerActorData*>(actorBaseAddr)->character;
        for (uint8 lowerIndex = 0; lowerIndex < playerIndex; lowerIndex++) {
            auto* lowerActor = reinterpret_cast<PlayerActorData*>(ActivePlayerActor(lowerIndex));
            if (lowerActor && lowerActor->character == character) {
                return false;
            }
        }
        return true;
    }
    return false;
}

static bool KillExpCreditActive() {
    return activeConfig.Actor.enable && activeConfig.Actor.playerCount >= 2;
}

typedef void(__fastcall* CPlAddStyleExperienceFn)(uintptr_t actorBaseAddr, float amount);

static std::unique_ptr<Utility::Detour_t> s_addStyleExperienceHook;

static void __fastcall CPlAddStyleExperienceHook(uintptr_t actorBaseAddr, float amount) {
    const auto original = s_addStyleExperienceHook->GetTrampoline<CPlAddStyleExperienceFn>();
    original(actorBaseAddr, amount);

    if (!KillExpCreditActive()) {
        return;
    }

    auto pool = *reinterpret_cast<uintptr_t**>(appBaseAddr + 0xC90E28);
    if (!pool || actorBaseAddr != pool[3]) {
        return;
    }

    // Kill and boss/script awards all hardcode player 1, so we share them with everyone.
    uintptr_t credited[PLAYER_COUNT] = { actorBaseAddr };
    uint8 creditedCount = 1;
    for (uint8 playerIndex = 1; playerIndex < activeConfig.Actor.playerCount && playerIndex < PLAYER_COUNT; playerIndex++) {
        byte8* other = ActivePlayerActor(playerIndex);
        if (!other) {
            continue;
        }
        const uintptr_t otherAddr = reinterpret_cast<uintptr_t>(other);
        bool alreadyCredited = false;
        for (uint8 index = 0; index < creditedCount; index++) {
            if (credited[index] == otherAddr) {
                alreadyCredited = true;
                break;
            }
        }
        if (alreadyCredited) {
            continue;
        }
        credited[creditedCount++] = otherAddr;
        original(otherAddr, amount);
    }
}

void ToggleKillExpCreditDetours(bool enable) {
    using namespace Utility;

    static bool run = false;
    if (run == enable) {
        return;
    }

    if (!s_addStyleExperienceHook) {
        s_addStyleExperienceHook = std::make_unique<Detour_t>(
            (uintptr_t)appBaseAddr + 0x1FA2C0, &CPlAddStyleExperienceHook, 0, "CPlAddStyleExperience_sub_1401FA2C0");
    }
    s_addStyleExperienceHook->Toggle(enable);

    run = enable;
}

void SavePlayerActorExp(byte8* actorBaseAddr) {
    if (!Enable() || Max()) {
        return;
    }

	auto missionDataAddr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);

	auto& missionData = *reinterpret_cast<MissionData*>(missionDataAddr);
	auto& queuedMissionActorData = *reinterpret_cast<QueuedMissionActorData*>(missionDataAddr + 0xC0);
	auto& activeMissionActorData = *reinterpret_cast<ActiveMissionActorData*>(missionDataAddr + 0x16C);

    uint8 playerIndex = 0;
    if (actorBaseAddr) {
        bool found = false;
        for (uint8 index = 0; index < activeConfig.Actor.playerCount; index++) {
            if (ActivePlayerActor(index) == actorBaseAddr) {
                playerIndex = index;
                found = true;
                break;
            }
        }
        if (!found || !IsStyleExpOwner(actorBaseAddr)) {
            return;
        }
    }

    // Default actors are not updated.

    auto& playerData = GetPlayerData(playerIndex);

    auto& characterData = GetCharacterData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
    auto& newActorData  = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);

    auto& activeCharacterData = GetCharacterData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
    auto& activeNewActorData  = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

    auto& leadCharacterData = GetCharacterData(playerIndex, 0, ENTITY::MAIN);
    auto& leadNewActorData  = GetNewActorData(playerIndex, 0, ENTITY::MAIN);

    auto& mainCharacterData = GetCharacterData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
    auto& mainNewActorData  = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);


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

    struct SavePlayerActorExpTraceSnapshot {
        bool valid;
        byte8* actor;
        uint32 character;
        uint32 style;
        uint32 level;
        float xp;
    };
    static SavePlayerActorExpTraceSnapshot traceSnapshot = {};
    const uint32 storedLevel = expData.styleLevels[style];
    const float storedExpPoints = expData.styleExpPoints[style];

    if (!traceSnapshot.valid || traceSnapshot.actor != activeNewActorData.baseAddr || traceSnapshot.character != character
        || traceSnapshot.style != style || traceSnapshot.level != storedLevel || traceSnapshot.xp != storedExpPoints) {
        Log("ProgressionTrace savePlayerActorExp sourcePlayer=%u sourceActor=%llX character=%u style=%u storedLevel=%u storedExpPoints=%g",
            static_cast<unsigned>(playerIndex), activeNewActorData.baseAddr, character, style, storedLevel, storedExpPoints);
        traceSnapshot.valid = true;
        traceSnapshot.actor = activeNewActorData.baseAddr;
        traceSnapshot.character = character;
        traceSnapshot.style = style;
        traceSnapshot.level = storedLevel;
        traceSnapshot.xp = storedExpPoints;
    }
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
			for_all(index, 8) {
				actorData.activeExpertise[index] = kDanteDefaultExpertise[index];
			}
		}
		else if (character == CHARACTER::VERGIL) {
			for_all(index, 8) {
				actorData.activeExpertise[index] = kVergilDefaultExpertise[index];
			}
		}

		SetMemory(actorData.newWeaponLevels, 0, sizeof(actorData.newWeaponLevels));
	}

    if (Max()) {
        if ((actorData.style >= STYLE::SWORDMASTER) && (actorData.style <= STYLE::ROYALGUARD)) {
            actorData.styleLevel     = 2;
            actorData.styleExpPoints = 100000;
        }

        SetMemory(actorData.activeExpertise, 0xFF, sizeof(actorData.activeExpertise));
        SetMemory(missionExpDataDante.unlocks, 1, sizeof(missionExpDataDante.unlocks));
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

	

	if (character == CHARACTER::DANTE) {
		ApplyDanteStyleMasks(static_cast<uint8>(style), styleLevel, actorData.activeExpertise);
	}
	ProjectPurchasedExpertise(static_cast<uint8>(character), expData.unlocks, actorData.activeExpertise);
	ProjectRangedLevels(static_cast<uint8>(character), expData.unlocks, actorData.newWeaponLevels);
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
		ImportNativeUnlocks(CHARACTER::DANTE, sessionData.expertise, sessionData.rangedWeaponLevels, savedExpDataDante[saveIndex].unlocks);
	} else if (sessionData.character == CHARACTER::VERGIL) {
		ImportNativeUnlocks(CHARACTER::VERGIL, sessionData.expertise, sessionData.rangedWeaponLevels, savedExpDataVergil[saveIndex].unlocks);
	}

	const bool wroteExpFile = WriteExpFile();

	Log("ProgressionTrace companionWrite path=transferToActorSystem scene=%u saveIndex=%llu campaign=%u mission=%u result=%s",
		static_cast<unsigned>(g_scene), saveIndex, static_cast<unsigned>(sessionData.character), sessionData.mission, wroteExpFile ? "ok" : "fail");
}

void TransferUnlocksToVanilla() {
	LegacyNativePublisher::TransferUnlocksToVanilla();
}

// Save hook runs after the payload was already built from SessionData, so push our progression into it before it's written
void PublishProgressionToSavePayload() {
    if (!activeConfig.Actor.enable) {
        return;
    }

    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
    auto payloadAddr = CrimsonReversedCalls::GetSavePayload_sub_14033D740(0);
    if (!payloadAddr) {
        Log("ProgressionTrace savePayload result=missing");
        return;
    }
    auto& payload = *reinterpret_cast<NativeSavePayload*>(payloadAddr);

    memcpy(payload.rangedWeaponLevels, sessionData.rangedWeaponLevels, sizeof(payload.rangedWeaponLevels));
    memcpy(payload.styleLevels, sessionData.styleLevels, sizeof(payload.styleLevels));
    memcpy(payload.styleExpPoints, sessionData.styleExpPoints, sizeof(payload.styleExpPoints));
    memcpy(payload.expertise, sessionData.expertise, sizeof(payload.expertise));

    Log("ProgressionTrace savePayload result=ok expertise=%08X,%08X,%08X,%08X,%08X,%08X,%08X,%08X",
        static_cast<unsigned int>(payload.expertise[0]),
        static_cast<unsigned int>(payload.expertise[1]),
        static_cast<unsigned int>(payload.expertise[2]),
        static_cast<unsigned int>(payload.expertise[3]),
        static_cast<unsigned int>(payload.expertise[4]),
        static_cast<unsigned int>(payload.expertise[5]),
        static_cast<unsigned int>(payload.expertise[6]),
        static_cast<unsigned int>(payload.expertise[7]));
}

static constexpr uint8 kEmptyWeaponSlot = 0xFF;

static constexpr void FillAwardSlot(uint8* pair, uint8 starter, uint8 award, bool owned) {
    if (owned && pair[1] == kEmptyWeaponSlot && (pair[0] == starter || pair[0] == award)) {
        pair[1] = pair[0] == starter ? award : starter;
    }
}

static constexpr bool TestAwardSlots() {
    uint8 weapons[] = {WEAPON::REBELLION, kEmptyWeaponSlot, WEAPON::SHOTGUN, kEmptyWeaponSlot};
    FillAwardSlot(weapons, WEAPON::REBELLION, WEAPON::CERBERUS, false);
    if (weapons[1] != kEmptyWeaponSlot) return false;
    FillAwardSlot(weapons, WEAPON::REBELLION, WEAPON::CERBERUS, true);
    FillAwardSlot(weapons + 2, WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, true);
    if (weapons[1] != WEAPON::CERBERUS || weapons[3] != WEAPON::EBONY_IVORY) return false;
    weapons[1] = WEAPON::NEVAN;
    FillAwardSlot(weapons, WEAPON::REBELLION, WEAPON::CERBERUS, true);
    return weapons[1] == WEAPON::NEVAN;
}
static_assert(TestAwardSlots());

static void RestoreVanillaAwardSlots(SessionData& sessionData) {
    if (sessionData.character != CHARACTER::DANTE || Max()) return;
    const auto& owned = sessionData.weaponAndStyleUnlocks;
    FillAwardSlot(sessionData.weapons, WEAPON::REBELLION, WEAPON::CERBERUS,
        owned[WEAPONANDSTYLEUNLOCKS::UNKNOWN_0] && owned[WEAPONANDSTYLEUNLOCKS::CERBERUS]);
    FillAwardSlot(sessionData.weapons + 2, WEAPON::EBONY_IVORY, WEAPON::SHOTGUN,
        owned[WEAPONANDSTYLEUNLOCKS::UNKNOWN_2] && owned[WEAPONANDSTYLEUNLOCKS::SHOTGUN]);
}

// Only on a mode flip, from SceneGame before queued gets copied to active. Vanilla only ever sees the first two CCS melee/guns, and going back puts Vanilla's pair at the front of the CCS list.
void SyncLoadoutOnModeSwitch(bool wasCCS, bool isCCS) {
    if (wasCCS == isCCS) {
        return;
    }

    auto& ccsData = GetQueuedCharacterData(0, 0, ENTITY::MAIN);
    if (ccsData.character != CHARACTER::DANTE) {
        Log("ProgressionTrace loadoutSync result=skipped reason=notDante");
        return;
    }

    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
    if (sessionData.character != CHARACTER::DANTE) return;
    auto missionDataPtr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
    QueuedMissionActorData* queuedMission = nullptr;
    ActiveMissionActorData* activeMission = nullptr;
    if (missionDataPtr) {
        queuedMission = reinterpret_cast<QueuedMissionActorData*>(missionDataPtr + 0xC0);
        activeMission = reinterpret_cast<ActiveMissionActorData*>(missionDataPtr + 0x16C);
    }

    auto ownsWeapon = [&](uint8 weapon) {
        constexpr uint8 items[] = {0, ITEM::CERBERUS, ITEM::AGNI_RUDRA, ITEM::NEVAN, ITEM::BEOWULF,
            0, ITEM::SHOTGUN, ITEM::ARTEMIS, ITEM::SPIRAL, ITEM::KALINA_ANN};
        if (weapon == WEAPON::REBELLION || weapon == WEAPON::EBONY_IVORY) return true;
        const auto item = items[weapon];
        const auto unlock = item - ITEM::CERBERUS + WEAPONANDSTYLEUNLOCKS::CERBERUS;
        return sessionData.weaponAndStyleUnlocks[unlock] ||
            (missionDataPtr && reinterpret_cast<const MissionData*>(missionDataPtr)->itemCounts[item] != 0);
    };
    auto isValidMelee = [&](uint8 weapon) {
        return weapon <= WEAPON::BEOWULF_DANTE && ownsWeapon(weapon);
    };
    auto isValidRanged = [&](uint8 weapon) {
        return weapon >= WEAPON::EBONY_IVORY && weapon <= WEAPON::KALINA_ANN && ownsWeapon(weapon);
    };

    if (wasCCS) {
        auto pickPair = [](const uint8* weapons, uint8 count, uint8 maxCount, auto isValid, uint8 fallback, uint8* out) {
            uint8 picked = 0;
            for (uint8 i = 0; i < count && i < maxCount && picked < 2; ++i) {
                if (!isValid(weapons[i])) {
                    continue;
                }
                bool duplicate = false;
                for (uint8 j = 0; j < picked; ++j) {
                    if (out[j] == weapons[i]) {
                        duplicate = true;
                    }
                }
                if (!duplicate) {
                    out[picked++] = weapons[i];
                }
            }
            while (picked < 2) {
                bool fallbackUsed = false;
                for (uint8 j = 0; j < picked; ++j) {
                    if (out[j] == fallback) {
                        fallbackUsed = true;
                    }
                }
                out[picked++] = fallbackUsed ? kEmptyWeaponSlot : fallback;
            }
        };

        uint8 vanillaWeapons[4] = {};
        pickPair(ccsData.meleeWeapons, ccsData.meleeWeaponCount, MELEE_WEAPON_COUNT, isValidMelee, WEAPON::REBELLION, vanillaWeapons);
        pickPair(ccsData.rangedWeapons, ccsData.rangedWeaponCount, RANGED_WEAPON_COUNT, isValidRanged, WEAPON::EBONY_IVORY, vanillaWeapons + 2);
        FillAwardSlot(vanillaWeapons, WEAPON::REBELLION, WEAPON::CERBERUS, ownsWeapon(WEAPON::CERBERUS));
        FillAwardSlot(vanillaWeapons + 2, WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, ownsWeapon(WEAPON::SHOTGUN));

        sessionData.weapons[0] = vanillaWeapons[0];
        sessionData.weapons[1] = vanillaWeapons[1];
        sessionData.weapons[2] = vanillaWeapons[2];
        sessionData.weapons[3] = vanillaWeapons[3];
        sessionData.meleeWeaponIndex = 0;
        sessionData.rangedWeaponIndex = 2;

        if (queuedMission) {
            for (uint8 i = 0; i < 4; ++i) {
                queuedMission->weapons[i] = vanillaWeapons[i];
                activeMission->weapons[i] = vanillaWeapons[i];
            }
        }
    } else {
        uint8 vanillaWeapons[4];
        memcpy(vanillaWeapons, queuedMission ? queuedMission->weapons : sessionData.weapons, sizeof(vanillaWeapons));
        FillAwardSlot(vanillaWeapons, WEAPON::REBELLION, WEAPON::CERBERUS, ownsWeapon(WEAPON::CERBERUS));
        FillAwardSlot(vanillaWeapons + 2, WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, ownsWeapon(WEAPON::SHOTGUN));

        auto mergeList = [](const uint8* vanillaPair, const uint8* oldList, uint8 oldCount, uint8 maxCount, auto isValid, uint8* out) {
            uint8 mergedCount = 0;
            auto append = [&](uint8 weapon) {
                if (!isValid(weapon) || mergedCount >= maxCount) {
                    return;
                }
                for (uint8 i = 0; i < mergedCount; ++i) {
                    if (out[i] == weapon) {
                        return;
                    }
                }
                out[mergedCount++] = weapon;
            };

            append(vanillaPair[0]);
            append(vanillaPair[1]);
            // Vanilla only owns the first two slots, rest of CCS stays put. Old slot 0/1 only backfills a dupe.
            for (uint8 i = 2; i < oldCount && i < maxCount; ++i) {
                append(oldList[i]);
            }
            for (uint8 i = 0; i < 2 && i < oldCount; ++i) {
                append(oldList[i]);
            }

            uint8 count = oldCount;
            if (count < 2) {
                count = 2;
            }
            if (count > maxCount) {
                count = maxCount;
            }
            if (count > mergedCount) {
                count = mergedCount;
            }
            return count;
        };

        uint8 newMelee[MELEE_WEAPON_COUNT] = {};
        uint8 newMeleeCount = mergeList(vanillaWeapons, ccsData.meleeWeapons, ccsData.meleeWeaponCount, MELEE_WEAPON_COUNT, isValidMelee, newMelee);
        for (uint8 i = 0; i < newMeleeCount; ++i) {
            ccsData.meleeWeapons[i] = newMelee[i];
        }
        ccsData.meleeWeaponCount = newMeleeCount;

        uint8 newRanged[RANGED_WEAPON_COUNT] = {};
        uint8 newRangedCount = mergeList(vanillaWeapons + 2, ccsData.rangedWeapons, ccsData.rangedWeaponCount, RANGED_WEAPON_COUNT, isValidRanged, newRanged);
        for (uint8 i = 0; i < newRangedCount; ++i) {
            ccsData.rangedWeapons[i] = newRanged[i];
        }
        ccsData.rangedWeaponCount = newRangedCount;

        ccsData.meleeWeaponIndex = 0;
        ccsData.lastMeleeWeaponIndex = 0;
        ccsData.rangedWeaponIndex = 0;
        ccsData.lastRangedWeaponIndex = 0;
    }

    const char* dir = wasCCS ? "toVanilla" : "toCCS";
    if (queuedMission) {
        Log("ProgressionTrace loadoutSync dir=%s session=%02X,%02X,%02X,%02X mission=%02X,%02X,%02X,%02X ccsMelee=%02X,%02X,%02X,%02X,%02X ccsMeleeCount=%u ccsRanged=%02X,%02X,%02X,%02X,%02X ccsRangedCount=%u",
            dir,
            static_cast<unsigned>(sessionData.weapons[0]),
            static_cast<unsigned>(sessionData.weapons[1]),
            static_cast<unsigned>(sessionData.weapons[2]),
            static_cast<unsigned>(sessionData.weapons[3]),
            static_cast<unsigned>(queuedMission->weapons[0]),
            static_cast<unsigned>(queuedMission->weapons[1]),
            static_cast<unsigned>(queuedMission->weapons[2]),
            static_cast<unsigned>(queuedMission->weapons[3]),
            static_cast<unsigned>(ccsData.meleeWeapons[0]),
            static_cast<unsigned>(ccsData.meleeWeapons[1]),
            static_cast<unsigned>(ccsData.meleeWeapons[2]),
            static_cast<unsigned>(ccsData.meleeWeapons[3]),
            static_cast<unsigned>(ccsData.meleeWeapons[4]),
            static_cast<unsigned>(ccsData.meleeWeaponCount),
            static_cast<unsigned>(ccsData.rangedWeapons[0]),
            static_cast<unsigned>(ccsData.rangedWeapons[1]),
            static_cast<unsigned>(ccsData.rangedWeapons[2]),
            static_cast<unsigned>(ccsData.rangedWeapons[3]),
            static_cast<unsigned>(ccsData.rangedWeapons[4]),
            static_cast<unsigned>(ccsData.rangedWeaponCount));
    } else {
        Log("ProgressionTrace loadoutSync dir=%s session=%02X,%02X,%02X,%02X mission=none ccsMelee=%02X,%02X,%02X,%02X,%02X ccsMeleeCount=%u ccsRanged=%02X,%02X,%02X,%02X,%02X ccsRangedCount=%u",
            dir,
            static_cast<unsigned>(sessionData.weapons[0]),
            static_cast<unsigned>(sessionData.weapons[1]),
            static_cast<unsigned>(sessionData.weapons[2]),
            static_cast<unsigned>(sessionData.weapons[3]),
            static_cast<unsigned>(ccsData.meleeWeapons[0]),
            static_cast<unsigned>(ccsData.meleeWeapons[1]),
            static_cast<unsigned>(ccsData.meleeWeapons[2]),
            static_cast<unsigned>(ccsData.meleeWeapons[3]),
            static_cast<unsigned>(ccsData.meleeWeapons[4]),
            static_cast<unsigned>(ccsData.meleeWeaponCount),
            static_cast<unsigned>(ccsData.rangedWeapons[0]),
            static_cast<unsigned>(ccsData.rangedWeapons[1]),
            static_cast<unsigned>(ccsData.rangedWeapons[2]),
            static_cast<unsigned>(ccsData.rangedWeapons[3]),
            static_cast<unsigned>(ccsData.rangedWeapons[4]),
            static_cast<unsigned>(ccsData.rangedWeaponCount));
    }
}

static void RefreshSessionExpFromNative(const SessionData& sessionData) {
    if (sessionData.character == CHARACTER::DANTE) {
        ImportNativeUnlocks(CHARACTER::DANTE, sessionData.expertise, sessionData.rangedWeaponLevels, sessionExpDataDante.unlocks, true);

        for (int style = STYLE::SWORDMASTER; style <= STYLE::ROYALGUARD; ++style) {
            sessionExpDataDante.styleExpPoints[style] = sessionData.styleExpPoints[style];
            sessionExpDataDante.styleLevels[style] = sessionData.styleLevels[style];
        }
    }
    else if (sessionData.character == CHARACTER::VERGIL) {
        ImportNativeUnlocks(CHARACTER::VERGIL, sessionData.expertise, sessionData.rangedWeaponLevels, sessionExpDataVergil.unlocks, true);

        sessionExpDataVergil.styleExpPoints[STYLE::DARK_SLAYER] = sessionData.styleExpPoints[STYLE::DARK_SLAYER];
        sessionExpDataVergil.styleLevels[STYLE::DARK_SLAYER] = sessionData.styleLevels[STYLE::DARK_SLAYER];
    }
}

void InitializeCrimsonExpFromVanilla() {
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

    RefreshSessionExpFromNative(sessionData);

    if (sessionData.character == CHARACTER::DANTE) {
        sessionExpDataDante.hasPairedWithActorSystem = true;
    }
    else if (sessionData.character == CHARACTER::VERGIL) {
        sessionExpDataVergil.hasPairedWithActorSystem = true;
    }
}

void MaintainUnlockAndExpertiseParity() {
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
    if (!Enable()) RestoreVanillaAwardSlots(sessionData);
    // This is to be called when loading the save to maintain parity between the Vanilla System and Actor System unlocks

    const bool actorEnabled = activeConfig.Actor.enable;
    const bool unpaired =
        (sessionData.character == CHARACTER::DANTE && !sessionExpDataDante.hasPairedWithActorSystem) ||
        (sessionData.character == CHARACTER::VERGIL && !sessionExpDataVergil.hasPairedWithActorSystem);

    if (actorEnabled && unpaired) {
        std::cout << "[Crimson] Initializing from Vanilla due to missing or reset session data.\n";
    }

    if (actorEnabled) {
        InitializeCrimsonExpFromVanilla();
    }
    else {
        RefreshSessionExpFromNative(sessionData);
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
    if (!activeConfig.Arcade.enable) {
        SetMemory(s_sessionDanteDoppelgangerDelays, 0, sizeof(s_sessionDanteDoppelgangerDelays));
    }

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
        RestoreVanillaAwardSlots(*reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250));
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

    SavePlayerActorExp(actorBaseAddr);
}

}; // namespace Exp

namespace {
struct ShopTestState {
    bool unlocks[64] = {};
    uint32 styleLevels[STYLE::MAX] = {};
    float styleExpPoints[STYLE::MAX] = {};
    bool devilArmUnlocks[DEVILARMUNLOCKS::COUNT] = {};
    bool gunUnlocks[GUNUNLOCKS::COUNT] = {};
    uint32 redOrbs = 0;
    bool actorSystemEnabled = true;
    bool maxMode = false;
    bool extraMoves = true;

    constexpr ShopValidationContext Context() const {
        ShopValidationContext context{};
        context.actorSystemEnabled = actorSystemEnabled;
        context.maxMode = maxMode;
        context.extraMoves = extraMoves;
        context.redOrbs = redOrbs;
        context.unlocks = unlocks;
        context.styleLevels = styleLevels;
        context.styleExpPoints = styleExpPoints;
        context.devilArmUnlocks = devilArmUnlocks;
        context.gunUnlocks = gunUnlocks;
        return context;
    }
};

constexpr bool TestDarkslayerClaim() {
    const auto& entry = kDanteStyles[countof(kDanteStyles) - 1];
    ShopTestState state{};
    if (ValidateStyleEntryPure(entry, ShopAction::Purchase, state.Context()) != ShopResult::PrerequisiteMissing) return false;
    auto unlocked = state.Context();
    unlocked.vergilUnlocked = true;
    unlocked.extraMoves = false;
    if (ValidateStyleEntryPure(entry, ShopAction::Purchase, unlocked) != ShopResult::ExtraMovesDisabled) return false;
    unlocked.extraMoves = true;
    if (entry.price != 0 || ValidateStyleEntryPure(entry, ShopAction::Purchase, unlocked) != ShopResult::Ok) return false;
    if (ValidateStyleEntryPure(entry, ShopAction::Refund, unlocked) != ShopResult::NotOwned) return false;
    state.unlocks[UNLOCK_DANTE::DARKSLAYER_STYLE] = true;
    unlocked.extraMoves = false;
    return ValidateStyleEntryPure(entry, ShopAction::Purchase, unlocked) == ShopResult::AlreadyOwned &&
        ValidateStyleEntryPure(entry, ShopAction::Refund, unlocked) == ShopResult::Ok;
}
static_assert(TestDarkslayerClaim());

template <size_t N>
constexpr bool CheckExtraMoveGating(const ShopUnlockEntry (&entries)[N], int16 baseCount) {
    for (size_t i = 0; i < N; ++i) {
        if (entries[i].extraMoveGated != (entries[i].unlockId > baseCount)) return false;
    }
    return true;
}
static_assert(CheckExtraMoveGating(kDanteDevilArms, UNLOCK_DANTE::COUNT));
static_assert(CheckExtraMoveGating(kDanteGuns, UNLOCK_DANTE::COUNT));
static_assert(CheckExtraMoveGating(kVergilDevilArms, UNLOCK_VERGIL::COUNT));
static_assert(CheckExtraMoveGating(kVergilSummonedSwords, UNLOCK_VERGIL::COUNT));

template <size_t N>
constexpr bool CheckStyleNatives(const ShopStyleEntry (&entries)[N]) {
    for (size_t i = 0; i < N; ++i) {
        const ShopStyleEntry& entry = entries[i];
        if (entry.moddedUnlockId < 0) {
            if (entry.native.kind != NativeUnlockKind::StyleLevel) return false;
            if (entry.native.style != entry.styleId || entry.native.tier != entry.styleLevel) return false;
        } else if (entry.native.kind != NativeUnlockKind::None) {
            return false;
        }
    }
    return true;
}
static_assert(CheckStyleNatives(kDanteStyles));
static_assert(CheckStyleNatives(kVergilStyles));

template <size_t N>
constexpr bool CheckUnlockCatalog(const ShopUnlockEntry (&entries)[N], uint8 character, ShopCategory category) {
    for (size_t i = 0; i < N; ++i) {
        if (entries[i].character != character || entries[i].category != category) return false;
    }
    return true;
}
static_assert(CheckUnlockCatalog(kDanteDevilArms, CHARACTER::DANTE, ShopCategory::DanteDevilArms));
static_assert(CheckUnlockCatalog(kDanteGuns, CHARACTER::DANTE, ShopCategory::DanteGuns));
static_assert(CheckUnlockCatalog(kVergilDevilArms, CHARACTER::VERGIL, ShopCategory::VergilDevilArms));
static_assert(CheckUnlockCatalog(kVergilSummonedSwords, CHARACTER::VERGIL, ShopCategory::VergilSummonedSwords));

template <size_t N>
constexpr bool CheckStyleCatalog(const ShopStyleEntry (&entries)[N], uint8 character, ShopCategory category) {
    for (size_t i = 0; i < N; ++i) {
        if (entries[i].character != character || entries[i].category != category) return false;
    }
    return true;
}
static_assert(CheckStyleCatalog(kDanteStyles, CHARACTER::DANTE, ShopCategory::DanteStyles));
static_assert(CheckStyleCatalog(kVergilStyles, CHARACTER::VERGIL, ShopCategory::VergilStyle));

constexpr bool TestShopProjectionBits() {
    byte32 words[8] = {};
    for (size_t i = 0; i < 8; ++i) words[i] = kDanteDefaultExpertise[i];
    bool unlocks[64] = {};
    unlocks[UNLOCK_DANTE::CERBERUS_REVOLVER_LEVEL_2] = true;
    unlocks[UNLOCK_DANTE::BEOWULF_STRAIGHT_LEVEL_2] = true;
    ProjectPurchasedExpertise(CHARACTER::DANTE, unlocks, words);
    if (words[1] != (kDanteDefaultExpertise[1] | 0x80u)) return false;
    if (words[3] != (kDanteDefaultExpertise[3] | 0x04000000u)) return false;
    if (words[0] != kDanteDefaultExpertise[0]) return false;

    uint32 levels[WEAPON_COUNT] = {};
    bool gunUnlocks[64] = {};
    gunUnlocks[UNLOCK_DANTE::EBONY_IVORY_LEVEL_2] = true;
    ProjectRangedLevels(CHARACTER::DANTE, gunUnlocks, levels);
    if (levels[WEAPON::EBONY_IVORY] != 1) return false;
    gunUnlocks[UNLOCK_DANTE::EBONY_IVORY_LEVEL_3] = true;
    ProjectRangedLevels(CHARACTER::DANTE, gunUnlocks, levels);
    if (levels[WEAPON::EBONY_IVORY] != 2) return false;
    return true;
}
static_assert(TestShopProjectionBits());

constexpr bool TestShopStyleMaskSeparation() {
    byte32 words[8] = {};
    for (size_t i = 0; i < 8; ++i) words[i] = kDanteDefaultExpertise[i];
    ApplyDanteStyleMasks(STYLE::SWORDMASTER, 2, words);
    if (words[1] != (kDanteDefaultExpertise[1] | 0x5000u)) return false;
    if (words[4] != (kDanteDefaultExpertise[4] | 0x1u)) return false;

    bool unlocks[64] = {};
    unlocks[UNLOCK_DANTE::CERBERUS_REVOLVER_LEVEL_2] = true;
    ProjectPurchasedExpertise(CHARACTER::DANTE, unlocks, words);
    if (words[1] != (kDanteDefaultExpertise[1] | 0x5000u | 0x80u)) return false;
    return true;
}
static_assert(TestShopStyleMaskSeparation());

constexpr bool TestShopRangedImport() {
    byte32 expertise[8] = {};
    uint32 ranged[5] = {};
    bool unlocks[64] = {};
    ranged[0] = 1;
    ImportNativeUnlocks(CHARACTER::DANTE, expertise, ranged, unlocks);
    if (!unlocks[UNLOCK_DANTE::EBONY_IVORY_LEVEL_2] || unlocks[UNLOCK_DANTE::EBONY_IVORY_LEVEL_3]) return false;

    bool unlocksInvalid[64] = {};
    ranged[0] = 3;
    ImportNativeUnlocks(CHARACTER::DANTE, expertise, ranged, unlocksInvalid);
    if (unlocksInvalid[UNLOCK_DANTE::EBONY_IVORY_LEVEL_2] || unlocksInvalid[UNLOCK_DANTE::EBONY_IVORY_LEVEL_3]) return false;

    bool unlocksMax[64] = {};
    ranged[0] = 2;
    ranged[1] = 2;
    ImportNativeUnlocks(CHARACTER::DANTE, expertise, ranged, unlocksMax);
    if (!unlocksMax[UNLOCK_DANTE::EBONY_IVORY_LEVEL_2] || !unlocksMax[UNLOCK_DANTE::EBONY_IVORY_LEVEL_3]) return false;
    if (!unlocksMax[UNLOCK_DANTE::SHOTGUN_LEVEL_2] || !unlocksMax[UNLOCK_DANTE::SHOTGUN_LEVEL_3]) return false;
    if (unlocksMax[UNLOCK_DANTE::ARTEMIS_LEVEL_2]) return false;

    byte32 bits[8] = {};
    bits[1] = 0x80u;
    bool unlocksBits[64] = {};
    ImportNativeUnlocks(CHARACTER::DANTE, bits, ranged, unlocksBits);
    if (!unlocksBits[UNLOCK_DANTE::CERBERUS_REVOLVER_LEVEL_2]) return false;
    if (unlocksBits[UNLOCK_DANTE::CERBERUS_WINDMILL]) return false;
    return true;
}
static_assert(TestShopRangedImport());

constexpr bool TestShopAuthoritativeImport() {
    byte32 expertise[8] = {};
    uint32 ranged[5] = {};
    ranged[0] = 1;

    bool additive[64] = {};
    additive[UNLOCK_DANTE::CERBERUS_REVOLVER_LEVEL_2] = true;
    additive[UNLOCK_DANTE::EBONY_IVORY_LEVEL_2] = true;
    additive[UNLOCK_DANTE::EBONY_IVORY_LEVEL_3] = true;
    additive[UNLOCK_DANTE::SPRINT] = true;
    ImportNativeUnlocks(CHARACTER::DANTE, expertise, ranged, additive);
    if (!additive[UNLOCK_DANTE::CERBERUS_REVOLVER_LEVEL_2]) return false;
    if (!additive[UNLOCK_DANTE::EBONY_IVORY_LEVEL_2]) return false;
    if (!additive[UNLOCK_DANTE::EBONY_IVORY_LEVEL_3]) return false;
    if (!additive[UNLOCK_DANTE::SPRINT]) return false;

    bool authoritative[64] = {};
    authoritative[UNLOCK_DANTE::CERBERUS_REVOLVER_LEVEL_2] = true;
    authoritative[UNLOCK_DANTE::EBONY_IVORY_LEVEL_3] = true;
    authoritative[UNLOCK_DANTE::SPRINT] = true;
    ImportNativeUnlocks(CHARACTER::DANTE, expertise, ranged, authoritative, true);
    if (authoritative[UNLOCK_DANTE::CERBERUS_REVOLVER_LEVEL_2]) return false;
    if (!authoritative[UNLOCK_DANTE::EBONY_IVORY_LEVEL_2]) return false;
    if (authoritative[UNLOCK_DANTE::EBONY_IVORY_LEVEL_3]) return false;
    if (!authoritative[UNLOCK_DANTE::SPRINT]) return false;
    return true;
}
static_assert(TestShopAuthoritativeImport());

constexpr bool TestShopValidationGuards() {
    ShopTestState state{};
    state.redOrbs = 50000;

    const ShopUnlockEntry* cerbRevolver = FindUnlockEntry(CHARACTER::DANTE, UNLOCK_DANTE::CERBERUS_REVOLVER_LEVEL_2);
    if (!cerbRevolver) return false;
    if (ValidateUnlockEntryPure(*cerbRevolver, ShopAction::Purchase, state.Context()) != ShopResult::WeaponLocked) return false;
    state.devilArmUnlocks[DEVILARMUNLOCKS::CERBERUS] = true;
    if (ValidateUnlockEntryPure(*cerbRevolver, ShopAction::Purchase, state.Context()) != ShopResult::Ok) return false;
    state.redOrbs = cerbRevolver->price - 1;
    if (ValidateUnlockEntryPure(*cerbRevolver, ShopAction::Purchase, state.Context()) != ShopResult::InsufficientFunds) return false;
    state.redOrbs = 0;
    if (ValidateUnlockEntryPure(*cerbRevolver, ShopAction::Refund, state.Context()) != ShopResult::NotOwned) return false;

    const ShopUnlockEntry* sprint = FindUnlockEntry(CHARACTER::DANTE, UNLOCK_DANTE::SPRINT);
    if (!sprint) return false;
    state.extraMoves = false;
    if (ValidateUnlockEntryPure(*sprint, ShopAction::Purchase, state.Context()) != ShopResult::ExtraMovesDisabled) return false;
    state.extraMoves = true;
    state.maxMode = true;
    if (ValidateUnlockEntryPure(*sprint, ShopAction::Purchase, state.Context()) != ShopResult::Disabled) return false;
    return true;
}
static_assert(TestShopValidationGuards());

constexpr bool TestShopStyleGateAndDependencies() {
    ShopTestState state{};
    state.redOrbs = 50000;
    state.unlocks[UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_1] = true;
    state.styleLevels[STYLE::DARK_SLAYER] = STYLE_LEVEL::LEVEL_TWO;

    const ShopUnlockEntry* rapidSlash2 = FindUnlockEntry(CHARACTER::VERGIL, UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_2);
    if (!rapidSlash2) return false;
    if (ValidateUnlockEntryPure(*rapidSlash2, ShopAction::Purchase, state.Context()) != ShopResult::StyleGateMissing) return false;
    state.styleLevels[STYLE::DARK_SLAYER] = STYLE_LEVEL::LEVEL_THREE;
    if (ValidateUnlockEntryPure(*rapidSlash2, ShopAction::Purchase, state.Context()) != ShopResult::Ok) return false;

    state.unlocks[UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_2] = true;
    const ShopUnlockEntry* rapidSlash1 = FindUnlockEntry(CHARACTER::VERGIL, UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_1);
    if (!rapidSlash1) return false;
    if (ValidateUnlockEntryPure(*rapidSlash1, ShopAction::Refund, state.Context()) != ShopResult::HasDependents) return false;
    state.unlocks[UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_2] = false;
    state.unlocks[UNLOCK_VERGIL::YAMATO_RISING_STAR] = true;
    if (ValidateUnlockEntryPure(*rapidSlash1, ShopAction::Refund, state.Context()) != ShopResult::HasDependents) return false;

    const ShopStyleEntry* darkSlayer3 = FindStyleEntry(CHARACTER::VERGIL, STYLE::DARK_SLAYER, STYLE_LEVEL::LEVEL_THREE);
    if (!darkSlayer3) return false;
    state.unlocks[UNLOCK_VERGIL::YAMATO_RAPID_SLASH_LEVEL_2] = true;
    if (ValidateStyleEntryPure(*darkSlayer3, ShopAction::Refund, state.Context()) != ShopResult::HasDependents) return false;
    return true;
}
static_assert(TestShopStyleGateAndDependencies());

constexpr bool TestShopStyleDiscountAndTiers() {
    const ShopStyleEntry* sm2 = FindStyleEntry(CHARACTER::DANTE, STYLE::SWORDMASTER, STYLE_LEVEL::LEVEL_TWO);
    const ShopStyleEntry* sm3 = FindStyleEntry(CHARACTER::DANTE, STYLE::SWORDMASTER, STYLE_LEVEL::LEVEL_THREE);
    if (!sm2 || !sm3) return false;

    float styleExp[STYLE::MAX] = {};
    styleExp[STYLE::SWORDMASTER] = 15000.0f;
    if (GetShopStyleDiscountPercentPure(*sm2, styleExp) != 50) return false;
    if (GetShopStylePricePure(*sm2, styleExp) != 10000) return false;
    styleExp[STYLE::SWORDMASTER] = 40000.0f;
    if (GetShopStyleDiscountPercentPure(*sm2, styleExp) != 100) return false;
    if (GetShopStylePricePure(*sm2, styleExp) != 0) return false;

    ShopTestState state{};
    state.styleExpPoints[STYLE::SWORDMASTER] = 15000.0f;
    state.redOrbs = 10000;
    if (ValidateStyleEntryPure(*sm2, ShopAction::Purchase, state.Context()) != ShopResult::Ok) return false;

    state.styleExpPoints[STYLE::SWORDMASTER] = 0.0f;
    state.styleLevels[STYLE::SWORDMASTER] = 0;
    if (ValidateStyleEntryPure(*sm3, ShopAction::Purchase, state.Context()) != ShopResult::PrerequisiteMissing) return false;
    state.styleLevels[STYLE::SWORDMASTER] = 1;
    state.redOrbs = sm3->price;
    if (ValidateStyleEntryPure(*sm3, ShopAction::Purchase, state.Context()) != ShopResult::Ok) return false;
    if (ValidateStyleEntryPure(*sm2, ShopAction::Purchase, state.Context()) != ShopResult::AlreadyOwned) return false;
    return true;
}
static_assert(TestShopStyleDiscountAndTiers());

constexpr bool TestShopRefundCreditOverflow() {
    const ShopUnlockEntry* stinger1 = FindUnlockEntry(CHARACTER::DANTE, UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1);
    if (!stinger1) return false;
    ShopTestState state{};
    state.unlocks[UNLOCK_DANTE::REBELLION_STINGER_LEVEL_1] = true;
    state.redOrbs = 0xFFFFFFFFu - stinger1->price;
    if (ValidateUnlockEntryPure(*stinger1, ShopAction::Refund, state.Context()) != ShopResult::Ok) return false;
    state.redOrbs += 1;
    if (ValidateUnlockEntryPure(*stinger1, ShopAction::Refund, state.Context()) != ShopResult::CreditOverflow) return false;
    return true;
}
static_assert(TestShopRefundCreditOverflow());
} // namespace
} // namespace ExpConfig
