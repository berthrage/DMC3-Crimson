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
