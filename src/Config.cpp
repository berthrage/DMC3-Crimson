    #include <stdio.h>
#include <string.h>

#include "Core/RapidJSON.h"
#define RAPIDJSON_HAS_STDSTRING 1

// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include "Config.hpp"
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include "Global.hpp"
#include <iostream>

#include "Core/Macros.h"

using namespace DI8;

#include "Core/DebugSwitch.hpp"
#include "CrimsonFileHandling.hpp"

inline const char* directoryName = Paths::config;
inline const char* fileName      = "CrimsonConfig.json";
inline const char* fileNameGameplay = "CrimsonConfigGameplay.json";
inline const char* fileNameInput = "CrimsonInput.json";

char locationConfig[64] = {};
char locationConfigGameplay[64] = {};
char locationConfigInput[64] = {};

// Kalina Ann hook does mulps on activeConfig.kalinaAnnHookMultiplier, so the base must be 16-aligned.
alignas(16) Config defaultConfig;
alignas(16) Config queuedConfig;
alignas(16) Config activeConfig;

// $GetDataStart

PlayerData& GetDefaultPlayerData(uint8 playerIndex) {
    return defaultConfig.Actor.playerProfileData[playerIndex].GetPlayerData();
}

PlayerData& GetActivePlayerData(uint8 playerIndex) {
    return activeConfig.Actor.playerProfileData[playerIndex].GetPlayerData();
}

PlayerData& GetQueuedPlayerData(uint8 playerIndex) {
    return queuedConfig.Actor.playerProfileData[playerIndex].GetPlayerData();
}

PlayerData& GetPlayerData(uint8 playerIndex) {
    return GetActivePlayerData(playerIndex);
}

CharacterData& GetDefaultCharacterData(uint8 playerIndex, uint8 characterIndex, uint8 entityIndex) {
    auto& playerData = GetDefaultPlayerData(playerIndex);

    return playerData.characterData[characterIndex][entityIndex];
}

CharacterData& GetActiveCharacterData(uint8 playerIndex, uint8 characterIndex, uint8 entityIndex) {
    auto& playerData = GetActivePlayerData(playerIndex);

    return playerData.characterData[characterIndex][entityIndex];
}

CharacterData& GetQueuedCharacterData(uint8 playerIndex, uint8 characterIndex, uint8 entityIndex) {
    auto& playerData = GetQueuedPlayerData(playerIndex);

    return playerData.characterData[characterIndex][entityIndex];
}

CharacterData& GetCharacterData(uint8 playerIndex, uint8 characterIndex, uint8 entityIndex) {
    auto& playerData = GetPlayerData(playerIndex);

    return playerData.characterData[characterIndex][entityIndex];
}

// $GetDataEnd

void ApplyDefaultCharacterData(CharacterData& characterData, uint8 character) {
    //SetMemory(&characterData, 0, sizeof(CharacterData));
    uint8 lastMaxMeleeWeaponCount = 5;
    uint8 lastMaxRangedWeaponCount = 5;
    uint8 lastMaxMeleeWeaponCountVergil = MELEE_WEAPON_COUNT_VERGIL;

    switch (character) {
    case CHARACTER::DANTE: {
		characterData.character = CHARACTER::DANTE;
		
        characterData = {CHARACTER::DANTE, 0, true, false, CHARACTER::DANTE, 0,
            {
                {
                    STYLE::TRICKSTER,
                    STYLE::TRICKSTER,
                },
                {
                    STYLE::SWORDMASTER,
                    STYLE::QUICKSILVER,
                },
                {
                    STYLE::ROYALGUARD,
                    STYLE::ROYALGUARD,
                },
                {
                    STYLE::GUNSLINGER,
                    STYLE::DOPPELGANGER,
                },
            },
            {},
            {
                GAMEPAD::UP,
                GAMEPAD::RIGHT,
                GAMEPAD::DOWN,
                GAMEPAD::LEFT,
            },
            0, lastMaxMeleeWeaponCount,

            {
                WEAPON::REBELLION,
				WEAPON::CERBERUS,
				WEAPON::AGNI_RUDRA,
				WEAPON::NEVAN,
				WEAPON::BEOWULF_DANTE,
            },
            0, 0, WEAPON_SWITCH_TYPE::LINEAR, RIGHT_STICK, lastMaxRangedWeaponCount,
            {
                WEAPON::EBONY_IVORY,
				WEAPON::SHOTGUN,
				WEAPON::ARTEMIS,
				WEAPON::SPIRAL,
				WEAPON::KALINA_ANN,
            },
            0, 0, WEAPON_SWITCH_TYPE::LINEAR, RIGHT_STICK};

        break;
    };
    case CHARACTER::BOB: {
        characterData = {CHARACTER::BOB};

        break;
    };
    case CHARACTER::LADY: {
        characterData = {CHARACTER::LADY};

        break;
    };
    case CHARACTER::VERGIL: {
        characterData = {CHARACTER::VERGIL, 0, true, false, CHARACTER::DANTE, 0,
            {
                {
                    STYLE::DARK_SLAYER,
                    STYLE::DARK_SLAYER,
                },
                {
                    STYLE::DARK_SLAYER,
                    STYLE::QUICKSILVER,
                },
                {
                    STYLE::DARK_SLAYER,
                    STYLE::DARK_SLAYER,
                },
                {
                    STYLE::DARK_SLAYER,
                    STYLE::DOPPELGANGER,
                },
            },
            {},
            {
                GAMEPAD::UP,
                GAMEPAD::RIGHT,
                GAMEPAD::DOWN,
                GAMEPAD::LEFT,
            },
            0, lastMaxMeleeWeaponCountVergil,
            {
                WEAPON::YAMATO_VERGIL,
				WEAPON::BEOWULF_VERGIL,
				WEAPON::YAMATO_FORCE_EDGE,
            },
            0, 0, WEAPON_SWITCH_TYPE::LINEAR, RIGHT_STICK};
        characterData.rangedWeaponCount = 0;

        break;
    };
    case CHARACTER::BOSS_LADY: {
        characterData = {CHARACTER::BOSS_LADY};

        break;
    };
    case CHARACTER::BOSS_VERGIL: {
        characterData = {CHARACTER::BOSS_VERGIL};

        break;
    };
    }
}

void ApplyDefaultPlayerData(PlayerData& playerData, uint8 profileIndex) {
    playerData.hotswapType = HOTSWAPTYPE::OFF;
    playerData.characterCount = 2;
    playerData.characterIndex = 0;
    playerData.loadoutCount = 2;

    uint8 primaryCharacter   = (profileIndex == PROFILE::VERGIL) ? CHARACTER::VERGIL : CHARACTER::DANTE;
    uint8 secondaryCharacter = (primaryCharacter == CHARACTER::DANTE) ? CHARACTER::VERGIL : CHARACTER::DANTE;

    old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
        old_for_all(uint8, entityIndex, ENTITY_COUNT) {
            ApplyDefaultCharacterData(
                playerData.characterData[characterIndex][entityIndex], (characterIndex == 1) ? secondaryCharacter : primaryCharacter);
        }
    }

    //Loadouts 2-3 start as copies of the first character's weapons.
    auto& mainCharacterData = playerData.characterData[0][ENTITY::MAIN];

    old_for_all(uint8, loadoutIndex, LOADOUT_COUNT - 1) {
        auto& loadout = playerData.extraLoadouts[loadoutIndex];

        loadout.meleeWeaponCount = mainCharacterData.meleeWeaponCount;
        CopyMemory(loadout.meleeWeapons, mainCharacterData.meleeWeapons, sizeof(loadout.meleeWeapons));

        loadout.rangedWeaponCount = mainCharacterData.rangedWeaponCount;
        CopyMemory(loadout.rangedWeapons, mainCharacterData.rangedWeapons, sizeof(loadout.rangedWeapons));
    }
}

namespace JSON {

#include "Core/JSON.h"

#pragma region CreateMembers

void CreateMembers_CharacterDataContent(rapidjson::Value& member, CharacterData& config) {
    Create<uint8>(member, "character", config.character);
    Create<uint8>(member, "costume", config.costume);
    Create<bool>(member, "ignoreCostume", config.ignoreCostume);
    Create<bool>(member, "forceFiles", config.forceFiles);
    Create<uint8>(member, "forceFilesCharacter", config.forceFilesCharacter);
    Create<uint8>(member, "forceFilesCostume", config.forceFilesCostume);

    CreateArray2<uint8, STYLE_COUNT, 2>(member, "styles", config.styles);

    CreateArray<uint8, STYLE_COUNT>(member, "styleIndices", config.styleIndices);

    CreateArray<byte16, STYLE_COUNT>(member, "styleButtons", config.styleButtons);

    Create<uint8>(member, "styleButtonIndex", config.styleButtonIndex);


    Create<uint8>(member, "meleeWeaponCount", config.meleeWeaponCount);

    CreateArray<uint8, MELEE_WEAPON_COUNT>(member, "meleeWeapons", config.meleeWeapons);

    Create<uint8>(member, "meleeWeaponIndex", config.meleeWeaponIndex);
    Create<uint8>(member, "lastMeleeWeaponIndex", config.lastMeleeWeaponIndex);
    Create<uint8>(member, "meleeWeaponSwitchType", config.meleeWeaponSwitchType);
    Create<uint8>(member, "meleeWeaponSwitchStick", config.meleeWeaponSwitchStick);


    Create<uint8>(member, "rangedWeaponCount", config.rangedWeaponCount);

    CreateArray<uint8, RANGED_WEAPON_COUNT>(member, "rangedWeapons", config.rangedWeapons);

    Create<uint8>(member, "rangedWeaponIndex", config.rangedWeaponIndex);
    Create<uint8>(member, "lastRangedWeaponIndex", config.lastRangedWeaponIndex);
    Create<uint8>(member, "rangedWeaponSwitchType", config.rangedWeaponSwitchType);
    Create<uint8>(member, "rangedWeaponSwitchStick", config.rangedWeaponSwitchStick);
}


void CreateMembers_LoadoutDataContent(rapidjson::Value& member, LoadoutData& config) {
    Create<uint8>(member, "meleeWeaponCount", config.meleeWeaponCount);

    CreateArray<uint8, MELEE_WEAPON_COUNT>(member, "meleeWeapons", config.meleeWeapons);

    Create<uint8>(member, "rangedWeaponCount", config.rangedWeaponCount);

    CreateArray<uint8, RANGED_WEAPON_COUNT>(member, "rangedWeapons", config.rangedWeapons);
}


void CreateMembers_PlayerDataContent(rapidjson::Value& member, PlayerData& config) {
    Create<uint8>(member, "hotswapType", config.hotswapType);
    Create<uint8>(member, "collisionGroup", config.collisionGroup);
    Create<uint8>(member, "characterCount", config.characterCount);
    Create<uint8>(member, "characterIndex", config.characterIndex);
    Create<uint8>(member, "lastCharacterIndex", config.lastCharacterIndex);
    Create<uint8>(member, "activeCharacterIndex", config.activeCharacterIndex);


    auto& characterData = CreateArray2<struct_t, CHARACTER_COUNT, ENTITY_COUNT>(member, "characterData");

    for_all(characterIndex, CHARACTER_COUNT) {
        for_all(entityIndex, ENTITY_COUNT) {
            auto& member2 = characterData[characterIndex][entityIndex];
            auto& config2 = config.characterData[characterIndex][entityIndex];

            CreateMembers_CharacterDataContent(member2, config2);
        }
    }

    Create<uint8>(member, "loadoutCount", config.loadoutCount);

    auto& extraLoadouts = CreateArray<struct_t, LOADOUT_COUNT - 1>(member, "extraLoadouts");

    for_all(loadoutIndex, LOADOUT_COUNT - 1) {
        CreateMembers_LoadoutDataContent(extraLoadouts[loadoutIndex], config.extraLoadouts[loadoutIndex]);
    }


    Create<bool>(member, "removeBusyFlag", config.removeBusyFlag);

    CreateArray<byte16, 4>(member, "removeBusyFlagButtons", config.removeBusyFlagButtons);
}


/// <summary>
/// Creates the JSON fields for a PlayerProfileData struct
/// & Sets up the playerdata structs in the profileData struct with default valuea
/// </summary>
/// <param name="member">Json to store the values in</param>
/// <param name="profile">Profile data struct</param>
void CreateMembers_ProfileDataContent(rapidjson::Value& member, PlayerProfileData& profile) {
    Create<uint8>(member, "profileIndex", profile.profileIndex);
    Create<bool>(member, "profileChosen", profile.profileChosen);
    CreateArray<struct_t, PROFILE_COUNT>(member, "playerData");
    for_all(index, PROFILE_COUNT) {
        auto& member2 = member["playerData"][index];
        auto& config2 = profile.playerData[index];

        CreateMembers_PlayerDataContent(member2, config2);
    }
}

template <typename T, new_size_t length> rapidjson::Value& CreateMembers_Vec2(rapidjson::Value& member, T (&name)[length], vec2& config) {
    auto& newMember = Create<struct_t>(member, name);

    Create<float>(newMember, "x", config.x);
    Create<float>(newMember, "y", config.y);

    return newMember;
}

template <typename T, new_size_t length> rapidjson::Value& CreateMembers_Vec4(rapidjson::Value& member, T (&name)[length], vec4& config) {
    auto& newMember = Create<struct_t>(member, name);

    Create<float>(newMember, "x", config.x);
    Create<float>(newMember, "y", config.y);
    Create<float>(newMember, "z", config.z);
    Create<float>(newMember, "a", config.a);

    return newMember;
}

void CreateMembers_ConfigCreateEnemyActorDataContent(rapidjson::Value& member, ConfigCreateEnemyActorData& config) {
    Create<uint32>(member, "enemy", config.enemy);
    Create<uint32>(member, "variant", config.variant);
    CreateMembers_Vec4(member, "position", config.position);
    Create<uint16>(member, "rotation", config.rotation);
    Create<bool>(member, "useMainActorData", config.useMainActorData);
    Create<uint16>(member, "spawnMethod", config.spawnMethod);
}

void CreateMembers_OverlayDataContent(rapidjson::Value& member, Config::OverlayData& config) {
    Create<bool>(member, "enable", config.enable);
    CreateMembers_Vec2(member, "pos", config.pos);
    CreateArray<float, 4>(member, "color", config.color);
}

void CreateMembers_BarsDataContent(rapidjson::Value& member, Config::BarsData& config) {
    Create<bool>(member, "enable", config.enable);
    Create<bool>(member, "run", config.run);
    CreateMembers_Vec2(member, "size", config.size);
    CreateMembers_Vec2(member, "pos", config.pos);
    Create<uint32>(member, "lastX", config.lastX);
    Create<uint32>(member, "lastY", config.lastY);

    CreateArray<float, 4>(member, "hitColor", config.hitColor);
    CreateArray<float, 4>(member, "magicColor", config.magicColor);
}

void CreateMembers_KeyDataContent(rapidjson::Value& member, KeyData& config) {
    CreateArray<byte8, 4>(member, "keys", config.keys);

    Create<new_size_t>(member, "keyCount", config.keyCount);
}

void CreateMembers(Config& config_) {
    DebugLogFunction();

    {
        auto& member = Create<struct_t>(crimsonConfigRoot, "Actor");
        auto& config = config_.Actor;

        Create<bool>(member, "enable", config.enable);
        Create<uint8>(member, "playerCount", config.playerCount);

        auto& playerData = CreateArray<struct_t, PLAYER_COUNT>(member, "playerProfileData");

        for_all(playerIndex, PLAYER_COUNT) {
            auto& member2 = playerData[playerIndex];
            auto& config2 = config.playerProfileData[playerIndex];

            CreateMembers_ProfileDataContent(member2, config2);
        }
    }

    {
        auto& member = Create<struct_t>(crimsonConfigRoot, "Arcade");
        auto& config = config_.Arcade;

        Create<bool>(member, "enable", config.enable);
        Create<uint32>(member, "mission", config.mission);
        Create<uint32>(member, "mode", config.mode);
        Create<uint32>(member, "room", config.room);
        Create<bool>(member, "enableRoomSelection", config.enableRoomSelection);
        Create<uint32>(member, "position", config.position);
        Create<bool>(member, "enablePositionSelection", config.enablePositionSelection);
        Create<uint8>(member, "floor", config.floor);
        Create<uint16>(member, "level", config.level);
        Create<float>(member, "hitPoints", config.hitPoints);
        Create<float>(member, "magicPoints", config.magicPoints);
        Create<uint8>(member, "character", config.character);
        Create<uint8>(member, "costume", config.costume);
        Create<uint32>(member, "style", config.style);

        CreateArray<uint8, 4>(member, "weapons", config.weapons);
    }


    {
        auto& member = Create<struct_t>(crimsonConfigRoot, "BossRush");
        auto& config = config_.BossRush;

        Create<bool>(member, "enable", config.enable);

        {
            auto& member2 = Create<struct_t>(member, "Mission5");
            auto& config2 = config.Mission5;

            Create<bool>(member2, "skipJester", config2.skipJester);
        }

        {
            auto& member2 = Create<struct_t>(member, "Mission12");
            auto& config2 = config.Mission12;

            Create<bool>(member2, "skipJester", config2.skipJester);
            Create<bool>(member2, "skipGeryonPart1", config2.skipGeryonPart1);
        }

        {
            auto& member2 = Create<struct_t>(member, "Mission17");
            auto& config2 = config.Mission17;

            Create<bool>(member2, "skipJester", config2.skipJester);
        }

        {
            auto& member2 = Create<struct_t>(member, "Mission19");
            auto& config2 = config.Mission19;

            Create<bool>(member2, "skipArkhamPart1", config2.skipArkhamPart1);
            Create<bool>(member2, "skipArkhamPart2", config2.skipArkhamPart2);
        }
    }


    auto& member = crimsonConfigRoot;
    auto& config = config_;

    Create<bool>(member, "welcome", config.welcome);
    Create<bool>(member, "hideBeowulfDante", config.hideBeowulfDante);
    Create<bool>(member, "hideBeowulfVergil", config.hideBeowulfVergil);
    Create<uint8>(member, "dotShadow", config.dotShadow);
    Create<bool>(member, "noDevilForm", config.noDevilForm);
    Create<bool>(member, "resetPermissions", config.resetPermissions);

    Create<bool>(member, "forceIconFocus", config.forceIconFocus);
    Create<bool>(member, "skipIntro", config.skipIntro);
    Create<bool>(member, "skipCutscenes", config.skipCutscenes);
    Create<bool>(member, "enableFileMods", config.enableFileMods);
    Create<uint8>(member, "vSync", config.vSync);
    Create<bool>(member, "hideMouseCursor", config.hideMouseCursor);
    Create<int32>(member, "windowPosX", config.windowPosX);
    Create<int32>(member, "windowPosY", config.windowPosY);
    Create<bool>(member, "forceWindowFocus", config.forceWindowFocus);
	Create<float>(member, "globalScale", config.globalScale);

    Create<uint8>(member, "enemyCount", config.enemyCount);

    {
        auto& newMember = CreateArray<struct_t, 30>(member, "configCreateEnemyActorData");

        for_all(index, 30) {
            auto& member2 = newMember[index];
            auto& config2 = config.configCreateEnemyActorData[index];

            CreateMembers_ConfigCreateEnemyActorDataContent(member2, config2);
        }
    }

    Create<bool>(member, "enemyAutoSpawn", config.enemyAutoSpawn);


    {
        auto& member2 = Create<struct_t>(member, "debugOverlayData");
        auto& config2 = config.debugOverlayData;

        CreateMembers_OverlayDataContent(member2, config2);

        Create<bool>(member2, "showFocus", config2.showFocus);
        Create<bool>(member2, "showFPS", config2.showFPS);
        Create<bool>(member2, "showSizes", config2.showSizes);
        Create<bool>(member2, "showFrameRateMultiplier", config2.showFrameRateMultiplier);
        Create<bool>(member2, "showEventData", config2.showEventData);
        Create<bool>(member2, "showPosition", config2.showPosition);
        Create<bool>(member2, "showRegionData", config2.showRegionData);
    }


    {
        auto& member2 = Create<struct_t>(member, "missionOverlayData");
        auto& config2 = config.missionOverlayData;

        CreateMembers_OverlayDataContent(member2, config2);
    }

    {
        auto& member2 = Create<struct_t>(member, "bossLadyActionsOverlayData");
        auto& config2 = config.bossLadyActionsOverlayData;

        CreateMembers_OverlayDataContent(member2, config2);
    }

    {
        auto& member2 = Create<struct_t>(member, "bossVergilActionsOverlayData");
        auto& config2 = config.bossVergilActionsOverlayData;

        CreateMembers_OverlayDataContent(member2, config2);
    }


    Create<float>(member, "kalinaAnnHookGrenadeHeight", config.kalinaAnnHookGrenadeHeight);
    Create<float>(member, "kalinaAnnHookGrenadeTime", config.kalinaAnnHookGrenadeTime);
    CreateMembers_Vec4(member, "kalinaAnnHookMultiplier", config.kalinaAnnHookMultiplier);

    Create<bool>(member, "enableBossLadyFixes", config.enableBossLadyFixes);
    Create<bool>(member, "enableBossVergilFixes", config.enableBossVergilFixes);
    Create<bool>(member, "enablePVPFixes", config.enablePVPFixes);
    Create<bool>(member, "soundIgnoreEnemyData", config.soundIgnoreEnemyData);
    Create<uint8>(member, "dergil", config.dergil);
    Create<uint8>(member, "costumeRespectsProgression", config.costumeRespectsProgression);

    CreateArray<uint8, 2>(member, "beowulfVergilAirRisingSunCount", config.beowulfVergilAirRisingSunCount);


    {
        auto& member = CreateArray<struct_t, PLAYER_COUNT>(crimsonConfigRoot, "barsData");
        auto& config = config_.barsData;

        for_all(playerIndex, PLAYER_COUNT) {
            auto& member2 = member[playerIndex];
            auto& config2 = config[playerIndex];

            CreateMembers_BarsDataContent(member2, config2);
        }
    }

    Create<bool>(member, "forceSyncHitMagicPoints", config.forceSyncHitMagicPoints);
    Create<bool>(member, "updateLockOns", config.updateLockOns);
    Create<bool>(member, "showCredits", config.showCredits);

    {
        auto& member = CreateArray<struct_t, HOTKEY_COUNT>(crimsonConfigRoot, "keyData");
        auto& config = config_.keyData;

        for_all(index, HOTKEY_COUNT) {
            auto& member2 = member[index];
            auto& config2 = config[index];

            CreateMembers_KeyDataContent(member2, config2);
        }
    }


    Create<bool>(member, "absoluteUnit", config.absoluteUnit);
    Create<bool>(member, "disablePlayerActorIdleTimer", config.disablePlayerActorIdleTimer);
    Create<bool>(member, "rebellionInfiniteShredder", config.rebellionInfiniteShredder);
    Create<bool>(member, "rebellionHoldDrive", config.rebellionHoldDrive);
}

#pragma endregion

#pragma region ToJSON

void ToJSON_CharacterData(rapidjson::Value& member, CharacterData& config) {
    Set<uint8>(member["character"], config.character);
    Set<uint8>(member["costume"], config.costume);
    Set<bool>(member["ignoreCostume"], config.ignoreCostume);
    Set<bool>(member["forceFiles"], config.forceFiles);
    Set<uint8>(member["forceFilesCharacter"], config.forceFilesCharacter);
    Set<uint8>(member["forceFilesCostume"], config.forceFilesCostume);

    SetArray2<uint8, STYLE_COUNT, 2>(member["styles"], config.styles);
    SetArray<uint8, STYLE_COUNT>(member["styleIndices"], config.styleIndices);
    SetArray<byte16, STYLE_COUNT>(member["styleButtons"], config.styleButtons);

    Set<uint8>(member["styleButtonIndex"], config.styleButtonIndex);


    Set<uint8>(member["meleeWeaponCount"], config.meleeWeaponCount);

    SetArray<uint8, MELEE_WEAPON_COUNT>(member["meleeWeapons"], config.meleeWeapons);

    Set<uint8>(member["meleeWeaponIndex"], config.meleeWeaponIndex);
    Set<uint8>(member["lastMeleeWeaponIndex"], config.lastMeleeWeaponIndex);
    Set<uint8>(member["meleeWeaponSwitchType"], config.meleeWeaponSwitchType);
    Set<uint8>(member["meleeWeaponSwitchStick"], config.meleeWeaponSwitchStick);


    Set<uint8>(member["rangedWeaponCount"], config.rangedWeaponCount);

    SetArray<uint8, RANGED_WEAPON_COUNT>(member["rangedWeapons"], config.rangedWeapons);

    Set<uint8>(member["rangedWeaponIndex"], config.rangedWeaponIndex);
    Set<uint8>(member["lastRangedWeaponIndex"], config.lastRangedWeaponIndex);
    Set<uint8>(member["rangedWeaponSwitchType"], config.rangedWeaponSwitchType);
    Set<uint8>(member["rangedWeaponSwitchStick"], config.rangedWeaponSwitchStick);
}

void ToJSON_LoadoutData(rapidjson::Value& member, LoadoutData& config) {
    Set<uint8>(member["meleeWeaponCount"], config.meleeWeaponCount);

    SetArray<uint8, MELEE_WEAPON_COUNT>(member["meleeWeapons"], config.meleeWeapons);

    Set<uint8>(member["rangedWeaponCount"], config.rangedWeaponCount);

    SetArray<uint8, RANGED_WEAPON_COUNT>(member["rangedWeapons"], config.rangedWeapons);
}

void ToJSON_PlayerData(rapidjson::Value& member, PlayerData& config) {
    Set<uint8>(member["collisionGroup"], config.collisionGroup);
    Set<uint8>(member["hotswapType"], config.hotswapType);
    Set<uint8>(member["characterCount"], config.characterCount);
    Set<uint8>(member["characterIndex"], config.characterIndex);
    Set<uint8>(member["lastCharacterIndex"], config.lastCharacterIndex);
    Set<uint8>(member["activeCharacterIndex"], config.activeCharacterIndex);


    for_all(characterIndex, CHARACTER_COUNT) {
        for_all(entityIndex, ENTITY_COUNT) {
            ToJSON_CharacterData(member["characterData"][characterIndex][entityIndex], config.characterData[characterIndex][entityIndex]);
        }
    }

    Set<uint8>(member["loadoutCount"], config.loadoutCount);

    for_all(loadoutIndex, LOADOUT_COUNT - 1) {
        ToJSON_LoadoutData(member["extraLoadouts"][loadoutIndex], config.extraLoadouts[loadoutIndex]);
    }


    Set<bool>(member["removeBusyFlag"], config.removeBusyFlag);

    SetArray<byte16, 4>(member["removeBusyFlagButtons"], config.removeBusyFlagButtons);
}

void ToJSON_ProfileData(rapidjson::Value& member, PlayerProfileData& config) {
    Set<uint8>(member["profileIndex"], config.profileIndex);
    Set<bool>(member["profileChosen"], config.profileChosen);
    for_all(profileIndex, PROFILE_COUNT) {
        JSON::ToJSON_PlayerData(member["playerData"][profileIndex], config.playerData[profileIndex]);
    }
}
void ToJSON_Vec2(rapidjson::Value& member, vec2& config) {
    Set<float>(member["x"], config.x);
    Set<float>(member["y"], config.y);
}

void ToJSON_Vec4(rapidjson::Value& member, vec4& config) {
    Set<float>(member["x"], config.x);
    Set<float>(member["y"], config.y);
    Set<float>(member["z"], config.z);
    Set<float>(member["a"], config.a);
}

void ToJSON_ConfigCreateEnemyActorData(rapidjson::Value& member, ConfigCreateEnemyActorData& config) {
    Set<uint32>(member["enemy"], config.enemy);
    Set<uint32>(member["variant"], config.variant);
    ToJSON_Vec4(member["position"], config.position);
    Set<uint16>(member["rotation"], config.rotation);
    Set<bool>(member["useMainActorData"], config.useMainActorData);
    Set<uint16>(member["spawnMethod"], config.spawnMethod);
}

void ToJSON_OverlayData(rapidjson::Value& member, Config::OverlayData& config) {
    Set<bool>(member["enable"], config.enable);

    ToJSON_Vec2(member["pos"], config.pos);

    SetArray<float, 4>(member["color"], config.color);
}

void ToJSON_MainOverlayData(rapidjson::Value& member, Config::MainOverlayData& config) {
    ToJSON_OverlayData(member, config);

    Set<bool>(member["showFocus"], config.showFocus);
    Set<bool>(member["showFPS"], config.showFPS);
    Set<bool>(member["showSizes"], config.showSizes);
    Set<bool>(member["showFrameRateMultiplier"], config.showFrameRateMultiplier);
    Set<bool>(member["showEventData"], config.showEventData);
    Set<bool>(member["showPosition"], config.showPosition);
    Set<bool>(member["showRegionData"], config.showRegionData);
}

void ToJSON_BarsData(rapidjson::Value& member, Config::BarsData& config) {
    Set<bool>(member["enable"], config.enable);
    Set<bool>(member["run"], config.run);

    ToJSON_Vec2(member["size"], config.size);
    ToJSON_Vec2(member["pos"], config.pos);

    Set<uint32>(member["lastX"], config.lastX);
    Set<uint32>(member["lastY"], config.lastY);

    SetArray<float, 4>(member["hitColor"], config.hitColor);
    SetArray<float, 4>(member["magicColor"], config.magicColor);
}

void ToJSON_KeyData(rapidjson::Value& member, KeyData& config) {
    SetArray<byte8, 4>(member["keys"], config.keys);

    Set<new_size_t>(member["keyCount"], config.keyCount);
}

void ToJSON(Config& config_) {
    DebugLogFunction();

    {
        auto& member = crimsonConfigRoot["Actor"];
        auto& config = config_.Actor;

        Set<bool>(member["enable"], config.enable);
        Set<uint8>(member["playerCount"], config.playerCount);


        for_all(playerIndex, PLAYER_COUNT) {
            ToJSON_ProfileData(member["playerProfileData"][playerIndex], config.playerProfileData[playerIndex]);
        }
    }


    {
        auto& member = crimsonConfigRoot["Arcade"];
        auto& config = config_.Arcade;

        Set<bool>(member["enable"], config.enable);
        Set<uint32>(member["mission"], config.mission);
        Set<uint32>(member["mode"], config.mode);
        Set<uint32>(member["room"], config.room);
        Set<bool>(member["enableRoomSelection"], config.enableRoomSelection);
        Set<uint32>(member["position"], config.position);
        Set<bool>(member["enablePositionSelection"], config.enablePositionSelection);
        Set<uint8>(member["floor"], config.floor);
        Set<uint16>(member["level"], config.level);
        Set<float>(member["hitPoints"], config.hitPoints);
        Set<float>(member["magicPoints"], config.magicPoints);
        Set<uint8>(member["character"], config.character);
        Set<uint8>(member["costume"], config.costume);
        Set<uint32>(member["style"], config.style);

        SetArray<uint8, 4>(member["weapons"], config.weapons);
    }


    {
        auto& member = crimsonConfigRoot["BossRush"];
        auto& config = config_.BossRush;

        Set<bool>(member["enable"], config.enable);

        {
            auto& member2 = member["Mission5"];
            auto& config2 = config.Mission5;

            Set<bool>(member2["skipJester"], config2.skipJester);
        }

        {
            auto& member2 = member["Mission12"];
            auto& config2 = config.Mission12;

            Set<bool>(member2["skipJester"], config2.skipJester);
            Set<bool>(member2["skipGeryonPart1"], config2.skipGeryonPart1);
        }

        {
            auto& member2 = member["Mission17"];
            auto& config2 = config.Mission17;

            Set<bool>(member2["skipJester"], config2.skipJester);
        }

        {
            auto& member2 = member["Mission19"];
            auto& config2 = config.Mission19;

            Set<bool>(member2["skipArkhamPart1"], config2.skipArkhamPart1);
            Set<bool>(member2["skipArkhamPart2"], config2.skipArkhamPart2);
        }
    }

    auto& member = crimsonConfigRoot;
    auto& config = config_;

    Set<bool>(member["welcome"], config.welcome);
    Set<bool>(member["hideBeowulfDante"], config.hideBeowulfDante);
    Set<bool>(member["hideBeowulfVergil"], config.hideBeowulfVergil);
    Set<uint8>(member["dotShadow"], config.dotShadow);
    Set<bool>(member["noDevilForm"], config.noDevilForm);
    Set<bool>(member["resetPermissions"], config.resetPermissions);

    Set<bool>(member["forceIconFocus"], config.forceIconFocus);
    Set<bool>(member["skipIntro"], config.skipIntro);
    Set<bool>(member["skipCutscenes"], config.skipCutscenes);
    Set<bool>(member["enableFileMods"], config.enableFileMods);
    Set<uint8>(member["vSync"], config.vSync);
    Set<bool>(member["hideMouseCursor"], config.hideMouseCursor);
    Set<int32>(member["windowPosX"], config.windowPosX);
    Set<int32>(member["windowPosY"], config.windowPosY);
    Set<bool>(member["forceWindowFocus"], config.forceWindowFocus);
    Set<float>(member["globalScale"], config.globalScale);


    Set<uint8>(member["enemyCount"], config.enemyCount);

    for_all(index, 30) {
        ToJSON_ConfigCreateEnemyActorData(member["configCreateEnemyActorData"][index], config.configCreateEnemyActorData[index]);
    }

    Set<bool>(member["enemyAutoSpawn"], config.enemyAutoSpawn);


    ToJSON_MainOverlayData(member["debugOverlayData"], config.debugOverlayData);
    ToJSON_OverlayData(member["missionOverlayData"], config.missionOverlayData);
    ToJSON_OverlayData(member["bossLadyActionsOverlayData"], config.bossLadyActionsOverlayData);
    ToJSON_OverlayData(member["bossVergilActionsOverlayData"], config.bossVergilActionsOverlayData);


    Set<float>(member["kalinaAnnHookGrenadeHeight"], config.kalinaAnnHookGrenadeHeight);
    Set<float>(member["kalinaAnnHookGrenadeTime"], config.kalinaAnnHookGrenadeTime);
    Set<vec4>(member["kalinaAnnHookMultiplier"], config.kalinaAnnHookMultiplier);
    Set<bool>(member["enableBossLadyFixes"], config.enableBossLadyFixes);
    Set<bool>(member["enableBossVergilFixes"], config.enableBossVergilFixes);
    Set<bool>(member["enablePVPFixes"], config.enablePVPFixes);
    Set<bool>(member["soundIgnoreEnemyData"], config.soundIgnoreEnemyData);
    Set<uint8>(member["dergil"], config.dergil);
    Set<uint8>(member["costumeRespectsProgression"], config.costumeRespectsProgression);

    SetArray<uint8, 2>(member["beowulfVergilAirRisingSunCount"], config.beowulfVergilAirRisingSunCount);


    for_all(playerIndex, PLAYER_COUNT) {
        ToJSON_BarsData(member["barsData"][playerIndex], config.barsData[playerIndex]);
    }
    
    Set<bool>(member["forceSyncHitMagicPoints"], config.forceSyncHitMagicPoints);
    Set<bool>(member["updateLockOns"], config.updateLockOns);
    Set<bool>(member["showCredits"], config.showCredits);


    for_all(index, HOTKEY_COUNT) {
        ToJSON_KeyData(member["keyData"][index], config.keyData[index]);
    }


    Set<bool>(member["absoluteUnit"], config.absoluteUnit);
    Set<bool>(member["disablePlayerActorIdleTimer"], config.disablePlayerActorIdleTimer);
    Set<bool>(member["rebellionInfiniteShredder"], config.rebellionInfiniteShredder);
    Set<bool>(member["rebellionHoldDrive"], config.rebellionHoldDrive);
}

#pragma endregion

#pragma region ToConfig

void ToConfig_CharacterData(CharacterData& config, rapidjson::Value& member) {
    config.character           = Get<uint8>(member["character"]);
    config.costume             = Get<uint8>(member["costume"]);
    config.ignoreCostume       = Get<bool>(member["ignoreCostume"]);
    config.forceFiles          = Get<bool>(member["forceFiles"]);
    config.forceFilesCharacter = Get<uint8>(member["forceFilesCharacter"]);
    config.forceFilesCostume   = Get<uint8>(member["forceFilesCostume"]);


    GetArray2<uint8, STYLE_COUNT, 2>(config.styles, member["styles"]);
    GetArray<uint8, STYLE_COUNT>(config.styleIndices, member["styleIndices"]);
    GetArray<byte16, STYLE_COUNT>(config.styleButtons, member["styleButtons"]);

    config.styleButtonIndex = Get<uint8>(member["styleButtonIndex"]);


    config.meleeWeaponCount = Get<uint8>(member["meleeWeaponCount"]);

    GetArray<uint8, MELEE_WEAPON_COUNT>(config.meleeWeapons, member["meleeWeapons"]);

    config.meleeWeaponIndex       = Get<uint8>(member["meleeWeaponIndex"]);
    config.lastMeleeWeaponIndex   = Get<uint8>(member["lastMeleeWeaponIndex"]);
    config.meleeWeaponSwitchType  = Get<uint8>(member["meleeWeaponSwitchType"]);
    config.meleeWeaponSwitchStick = Get<uint8>(member["meleeWeaponSwitchStick"]);


    config.rangedWeaponCount = Get<uint8>(member["rangedWeaponCount"]);

    GetArray<uint8, RANGED_WEAPON_COUNT>(config.rangedWeapons, member["rangedWeapons"]);

    config.rangedWeaponIndex       = Get<uint8>(member["rangedWeaponIndex"]);
    config.lastRangedWeaponIndex   = Get<uint8>(member["lastRangedWeaponIndex"]);
    config.rangedWeaponSwitchType  = Get<uint8>(member["rangedWeaponSwitchType"]);
    config.rangedWeaponSwitchStick = Get<uint8>(member["rangedWeaponSwitchStick"]);
}

void ToConfig_LoadoutData(LoadoutData& config, rapidjson::Value& member) {
    config.meleeWeaponCount = Get<uint8>(member["meleeWeaponCount"]);

    GetArray<uint8, MELEE_WEAPON_COUNT>(config.meleeWeapons, member["meleeWeapons"]);

    config.rangedWeaponCount = Get<uint8>(member["rangedWeaponCount"]);

    GetArray<uint8, RANGED_WEAPON_COUNT>(config.rangedWeapons, member["rangedWeapons"]);
}

//Older saves can hold 5 Dante weapons on a Vergil slot, put it back to something the game takes.
static void SanitizeVergilWeapons(uint8& meleeWeaponCount, uint8* meleeWeapons) {
    const uint8 vergilDefaults[MELEE_WEAPON_COUNT_VERGIL] = {
        WEAPON::YAMATO_VERGIL,
        WEAPON::BEOWULF_VERGIL,
        WEAPON::YAMATO_FORCE_EDGE,
    };

    if (meleeWeaponCount < 1) {
        meleeWeaponCount = 1;
    }
    else if (meleeWeaponCount > MELEE_WEAPON_COUNT_VERGIL) {
        meleeWeaponCount = MELEE_WEAPON_COUNT_VERGIL;
    }

    for (uint8 slot = 0; slot < MELEE_WEAPON_COUNT_VERGIL; slot++) {
        if (meleeWeapons[slot] < WEAPON::YAMATO_VERGIL || meleeWeapons[slot] > WEAPON::YAMATO_FORCE_EDGE) {
            meleeWeapons[slot] = vergilDefaults[slot];
        }
    }

    for (uint8 slot = MELEE_WEAPON_COUNT_VERGIL; slot < MELEE_WEAPON_COUNT; slot++) {
        meleeWeapons[slot] = WEAPON::YAMATO_FORCE_EDGE;
    }
}

void ToConfig_PlayerData(PlayerData& config, rapidjson::Value& member) {
    config.collisionGroup       = Get<uint8>(member["collisionGroup"]);
    config.hotswapType          = Get<uint8>(member["hotswapType"]);
    config.characterCount       = Get<uint8>(member["characterCount"]);
    config.characterIndex       = Get<uint8>(member["characterIndex"]);
    config.lastCharacterIndex   = Get<uint8>(member["lastCharacterIndex"]);
    config.activeCharacterIndex = Get<uint8>(member["activeCharacterIndex"]);

    if (config.hotswapType > HOTSWAPTYPE::TAGTEAM) {
        config.hotswapType = HOTSWAPTYPE::OFF;
    }

    if (config.characterCount < 2) {
        config.characterCount = 2;
    }
    else if (config.characterCount > CHARACTER_COUNT) {
        config.characterCount = CHARACTER_COUNT;
    }


    for_all(characterIndex, CHARACTER_COUNT) {
        for_all(entityIndex, ENTITY_COUNT) {
            auto& characterData = config.characterData[characterIndex][entityIndex];

            ToConfig_CharacterData(characterData, member["characterData"][characterIndex][entityIndex]);

            if (characterData.character == CHARACTER::VERGIL) {
                SanitizeVergilWeapons(characterData.meleeWeaponCount, characterData.meleeWeapons);

                characterData.rangedWeaponCount = 0;
            }
        }
    }

    config.loadoutCount = Get<uint8>(member["loadoutCount"]);

    if (config.loadoutCount < 2) {
        config.loadoutCount = 2;
    }
    else if (config.loadoutCount > LOADOUT_COUNT) {
        config.loadoutCount = LOADOUT_COUNT;
    }

    for_all(loadoutIndex, LOADOUT_COUNT - 1) {
        ToConfig_LoadoutData(config.extraLoadouts[loadoutIndex], member["extraLoadouts"][loadoutIndex]);
    }

    if (config.characterData[0][ENTITY::MAIN].character == CHARACTER::VERGIL) {
        for_all(loadoutIndex, LOADOUT_COUNT - 1) {
            auto& loadout = config.extraLoadouts[loadoutIndex];

            SanitizeVergilWeapons(loadout.meleeWeaponCount, loadout.meleeWeapons);

            loadout.rangedWeaponCount = 0;
        }
    }


    config.removeBusyFlag = Get<bool>(member["removeBusyFlag"]);

    GetArray<byte16, 4>(config.removeBusyFlagButtons, member["removeBusyFlagButtons"]);
}

void ToConfig_ProfileData(PlayerProfileData& config, rapidjson::Value& member) {
    config.profileIndex = ClampProfileIndex(Get<uint8>(member["profileIndex"]));
    config.profileChosen = Get<bool>(member["profileChosen"]);
    for_all(profileIndex, PROFILE_COUNT) {
        ToConfig_PlayerData(config.playerData[profileIndex], member["playerData"][profileIndex]);
    }
};

void ToConfig_Vec2(vec2& config, rapidjson::Value& member) {
    config.x = Get<float>(member["x"]);
    config.y = Get<float>(member["y"]);
}

void ToConfig_Vec4(vec4& config, rapidjson::Value& member) {
    config.x = Get<float>(member["x"]);
    config.y = Get<float>(member["y"]);
    config.z = Get<float>(member["z"]);
    config.a = Get<float>(member["a"]);
}

void ToConfig_ConfigCreateEnemyActorData(ConfigCreateEnemyActorData& config, rapidjson::Value& member) {
    config.enemy   = Get<uint32>(member["enemy"]);
    config.variant = Get<uint32>(member["variant"]);

    ToConfig_Vec4(config.position, member["position"]);

    config.rotation         = Get<uint16>(member["rotation"]);
    config.useMainActorData = Get<bool>(member["useMainActorData"]);
    config.spawnMethod      = Get<uint16>(member["spawnMethod"]);
}


void ToConfig_OverlayData(Config::OverlayData& config, rapidjson::Value& member) {
    config.enable = Get<bool>(member["enable"]);

    ToConfig_Vec2(config.pos, member["pos"]);

    GetArray<float, 4>(config.color, member["color"]);
}

void ToConfig_MainOverlayData(Config::MainOverlayData& config, rapidjson::Value& member) {
    ToConfig_OverlayData(config, member);

    config.showFocus               = Get<bool>(member["showFocus"]);
    config.showFPS                 = Get<bool>(member["showFPS"]);
    config.showSizes               = Get<bool>(member["showSizes"]);
    config.showFrameRateMultiplier = Get<bool>(member["showFrameRateMultiplier"]);
    config.showEventData           = Get<bool>(member["showEventData"]);
    config.showPosition            = Get<bool>(member["showPosition"]);
    config.showRegionData          = Get<bool>(member["showRegionData"]);
}


void ToConfig_BarsData(Config::BarsData& config, rapidjson::Value& member) {
	defaultConfig.barsData[1].pos = { 938, 59 };
	defaultConfig.barsData[2].pos = { 1191, 59 };
	defaultConfig.barsData[3].pos = { 1191, 129 };

    config.enable = Get<bool>(member["enable"]);
    config.run    = Get<bool>(member["run"]);

    ToConfig_Vec2(config.size, member["size"]);
    ToConfig_Vec2(config.pos, member["pos"]);

    config.lastX = Get<uint32>(member["lastX"]);
    config.lastY = Get<uint32>(member["lastY"]);

    GetArray<float, 4>(config.hitColor, member["hitColor"]);
    GetArray<float, 4>(config.magicColor, member["magicColor"]);
}


void ToConfig_KeyData(KeyData& config, rapidjson::Value& member) {
    GetArray<byte8, 4>(config.keys, member["keys"]);

    config.keyCount = Get<new_size_t>(member["keyCount"]);
}


void ToConfig(Config& config_) {
    DebugLogFunction();

    {
        auto& config = config_.Actor;
        auto& member = crimsonConfigRoot["Actor"];

        config.enable      = Get<bool>(member["enable"]);
        config.playerCount = Get<uint8>(member["playerCount"]);

        for_all(playerIndex, PLAYER_COUNT) {
            ToConfig_ProfileData(config.playerProfileData[playerIndex], member["playerProfileData"][playerIndex]);
        }
    }


    {
        auto& config = config_.Arcade;
        auto& member = crimsonConfigRoot["Arcade"];

        config.enable         = Get<bool>(member["enable"]);
        config.mission        = Get<uint32>(member["mission"]);
        config.mode           = Get<uint32>(member["mode"]);
        config.room           = Get<uint32>(member["room"]);
        config.enableRoomSelection = Get<bool>(member["enableRoomSelection"]);
        config.position       = Get<uint32>(member["position"]);
        config.enablePositionSelection = Get<bool>(member["enablePositionSelection"]);
        config.floor          = Get<uint8>(member["floor"]);
        config.level          = Get<uint16>(member["level"]);
        config.hitPoints      = Get<float>(member["hitPoints"]);
        config.magicPoints    = Get<float>(member["magicPoints"]);
        config.character      = Get<uint8>(member["character"]);
        config.costume        = Get<uint8>(member["costume"]);
        config.style          = Get<uint32>(member["style"]);

        GetArray<uint8, 4>(config.weapons, member["weapons"]);
    }


    {
        auto& config = config_.BossRush;
        auto& member = crimsonConfigRoot["BossRush"];

        config.enable = Get<bool>(member["enable"]);

        {
            auto& config2 = config.Mission5;
            auto& member2 = member["Mission5"];

            config2.skipJester = Get<bool>(member2["skipJester"]);
        }

        {
            auto& config2 = config.Mission12;
            auto& member2 = member["Mission12"];

            config2.skipJester      = Get<bool>(member2["skipJester"]);
            config2.skipGeryonPart1 = Get<bool>(member2["skipGeryonPart1"]);
        }

        {
            auto& config2 = config.Mission17;
            auto& member2 = member["Mission17"];

            config2.skipJester = Get<bool>(member2["skipJester"]);
        }

        {
            auto& config2 = config.Mission19;
            auto& member2 = member["Mission19"];

            config2.skipArkhamPart1 = Get<bool>(member2["skipArkhamPart1"]);
            config2.skipArkhamPart2 = Get<bool>(member2["skipArkhamPart2"]);
        }
    }

    auto& config = config_;
    auto& member = crimsonConfigRoot;

    config.welcome                   = Get<bool>(member["welcome"]);
    config.hideBeowulfDante          = Get<bool>(member["hideBeowulfDante"]);
    config.hideBeowulfVergil         = Get<bool>(member["hideBeowulfVergil"]);
    config.dotShadow                 = Get<uint8>(member["dotShadow"]);
    config.noDevilForm               = Get<bool>(member["noDevilForm"]);
    config.resetPermissions          = Get<bool>(member["resetPermissions"]);

    config.forceIconFocus              = Get<bool>(member["forceIconFocus"]);
    config.skipIntro                   = Get<bool>(member["skipIntro"]);
    config.skipCutscenes               = Get<bool>(member["skipCutscenes"]);
    config.enableFileMods            = Get<bool>(member["enableFileMods"]);
    config.vSync                       = Get<uint8>(member["vSync"]);
    config.hideMouseCursor             = Get<bool>(member["hideMouseCursor"]);
    config.windowPosX                  = Get<int32>(member["windowPosX"]);
    config.windowPosY                  = Get<int32>(member["windowPosY"]);
    config.forceWindowFocus            = Get<bool>(member["forceWindowFocus"]);
    config.globalScale                 = Get<float>(member["globalScale"]);


    config.enemyCount = Get<uint8>(member["enemyCount"]);

    for_all(index, 30) {
        ToConfig_ConfigCreateEnemyActorData(config.configCreateEnemyActorData[index], member["configCreateEnemyActorData"][index]);
    }

    config.enemyAutoSpawn = Get<bool>(member["enemyAutoSpawn"]);

    ToConfig_MainOverlayData(config.debugOverlayData, member["debugOverlayData"]);
    ToConfig_OverlayData(config.missionOverlayData, member["missionOverlayData"]);
    ToConfig_OverlayData(config.bossLadyActionsOverlayData, member["bossLadyActionsOverlayData"]);
    ToConfig_OverlayData(config.bossVergilActionsOverlayData, member["bossVergilActionsOverlayData"]);

    config.kalinaAnnHookGrenadeHeight = Get<float>(member["kalinaAnnHookGrenadeHeight"]);
    config.kalinaAnnHookGrenadeTime   = Get<float>(member["kalinaAnnHookGrenadeTime"]);

    ToConfig_Vec4(config.kalinaAnnHookMultiplier, member["kalinaAnnHookMultiplier"]);

    config.enableBossLadyFixes                = Get<bool>(member["enableBossLadyFixes"]);
    config.enableBossVergilFixes              = Get<bool>(member["enableBossVergilFixes"]);
    config.enablePVPFixes                     = Get<bool>(member["enablePVPFixes"]);
    config.soundIgnoreEnemyData               = Get<bool>(member["soundIgnoreEnemyData"]);
    config.dergil                             = Get<uint8>(member["dergil"]);
    config.costumeRespectsProgression         = Get<uint8>(member["costumeRespectsProgression"]);

    GetArray<uint8, 2>(config.beowulfVergilAirRisingSunCount, member["beowulfVergilAirRisingSunCount"]);


    for_all(playerIndex, PLAYER_COUNT) {
        ToConfig_BarsData(config.barsData[playerIndex], member["barsData"][playerIndex]);
    }


    config.forceSyncHitMagicPoints = Get<bool>(member["forceSyncHitMagicPoints"]);
    config.updateLockOns           = Get<bool>(member["updateLockOns"]);
    config.showCredits             = Get<bool>(member["showCredits"]);


    for_all(index, HOTKEY_COUNT) {
        ToConfig_KeyData(config.keyData[index], member["keyData"][index]);
    }


    config.absoluteUnit = Get<bool>(member["absoluteUnit"]);

    config.disablePlayerActorIdleTimer = Get<bool>(member["disablePlayerActorIdleTimer"]);
    config.rebellionInfiniteShredder   = Get<bool>(member["rebellionInfiniteShredder"]);
    config.rebellionHoldDrive          = Get<bool>(member["rebellionHoldDrive"]);
}

#pragma endregion

}; // namespace JSON


#define NO_INIT
#include "Global/ConfigFunctions.h"

void InitConfig() {
    LogFunction();

    InitConfigFunction();


    old_for_all(uint8, playerIndex, PLAYER_COUNT) {
        old_for_all(uint8, profileIndex, PROFILE_COUNT) {
            ApplyDefaultPlayerData(defaultConfig.Actor.playerProfileData[playerIndex].playerData[profileIndex], profileIndex);
            ApplyDefaultPlayerData(queuedConfig.Actor.playerProfileData[playerIndex].playerData[profileIndex], profileIndex);
            ApplyDefaultPlayerData(activeConfig.Actor.playerProfileData[playerIndex].playerData[profileIndex], profileIndex);
        }
    }


    DebugLog("kalinaAnnHookGrenadeHeight %llX", offsetof(Config, kalinaAnnHookGrenadeHeight));
    DebugLog("kalinaAnnHookGrenadeTime   %llX", offsetof(Config, kalinaAnnHookGrenadeTime));
    DebugLog("kalinaAnnHookMultiplier    %llX", offsetof(Config, kalinaAnnHookMultiplier));
    DebugLog("barsData                   %llX", offsetof(Config, barsData));
}

// Declare template functions
// template <typename Tuple, typename Func, std::size_t... I>
// void for_each_impl(Tuple&& tuple, Func&& func, std::index_sequence<I...>) {
// 	(func(std::get<I>(tuple)), ...);
// }
// 
// template <typename Tuple, typename Func>
// void for_each_tuple(Tuple&& tuple, Func&& func) {
// 	constexpr auto size = std::tuple_size<std::decay_t<Tuple>>::value;
// 	for_each_impl(std::forward<Tuple>(tuple), std::forward<Func>(func), std::make_index_sequence<size>{});
// }
// 
// template <typename T>
// inline void CreateMembersCrimson(rapidjson::Value& root, T& config) {
// 	auto metadata = T::Metadata();
// 	for_each_tuple(metadata, [&](const auto& field) {
// 		using FieldType = typename std::decay_t<decltype(config.*(field.second))>;
// 		auto& memberName = field.first;       // Access the first element of the pair
// 		auto& memberValue = field.second;     // Access the second element of the pair
// 		Create<FieldType>(root, memberName, config.*memberValue);
// 		});
// }
// 
// template <typename T>
// inline void ToJSONCrimson(rapidjson::Value& root, T& config) {
// 	auto metadata = T::Metadata();
// 	for_each_tuple(metadata, [&](const auto& field) {
// 		using FieldType = typename std::decay_t<decltype(config.*(field.second))>;
// 		auto& memberName = field.first;       // Access the first element of the pair
// 		auto& memberValue = field.second;     // Access the second element of the pair
// 		Set<FieldType>(root[memberName], config.*memberValue);
// 		});
// }
// 
// template <typename T>
// inline void ToConfigCrimson(rapidjson::Value& root, T& config) {
// 	auto metadata = T::Metadata();
// 	for_each_tuple(metadata, [&](const auto& field) {
// 		using FieldType = typename std::decay_t<decltype(config.*(field.second))>;
// 		auto& memberName = field.first;       // Access the first element of the pair
// 		auto& memberValue = field.second;     // Access the second element of the pair
// 		config.*memberValue = Get<FieldType>(root[memberName]);
// 		});
// }


//void CreatePlayerData(rapidjson::Value& member, ProfileData(&profileData)[PLAYER_COUNT])


/// <summary>
/// Sets the values of the JSON based on the contents of each PlayerProfileData element.
/// </summary>
/// <param name="member">JSON corresponding to a specific profile data array, most likely subset of ExpData json.</param>
/// <param name="profileData">Array of profileData structs for each player in the save file.</param>
void ToJSON_ProfileData(rapidjson::Value& member, PlayerProfileData(&profileDataArray)[SAVE_COUNT+1][PLAYER_COUNT]) {
    for_all(saveIndex, SAVE_COUNT+1) {
        for_all(playerIndex, PLAYER_COUNT) {
            auto& profileData_json = member[saveIndex][playerIndex];
            auto& profileData2 = profileDataArray[saveIndex][playerIndex];
            JSON::Set<uint8>(profileData_json["profileIndex"], profileData2.profileIndex);
            JSON::Set<bool>(profileData_json["profileChosen"], profileData2.profileChosen);
            for_all(profileIndex, PROFILE_COUNT) {
                auto& playerData_json = profileData_json["playerData"][profileIndex];
                auto& playerData = profileData2.playerData[profileIndex];
                JSON::ToJSON_PlayerData(playerData_json, playerData);
            }
        }
    }
}
/// <summary>
/// Sets the values of each PlayerProfileData element based on the contents of the JSON.
/// </summary>
/// <param name="profileData">Array of profileData structs for each player in the save file.</param>
/// <param name="member">JSON corresponding to a specific profile data array, most likely subset of ExpData json.</param>
void ToExp_ProfileData(PlayerProfileData(&profileDataArray)[SAVE_COUNT+1][PLAYER_COUNT], rapidjson::Value& member) {
    for_all(saveIndex, SAVE_COUNT+1) {
        for_all(playerIndex, PLAYER_COUNT) {
            auto& profileData_json = member[saveIndex][playerIndex];
            auto& profileData = profileDataArray[saveIndex][playerIndex];
            profileData.profileIndex = ClampProfileIndex(JSON::Get<uint8>(profileData_json["profileIndex"]));
            profileData.profileChosen = JSON::Get<bool>(profileData_json["profileChosen"]);
            for_all(profileIndex, PROFILE_COUNT) {
                auto& playerData_json = profileData_json["playerData"][profileIndex];
                auto& playerData = profileData.playerData[profileIndex];
                JSON::ToConfig_PlayerData(playerData, playerData_json);
            }
        }
    }
};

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
