// Note: "Actor System" refers to the Crimson Character System (CCS) in the UI
#include <thread>
#include <chrono>
#include <cstring>
#include <math.h>
#include <ctime>
#include <iostream>
#include <cstdio>
#include "../ThirdParty/glm/glm.hpp"
#include "Actor.hpp"
#include "../ThirdParty/ImGui/imgui.h"
#include "Core/Core.hpp"
#include "CrimsonFX.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonShootingStar.hpp"
#include "CrimsonAerialTweaks.hpp"
#include "CrimsonYamato.hpp"
#include "Internal.hpp"
#include "Memory.hpp"
#include "Model.hpp"
#include "Utility/Detour.hpp"
#include "DebugDrawDX11.hpp"
#define DEBUG_DRAW_EXPLICIT_CONTEXT
#include "debug_draw.hpp"
#include "CrimsonUtil.hpp"
#include "DMC3Input.hpp"
#include "CrimsonInput.hpp"
#include "Global.hpp"
#include "ActorBase.hpp"
#include "ActorRelocations.hpp"
#include "CrimsonProgression.hpp"
#include "HUD.hpp"
#include "Sound.hpp"
#include "SoundRelocations.hpp"
#include "Speed.hpp"
#undef VOID

#include "Core/Macros.h"

#include "Core/DebugSwitch.hpp"
#include "CrimsonSDL.hpp"
#include "CrimsonPatches.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonEfk.hpp"
#include "CrimsonEfkPreload.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonHighFPSFixes.hpp"
#include "CrimsonCostume.hpp"
#include "CrimsonAnimation.hpp"
#include "CrimsonDarkslayer.hpp"
#include "CrimsonMouse.hpp"
// @Remove
#define g_enableLockOnFixes true

// @Remove
#define Break(name) MessageBoxA(0, name, 0, 0)

bool actorLastEnable   = false;
bool updateConfig = false;

#pragma region Enemy

float lerp(float x, float y, float t) {
    return x * (1.f - t) + y * t;
}

byte8* CreateEnemyActor(const CreateEnemyActorData& createEnemyActorData, byte64 flags) {
    if constexpr (debug) {
        LogFunction();
    }

    byte8* actorBaseAddr = 0;

    auto pool_72 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
    if (!pool_72 || !pool_72[8]) {
        return 0;
    }
    auto& enemyVectorData = *reinterpret_cast<EnemyVectorData*>(pool_72[8]);


    auto count            = enemyVectorData.count;
    auto lastMetadataAddr = enemyVectorData.lastMetadataAddr;
    auto nextMetadataAddr = enemyVectorData.nextMetadataAddr;

    EnemyVectorDataMetadata nextMetadata = {};

    [&]() {
        if (!nextMetadataAddr) {
            return;
        }

        CopyMemory(&nextMetadata, nextMetadataAddr, sizeof(nextMetadata));
    }();

    auto addr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E10);
    if (!addr) {
        return 0;
    }
    auto& fileDataMetadataAddr = *reinterpret_cast<FileDataMetadata**>(addr + 0xA80 + 0x628);

    auto lastFileDataMetadataAddr = fileDataMetadataAddr;

    auto addr2 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E10);
    if (!addr2) {
        return 0;
    }
    addr2 = *reinterpret_cast<byte8**>(addr2 + 0x28);
    if (!addr2) {
        return 0;
    }
    addr2 += 0xCB0;

    fileDataMetadataAddr = enemyFileDataMetadata;

    actorBaseAddr = func_1A4680(addr2, createEnemyActorData);

    fileDataMetadataAddr = lastFileDataMetadataAddr;

    if (flags & CreateEnemyActorFlags_Reset) {
        enemyVectorData.count            = count;
        enemyVectorData.lastMetadataAddr = lastMetadataAddr;
        enemyVectorData.nextMetadataAddr = nextMetadataAddr;

        [&]() {
            if (!nextMetadataAddr) {
                return;
            }

            CopyMemory(nextMetadataAddr, &nextMetadata, sizeof(nextMetadata));
        }();
    }

    return actorBaseAddr;
}

byte8* CreateEnemyActor(const ConfigCreateEnemyActorData& configCreateEnemyActorData, byte64 flags) {
    DebugLogFunction();

    CreateEnemyActorData createEnemyActorData = {};

    createEnemyActorData.enemy       = configCreateEnemyActorData.enemy;
    createEnemyActorData.position    = configCreateEnemyActorData.position;
    createEnemyActorData.rotation    = configCreateEnemyActorData.rotation;
    createEnemyActorData.spawnMethod = configCreateEnemyActorData.spawnMethod;
    createEnemyActorData.variant     = configCreateEnemyActorData.variant;


    [&]() {
        if (!configCreateEnemyActorData.useMainActorData) {
            return;
        }

        auto pool_166 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
        if (!pool_166 || !pool_166[3]) {
            return;
        }
        auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_166[3]);

        createEnemyActorData.position = mainActorData.position;
        createEnemyActorData.rotation = mainActorData.rotation;
    }();

    return CreateEnemyActor(createEnemyActorData, flags);
}

#pragma endregion

#pragma region Main

typedef void(__fastcall* ResetLockOn_t)(PlayerActorData& actorData);

ResetLockOn_t ResetLockOn = 0;

typedef bool(__fastcall* UpdateLockOn_t)(byte8* actorBaseAddr, byte8* dest);

UpdateLockOn_t UpdateLockOn = 0;

typedef WeaponData*(__fastcall* RegisterWeapon_t)(byte8* actorData, uint32 weapon);

RegisterWeapon_t RegisterWeapon[WEAPON::MAX] = {};

// @Todo: Prefer uint64.
void SetMainActor(uint32 index) {
    auto actorBaseAddr = g_playerActorBaseAddrs[index];
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

    SetMainActor(actorData);
}

template <typename T1, typename T2> void CopyState(T1& activeActorData, T2& actorData, byte32 flags = 0) {
    actorData.position                 = activeActorData.position;
    actorData.verticalPull             = activeActorData.verticalPull;
    actorData.verticalPullMultiplier   = activeActorData.verticalPullMultiplier;
    actorData.rotation                 = activeActorData.rotation;
    actorData.inertiaRotation = activeActorData.inertiaRotation;
    actorData.inertiaRotation2 = activeActorData.inertiaRotation2;
    actorData.horizontalPull           = activeActorData.horizontalPull;
    actorData.horizontalPullMultiplier = activeActorData.horizontalPullMultiplier;

    if (flags & CopyStateFlags_EventData) {
        CopyMemory(actorData.eventData, activeActorData.eventData, sizeof(actorData.eventData));

        CopyMemory(actorData.recoverState, activeActorData.recoverState, sizeof(actorData.recoverState));
    }

    if (flags & CopyStateFlags_Mode) {
        actorData.mode = activeActorData.mode;
    }

    actorData.dead = activeActorData.dead;

    actorData.hitPoints      = activeActorData.hitPoints;
    actorData.maxHitPoints   = activeActorData.maxHitPoints;
    actorData.magicPoints    = activeActorData.magicPoints;
    actorData.maxMagicPoints = activeActorData.maxMagicPoints;

    actorData.styleData.rank     = activeActorData.styleData.rank;
    actorData.styleData.meter    = activeActorData.styleData.meter;
    actorData.styleData.quotient = activeActorData.styleData.quotient;
    actorData.styleData.dividend = activeActorData.styleData.dividend;
    actorData.styleData.divisor  = activeActorData.styleData.divisor;

    CopyMemory(actorData.nextActionRequestPolicy, activeActorData.nextActionRequestPolicy, sizeof(actorData.nextActionRequestPolicy));

    actorData.idleTimer = 600.0f;

    actorData.permissions = activeActorData.permissions;
    actorData.state       = activeActorData.state;
    actorData.lastState   = activeActorData.lastState;

    actorData.newAirHikeCount    = activeActorData.newAirHikeCount;
    actorData.newKickJumpCount   = activeActorData.newKickJumpCount;
    actorData.newWallHikeCount   = activeActorData.newWallHikeCount;
    actorData.newDashCount       = activeActorData.newDashCount;
    actorData.newSkyStarCount    = activeActorData.newSkyStarCount;
    actorData.newAirTrickCount   = activeActorData.newAirTrickCount;
    actorData.newTrickUpCount    = activeActorData.newTrickUpCount;
    actorData.newTrickDownCount  = activeActorData.newTrickDownCount;
    actorData.newAirStingerCount = activeActorData.newAirStingerCount;

    // @Update
    // [&]()
    // {
    // 	IntroducePlayerActorData(actorBaseAddr, g_playerActorBaseAddrs[2], actorData, return);

    // 	actorData.speedMode = actorData.speedMode;
    // 	actorData.quicksilver = actorData.quicksilver;
    // }();
}

// void CopyState
// (
// 	T1 & activeActorData,
// 	T2 & idleActorData,
// 	byte32 flags = 0
// )

void CopyState(CharacterData& activeCharacterData, NewActorData& activeNewActorData, CharacterData& characterData,
    NewActorData& newActorData, byte32 flags = 0) {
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

    CopyState(activeActorData, actorData);

    if (flags & CopyStateFlags_FixPermissions) {
        actorData.permissions = 0x1C1B;
    }

    actorData.state = (actorData.state & STATE::IN_AIR) ? STATE::IN_AIR : STATE::ON_FLOOR;

    // High Time Launch Fix
    if ((actorData.permissions == 0x400) && (actorData.state & STATE::IN_AIR) && (actorData.lastState & STATE::ON_FLOOR)) {
        actorData.permissions |= PERMISSION::UPDATE;
    }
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
            } else {
                action = REBELLION_COMBO_1_PART_1;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = REBELLION_STINGER_LEVEL_2;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        action = REBELLION_HIGH_TIME;
                    }
                }
            }

            break;
        }
        case WEAPON::CERBERUS: {
            if (inAir) {
                action = CERBERUS_SWING;
            } else {
                action = CERBERUS_COMBO_1_PART_1;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = CERBERUS_REVOLVER_LEVEL_2;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        action = CERBERUS_WINDMILL;
                    }
                }
            }

            break;
        }
        case WEAPON::AGNI_RUDRA: {
            if (inAir) {
                action = AGNI_RUDRA_AERIAL_CROSS;
            } else {
                action = AGNI_RUDRA_COMBO_1_PART_1;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = AGNI_RUDRA_JET_STREAM_LEVEL_3;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        action = AGNI_RUDRA_WHIRLWIND;
                    }
                }
            }

            break;
        }
        case WEAPON::NEVAN: {
            if (inAir) {
                action = NEVAN_AIR_PLAY;
            } else {
                action = NEVAN_TUNE_UP;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = NEVAN_REVERB_SHOCK_LEVEL_2;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        action = NEVAN_BAT_RIFT_LEVEL_1;
                    }
                }
            }

            break;
        }
        case WEAPON::BEOWULF_DANTE: {
            if (inAir) {
                action = BEOWULF_KILLER_BEE;
            } else {
                action = BEOWULF_COMBO_1_PART_1;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = BEOWULF_STRAIGHT_LEVEL_2;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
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
            } else {
                action = YAMATO_COMBO_PART_1;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = YAMATO_RAPID_SLASH_LEVEL_2;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        action = YAMATO_UPPER_SLASH_PART_1;
                    }
                }
            }

            break;
        }
        case WEAPON::BEOWULF_VERGIL: {
            if (inAir) {
                action = BEOWULF_STARFALL_LEVEL_2;
            } else {
                action = BEOWULF_COMBO_PART_1;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = BEOWULF_LUNAR_PHASE_LEVEL_2;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        action = BEOWULF_RISING_SUN;
                    }
                }
            }

            break;
        }
        case WEAPON::YAMATO_FORCE_EDGE: {
            if (inAir) {
                action = YAMATO_FORCE_EDGE_HELM_BREAKER_LEVEL_2;
            } else {
                action = YAMATO_FORCE_EDGE_COMBO_PART_1;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = YAMATO_FORCE_EDGE_STINGER_LEVEL_2;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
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
            } else {
                action = REBELLION_PROP;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = REBELLION_SWORD_PIERCE;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        action = REBELLION_DANCE_MACABRE_PART_1;
                    }
                }
            }

            break;
        }
        case WEAPON::CERBERUS: {
            if (inAir) {
                action = CERBERUS_FLICKER;
            } else {
                action = CERBERUS_AIR_FLICKER;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = CERBERUS_CRYSTAL;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        action = CERBERUS_ICE_AGE;
                    }
                }
            }

            break;
        }
        case WEAPON::AGNI_RUDRA: {
            if (inAir) {
                action = AGNI_RUDRA_SKY_DANCE_PART_1;
            } else {
                action = AGNI_RUDRA_CROSSED_SWORDS;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = AGNI_RUDRA_CRAWLER;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        action = AGNI_RUDRA_TWISTER;
                    }
                }
            }

            break;
        }
        case WEAPON::NEVAN: {
            if (inAir) {
                action = NEVAN_AIR_SLASH_PART_1;
            } else {
                action = NEVAN_SLASH;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = NEVAN_FEEDBACK;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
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
            } else {
                action = BEOWULF_ZODIAC;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = BEOWULF_VOLCANO;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        action = BEOWULF_REAL_IMPACT;
                    }
                }
            }

            break;
        }
        }
    } else if (actorData.style == STYLE::GUNSLINGER) {
        // @Todo: Use GetRangedWeapon.
        auto weapon = actorData.newWeapons[actorData.rangedWeaponIndex];

        switch (weapon) {
        case WEAPON::EBONY_IVORY: {
            if (inAir) {
                action = EBONY_IVORY_RAIN_STORM;
            } else {
                action = EBONY_IVORY_TWOSOME_TIME;
            }

            break;
        }
        case WEAPON::SHOTGUN: {
            if (inAir) {
                action = SHOTGUN_AIR_FIREWORKS;
            } else {
                action = SHOTGUN_FIREWORKS;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        action = SHOTGUN_GUN_STINGER;
                    }
                }
            }

            break;
        }
        case WEAPON::ARTEMIS: {
            if (inAir) {
                action = ARTEMIS_AIR_MULTI_LOCK_SHOT;
            } else {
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
            } else {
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
            } else {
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
    } else if (actorData.style == STYLE::TRICKSTER) {
        if (inAir) {

            action = TRICKSTER_SKY_STAR;

            if (lockOn) {

                if (tiltDirection == TILT_DIRECTION::UP) {
                    action = TRICKSTER_AIR_TRICK;
                }
            }
        } else {
            if (lockOn) {
                if (tiltDirection == TILT_DIRECTION::UP) {
                    action = TRICKSTER_AIR_TRICK;
                }
            }
        }

    } else if (actorData.style == STYLE::ROYALGUARD) {
        if (inAir) {

            if ((!(lockOn && tiltDirection == TILT_DIRECTION::UP))) {
                action = ROYAL_AIR_BLOCK;
            }

        } else {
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

template <typename T> void EndMotion(T& actorData) {
    actorData.eventData[0].event = 2;
}

template <typename T> void ToggleInput(T& actorData, bool enable) {
    actorData.newButtonMask       = (enable) ? 0xFFFF : 0;
    actorData.newEnableRightStick = enable;
    actorData.newEnableLeftStick  = enable;
}

void ToggleActor(uint32 index, bool enable) {
    auto actorBaseAddr = g_playerActorBaseAddrs[index];
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

    ToggleActor(actorData, enable);
}

void ToggleActor(CharacterData& characterData, NewActorData& newActorData, bool enable) {
    if (characterData.character == CHARACTER::BOSS_LADY) {
        auto& actorData = *reinterpret_cast<EnemyActorDataLady*>(newActorData.baseAddr);

        newActorData.visibility = (enable) ? Visibility_Default : Visibility_Hide;

        newActorData.enableCollision = enable;
    } else if (characterData.character == CHARACTER::BOSS_VERGIL) {
        auto& actorData = *reinterpret_cast<EnemyActorDataVergil*>(newActorData.baseAddr);

        newActorData.visibility = (enable) ? Visibility_Default : Visibility_Hide;

        newActorData.enableCollision = enable;
    } else {
        auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

        ToggleActor(actorData, enable);

        newActorData.visibility      = (enable) ? Visibility_Default : Visibility_Hide;
        newActorData.enableCollision = enable;
    }
};

template <typename T> void CommissionActor(T& actorData) {
    LogFunction(actorData.operator byte8*());

    auto& playerData = GetPlayerData(actorData);

    if ((actorData.newCharacterIndex == playerData.activeCharacterIndex) && (actorData.newEntityIndex == ENTITY::MAIN)) {
        ToggleActor(actorData, true);

        if (actorData.newPlayerIndex == 0) {
            SetMainActor(actorData);
        }
    } else {
        ToggleActor(actorData, false);
    }

    [&]() {
        if (!g_playerActorBaseAddrs[0]) {
            return;
        }
        auto& mainActorData = *reinterpret_cast<PlayerActorData*>(g_playerActorBaseAddrs[0]);

        CopyState(mainActorData, actorData, CopyStateFlags_EventData | CopyStateFlags_Mode);
    }();

//      if (actorData.mode == ACTOR_MODE::MISSION_19) {
//      	actorData.mode = ACTOR_MODE::DEFAULT;
// 	 }
}

struct CharacterModelData {
    uint8 character;
    uint8 costume;
    uint16 costumeFileId;
    bool coat;

    template <typename T> void Update(T& actorData);
};

template <typename T> void CharacterModelData::Update(T& actorData) {
    character = (actorData.newForceFiles) ? actorData.newForceFilesCharacter : static_cast<uint8>(actorData.character);
    if (character >= CHARACTER::MAX) {
        character = 0;
    }
    // costume = actorData.costume;

    costume = (actorData.newForceFiles) ? actorData.newForceFilesCostume : actorData.costume;

    costumeFileId = 0;
    coat          = false;

    switch (character) {
    case CHARACTER::DANTE: {
        if (costume >= COSTUME::MAX_DANTE) {
            costume = 0;
        }


        costumeFileId = costumeFileIdsDante[costume];

        switch (costume) {
        case COSTUME::DANTE_DEFAULT:
        case COSTUME::DANTE_DEFAULT_TORN:
        case COSTUME::DANTE_DMC1:
        case COSTUME::DANTE_SPARDA:
        case COSTUME::DANTE_DEFAULT_TORN_INFINITE_MAGIC_POINTS:
        case COSTUME::DANTE_SPARDA_INFINITE_MAGIC_POINTS: {
            coat = true;

            break;
        }
        }

        break;
    }
    case CHARACTER::BOB: {
        if (costume >= COSTUME::MAX_BOB) {
            costume = 0;
        }
        costumeFileId = costumeFileIdsBob[costume];
        coat          = false;
        break;
    }
    case CHARACTER::LADY: {
        if (costume >= COSTUME::MAX_LADY) {
            costume = 0;
        }
        costumeFileId = costumeFileIdsLady[costume];
        coat          = false;
        break;
    }
    case CHARACTER::VERGIL: {
        if (costume >= COSTUME::MAX_VERGIL) {
            costume = 0;
        }
        costumeFileId = costumeFileIdsVergil[costume];

        switch (costume) {
        case COSTUME::VERGIL_DEFAULT:
        case COSTUME::VERGIL_DEFAULT_INFINITE_MAGIC_POINTS:
        case COSTUME::VERGIL_NERO_ANGELO:
        case COSTUME::VERGIL_NERO_ANGELO_INFINITE_MAGIC_POINTS: {
            coat = true;

            break;
        }
        }

        break;
    }
    }
}

// @Todo: Move.
void ToggleFixWeaponShadows(bool enable) {
    LogFunction(enable);

    // Rebellion
    WriteAddress((appBaseAddr + 0x2313A6), (enable) ? (appBaseAddr + 0x2313A8) : (appBaseAddr + 0x231419), 2);
    /*
    dmc3.exe+2313A6 - 75 71    - jne dmc3.exe+231419
    dmc3.exe+2313A8 - 49 8B 10 - mov rdx,[r8]
    */

    // Cerberus
    WriteAddress((appBaseAddr + 0x22F23C), (enable) ? (appBaseAddr + 0x22F23E) : (appBaseAddr + 0x22F2A3), 2);
    /*
    dmc3.exe+22F23C - 75 65    - jne dmc3.exe+22F2A3
    dmc3.exe+22F23E - 48 8B 11 - mov rdx,[rcx]
    */

    // Agni & Rudra
    WriteAddress((appBaseAddr + 0x227B6F), (enable) ? (appBaseAddr + 0x227B71) : (appBaseAddr + 0x227BDB), 2);
    /*
    dmc3.exe+227B6F - 75 6A    - jne dmc3.exe+227BDB
    dmc3.exe+227B71 - 48 8B 11 - mov rdx,[rcx]
    */

    // Nevan
    WriteAddress((appBaseAddr + 0x22A4EC), (enable) ? (appBaseAddr + 0x22A4EE) : (appBaseAddr + 0x22A560), 2);
    /*
    dmc3.exe+22A4EC - 75 72    - jne dmc3.exe+22A560
    dmc3.exe+22A4EE - 49 8B 10 - mov rdx,[r8]
    */

    // Ebony & Ivory
    WriteAddress((appBaseAddr + 0x22B2FD), (enable) ? (appBaseAddr + 0x22B303) : (appBaseAddr + 0x22B40D), 6);
    /*
    dmc3.exe+22B2FD - 0F85 0A010000 - jne dmc3.exe+22B40D
    dmc3.exe+22B303 - 48 8B 01      - mov rax,[rcx]
    */

    // Shotgun
    WriteAddress((appBaseAddr + 0x23096E), (enable) ? (appBaseAddr + 0x230974) : (appBaseAddr + 0x230A0D), 6);
    /*
    dmc3.exe+23096E - 0F85 99000000 - jne dmc3.exe+230A0D
    dmc3.exe+230974 - 48 8B 01      - mov rax,[rcx]
    */

    // Artemis
    WriteAddress((appBaseAddr + 0x22C770), (enable) ? (appBaseAddr + 0x22C776) : (appBaseAddr + 0x22C811), 6);
    /*
    dmc3.exe+22C770 - 0F85 9B000000 - jne dmc3.exe+22C811
    dmc3.exe+22C776 - 49 8B 00      - mov rax,[r8]
    */

    // Spiral
    WriteAddress((appBaseAddr + 0x23026C), (enable) ? (appBaseAddr + 0x230272) : (appBaseAddr + 0x23030B), 6);
    /*
    dmc3.exe+23026C - 0F85 99000000 - jne dmc3.exe+23030B
    dmc3.exe+230272 - 48 8B 01      - mov rax,[rcx]
    */

    // Kalina Ann
    WriteAddress((appBaseAddr + 0x22BD2E), (enable) ? (appBaseAddr + 0x22BD30) : (appBaseAddr + 0x22BDA1), 2);
    /*
    dmc3.exe+22BD2E - 75 71    - jne dmc3.exe+22BDA1
    dmc3.exe+22BD30 - 48 8B 11 - mov rdx,[rcx]
    */

    // Yamato
    WriteAddress((appBaseAddr + 0x22E53B), (enable) ? (appBaseAddr + 0x22E541) : (appBaseAddr + 0x22E5EE), 6);
    /*
    dmc3.exe+22E53B - 0F85 AD000000 - jne dmc3.exe+22E5EE
    dmc3.exe+22E541 - 0FB7 45 78    - movzx eax,word ptr [rbp+78]
    */

    // Yamato & Force Edge
    WriteAddress((appBaseAddr + 0x229B92), (enable) ? (appBaseAddr + 0x229B94) : (appBaseAddr + 0x229C05), 2);
    /*
    dmc3.exe+229B92 - 75 71    - jne dmc3.exe+229C05
    dmc3.exe+229B94 - 49 8B 10 - mov rdx,[r8]
    */
}

bool IsDanteMeleeWeapon(uint8 weapon) {
    if ((weapon >= WEAPON::REBELLION) && (weapon <= WEAPON::BEOWULF_DANTE)) {
        return true;
    }

    return false;
}

bool IsVergilMeleeWeapon(uint8 weapon) {
    if ((weapon >= WEAPON::YAMATO_VERGIL) && (weapon <= WEAPON::YAMATO_FORCE_EDGE)) {
        return true;
    }

    return false;
}

bool IsDanteRangedWeapon(uint8 weapon) {
    if ((weapon >= WEAPON::EBONY_IVORY) && (weapon <= WEAPON::KALINA_ANN)) {
        return true;
    }

    return false;
}

bool IsDanteWeapon(uint8 weapon) {
    if (IsDanteMeleeWeapon(weapon)) {
        return true;
    } else if (IsDanteRangedWeapon(weapon)) {
        return true;
    }

    return false;
}

bool IsVergilWeapon(uint8 weapon) {
    if (IsVergilMeleeWeapon(weapon)) {
        return true;
    }

    return false;
}

template <typename T> bool IsWeaponActive(T& actorData, uint8 weapon) {
    auto& motionData = actorData.motionData[UPPER_BODY];

    if (motionData.index == 0) {
        return false;
    }

switch (actorData.character) {
case CHARACTER::DANTE:
{

    if (!IsDanteWeapon(weapon)) {
        return false;
    }

    if (motionData.group == (MOTION_GROUP_DANTE::REBELLION + weapon)) {
        return true;
    } else if (motionData.group == (MOTION_GROUP_DANTE::SWORDMASTER_REBELLION + weapon)) {
        return true;
    }

    break;
}
case CHARACTER::VERGIL:
{
    if (!IsVergilWeapon(weapon)) {
        return false;
    }

    if (motionData.group == (MOTION_GROUP_VERGIL::YAMATO + (weapon - WEAPON::YAMATO_VERGIL))) {
        return true;
    }

    break;
}
}

return false;
}

#pragma region IsWeaponReady

bool IsMeleeWeaponReady(PlayerActorData& actorData, uint8 weapon) {
    auto playerIndex = actorData.newPlayerIndex;
    auto entityIndex = actorData.newEntityIndex;
    auto& inRisingStar = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].inRisingStar :
        crimsonPlayer[playerIndex].inRisingStarClone;
    static bool inRepurposedRisingSun[PLAYER_COUNT][ENTITY_COUNT] = { false };

    if (weapon >= WEAPON::MAX) {
        return true;
    }

    switch (actorData.character) {
    case CHARACTER::DANTE:
    {
        if (actorData.devil) {
            if (actorData.sparda) {
                if (weapon == WEAPON::BEOWULF_DANTE) {
                    return false;
                }
            } else {
                if (actorData.activeDevil == weaponDevilIds[weapon]) {
                    return true;
                }
            }
        } else {
            if ((weapon == WEAPON::BEOWULF_DANTE) && activeConfig.hideBeowulfDante) {
                return false;
            }
            if ((weapon == WEAPON::BEOWULF_DANTE) && activeConfig.Actor.playerCount == 1 && arkhamFightData.fightActive && arkhamFightData.dantePartner) {
                return false;
            }
        }

        if (CrimsonGameplay::IsEcstasyWeaponModelActive(actorData)) {
            return (actorData.meleeWeaponIndex == weapon);
        }

        if (CrimsonDarkslayer::IsYamatoShown(actorData)) {
            return (actorData.meleeWeaponIndex == weapon);
        }

        if (IsWeaponActive(actorData, weapon)) {
            return true;
        }

        old_for_all(uint8, index, MELEE_WEAPON_COUNT_DANTE) {
            uint8 weapon2 = (WEAPON::REBELLION + index);

            if (weapon2 == weapon) {
                continue;
            }

            if (IsWeaponActive(actorData, weapon2)) {
                return false;
            }
        }

        if (actorData.devil && actorData.sparda) {
            if (actorData.meleeWeaponIndex == weapon) {
                return true; // Fixes some attacks not registering when using DT and Sparda.
            }

            return false;
        }

        if (actorData.meleeWeaponIndex == weapon) {
            return true;
        }

        break;
    }
    case CHARACTER::VERGIL:
    {
        if (actorData.devil) {
            if (actorData.neroAngelo) {
                return false;
            } else {
                if (actorData.activeDevil == weaponDevilIds[weapon]) {
                    return true;
                }
            }
        } else {
            if (CrimsonShootingStar::IsWeaponModelActive(actorData)) {
                if (weapon < WEAPON::YAMATO_VERGIL) {
                    return false;
                }
                return actorData.activeMeleeWeaponIndex == (weapon - WEAPON::YAMATO_VERGIL);
            }
            if (inRisingStar) {
                inRepurposedRisingSun[playerIndex][entityIndex] = true;
            } else if (inRepurposedRisingSun[playerIndex][entityIndex] && 
                actorData.action != ACTION_VERGIL::BEOWULF_RISING_SUN) {
                inRepurposedRisingSun[playerIndex][entityIndex] = false;
            }

            if ((weapon == WEAPON::BEOWULF_VERGIL) && (activeConfig.hideBeowulfVergil || 
                inRepurposedRisingSun[playerIndex][entityIndex])) {
                return false;
            }
            if ((weapon == WEAPON::BEOWULF_VERGIL) && activeConfig.Actor.playerCount == 1 && arkhamFightData.fightActive && !arkhamFightData.dantePartner) {
                return false;
            }
        }

        if (IsWeaponActive(actorData, weapon)) {
            return true;
        }

        old_for_all(uint8, index, MELEE_WEAPON_COUNT_VERGIL) {
            uint8 weapon2 = (WEAPON::YAMATO_VERGIL + index);

            if (weapon2 == weapon) {
                continue;
            }

            if (IsWeaponActive(actorData, weapon2)) {
                return false;
            }
        }

        if (actorData.activeMeleeWeaponIndex == (weapon - WEAPON::YAMATO_VERGIL)) {
            return true;
        }

        break;
    }
    }

    return false;
}


bool IsMeleeWeaponReady(WeaponData& weaponData) {
    auto actorBaseAddr = weaponData.actorBaseAddr;
    if (!actorBaseAddr) {
        return true;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

    return IsMeleeWeaponReady(actorData, weaponData.weapon);
}

bool IsRangedWeaponReady(PlayerActorDataDante& actorData, uint8 weapon) {
    if (IsWeaponActive(actorData, weapon)) {
        return true;
    }

    old_for_all(uint8, index, RANGED_WEAPON_COUNT_DANTE) {
        uint8 weapon2 = (WEAPON::EBONY_IVORY + index);

        if (weapon2 == weapon) {
            continue;
        }

        if (IsWeaponActive(actorData, weapon2)) {
            return false;
        }
    }

    if (actorData.rangedWeaponIndex == weapon) {
        return true;
    }

    return false;
}

bool IsRangedWeaponReady(WeaponData& weaponData) {
    if (!weaponData.actorBaseAddr) {
        return true;
    }
    auto& actorData = *reinterpret_cast<PlayerActorDataDante*>(weaponData.actorBaseAddr);

    return IsRangedWeaponReady(actorData, weaponData.weapon);
}

void IsMeleeWeaponReadyVergilFix(PlayerActorData& actorData) {
    if (actorData.activeMeleeWeaponIndex != actorData.queuedMeleeWeaponIndex) {
        uint8 weapon = (WEAPON::YAMATO_VERGIL + static_cast<uint8>(actorData.activeMeleeWeaponIndex));

        if (!IsWeaponActive(actorData, weapon)) {
            actorData.activeMeleeWeaponIndex = actorData.queuedMeleeWeaponIndex;
        }
    }
}

void ToggleIsWeaponReady(bool enable) {
    LogFunction(enable);

    static bool run = false;

    static byte8* IsMeleeWeaponReadyAddr      = 0;
    static byte8* IsMeleeWeaponReadyShowAddr  = 0;
    static byte8* IsRangedWeaponReadyAddr     = 0;
    static byte8* IsRangedWeaponReadyShowAddr = 0;

    // Melee
    {
        if (!run) {
            auto func              = old_CreateFunction(static_cast<bool(__fastcall*)(WeaponData&)>(IsMeleeWeaponReady), 0, true, false);
            IsMeleeWeaponReadyAddr = func.addr;
        }
    }
    {
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                         // test al,al
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00, // jne dmc3.exe+1FDE10
        };

        if (!run) {
            auto func =
                old_CreateFunction(static_cast<bool(__fastcall*)(WeaponData&)>(IsMeleeWeaponReady), 0, true, false, 0, 0, sizeof(sect2));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1FDE10), 6);
            IsMeleeWeaponReadyShowAddr = func.addr;
        }
    }

    // Ranged
    {
        if (!run) {
            auto func               = old_CreateFunction(static_cast<bool(__fastcall*)(WeaponData&)>(IsRangedWeaponReady), 0, true, false);
            IsRangedWeaponReadyAddr = func.addr;
        }
    }
    {
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                         // test al,al
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00, // jne dmc3.exe+1FDE10
        };

        if (!run) {
            auto func =
                old_CreateFunction(static_cast<bool(__fastcall*)(WeaponData&)>(IsRangedWeaponReady), 0, true, false, 0, 0, sizeof(sect2));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1FDE10), 6);
            IsRangedWeaponReadyShowAddr = func.addr;
        }
    }

    // Rebellion
    {
        auto addr             = (appBaseAddr + 0x23162E);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+23162E - E8 ADBDFCFF - call dmc3.exe+1FD3E0
        dmc3.exe+231633 - 84 C0       - test al,al
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            WriteCall(addr, IsMeleeWeaponReadyAddr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Cerberus
    {
        auto addr             = (appBaseAddr + 0x22FAD4);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+22FAD4 - E8 07D9FCFF - call dmc3.exe+1FD3E0
        dmc3.exe+22FAD9 - 84 C0       - test al,al
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            WriteCall(addr, IsMeleeWeaponReadyAddr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Agni & Rudra
    {
        auto addr             = (appBaseAddr + 0x2288A4);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+2288A4 - E8 374BFDFF      - call dmc3.exe+1FD3E0
        dmc3.exe+2288A9 - 44 0F28 74 24 30 - movaps xmm14,[rsp+30]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            WriteCall(addr, IsMeleeWeaponReadyAddr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Nevan
    {
        auto addr             = (appBaseAddr + 0x22AD2D);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+22AD2D - E8 AE26FDFF    - call dmc3.exe+1FD3E0
        dmc3.exe+22AD32 - 48 8B 74 24 40 - mov rsi,[rsp+40]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            WriteCall(addr, IsMeleeWeaponReadyAddr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Beowulf
    {
        auto addr             = (appBaseAddr + 0x2295B7);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+2295B7 - E8 5448FDFF    - call dmc3.exe+1FDE10
        dmc3.exe+2295BC - 48 8B 7C 24 50 - mov rdi,[rsp+50]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            WriteCall(addr, IsMeleeWeaponReadyShowAddr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Artemis
    {
        auto addr             = (appBaseAddr + 0x22CBC8);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+22CBC8 - E8 4312FDFF    - call dmc3.exe+1FDE10
        dmc3.exe+22CBCD - 48 8B 5C 24 48 - mov rbx,[rsp+48]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            WriteCall(addr, IsRangedWeaponReadyShowAddr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

#pragma endregion

// @Remove
template <typename T> bool SystemButtonCheck(T& actorData) {
    // switch (activeConfig.Actor.system)
    // {
    // 	case ACTOR_SYSTEM_DOPPELGANGER:
    // 	{
    // 		if (actorData.newIndex == ENTITY::MAIN)
    // 		{
    // 			if (actorData.buttons[0] & GetBinding(BINDING::DEFAULT_CAMERA))
    // 			{
    // 				return false;
    // 			}
    // 		}
    // 		else
    // 		{
    // 			if (!(actorData.buttons[0] & GetBinding(BINDING::DEFAULT_CAMERA)))
    // 			{
    // 				return false;
    // 			}
    // 		}

    // 		break;
    // 	}
    // 	case ACTOR_SYSTEM_CHARACTER_SWITCHER:
    // 	{
    // 		if (actorData.buttons[0] & GetBinding(BINDING::DEFAULT_CAMERA))
    // 		{
    // 			return false;
    // 		}

    // 		break;
    // 	}
    // }

    return true;
}

#pragma endregion

#pragma region File

// struct FileDataHelper
// {
// 	uint16 fileDataId; // file data id index
// 	uint16 fileId; // cache file id index
// };

struct FileDataHelper {
    uint16 fileDataIndex;  // file data id index
    uint16 cacheFileIndex; // cache file id index
};

// export void File_UpdateFileData
// (
// 	uint16 fileDataIndex,
// 	uint16 cacheFileIndex
// )

constexpr FileDataHelper fileDataHelperDante[] = {
    {0, pl000},
    {200, pl005},
    {201, pl006},
    {202, pl007},
    {203, pl008},
    {204, pl009},
    {205, pl017},
    {140, plwp_sword},
    {141, plwp_nunchaku},
    {142, plwp_2sword},
    {143, plwp_guitar},
    {144, plwp_fight},
    {145, plwp_gun},
    {146, plwp_shotgun},
    {147, plwp_laser},
    {148, plwp_rifle},
    {149, plwp_ladygun},
    {151, plwp_newvergilsword},
};

constexpr FileDataHelper fileDataHelperBob[] = {
    {1, pl001},
    {207, pl010},
    {169, plwp_vergilsword},
};

constexpr FileDataHelper fileDataHelperLady[] = {
    {2, pl002},
};

constexpr FileDataHelper fileDataHelperVergil[] = {
    {3, pl021},
    {221, pl010},
    {222, pl014},
    {223, pl025},
    {196, plwp_newvergilsword},
    {189, plwp_newvergilfight},
    {198, plwp_forceedge},
    {187, plwp_nerosword},
};

template <uint8 itemCount> void UpdateFileDataFunction(const FileDataHelper (&items)[itemCount]) {
    old_for_all(uint8, itemIndex, itemCount) {
        auto& item = items[itemIndex];

        File_UpdateFileData(item.fileDataIndex, item.cacheFileIndex);
    }
}

template <typename T> void UpdateFileData(T& actorData) {
    if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
        UpdateFileDataFunction(fileDataHelperDante);
    } else if constexpr (TypeMatch<T, PlayerActorDataBob>::value) {
        UpdateFileDataFunction(fileDataHelperBob);
    } else if constexpr (TypeMatch<T, PlayerActorDataLady>::value) {
        UpdateFileDataFunction(fileDataHelperLady);
    } else if constexpr (TypeMatch<T, PlayerActorDataVergil>::value) {
        UpdateFileDataFunction(fileDataHelperVergil);
    }
}

template <typename T> void UpdateCostumeFileData(T& actorData) {
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);


    CharacterModelData characterModelData;

    characterModelData.Update(actorData);

    auto& character     = characterModelData.character;
    auto& costume       = characterModelData.costume;
    auto& costumeFileId = characterModelData.costumeFileId;
    auto& coat          = characterModelData.coat;

    File_UpdateFileData(static_cast<uint16>(character), costumeFileId);

    if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
        uint16 swordFileId = plwp_sword;

        if (sessionData.unlockDevilTrigger) {
            swordFileId = plwp_sword2;
        }

        if (actorData.sparda) {
            swordFileId = plwp_sword3;
        }

        File_UpdateFileData(140, swordFileId);
    }
}

#pragma endregion

#pragma region Actor Management

template <typename T> void InitActor(T& actorData, ActiveMissionActorData& activeMissionActorData) {

    if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
        func_217B90(actorData, activeMissionActorData);
    } else if constexpr (TypeMatch<T, PlayerActorDataBob>::value) {
        func_226F10(actorData, activeMissionActorData);
    } else if constexpr (TypeMatch<T, PlayerActorDataLady>::value) {
        func_219660(actorData, activeMissionActorData);
    } else if constexpr (TypeMatch<T, PlayerActorDataVergil>::value) {
        func_223CB0(actorData, activeMissionActorData);
    }
}

template <typename T> void UpdateActor(T& actorData) {
    if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
        func_212BE0(actorData);
    } else if constexpr (TypeMatch<T, PlayerActorDataBob>::value) {
        func_225D70(actorData);
    } else if constexpr (TypeMatch<T, PlayerActorDataLady>::value) {
        func_219260(actorData);
    } else if constexpr (TypeMatch<T, PlayerActorDataVergil>::value) {
        func_220970(actorData);
    }
}

template <typename T> void InitModel(T& actorData, uint32 modelIndex) {
    func_8A000(actorData.newModelData[modelIndex], actorData.motionArchives[0], actorData.newModelPhysicsMetadataPool[modelIndex]);

    actorData.newModelData[modelIndex].Motion.init = false;

    // Not sure if required, but legit.
    {
        auto dest = reinterpret_cast<byte8*>(actorData.newModelPhysicsMetadataPool[0][(1 + modelIndex)]);
        *reinterpret_cast<RecoveryData**>(dest + 0x100) = &actorData.newRecoveryData[modelIndex];
    }

    auto& recoveryData = actorData.newRecoveryData[modelIndex];
    recoveryData.init  = false;
    SetMemory(recoveryData.data, 0, 32);

    // Log("InitModel for %llX", actorData.operator byte8 *());
    // Log("character %u", actorData.character);

    // Dante file is different.

    auto file = File_staticFiles[pl000][5]; // @Update

    InitiateModelFunc_594B0(actorData.newBodyPartData[modelIndex][UPPER_BODY], file, UPPER_BODY, 0, actorData.motionArchives,
        &actorData.newModelData[modelIndex].funcAddrs, actorData.newModelPhysicsMetadataPool[modelIndex], &actorData.motionSpeed,
        &actorData.collisionData);

    InitiateModelFunc_594B0(actorData.newBodyPartData[modelIndex][LOWER_BODY], file, LOWER_BODY, 0, actorData.motionArchives,
        &actorData.newModelData[modelIndex].funcAddrs, actorData.newModelPhysicsMetadataPool[modelIndex], &actorData.motionSpeed, 0);

    auto dest = func_8A520(actorData.newModelData[modelIndex]);
    func_30E630(dest, 0);
}

// @Todo: Add LogFunctionStart and verbose switch.
template <typename T> void UpdateModel(T& actorData) {
    if constexpr (debug) {
        LogFunction(actorData.operator byte8*());
    }

    CharacterModelData characterModelData;

    characterModelData.Update(actorData);

    auto& character     = characterModelData.character;
    auto& costume       = characterModelData.costume;
    auto& costumeFileId = characterModelData.costumeFileId;
    auto& coat          = characterModelData.coat;

    if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
        actorData.newAmuletActive = false;
    }

    auto& file = File_staticFiles[costumeFileId];

    byte8* modelFile   = 0;
    byte8* textureFile = 0;
    byte8* shadowFile  = 0;
    byte8* physicsFile = 0;

    uint8 modelIndex    = 0;
    uint8 submodelIndex = 0;

    // Main

    modelFile   = file[1];
    textureFile = file[0];
    shadowFile  = file[8];

    if ((character == CHARACTER::LADY) && (costume == COSTUME::LADY_LEATHER_JUMPSUIT)) {
        modelFile   = file[32];
        textureFile = file[31];
        shadowFile  = file[16];
    }

    RegisterModel(actorData.newModelData[modelIndex], modelFile, textureFile);

    RegisterShadow(actorData.newModelData[modelIndex], actorData.newModelShadowData[modelIndex], shadowFile);

    {
        auto g_vertices = reinterpret_cast<vec4*>(appBaseAddr + 0x58B260);

        old_for_all(uint8, index, 6) {
            uint8 off                                  = (index * 3);
            actorData.modelMetadata[index].count       = 4;
            actorData.modelMetadata[index].vertices[0] = g_vertices[(off + 0)];
            actorData.modelMetadata[index].vertices[1] = g_vertices[(off + 1)];
            actorData.modelMetadata[index].vertices[2] = g_vertices[(off + 2)];
        }
    }

    // Coat

    modelFile   = file[12];
    textureFile = file[0];
    // shadowFile  = (coat) ? file[14] : 0;
    shadowFile  = file[14];
    physicsFile = file[13];

    if ((character == CHARACTER::LADY) && (costume == COSTUME::LADY_LEATHER_JUMPSUIT)) {
        modelFile   = file[17];
        textureFile = file[31];
        physicsFile = file[18];
    }

    // Log("reach here. 1");

    RegisterModel(actorData.newSubmodelData[submodelIndex], modelFile, textureFile);

    // Log("reach here. 2");

    func_8A000(actorData.newSubmodelData[submodelIndex], 0, &actorData.submodelPhysicsMetadataPool[0]);

    // Log("reach here. 3");

    actorData.newSubmodelInit[submodelIndex] = true;

    if ((character == CHARACTER::LADY)) {
        return;
    }

    if (coat && shadowFile) {
        RegisterShadow(actorData.newSubmodelData[submodelIndex], actorData.newSubmodelShadowData[submodelIndex], shadowFile);
    }

    // Log("reach here. 4");

    actorData.newSubmodelInit[submodelIndex] = true;

    RegisterPhysics(physicsFile, &actorData.submodelPhysicsData, &actorData.submodelPhysicsMetadataPool[0]);

    // Log("reach here. 5");

    func_2CA2F0(actorData.submodelPhysicsData, actorData.newModelPhysicsMetadataPool[modelIndex],
        (appBaseAddr + ((coat) ? 0x58B380 : 0x58B054)), actorData.modelMetadata, (coat) ? 6 : 1);

    // Log("reach here. 6");

    if (coat) {
        auto g_vertices               = reinterpret_cast<vec4*>(appBaseAddr + 0x35D580);
        auto& submodelPhysicsMetadata = *actorData.submodelPhysicsMetadataPool[0];

        submodelPhysicsMetadata.vertices[0] = g_vertices[0];
        submodelPhysicsMetadata.vertices[1] = g_vertices[1];
        submodelPhysicsMetadata.vertices[2] = g_vertices[2];
        submodelPhysicsMetadata.vertices[3] = g_vertices[3];
    } else {
        auto g_vertices = reinterpret_cast<vec4*>(appBaseAddr + 0x58B260);

        actorData.modelMetadata[0].count       = 4;
        actorData.modelMetadata[0].vertices[0] = g_vertices[23];
        actorData.modelMetadata[0].vertices[1] = g_vertices[24];
        actorData.modelMetadata[0].vertices[2] = g_vertices[25];
    }

    if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
        if (character == CHARACTER::DANTE && coat) {
            CrimsonCostume::Register(actorData);
        }
    }

    // Log("reach here. 7");
}

template <typename T> void UpdateDevilModel(T& actorData, uint8 devil, uint8 devilModelIndex) {
    if constexpr (debug) {
        LogFunction(actorData.operator byte8*());
    }

    auto devilFileId = devilFileIdsDante[devil];

    auto& file = File_staticFiles[devilFileId];

    byte8* modelFile   = 0;
    byte8* textureFile = 0;
    byte8* shadowFile  = 0;
    byte8* physicsFile = 0;

    // uint8 modelIndex = (devilModelIndex == 0) ? 1 : 2;
    // uint8 submodelIndex = (devilModelIndex == 0) ? 1 : 3;
    // uint8 devilSubmodelIndex = (devilModelIndex == 0) ? 0 : 2;

    auto& devilModelMetadata = actorData.devilModelMetadata[devil];

    uint8 modelIndex         = (1 + devilModelIndex);
    uint8 submodelIndex      = (1 + (devilModelIndex * 2));
    uint8 devilSubmodelIndex = (devilModelIndex * 2);

    uint8 modelPhysicsMetadataIndex      = 0;
    uint8 devilModelPhysicsMetadataIndex = 0;

    // @Update
    auto LinkModelPhysicsData = [&](uint8 _devilSubmodelPhysicsLinkDataIndex, uint8 _modelPhysicsMetadataIndex,
                                    uint8 _devilModelPhysicsMetadataIndex) {
        auto& devilSubmodelPhysicsLinkData =
            actorData.newDevilSubmodelPhysicsLinkData[devilSubmodelIndex][_devilSubmodelPhysicsLinkDataIndex];

        auto modelPhysicsMetadataAddr =
            actorData.newModelPhysicsMetadataPool[modelIndex][(modelPhysicsMetadataIndex + _modelPhysicsMetadataIndex)];
        if (!modelPhysicsMetadataAddr) {
            Log("LinkModelPhysicsData failed.");
            Log("modelPhysicsMetadataAddr");
            return;
        }
        auto& modelPhysicsMetadata = *modelPhysicsMetadataAddr;

        auto devilModelPhysicsMetadataAddr =
            actorData.newDevilModelPhysicsMetadataPool[devilModelIndex][(devilModelPhysicsMetadataIndex + _devilModelPhysicsMetadataIndex)];
        if (!devilModelPhysicsMetadataAddr) {
            Log("LinkModelPhysicsData failed.");
            Log("devilModelPhysicsMetadataAddr");
            return;
        }
        auto& devilPhysicsMetadata = *devilModelPhysicsMetadataAddr;

        devilSubmodelPhysicsLinkData.enable      = 1;
        devilSubmodelPhysicsLinkData.physicsData = modelPhysicsMetadata.physicsData;
        CopyMemory(devilSubmodelPhysicsLinkData.data, (appBaseAddr + 0x35D580), 64);

        devilPhysicsMetadata.physicsLinkData = &devilSubmodelPhysicsLinkData;
    };

    actorData.newDevilModels[modelIndex] = devil;

    // Main

    modelFile   = file[1];
    textureFile = file[0];

    if (devil == DEVIL::AGNI_RUDRA) {
        shadowFile = file[2];
    } else if ((devil == DEVIL::CERBERUS) || (devil == DEVIL::BEOWULF) || (devil == DEVIL::SPARDA)) {
        shadowFile = file[4];
    } else if ((devil == DEVIL::REBELLION) || (devil == DEVIL::NEVAN)) {
        shadowFile = file[6];
    }

    RegisterModel(actorData.newModelData[modelIndex], modelFile, textureFile);

    InitModel(actorData, modelIndex);

    RegisterShadow(actorData.newModelData[modelIndex], actorData.newModelShadowData[modelIndex], shadowFile);

    devilModelMetadata.modelIndex                = modelIndex;
    devilModelMetadata.modelPhysicsMetadataIndex = ((modelIndex * 24) + modelPhysicsMetadataIndex);

    if (devil == DEVIL::AGNI_RUDRA) {
        return;
    }

    // Wings

    modelFile   = file[2];
    textureFile = file[0];
    physicsFile = file[3];

    if ((devil == DEVIL::REBELLION) || (devil == DEVIL::NEVAN)) {
        shadowFile = file[7];
    } else if ((devil == DEVIL::CERBERUS) || (devil == DEVIL::BEOWULF) || (devil == DEVIL::SPARDA)) {
        shadowFile = file[5];
    }

    RegisterModel(actorData.newSubmodelData[submodelIndex], modelFile, textureFile);

    func_8A000(actorData.newSubmodelData[submodelIndex], 0,
        &actorData.newDevilModelPhysicsMetadataPool[devilModelIndex][devilModelPhysicsMetadataIndex]);

    RegisterShadow(actorData.newSubmodelData[submodelIndex], actorData.newSubmodelShadowData[submodelIndex], shadowFile);

    actorData.newSubmodelInit[submodelIndex] = true;

    RegisterPhysics(physicsFile, &actorData.newDevilSubmodelPhysicsData[devilSubmodelIndex],
        &actorData.newDevilModelPhysicsMetadataPool[devilModelIndex][devilModelPhysicsMetadataIndex]);

    if ((devil == DEVIL::REBELLION) || (devil == DEVIL::NEVAN)) {
        LinkModelPhysicsData(0, 3, 1);
        LinkModelPhysicsData(1, 2, 12);
    } else if ((devil == DEVIL::CERBERUS) || (devil == DEVIL::BEOWULF)) {
        LinkModelPhysicsData(0, 3, 1);
        LinkModelPhysicsData(1, 6, 2);
        LinkModelPhysicsData(2, 10, 8);
    }

    devilModelMetadata.devilSubmodelMetadata[0].submodelIndex                  = submodelIndex;
    devilModelMetadata.devilSubmodelMetadata[0].devilModelPhysicsMetadataIndex = ((devilModelIndex * 36) + devilModelPhysicsMetadataIndex);
    devilModelMetadata.devilSubmodelMetadata[0].devilSubmodelIndex             = devilSubmodelIndex;

    submodelIndex++;
    devilModelPhysicsMetadataIndex += 9;
    devilSubmodelIndex++;

    // Coat

    if (!((devil == DEVIL::REBELLION) || (devil == DEVIL::NEVAN))) {
        return;
    }

    modelFile   = file[4];
    textureFile = file[0];
    shadowFile  = file[8];
    physicsFile = file[5];

    RegisterModel(actorData.newSubmodelData[submodelIndex], modelFile, textureFile);

    func_8A000(actorData.newSubmodelData[submodelIndex], 0,
        &actorData.newDevilModelPhysicsMetadataPool[devilModelIndex][devilModelPhysicsMetadataIndex]);

    RegisterShadow(actorData.newSubmodelData[submodelIndex], actorData.newSubmodelShadowData[submodelIndex], shadowFile);

    actorData.newSubmodelInit[submodelIndex] = true;

    RegisterPhysics(physicsFile, &actorData.newDevilSubmodelPhysicsData[devilSubmodelIndex],
        &actorData.newDevilModelPhysicsMetadataPool[devilModelIndex][devilModelPhysicsMetadataIndex]);

    func_2CA2F0(actorData.newDevilSubmodelPhysicsData[devilSubmodelIndex], actorData.newModelPhysicsMetadataPool[modelIndex],
        (appBaseAddr + 0x58B380), actorData.modelMetadata, 6);

    LinkModelPhysicsData(0, 2, 1);
    LinkModelPhysicsData(1, 14, 2);

    devilModelMetadata.devilSubmodelMetadata[1].submodelIndex                  = submodelIndex;
    devilModelMetadata.devilSubmodelMetadata[1].devilModelPhysicsMetadataIndex = ((devilModelIndex * 36) + devilModelPhysicsMetadataIndex);
    devilModelMetadata.devilSubmodelMetadata[1].devilSubmodelIndex             = devilSubmodelIndex;
}

void UpdateModelPartitions(PlayerActorData& actorData) {
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);


    CharacterModelData characterModelData;

    characterModelData.Update(actorData);

    auto& character     = characterModelData.character;
    auto& costume       = characterModelData.costume;
    auto& costumeFileId = characterModelData.costumeFileId;
    auto& coat          = characterModelData.coat;

    auto modelPartitionData = actorData.newModelData[0].modelPartitionData;
    if (!modelPartitionData) {
        return;
    }

    bool beowulf = false;

    switch (actorData.character) {
    case CHARACTER::DANTE: {
        beowulf = IsMeleeWeaponReady(actorData, WEAPON::BEOWULF_DANTE);
        if (arkhamFightData.fightActive && activeConfig.Actor.playerCount == 1 && arkhamFightData.dantePartner)
            beowulf = false;
        break;
    }
    case CHARACTER::VERGIL: {
        beowulf = IsMeleeWeaponReady(actorData, WEAPON::BEOWULF_VERGIL);
        if (arkhamFightData.fightActive && activeConfig.Actor.playerCount == 1 && !arkhamFightData.dantePartner)
            beowulf = false;
        break;
    }
    }

    switch (character) {
    case CHARACTER::DANTE: {
        switch (costume) {
        case COSTUME::DANTE_DEFAULT: {
            modelPartitionData[0].value  = (beowulf) ? 2 : 3; // Hands
            modelPartitionData[1].value  = (beowulf) ? 3 : 2; // Fists
            modelPartitionData[2].value  = 3;                 // Shoulders
            modelPartitionData[3].value  = (beowulf) ? 2 : 3; // Lower Arms
            modelPartitionData[4].value  = (beowulf) ? 3 : 2; // Lower Arms Half
            modelPartitionData[5].value  = (beowulf) ? 3 : 2; // Lower Legs Half
            modelPartitionData[6].value  = (beowulf) ? 2 : 3; // Lower Legs and Feet
            modelPartitionData[7].value  = 3;                 // Upper Legs
            modelPartitionData[8].value  = 3;                 // Accessories
            modelPartitionData[9].value  = 3;                 // Upper Body
            modelPartitionData[10].value = 3;                 // Face
            modelPartitionData[11].value = 3;                 // Hair Base
            modelPartitionData[12].value = 3;                 // Hair Back Layer 1
            modelPartitionData[13].value = 3;                 // Hair Back Layer 2
            modelPartitionData[14].value = 3;                 // Hair Sides
            modelPartitionData[15].value = 3;                 // Hair Back Layer 3
            modelPartitionData[16].value = 3;                 // Hair Main

            break;
        }
        case COSTUME::DANTE_DEFAULT_NO_COAT: {
            modelPartitionData[0].value  = (beowulf) ? 2 : 3; // Hands
            modelPartitionData[1].value  = (beowulf) ? 3 : 2; // Fists
            modelPartitionData[2].value  = 3;                 // Upper Body
            modelPartitionData[3].value  = 2;                 // Filler
            modelPartitionData[4].value  = 2;                 // Filler
            modelPartitionData[5].value  = (beowulf) ? 3 : 2; // Lower Legs Half
            modelPartitionData[6].value  = (beowulf) ? 2 : 3; // Lower Legs and Feet
            modelPartitionData[7].value  = 3;                 // Upper Legs
            modelPartitionData[8].value  = 3;                 // Accessories
            modelPartitionData[9].value  = 3;                 // Face
            modelPartitionData[10].value = 3;                 // Hair Base
            modelPartitionData[11].value = 3;                 // Hair Back Layer 1
            modelPartitionData[12].value = 3;                 // Hair Back Layer 2
            modelPartitionData[13].value = 3;                 // Hair Sides
            modelPartitionData[14].value = 3;                 // Hair Back Layer 3
            modelPartitionData[15].value = 3;                 // Hair Main

            break;
        }
        case COSTUME::DANTE_DEFAULT_TORN:
        case COSTUME::DANTE_DEFAULT_TORN_INFINITE_MAGIC_POINTS: {
            modelPartitionData[0].value  = (beowulf) ? 2 : 3; // Hands
            modelPartitionData[1].value  = (beowulf) ? 3 : 2; // Fists
            modelPartitionData[2].value  = 3;                 // Shoulders
            modelPartitionData[3].value  = (beowulf) ? 2 : 3; // Lower Arms
            modelPartitionData[4].value  = (beowulf) ? 3 : 2; // Lower Arms Half
            modelPartitionData[5].value  = (beowulf) ? 3 : 2; // Lower Legs Half
            modelPartitionData[6].value  = (beowulf) ? 2 : 3; // Lower Legs and Feet
            modelPartitionData[7].value  = 3;                 // Upper Legs
            modelPartitionData[8].value  = 3;                 // Accessories
            modelPartitionData[9].value  = 3;                 // Upper Body
            modelPartitionData[10].value = 3;                 // Lower Right Arm
            modelPartitionData[11].value = 3;                 // Face
            modelPartitionData[12].value = 3;                 // Hair Base
            modelPartitionData[13].value = 3;                 // Hair Back Layer 1
            modelPartitionData[14].value = 3;                 // Hair Back Layer 2
            modelPartitionData[15].value = 3;                 // Hair Sides
            modelPartitionData[16].value = 3;                 // Hair Back Layer 3
            modelPartitionData[17].value = 3;                 // Hair Main

            break;
        }
        case COSTUME::DANTE_DMC1: {
            modelPartitionData[0].value  = (beowulf) ? 2 : 3; // Hands
            modelPartitionData[1].value  = (beowulf) ? 3 : 2; // Fists
            modelPartitionData[2].value  = 3;                 // Shoulders and Arms
            modelPartitionData[3].value  = 2;                 // Filler
            modelPartitionData[4].value  = 2;                 // Filler
            modelPartitionData[5].value  = (beowulf) ? 3 : 2; // Lower Legs Half
            modelPartitionData[6].value  = (beowulf) ? 2 : 3; // Lower Legs and Feet
            modelPartitionData[7].value  = 3;                 // Upper Legs
            modelPartitionData[8].value  = 3;                 // Vest
            modelPartitionData[9].value  = 3;                 // Upper Body
            modelPartitionData[10].value = 3;                 // Face
            modelPartitionData[11].value = 3;                 // Hair Base
            modelPartitionData[12].value = 3;                 // Hair Back Layer 1
            modelPartitionData[13].value = 3;                 // Hair Back Layer 2
            modelPartitionData[14].value = 3;                 // Hair Back Layer 3
            modelPartitionData[15].value = 3;                 // Hair Main

            break;
        }
        case COSTUME::DANTE_DMC1_NO_COAT: {
            modelPartitionData[0].value  = (beowulf) ? 2 : 3; // Hands
            modelPartitionData[1].value  = (beowulf) ? 3 : 2; // Fists
            modelPartitionData[2].value  = 3;                 // Upper Body
            modelPartitionData[3].value  = 2;                 // Filler
            modelPartitionData[4].value  = 2;                 // Filler
            modelPartitionData[5].value  = (beowulf) ? 3 : 2; // Lower Legs Half
            modelPartitionData[6].value  = (beowulf) ? 2 : 3; // Lower Legs and Feet
            modelPartitionData[7].value  = 3;                 // Upper Legs
            modelPartitionData[8].value  = 3;                 // Collar
            modelPartitionData[9].value  = 3;                 // Face
            modelPartitionData[10].value = 3;                 // Hair Base
            modelPartitionData[11].value = 3;                 // Hair Back Layer 1
            modelPartitionData[12].value = 3;                 // Hair Back Layer 2
            modelPartitionData[13].value = 3;                 // Hair Back Layer 3
            modelPartitionData[14].value = 3;                 // Hair Main

            break;
        }
        case COSTUME::DANTE_SPARDA:
        case COSTUME::DANTE_SPARDA_INFINITE_MAGIC_POINTS: {
            modelPartitionData[0].value  = (beowulf) ? 2 : 3; // Hands
            modelPartitionData[1].value  = (beowulf) ? 3 : 2; // Fists
            modelPartitionData[2].value  = 3;                 // Shoulders
            modelPartitionData[3].value  = (beowulf) ? 2 : 3; // Lower Arms
            modelPartitionData[4].value  = (beowulf) ? 3 : 2; // Lower Arms Half
            modelPartitionData[5].value  = (beowulf) ? 3 : 2; // Lower Legs Half
            modelPartitionData[6].value  = (beowulf) ? 2 : 3; // Lower Legs and Feet
            modelPartitionData[7].value  = 3;                 // Upper Legs
            modelPartitionData[8].value  = 3;                 // Upper Body
            modelPartitionData[9].value  = 3;                 // Monocle
            modelPartitionData[10].value = 3;                 // Collar
            modelPartitionData[11].value = 3;                 // Neck
            modelPartitionData[12].value = 3;                 // Face
            modelPartitionData[13].value = 3;                 // Hair

            break;
        }
        }

        break;
    }
    case CHARACTER::LADY: {
        switch (costume) {
        case COSTUME::LADY_DEFAULT: {
            modelPartitionData[0].value = 3;                                   // Body
            modelPartitionData[1].value = 3;                                   // Face
            modelPartitionData[2].value = 3;                                   // Hands
            modelPartitionData[3].value = 3;                                   // Accessories
            modelPartitionData[4].value = (sessionData.mission >= 14) ? 3 : 2; // Bandage

            break;
        }
        case COSTUME::LADY_LEATHER_JUMPSUIT: {
            modelPartitionData[0].value = 3; // Body
            modelPartitionData[1].value = 3; // Face
            modelPartitionData[2].value = 3; // Hands
            modelPartitionData[3].value = 3; // Accessories
            modelPartitionData[4].value = 2; // Millenium Puzzle
            modelPartitionData[5].value = 3; // Feet
            modelPartitionData[6].value = 3; // Belt
            modelPartitionData[7].value = 3; // Zippers

            break;
        }
        }

        break;
    }
    case CHARACTER::VERGIL: {
        switch (costume) {
        case COSTUME::VERGIL_DEFAULT:
        case COSTUME::VERGIL_DEFAULT_INFINITE_MAGIC_POINTS: {
            modelPartitionData[0].value  = 3;                 // Body
            modelPartitionData[1].value  = 3;                 // Shoulders
            modelPartitionData[2].value  = (beowulf) ? 2 : 3; // Hands
            modelPartitionData[3].value  = 3;                 // Face
            modelPartitionData[4].value  = (beowulf) ? 3 : 2; // Fists
            modelPartitionData[5].value  = 3;                 // Hair Base
            modelPartitionData[6].value  = 3;                 // Hair Main
            modelPartitionData[7].value  = (beowulf) ? 3 : 2; // Lower Legs Half
            modelPartitionData[8].value  = (beowulf) ? 2 : 3; // Lower Legs and Feet
            modelPartitionData[9].value  = (beowulf) ? 3 : 2; // Lower Arms Half
            modelPartitionData[10].value = (beowulf) ? 2 : 3; // Lower Arms

            break;
        }
        case COSTUME::VERGIL_DEFAULT_NO_COAT: {
            modelPartitionData[0].value  = 3;                 // Body
            modelPartitionData[1].value  = 3;                 // Arms
            modelPartitionData[2].value  = (beowulf) ? 2 : 3; // Hands
            modelPartitionData[3].value  = 3;                 // Face
            modelPartitionData[4].value  = (beowulf) ? 3 : 2; // Fists
            modelPartitionData[5].value  = 3;                 // Hair Base
            modelPartitionData[6].value  = 3;                 // Hair Main
            modelPartitionData[7].value  = (beowulf) ? 3 : 2; // Lower Legs Half
            modelPartitionData[8].value  = (beowulf) ? 2 : 3; // Lower Legs and Feet
            modelPartitionData[9].value  = 2;                 // Filler
            modelPartitionData[10].value = 2;                 // Filler

            break;
        }
        case COSTUME::VERGIL_NERO_ANGELO:
        case COSTUME::VERGIL_NERO_ANGELO_INFINITE_MAGIC_POINTS: {
            modelPartitionData[0].value  = 3;                 // Neck
            modelPartitionData[1].value  = 3;                 // Face
            modelPartitionData[2].value  = (beowulf) ? 2 : 3; // Hands
            modelPartitionData[3].value  = 3;                 // Eyes
            modelPartitionData[4].value  = (beowulf) ? 3 : 2; // Fists
            modelPartitionData[5].value  = 3;                 // Hair Base
            modelPartitionData[6].value  = 3;                 // Hair Main
            modelPartitionData[7].value  = (beowulf) ? 3 : 2; // Lower Legs Half
            modelPartitionData[8].value  = (beowulf) ? 2 : 3; // Lower Legs and Feet
            modelPartitionData[9].value  = (beowulf) ? 3 : 2; // Lower Arms Half
            modelPartitionData[10].value = (beowulf) ? 2 : 3; // Lower Arms
            modelPartitionData[11].value = 3;                 // Collar
            modelPartitionData[12].value = 3;                 // Lower Legs
            modelPartitionData[13].value = 3;                 // Shoulders
            modelPartitionData[14].value = 3;                 // Body

            break;
        }
        }

        break;
    }
    }
}

void UpdateActorDante(PlayerActorDataDante& actorData) {
    LogFunction(actorData.operator byte8*());

    actorData.devilModelMetadata.Rebellion.devilSubmodelMetadata[0].submodelIndex = 255;
    actorData.devilModelMetadata.Rebellion.devilSubmodelMetadata[1].submodelIndex = 255;
    actorData.devilModelMetadata.Cerberus.devilSubmodelMetadata.submodelIndex     = 255;
    actorData.devilModelMetadata.Nevan.devilSubmodelMetadata[0].submodelIndex     = 255;
    actorData.devilModelMetadata.Nevan.devilSubmodelMetadata[1].submodelIndex     = 255;
    actorData.devilModelMetadata.Beowulf.devilSubmodelMetadata.submodelIndex      = 255;
    actorData.devilModelMetadata.Sparda.devilSubmodelMetadata.submodelIndex       = 255;
    /*
    dmc3.exe+212C20 - C6 81 02B60000 FF - mov byte ptr [rcx+0000B602],-01
    dmc3.exe+212C2B - C6 81 05B60000 FF - mov byte ptr [rcx+0000B605],-01
    dmc3.exe+212C32 - C6 81 0AB60000 FF - mov byte ptr [rcx+0000B60A],-01
    dmc3.exe+212C39 - C6 81 11B60000 FF - mov byte ptr [rcx+0000B611],-01
    dmc3.exe+212C40 - C6 81 14B60000 FF - mov byte ptr [rcx+0000B614],-01
    dmc3.exe+212C47 - C6 81 19B60000 FF - mov byte ptr [rcx+0000B619],-01
    dmc3.exe+212C4E - C6 81 1EB60000 FF - mov byte ptr [rcx+0000B61E],-01
    */

    UpdateModel(actorData);

    // Log("reach here 8");

    func_1EF040(actorData, 0);

    // Log("reach here 9");

    func_1EEF80(actorData);

    // Log("reach here 10");

    func_1EF040(actorData, 3);

    // Log("reach here 11");

    if (actorData.sparda) {
        UpdateDevilModel(actorData, DEVIL::SPARDA, 0);
    } else {
        old_for_all(uint8, index, 5) {
            UpdateDevilModel(actorData, (DEVIL::REBELLION + index), index);
        }
    }

    // func_2EE060(actorData.inputHistory, 60);
    // /*
    // dmc3.exe+2134C6 - 48 8D 8E 10640000 - lea rcx,[rsi+00006410]
    // dmc3.exe+2134CD - BA 3C000000       - mov edx,0000003C
    // dmc3.exe+2134D2 - E8 89AB0D00       - call dmc3.exe+2EE060
    // */

    // func_2C6150(actorData.var_6458, 0x49000, -2);
    // /*
    // dmc3.exe+214B37 - 48 8D 8E 58640000 - lea rcx,[rsi+00006458]
    // dmc3.exe+214B3E - BA 00900400       - mov edx,00049000
    // dmc3.exe+214B43 - 41 B8 FEFFFFFF    - mov r8d,FFFFFFFE
    // dmc3.exe+214B49 - E8 02160B00       - call dmc3.exe+2C6150
    // */

    actorData.actionData[0] = *reinterpret_cast<byte8**>(appBaseAddr + 0x590598);
    actorData.actionData[1] = *reinterpret_cast<byte8**>(appBaseAddr + 0x58A2A0);
    actorData.actionData[2] = (appBaseAddr + 0x5905B0);
    actorData.actionData[3] = File_staticFiles[pl000][9]; // Character Settings 1
    actorData.actionData[4] = File_staticFiles[pl000][10];
    actorData.actionData[5] = File_staticFiles[pl000][11]; // Character Settings 3
    /*
    dmc3.exe+214B50 - 48 8B 05 41BA3700 - mov rax,[dmc3.exe+590598]
    dmc3.exe+214B5E - 48 89 86 D03D0000 - mov [rsi+00003DD0],rax

    dmc3.exe+214B65 - 48 8B 05 34573700 - mov rax,[dmc3.exe+58A2A0]
    dmc3.exe+214B6C - 48 89 86 D83D0000 - mov [rsi+00003DD8],rax

    dmc3.exe+214B73 - 48 8D 05 36BA3700 - lea rax,[dmc3.exe+5905B0]
    dmc3.exe+214B7A - 48 89 86 E03D0000 - mov [rsi+00003DE0],rax

    dmc3.exe+212C27 - 45 8D 4F 09       - lea r9d,[r15+09]
    dmc3.exe+212C5C - E8 5F56FAFF       - call __GET_FILE__
    dmc3.exe+212C6C - 48 89 86 E83D0000 - mov [rsi+00003DE8],rax

    dmc3.exe+212C66 - 45 8D 4F 0A       - lea r9d,[r15+0A]
    dmc3.exe+212C7A - E8 4156FAFF       - call __GET_FILE__
    dmc3.exe+212C8A - 48 89 86 F03D0000 - mov [rsi+00003DF0],rax

    dmc3.exe+212C84 - 45 8D 4F 0B       - lea r9d,[r15+0B]
    dmc3.exe+212C98 - E8 2356FAFF       - call __GET_FILE__
    dmc3.exe+212CA0 - 48 89 86 F83D0000 - mov [rsi+00003DF8],rax
    */

    func_2EE3D0(actorData.var_3C50);
    /*
    dmc3.exe+214B57 - 48 8D 8E 503C0000 - lea rcx,[rsi+00003C50]
    dmc3.exe+214B81 - E8 4A980D00       - call dmc3.exe+2EE3D0
    */

    func_1FAF40(actorData);
}

void ToggleNoDevilForm(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Use activeModelIndexMirror instead activeModelIndex.

    // Motion
    {
        auto addr             = (appBaseAddr + 0x1F5397);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+1F5397 - 44 39 B3 6C3E0000 - cmp [rbx+00003E6C],r14d
        dmc3.exe+1F539E - 75 08             - jne dmc3.exe+1F53A8
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            Write<uint32>((addr + 3), offsetof(PlayerActorData, activeModelIndexMirror));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Aura
    {
        auto addr             = (appBaseAddr + 0x90B60);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+90B60 - 49 63 86 6C3E0000    - movsxd  rax,dword ptr [r14+00003E6C]
        dmc3.exe+90B67 - 41 8B 8C 86 743E0000 - mov ecx,[r14+rax*4+00003E74]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            Write<uint32>((addr + 3), offsetof(PlayerActorData, activeModelIndexMirror));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

template <typename T> void UpdateForm(T& actorData) {
    DebugLogFunction(actorData.operator byte8*());

    actorData.queuedModelIndex       = 0;
    actorData.activeModelIndexMirror = 0;
    actorData.airRaid                = 0;

    if (actorData.newIsClone) {

        auto weapon                      = (WEAPON::REBELLION);
        actorData.queuedModelIndex       = (1 + weapon);
        actorData.activeModelIndexMirror = (1 + weapon);
        actorData.activeDevil            = static_cast<uint32>(weaponDevilIds[weapon]);
        actorData.airRaid                = 1;
    }

    if (actorData.devil) {
        if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
            if (actorData.sparda) {
                actorData.queuedModelIndex       = 1;
                actorData.activeModelIndexMirror = 1;
                actorData.activeDevil            = DEVIL::SPARDA;
                actorData.airRaid                = 0;

                if (activeConfig.noDevilForm) {
                    actorData.queuedModelIndex = 0;
                }
            } else {
                auto weapon = (WEAPON::REBELLION + actorData.meleeWeaponIndex);
                if (weapon > WEAPON::BEOWULF_DANTE) {
                    weapon = WEAPON::REBELLION;
                }

                actorData.queuedModelIndex       = (1 + weapon);
                actorData.activeModelIndexMirror = (1 + weapon);
                actorData.activeDevil            = static_cast<uint32>(weaponDevilIds[weapon]);
                actorData.airRaid                = 0;

                if (activeConfig.noDevilForm) {
                    actorData.queuedModelIndex = 0;
                }

                HeadflipAnimation_1F97F0(actorData, true);
            }
        } else if constexpr (TypeMatch<T, PlayerActorDataVergil>::value) {
            if (actorData.neroAngelo) {
                actorData.queuedModelIndex       = 1;
                actorData.activeModelIndexMirror = 1;
                actorData.activeDevil            = DEVIL::NERO_ANGELO;
                actorData.airRaid                = 0;

                if (activeConfig.noDevilForm) {
                    actorData.queuedModelIndex = 0;
                }
            } else {
                auto weapon = (WEAPON::YAMATO_VERGIL + actorData.queuedMeleeWeaponIndex);
                if ((weapon < WEAPON::YAMATO_VERGIL) || (weapon > WEAPON::YAMATO_FORCE_EDGE)) {
                    weapon = WEAPON::YAMATO_VERGIL;
                }

                actorData.queuedModelIndex       = (weapon == WEAPON::BEOWULF_VERGIL) ? 2 : 1;
                actorData.activeModelIndexMirror = (weapon == WEAPON::BEOWULF_VERGIL) ? 2 : 1;
                actorData.activeDevil            = static_cast<uint32>(weaponDevilIds[weapon]);
                actorData.airRaid                = 0;

                if (activeConfig.noDevilForm) {
                    actorData.queuedModelIndex = 0;
                }

                HeadflipAnimation_1F97F0(actorData, true);
            }
        }
    }
}

// template <typename T>
// void InitStyle(T & actorData)
// {
// 	if constexpr (TypeMatch<T, PlayerActorDataDante>::value)
// 	{
// 		actorData.style = STYLE::TRICKSTER;
// 	}
// 	else if constexpr (TypeMatch<T, PlayerActorDataBob>::value)
// 	{
// 		actorData.style = STYLE::DARK_SLAYER;
// 	}
// 	else if constexpr (TypeMatch<T, PlayerActorDataVergil>::value)
// 	{
// 		actorData.style = STYLE::DARK_SLAYER;
// 	}
// }

// @Update
template <typename T> void InitWeapons(T& actorData) {
    SetMemory((reinterpret_cast<byte8*>(&actorData) + offsetof(PlayerActorDataVergil, activeMeleeWeaponIndex)), 0,
        (offsetof(PlayerActorDataVergil, styleData) - offsetof(PlayerActorDataVergil, activeMeleeWeaponIndex)));

    // @Research: Suspicious.
    SetMemory(actorData.newWeapons, WEAPON::VOID, sizeof(actorData.newWeapons));
    SetMemory(actorData.newWeaponStatus, WEAPON_STATUS::DISABLED, sizeof(actorData.newWeaponStatus));

    constexpr uint8 count = (TypeMatch<T, PlayerActorDataDante>::value)    ? WEAPON_COUNT_DANTE
                            : (TypeMatch<T, PlayerActorDataBob>::value)    ? WEAPON_COUNT_BOB
                            : (TypeMatch<T, PlayerActorDataVergil>::value) ? WEAPON_COUNT_VERGIL
                                                                           : 0;

    old_for_all(uint8, index, count) {
        uint8 weapon = (TypeMatch<T, PlayerActorDataDante>::value)    ? (WEAPON::REBELLION + index)
                       : (TypeMatch<T, PlayerActorDataBob>::value)    ? (WEAPON::YAMATO_BOB + index)
                       : (TypeMatch<T, PlayerActorDataVergil>::value) ? (WEAPON::YAMATO_VERGIL + index)
                                                                      : 0;

        actorData.newWeapons[index]        = weapon;
        actorData.newWeaponDataAddr[index] = RegisterWeapon[weapon](actorData, weapon);
        actorData.newWeaponStatus[index]   = WEAPON_STATUS::READY;
    }

    if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
        actorData.meleeWeaponIndex  = 0;
        actorData.rangedWeaponIndex = 5;
    } else if constexpr (TypeMatch<T, PlayerActorDataBob>::value) {
        actorData.meleeWeaponIndex = 0;
    } else if constexpr (TypeMatch<T, PlayerActorDataVergil>::value) {
        actorData.activeMeleeWeaponIndex = 0;
        actorData.queuedMeleeWeaponIndex = 0;

        if (actorData.neroAngelo) {
            actorData.newWeaponDataAddr[3] = func_22CF00(actorData, 0);
        }
    }
}

auto GetStyle(CharacterData& characterData) {
    auto& styleIndex = characterData.styleIndices[characterData.styleButtonIndex];

    return characterData.styles[characterData.styleButtonIndex][styleIndex];
}

template <typename T> auto GetStyle(T& actorData) {
    auto& characterData = GetCharacterData(actorData);

    return GetStyle(characterData);
}

template <typename T> auto GetMeleeWeapon(T& actorData) {
    auto& characterData = GetCharacterData(actorData);

    return characterData.meleeWeapons[characterData.meleeWeaponIndex];
}

template <typename T> auto GetRangedWeapon(T& actorData) {
    auto& characterData = GetCharacterData(actorData);

    return characterData.rangedWeapons[characterData.rangedWeaponIndex];
}

bool IsActiveActor(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return false;
    }

    auto& playerData         = GetPlayerData(0);
    auto& activeNewActorData = GetNewActorData(0, playerData.activeCharacterIndex, ENTITY::MAIN);

    auto activeActorBaseAddr = activeNewActorData.baseAddr;
    if (!activeActorBaseAddr) {
        return false;
    }

    return (actorBaseAddr == activeActorBaseAddr);
}

template <typename T> void UpdateStyle(T& actorData) {
    DebugLogFunction(actorData.operator byte8*());


    //actorData.style = GetStyle(actorData);

    ExpConfig::UpdatePlayerActorExp(actorData);
}

template <typename T> void UpdateMeleeWeapon(T& actorData) {
    DebugLogFunction(actorData.operator byte8*());

    auto& characterData = GetCharacterData(actorData);

    if (characterData.meleeWeaponIndex >= characterData.meleeWeaponCount) {
        characterData.meleeWeaponIndex = 0;
    }

    auto weapon = GetMeleeWeapon(actorData);

    if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
        if (IsDanteMeleeWeapon(weapon)) {
            actorData.meleeWeaponIndex = weapon;
        }
    } else if constexpr (TypeMatch<T, PlayerActorDataVergil>::value) {
        if (IsVergilMeleeWeapon(weapon)) {
            actorData.queuedMeleeWeaponIndex = (weapon - WEAPON::YAMATO_VERGIL);
        }
    }
}

template <typename T> void UpdateRangedWeapon(T& actorData) {
    DebugLogFunction(actorData.operator byte8*());

    auto& characterData = GetCharacterData(actorData);

    if (characterData.rangedWeaponIndex >= characterData.rangedWeaponCount) {
        characterData.rangedWeaponIndex = 0;
    }

    auto weapon = GetRangedWeapon(actorData);

    if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
        if (IsDanteRangedWeapon(weapon)) {
            actorData.rangedWeaponIndex = weapon;
        }
    }
}

template <typename T> void UpdateWeapons(T& actorData) {
    DebugLogFunction(actorData.operator byte8*());

    UpdateMeleeWeapon(actorData);
    UpdateRangedWeapon(actorData);
}

template <typename T> byte8* CreatePlayerActor(uint8 playerIndex, uint8 characterIndex, uint8 entityIndex, bool arkham2Actor = false) {

    auto& playerData    = GetPlayerData(playerIndex);
    auto& characterData = GetCharacterData(playerIndex, characterIndex, entityIndex);

    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

    auto name_3850 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
    if (!name_3850) {
        return 0;
    }
    auto& queuedMissionActorData = *reinterpret_cast<QueuedMissionActorData*>(name_3850 + 0xC0);
    auto& activeMissionActorData = *reinterpret_cast<ActiveMissionActorData*>(name_3850 + 0x16C);

	auto& selectedCharacter = characterData.character;
	if (arkham2Actor) {
        if (arkhamFightData.dantePartner) {
            selectedCharacter = (uint8)CHARACTER::DANTE;
        }
        else {
            selectedCharacter = (uint8)CHARACTER::VERGIL;
        }
		
	}

    //auto actorBaseAddr = CreatePlayerCharFunc(selectedCharacter, 0, false);
    // The actor id stays 0: the engine uses it as the player-actor pool index for
    // lock-on and only vanilla's own Doppelganger populates slot 1.
    // With Adv. Doppelganger off the clone is a real vanilla clone (isClone = 1), so the engine applies
    // every clone restriction and clone animation it has (see CPlIsClone_sub_1401F78B0).
    bool vanillaDoppelgangerClone = (entityIndex == ENTITY::CLONE) && !arkham2Actor &&
                                    (selectedCharacter == CHARACTER::DANTE) &&
                                    !activeCrimsonGameplay.Gameplay.Dante.advDoppelganger;
    auto actorBaseAddr = CreatePlayerCharFunc_1DE820(selectedCharacter, 0, vanillaDoppelgangerClone);
    if (!actorBaseAddr) {
        return 0;
    }
    auto& actorData = *reinterpret_cast<T*>(actorBaseAddr);

 

    UpdateFileData(actorData);

    InitActor(actorData, activeMissionActorData);

    actorData.shadow     = 1;
    actorData.lastShadow = 1;
    auto selectedCostume = (characterData.ignoreCostume) ? sessionData.costume : characterData.costume;

    if (selectedCharacter == CHARACTER::DANTE &&
        (activeConfig.costumeRespectsProgression == 1 || activeConfig.costumeRespectsProgression == 2) && selectedCostume == 0) {

        if (sessionData.mission == 1) {
            actorData.costume = 1;
        } else if (sessionData.mission >= 2 && sessionData.mission <= 6) {
            actorData.costume = 0;
        } else if (sessionData.mission >= 8) {
            actorData.costume = 2;
        }
    } else if (selectedCharacter == CHARACTER::VERGIL && (activeConfig.costumeRespectsProgression == 2) && selectedCostume == 0) {

        if (sessionData.mission == 1) {
            actorData.costume = 1;
        } else {
			actorData.costume = 0;
        }

    } else {
        actorData.costume = selectedCostume;
    }

    // Necessary when for example character is Vergil and session character is Dante.
    // Since Dante has more costumes, the index could go out of range.
    {
        auto character = selectedCharacter;
        if (character >= CHARACTER::MAX) {
            character = 0;
        }

        auto& costumeCount = costumeCounts[character];

        if (actorData.costume >= costumeCount) {
            actorData.costume = 0;
        }
    }

    // @Update
    {
        bool value = false;

        if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
            switch (actorData.costume) {
            case COSTUME::DANTE_DMC1:
            case COSTUME::DANTE_DMC1_NO_COAT:
            case COSTUME::DANTE_SPARDA:
            case COSTUME::DANTE_SPARDA_INFINITE_MAGIC_POINTS: {
                value = true;

                break;
            }
            }
           
            actorData.sparda = (entityIndex == 0) ? value : false;
            characterData.sparda = (entityIndex == 0) ? value : false;
        } else if constexpr (TypeMatch<T, PlayerActorDataVergil>::value) {
            switch (actorData.costume) {
            case COSTUME::VERGIL_NERO_ANGELO:
            case COSTUME::VERGIL_NERO_ANGELO_INFINITE_MAGIC_POINTS: {
                value = true;

                break;
            }
            }

            actorData.neroAngelo = (entityIndex == 0) ? value : false;
            characterData.neloAngelo = (entityIndex == 0) ? value : false;
        }
    }

    UpdateCostumeFileData(actorData);

    actorData.newPlayerIndex         = playerIndex;
    actorData.newCharacterIndex      = characterIndex;
    actorData.newEntityIndex         = entityIndex;
    actorData.newForceFiles          = characterData.forceFiles;
    actorData.newForceFilesCharacter = characterData.forceFilesCharacter;
    actorData.newForceFilesCostume   = characterData.forceFilesCostume;
    actorData.newGamepad             = arkham2Actor? 0 : playerIndex;

    if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
        UpdateActorDante(actorData);
    } else {
        UpdateActor(actorData);
    }

    if (entityIndex == ENTITY::MAIN) {
        func_2EE060(actorData.inputHistory, 60);
        /*
        dmc3.exe+2134C6 - 48 8D 8E 10640000 - lea rcx,[rsi+00006410]
        dmc3.exe+2134CD - BA 3C000000       - mov edx,0000003C
        dmc3.exe+2134D2 - E8 89AB0D00       - call dmc3.exe+2EE060
        */

        func_2C6150(actorData.var_6458, 0x49000, -2);
        /*
        dmc3.exe+214B37 - 48 8D 8E 58640000 - lea rcx,[rsi+00006458]
        dmc3.exe+214B3E - BA 00900400       - mov edx,00049000
        dmc3.exe+214B43 - 41 B8 FEFFFFFF    - mov r8d,FFFFFFFE
        dmc3.exe+214B49 - E8 02160B00       - call dmc3.exe+2C6150
        */
    }

    UpdateMotionArchives(actorData);

    UpdateStyle(actorData);

    if ((playerIndex == 0) && (characterIndex == playerData.activeCharacterIndex) && (entityIndex == ENTITY::MAIN)) {
        HUD_UpdateStyleIcon(actorData.style, selectedCharacter);
        HUD_UpdateHPBar(selectedCharacter);
        HUD_UpdateLockOn(selectedCharacter);
        HUD_UpdateDevilTriggerGauge(selectedCharacter);
        HUD_UpdateDevilTriggerLightning(selectedCharacter);
        HUD_UpdateDevilTriggerExplosion(selectedCharacter);
    }

    InitWeapons(actorData);

    UpdateWeapons(actorData);

    ExpConfig::UpdatePlayerActorExp(actorData);

    if (entityIndex == ENTITY::CLONE) {
        actorData.newIsClone = true;
    }

    func_1DFC20(actorData);

    g_playerActorBaseAddrs.Push(actorBaseAddr);

    CommissionActor(actorData);


    return actorBaseAddr;
}

byte8* SpawnActor(uint8 playerIndex, uint8 characterIndex, uint8 entityIndex, bool arkham2Actor = false) {
    byte8* actorBaseAddr = 0;

    auto& characterData = GetCharacterData(playerIndex, characterIndex, entityIndex);
    auto& newActorData  = GetNewActorData(playerIndex, characterIndex, entityIndex);
    auto pool_10371 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
    auto& eventData = *reinterpret_cast<EventData*>(pool_10371[8]);

    Log("SpawnActor %u %u %u", playerIndex, characterIndex, entityIndex);
    Log("character %u", characterData.character);

    if (arkham2Actor) {
        if (arkhamFightData.dantePartner) {
            characterData.rangedWeaponCount = 3;
            characterData.meleeWeaponCount = 3;
            
            characterData.rangedWeapons[0] = WEAPON::EBONY_IVORY;
            characterData.rangedWeapons[1] = WEAPON::SHOTGUN;
            characterData.rangedWeapons[2] = WEAPON::KALINA_ANN;
            
            characterData.meleeWeapons[0] = WEAPON::REBELLION;
            characterData.meleeWeapons[1] = WEAPON::BEOWULF_DANTE;
            characterData.meleeWeapons[2] = WEAPON::AGNI_RUDRA;

            actorBaseAddr = CreatePlayerActor<PlayerActorDataDante>(playerIndex, characterIndex, entityIndex, true);

        }
        else {
            characterData.rangedWeaponCount = 1;
            characterData.rangedWeapons[0] = WEAPON::REBELLION;
            characterData.meleeWeaponCount = 2;

            characterData.meleeWeapons[0] = WEAPON::YAMATO_VERGIL;
            characterData.meleeWeapons[1] = WEAPON::BEOWULF_VERGIL;
            actorBaseAddr = CreatePlayerActor<PlayerActorDataVergil>(playerIndex, characterIndex, entityIndex, true);

        }
        
        
    } else {
		switch (characterData.character) {
		case CHARACTER::DANTE:
		{
			actorBaseAddr = CreatePlayerActor<PlayerActorDataDante>(playerIndex, characterIndex, entityIndex);

			break;
		}
		case CHARACTER::BOB:
		{
			actorBaseAddr = CreatePlayerActor<PlayerActorDataBob>(playerIndex, characterIndex, entityIndex);

			break;
		}
		case CHARACTER::LADY:
		{
			actorBaseAddr = CreatePlayerActor<PlayerActorDataLady>(playerIndex, characterIndex, entityIndex);

			break;
		}
		case CHARACTER::VERGIL:
		{
			actorBaseAddr = CreatePlayerActor<PlayerActorDataVergil>(playerIndex, characterIndex, entityIndex);

			break;
		}
		case CHARACTER::BOSS_LADY:
		{
			[&]() {
				auto pool_4034 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
				if (!pool_4034 || !pool_4034[3]) {
					return;
				}
				auto mainActorBaseAddr = pool_4034[3];
				auto& mainActorData = *reinterpret_cast<PlayerActorData*>(mainActorBaseAddr);

				CreateEnemyActorData data = {};

				data.enemy = ENEMY::LADY;
				data.position = mainActorData.position;
				data.rotation = mainActorData.rotation;

				actorBaseAddr = CreateEnemyActor(data, CreateEnemyActorFlags_Reset);
				}();

			break;
		}
		case CHARACTER::BOSS_VERGIL:
		{
			[&]() {
				auto pool_4051 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
				if (!pool_4051 || !pool_4051[3]) {
					return;
				}
				auto mainActorBaseAddr = pool_4051[3];
				auto& mainActorData = *reinterpret_cast<PlayerActorData*>(mainActorBaseAddr);

				CreateEnemyActorData data = {};

				data.enemy = ENEMY::VERGIL;
				data.variant = 2;
				data.position = mainActorData.position;
				data.rotation = mainActorData.rotation;

				actorBaseAddr = CreateEnemyActor(data, CreateEnemyActorFlags_Reset);
				}();

			break;
		}
		}
    }
    
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    newActorData.baseAddr = actorBaseAddr;
    auto newPlayerIndex = actorData.newPlayerIndex;
	if (!g_playerActorBaseAddrs[0]) {
		return newActorData.baseAddr;
	}
	auto& vanillaActorData = *reinterpret_cast<PlayerActorData*>(g_playerActorBaseAddrs[0]);

    if (actorData.character == CHARACTER::DANTE || actorData.character == CHARACTER::VERGIL) {
        // Pass data to the new actor from UpdateCrimsonPlayerData 
        if (eventData.event != EVENT::DEATH) {
            actorData.hitPoints = crimsonPlayer[newPlayerIndex].hitPoints;
			actorData.maxHitPoints = crimsonPlayer[newPlayerIndex].maxHitPoints;
			actorData.maxMagicPoints = crimsonPlayer[newPlayerIndex].maxMagicPoints;
			actorData.magicPoints = crimsonPlayer[newPlayerIndex].magicPoints;
        }

        if (actorData.character == CHARACTER::DANTE) {
            actorData.style = crimsonPlayer[playerIndex].style;
        }

		HeldStyleExpData& heldStyleExpData = (actorData.character == CHARACTER::DANTE)
			? heldStyleExpDataDante
			: heldStyleExpDataVergil;
        ExpConfig::ExpData& expData = (actorData.character == CHARACTER::DANTE)
            ? ExpConfig::missionExpDataDante
            : ExpConfig::missionExpDataVergil;

        actorData.styleLevel = heldStyleExpData.missionStyleLevels[actorData.style];
        actorData.styleExpPoints = expData.styleExpPoints[actorData.style];
        
        actorData.royalguardReleaseDamage = crimsonPlayer[newPlayerIndex].royalguardReleaseDamage;
        actorData.dtExplosionCharge = crimsonPlayer[newPlayerIndex].dtExplosionCharge;
        crimsonPlayer[newPlayerIndex].vergilDoppelganger.drainStart = false; // very important to ensure drainTimer doesn't stay on when respawning

        actorData.styleData.rank = vanillaActorData.styleData.rank;
        actorData.styleData.meter = vanillaActorData.styleData.meter;
        actorData.styleData.quotient = vanillaActorData.styleData.quotient;
        actorData.styleData.dividend = vanillaActorData.styleData.dividend;
        actorData.styleData.divisor = vanillaActorData.styleData.divisor;
    }

    // Ensure HUD values (including style EXP) reflect the newly spawned actor immediately.
    if (actorData.newEntityIndex == ENTITY::MAIN) {
        UpdateStyle(actorData);
        // Only the active character owns the HUD, otherwise an inactive Vergil spawning after Dante leaves his Dark Slayer icon up
        if (playerIndex == 0 && characterIndex == GetPlayerData(playerIndex).activeCharacterIndex) {
            HUD_UpdateStyleIcon(actorData.style, actorData.character, CrimsonDarkslayer::IsActive(actorData));
            HUD_UpdateHPBar(actorData.character);
            HUD_UpdateLockOn(actorData.character);
            HUD_UpdateDevilTriggerGauge(actorData.character);
            HUD_UpdateDevilTriggerLightning(actorData.character);
            HUD_UpdateDevilTriggerExplosion(actorData.character);
        }
    }

    return actorBaseAddr;
}

void SpawnActors() {
    LogFunction();
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	auto pool_328 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_328 || !pool_328[8]) {
        return;
	}
	auto& eventData = *reinterpret_cast<EventData*>(pool_328[8]);
	auto pool_19337 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E30);
	if (!pool_19337 || !pool_19337[1]) {
		return;
	}
    auto eventFlags = reinterpret_cast<byte32*>(pool_19337[1]);

    auto pool_19326 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
    if (!pool_19326 || !pool_19326[12]) {
        return;
    }
    auto& nextEventData = *reinterpret_cast<NextEventData*>(pool_19326[12]);

    old_for_all(uint8, playerIndex, activeConfig.Actor.playerCount) {
        auto& playerData = GetPlayerData(playerIndex);

        if (playerData.characterIndex >= playerData.getCharacterCount()) {
            playerData.characterIndex = 0;
        }

        playerData.activeCharacterIndex = playerData.lastCharacterIndex = playerData.characterIndex;

        old_for_all(uint8, characterIndex, playerData.getCharacterCount()) {
            auto actorBaseAddr = SpawnActor(playerIndex, characterIndex, ENTITY::MAIN);

            if (!actorBaseAddr) {
                Log("SpawnActor failed.");

                return;
            }
            auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
            

            if((sessionData.mission == 18) && (nextEventData.room == 403))
                actorData.mode = ACTOR_MODE::MISSION_18;
            // Commission Enemy Actor

            auto& characterData = GetCharacterData(playerIndex, characterIndex, ENTITY::MAIN);
            auto& newActorData  = GetNewActorData(playerIndex, characterIndex, ENTITY::MAIN);

            if ((characterData.character == CHARACTER::BOSS_LADY) || (characterData.character == CHARACTER::BOSS_VERGIL)) {
                ToggleActor(characterData, newActorData, (playerData.activeCharacterIndex == characterIndex) ? true : false);

                continue;
            }

            bool vanillaDoppelganger = (characterData.character == CHARACTER::DANTE) &&
                !activeCrimsonGameplay.Gameplay.Dante.advDoppelganger;
            if (vanillaDoppelganger) {
                // Vanilla's Doppelganger is a plain Dante that shares the main's loadout; it has no
                // loadout of its own, so the CCS Doppelganger tab is ignored.
                auto& cloneCharacterData         = GetCharacterData(playerIndex, characterIndex, ENTITY::CLONE);
                CharacterData savedCharacterData = cloneCharacterData;
                cloneCharacterData               = characterData;
                actorData.cloneActorBaseAddr = SpawnActor(playerIndex, characterIndex, ENTITY::CLONE);
                cloneCharacterData           = savedCharacterData;
            } else {
                actorData.cloneActorBaseAddr = SpawnActor(playerIndex, characterIndex, ENTITY::CLONE);
            }
        }
    }

    // CCS Arkham 2 Actor
    if (activeConfig.Actor.playerCount == 1 &&
        arkhamFightData.fightActive) {
        auto actorBaseAddr = SpawnActor(1, 0, ENTITY::MAIN, true);
		if (!actorBaseAddr) {
			Log("SpawnActor failed.");

			return;
		}
        auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
        actorData.cloneActorBaseAddr = SpawnActor(1, 0, ENTITY::CLONE);
		//activeConfig.Actor.playerCount = 2;
    }

    // Set playerCount to 1 back
   // if (activeConfig.Actor.playerCount == 2 &&
   //     queuedConfig.Actor.playerCount == 1 &&
	//	eventData.room != ROOM::UNSACRED_HELLGATE_2) {
    //    activeConfig.Actor.playerCount = 1;
    //}

}

#pragma endregion

#pragma region Controllers

void ResetMotionStateLegacy(byte8* actorBaseAddr) {
    // Old ddmk's RemoveBusyFlagController, we will keep on Cheats&DebugSection for legacy keeping reasons.
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

    if (!activeCrimsonGameplay.Cheats.Misc.resetMotionState) {
        return;
    }

    auto playerIndex = actorData.newPlayerIndex;
    if (playerIndex >= PLAYER_COUNT) {
        playerIndex = 0;
    }

    auto characterIndex = actorData.newCharacterIndex;
    if (characterIndex >= CHARACTER_COUNT) {
        characterIndex = 0;
    }

    auto entityIndex = actorData.newEntityIndex;
    if (entityIndex >= ENTITY_COUNT) {
        entityIndex = 0;
    }

    auto& playerData = GetPlayerData(playerIndex);

    auto& gamepad = GetGamepad(actorData.newGamepad);

    static bool executes[PLAYER_COUNT][CHARACTER_COUNT][ENTITY_COUNT][4] = {};

    old_for_all(uint8, buttonIndex, 4) {
        auto& execute = executes[playerIndex][characterIndex][entityIndex][buttonIndex];

        auto& button = playerData.removeBusyFlagButtons[buttonIndex];

        if (gamepad.buttons[0] & button) {
            if (execute) {
                execute = false;

                actorData.state &= ~STATE::BUSY;

                //DebugLog("%u %X %llX", buttonIndex, button, actorData.baseAddr);
            }
        } else {
            execute = true;
        }
    }
}

// @Update
void ActivateDevil(PlayerActorData& actorData, bool playSFX) {
    switch (actorData.character) {
    case CHARACTER::DANTE: {
        auto& actorData2 = *reinterpret_cast<PlayerActorDataDante*>(&actorData);
        UpdateForm(actorData2);
        break;
    }
    case CHARACTER::VERGIL: {
        auto& actorData2 = *reinterpret_cast<PlayerActorDataVergil*>(&actorData);
        UpdateForm(actorData2);
        break;
    }
    }

    if (!actorData.newIsClone) {
        DevilFluxVFX_1F94D0(actorData, DEVIL_FLUX::START);
    }

    if (playSFX) {
        CrimsonSDL::PlayDevilTriggerIn(actorData.newPlayerIndex);
    }

    //VIBRATE
    if (activeCrimsonConfig.VFX.dtActivationVibration) {
        CrimsonSDL::VibrateController(actorData.newPlayerIndex, 0, 0x2222, 300);
    }
    // PlayDevilTriggerLoop();
}

void DeactivateDevil(PlayerActorData& actorData, bool playSFX = true) {
    switch (actorData.character) {
    case CHARACTER::DANTE: {
        auto& actorData2 = *reinterpret_cast<PlayerActorDataDante*>(&actorData);
        UpdateForm(actorData2);
        break;
    }
    case CHARACTER::VERGIL: {
        auto& actorData2 = *reinterpret_cast<PlayerActorDataVergil*>(&actorData);
        UpdateForm(actorData2);
        break;
    }
    }

    DevilFluxVFX_1F94D0(actorData, DEVIL_FLUX::END);

    if (playSFX) {
        CrimsonSDL::PlayDevilTriggerOut(actorData.newPlayerIndex);
    }

    CrimsonSDL::VibrateController(actorData.newPlayerIndex, 0, 0x1111, 300);
    // StopDevilTriggerLoop();
}

void DeactivateDevilHaywire(PlayerActorData& actorData) {
    switch (actorData.character) {
    case CHARACTER::DANTE:
    {
        auto& actorData2 = *reinterpret_cast<PlayerActorDataDante*>(&actorData);
        UpdateForm(actorData2);
        break;
    }
    case CHARACTER::VERGIL:
    {
        auto& actorData2 = *reinterpret_cast<PlayerActorDataVergil*>(&actorData);
        UpdateForm(actorData2);
        break;
    }
    }
}

// CPlSetModelEffectMode_sub_1401FCB10: mode 6 is the dark overlay vanilla puts on its clone, coloured by
// the VFX Colors "Doppelganger" entry (read at dmc3.exe+1FCD73); mode 7 clears it. UpdatePlayerActorInput
// only asks for 6 on a real clone (isClone), so the CCS clone is switched over to it.
static uint32 g_doppelgangerOverlayColor[PLAYER_COUNT][CHARACTER_COUNT] = {};

// Dante's clone follows Adv. Doppelganger, Vergil's follows Mirage Trigger.
static bool IsDoppelgangerOverlayEnabled(uint8 character) {
    if (character == CHARACTER::DANTE) {
        return activeCrimsonGameplay.Gameplay.Dante.advDoppelganger;
    }
    if (character == CHARACTER::VERGIL) {
        return activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger;
    }
    return false;
}

static bool IsDoppelgangerOverlayClone(const PlayerActorData& actorData) {
    return actorData.newIsClone && actorData.newEntityIndex == ENTITY::CLONE &&
           actorData.newPlayerIndex < PLAYER_COUNT && actorData.newCharacterIndex < CHARACTER_COUNT &&
           IsDoppelgangerOverlayEnabled(actorData.character);
}

static uint32 GetDoppelgangerOverlayColor(uint8 character) {
    return (character == CHARACTER::VERGIL) ? *reinterpret_cast<uint32*>(activeCrimsonConfig.Color.Doppelganger.vergilClone)
                                            : *reinterpret_cast<uint32*>(activeCrimsonConfig.Color.Doppelganger.clone);
}

// Replaces the constant mode 6 stores at dmc3.exe+1FCD73 (actor+0x3A28, the overlay colour), so each
// character's clone takes its own entry from the VFX Colors tab.
void SetCloneOverlayColor(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    actorData.color = GetDoppelgangerOverlayColor(actorData.character);
}

static void ApplyDoppelgangerOverlay(PlayerActorData& cloneActorData) {
    CrimsonReversedCalls::CPlSetModelEffectMode_sub_1401FCB10(cloneActorData, 6, 0, 0.0f);

    if (cloneActorData.newPlayerIndex < PLAYER_COUNT && cloneActorData.newCharacterIndex < CHARACTER_COUNT) {
        g_doppelgangerOverlayColor[cloneActorData.newPlayerIndex][cloneActorData.newCharacterIndex] =
            GetDoppelgangerOverlayColor(cloneActorData.character);
    }
}

static uint64 SetModelEffectModeWrapper(byte8* actorBaseAddr, uint32 mode, int32 color, float param) {
    bool overlayClone = false;
    if (mode == 7 && actorBaseAddr && activeConfig.Actor.enable) {
        auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
        if (IsDoppelgangerOverlayClone(actorData)) {
            mode         = 6;
            overlayClone = true;
        }
    }

    auto result = CrimsonReversedCalls::CPlSetModelEffectMode_sub_1401FCB10(actorBaseAddr, mode, color, param);

    if (overlayClone) {
        auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
        g_doppelgangerOverlayColor[actorData.newPlayerIndex][actorData.newCharacterIndex] =
            GetDoppelgangerOverlayColor(actorData.character);
    }

    return result;
}

void ApplyHitModelEffect(byte8* actorBaseAddr, uint32 mode, int32 color, float param) {
    if (actorBaseAddr && activeConfig.Actor.enable) {
        const auto& actorData = *reinterpret_cast<const PlayerActorData*>(actorBaseAddr);
        if ((actorData.modelEffectMode == 6 && IsDoppelgangerOverlayClone(actorData)) ||
            CrimsonFX::HasActiveStyleSwitchOverlay(actorData)) {
            return;
        }
    }

    SetModelEffectModeWrapper(actorBaseAddr, mode, color, param);
}

void ActivateDoppelganger(PlayerActorData& actorData) {
    LogFunction(actorData.operator byte8*());

    if (!actorData.cloneActorBaseAddr) {
        return;
    }
    auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr);

    SetMemory(actorData.var_6438, 0, (actorData.var_6440 * 46));
    CrimsonHighFPSFixes::DoppelgangerInputHistoryReset(actorData.inputHistory);
    /*
    dmc3.exe+1E9222 - 33 D2             - xor edx,edx
    dmc3.exe+1E92A3 - 48 63 87 40640000 - movsxd rax,dword ptr [rdi+00006440]
    dmc3.exe+1E92AA - 48 8B 8F 38640000 - mov rcx,[rdi+00006438]
    dmc3.exe+1E92B1 - 4C 6B C0 2E       - imul r8,rax,2E
    dmc3.exe+1E92B5 - E8 30D91500       - call dmc3.exe+346BEA
    */

    if (actorData.character == CHARACTER::DANTE && actorData.newEntityIndex == ENTITY::MAIN &&
        activeCrimsonGameplay.Gameplay.Dante.advDoppelganger && activeConfig.Actor.enable && !activeConfig.Arcade.enable) {
        actorData.cloneRate = ExpConfig::GetDanteDoppelgangerDelay(actorData.newPlayerIndex);
    } else if ((!activeCrimsonGameplay.Gameplay.Dante.advDoppelganger &&
        !activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger) || actorData.cloneRate > 2) {
        actorData.cloneRate = 0;
    }
    if (cloneActorData.character == CHARACTER::DANTE) {
        const bool advancedDoppelganger = activeCrimsonGameplay.Gameplay.Dante.advDoppelganger && activeConfig.Actor.enable;
        if (!advancedDoppelganger || actorData.character == CHARACTER::DANTE) {
            cloneActorData.meleeWeaponIndex = actorData.meleeWeaponIndex;
        }
        cloneActorData.rangedWeaponIndex = actorData.rangedWeaponIndex;
        crimsonPlayer[cloneActorData.newPlayerIndex].lockCloneStyle = false;

        if (advancedDoppelganger) {
            if (actorData.character == CHARACTER::DANTE) {
                auto& cloneCharacterData = GetCharacterData(cloneActorData);
                // Match by weapon, the clone can have a different slot order or not carry it at all.
                for (uint8 slot = 0; slot < cloneCharacterData.meleeWeaponCount && slot < MELEE_WEAPON_COUNT; ++slot) {
                    if (cloneCharacterData.meleeWeapons[slot] == cloneActorData.meleeWeaponIndex) {
                        cloneCharacterData.meleeWeaponIndex = slot;
                        cloneCharacterData.lastMeleeWeaponIndex = slot;
                        break;
                    }
                }
            }
            ApplyDoppelgangerOverlay(cloneActorData);
        }

        // Vanilla: summoning the Doppelganger cancels an active Devil Trigger.
        if (!activeCrimsonGameplay.Gameplay.Dante.advDoppelganger && actorData.devil) {
            actorData.devil   = false;
            actorData.var_3EC4 = *reinterpret_cast<float*>(actorData.actionData[3] + 0x1F0);
            DeactivateDevil(actorData, false);
        }

        // The vanilla clone can't switch styles; it keeps the style it was summoned with.
        if (!activeCrimsonGameplay.Gameplay.Dante.advDoppelganger) {
            cloneActorData.style      = actorData.style;
            cloneActorData.styleLevel = heldStyleExpDataDante.missionStyleLevels[actorData.style];
        }
    } else if (cloneActorData.character == CHARACTER::VERGIL) {
        if (activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger && activeConfig.Actor.enable) {
            ApplyDoppelgangerOverlay(cloneActorData);
        }

        auto& cloneCharacterData = GetCharacterData(cloneActorData);
        cloneCharacterData.meleeWeaponCount = MELEE_WEAPON_COUNT_VERGIL;
        cloneCharacterData.meleeWeapons[0] = WEAPON::YAMATO_VERGIL;
        cloneCharacterData.meleeWeapons[1] = WEAPON::BEOWULF_VERGIL;
        cloneCharacterData.meleeWeapons[2] = WEAPON::YAMATO_FORCE_EDGE;
        cloneCharacterData.meleeWeaponIndex = static_cast<uint8>(actorData.activeMeleeWeaponIndex);

        auto& cloneVergilActorData = *reinterpret_cast<PlayerActorDataVergil*>(actorData.cloneActorBaseAddr);
        UpdateMeleeWeapon(cloneVergilActorData);
        cloneVergilActorData.activeMeleeWeaponIndex = cloneVergilActorData.queuedMeleeWeaponIndex;
    }
    cloneActorData.hitPoints = 20000;
    cloneActorData.dead = 0;


    // ActivateDevil(cloneActorData);
    // cloneActorData.devil = 1;

    HeadflipAnimation_1F97F0(actorData, 0);
    ActivateDoppelgangerFX_1EAE60(actorData, 0);
    /*
    dmc3.exe+1E92D7 - 33 D2       - xor edx,edx
    dmc3.exe+1E92D9 - 48 8B CF    - mov rcx,rdi
    dmc3.exe+1E92DC - E8 7F1B0000 - call dmc3.exe+1EAE60
    */

    ToggleActor(cloneActorData, true);
    cloneActorData.action = 3;
    if (cloneActorData.eventData[0].event == 45 || cloneActorData.eventData[0].event == 43) {
        EndMotion(cloneActorData);
        cloneActorData.action = 4;
    }
    HeadflipAnimation_1F97F0(cloneActorData, 0);
    cloneActorData.dead = 0;
    ActivateDevil(cloneActorData, false);

    // Tried deactivating Nelo Angelo doppel but no luck yet.
//     if (actorData.character == CHARACTER::VERGIL) {
// 		if (actorData.costume == 3 || actorData.costume == 4 || actorData.costume == 6 || actorData.costume == 7) {
//             DeactivateDevil(cloneActorData, false);
//             actorData.neroAngelo = 0;
// 		}
//     }
    
    if (activeCrimsonGameplay.Gameplay.Dante.advDoppelganger) {
        CrimsonSDL::PlayDoppelgangerIn(actorData.newPlayerIndex);
    }
	// Elec Loop VFX on Doppel -- WIP
// 	createEffectBank = 3;
// 	createEffectID = 60;
// 	createEffectBone = 1;
// 	createEffectPlayerAddr = (uint64_t)cloneActorData.baseAddr;
//  CreateEffectDetour();

}

static constexpr uint32 kDoppelgangerInputSnapshotSize = 0x2E;

static void ClearDoppelgangerState(PlayerActorData& actorData, PlayerActorData& cloneActorData) {
    cloneActorData.dead = 0;
    ToggleActor(cloneActorData, false);
    EndMotion(cloneActorData);

    actorData.cloneStatus                    = CLONE_STATUS::IDLE;
    actorData.doppelganger                   = false;
    cloneActorData.doppelganger              = false;
    cloneActorData.cloneIsControlledByPlayer = false;
    SetMemory((reinterpret_cast<byte8*>(&cloneActorData) + offsetof(PlayerActorData, buttons)), 0, kDoppelgangerInputSnapshotSize);

    auto playerIndex = actorData.newPlayerIndex;
    if (playerIndex < PLAYER_COUNT) {
        crimsonPlayer[playerIndex].vergilDoppelganger.drainStart = false;
    }
}

void DeactivateDoppelganger(PlayerActorData& actorData) {
    LogFunction(actorData.operator byte8*());

    // if (!actorData.cloneActorBaseAddr)
    // {
    // 	return;
    // }
    // auto & cloneActorData = *reinterpret_cast<PlayerActorData *>(actorData.cloneActorBaseAddr);

    if (!actorData.cloneActorBaseAddr) {
        return;
    }
    auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr);

    ActivateDoppelgangerFX_1EAE60(actorData, 1);
    /*
    dmc3.exe+1E9339 - B2 01       - mov dl,01
    dmc3.exe+1E9351 - 48 8B CF    - mov rcx,rdi
    dmc3.exe+1E9354 - E8 071B0000 - call dmc3.exe+1EAE60
    */
    //DevilFluxVFX(cloneActorData.baseAddr, DEVIL_FLUX::GLOW_OFF);

    if (cloneActorData.devil && !actorData.devil) {
        //cloneActorData.devil = false;

        //DeactivateDevil(cloneActorData);
    }

    ClearDoppelgangerState(actorData, cloneActorData);

    if (activeCrimsonGameplay.Gameplay.Dante.advDoppelganger) {
        CrimsonSDL::PlayDoppelgangerOut(actorData.newPlayerIndex);
    }
}

static void DeactivateDoppelgangerManual(PlayerActorData& actorData) {
    if (!actorData.cloneActorBaseAddr) {
        return;
    }
    //special permission that allows dante to not decommision if he's holding style neutral.
    if (actorData.character == CHARACTER::DANTE){
        auto& gamepad = GetGamepad(actorData.newGamepad);
        //checks if lockon held
        bool lockOnDown = (gamepad.buttons[0] & GetBinding(BINDING::LOCK_ON)) != 0;
        //the cloneStatus check makes sure this is a dante decomission vs cutscene decomission.
        if (!lockOnDown && actorData.cloneStatus != CLONE_STATUS::ACTIVE && activeCrimsonGameplay.Gameplay.Dante.doppelgangerSplitSync &&
            activeCrimsonGameplay.Gameplay.Dante.advDoppelganger) {
            actorData.cloneStatus = CLONE_STATUS::ACTIVE;
            return;
        }
    }
    DeactivateDoppelganger(actorData);
}

void DoppTimeTracker() {

    auto pool_4977 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
    if (!pool_4977 || !pool_4977[3]) {
        return;
    }
    auto& actorData        = *reinterpret_cast<PlayerActorData*>(pool_4977[3]);
    doppTimeTrackerRunning = true;

    while (actorData.doppelganger) {
        auto pool_4981 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
        if (!pool_4981 || !pool_4981[3]) {
            return;
        }
        auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_4981[3]);
        doppSeconds++;
        doppSecondsDT++;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }


    doppTimeTrackerRunning = false;
}

void DoppDrain() {

    auto pool_4995 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
    if (!pool_4995 || !pool_4995[3]) {
        return;
    }
    auto& actorData   = *reinterpret_cast<PlayerActorData*>(pool_4995[3]);
    float currentDT   = actorData.magicPoints;
    currentDTDoppOn   = actorData.magicPoints;
    currentDTDoppDTOn = actorData.magicPoints;

    while (actorData.doppelganger && actorData.magicPoints > 50 && doppTimeTrackerRunning) {
        auto pool_5001 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
        if (!pool_5001 || !pool_5001[3]) {
            return;
        }
        auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_5001[3]);
        if (!actorData.devil) {
            actorData.magicPoints = lerp(currentDTDoppOn, 0, doppSeconds / doppDuration);
            currentDTDoppDTOn     = actorData.magicPoints;
            doppSecondsDT         = 0;
        } else if (actorData.devil) {
            actorData.magicPoints = lerp(currentDTDoppDTOn, 0, doppSecondsDT / doppDurationDT);
            currentDTDoppOn       = actorData.magicPoints;
            doppSeconds           = 0;
        }
    }
}

//Weapon switch SFX, shared by the manual weapon switch and the loadout hotswap.
static void PlayWeaponSwitchSFX() {
    if (activeConfig.Actor.playerCount <= 1) {
        if (activeCrimsonConfig.SFX.changeDevilArmSound == 1) {
            CrimsonSDL::PlayChangeDevilArm();
        } else {
            FMOD_PlaySound(0, 12);
        }
    }
    else {
        if (activeCrimsonConfig.SFX.changeDevilArmSound == 1) {
            CrimsonSDL::PlayChangeDevilArmMP();
        } else {
            CrimsonSDL::PlayChangeWeaponDMC3MP();
        }
    }
}

//Maps a style (plus Darkslayer) to the colour row used by the style switch VFX.
static int GetStyleColorIndex(int style, bool darkslayer) {
    if (darkslayer) {
        return STYLE_DISPLAY::DANTE_DARKSLAYER;
    }
    if (style == 0) {
        return 1;
    }
    if (style == 1) {
        return 2;
    }
    if (style == 2) {
        return 0;
    }
    return style;
}

bool StyleSwitch(byte8* actorBaseAddr, int style, bool darkslayer) {
    if (!actorBaseAddr) {
        return false;
    }
    auto& actorData     = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (actorData.eventData[0].event == ACTOR_EVENT::NEVAN_KISS) return false; // Can't switch styles if you're stunned by Nevan.

    auto playerIndex = actorData.newPlayerIndex;
    auto& characterData = GetCharacterData(actorData);
    auto* fluxtime = &crimsonPlayer[actorData.newPlayerIndex].fluxtime;

	auto name_80 = *reinterpret_cast<byte8**>(appBaseAddr + 0xCF2680);
	if (!name_80) {
		return false;
	}
	auto& hudData = *reinterpret_cast<HUDData*>(name_80);
	auto& styleSwitchVFX = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].styleSwitchVFX : 
        crimsonPlayer[playerIndex].styleSwitchVFXClone;

    auto& gamepad = GetGamepad(actorData.newGamepad);
    bool styleDown = (gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) != 0;
    if (actorData.character == CHARACTER::DANTE && actorData.style == STYLE::DOPPELGANGER) {
        if (styleDown && actorData.newEntityIndex == ENTITY::MAIN && activeCrimsonGameplay.Gameplay.Dante.advDoppelganger) {
            crimsonPlayer[playerIndex].lockCloneStyle = true;
            return false;
        }
    }
    
    if (actorData.character == CHARACTER::DANTE && actorData.newEntityIndex != ENTITY::MAIN) {
        auto& mainActorData = *reinterpret_cast<PlayerActorData*>(GetNewActorData(actorData.newPlayerIndex, actorData.newCharacterIndex, ENTITY::MAIN).baseAddr);
        //if lockCloneStyle set only allow switch if main actor is currently in doppelganger style
        if (mainActorData == nullptr) return false;
        if (crimsonPlayer[playerIndex].lockCloneStyle && (mainActorData.style != STYLE::DOPPELGANGER || !styleDown) && activeCrimsonGameplay.Gameplay.Dante.doppelgangerSplitSync) {
            return false;
        }
    }



    const int previousStyle = actorData.style;
    const bool leavingDarkslayer = !darkslayer && CrimsonDarkslayer::IsActive(actorData);
    actorData.style = style; // Changes the style.
    if (leavingDarkslayer) {
        CrimsonDarkslayer::Exit(actorBaseAddr);
    }

    // Very important for proper Style EXP to function
    // this is essentially changing which style is going to be accumulated
	HeldStyleExpData& heldStyleExpData = (actorData.character == CHARACTER::DANTE)
		? heldStyleExpDataDante
		: heldStyleExpDataVergil;

	if (actorData.style >= STYLE::SWORDMASTER && actorData.style <= STYLE::ROYALGUARD) {
		actorData.styleLevel = heldStyleExpData.accumulatedStyleLevels[style];
	}
	actorData.styleExpPoints = heldStyleExpData.accumulatedStylePoints[style];
	if (actorData.eventData[0].event == ACTOR_EVENT::IDLE && actorData.character == CHARACTER::DANTE) {
		if (darkslayer) {
			// Tracked in CrimsonDarkslayer, the Yamato is drawn partway through the clip
			CrimsonDarkslayer::PlayStyleSwitchAnimation(actorData);
		}
		else {
			uint32 index = 0;
			byte8* bank = newStyleSwitching01_pl000_00_4;
			switch (style) {
			case STYLE::SWORDMASTER:   index = 1; break;
			case STYLE::GUNSLINGER:    index = 2; break;
			case STYLE::TRICKSTER:     index = 0; break;
			case STYLE::ROYALGUARD:    index = 0; bank = newStyleSwitching02_pl000_00_4; break;
			case STYLE::QUICKSILVER:   index = 1; bank = newStyleSwitching02_pl000_00_4; break;
			case STYLE::DOPPELGANGER:  index = 2; bank = newStyleSwitching02_pl000_00_4; break;
			}

			CrimsonAnimation::PlayOptions options;
			options.blendFrames = 2;
			options.returnBlend = 30;
			CrimsonAnimation::Play(actorBaseAddr, MOTION_GROUP_DANTE::TAUNTS, index, bank, options);
		}
        CrimsonSDL::PlaySnap(actorBaseAddr);
    }
   
    UpdateStyle(actorData); // Updates Style EXP

    // Summons Style Switch VFX (leftover from DT In Effect).
    int styleColorIndex = GetStyleColorIndex(style, darkslayer);

    if (previousStyle != style || darkslayer || leavingDarkslayer) {
        CrimsonFX::StartStyleSwitchOverlay(actorData, styleColorIndex);
    }
    // VFX - FLUX
    if (activeCrimsonConfig.StyleSwitchFX.Flux.enable) {
        const uint8 fluxStyle = darkslayer ? STYLE_DISPLAY::DANTE_DARKSLAYER : static_cast<uint8>(style);
        uint32 actualColor = CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[styleColorIndex]);
        uint32 actualSwooshColor = 
            CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.StyleSwitchFX.Flux.fluxSwooshColor[styleColorIndex]);
        uint32 vergilColor = CrimsonUtil::Uint8toAABBGGRR(activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[7]);
//         CrimsonDetours::CreateEffectDetour(actorBaseAddr, 3, 144, 1, true, 
//             actorData.character == CHARACTER::DANTE ? actualColor : vergilColor, 0.73f);

        if (activeCrimsonConfig.StyleSwitchFX.Flux.type == STYLESWITCHVFXTYPE::CRIMSON) {
			CrimsonFX::StyleSwitchFluxCrimson(actorData, styleSwitchVFX.handles, styleSwitchVFX.swooshHandles, fluxStyle,
				actorData.character == CHARACTER::DANTE ? actualColor : vergilColor,
                actorData.character == CHARACTER::DANTE ? actualSwooshColor : vergilColor);
		}
        else if (activeCrimsonConfig.StyleSwitchFX.Flux.type == STYLESWITCHVFXTYPE::NSWITCH) {
			CrimsonFX::StyleSwitchFluxNS(actorData, styleSwitchVFX.handles, styleSwitchVFX.swooshHandles, fluxStyle,
				actorData.character == CHARACTER::DANTE ? actualColor : vergilColor);
        }
        
    }

    if (!actorData.cloneActorBaseAddr) {
        return true; // RULES OUT DOPPELGANGER OUT OF THE SFX
    }

    if (playerIndex == 0) { // Only for player 1
        // Updates the HUD icons.
        HUD_UpdateStyleIcon(actorData.style, characterData.character, darkslayer);
		HUD_UpdateHPBar(characterData.character);
		HUD_UpdateLockOn(characterData.character);
        HUD_UpdateDevilTriggerGauge(characterData.character);
        HUD_UpdateDevilTriggerLightning(characterData.character);
        HUD_UpdateDevilTriggerExplosion(characterData.character);
    }

    // Trigger SFX.
    if (activeCrimsonConfig.SFX.styleChangeNew) {
        CrimsonSDL::PlayStyleChange(playerIndex);
    } else {
		FMOD_PlaySound(0, 12); FMOD_PlaySound(0, 75);
    }
    
    if (actorData.character == CHARACTER::DANTE) {
        CrimsonSDL::PlayStyleChangeVO(playerIndex, darkslayer ? STYLE_DISPLAY::DANTE_DARKSLAYER : style,
            actorData.doppelganger);
    }

    if (activeCrimsonConfig.StyleSwitchFX.Text.textEnabled) {
        CrimsonFX::SetStyleSwitchDrawTextTime(darkslayer ? STYLE_DISPLAY::DANTE_DARKSLAYER : style, actorBaseAddr);
    }

    // Make Top Left HUD Visible briefly after StyleSwtiching
    hudData.topLeftAlpha = 127.0f;
    hudData.topLeftAlphaTimer = 80.0f * (1.0f / g_FrameRateTimeMultiplier);

    return true;
}

// Vanilla's Doppelganger repurposes Devil Trigger while the clone is out: the transformation is
// blocked and the button adjusts the clone's input delay. Crimson's Doppelganger leaves DT alone, so
// this only applies to Dante with Adv. Doppelganger off.
bool UsesVanillaDoppelgangerDT(PlayerActorData& actorData) {
    return (actorData.character == CHARACTER::DANTE) && !activeCrimsonGameplay.Gameplay.Dante.advDoppelganger;
}

// Replaces the check at dmc3.exe+1E776E: [actor+6362] set means the vanilla early out.
bool DoppelgangerBlocksDevilTrigger(PlayerActorData& actorData) {
    return actorData.doppelganger && UsesVanillaDoppelgangerDT(actorData);
}

static constexpr uint32 kDoppelgangerInputDelayFrames[ExpConfig::DANTE_DOPPELGANGER_DELAY_COUNT] = {1, 30, 60};

struct DoppelgangerDelayTapState {
    bool pending = false;
    std::chrono::steady_clock::time_point lastTap = {};
};

static DoppelgangerDelayTapState g_doppelgangerDelayTap[PLAYER_COUNT][CHARACTER_COUNT];
static constexpr long long kDoppelgangerDelayTapWindowMs = 250;

// Copies the main's recorded input, delayed by cloneRate, into the clone's input block, the same
// as the engine does in PreCPlController (dmc3.exe+1F8927).
void ReplayDelayedInputToClone(PlayerActorData& mainActorData) {
    if (!mainActorData.cloneActorBaseAddr) {
        return;
    }
    auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(mainActorData.cloneActorBaseAddr);

    // 0x6410 is the engine's input history: +0x28 buffer, +0x3C ready flag.
    auto historyBuffer = *reinterpret_cast<byte8**>(mainActorData.inputHistory + 0x28);
    bool historyReady  = *reinterpret_cast<byte8*>(mainActorData.inputHistory + 0x3C) != 0;
    if (historyReady && historyBuffer) {
        uint32 delayIndex = mainActorData.cloneRate;
        if (delayIndex > 2) {
            delayIndex = 0;
        }
        auto snapshot = CrimsonHighFPSFixes::DoppelgangerInputHistoryGetDelayed(
            mainActorData.inputHistory, -static_cast<int32>(kDoppelgangerInputDelayFrames[delayIndex]));
        memcpy(mainActorData.cloneActorBaseAddr + offsetof(PlayerActorData, buttons), snapshot, kDoppelgangerInputSnapshotSize);
    }

    if (CrimsonGameplay::BlocksMirageCloneSummonedSwords(cloneActorData)) {
        const auto shootBinding = GetBinding(BINDING::SHOOT);
        for (auto& button : cloneActorData.buttons) {
            button &= static_cast<byte16>(~shootBinding);
        }
    }
}

// Stands in for the calls to UpdatePlayerInput_sub_1401EBCF0 (dmc3.exe+1F84F1, +1F7C05). The clone's
// own update refills its input from the live pad, which would cancel the Doppelganger delay, so the
// delayed snapshot is put back as soon as it returns.
uint64 UpdatePlayerInputWrapper(byte8* actorBaseAddr) {
    using UpdatePlayerInput_t = uint64(__fastcall*)(byte8*);
    auto result = reinterpret_cast<UpdatePlayerInput_t>(appBaseAddr + 0x1EBCF0)(actorBaseAddr);

    if (!activeConfig.Actor.enable || !actorBaseAddr) {
        return result;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    if (!actorData.newIsClone || actorData.newEntityIndex != ENTITY::CLONE) {
        return result;
    }

    auto mainBase = GetNewActorData(actorData.newPlayerIndex, actorData.newCharacterIndex, ENTITY::MAIN).baseAddr;
    if (!mainBase) {
        return result;
    }
    auto& mainData = *reinterpret_cast<PlayerActorData*>(mainBase);
    // Mirage Trigger activates from C++ and never marks the clone status active, only the doppelganger flag.
    bool cloneOut = mainData.cloneStatus == CLONE_STATUS::ACTIVE || mainData.doppelganger;
    if (mainData.cloneActorBaseAddr == actorBaseAddr && cloneOut) {
        static uint32 s_loggedRate = 0xFFFFFFFF;
        if (s_loggedRate != mainData.cloneRate) {
            s_loggedRate = mainData.cloneRate;
            Log("Doppelganger delayed input applied to clone (rate %u)", mainData.cloneRate);
        }
        ReplayDelayedInputToClone(mainData);
    }

    return result;
}

// Drives the CCS Doppelganger input delay. Records the main actor's input in the
// engine history ring and replays it to the clone with the selected delay, even
// after leaving the Doppelganger style. For Dante, double-tap D-pad Left cycles
// the delay; a single tap still switches to Gunslinger.
void DoppelgangerInputDelayController(PlayerActorData& actorData) {
    if (actorData.newEntityIndex != ENTITY::MAIN) {
        return;
    }

    // Every clone skips UpdatePlayerInput's live refill now, so drive all of them
    // from the recorded ring (1 frame by default, same as vanilla).
    if (!actorData.cloneActorBaseAddr) {
        return;
    }
    bool danteEnabled = actorData.character == CHARACTER::DANTE &&
        activeCrimsonGameplay.Gameplay.Dante.advDoppelganger;

    // Vanilla Doppelganger: the Devil Trigger button cycles the delay (dmc3.exe+1E8F00). Crimson
    // patches out the original call in UpdatePlayerAI (+1E25C8), so it is made here instead.
    if (UsesVanillaDoppelgangerDT(actorData) && actorData.doppelganger && actorData.quicksilverStage != 1) {
        using CPlDoppelgangerAdjustInputDelay_t = char(__fastcall*)(byte8*);
        reinterpret_cast<CPlDoppelgangerAdjustInputDelay_t>(appBaseAddr + 0x1E8F00)(reinterpret_cast<byte8*>(&actorData));
    }

    auto playerIndex = actorData.newPlayerIndex;
    if (playerIndex >= PLAYER_COUNT) {
        return;
    }

    bool cloneActive = actorData.doppelganger || actorData.cloneStatus == CLONE_STATUS::ACTIVE;

    // One press counts once even when the game keeps the pressed flag up for several ticks (high FPS).
    // Every character the player has equipped has its own main actor running this, so the tap state
    // is kept per character.
    const auto characterIndex = actorData.newCharacterIndex;
    if (characterIndex >= CHARACTER_COUNT) {
        return;
    }
    static bool s_leftDown[PLAYER_COUNT][CHARACTER_COUNT] = {};
    const auto leftBind = GetBinding(BINDING::FILE_SCREEN);
    bool leftDown = ((actorData.buttons[2] | actorData.buttons[0]) & leftBind) != 0;
    bool leftTapped = leftDown && !s_leftDown[playerIndex][characterIndex];
    s_leftDown[playerIndex][characterIndex] = leftDown;

    if (cloneActive && activeConfig.Actor.enable) {
        auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr);
        if (IsDoppelgangerOverlayClone(cloneActorData)) {
            // Temporary hit effects take over the tint and leave it in mode 7 once they fade.
            if (cloneActorData.modelEffectMode == 7 ||
                (cloneActorData.modelEffectMode == 6 &&
                 g_doppelgangerOverlayColor[playerIndex][characterIndex] != GetDoppelgangerOverlayColor(cloneActorData.character))) {
                ApplyDoppelgangerOverlay(cloneActorData);
            }
        }
    }

    // ToggleStyleFixes forces the engine's ring block for every style, so the
    // engine already records and replays whenever the clone is marked active.
    bool engineHandlesInput = actorData.cloneStatus == CLONE_STATUS::ACTIVE;

    // The engine records into its input history only while the clone is active; the time-stamped
    // copy (CrimsonHighFPSFixes) is fed through the same Push.
    if (!engineHandlesInput) {
        CrimsonHighFPSFixes::DoppelgangerInputHistoryPush(actorData.inputHistory, reinterpret_cast<byte8*>(&actorData.buttons[0]));
    }

    if (!engineHandlesInput && cloneActive) {
        ReplayDelayedInputToClone(actorData);
    }

    // Dante adjusts the delay only inside the Doppelganger style, so the
    // double-tap Left switch back to that style keeps working in other styles.
    if (!danteEnabled || !cloneActive || actorData.style != STYLE::DOPPELGANGER) {
        g_doppelgangerDelayTap[playerIndex][characterIndex].pending = false;
        return;
    }

    auto& tap = g_doppelgangerDelayTap[playerIndex][characterIndex];
    bool otherStylePressed = (actorData.buttons[2] &
        (GetBinding(BINDING::ITEM_SCREEN) | GetBinding(BINDING::MAP_SCREEN) | GetBinding(BINDING::EQUIP_SCREEN))) != 0;
    auto now = std::chrono::steady_clock::now();

    if (leftTapped) {
        Log("Doppelganger delay tap (rate %u)\n", actorData.cloneRate);
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - tap.lastTap).count();
        if (tap.pending && elapsed <= kDoppelgangerDelayTapWindowMs) {
            actorData.cloneRate = (actorData.cloneRate >= ExpConfig::DANTE_DOPPELGANGER_DELAY_COUNT - 1) ? 0 : actorData.cloneRate + 1;
            if (activeConfig.Actor.enable && !activeConfig.Arcade.enable) {
                ExpConfig::SetDanteDoppelgangerDelay(playerIndex, actorData.cloneRate);
            }
            Log("Doppelganger input delay: %u frames\n", kDoppelgangerInputDelayFrames[actorData.cloneRate]);
            tap.pending = false;
        } else {
            tap.pending = true;
            tap.lastTap = now;
        }
    } else if (tap.pending) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - tap.lastTap).count();
        if (otherStylePressed || elapsed > kDoppelgangerDelayTapWindowMs) {
            bool switchToGunslinger = !otherStylePressed && actorData.style != STYLE::GUNSLINGER;
            tap.pending = false;
            if (switchToGunslinger) {
                StyleSwitch(reinterpret_cast<byte8*>(&actorData), STYLE::GUNSLINGER);
            }
        }
    }
}

// D-pad Up is shared by Vergil's Mirage Trigger and the character-switch double-tap, so both read
// taps from here. Each press is counted once (edge on held|pressed) and tagged as first or second tap.
struct UpTapState {
    bool wasDown = false;
    bool lastWasDouble = false;
    uint32 serial = 0;
    std::chrono::steady_clock::time_point lastTapTime = {};
    std::chrono::steady_clock::time_point ignoreUntil = {};
};
static UpTapState g_upTap[PLAYER_COUNT];

static void PollUpTap(uint8 playerIndex) {
    if (playerIndex >= PLAYER_COUNT) {
        return;
    }
    auto& playerData = GetPlayerData(playerIndex);
    auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
    if (!activeNewActorData.baseAddr) {
        return;
    }
    auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
    auto& state = g_upTap[playerIndex];
    auto& tapData = charSwitchDoubleTap[playerIndex];
    auto now = std::chrono::steady_clock::now();

    const auto upBind = GetBinding(BINDING::ITEM_SCREEN);
    bool down = ((activeActorData.buttons[0] | activeActorData.buttons[2]) & upBind) != 0;
    bool tapped = down && !state.wasDown && now >= state.ignoreUntil;
    state.wasDown = down;
    if (!tapped) {
        return;
    }

    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - tapData.lastTapTime).count();
    bool isDouble = (playerData.getCharacterCount() > 1 || playerData.getLoadoutCount() > 1) && tapData.trackerRunning && elapsed <= tapData.bufferDuration;
    if (isDouble) {
        tapData.trackerRunning = false;
        tapData.canChange = true;
        tapData.tapCount = 2;
    } else {
        tapData.trackerRunning = true;
        tapData.canChange = false;
        tapData.tapCount = 1;
    }
    tapData.lastTapTime = now;
    state.lastTapTime = now;
    state.lastWasDouble = isDouble;
    state.serial++;
}

// Switching away from a character takes their doppelganger with them.
static void DismissDoppelgangerOnCharacterSwitch(PlayerActorData& actorData) {
    auto playerIndex = actorData.newPlayerIndex;
    if (playerIndex >= PLAYER_COUNT) {
        return;
    }
    auto& vergilDopp = crimsonPlayer[playerIndex].vergilDoppelganger;
    vergilDopp.upSummonPending = false;

    if (!actorData.doppelganger && actorData.cloneStatus != CLONE_STATUS::ACTIVE) {
        return;
    }
    DeactivateDoppelganger(actorData);
    if (actorData.character == CHARACTER::VERGIL) {
        vergilDopp.drainStart = false;
        vergilDopp.activationDirection = 0xFF;
    }
}

void StyleSwitchController(byte8* actorBaseAddr) {
	if (!actorBaseAddr) {
		return;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	CrimsonFX::UpdateStyleSwitchOverlay(actorData);
	CrimsonDarkslayer::Update(actorBaseAddr);
	// Vanilla's Doppelganger can't switch styles.
	if (actorData.newEntityIndex == ENTITY::CLONE && actorData.character == CHARACTER::DANTE &&
		!activeCrimsonGameplay.Gameplay.Dante.advDoppelganger) {
		return;
	}
	auto& playerData = GetPlayerData(actorData);
	auto& characterData = GetCharacterData(actorData);
	auto playerIndex = actorData.newPlayerIndex;
    auto& styleSwitchVFX = (actorData.newEntityIndex == ENTITY::MAIN)
        ? crimsonPlayer[playerIndex].styleSwitchVFX
        : crimsonPlayer[playerIndex].styleSwitchVFXClone;
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	auto name_80 = *reinterpret_cast<byte8**>(appBaseAddr + 0xCF2680);
	if (!name_80) {
		return;
	}
	auto& hudData = *reinterpret_cast<HUDData*>(name_80);

    // Hide Fluxes during Air Trick, restore visibility once condition ends
    {
        const bool hideFluxes = (actorData.eventData[0].event == ACTOR_EVENT::TRICKSTER_AIR_TRICK);

        for (uint8 i = 0; i < 10; i++) {
            if (CrimsonEfk::IsPlaying(styleSwitchVFX.handles[i])) {
                CrimsonEfk::SetVisible(styleSwitchVFX.handles[i], !hideFluxes);
            }
        }
    }

	// Accumulate EXP
	HeldStyleExpData& heldStyleExpData = (actorData.character == CHARACTER::DANTE)
		? heldStyleExpDataDante
		: heldStyleExpDataVergil;

	if (ExpConfig::IsStyleExpOwner(actorBaseAddr) || !ExpConfig::IsAnyPlayerActiveActor(actorBaseAddr)) {
		heldStyleExpData.accumulatedStyleLevels[actorData.style] = actorData.styleLevel;
		heldStyleExpData.accumulatedStylePoints[actorData.style] = actorData.styleExpPoints;
	}

	if (ExpConfig::IsStyleExpOwner(actorBaseAddr)) {
		ExpConfig::SavePlayerActorExp(actorBaseAddr); // then store it in ExpData
	}

	CrimsonFX::UpdateStyleSwitchText(actorBaseAddr);
	//ExpConfig::UpdateStylesExpertises(actorBaseAddr, actorData.style);

	if (actorData.newEntityIndex == ENTITY::MAIN) {
		DoppelgangerInputDelayController(actorData);
	}

	{
		// Doppelganger StyleSwitch
		if (IsControllerSwitchPressed(actorData, BINDING::SWITCH_BUTTON, actorData.buttons[2], CONTROLLER_SWITCH_PRESSED)) {
			return;
		}
	}

	// Rebound, drops style switch presses for a moment after an accepted one so a D-pad
	// that fires twice doesn't read as two taps. Per entity, the clone runs this too.
	static std::chrono::steady_clock::time_point s_lastStyleInput[PLAYER_COUNT][ENTITY_COUNT] = {};
	const uint16 styleRebound = activeCrimsonInput.styleSwitchRebound[playerIndex];
	const auto styleNow = std::chrono::steady_clock::now();
	const bool styleReboundActive = styleRebound > 0 &&
		std::chrono::duration_cast<std::chrono::milliseconds>(styleNow - s_lastStyleInput[playerIndex][actorData.newEntityIndex]).count() < styleRebound;
	const byte16 styleBindMask = static_cast<byte16>(GetBinding(BINDING::ITEM_SCREEN) | GetBinding(BINDING::MAP_SCREEN) |
		GetBinding(BINDING::FILE_SCREEN) | GetBinding(BINDING::EQUIP_SCREEN));
	auto pressed = actorData.buttons[2];
	if (styleReboundActive) {
		pressed = static_cast<byte16>(pressed & ~styleBindMask);
	} else if (actorData.buttons[2] & styleBindMask) {
		s_lastStyleInput[playerIndex][actorData.newEntityIndex] = styleNow;
	}

	// --- DOUBLE TAP LOGIC ---
	// Helper lambda for double-tap logic
	auto handleDoubleTap = [](auto& tapData, bool buttonPressed, bool styleUnlocked) {
		using namespace std::chrono;
		auto now = steady_clock::now();

		if (buttonPressed && styleUnlocked) {
			if (!tapData.trackerRunning) {
				tapData.trackerRunning = true;
				tapData.canChange = false;
				tapData.lastTapTime = now;
				tapData.tapCount = 1;
			} else {
				auto elapsed = duration_cast<milliseconds>(now - tapData.lastTapTime).count();
				if (elapsed <= tapData.bufferDuration) {
					tapData.tapCount++;
					tapData.lastTapTime = now;
					if (tapData.tapCount == 2) {
						tapData.canChange = true;
					}
				} else {
					// Too slow, reset
					tapData.tapCount = 1;
					tapData.lastTapTime = now;
					tapData.canChange = false;
				}
			}
		} else if (tapData.trackerRunning) {
			auto elapsed = duration_cast<milliseconds>(now - tapData.lastTapTime).count();
			if (elapsed > tapData.bufferDuration) {
				tapData.trackerRunning = false;
				tapData.canChange = false;
				tapData.tapCount = 0;
			}
		}
		};

	auto resetDoubleTap = [](auto& tapData) {
		tapData.trackerRunning = false;
		tapData.canChange = false;
		tapData.tapCount = 0;
		};

    // --- STYLE SWITCH / BUTTON HANDLING ---
	bool doppelDelayMode = activeCrimsonGameplay.Gameplay.Dante.advDoppelganger &&
		actorData.character == CHARACTER::DANTE &&
		actorData.style == STYLE::DOPPELGANGER &&
		(actorData.doppelganger || actorData.cloneStatus == CLONE_STATUS::ACTIVE);
	if (actorData.character == CHARACTER::DANTE) {
		// Cycling decisions read the style from before this tick, StyleSwitch moves it mid-branch.
		const auto styleBefore = actorData.style;
		const bool darkBefore = CrimsonDarkslayer::IsActive(actorData);

		// With the mouse and keyboard in play, 1P reads the Crimson modes instead of the pad ones.
		const auto switchMode = [&](uint8 keyboardMode, const uint8* padModes, int styleBind) {
			if (playerIndex != 0 || !CrimsonMouse::KeyboardLastUsed()) {
				return padModes[playerIndex];
			}
			const CrimsonInput::BindPair& bind = GetRuntimeProfile(activeCrimsonInput).styleBinds[styleBind];
			// Off with no bind of its own leaves the style on double tap.
			if (keyboardMode == 2 && bind.slotA == 0 && bind.slotB == 0) {
				return static_cast<uint8>(0);
			}
			return keyboardMode;
		};

		const uint8 quickMode = switchMode(activeCrimsonInput.mkQuicksilverSwitchMode,
			activeCrimsonInput.quicksilverSwitchMode, CrimsonInput::STYLE_BIND_QUICKSILVER);
		const uint8 doppMode = switchMode(activeCrimsonInput.mkDoppelgangerSwitchMode,
			activeCrimsonInput.doppelgangerSwitchMode, CrimsonInput::STYLE_BIND_DOPPELGANGER);
		const uint8 darkMode = switchMode(activeCrimsonInput.mkDarkslayerSwitchMode,
			activeCrimsonInput.darkslayerSwitchMode, CrimsonInput::STYLE_BIND_DARKSLAYER);

		const bool quickCycling = quickMode == 1;
		const bool doppCycling = doppMode == 1;
		const bool darkCycling = darkMode == 1;
		const bool quickOff = quickMode == 2;
		const bool doppOff = doppMode == 2;
		const bool darkOff = darkMode == 2;

		// Directions come off the raw buttons, so a press eaten by the rebound doesn't come
		// back as a fresh edge once the lockout ends mid-hold.
		static byte16 s_styleButtonsWas[PLAYER_COUNT][ENTITY_COUNT] = {};
		const byte16 styleEdges = static_cast<byte16>(actorData.buttons[2] & ~s_styleButtonsWas[playerIndex][actorData.newEntityIndex]);
		s_styleButtonsWas[playerIndex][actorData.newEntityIndex] = actorData.buttons[2];

		const bool upPressed = (pressed & GetBinding(BINDING::ITEM_SCREEN)) != 0;
		const bool downPressed = (pressed & GetBinding(BINDING::EQUIP_SCREEN)) != 0;
		const bool leftPressed = !doppelDelayMode && (pressed & GetBinding(BINDING::FILE_SCREEN)) != 0;
		const bool rightPressed = (pressed & GetBinding(BINDING::MAP_SCREEN)) != 0;
		const bool downEdge = downPressed && (styleEdges & GetBinding(BINDING::EQUIP_SCREEN)) != 0;
		const bool leftEdge = leftPressed && (styleEdges & GetBinding(BINDING::FILE_SCREEN)) != 0;
		// Darkslayer, the first Right tap is a plain Swordmaster switch, the second one enters the style.
		// While it's on a single tap leaves it again.
		const bool darkRightEdge = rightPressed && (styleEdges & GetBinding(BINDING::MAP_SCREEN)) != 0;
		auto& darkTap = (actorData.newEntityIndex == ENTITY::MAIN) ? darkDoubleTap[playerIndex] : darkDoubleTapClone[playerIndex];

		if (upPressed && actorData.style != 2) {
			if (actorData.newEntityIndex == ENTITY::MAIN) {
				// Record pre-switch style for potential reversion on character switch return
				auto& state = charSwitchStyleState[playerIndex][actorData.newCharacterIndex];
				state.preSwitchStyle = actorData.style;
				state.preSwitchDarkslayer = CrimsonDarkslayer::IsActive(actorData);
				state.styleChangeTime = std::chrono::steady_clock::now();
			}

			StyleSwitch(actorBaseAddr, 2); // TRICKSTER
            resetDoubleTap(quickDoubleTap[playerIndex]);
			resetDoubleTap(doppDoubleTap[playerIndex]);
		}

		if (darkRightEdge && darkBefore) {
			StyleSwitch(actorBaseAddr, 0); // SWORDMASTER
			resetDoubleTap(darkTap);
		}
		else if (darkCycling) {
			// Right cycles Swordmaster into Darkslayer.
			if (darkRightEdge) {
				if (styleBefore == 0 && CrimsonDarkslayer::IsEnabled()) {
					CrimsonDarkslayer::Enter(actorBaseAddr);
				} else if (styleBefore != 0) {
					StyleSwitch(actorBaseAddr, 0); // SWORDMASTER
					resetDoubleTap(quickDoubleTap[playerIndex]);
					resetDoubleTap(doppDoubleTap[playerIndex]);
					resetDoubleTap(charSwitchDoubleTap[playerIndex]);
				}
			}
		}
		else if (rightPressed && actorData.style != 0) {
			StyleSwitch(actorBaseAddr, 0); // SWORDMASTER
			resetDoubleTap(quickDoubleTap[playerIndex]);
			resetDoubleTap(doppDoubleTap[playerIndex]);
			resetDoubleTap(charSwitchDoubleTap[playerIndex]);
		}

		if (doppCycling) {
			// Left cycles Gunslinger into Doppelganger.
			if (leftEdge) {
				if (styleBefore == 1 && !actorData.newIsClone &&
					sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::DOPPELGANGER]) {
					StyleSwitch(actorBaseAddr, 5); // DOPPELGANGER
				} else if (styleBefore != 1) {
					StyleSwitch(actorBaseAddr, 1); // GUNSLINGER
					resetDoubleTap(quickDoubleTap[playerIndex]);
					resetDoubleTap(charSwitchDoubleTap[playerIndex]);
				}
			}
		}
		else if (leftPressed && actorData.style != 1) {
			StyleSwitch(actorBaseAddr, 1); // GUNSLINGER
			resetDoubleTap(quickDoubleTap[playerIndex]);
			resetDoubleTap(charSwitchDoubleTap[playerIndex]);
		}

		if (quickCycling) {
			// Down cycles Royalguard into Quicksilver.
			if (downEdge) {
				if (styleBefore == 3 && !actorData.newIsClone &&
					sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::QUICKSILVER]) {
					StyleSwitch(actorBaseAddr, 4); // QUICKSILVER
				} else if (styleBefore != 3) {
					StyleSwitch(actorBaseAddr, 3); // ROYALGUARD
					resetDoubleTap(doppDoubleTap[playerIndex]);
					resetDoubleTap(charSwitchDoubleTap[playerIndex]);
				}
			}
		}
		else if (downPressed && actorData.style != 3) {
			StyleSwitch(actorBaseAddr, 3); // ROYALGUARD
			resetDoubleTap(doppDoubleTap[playerIndex]);
			resetDoubleTap(charSwitchDoubleTap[playerIndex]);
		}

		// --- DOUBLE TAP HANDLING ---
		if (quickCycling || quickOff) {
			resetDoubleTap(quickDoubleTap[playerIndex]);
		} else {
			handleDoubleTap(quickDoubleTap[playerIndex],
				downPressed,
				sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::QUICKSILVER]);
		}

		if (doppCycling || doppOff) {
			resetDoubleTap(doppDoubleTap[playerIndex]);
		} else {
			handleDoubleTap(doppDoubleTap[playerIndex],
				leftPressed,
				sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::DOPPELGANGER]);
		}

		if (darkCycling || darkOff) {
			resetDoubleTap(darkTap);
		} else {
			handleDoubleTap(darkTap, rightPressed, CrimsonDarkslayer::IsEnabled());
		}
		// --- END DOUBLE TAP HANDLING ---

		if (!quickCycling && downPressed && actorData.style != 4 && 
            quickDoubleTap[playerIndex].canChange &&
			!actorData.newIsClone &&
			sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::QUICKSILVER]) {

			StyleSwitch(actorBaseAddr, 4); // QUICKSILVER
			resetDoubleTap(quickDoubleTap[playerIndex]); // Reset after switch
		}

		if (!doppCycling && leftPressed && actorData.style != 5 && 
            doppDoubleTap[playerIndex].canChange &&
			!actorData.newIsClone &&
			sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::DOPPELGANGER]) {

			StyleSwitch(actorBaseAddr, 5); // DOPPELGANGER
			resetDoubleTap(doppDoubleTap[playerIndex]); // Reset after switch
		}

		// Only the second tap reaches here, the first one already switched to Swordmaster
		if (darkRightEdge && darkTap.canChange &&
			!CrimsonDarkslayer::IsActive(actorData) && CrimsonDarkslayer::IsEnabled()) {
			CrimsonDarkslayer::Enter(actorBaseAddr);
			resetDoubleTap(darkTap);
		}

		// Direct style binds, 1P main Dante only. The press is taken even when the switch can't
		// happen so it never queues up.
		if (playerIndex == 0 && actorData.newEntityIndex == ENTITY::MAIN && IsActiveActor(actorData)) {
			if (CrimsonMouse::ConsumeStyleBind(CrimsonInput::STYLE_BIND_QUICKSILVER) &&
				actorData.style != 4 &&
				!actorData.newIsClone &&
				sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::QUICKSILVER]) {

				StyleSwitch(actorBaseAddr, 4); // QUICKSILVER
				resetDoubleTap(quickDoubleTap[playerIndex]);
				resetDoubleTap(doppDoubleTap[playerIndex]);
			}

			if (CrimsonMouse::ConsumeStyleBind(CrimsonInput::STYLE_BIND_DOPPELGANGER) &&
				actorData.style != 5 &&
				!actorData.newIsClone &&
				sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::DOPPELGANGER]) {

				StyleSwitch(actorBaseAddr, 5); // DOPPELGANGER
				resetDoubleTap(quickDoubleTap[playerIndex]);
				resetDoubleTap(doppDoubleTap[playerIndex]);
			}

			if (CrimsonMouse::ConsumeStyleBind(CrimsonInput::STYLE_BIND_DARKSLAYER) &&
				!CrimsonDarkslayer::IsActive(actorData) && CrimsonDarkslayer::IsEnabled()) {

				CrimsonDarkslayer::Enter(actorBaseAddr);
				resetDoubleTap(darkTap);
			}
		}

	} else if (actorData.character == CHARACTER::VERGIL) {
		// Down toggles Vergil between Dark Slayer and Quicksilver.
		if (pressed & GetBinding(BINDING::EQUIP_SCREEN)) {
			if (actorData.style == 2 && activeCrimsonGameplay.Cheats.Vergil.quicksilverStyle) {
				StyleSwitch(actorBaseAddr, 4); // QUICKSILVER
			} else if (actorData.style != 2) {
				// Record pre-switch style for potential reversion on character switch return
				auto& state = charSwitchStyleState[playerIndex][actorData.newCharacterIndex];
				state.preSwitchStyle = actorData.style;
				state.preSwitchDarkslayer = false;
				state.styleChangeTime = std::chrono::steady_clock::now();

				StyleSwitch(actorBaseAddr, 2); // DARKSLAYER
			}
		}

		auto& vergilDopp = crimsonPlayer[playerIndex].vergilDoppelganger;
		auto now = std::chrono::steady_clock::now();
		const int doubleTapWindow = charSwitchDoubleTap[playerIndex].bufferDuration;

		// A first Up tap that would summon waits out the double-tap window, so a second tap (character
		// switch, see CharacterSwitchController) never flashes the doppelganger in and out.
		const bool isActive = playerData.activeCharacterIndex == actorData.newCharacterIndex;
		// The clone runs this too and shares the main's indices, so only the main tracks taps.
		const bool isMain = actorData.newEntityIndex == ENTITY::MAIN && !actorData.newIsClone;
		bool upTapped = false;
		if (isActive && isMain) {
			PollUpTap(playerIndex);
			auto& upTap = g_upTap[playerIndex];
			if (vergilDopp.handledUpTap != upTap.serial) {
				vergilDopp.handledUpTap = upTap.serial;
				auto age = std::chrono::duration_cast<std::chrono::milliseconds>(now - upTap.lastTapTime).count();
				upTapped = !upTap.lastWasDouble && age <= doubleTapWindow;
				if (upTap.lastWasDouble) {
					vergilDopp.upSummonPending = false;
				}
			}
		} else if (!isActive && isMain) {
			vergilDopp.handledUpTap = g_upTap[playerIndex].serial;
			vergilDopp.upSummonPending = false;
		}

		// Left/Right count once per press, even if the pressed flag stays up for several ticks.
		static bool s_vergilLeftDown[PLAYER_COUNT][CHARACTER_COUNT] = {};
		static bool s_vergilRightDown[PLAYER_COUNT][CHARACTER_COUNT] = {};
		bool leftTapped = false;
		bool rightTapped = false;
		if (isMain && actorData.newCharacterIndex < CHARACTER_COUNT) {
			const auto held = actorData.buttons[0] | actorData.buttons[2];
			bool leftDown = (held & GetBinding(BINDING::FILE_SCREEN)) != 0;
			bool rightDown = (held & GetBinding(BINDING::MAP_SCREEN)) != 0;
			auto& leftWas = s_vergilLeftDown[playerIndex][actorData.newCharacterIndex];
			auto& rightWas = s_vergilRightDown[playerIndex][actorData.newCharacterIndex];
			leftTapped = leftDown && !leftWas;
			rightTapped = rightDown && !rightWas;
			leftWas = leftDown;
			rightWas = rightDown;
		}

		// An accepted direction starts the lockout, and nothing else gets through while it runs.
		// The serial above is still consumed, only the tap itself is dropped.
		if (!styleReboundActive && (leftTapped || rightTapped || upTapped)) {
			s_lastStyleInput[playerIndex][actorData.newEntityIndex] = now;
		}
		if (styleReboundActive) {
			upTapped = false;
			leftTapped = false;
			rightTapped = false;
		}

		// Mirage Trigger: Left/Up/Right summon the doppelganger with max, medium
		// or no input delay. A different direction while active changes the delay,
		// the same direction dismisses it. Only summoning waits on the cooldown.
		uint8 mirageDirection = 0xFF;
		bool firePendingUp = false;
		if (leftTapped) {
			mirageDirection = 2;
		} else if (upTapped) {
			mirageDirection = 1;
		} else if (rightTapped) {
			mirageDirection = 0;
		} else if (isActive && isMain && vergilDopp.upSummonPending &&
			std::chrono::duration_cast<std::chrono::milliseconds>(now - vergilDopp.upSummonTime).count() > doubleTapWindow) {
			mirageDirection = 1;
			firePendingUp = true;
		}
		if (mirageDirection != 0xFF && isMain) {
			vergilDopp.upSummonPending = false;
		}

		if (activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger && mirageDirection != 0xFF &&
            //disable for bob fight
            !(IsArkham2Actor(actorData) && !arkhamFightData.dantePartner) &&
			actorData.style != 5 && !actorData.newIsClone) {

			if (!actorData.doppelganger && vergilDopp.miragePoints > 0 && vergilDopp.cooldownTime <= 0 &&
				mirageDirection == 1 && !firePendingUp && (playerData.getCharacterCount() > 1 || playerData.getLoadoutCount() > 1)) {
				vergilDopp.upSummonPending = true;
				vergilDopp.upSummonTime = now;
			} else if (!actorData.doppelganger && vergilDopp.miragePoints > 0 && vergilDopp.cooldownTime <= 0) {
				vergilDopp.cooldownTime = vergilDopp.cooldownDuration;
				vergilDopp.activationDirection = mirageDirection;
				ActivateDoppelganger(actorData);
				actorData.cloneRate = mirageDirection;
				Log("Doppelganger input delay: %u frames\n", kDoppelgangerInputDelayFrames[mirageDirection]);
				// Make Top Left HUD Visible briefly after MirageTrigger
				hudData.topLeftAlpha = 127.0f;
				hudData.topLeftAlphaTimer = 80.0f * (1.0f / g_FrameRateTimeMultiplier);

				if (!activeCrimsonGameplay.Cheats.Training.infiniteDT && actorData.costume != 2 &&
					actorData.costume != 4) { // if Infinite Magic Points is on or using Super/Super Corrupted Vergil, DT drain doesn't trigger.
					// Calculate the amount of time that has already passed based on the current DT
					vergilDopp.drainTime = (1.0f - (vergilDopp.miragePoints / maxMiragePointsAmount)) * vergilDopp.totalDrainDuration;
					vergilDopp.drainStart = true;
				}

				actorData.doppelganger = true;
			} else if (actorData.doppelganger) {
				// Make Top Left HUD Visible briefly after MirageTrigger
				hudData.topLeftAlpha = 127.0f;
				hudData.topLeftAlphaTimer = 80.0f * (1.0f / g_FrameRateTimeMultiplier);

				if (vergilDopp.activationDirection == mirageDirection) {
					vergilDopp.cooldownTime = vergilDopp.cooldownDuration;
					DeactivateDoppelganger(actorData);
					actorData.doppelganger = false;
					vergilDopp.drainStart = false;
				} else {
					vergilDopp.activationDirection = mirageDirection;
					actorData.cloneRate = mirageDirection;
					Log("Doppelganger input delay: %u frames\n", kDoppelgangerInputDelayFrames[mirageDirection]);
				}
			}
		}

		if (actorData.doppelganger && vergilDopp.miragePoints <= 0) {
			DeactivateDoppelganger(actorData);
			vergilDopp.drainStart = false;
			actorData.doppelganger = false;
		}
	}

	auto& vergilDopp = crimsonPlayer[playerIndex].vergilDoppelganger;
	if (vergilDopp.drainStart) {
		vergilDopp.miragePoints = CrimsonGameplay::DrainMirageGauge(vergilDopp.miragePoints, vergilDopp.drainTime, vergilDopp.totalDrainDuration);
	}

	if (actorData.devil && actorData.magicPoints < 50) {
		CrimsonSDL::PlayDevilTriggerOut(actorData.newPlayerIndex);
	}
}

template <typename T>  bool GetDanteDoppelSwitchCondition(T& actorData) {
    auto& gamepad = GetGamepad(actorData.newGamepad);
    if (!activeCrimsonGameplay.Gameplay.Dante.doppelgangerSplitSync)
        return false;
    bool styleDown = (gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION))
        || (gamepad.buttons[2] & GetBinding(BINDING::STYLE_ACTION));
    if (!styleDown)
        return false;
    if (actorData.newEntityIndex != ENTITY::MAIN) {
        auto& mainActorData = *reinterpret_cast<PlayerActorData*>(GetNewActorData(actorData.newPlayerIndex, actorData.newCharacterIndex, ENTITY::MAIN).baseAddr);
        //if lockCloneStyle set only allow switch if main actor is currently in doppelganger style
        if (mainActorData == nullptr) return false;
        if (mainActorData.character != CHARACTER::DANTE) return false;
        if ((mainActorData.style == STYLE::DOPPELGANGER && styleDown)) {
            return true;
        }
    }
    if (actorData.newEntityIndex == ENTITY::MAIN) {
        if (actorData.character != CHARACTER::DANTE) return false;
        if ((actorData.style == STYLE::DOPPELGANGER && styleDown)) {
            return true;
        }
    }
    return false;
};

// Returns true when the per-player "Backwards Switch" binding is active
// for this actor (checks both dual slots and touchpad zones).
template <typename T>
static bool IsBackwardsSwitchActive(T& actorData) {
    const auto pi = actorData.newPlayerIndex;
    if (pi >= PLAYER_COUNT) return false;

    return IsControllerSwitchPressed(actorData, BINDING::BACKWARDS_SWITCH,
        static_cast<uint16>(actorData.buttons[0]), CONTROLLER_SWITCH_HELD);
}

// @Todo: Update Nero Angelo fix.
template <typename T> void LinearMeleeWeaponSwitchController(T& actorData, float switchDelay) {
    auto& playerData    = GetPlayerData(actorData);
    auto& characterData = GetCharacterData(actorData);

    bool update = false;

    bool forward = false;
    bool back    = false;

    {
        bool condition = IsControllerSwitchPressed(actorData, BINDING::SWITCH_BUTTON,
            static_cast<uint16>(actorData.buttons[0] | actorData.buttons[2]), CONTROLLER_SWITCH_HELD_OR_PRESSED);

        bool dantecondition = GetDanteDoppelSwitchCondition(actorData);
        // Doppelganger Weapon Switch
        if (actorData.newEntityIndex == ENTITY::MAIN) {
            if (condition || dantecondition) {
                return;
            }
        } else {
            if (!(condition || dantecondition)) {
                return;
            }
        }
    }

    if (0 < actorData.meleeWeaponSwitchTimeout) {
        return;
    } else if (characterData.meleeWeaponCount < 2) {
        return;
    }

    auto Forward = [&]() {
        if (characterData.meleeWeaponIndex == (characterData.meleeWeaponCount - 1)) {
            characterData.meleeWeaponIndex = 0;
        } else {
            characterData.meleeWeaponIndex++;
        }
        update = true;

        forward = true;
    };

    auto Back = [&]() {
        if (characterData.meleeWeaponIndex == 0) {
            characterData.meleeWeaponIndex = (characterData.meleeWeaponCount - 1);
        } else {
            characterData.meleeWeaponIndex--;
        }
        update = true;

        back = true;
    };

    if (actorData.buttons[2] & GetBinding(BINDING::CHANGE_DEVIL_ARMS)) {
        if (IsBackwardsSwitchActive(actorData)) {
            Back();
        } else {
            Forward();
        }
    } else if (actorData.buttons[2] & GetBinding(BINDING::CHANGE_GUN)) {
        if constexpr (TypeMatch<T, PlayerActorDataVergil>::value) {
            Back();
        }
    }

    if (!update) {
        return;
    }

    actorData.meleeWeaponSwitchTimeout = switchDelay;

    // Nero Angelo Fix
    {
        auto weapon = GetMeleeWeapon(actorData);

        if (IsNeroAngelo(actorData) && (weapon == WEAPON::YAMATO_FORCE_EDGE)) {
            if (forward) {
                Forward();
            } else if (back) {
                Back();
            }
        }
    }

    UpdateMeleeWeapon(actorData);

    UpdateForm(actorData);

    if (actorData.newPlayerIndex != 0) {
        return;
    } else if (actorData.newEntityIndex != ENTITY::MAIN) {
        return;
    }

    [&]() {
        auto name_5506 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
        if (!name_5506) {
            return;
        }
        name_5506 -= 0x180;
        auto hudTop    = *reinterpret_cast<byte8**>(name_5506 + 0x1B070);
        auto hudBottom = *reinterpret_cast<byte8**>(name_5506 + 0x1B078);


        if (HUD_UpdateWeaponIcon(HUD_BOTTOM::MELEE_WEAPON_1, GetMeleeWeapon(actorData))) {
            ChangeGunHudAnim_280120(hudBottom, 1, 0); // @Todo: Enums.
        }
    }();

    func_1EB0E0(actorData, 4);
}

template <typename T> void LinearRangedWeaponSwitchController(T& actorData, float switchDelay) {
    auto& playerData    = GetPlayerData(actorData);
    auto& characterData = GetCharacterData(actorData);

    bool update = false;

    {
        bool condition = IsControllerSwitchPressed(actorData, BINDING::SWITCH_BUTTON,
            static_cast<uint16>(actorData.buttons[0] | actorData.buttons[2]), CONTROLLER_SWITCH_HELD_OR_PRESSED);

        bool dantecondition = GetDanteDoppelSwitchCondition(actorData);
        // Doppelganger Weapon Switch
        if (actorData.newEntityIndex == ENTITY::MAIN) {
            if (condition || dantecondition) {
                return;
            }
        }
        else {
            if (!(condition || dantecondition)) {
                return;
            }
        }
    }

    if (0 < actorData.rangedWeaponSwitchTimeout) {
        return;
    } else if (characterData.rangedWeaponCount < 2) {
        return;
    }

    auto Forward = [&]() {
        if (characterData.rangedWeaponIndex == (characterData.rangedWeaponCount - 1)) {
            characterData.rangedWeaponIndex = 0;
        } else {
            characterData.rangedWeaponIndex++;
        }
        update = true;
    };

    auto Back = [&]() {
        if (characterData.rangedWeaponIndex == 0) {
            characterData.rangedWeaponIndex = (characterData.rangedWeaponCount - 1);
        } else {
            characterData.rangedWeaponIndex--;
        }
        update = true;
    };

    if (actorData.buttons[2] & GetBinding(BINDING::CHANGE_GUN)) {
        if (IsBackwardsSwitchActive(actorData)) {
            Back();
        } else {
            Forward();
        }
    }

    if (!update) {
        return;
    }

    actorData.rangedWeaponSwitchTimeout = switchDelay;

    UpdateRangedWeapon(actorData);

    if (actorData.newPlayerIndex != 0) {
        return;
    } else if (actorData.newEntityIndex != ENTITY::MAIN) {
        return;
    }

    [&]() {
        auto name_5615 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
        if (!name_5615) {
            return;
        }
        name_5615 -= 0x180;
        auto hudTop    = *reinterpret_cast<byte8**>(name_5615 + 0x1B070);
        auto hudBottom = *reinterpret_cast<byte8**>(name_5615 + 0x1B078);


        if (HUD_UpdateWeaponIcon(HUD_BOTTOM::RANGED_WEAPON_1, GetRangedWeapon(actorData))) {
            ChangeGunHudAnim_280120(hudBottom, 0, 0); // @Todo: Enums.
        }
    }();

    func_1EB0E0(actorData, 4);
}

// @Research: Consider weapon type template.
template <typename T> void AnalogMeleeWeaponSwitchController(T& actorData) {
    auto& characterData = GetCharacterData(actorData);

    auto& gamepad = GetGamepad(actorData.newGamepad);

	auto playerIndex = actorData.newPlayerIndex;

    auto leftStick = (activeCrimsonInput.weaponWheelStick[playerIndex] == LEFT_STICK);

    auto radius = (leftStick) ? gamepad.leftStickRadius : gamepad.rightStickRadius;
    auto pos    = (leftStick) ? gamepad.leftStickPosition : gamepad.rightStickPosition;

    uint8 meleeWeaponIndex = 2;
    uint8 meleeWeaponCount = characterData.meleeWeaponCount;

    bool update = false;

    bool forward = false;
    bool back    = false;

    auto Forward = [&]() {
        if (characterData.meleeWeaponIndex == (meleeWeaponCount - 1)) {
            characterData.meleeWeaponIndex = 0;
        } else {
            characterData.meleeWeaponIndex++;
        }
        update = true;

        forward = true;
    };

    auto Back = [&]() {
        if (characterData.meleeWeaponIndex == 0) {
            characterData.meleeWeaponIndex = (meleeWeaponCount - 1);
        } else {
            characterData.meleeWeaponIndex--;
        }
        update = true;

        back = true;
    };
    auto& playerData = GetPlayerData(actorData);
    {
        bool condition = IsControllerSwitchPressed(actorData, BINDING::SWITCH_BUTTON,
            static_cast<uint16>(actorData.buttons[0] | actorData.buttons[2]), CONTROLLER_SWITCH_HELD_OR_PRESSED);
        bool dantecondition = GetDanteDoppelSwitchCondition(actorData);
        // Doppelganger Weapon Switch
        if (actorData.newEntityIndex == ENTITY::MAIN) {
            if (condition || dantecondition) {
                return;
            }
        }
        else {
            if (!(condition || dantecondition)) {
                return;
            }
        }

        //if (actorData.newEntityIndex == ENTITY::MAIN) {
        //    if (condition) {
        //        //if(gamepad.buttons[2] & GetBinding(BINDING::CHANGE_DEVIL_ARMS))
        //            //activeCrimsonConfig.WeaponWheel.hide = true;
        //        return;
        //    }
        //    else {
        //        //if (gamepad.buttons[2] & GetBinding(BINDING::CHANGE_DEVIL_ARMS))
        //           // activeCrimsonConfig.WeaponWheel.hide = queuedCrimsonConfig.WeaponWheel.hide;
        //    }
        //}
        //else {
        //    if (!condition) {
        //        
        //        return;
        //    }
        //}
    }
    if (activeCrimsonInput.weaponWheelAnalogSwitching[playerIndex]) {
        if ((gamepad.buttons[0] & GetBinding(BINDING::CHANGE_DEVIL_ARMS))) {
			if (activeCrimsonInput.weaponWheelDisableCameraRotation[playerIndex] && !leftStick) {
				g_weaponWheelCameraLock[playerIndex] = true;
			}

            if (!(radius < RIGHT_STICK_DEADZONE)) {

                if (((pos <= -26214) && (pos >= -32768)) || ((pos <= 32767) && (pos >= 26214))) {

                    characterData.meleeWeaponIndex = 0;
                } else if ((pos < 26214) && (pos >= 13107)) {
                    if (meleeWeaponCount > 1) {
                        characterData.meleeWeaponIndex = 1;
                    }
                } else if ((pos < 13107) && (pos >= 0)) {
                    if (meleeWeaponCount > 2) {
                        characterData.meleeWeaponIndex = 2;
                    }
                } else if ((pos <= -1) && (pos > -13107)) {
                    if (meleeWeaponCount > 3) {
                        characterData.meleeWeaponIndex = 3;
                    }
                } else if ((pos <= -13107) && (pos > -26214)) {
                    if (meleeWeaponCount > 4) {
                        characterData.meleeWeaponIndex = 4;
                    }
                }
            }
        }
    }

    if (activeCrimsonInput.weaponWheelAnalogSwitching[playerIndex]) {
        if ((gamepad.buttons[0] & GetBinding(BINDING::CHANGE_GUN))) {
            if (TypeMatch<T, PlayerActorDataVergil>::value) {
                if (activeCrimsonInput.weaponWheelDisableCameraRotation[playerIndex] && !leftStick) {
                    g_weaponWheelCameraLock[playerIndex] = true;
                }


                if (!(radius < RIGHT_STICK_DEADZONE)) {

                    if (((pos <= -26214) && (pos >= -32768)) || ((pos <= 32767) && (pos >= 26214))) {

                        characterData.meleeWeaponIndex = 0;
                    } else if ((pos < 26214) && (pos >= 13107)) {
                        if (meleeWeaponCount > 1) {
                            characterData.meleeWeaponIndex = 1;
                        }
                    } else if ((pos < 13107) && (pos >= 0)) {
                        if (meleeWeaponCount > 2) {
                            characterData.meleeWeaponIndex = 2;
                        }
                    } else if ((pos <= -1) && (pos > -13107)) {
                        if (meleeWeaponCount > 3) {
                            characterData.meleeWeaponIndex = 3;
                        }
                    } else if ((pos <= -13107) && (pos > -26214)) {
                        if (meleeWeaponCount > 4) {
                            characterData.meleeWeaponIndex = 4;
                        }
                    }
                }
            }
        }
    }

    if (actorData.buttons[2] & GetBinding(BINDING::CHANGE_DEVIL_ARMS)) {
        if (IsBackwardsSwitchActive(actorData)) {
            Back();
        } else {
            Forward();
        }
    }

    if (actorData.buttons[2] & GetBinding(BINDING::CHANGE_GUN)) {
        if constexpr (TypeMatch<T, PlayerActorDataVergil>::value) {
            Back();
        }
    }


    // @Research: Consider !leftStick.


    /*if (IsNeroAngelo(actorData))
    {
            characterData.meleeWeaponIndex = 2;
    }*/

    // Nero Angelo Fix
    {
        auto weapon = GetMeleeWeapon(actorData);

        if (IsNeroAngelo(actorData) && (weapon == WEAPON::YAMATO_FORCE_EDGE)) {
            if (forward) {
                Forward();
            } else if (back) {
                Back();
            }
        }
    }


    if (characterData.lastMeleeWeaponIndex != characterData.meleeWeaponIndex) {
        characterData.lastMeleeWeaponIndex = characterData.meleeWeaponIndex;

        UpdateMeleeWeapon(actorData);

        UpdateForm(actorData);

        PlayWeaponSwitchSFX();
    }
}

template <typename T> void AnalogRangedWeaponSwitchController(T& actorData) {
    auto& characterData = GetCharacterData(actorData);

    auto& gamepad = GetGamepad(actorData.newGamepad);
	auto playerIndex = actorData.newPlayerIndex;

    auto leftStick = (activeCrimsonInput.weaponWheelStick[playerIndex] == LEFT_STICK);

    auto radius = (leftStick) ? gamepad.leftStickRadius : gamepad.rightStickRadius;
    auto pos    = (leftStick) ? gamepad.leftStickPosition : gamepad.rightStickPosition;

    uint8 rangedWeaponIndex = 0;
    uint8 rangedWeaponCount = characterData.rangedWeaponCount;
    bool update             = false;
    bool forward            = false;
    bool back               = false;

    auto Forward = [&]() {
        if (characterData.rangedWeaponIndex == (rangedWeaponCount - 1)) {
            characterData.rangedWeaponIndex = 0;
        } else {
            characterData.rangedWeaponIndex++;
        }
        update = true;

        forward = true;
    };

    auto Back = [&]() {
        if (characterData.rangedWeaponIndex == 0) {
            characterData.rangedWeaponIndex = (rangedWeaponCount - 1);
        } else {
            characterData.rangedWeaponIndex--;
        }
        update = true;

        back = true;
    };

    auto& playerData = GetPlayerData(actorData);
    {
        bool condition = IsControllerSwitchPressed(actorData, BINDING::SWITCH_BUTTON,
            static_cast<uint16>(actorData.buttons[0] | actorData.buttons[2]), CONTROLLER_SWITCH_HELD_OR_PRESSED);
        bool dantecondition = GetDanteDoppelSwitchCondition(actorData);
        // Doppelganger Weapon Switch
        if (actorData.newEntityIndex == ENTITY::MAIN) {
            if (condition || dantecondition) {
                return;
            }
        }
        else {
            if (!(condition || dantecondition)) {
                return;
            }
        }
        //if (actorData.newEntityIndex == ENTITY::MAIN) {
        //    if (condition) {
        //        return;
        //    }
        //} else {
        //    if (!condition) {
        //        return;
        //    }
        //}
    }

    if (activeCrimsonInput.weaponWheelAnalogSwitching[playerIndex]) {
        if ((gamepad.buttons[0] & GetBinding(BINDING::CHANGE_GUN))) {
            if (activeCrimsonInput.weaponWheelDisableCameraRotation[playerIndex] && !leftStick) {
                g_weaponWheelCameraLock[playerIndex] = true;
            }

            if (!(radius < RIGHT_STICK_DEADZONE)) {

                if (((pos <= -26214) && (pos >= -32768)) || ((pos <= 32767) && (pos >= 26214))) {

                    characterData.rangedWeaponIndex = 0;
                } else if ((pos < 26214) && (pos >= 13107)) {
                    if (rangedWeaponCount > 1) {
                        characterData.rangedWeaponIndex = 1;
                    }
                } else if ((pos < 13107) && (pos >= 0)) {
                    if (rangedWeaponCount > 2) {
                        characterData.rangedWeaponIndex = 2;
                    }
                } else if ((pos <= -1) && (pos > -13107)) {
                    if (rangedWeaponCount > 3) {
                        characterData.rangedWeaponIndex = 3;
                    }
                } else if ((pos <= -13107) && (pos > -26214)) {
                    if (rangedWeaponCount > 4) {
                        characterData.rangedWeaponIndex = 4;
                    }
                }
            }
        }
    }


    if (actorData.buttons[2] & GetBinding(BINDING::CHANGE_GUN)) {
        if (IsBackwardsSwitchActive(actorData)) {
            Back();
        } else {
            Forward();
        }
    }


    /*if (
            (
                    (pos <= -26214) &&
                    (pos >= -32768)) ||
            ((pos <= 32767) &&
             (pos >= 26214)))
    {
            rangedWeaponIndex = 0;
    }
    else if (
            (pos < 26214) &&
            (pos >= 13107))
    {
            rangedWeaponIndex = 1;
    }
    else if (
            (pos < 13107) &&
            (pos >= 0))
    {
            rangedWeaponIndex = 2;
    }
    else if (
            (pos <= -1) &&
            (pos > -13107))
    {
            rangedWeaponIndex = 3;
    }
    else if (
            (pos <= -13107) &&
            (pos > -26214))
    {
            rangedWeaponIndex = 4;
    }*/


    if (characterData.lastRangedWeaponIndex != characterData.rangedWeaponIndex) {
        characterData.lastRangedWeaponIndex = characterData.rangedWeaponIndex;

        UpdateRangedWeapon(actorData);

		if (characterData.character == CHARACTER::DANTE) {
			if (activeConfig.Actor.playerCount <= 1) {

				if (activeCrimsonConfig.SFX.changeGunSound == 1) {
					CrimsonSDL::PlayChangeGun();
				} else {
					FMOD_PlaySound(0, 12);
				}

			} else {
				if (activeCrimsonConfig.SFX.changeDevilArmSound == 1) {
					CrimsonSDL::PlayChangeGunMP();
				} else {
					CrimsonSDL::PlayChangeWeaponDMC3MP();
				}
			}
		}
    }
}

// Keyboard-specific direct weapon select — bypasses the linear cycling buttons.
// Checks the raw key and mouse state against the profile's direct weapon binds and jumps straight to the target slot.
template <typename T> void DirectWeaponSwitchKeyboardController(T& actorData) {
    auto& characterData = GetCharacterData(actorData);
    const CrimsonInput::BindPair* dwBinds = ActiveDirectWeaponBinds(activeCrimsonInput);

    // Edge-detection state: true = key was down last frame, so we ignore it this frame.
    static bool s_prevDown_melee[5] = {};
    static bool s_prevDown_ranged[5] = {};

    bool switched = false;
    bool wasMelee = false;

    // --- Melee weapon binds (indices 0-4) ---
    if (!switched) {
        for (int i = 0; i < 5; i++) {
            bool down = IsBindDown(dwBinds[i].slotA) || IsBindDown(dwBinds[i].slotB);
            if (down) {
                bool wasDown = s_prevDown_melee[i];
                s_prevDown_melee[i] = true;
                if (!wasDown) {
                    bool validSlot = (i < characterData.meleeWeaponCount) && (characterData.meleeWeapons[i] != WEAPON::VOID);
                    if (validSlot && characterData.meleeWeaponIndex != static_cast<uint8>(i)) {
                        characterData.meleeWeaponIndex = static_cast<uint8>(i);
                        switched = true;
                        wasMelee = true;
                        break;
                    }
                }
            } else {
                s_prevDown_melee[i] = false;
            }
        }
    }

    // --- Ranged weapon binds (indices 5-9) ---
    if (!switched) {
        for (int i = 0; i < 5; i++) {
            bool down = IsBindDown(dwBinds[5 + i].slotA) || IsBindDown(dwBinds[5 + i].slotB);
            if (down) {
                bool wasDown = s_prevDown_ranged[i];
                s_prevDown_ranged[i] = true;
                if (!wasDown) {
                    bool validSlot = (i < characterData.rangedWeaponCount) && (characterData.rangedWeapons[i] != WEAPON::VOID);
                    if (validSlot && characterData.rangedWeaponIndex != static_cast<uint8>(i)) {
                        characterData.rangedWeaponIndex = static_cast<uint8>(i);
                        switched = true;
                        wasMelee = false;
                        break;
                    }
                }
            } else {
                s_prevDown_ranged[i] = false;
            }
        }
    }

    if (!switched) return;

    actorData.meleeWeaponSwitchTimeout = CrimsonConfigGameplay::Gameplay::General::VANILLA_WEAPON_SWITCH_DELAY;

    UpdateMeleeWeapon(actorData);
    UpdateRangedWeapon(actorData);
    UpdateForm(actorData);

    characterData.lastMeleeWeaponIndex = characterData.meleeWeaponIndex;
    characterData.lastRangedWeaponIndex = characterData.rangedWeaponIndex;

    // Play the appropriate sound based on what kind of switch happened
    if (wasMelee) {
        if (activeConfig.Actor.playerCount <= 1) {
            if (activeCrimsonConfig.SFX.changeDevilArmSound == 1) {
                CrimsonSDL::PlayChangeDevilArm();
            } else {
                FMOD_PlaySound(0, 12);
            }
        } else {
            if (activeCrimsonConfig.SFX.changeDevilArmSound == 1) {
                CrimsonSDL::PlayChangeDevilArmMP();
            } else {
                CrimsonSDL::PlayChangeWeaponDMC3MP();
            }
        }
    } else {
        // Ranged switch — only for Dante (Vergil has no ranged)
        if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
            if (activeConfig.Actor.playerCount <= 1) {
                if (activeCrimsonConfig.SFX.changeGunSound == 1) {
                    CrimsonSDL::PlayChangeGun();
                } else {
                    FMOD_PlaySound(0, 12);
                }
            } else {
                if (activeCrimsonConfig.SFX.changeDevilArmSound == 1) {
                    CrimsonSDL::PlayChangeGunMP();
                } else {
                    CrimsonSDL::PlayChangeWeaponDMC3MP();
                }
            }
        }
    }
}

template <typename T> bool WeaponSwitchController(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return true;
    }
    if (InCutscene()) {
        CrimsonAnimation::Stop(actorBaseAddr);
        return true;
    }
    CrimsonAnimation::Update(actorBaseAddr);
    if ((actorBaseAddr == g_playerActorBaseAddrs[0]) || (actorBaseAddr == g_playerActorBaseAddrs[1])) {
        return true;
    }
    auto& actorData = *reinterpret_cast<T*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;
    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

    auto& playerData = GetPlayerData(actorData);

    auto& characterData = GetCharacterData(actorData);

    if (actorData.mode == ACTOR_MODE::MISSION_18) {
        //actorData.mode = ACTOR_MODE::DEFAULT;
        //return true;
    } else if (actorData.weaponSwitchLocked) {
        return false;
    }

    // NOTE(): usage example idk where to stick this properly
    //static EffekseerRefHandle particleHandle = EffekseerLoadEffect(L"Sample\\00_Version16\\Aura01.efkefc", 100.0f);
    //if ((ImGui::GetFrameCount() % 220) == 0) {
    //    EffekseerHandle particle = EffekseerPlayEffect(particleHandle, actorData.position, actorData);
    //}
    CrimsonGameplay::UpdateRevivePlayer(actorBaseAddr);
	StyleSwitchController(actorBaseAddr);
    CharacterSwitchController();
    CrimsonGameplay::CharSwitchTeleportController(actorBaseAddr);
    CrimsonGameplay::UpdateCrimsonPlayerData();
    CrimsonGameplay::EcstasyLockController(actorBaseAddr);
    CrimsonShootingStar::Update(actorBaseAddr);
    CrimsonAerialTweaks::Update(actorBaseAddr);
    if (actorData.character == CHARACTER::VERGIL && actorData.cloneActorBaseAddr) {
        // Mirage clone never comes through here on its own
        CrimsonAnimation::Update(actorData.cloneActorBaseAddr);
        CrimsonShootingStar::Update(actorData.cloneActorBaseAddr);
        CrimsonAerialTweaks::Update(actorData.cloneActorBaseAddr);
        if (actorData.newEntityIndex == ENTITY::MAIN && actorData.doppelganger) {
            CrimsonGameplay::FixAirStingerCancelTime(actorData.cloneActorBaseAddr);
            CrimsonGameplay::AirStingerJumpCancel(actorData.cloneActorBaseAddr);
        }
    }
    CrimsonPatches::DisableHeightRestriction(activeCrimsonGameplay.Gameplay.General.disableHeightRestriction);
    CrimsonPatches::ImprovedBufferedReversals(activeCrimsonGameplay.Gameplay.General.improvedBufferedReversals);
    CrimsonPatches::IncreasedJCSpheres(activeCrimsonGameplay.Gameplay.General.increasedJCSpheres);
    CrimsonPatches::DisableJCRestriction(activeCrimsonGameplay.Gameplay.General.disableJCRestriction);
    CrimsonPatches::BulletStop(activeCrimsonGameplay.Gameplay.Dante.bulletStop);
    CrimsonPatches::RainstormLift(activeCrimsonGameplay.Gameplay.Dante.rainstormLift);
    //Base off extra moves and whether we have swordmaster lvl 4
    CrimsonPatches::ReduceAirTornadoDamage(activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::SWORDMASTER_MODDED_MOVES]);
    CrimsonGameplay::BulletMagnetism(actorBaseAddr);
    CrimsonGameplay::DanteDownertia(actorBaseAddr);
    CrimsonGameplay::DanteStingerInputCrazyCombo(actorBaseAddr);
    CrimsonGameplay::FixAirStingerCancelTime(actorBaseAddr);
    CrimsonGameplay::VergilRisingStar(actorBaseAddr);
    CrimsonGameplay::VergilYamatoHighTime(actorBaseAddr);
	CrimsonGameplay::VergilJudgementCutRework(actorBaseAddr);
    CrimsonGameplay::VergilDownertia(actorBaseAddr);
    CrimsonGameplay::VergilRoundTripDuration(actorBaseAddr);
    CrimsonGameplay::LastEventStateQueue(actorBaseAddr);
    CrimsonGameplay::DTInfusedRoyalguardController(actorBaseAddr);
    CrimsonGameplay::DetectCloseToEnemy(actorBaseAddr);
    CrimsonGameplay::GroundTrickFlagSet(actorBaseAddr);
    CrimsonGameplay::BoBPartnerTeleport(actorBaseAddr);
    CrimsonGameplay::TeleportToPartyLeader(actorBaseAddr);
    CrimsonFX::StyleRankHudFadeoutController();
    CrimsonFX::DelayedComboFXController(actorBaseAddr);
    CrimsonGameplay::DanteDriveRework(actorBaseAddr);
    CrimsonGameplay::DanteShotgunBackslide(actorBaseAddr);
    
    if (sessionData.unlockDevilTrigger) {
        CrimsonFX::DTExplosionFXController(actorBaseAddr);
    }
    ResetMotionStateLegacy(actorBaseAddr);
    
    CrimsonFX::RoyalBlockFX(actorBaseAddr);
    CrimsonFX::CalculateViewProperties(actorBaseAddr);
    CrimsonSDL::SetAllSFXDistance(playerIndex, crimsonPlayer[playerIndex].playerScreenAngle, crimsonPlayer[playerIndex].cameraPlayerDistanceClamped);
    
	CrimsonGameplay::ArtemisAirLoopGuard(actorBaseAddr);

	if (activeCrimsonGameplay.Gameplay.Dante.improvedCancels) {
		CrimsonGameplay::ImprovedCancelsDanteController(actorBaseAddr);
        CrimsonGameplay::ImprovedCancelsRoyalguardController(actorBaseAddr);
        CrimsonGameplay::ImprovedCancelsRoyalguardController(actorData.cloneActorBaseAddr);
	}

	if (activeCrimsonGameplay.Gameplay.Vergil.darkslayerTrickCancels) {
        CrimsonGameplay::DarkslayerCancelsVergilController(actorBaseAddr);
	}
    CrimsonGameplay::AirStingerJumpCancel(actorBaseAddr);

    if (actorData.eventData[0].event == ACTOR_EVENT::JUMP_CANCEL) {
        actorData.airSwordAttackCount = 0;
    }

    const bool isActiveMain = (actorData.newCharacterIndex == playerData.activeCharacterIndex) &&
        (actorData.newEntityIndex == ENTITY::MAIN);

    if (isActiveMain) {
        g_weaponWheelCameraLock[actorData.newPlayerIndex] = false;
    }

    const bool weaponWheelEnabled = HUD_WeaponWheelEnabled();
    if (isActiveMain && weaponWheelEnabled) {

        DirectWeaponSwitchKeyboardController(actorData);

        AnalogMeleeWeaponSwitchController(actorData);
        AnalogRangedWeaponSwitchController(actorData);

    } else {
        const float switchDelay = weaponWheelEnabled
            ? CrimsonConfigGameplay::Gameplay::General::VANILLA_WEAPON_SWITCH_DELAY
            : activeCrimsonGameplay.Gameplay.General.vanillaWeaponSwitchDelay;
        const auto previousMeleeWeaponIndex = characterData.meleeWeaponIndex;
        LinearMeleeWeaponSwitchController(actorData, switchDelay);

        if (isActiveMain && characterData.meleeWeaponIndex != previousMeleeWeaponIndex) {
            characterData.lastMeleeWeaponIndex = characterData.meleeWeaponIndex;
        }

        if constexpr (TypeMatch<T, PlayerActorDataDante>::value) {
            const auto previousRangedWeaponIndex = characterData.rangedWeaponIndex;
            LinearRangedWeaponSwitchController(actorData, switchDelay);

            if (isActiveMain && characterData.rangedWeaponIndex != previousRangedWeaponIndex) {
                characterData.lastRangedWeaponIndex = characterData.rangedWeaponIndex;
            }
        }
    }

    if (isActiveMain && actorData.newPlayerIndex == 0) {
        g_disableCameraRotation = g_weaponWheelCameraLock[0];
    }

    return true;
}

bool IsBossVergilActive(EnemyActorDataVergil& actorData) {
    using namespace EVENT_BOSS_VERGIL;

    switch (actorData.event) {
    case TAUNT:
    case DAMAGE:
    case BLOCK:
    case DAMAGE_2:
    case DAMAGE_3:
    case DAMAGE_4:
    case DAMAGE_5:
    case STRONG_SHIELD:
    case YAMATO_SUPER_JUDGEMENT_CUT:
    case YAMATO_SUPER_JUDGEMENT_CUT_FOLLOW:
    case SHIELD:
    case YAMATO_DEFLECT:
    case REST_IN_PEACE: {
        return true;
    }
    }

    return false;
}

bool IsBossLadyActive(EnemyActorDataLady& actorData) {
    using namespace EVENT_BOSS_LADY;

    switch (actorData.event) {
    case SMG_ROUNDHOUSE:
    case KALINA_ANN_CHARGED_SHOT:
    case KALINA_ANN_HYSTERIC:
    case KALINA_ANN_HOOK:
    case GRENADE_THROW:
    case FALL_BACK_SHOOT:
    case FALL_BACK_RECOVER:
    case FALL_BACK_RECOVER_CROSSBOW:
    case TROOPER_ROLL:
    case WHEEL_BACK:
    case WHEEL_RIGHT:
    case WHEEL_LEFT:
    case PISTOL_RELOAD:
    case SMG_RELOAD: {
        return true;
    }
    }

    return false;
}



template <typename T> bool CanQueueMeleeAttack(T& actorData) {
    using namespace NEXT_ACTION_REQUEST_POLICY;

    auto& policy = actorData.nextActionRequestPolicy[MELEE_ATTACK];

    if ((policy == BUFFER) || (policy == EXECUTE)) {
        return true;
    }

    return false;
}

template <typename T> bool CanQueueStyleAction(T& actorData) {
    using namespace NEXT_ACTION_REQUEST_POLICY;

    switch (actorData.style) {
    case STYLE::SWORDMASTER:
    case STYLE::GUNSLINGER: {
        auto& policy = actorData.nextActionRequestPolicy[SWORDMASTER_GUNSLINGER];

        if ((policy == BUFFER) || (policy == EXECUTE)) {
            return true;
        }

        break;
    }
    case STYLE::TRICKSTER: {
        auto& policy = actorData.nextActionRequestPolicy[TRICKSTER_DARK_SLAYER];

        if ((policy == BUFFER) || (policy == EXECUTE)) {
            return true;
        }

        break;
    }
    case STYLE::ROYALGUARD: {
        auto& policy = actorData.nextActionRequestPolicy[ROYALGUARD];

        if ((policy == BUFFER) || (policy == EXECUTE)) {
            return true;
        }

        break;
    }
    }

    return false;
}

bool g_charSwitchDelayedHide = false; 

//Runtime only, loadout 0 is the character slot 0 weapons.
static uint8 g_activeLoadoutIndex[PLAYER_COUNT] = {};
//Bumped on every loadout swap, read by the weapon wheels to follow the new weapon.
uint32 g_loadoutSwapSerial[PLAYER_COUNT] = {};
//Weapon slot each loadout was left on, so swapping back keeps the blade/gun you had.
static uint8 g_loadoutMeleeIndex[PLAYER_COUNT][LOADOUT_COUNT] = {};
static uint8 g_loadoutRangedIndex[PLAYER_COUNT][LOADOUT_COUNT] = {};

static void ResetLoadoutSlots(uint8 playerIndex) {
    old_for_all(uint8, loadoutIndex, LOADOUT_COUNT) {
        g_loadoutMeleeIndex[playerIndex][loadoutIndex]  = 0;
        g_loadoutRangedIndex[playerIndex][loadoutIndex] = 0;
    }
}

//Queued can already sit on the other profile until the next room, read the one we're playing.
static PlayerData& GetLoadoutSourceData(uint8 playerIndex) {
    return queuedConfig.Actor.playerProfileData[playerIndex].playerData[ClampProfileIndex(activeConfig.Actor.playerProfileData[playerIndex].profileIndex)];
}

//Writes one saved loadout into the live character data (main + clone), no actor refresh.
static bool ApplyLoadoutData(uint8 playerIndex, uint8 loadoutIndex) {
    auto& sourceData = GetLoadoutSourceData(playerIndex);
    auto& queuedMain = sourceData.characterData[0][ENTITY::MAIN];

    if (queuedMain.character != CHARACTER::DANTE && queuedMain.character != CHARACTER::VERGIL) {
        return false;
    }

    uint8 meleeWeaponCount;
    uint8 meleeWeapons[MELEE_WEAPON_COUNT];
    uint8 rangedWeaponCount;
    uint8 rangedWeapons[RANGED_WEAPON_COUNT];

    if (loadoutIndex == 0) {
        meleeWeaponCount = queuedMain.meleeWeaponCount;
        CopyMemory(meleeWeapons, queuedMain.meleeWeapons, sizeof(meleeWeapons));

        rangedWeaponCount = queuedMain.rangedWeaponCount;
        CopyMemory(rangedWeapons, queuedMain.rangedWeapons, sizeof(rangedWeapons));
    } else {
        auto& loadout = sourceData.extraLoadouts[loadoutIndex - 1];

        meleeWeaponCount = loadout.meleeWeaponCount;
        CopyMemory(meleeWeapons, loadout.meleeWeapons, sizeof(meleeWeapons));

        rangedWeaponCount = loadout.rangedWeaponCount;
        CopyMemory(rangedWeapons, loadout.rangedWeapons, sizeof(rangedWeapons));
    }

    auto applyLoadout = [&](CharacterData& characterData) {
        characterData.meleeWeaponCount = meleeWeaponCount;
        CopyMemory(characterData.meleeWeapons, meleeWeapons, sizeof(characterData.meleeWeapons));

        characterData.rangedWeaponCount = rangedWeaponCount;
        CopyMemory(characterData.rangedWeapons, rangedWeapons, sizeof(characterData.rangedWeapons));

        if (characterData.meleeWeaponIndex >= characterData.meleeWeaponCount) {
            characterData.meleeWeaponIndex = 0;
        }
        if (characterData.rangedWeaponIndex >= characterData.rangedWeaponCount) {
            characterData.rangedWeaponIndex = 0;
        }

        //The switch controllers re-fire on a mismatch, the loadout already applied.
        characterData.lastMeleeWeaponIndex  = characterData.meleeWeaponIndex;
        characterData.lastRangedWeaponIndex = characterData.rangedWeaponIndex;
    };

    applyLoadout(GetActiveCharacterData(playerIndex, 0, ENTITY::MAIN));
    applyLoadout(GetActiveCharacterData(playerIndex, 0, ENTITY::CLONE));

    return true;
}

//Pushes the applied loadout onto the live actors, model and weapon meshes.
static void RefreshLoadoutActors(uint8 playerIndex) {
    auto updateActor = [](byte8* baseAddr) {
        if (!baseAddr) {
            return;
        }
        auto& actorData = *reinterpret_cast<PlayerActorData*>(baseAddr);

        if (actorData.character == CHARACTER::VERGIL) {
            auto& vergilActorData = *reinterpret_cast<PlayerActorDataVergil*>(baseAddr);
            UpdateMeleeWeapon(vergilActorData);
            UpdateRangedWeapon(vergilActorData);
            UpdateForm(vergilActorData);
        } else {
            auto& danteActorData = *reinterpret_cast<PlayerActorDataDante*>(baseAddr);
            UpdateMeleeWeapon(danteActorData);
            UpdateRangedWeapon(danteActorData);
            UpdateForm(danteActorData);
        }
    };

    updateActor(GetNewActorData(playerIndex, 0, ENTITY::MAIN).baseAddr);
    updateActor(GetNewActorData(playerIndex, 0, ENTITY::CLONE).baseAddr);
}

//Swaps the live weapons for the next saved loadout, same character/costume/Style.
static void CycleLoadout(uint8 playerIndex) {
    auto& playerData = GetPlayerData(playerIndex);

    if (playerData.activeCharacterIndex != 0) {
        return;
    }

    auto& queuedMain = GetLoadoutSourceData(playerIndex).characterData[0][ENTITY::MAIN];

    if (queuedMain.character != CHARACTER::DANTE && queuedMain.character != CHARACTER::VERGIL) {
        return;
    }

    auto& mainNewActorData = GetNewActorData(playerIndex, 0, ENTITY::MAIN);
    if (!mainNewActorData.baseAddr) {
        return;
    }

    uint8 nextLoadoutIndex = (g_activeLoadoutIndex[playerIndex] + 1) % playerData.getLoadoutCount();

    auto& activeMain  = GetActiveCharacterData(playerIndex, 0, ENTITY::MAIN);
    auto& activeClone = GetActiveCharacterData(playerIndex, 0, ENTITY::CLONE);

    //Remember the slot the loadout we're leaving was on.
    g_loadoutMeleeIndex[playerIndex][g_activeLoadoutIndex[playerIndex]]  = activeMain.meleeWeaponIndex;
    g_loadoutRangedIndex[playerIndex][g_activeLoadoutIndex[playerIndex]] = activeMain.rangedWeaponIndex;

    uint8 previousMeleeIndex  = activeMain.meleeWeaponIndex;
    uint8 previousRangedIndex = activeMain.rangedWeaponIndex;

    //ApplyLoadoutData clamps these to the new counts.
    activeMain.meleeWeaponIndex  = g_loadoutMeleeIndex[playerIndex][nextLoadoutIndex];
    activeMain.rangedWeaponIndex = g_loadoutRangedIndex[playerIndex][nextLoadoutIndex];

    activeClone.meleeWeaponIndex  = activeMain.meleeWeaponIndex;
    activeClone.rangedWeaponIndex = activeMain.rangedWeaponIndex;

    if (!ApplyLoadoutData(playerIndex, nextLoadoutIndex)) {
        activeMain.meleeWeaponIndex  = previousMeleeIndex;
        activeMain.rangedWeaponIndex = previousRangedIndex;

        activeClone.meleeWeaponIndex  = previousMeleeIndex;
        activeClone.rangedWeaponIndex = previousRangedIndex;

        return;
    }

    g_activeLoadoutIndex[playerIndex] = nextLoadoutIndex;

    RefreshLoadoutActors(playerIndex);

    g_loadoutSwapSerial[playerIndex]++;

    auto& mainActorData = *reinterpret_cast<PlayerActorData*>(mainNewActorData.baseAddr);

    //Always the vanilla change weapon sound, ignores the Crimson SFX option.
    if (activeConfig.Actor.playerCount <= 1) {
        FMOD_PlaySound(0, 12);
    } else {
        CrimsonSDL::PlayChangeWeaponDMC3MP();
    }
    CrimsonFX::StartLoadoutSwitchOverlay(mainActorData);
}

//Re-applies the current loadout after a GUI edit, silently.
void SyncLiveLoadout(uint8 playerIndex) {
    auto& playerData = GetActivePlayerData(playerIndex);

    if (playerData.hotswapType == HOTSWAPTYPE::CHARACTER || playerData.hotswapType == HOTSWAPTYPE::TAGTEAM) {
        return;
    }

    if (g_activeLoadoutIndex[playerIndex] >= playerData.getLoadoutCount()) {
        g_activeLoadoutIndex[playerIndex] = 0;
    }

    if (playerData.activeCharacterIndex != 0) {
        return;
    }

    bool applied = ApplyLoadoutData(playerIndex, g_activeLoadoutIndex[playerIndex]);

    if (applied && g_scene == SCENE::GAME) {
        RefreshLoadoutActors(playerIndex);
    }
}
void CharacterSwitchController() {
    // ── Frame guard: run once per frame (called per-actor by WeaponSwitchController) ──
	static double lastTime = -1.0;
	double currentTime = CrimsonClock::Time();
	if (lastTime == currentTime) {
		return;
	}
	lastTime = currentTime;

    if (!activeConfig.Actor.enable || InCutscene()) {
        return;
    }

    old_for_all(uint8, playerIndex, activeConfig.Actor.playerCount) {

        // ── Skip players with nothing to swap 
        {
            auto& playerData = GetPlayerData(playerIndex);
            if (playerData.getCharacterCount() < 2 && playerData.getLoadoutCount() < 2) {
                continue;
            }
        }

        // ── Skip if current actor is Staggered or inside Nevan Kiss ──
        {
            auto& playerData = GetPlayerData(playerIndex);
            auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
            if (activeNewActorData.baseAddr) {
                auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
                auto currentEvent = activeActorData.eventData[0].event;
                if (currentEvent == ACTOR_EVENT::STAGGER || currentEvent == ACTOR_EVENT::NEVAN_KISS) {
                    continue;
                }
            }
        }

        // ── Process pending-hide timer (departing character stays visible for 2s then vanishes) ──
        if (g_charSwitchDelayedHide) {
            auto& pendingHide = crimsonPlayer[playerIndex].charSwitchPendingHide;
            if (pendingHide.pending) {
                pendingHide.timer += CrimsonClock::DeltaTime() * (crimsonPlayer[playerIndex].speed / g_FrameRateTimeMultiplier);

                // Trigger 180° turn + jump 100ms after switch.
                // Retry each frame until the JUMP event actually takes hold, as the
                // departing character may temporarily reject the event (busy, airborne etc.).
                if (!pendingHide.jumpTriggered && pendingHide.timer >= CharSwitchPendingHide::jumpDelay) {
                    auto& jumpCharacterData = GetCharacterData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                    auto& jumpNewActorData  = GetNewActorData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                    if (jumpNewActorData.baseAddr && jumpCharacterData.character < CHARACTER::MAX) {
                        auto& jumpActorData = *reinterpret_cast<PlayerActorData*>(jumpNewActorData.baseAddr);
                        jumpActorData.rotation += 0x8000; // half-turn (180 degrees)
                        CrimsonReversedCalls::TriggerCPlayerEvent_sub_1401E0800(
                            (uintptr_t)jumpNewActorData.baseAddr, ACTOR_EVENT::JUMP, 0, 0);
                        // Confirm the engine accepted the jump
                        if (jumpActorData.eventData[0].event == ACTOR_EVENT::JUMP) {
                            pendingHide.jumpTriggered = true;
                        }
                    } else {
                        pendingHide.jumpTriggered = true; // nothing to jump, stop retrying
                    }
                }

                // Re-enable collision after the initial 300ms disable window
                if (!pendingHide.collisionRestored && pendingHide.timer >= CharSwitchPendingHide::collisionDisableDuration) {
                    auto& hideCharacterData = GetCharacterData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                    auto& hideNewActorData  = GetNewActorData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                    hideNewActorData.enableCollision = true;
                    pendingHide.collisionRestored = true;
                }

                if (pendingHide.timer >= CharSwitchPendingHide::duration) {
                    auto& oldCharacterData = GetCharacterData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                    auto& oldNewActorData  = GetNewActorData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                    // Spawn Risingstar VFX at the departing character's world position.
                    // Pass nullptr so the effect stays in place after the actor teleports away.
                    if (oldNewActorData.baseAddr && oldCharacterData.character < CHARACTER::MAX) {
                        auto& oldActorData = *reinterpret_cast<PlayerActorData*>(oldNewActorData.baseAddr);
                        CrimsonEfk::PlayEffect(CrimsonEfkPreload::risingStar_PoseHit_Handle,
                            oldActorData.position.x, oldActorData.position.y, oldActorData.position.z, nullptr);
                    }
                    ToggleActor(oldCharacterData, oldNewActorData, false);
                    pendingHide.pending = false;
                }
            }
        }

        // INPUT DETECTION — two ways to request a character switch
        // ── Method A: Double-tap D-pad Up (ITEM_SCREEN binding) ──
        {
            auto& playerData = GetPlayerData(playerIndex);

            auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
            if (!activeNewActorData.baseAddr) {
                continue;
            }

            PollUpTap(playerIndex);

            // Double-tap confirmed: advance to next character. An outgoing doppelganger is dismissed in Update.
            auto& tapData = charSwitchDoubleTap[playerIndex];
            if (tapData.canChange) {
                tapData.trackerRunning = false;
                tapData.canChange = false;
                tapData.tapCount = 0;

                auto tapAge = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - tapData.lastTapTime).count();
                if (tapAge > tapData.bufferDuration) {
                    continue; // stale, e.g. the second tap landed during a stagger
                }

                // The incoming character may read Up as still freshly pressed for a moment.
                g_upTap[playerIndex].ignoreUntil = std::chrono::steady_clock::now() + std::chrono::milliseconds(250);

                // Loadout swapping keeps the character, only the weapons change.
                if (playerData.hotswapType == HOTSWAPTYPE::LOADOUT) {
                    //The first tap parked Dante on Trickster, put his own style back before cycling.
                    {
                        auto& state = charSwitchStyleState[playerIndex][playerData.activeCharacterIndex];
                        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::steady_clock::now() - state.styleChangeTime).count();
                        auto& activeMainNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

                        if (elapsed < 500 && state.preSwitchStyle >= 0 && activeMainNewActorData.baseAddr) {
                            auto& actorData = *reinterpret_cast<PlayerActorData*>(activeMainNewActorData.baseAddr);

                            if (actorData.style != state.preSwitchStyle) {
                                actorData.style = state.preSwitchStyle;
                                UpdateStyle(actorData);
                            }
                            if (state.preSwitchDarkslayer) {
                                CrimsonDarkslayer::Restore(activeMainNewActorData.baseAddr);
                            }

                            state.preSwitchStyle = -1;
                        }
                    }

                    CycleLoadout(playerIndex);
                    continue;
                }

                // If departing character briefly used Trickster/Darkslayer (<500ms),
                // mark for style reversion so they return to their original style
                {
                    auto& state = charSwitchStyleState[playerIndex][playerData.activeCharacterIndex];
                    auto now = std::chrono::steady_clock::now();
                    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                        now - state.styleChangeTime).count();
                    if (elapsed < 500) {
                        state.revertPending = true;
                    }
                }

                // Clear any previous pending-hide before starting a new switch
                if (g_charSwitchDelayedHide) {
                    auto& pendingHide = crimsonPlayer[playerIndex].charSwitchPendingHide;
                    if (pendingHide.pending) {
                        auto& prevCharacterData = GetCharacterData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                        auto& prevNewActorData  = GetNewActorData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                        ToggleActor(prevCharacterData, prevNewActorData, false);
                        pendingHide.pending = false;
                    }
                }

                // Cycle to next character (wrap around)
                playerData.characterIndex++;
                if (playerData.characterIndex >= playerData.getCharacterCount()) {
                    playerData.characterIndex = 0;
                }
            }
        }

        // ── Method B: Configurable Doppel Switch Button (single press with cooldown) ──
        if (activeCrimsonInput.switchButtonCharSwitch[playerIndex]) {
            auto& playerData = GetPlayerData(playerIndex);

            auto& leadNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
            if (!leadNewActorData.baseAddr) {
                continue;
            }
            auto& leadActorData = *reinterpret_cast<PlayerActorData*>(leadNewActorData.baseAddr);
            auto& gamepad = GetGamepad(leadActorData.newGamepad);

            bool condition = IsControllerSwitchPressed(leadActorData, BINDING::SWITCH_BUTTON,
                gamepad.buttons[0], CONTROLLER_SWITCH_HELD, true);

            // Time-based edge-trigger with cooldown to prevent rapid cycling.
            // Uses steady_clock (like Method A) so input noise after cooldown
            // expiry cannot cause spurious re-triggers.
            {
                using namespace std::chrono;
                auto now = steady_clock::now();

                static steady_clock::time_point s_lastSwitchTime[PLAYER_COUNT] = {};
                static bool                      s_switchArmed[PLAYER_COUNT] = {true, true, true, true};

                auto& armed    = s_switchArmed[playerIndex];
                auto& lastTime = s_lastSwitchTime[playerIndex];

                constexpr auto kCooldownMs = 300;

                if (condition && armed) {
                    auto elapsed = duration_cast<milliseconds>(now - lastTime).count();
                    if (elapsed >= kCooldownMs) {
                        armed    = false;
                        lastTime = now;

                        // Loadout swapping keeps the character, only the weapons change.
                        if (playerData.hotswapType == HOTSWAPTYPE::LOADOUT) {
                            CycleLoadout(playerIndex);
                            continue;
                        }

                        // Clear any previous pending-hide before starting a new switch
                        if (g_charSwitchDelayedHide) {
                            auto& pendingHide = crimsonPlayer[playerIndex].charSwitchPendingHide;
                            if (pendingHide.pending) {
                                auto& prevCharacterData = GetCharacterData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                                auto& prevNewActorData  = GetNewActorData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                                ToggleActor(prevCharacterData, prevNewActorData, false);
                                pendingHide.pending = false;
                            }
                        }

                        playerData.characterIndex++;
                        if (playerData.characterIndex >= playerData.getCharacterCount()) {
                            playerData.characterIndex = 0;
                        }
                    }
                } else if (!condition) {
                    // Only re-arm after the button has been released for at
                    // least the cooldown period, preventing input noise from
                    // accidentally re-arming the trigger.
                    auto elapsed = duration_cast<milliseconds>(now - lastTime).count();
                    if (elapsed >= kCooldownMs) {
                        armed = true;
                    }
                }
            }
        }

        // SWITCH EXECUTION — perform the actual character swap

        // ── Resolve references ──
        auto& playerData = GetPlayerData(playerIndex);

        auto& characterData       = GetCharacterData(playerIndex, playerData.characterIndex,       ENTITY::MAIN);
        auto& newActorData        = GetNewActorData(playerIndex, playerData.characterIndex,        ENTITY::MAIN);
        auto& activeCharacterData = GetCharacterData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
        auto& activeNewActorData  = GetNewActorData(playerIndex, playerData.activeCharacterIndex,   ENTITY::MAIN);
        auto& leadCharacterData   = GetCharacterData(playerIndex, 0,                               ENTITY::MAIN);
        auto& leadNewActorData    = GetNewActorData(playerIndex, 0,                                 ENTITY::MAIN);

        if (!leadNewActorData.baseAddr) {
            continue;
        }
        auto& leadActorData = *reinterpret_cast<PlayerActorData*>(leadNewActorData.baseAddr);

        if (!activeNewActorData.baseAddr || !newActorData.baseAddr) {
            continue;
        }
        auto& gamepad = GetGamepad(leadActorData.newGamepad);

        // ── Toggle input when characterIndex changes (pre-switch step) ──
        if (playerData.lastCharacterIndex != playerData.characterIndex) {
            playerData.lastCharacterIndex = playerData.characterIndex;

            if (activeCharacterData.character == CHARACTER::BOSS_LADY) {
                auto& activeActorData = *reinterpret_cast<EnemyActorDataLady*>(activeNewActorData.baseAddr);
            } else if (activeCharacterData.character == CHARACTER::BOSS_VERGIL) {
                auto& activeActorData = *reinterpret_cast<EnemyActorDataVergil*>(activeNewActorData.baseAddr);
            } else {
                auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
                // Enable input on incoming character, disable on outgoing
                ToggleInput(activeActorData, (playerData.characterIndex == playerData.activeCharacterIndex) ? true : false);
            }
        }

        // ── 500ms game-speed cooldown between character switches ──
        static float s_charSwitchCooldown[PLAYER_COUNT] = {};

        // Advance the cooldown accumulator each frame (respects game speed)
        if (s_charSwitchCooldown[playerIndex] > 0.0f) {
            s_charSwitchCooldown[playerIndex] -= CrimsonClock::DeltaTime() * (leadActorData.speed / g_FrameRateTimeMultiplier);
            if (s_charSwitchCooldown[playerIndex] < 0.0f) {
                s_charSwitchCooldown[playerIndex] = 0.0f;
            }
        }

        // ── No switch pending — already on the requested character ──
        if (playerData.characterIndex == playerData.activeCharacterIndex) {
            continue;
        }

        // ── Enforce the 500ms game-speed cooldown ──
        if (s_charSwitchCooldown[playerIndex] > 0.0f) {
            // Cooldown still active — cancel the pending switch
            playerData.characterIndex = playerData.activeCharacterIndex;
            continue;
        }

        // ── Lambda: snapshot HP/DT from outgoing character before swap ──
        auto UpdateHitMagicPoints = [&]() {
            auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
            if (!activeNewActorData.baseAddr) {
                return;
            }
            auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
            g_hitPoints[playerIndex]   = activeActorData.hitPoints;
            g_magicPoints[playerIndex] = activeActorData.magicPoints;
        };

        // ── Lambda: execute the swap (deactivate old, activate new, update HUD) ──
        auto Update = [&]() {
            uint8 outgoingCharacterIndex = playerData.activeCharacterIndex; // save before we change it
            playerData.activeCharacterIndex = playerData.characterIndex;
            s_charSwitchCooldown[playerIndex] = 0.5f;

            if (activeNewActorData.baseAddr && activeCharacterData.character < CHARACTER::MAX) {
                DismissDoppelgangerOnCharacterSwitch(*reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr));
            }

            if (g_charSwitchDelayedHide) {
                // Start delayed hide for outgoing character (keep visible, freeze inputs, hide after 2s)
                {
                    auto& pendingHide = crimsonPlayer[playerIndex].charSwitchPendingHide;
                    // If there was a previous pending hide, force-hide it now
                    if (pendingHide.pending) {
                        auto& prevCharacterData = GetCharacterData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                        auto& prevNewActorData  = GetNewActorData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                        ToggleActor(prevCharacterData, prevNewActorData, false);
                    }
                    // Setup the new pending hide for the outgoing character
                    pendingHide.pending = true;
                    pendingHide.timer = 0.0f;
                    pendingHide.characterIndex = outgoingCharacterIndex;
                    pendingHide.collisionRestored = false;
                    pendingHide.jumpTriggered = false;

                    // Freeze inputs and keep visibility for the outgoing character
                    if (activeNewActorData.baseAddr) {
                        if (activeCharacterData.character == CHARACTER::BOSS_LADY) {
                            activeNewActorData.visibility = Visibility_Default;
                            activeNewActorData.enableCollision = false;
                        } else if (activeCharacterData.character == CHARACTER::BOSS_VERGIL) {
                            activeNewActorData.visibility = Visibility_Default;
                            activeNewActorData.enableCollision = false;
                        } else {
                            auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
                            ToggleInput(activeActorData, false);
                            activeNewActorData.visibility = Visibility_Default;
                            activeActorData.visibility = (g_quicksilver) ? 2 : 1;
                            activeNewActorData.enableCollision = false;
                            activeActorData.shadow = 0;
                        }
                    }
                }
            } else {
                // Original instant-hide behavior
                ToggleActor(activeCharacterData, activeNewActorData, false);
            }
            // Activate incoming character
            ToggleActor(characterData, newActorData, true);

            // Revert style on incoming character if they were quick-swapped away earlier
            {
                auto& state = charSwitchStyleState[playerIndex][playerData.activeCharacterIndex];
                if (state.revertPending && state.preSwitchStyle >= 0 && newActorData.baseAddr) {
                    auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
                    if (actorData.style != state.preSwitchStyle) {
                        actorData.style = state.preSwitchStyle;
                        UpdateStyle(actorData);
                    }
                    if (state.preSwitchDarkslayer) {
                        CrimsonDarkslayer::Restore(newActorData.baseAddr);
                    }
                    state.revertPending = false;
                }
            }

            // Update HUD and main actor for player 0
            [&]() {
                if (playerIndex != 0) {
                    return;
                }
                if (!newActorData.baseAddr) {
                    return;
                }
                auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

                if (characterData.character >= CHARACTER::MAX) {
                    SetMainActor(leadActorData);
                    return;
                }

                SetMainActor(actorData);

                // Refresh all HUD elements for the new character
                HUD_UpdateStyleIcon(actorData.style, characterData.character, CrimsonDarkslayer::IsActive(actorData));
                HUD_UpdateHPBar(characterData.character);
                HUD_UpdateLockOn(characterData.character);
                HUD_UpdateDevilTriggerGauge(characterData.character);
                HUD_UpdateDevilTriggerLightning(characterData.character);
                HUD_UpdateDevilTriggerExplosion(characterData.character);

                // Restore Dante's weapon indices
                if (actorData.character == CHARACTER::DANTE) {
                    auto meleeWeapon = GetMeleeWeapon(actorData);
                    auto rangedWeapon = GetRangedWeapon(actorData);
                    actorData.meleeWeaponIndex = meleeWeapon;
                    actorData.rangedWeaponIndex = rangedWeapon;
                }
            }();

            // If the new active character is a boss, enable lock-on on lead actor
            {
                auto& activeCharacterData = GetCharacterData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
                if ((activeCharacterData.character == CHARACTER::BOSS_LADY) ||
                    (activeCharacterData.character == CHARACTER::BOSS_VERGIL)) {
                    leadActorData.newButtonMask = GetBinding(BINDING::LOCK_ON) | GetBinding(BINDING::CHANGE_TARGET);
                }
            }
        };


        // DISPATCH — choose switch pathway based on outgoing character's state
        static vec4 lastPosition[PLAYER_COUNT] = {};

        // ── Boss Lady / Boss Vergil: simple instant swap ──
        if (activeCharacterData.character == CHARACTER::BOSS_LADY) {
            auto& activeActorData = *reinterpret_cast<EnemyActorDataLady*>(activeNewActorData.baseAddr);
            if (IsBossLadyActive(activeActorData)) {
                continue;
            } else {
                Update();
            }
        } else if (activeCharacterData.character == CHARACTER::BOSS_VERGIL) {
            auto& activeActorData = *reinterpret_cast<EnemyActorDataVergil*>(activeNewActorData.baseAddr);
            if (IsBossVergilActive(activeActorData)) {
                continue;
            } else {
                Update();
            }
        } else {
            // ── Standard character (Dante/Vergil) ──
            auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
            auto& actorData       = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

            if (IsActive(activeActorData)) {
                // Outgoing character IS mid-action -> buffered-attack switch


                // Path 1: Melee-buffered switch (melee button held during swap)
                if (CanQueueMeleeAttack(activeActorData) && (gamepad.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) &&
                    (GetNextMeleeAction(activeCharacterData, activeNewActorData, characterData, newActorData) > 0)) {
                    UpdateHitMagicPoints();
                    lastPosition[playerIndex] = activeActorData.position;
                    EndMotion(activeActorData);
                    Update();
                    CopyState(activeCharacterData, activeNewActorData, characterData, newActorData);
                    SetNextMeleeAction(activeCharacterData, activeNewActorData, characterData, newActorData);
                    actorData.position = vec4(lastPosition[playerIndex].x, lastPosition[playerIndex].y, lastPosition[playerIndex].z, lastPosition[playerIndex].a);

                    // Queue Air Trick teleport for the incoming character
                    {
                        auto& tpData = crimsonPlayer[playerIndex].charSwitchTeleport;
                        tpData.targetX = lastPosition[playerIndex].x;
                        tpData.targetY = lastPosition[playerIndex].y;
                        tpData.targetZ = lastPosition[playerIndex].z;
                        tpData.setupDone = false;
                        tpData.outgoingWasGrounded = !(activeActorData.state & STATE::IN_AIR);
                        tpData.storedHorizontalPull = activeActorData.horizontalPull;
                        tpData.storedHorizontalPullMultiplier = activeActorData.horizontalPullMultiplier;
                        tpData.storedInertiaRotation = activeActorData.inertiaRotation;
                        tpData.hasStoredInertia = true;
                        tpData.pending = true;
                    }

                // Path 2: Style-buffered switch (style button held during swap)
                } else if (CanQueueStyleAction(activeActorData) && (gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) &&
                    (GetNextStyleAction(activeCharacterData, activeNewActorData, characterData, newActorData) > 0)) {
                    UpdateHitMagicPoints();
                    lastPosition[playerIndex] = activeActorData.position;
                    EndMotion(activeActorData);
                    Update();
                    CopyState(activeCharacterData, activeNewActorData, characterData, newActorData);
                    SetNextStyleAction(activeCharacterData, activeNewActorData, characterData, newActorData);
                    actorData.position = vec4(lastPosition[playerIndex].x, lastPosition[playerIndex].y, lastPosition[playerIndex].z, lastPosition[playerIndex].a);

                    // Queue Air Trick teleport for the incoming character
                    {
                        auto& tpData = crimsonPlayer[playerIndex].charSwitchTeleport;
                        tpData.targetX = lastPosition[playerIndex].x;
                        tpData.targetY = lastPosition[playerIndex].y;
                        tpData.targetZ = lastPosition[playerIndex].z;
                        tpData.setupDone = false;
                        tpData.outgoingWasGrounded = !(activeActorData.state & STATE::IN_AIR);
                        tpData.storedHorizontalPull = activeActorData.horizontalPull;
                        tpData.storedHorizontalPullMultiplier = activeActorData.horizontalPullMultiplier;
                        tpData.storedInertiaRotation = activeActorData.inertiaRotation;
                        tpData.hasStoredInertia = true;
                        tpData.pending = true;
                    }

                // Path 3: Active but no buffered attack queued (e.g. Vergil has no
                // style actions) -- still swap with position copy and teleport.
                } else {
                    UpdateHitMagicPoints();
                    lastPosition[playerIndex] = activeActorData.position;
                    EndMotion(activeActorData);
                    Update();
                    CopyState(activeCharacterData, activeNewActorData, characterData, newActorData, CopyStateFlags_FixPermissions);
                    actorData.position = vec4(lastPosition[playerIndex].x, lastPosition[playerIndex].y, lastPosition[playerIndex].z, lastPosition[playerIndex].a);

                    // Queue Air Trick teleport for the incoming character
                    {
                        auto& tpData = crimsonPlayer[playerIndex].charSwitchTeleport;
                        tpData.targetX = lastPosition[playerIndex].x;
                        tpData.targetY = lastPosition[playerIndex].y;
                        tpData.targetZ = lastPosition[playerIndex].z;
                        tpData.setupDone = false;
                        tpData.outgoingWasGrounded = !(activeActorData.state & STATE::IN_AIR);
                        tpData.storedHorizontalPull = activeActorData.horizontalPull;
                        tpData.storedHorizontalPullMultiplier = activeActorData.horizontalPullMultiplier;
                        tpData.storedInertiaRotation = activeActorData.inertiaRotation;
                        tpData.hasStoredInertia = true;
                        tpData.pending = true;
                    }
                }
            } else {
                // Outgoing character is IDLE -> instant position swap
                UpdateHitMagicPoints();
                lastPosition[playerIndex] = activeActorData.position;
                CopyState(activeCharacterData, activeNewActorData, characterData, newActorData, CopyStateFlags_FixPermissions);
                Update();
                actorData.position = vec4(lastPosition[playerIndex].x, lastPosition[playerIndex].y, lastPosition[playerIndex].z, lastPosition[playerIndex].a);

                // Queue Air Trick teleport for the incoming character
                {
                    auto& tpData = crimsonPlayer[playerIndex].charSwitchTeleport;
                    tpData.targetX = lastPosition[playerIndex].x;
                    tpData.targetY = lastPosition[playerIndex].y;
                    tpData.targetZ = lastPosition[playerIndex].z;
                    tpData.setupDone = false;
                    tpData.outgoingWasGrounded = !(activeActorData.state & STATE::IN_AIR);
                    tpData.storedHorizontalPull = activeActorData.horizontalPull;
                    tpData.storedHorizontalPullMultiplier = activeActorData.horizontalPullMultiplier;
                    tpData.storedInertiaRotation = activeActorData.inertiaRotation;
                    tpData.hasStoredInertia = true;
                    tpData.pending = true;
                }
            }
        }
    }
    //candidate 2
    old_for_all(uint8, playerIndex, activeConfig.Actor.playerCount){old_for_all(uint8, characterIndex, CHARACTER_COUNT){
        old_for_all(uint8, entityIndex, ENTITY_COUNT){auto& playerData = GetPlayerData(playerIndex);

    auto& characterData = GetCharacterData(playerIndex, characterIndex, entityIndex);
    auto& newActorData  = GetNewActorData(playerIndex, characterIndex, entityIndex);

    auto& activeCharacterData = GetCharacterData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
    auto& activeNewActorData  = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

    auto& leadCharacterData = GetCharacterData(playerIndex, 0, ENTITY::MAIN);
    auto& leadNewActorData  = GetNewActorData(playerIndex, 0, ENTITY::MAIN);

    auto& mainCharacterData = GetCharacterData(playerIndex, characterIndex, ENTITY::MAIN);
    auto& mainNewActorData  = GetNewActorData(playerIndex, characterIndex, ENTITY::MAIN);


    if (!leadNewActorData.baseAddr) {
        continue;
    }
    auto& leadActorData = *reinterpret_cast<PlayerActorData*>(leadNewActorData.baseAddr);

    auto& gamepad = GetGamepad(leadActorData.newGamepad);

    vec4* activePositionAddr = 0;
    vec4* positionAddr       = 0;

    uint16* activeRotationAddr = 0;
    uint16* rotationAddr       = 0;

    CollisionDataActor* activeCollisionDataAddr = 0;
    CollisionDataActor* collisionDataAddr       = 0;

    if (!newActorData.baseAddr) {
        continue;
    }

    // Check if character is active character.

    if ((characterIndex == playerData.activeCharacterIndex) && (entityIndex == ENTITY::MAIN)) {
        continue;
    }

    // ── Skip pending-hide characters so they stay frozen at switch position ──
    if (g_charSwitchDelayedHide) {
        auto& pendingHide = crimsonPlayer[playerIndex].charSwitchPendingHide;
        if (pendingHide.pending && characterIndex == pendingHide.characterIndex && entityIndex == ENTITY::MAIN) {
            continue;
        }
    }

    auto IsDoppelgangerActive = [&]() -> bool {
        if (mainCharacterData.character >= CHARACTER::MAX) {
            return false;
        }

        if (!mainNewActorData.baseAddr) {
            return false;
        }
        auto& mainActorData = *reinterpret_cast<PlayerActorData*>(mainNewActorData.baseAddr);

        return mainActorData.doppelganger;
    };

    if ((characterData.character < CHARACTER::MAX) && (entityIndex == ENTITY::CLONE) && IsDoppelgangerActive()) {
        continue;
    }

    if (activeCharacterData.character == CHARACTER::BOSS_LADY) {
        auto& activeActorData = *reinterpret_cast<EnemyActorDataLady*>(activeNewActorData.baseAddr);

        activePositionAddr = &activeActorData.position;
        activeRotationAddr = &activeActorData.rotation2;
        /*
        Lady uses another variable for rotation and writes it to the default one.

        dmc3.exe+1711DA - 0FBF 86 205A0000  - movsx eax,word ptr [rsi+00005A20]
        dmc3.exe+1711E1 - 66 89 86 C0000000 - mov [rsi+000000C0],ax
        */
        activeCollisionDataAddr = &activeActorData.collisionData;
    } else if (activeCharacterData.character == CHARACTER::BOSS_VERGIL) {
        auto& activeActorData = *reinterpret_cast<EnemyActorDataVergil*>(activeNewActorData.baseAddr);

        activePositionAddr      = &activeActorData.position;
        activeRotationAddr      = &activeActorData.rotation;
        activeCollisionDataAddr = &activeActorData.collisionData;
    } else {
        auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);

        activePositionAddr      = &activeActorData.position;
        activeRotationAddr      = &activeActorData.rotation;
        activeCollisionDataAddr = &activeActorData.collisionData;
    }

    if (characterData.character == CHARACTER::BOSS_LADY) {
        auto& actorData = *reinterpret_cast<EnemyActorDataLady*>(newActorData.baseAddr);

        positionAddr = &actorData.position;
        rotationAddr = &actorData.rotation2;
        /*
        Lady uses another variable for rotation and writes it to the default one.

        dmc3.exe+1711DA - 0FBF 86 205A0000  - movsx eax,word ptr [rsi+00005A20]
        dmc3.exe+1711E1 - 66 89 86 C0000000 - mov [rsi+000000C0],ax
        */
        collisionDataAddr = &actorData.collisionData;
    } else if (characterData.character == CHARACTER::BOSS_VERGIL) {
        auto& actorData = *reinterpret_cast<EnemyActorDataVergil*>(newActorData.baseAddr);

        positionAddr      = &actorData.position;
        rotationAddr      = &actorData.rotation;
        collisionDataAddr = &actorData.collisionData;
    } else {
        auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

        positionAddr      = &actorData.position;
        rotationAddr      = &actorData.rotation;
        collisionDataAddr = &actorData.collisionData;
    }

    // Position

    [&]() {
        if (!activePositionAddr || !positionAddr) {
            return;
        }

        auto& activePosition = *activePositionAddr;
        auto& position       = *positionAddr;

        position   = activePosition;
        position.a = 1.0f;
    }();

    // Rotation

    [&]() {
        if (!activeRotationAddr || !rotationAddr) {
            return;
        }

        auto& activeRotation = *activeRotationAddr;
        auto& rotation       = *rotationAddr;

        rotation = activeRotation;
    }();

    // CollisionData

    [&]() {
        if (!activeCollisionDataAddr || !collisionDataAddr) {
            return;
        }

        auto& activeCollisionData = *activeCollisionDataAddr;
        auto& collisionData       = *collisionDataAddr;

        auto activeMetadataAddr = activeCollisionData.metadataAddr;
        auto metadataAddr       = collisionData.metadataAddr;

        if (!activeMetadataAddr || !metadataAddr) {
            return;
        }

        auto& activeMetadata = *activeMetadataAddr;
        auto& metadata       = *metadataAddr;

        vec4& matrixPos = *reinterpret_cast<vec4*>(&metadata.matrix1[12]);
        vec4& activeMatrixPos = *reinterpret_cast<vec4*>(&activeMetadata.matrix1[12]);

        metadata.pos2[0] = activeMetadata.pos2[0];
        metadata.pos2[1] = activeMetadata.pos2[1];
        metadata.pos2[2] = activeMetadata.pos2[2];

        metadata.hitboxPos.x = activeMetadata.hitboxPos.x;
		metadata.hitboxPos.y = activeMetadata.hitboxPos.y + 400.0f;
		metadata.hitboxPos.z = activeMetadata.hitboxPos.z;
        metadata.hitboxPos.a = 1.0f;

		matrixPos.y = activeMatrixPos.y + 400.0f;

        // metadata.data2[0] = activePosition;
        metadata.pos2[0].a = 1.0f;

        // metadata.data2[1] = activePosition;
        metadata.pos2[1].a = 1.0f;

        // metadata.data2[2] = activePosition;
        metadata.pos2[2].a = 1.0f;
    }();
}
}
}

// Set default actor position.
[&]() {
    if (!g_newActorData[0][0][0].baseAddr) {
        return;
    }
    auto& activeActorData = *reinterpret_cast<PlayerActorData*>(g_newActorData[0][0][0].baseAddr);
    if (!g_defaultNewActorData[0].baseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(g_defaultNewActorData[0].baseAddr);

    actorData.position = activeActorData.position;
    actorData.rotation = activeActorData.rotation;
    actorData.inertiaRotation = activeActorData.inertiaRotation;
    actorData.inertiaRotation2 = activeActorData.inertiaRotation2;
}();

// Force Sync Hit & Magic Points
[&]() {
    if (!activeConfig.forceSyncHitMagicPoints) {
        return;
    }

    //Candidate 3
    old_for_all(uint8, playerIndex, activeConfig.Actor.playerCount) {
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


                if (!activeNewActorData.baseAddr) {
                    continue;
                }
                auto& activeActorData = *reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
                if (!newActorData.baseAddr) {
                    continue;
                }
                auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

                if (((characterIndex == playerData.activeCharacterIndex) && (entityIndex == ENTITY::MAIN)) ||
                    (characterData.character >= CHARACTER::MAX)) {
                    continue;
                }

                if (activeCharacterData.character >= CHARACTER::MAX) {
                    actorData.hitPoints   = g_hitPoints[playerIndex];
                    actorData.magicPoints = g_magicPoints[playerIndex];
                } else {
                    actorData.hitPoints   = activeActorData.hitPoints;
                    actorData.magicPoints = activeActorData.magicPoints;
                }
            }
        }
    }
}();
}

void BossLadyController() {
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
    auto& activeActorData = *reinterpret_cast<EnemyActorDataLady*>(activeNewActorData.baseAddr);

    if (!leadNewActorData.baseAddr) {
        return;
    }
    auto& leadActorData = *reinterpret_cast<PlayerActorData*>(leadNewActorData.baseAddr);

    static bool executes[8] = {};

    auto& gamepad = GetGamepad(leadActorData.newGamepad);

    auto tiltDirection = GetRelativeTiltDirection(leadActorData);

    auto lockOn = (gamepad.buttons[0] & GetBinding(BINDING::LOCK_ON));

    // We don't have to check for idle stuff, the character switch controller
    // will take care of that for us.

    if (activeCharacterData.character != CHARACTER::BOSS_LADY) {
        return;
    }

    // At this point we know that all necessary variables are available and
    // the player's active character is Boss Lady.

    // Check if lead actor is ready or Boss Lady is already doing something.

    if (IsActive(leadActorData) || IsBossLadyActive(activeActorData)) {
        return;
    }

    using namespace EVENT_BOSS_LADY;

    // Wheel
    {
        auto& execute = executes[0];

        if (gamepad.buttons[0] & GetBinding(BINDING::JUMP)) {
            if (execute) {
                execute = false;

                uint32 event = 0;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        event = TROOPER_ROLL;
                    } else if (tiltDirection == TILT_DIRECTION::RIGHT) {
                        event = WHEEL_RIGHT;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        event = WHEEL_BACK;
                    } else if (tiltDirection == TILT_DIRECTION::LEFT) {
                        event = WHEEL_LEFT;
                    }
                }

                if (event > 0) {
                    activeActorData.event = event;
                    activeActorData.state = 0;
                }
            }
        } else {
            execute = true;
        }
    }

    // Reload Pistol
    {
        auto& execute = executes[1];

        if (gamepad.buttons[0] & GetBinding(BINDING::CHANGE_DEVIL_ARMS)) {
            if (execute) {
                execute = false;

                activeActorData.event = PISTOL_RELOAD;
                activeActorData.state = 0;
            }
        } else {
            execute = true;
        }
    }

    // Reload SMG
    {
        auto& execute = executes[2];

        if (gamepad.buttons[0] & GetBinding(BINDING::CHANGE_GUN)) {
            if (execute) {
                execute = false;

                activeActorData.event = SMG_RELOAD;
                activeActorData.state = 0;
            }
        } else {
            execute = true;
        }
    }

    // Pistol
    {
        auto& execute = executes[3];

        if (gamepad.buttons[0] & GetBinding(BINDING::SHOOT)) {
            if (execute) {
                execute = false;

                uint32 event = 0;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::DOWN) {
                        event = FALL_BACK_SHOOT;
                    }
                }

                if (event > 0) {
                    activeActorData.event = event;
                    activeActorData.state = 0;
                }
            }
        } else {
            execute = true;
        }
    }

    // SMG
    {
        auto& execute = executes[4];

        if (gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) {
            if (execute) {
                execute = false;

                activeActorData.event = SMG_ROUNDHOUSE;
                activeActorData.state = 0;
            }
        } else {
            execute = true;
        }
    }

    // Kalina Ann
    {
        auto& execute = executes[5];

        if (gamepad.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) {
            if (execute) {
                execute = false;

                uint32 event = KALINA_ANN_HOOK;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        event = KALINA_ANN_CHARGED_SHOT;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        event = KALINA_ANN_HYSTERIC;
                    }
                }

                activeActorData.event = event;
                activeActorData.state = 0;
            }
        } else {
            execute = true;
        }
    }

    // Grenade
    {
        auto& execute = executes[6];

        if (gamepad.buttons[0] & GetBinding(BINDING::DEVIL_TRIGGER)) {
            if (execute) {
                execute = false;

                uint32 event = GRENADE_THROW;

                activeActorData.event = event;
                activeActorData.state = 0;
            }
        } else {
            execute = true;
        }
    }
}

void BossVergilController() {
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
    auto& activeActorData = *reinterpret_cast<EnemyActorDataVergil*>(activeNewActorData.baseAddr);

    if (!leadNewActorData.baseAddr) {
        return;
    }
    auto& leadActorData = *reinterpret_cast<PlayerActorData*>(leadNewActorData.baseAddr);

    static bool executes[8] = {};

    auto& gamepad = GetGamepad(leadActorData.newGamepad);

    auto tiltDirection = GetRelativeTiltDirection(leadActorData);

    auto lockOn = (gamepad.buttons[0] & GetBinding(BINDING::LOCK_ON));

    // We don't have to check for idle stuff, the character switch controller
    // will take care of that for us.

    if (activeCharacterData.character != CHARACTER::BOSS_VERGIL) {
        return;
    }

    // At this point we know that all necessary variables are available and
    // the player's active character is Boss Vergil.

    // Check if lead actor is ready or Boss Vergil is already doing something.

    if (IsActive(leadActorData) || IsBossVergilActive(activeActorData)) {
        return;
    }

    using namespace EVENT_BOSS_VERGIL;

    // Boss Vergil Judgement Cut
    {
        auto& execute = executes[0];

        if (gamepad.buttons[0] & GetBinding(BINDING::MELEE_ATTACK)) {
            if (execute) {
                execute = false;

                uint32 event = YAMATO_DEFLECT;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        event = YAMATO_SUPER_JUDGEMENT_CUT_FOLLOW;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        event = YAMATO_SUPER_JUDGEMENT_CUT;
                    }
                }

                activeActorData.event = event;
                activeActorData.state = 0;
            }
        } else {
            execute = true;
        }
    }

    // Boss Vergil Block
    {
        auto& execute = executes[1];

        if (gamepad.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) {
            if (execute) {
                execute = false;

                activeActorData.event = BLOCK;
                activeActorData.state = 0;
            }
        } else {
            execute = true;
        }
    }

    // Boss Vergil Shield
    {
        auto& execute = executes[2];

        if (gamepad.buttons[0] & GetBinding(BINDING::SHOOT)) {
            if (execute) {
                execute = false;

                uint32 event = SHIELD;

                if (lockOn) {
                    if (tiltDirection == TILT_DIRECTION::UP) {
                        event                   = STRONG_SHIELD;
                        activeActorData.variant = 1;
                    } else if (tiltDirection == TILT_DIRECTION::DOWN) {
                        event                   = STRONG_SHIELD;
                        activeActorData.variant = 2;
                    }
                }

                activeActorData.event = event;
                activeActorData.state = 0;
            }
        } else {
            execute = true;
        }
    }

    // Boss Vergil Toggle Devil
    {
        auto& execute = executes[3];

        if (gamepad.buttons[0] & GetBinding(BINDING::DEVIL_TRIGGER)) {
            if (execute) {
                execute = false;

                activeActorData.event       = (activeActorData.devil) ? LEAVE_DEVIL_FORM : IDLE;
                activeActorData.state       = 0;
                activeActorData.toggleDevil = true;
            }
        } else {
            execute = true;
        }
    }

    // Boss Vergil Taunt
    {
        auto& execute = executes[4];

        if (gamepad.buttons[0] & GetBinding(BINDING::CHANGE_GUN)) {
            if (execute) {
                execute = false;

                activeActorData.event = TAUNT;
                activeActorData.state = 0;

                static uint32 variant = 2;

                variant++;

                if (variant >= 3) {
                    variant = 0;
                }

                activeActorData.variant = variant;
            }
        } else {
            execute = true;
        }
    }

    // Boss Vergil Taunt 2
    {
        auto& execute = executes[5];

        if (gamepad.buttons[0] & GetBinding(BINDING::CHANGE_DEVIL_ARMS)) {
            if (execute) {
                execute = false;

                activeActorData.event = REST_IN_PEACE;
                activeActorData.state = 4;
            }
        } else {
            execute = true;
        }
    }
}

// Used by all Hells, Hell Vanguard and Abyss.

void SetNewEventEnemy(byte8* dest, uint32 newEvent) {
    if (!activeConfig.enablePVPFixes) {
        return;
    }

    // LogFunction();

    // auto baseAddr = (*reinterpret_cast<byte8 **>(dest + 0x20) - 0x60);

    // Log("baseAddr %llX", baseAddr);

    auto& event = *reinterpret_cast<uint32*>(dest + 0xF4);
    auto& state = *reinterpret_cast<uint32*>(dest + 0xF8);
    /*
    dmc3.exe+65880 - 89 91 F4000000          - mov [rcx+000000F4],edx
    dmc3.exe+65886 - C7 81 F8000000 00000000 - mov [rcx+000000F8],00000000
    */

    using namespace EVENT_ENEMY;

    if (newEvent != SPAWN) {
        event = IDLE;
        state = 0;
    }
}

void SetNewEventBossLady(EnemyActorDataLady& actorData, uint32 newEvent) {
    if (!activeConfig.enableBossLadyFixes) {
        actorData.event = newEvent;
        actorData.state = 0;

        return;
    }

    auto& gamepad = GetGamepad(0);

    using namespace EVENT_BOSS_LADY;

    if (actorData.event == FALL_BACK_SHOOT) {
        actorData.event = (gamepad.buttons[0] & GetBinding(BINDING::SHOOT)) ? FALL_BACK_RECOVER_CROSSBOW : FALL_BACK_RECOVER;
        actorData.state = 0;

        return;
    }

    actorData.event = IDLE;
    actorData.state = 0;
    actorData.phase = 1;
}

void SetNewEventBossVergil(EnemyActorDataVergil& actorData, uint32 newEvent) {
    if (!activeConfig.enableBossVergilFixes) {
        actorData.event = newEvent;
        actorData.state = 0;

        return;
    }

    actorData.event   = 0;
    actorData.state   = 0;
    actorData.variant = 2;
}

// @Todo: Update order.
void ToggleBossLadyFixes(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Disable HUD
    {
        auto addr             = (appBaseAddr + 0x16FD32);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16FD32 - E8 097F0400       - call dmc3.exe+1B7C40
        dmc3.exe+16FD37 - 48 8D 93 F8560000 - lea rdx,[rbx+000056F8]
        */

        constexpr byte8 sect0[] = {
            0x48, 0x31, 0xC0, // xor rax,rax
        };

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
            CopyMemory(addr, sect0, sizeof(sect0), MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Disable HUD 2
    {
        auto addr             = (appBaseAddr + 0x16FD48);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16FD48 - E8 A3F61000       - call dmc3.exe+27F3F0
        dmc3.exe+16FD4D - 48 89 83 00590000 - mov [rbx+00005900],rax
        */

        constexpr byte8 sect0[] = {
            0x48, 0x31, 0xC0, // xor rax,rax
        };

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
            CopyMemory(addr, sect0, sizeof(sect0), MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Disable Lock-On Update
    {
        auto addr             = (appBaseAddr + 0x171387);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+171387 - E8 B4A20400         - call dmc3.exe+1BB640
        dmc3.exe+17138C - F3 0F10 86 58590000 - movss xmm0,[rsi+00005958]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Disable Set Boss Camera
    {
        auto addr             = (appBaseAddr + 0x16FF3E);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16FF3E - E8 9D701500 - call dmc3.exe+2C6FE0
        dmc3.exe+16FF43 - FE 43 A8    - inc byte ptr [rbx-58]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma region Update Position

    // Default
    {
        auto addr             = (appBaseAddr + 0x16FC65);
        auto jumpAddr         = (appBaseAddr + 0x16FC70);
        constexpr uint32 size = 11;
        /*
        dmc3.exe+16FC65 - 48 8B 81 10010000 - mov rax,[rcx+00000110]
        dmc3.exe+16FC6C - 48 83 C0 30       - add rax,30
        dmc3.exe+16FC70 - 48 83 C4 28       - add rsp,28
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0x8B, 0x05, 0x00, 0x00, 0x00, 0x00, // mov rax,[dmc3.exe+C90E28]
            0x48, 0x8B, 0x40, 0x18,                   // mov rax,[rax+18]
            0x48, 0x05, 0x00, 0x63, 0x00, 0x00,       // add rax,00006300
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteAddress(func.sect0, (appBaseAddr + 0xC90E28), 7);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Charged Shot
    {
        auto addr             = (appBaseAddr + 0x173D68);
        auto jumpAddr         = (appBaseAddr + 0x173D6D);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+173D68 - E8 030B0D00       - call dmc3.exe+244870
        dmc3.exe+173D6D - 48 8B 05 B4D0B100 - mov rax,[dmc3.exe+C90E28]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0x8B, 0x15, 0x00, 0x00, 0x00, 0x00, // mov rdx,[dmc3.exe+C90E28]
            0x48, 0x8B, 0x52, 0x18,                   // mov rdx,[rdx+18]
            0x48, 0x81, 0xC2, 0x00, 0x63, 0x00, 0x00, // add rdx,00006300
            0xE8, 0x00, 0x00, 0x00, 0x00,             // call dmc3.exe+244870
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteAddress(func.sect0, (appBaseAddr + 0xC90E28), 7);
            WriteAddress((func.sect0 + 0x12), (appBaseAddr + 0x244870), 5);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hysteric
    {
        auto addr             = (appBaseAddr + 0x17307A);
        auto jumpAddr         = (appBaseAddr + 0x173085);
        constexpr uint32 size = 11;
        /*
        dmc3.exe+17307A - 48 8B 99 10010000 - mov rbx,[rcx+00000110]
        dmc3.exe+173081 - 48 83 C3 30       - add rbx,30
        dmc3.exe+173085 - 80 BF 5E050000 00 - cmp byte ptr [rdi+0000055E],00
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0x8B, 0x1D, 0x00, 0x00, 0x00, 0x00, // mov rbx,[dmc3.exe+C90E28]
            0x48, 0x8B, 0x5B, 0x18,                   // mov rbx,[rbx+18]
            0x48, 0x81, 0xC3, 0x00, 0x63, 0x00, 0x00, // add rbx,00006300
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteAddress(func.sect0, (appBaseAddr + 0xC90E28), 7);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hysteric 2
    {
        auto addr             = (appBaseAddr + 0x17308C);
        constexpr uint32 size = 2;
        /*
        dmc3.exe+17308C - 75 74             - jne dmc3.exe+173102
        dmc3.exe+17308E - 83 BF 58050000 03 - cmp dword ptr [rdi+00000558],03
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            Write<byte8>(addr, 0xEB);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hook SMG Shoot
    {
        auto addr             = (appBaseAddr + 0x171D02);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+171D02 - F3 0F10 80 80000000 - movss xmm0,[rax+00000080]
        dmc3.exe+171D0A - F3 0F5C 83 80000000 - subss xmm0,[rbx+00000080]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 4) = 0x6300;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hook SMG Shoot 2
    {
        auto addr             = (appBaseAddr + 0x171D1C);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+171D1C - F3 0F10 88 84000000 - movss xmm1,[rax+00000084]
        dmc3.exe+171D24 - F3 0F5C 8B 84000000 - subss xmm1,[rbx+00000084]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 4) = 0x6300 + 4;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hook SMG Shoot 3
    {
        auto addr             = (appBaseAddr + 0x171D3B);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+171D3B - F3 0F10 80 88000000 - movss xmm0,[rax+00000088]
        dmc3.exe+171D43 - F3 0F5C 83 88000000 - subss xmm0,[rbx+00000088]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 4) = 0x6300 + 8;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hook Disable Random Position
    {
        auto addr             = (appBaseAddr + 0x16CF98);
        constexpr uint32 size = 2;
        /*
        dmc3.exe+16CF98 - 89 06          - mov [rsi],eax
        dmc3.exe+16CF9A - 8B 87 C8590000 - mov eax,[rdi+000059C8]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hook Disable Random Position 2
    {
        auto addr             = (appBaseAddr + 0x16CFA8);
        constexpr uint32 size = 16;
        /*
        dmc3.exe+16CFA8 - C7 87 8C000000 0000803F - mov [rdi+0000008C],3F800000
        dmc3.exe+16CFB2 - 89 87 88000000          - mov [rdi+00000088],eax
        dmc3.exe+16CFB8 - 48 8B 8F 98590000       - mov rcx,[rdi+00005998]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma endregion

#pragma region Disable Rotation Update

    // Wheel Forward
    {
        auto addr             = (appBaseAddr + 0x16BE08);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16BE08 - E8 D3B41500       - call dmc3.exe+2C72E0
        dmc3.exe+16BE0D - 48 8D 8B 90510000 - lea rcx,[rbx+00005190]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Wheel Back
    {
        auto addr             = (appBaseAddr + 0x16B86E);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16B86E - E8 6DBA1500       - call dmc3.exe+2C72E0
        dmc3.exe+16B873 - 48 8D 8B 90510000 - lea rcx,[rbx+00005190]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Pistol Fall Back
    {
        auto addr             = (appBaseAddr + 0x16BB4E);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16BB4E - E8 8DB71500       - call dmc3.exe+2C72E0
        dmc3.exe+16BB53 - 48 8D 8B 50020000 - lea rcx,[rbx+00000250]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // SMG Roundhouse
    {
        auto addr             = (appBaseAddr + 0x16D44A);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16D44A - E8 919E1500       - call dmc3.exe+2C72E0
        dmc3.exe+16D44F - 48 8D 8B 50020000 - lea rcx,[rbx+00000250]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hook
    {
        auto addr             = (appBaseAddr + 0x16CB47);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16CB47 - E8 94A71500       - call dmc3.exe+2C72E0
        dmc3.exe+16CB4C - 48 8B 87 50020000 - mov rax,[rdi+00000250]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    /*

    dmc3.exe+2CBC62 - E8 9950D6FF           - call dmc3.exe+30D00

    dmc3.exe+16CB77 - F3 0F10 05 8DE84000   - movss xmm0,[dmc3.exe+57B40C] { (1820.00) }







    */

    // Kalina Ann Hook 2
    {
        auto addr             = (appBaseAddr + 0x16CB8E);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+16CB8E - 0F86 C5050000     - jbe dmc3.exe+16D159
        dmc3.exe+16CB94 - 48 8B 87 50020000 - mov rax,[rdi+00000250]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            WriteAddress(addr, (appBaseAddr + 0x16CB94), size);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Charged Shot
    {
        auto addr             = (appBaseAddr + 0x16DC18);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16DC18 - E8 C3961500       - call dmc3.exe+2C72E0
        dmc3.exe+16DC1D - 48 8D 8B 50020000 - lea rcx,[rbx+00000250]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Charged Shot 2
    {
        auto addr             = (appBaseAddr + 0x16DB81);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16DB81 - E8 5A971500 - call dmc3.exe+2C72E0
        dmc3.exe+16DB86 - 45 33 C0    - xor r8d,r8d
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hysteric
    {
        auto addr             = (appBaseAddr + 0x16D60F);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16D60F - E8 CC9C1500       - call dmc3.exe+2C72E0
        dmc3.exe+16D614 - 48 8B 86 50020000 - mov rax,[rsi+00000250]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hysteric 2
    {
        auto addr             = (appBaseAddr + 0x16D567);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16D567 - E8 749D1500       - call dmc3.exe+2C72E0
        dmc3.exe+16D56C - 48 8D 9E 50020000 - lea rbx,[rsi+00000250]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Grenade Throw
    {
        auto addr             = (appBaseAddr + 0x16D80A);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16D80A - E8 D19A1500       - call dmc3.exe+2C72E0
        dmc3.exe+16D80F - 48 8B 83 50020000 - mov rax,[rbx+00000250]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Grenade Throw Jump
    {
        auto addr             = (appBaseAddr + 0x16D8B5);
        constexpr uint32 size = 2;
        /*
        dmc3.exe+16D8B5 - 76 18       - jna dmc3.exe+16D8CF
        dmc3.exe+16D8B7 - E8 548F1500 - call dmc3.exe+2C6810
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            Write<byte8>(addr, 0xEB);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Grenade Throw Jump 2
    {
        auto addr             = (appBaseAddr + 0x16D8CF);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16D8CF - E8 3C8F1500    - call dmc3.exe+2C6810
        dmc3.exe+16D8D4 - 48 8B 74 24 40 - mov rsi,[rsp+40]
        */

        constexpr byte8 sect0[] = {
            0x66, 0x8B, 0x07, // mov ax,[rdi]
        };
        /*
        dmc3.exe+16D7E8 - 48 8D BB 205A0000 - lea rdi,[rbx+00005A20]
        dmc3.exe+16D7EF - 66 2B 07          - sub ax,[rdi]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
            CopyMemory(addr, sect0, sizeof(sect0), MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma endregion

#pragma region Update Collision Flags

    // Pistol Fall Back Recover Crossbow
    {
        auto addr             = (appBaseAddr + 0x175E47);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+175E47 - C7 83 C0020000 43040300 - mov [rbx+000002C0],00030443
        dmc3.exe+175E51 - EB 17                   - jmp dmc3.exe+175E6A
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 6) = CollisionFlags_Enemy;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // SMG Roundhouse
    {
        auto addr             = (appBaseAddr + 0x172505);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+172505 - C7 83 C0020000 43040300 - mov [rbx+000002C0],00030443
        dmc3.exe+17250F - EB 17                   - jmp dmc3.exe+172528
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 6) = CollisionFlags_Enemy;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Charged Shot
    {
        auto addr             = (appBaseAddr + 0x173B5D);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+173B5D - C7 86 D0020000 43040300 - mov [rsi+000002D0],00030443
        dmc3.exe+173B67 - EB 17                   - jmp dmc3.exe+173B80
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 6) = CollisionFlags_Enemy;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hysteric
    {
        auto addr             = (appBaseAddr + 0x172DF6);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+172DF6 - C7 87 C0020000 43040300 - mov [rdi+000002C0],00030443
        dmc3.exe+172E00 - 48 8D 8F 80010000       - lea rcx,[rdi+00000180]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 6) = CollisionFlags_Enemy;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Grenade Throw
    {
        auto addr             = (appBaseAddr + 0x175672);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+175672 - C7 87 C0020000 43040300 - mov [rdi+000002C0],00030443
        dmc3.exe+17567C - 48 8D 8F 80010000       - lea rcx,[rdi+00000180]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 6) = CollisionFlags_Enemy;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma endregion

    // Kalina Ann Hook Multiplier
    {
        auto addr             = (appBaseAddr + 0x16CC10);
        auto jumpAddr         = (appBaseAddr + 0x16CC15);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16CC10 - E8 FB290000         - call dmc3.exe+16F610
        dmc3.exe+16CC15 - F3 0F10 05 43E84000 - movss xmm0,[dmc3.exe+57B460]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0xE8, 0x00, 0x00, 0x00, 0x00,                               // call dmc3.exe+16F610
            0x0F, 0x28, 0x87, 0xD0, 0x59, 0x00, 0x00,                   // movaps xmm0,[rdi+000059D0]
            0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax
            0x0F, 0x59, 0x00,                                           // mulps xmm0,[rax]
            0x0F, 0x29, 0x87, 0xD0, 0x59, 0x00, 0x00,                   // movaps [rdi+000059D0],xmm0
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteAddress(func.sect0, (appBaseAddr + 0x16F610), 5);
            *reinterpret_cast<vec4**>(func.sect0 + 0xE) = &activeConfig.kalinaAnnHookMultiplier;
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kalina Ann Hook Add Grenade Throw
    {
        auto addr             = (appBaseAddr + 0x16CC61);
        auto jumpAddr         = (appBaseAddr + 0x16CC66);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+16CC61 - E8 EAA61800 - call dmc3.exe+2F7350
        dmc3.exe+16CC66 - E9 EE040000 - jmp dmc3.exe+16D159
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0xE8, 0x00, 0x00, 0x00, 0x00,                               // call dmc3.exe+2F7350
            0x0F, 0x28, 0x87, 0x80, 0x00, 0x00, 0x00,                   // movaps xmm0,[rdi+00000080]
            0x0F, 0x29, 0x44, 0x24, 0x20,                               // movaps [rsp+20],xmm0
            0xF3, 0x0F, 0x10, 0x44, 0x24, 0x24,                         // movss xmm0,[rsp+24]
            0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax
            0xF3, 0x0F, 0x58, 0x00,                                     // addss xmm0,dword ptr [rax]
            0xF3, 0x0F, 0x11, 0x44, 0x24, 0x24,                         // movss [rsp+24],xmm0
            0x0F, 0x57, 0xC0,                                           // xorps xmm0,xmm0
            0x0F, 0x29, 0x44, 0x24, 0x30,                               // movaps [rsp+30],xmm0
            0xC7, 0x44, 0x24, 0x3C, 0x00, 0x00, 0x80, 0x3F,             // mov [rsp+3C],3F800000
            0x48, 0x8D, 0x4C, 0x24, 0x20,                               // lea rcx,[rsp+20]
            0x48, 0x8D, 0x54, 0x24, 0x30,                               // lea rdx,[rsp+30]
            0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax
            0xF3, 0x0F, 0x10, 0x10,                                     // movss xmm2,[rax]
            0xE8, 0x00, 0x00, 0x00, 0x00,                               // call dmc3.exe+175210
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteAddress(func.sect0, (appBaseAddr + 0x2F7350), 5);
            *reinterpret_cast<float**>(func.sect0 + 0x19) = &activeConfig.kalinaAnnHookGrenadeHeight;
            *reinterpret_cast<float**>(func.sect0 + 0x47) = &activeConfig.kalinaAnnHookGrenadeTime;
            WriteAddress((func.sect0 + 0x53), (appBaseAddr + 0x175210), 5);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

// @Todo: Dante Sword Pierce IsActive exception.

// @Todo: Update order.

void ToggleBossVergilFixes(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Disable HUD
    {
        auto addr             = (appBaseAddr + 0x181942);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+181942 - E8 F9620300         - call dmc3.exe+1B7C40
        dmc3.exe+181947 - F3 0F10 97 C8EA0000 - movss xmm2,[rdi+0000EAC8]
        */

        constexpr byte8 sect0[] = {
            0x48, 0x31, 0xC0, // xor rax,rax
        };

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
            CopyMemory(addr, sect0, sizeof(sect0), MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Disable HUD 2
    {
        auto addr             = (appBaseAddr + 0x18195C);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+18195C - E8 8FDA0F00       - call dmc3.exe+27F3F0
        dmc3.exe+181961 - 48 8B 8F E01B0000 - mov rcx,[rdi+00001BE0]
        */

        constexpr byte8 sect0[] = {
            0x48, 0x31, 0xC0, // xor rax,rax
        };

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
            CopyMemory(addr, sect0, sizeof(sect0), MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Disable Lock-On Update
    {
        auto addr             = (appBaseAddr + 0x185732);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+185732 - E8 095F0300         - call dmc3.exe+1BB640
        dmc3.exe+185737 - F3 0F10 87 24ED0000 - movss xmm0,[rdi+0000ED24]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Disable Set Boss Camera
    {
        auto addr             = (appBaseAddr + 0x181B05);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+181B05 - E8 D6541400 - call dmc3.exe+2C6FE0
        dmc3.exe+181B0A - 48 8B CE    - mov rcx,rsi
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma region Update Position

    // Yamato Super Judgement Cut
    {
        auto addr             = (appBaseAddr + 0x17D69E);
        auto jumpAddr         = (appBaseAddr + 0x17D6A9);
        constexpr uint32 size = 11;
        /*
        dmc3.exe+17D69E - 48 8B 81 10010000 - mov rax,[rcx+00000110]
        dmc3.exe+17D6A5 - 0F28 48 30        - movaps xmm1,[rax+30]
        dmc3.exe+17D6A9 - 83 AF B4ED0000 01 - sub dword ptr [rdi+0000EDB4],01
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0x8B, 0x05, 0x00, 0x00, 0x00, 0x00, // mov rax,[dmc3.exe+C90E28]
            0x48, 0x8B, 0x40, 0x18,                   // mov rax,[rax+18]
            0x48, 0x05, 0x00, 0x63, 0x00, 0x00,       // add rax,00006300
            0x0F, 0x28, 0x08,                         // movaps xmm1,[rax]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteAddress(func.sect0, (appBaseAddr + 0xC90E28), 7);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Yamato Super Judgement Cut Follow
    {
        auto addr             = (appBaseAddr + 0x17DA0D);
        auto jumpAddr         = (appBaseAddr + 0x17DA18);
        constexpr uint32 size = 11;
        /*
        dmc3.exe+17DA0D - 48 8B 89 10010000 - mov rcx,[rcx+00000110]
        dmc3.exe+17DA14 - 48 83 C1 30       - add rcx,30
        dmc3.exe+17DA18 - 0F28 01           - movaps xmm0,[rcx]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0x8B, 0x0D, 0x00, 0x00, 0x00, 0x00, // mov rcx,[dmc3.exe+C90E28]
            0x48, 0x8B, 0x49, 0x18,                   // mov rcx,[rcx+18]
            0x48, 0x81, 0xC1, 0x00, 0x63, 0x00, 0x00, // add rcx,00006300
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteAddress(func.sect0, (appBaseAddr + 0xC90E28), 7);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Default Summoned Swords
    {
        auto addr             = (appBaseAddr + 0x1892B7);
        auto jumpAddr         = (appBaseAddr + 0x1892C2);
        constexpr uint32 size = 11;
        /*
        dmc3.exe+1892B7 - 48 8B 81 10010000 - mov rax,[rcx+00000110]
        dmc3.exe+1892BE - 0F28 40 30        - movaps xmm0,[rax+30]
        dmc3.exe+1892C2 - 0F5C 86 80000000  - subps xmm0,[rsi+00000080]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0x8B, 0x05, 0x00, 0x00, 0x00, 0x00, // mov rax,[dmc3.exe+C90E28]
            0x48, 0x8B, 0x40, 0x18,                   // mov rax,[rax+18]
            0x48, 0x05, 0x00, 0x63, 0x00, 0x00,       // add rax,00006300
            0x0F, 0x28, 0x00,                         // movaps xmm0,[rax]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteAddress(func.sect0, (appBaseAddr + 0xC90E28), 7);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Strong Summoned Swords
    {
        auto addr             = (appBaseAddr + 0x188FB8);
        auto jumpAddr         = (appBaseAddr + 0x188FC3);
        constexpr uint32 size = 11;
        /*
        dmc3.exe+188FB8 - 48 8B 99 10010000 - mov rbx,[rcx+00000110]
        dmc3.exe+188FBF - 48 83 C3 30       - add rbx,30
        dmc3.exe+188FC3 - 0F28 03           - movaps xmm0,[rbx]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0x8B, 0x1D, 0x00, 0x00, 0x00, 0x00, // mov rbx,[dmc3.exe+C90E28]
            0x48, 0x8B, 0x5B, 0x18,                   // mov rbx,[rbx+18]
            0x48, 0x81, 0xC3, 0x00, 0x63, 0x00, 0x00, // add rbx,00006300
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteAddress(func.sect0, (appBaseAddr + 0xC90E28), 7);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma endregion

#pragma region Disable Rotation Update

    // Taunt
    {
        auto addr             = (appBaseAddr + 0x17F070);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+17F070 - E8 6B821400       - call dmc3.exe+2C72E0
        dmc3.exe+17F075 - 48 8B 83 80010000 - mov rax,[rbx+00000180]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Yamato Deflect
    {
        auto addr             = (appBaseAddr + 0x17E35F);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+17E35F - E8 7C8F1400 - call dmc3.exe+2C72E0
        dmc3.exe+17E364 - 48 8B CB    - mov rcx,rbx
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Yamato Super Judgement Cut
    {
        auto addr             = (appBaseAddr + 0x178D22);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+178D22 - E8 B9E51400 - call dmc3.exe+2C72E0
        dmc3.exe+178D27 - E9 A8000000 - jmp dmc3.exe+178DD4
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Yamato Super Judgement Cut 2
    {
        auto addr             = (appBaseAddr + 0x17D4F0);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+17D4F0 - 66 89 87 C0000000 - mov [rdi+000000C0],ax
        dmc3.exe+17D4F7 - E9 7B040000       - jmp dmc3.exe+17D977
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma endregion

#pragma region Update Collision Flags

    // Yamato Super Judgement Cut
    {
        auto addr             = (appBaseAddr + 0x188825);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+188825 - C7 83 C0020000 40040000 - mov [rbx+000002C0],00000440
        dmc3.exe+18882F - BA 11000000             - mov edx,00000011
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 6) = CollisionFlags_Enemy;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Summoned Sword
    {
        auto addr             = (appBaseAddr + 0x189C43);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+189C43 - C7 85 F0020000 43040000 - mov [rbp+000002F0],00000443
        dmc3.exe+189C4D - 48 8D 8D B0010000       - lea rcx,[rbp+000001B0]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 6) = CollisionFlags_Enemy;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Default Summoned Swords
    {
        auto addr             = (appBaseAddr + 0x18A226);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+18A226 - C7 40 14 43040300 - mov [rax+14],00030443
        dmc3.exe+18A22D - 33 D2             - xor edx,edx
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 3) = CollisionFlags_Enemy;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Strong Summoned Swords
    {
        auto addr             = (appBaseAddr + 0x189845);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+189845 - C7 40 14 43040300 - mov [rax+14],00030443
        dmc3.exe+18984C - 48 8B 4C 24 40    - mov rcx,[rsp+40]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 3) = CollisionFlags_Enemy;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Strong Summoned Swords Low
    {
        auto addr             = (appBaseAddr + 0x18A4C7);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+18A4C7 - C7 40 14 43040300 - mov [rax+14],00030443
        dmc3.exe+18A4CE - 48 8B 4C 24 40    - mov rcx,[rsp+40]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            protectionHelper.Push(addr, size);
            *reinterpret_cast<byte32*>(addr + 3) = CollisionFlags_Enemy;
            protectionHelper.Pop();
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma endregion

#pragma region Disable Random Devil Trigger

    // Default
    {
        auto addr             = (appBaseAddr + 0x17F361);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+17F361 - C6 83 99ED0000 01 - mov byte ptr [rbx+0000ED99],01
        dmc3.exe+17F368 - C6 83 A0ED0000 00 - mov byte ptr [rbx+0000EDA0],00
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // After Block
    {
        auto addr             = (appBaseAddr + 0x17F314);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+17F314 - 88 83 99ED0000 - mov [rbx+0000ED99],al
        dmc3.exe+17F31A - 8B 87 10EF0000 - mov eax,[rdi+0000EF10]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // After Rest in Peace
    {
        auto addr             = (appBaseAddr + 0x179DD3);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+179DD3 - C6 87 19EF0000 01 - mov byte ptr [rdi+0000EF19],01
        dmc3.exe+179DDA - 80 BF 24EF0000 01 - cmp byte ptr [rdi+0000EF24],01
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // // Shield
    // {
    // 	auto addr = (appBaseAddr + 0x1786A5);
    // 	constexpr uint32 size = 7;
    // 	/*
    // 	dmc3.exe+1786A5 - C6 81 C9EC0000 00 - mov byte ptr [rcx+0000ECC9],00
    // 	dmc3.exe+1786AC - 8B 86 10EF0000    - mov eax,[rsi+0000EF10]
    // 	*/

    // 	if (!run)
    // 	{
    // 		backupHelper.Save(addr, size);
    // 	}

    // 	if (enable)
    // 	{
    // 		SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
    // 	}
    // 	else
    // 	{
    // 		backupHelper.Restore(addr);
    // 	}
    // }

#pragma endregion

#pragma region Disable Next Event Timer Update

    // Taunt
    {
        auto addr             = (appBaseAddr + 0x179377);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+179377 - F3 0F58 05 ED411E00 - addss xmm0,dword ptr [dmc3.exe+35D56C]
        dmc3.exe+17937F - F3 0F11 43 58       - movss [rbx+58],xmm0
        */

        constexpr byte8 sect0[] = {
            0x0F, 0x57, 0xC0, // xorps xmm0,xmm0
        };

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
            CopyMemory(addr, sect0, sizeof(sect0), MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Yamato Deflect
    {
        auto addr             = (appBaseAddr + 0x1795B0);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1795B0 - F3 0F58 43 58 - addss xmm0,dword ptr [rbx+58]
        dmc3.exe+1795B5 - F3 0F11 43 58 - movss [rbx+58],xmm0
        */

        constexpr byte8 sect0[] = {
            0x0F, 0x57, 0xC0, // xorps xmm0,xmm0
        };

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
            CopyMemory(addr, sect0, sizeof(sect0), MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Yamato Deflect 2
    {
        auto addr             = (appBaseAddr + 0x1795DC);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+1795DC - F3 0F58 05 883F1E00 - addss xmm0,dword ptr [dmc3.exe+35D56C]
        dmc3.exe+1795E4 - F3 0F11 43 58       - movss [rbx+58],xmm0
        */

        constexpr byte8 sect0[] = {
            0x0F, 0x57, 0xC0, // xorps xmm0,xmm0
        };

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
            CopyMemory(addr, sect0, sizeof(sect0), MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Yamato Deflect 3
    {
        auto addr             = (appBaseAddr + 0x1805B3);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+1805B3 - F3 0F58 83 78010000 - addss xmm0,dword ptr [rbx+00000178]
        dmc3.exe+1805BB - F3 0F11 83 78010000 - movss [rbx+00000178],xmm0
        */

        constexpr byte8 sect0[] = {
            0x0F, 0x57, 0xC0, // xorps xmm0,xmm0
        };

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
            CopyMemory(addr, sect0, sizeof(sect0), MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma endregion

    run = true;
}

bool BelongsToPlayer(byte8* baseAddr) {
    if (!baseAddr) {
        return false;
    }
    //candidate 4
    old_for_all(uint8, playerIndex, activeConfig.Actor.playerCount) {
        old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
            old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                auto& newActorData = GetNewActorData(playerIndex, characterIndex, entityIndex);

                if (baseAddr == newActorData.baseAddr) {
                    return true;
                }
            }
        }
    }

    return false;
}

void SetCollisionData(CollisionData& collisionData) {
    if (!collisionData.baseAddr) {
        return;
    }

    old_for_all(uint8, playerIndex, activeConfig.Actor.playerCount) {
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


                if ((!newActorData.baseAddr) || (collisionData.baseAddr != newActorData.baseAddr)) {
                    continue;
                }

                collisionData.group = playerData.collisionGroup;

                return;
            }
        }
    }
}

/*
dmc3.exe+1E893E - 48 8D BB 00630000 - lea rdi,[rbx+00006300]

dmc3.exe+1E89BA - 48 8D BB 00630000 - lea rdi,[rbx+00006300]
dmc3.exe+1E89C1 - 48 8B D7          - mov rdx,rdi
dmc3.exe+1E89C4 - 48 8B CD          - mov rcx,rbp
dmc3.exe+1E89C7 - E8 B423FDFF       - call dmc3.exe+1BAD80

dmc3.exe+1BAEBE - 8B 42 30          - mov eax,[rdx+30]
dmc3.exe+1BAEC1 - 89 06             - mov [rsi],eax
dmc3.exe+1BAEC3 - 8B 42 34          - mov eax,[rdx+34]
dmc3.exe+1BAEC6 - 89 46 04          - mov [rsi+04],eax
dmc3.exe+1BAEC9 - 8B 42 38          - mov eax,[rdx+38]
dmc3.exe+1BAECC - 89 46 08          - mov [rsi+08],eax
dmc3.exe+1BAECF - C7 46 0C 0000803F - mov [rsi+0C],3F800000

dmc3.exe+1BAD80

rcx 41C0 LockOnData
rdx 6300 targetPosition

dmc3.exe+1BAD9D - 48 8B F2 - mov rsi,rdx
dmc3.exe+1BADA0 - 48 8B D9 - mov rbx,rcx
*/

// @Update

// @Research: Maybe prefer ModelData position.

bool SetLockOnTargetPosition(byte8* dest) {
    //candidate 5
    if (!dest || !activeConfig.enablePVPFixes || (activeConfig.Actor.playerCount < 2)) {
        return false;
    }

    auto baseAddr = (dest - offsetof(PlayerActorData, lockOnData.targetPosition));
    //candidate 6
    old_for_all(uint8, playerIndex, activeConfig.Actor.playerCount) {
        old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
            old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                auto& characterData = GetCharacterData(playerIndex, characterIndex, entityIndex);
                auto& newActorData  = GetNewActorData(playerIndex, characterIndex, entityIndex);

                if ((!newActorData.baseAddr) || (baseAddr != newActorData.baseAddr) || (characterData.character >= CHARACTER::MAX)) {
                    continue;
                }

                if (!newActorData.baseAddr) {
                    continue;
                }
                auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

                auto& player1NewActorData = GetNewActorData(0, 0, ENTITY::MAIN);
                auto& player2NewActorData = GetNewActorData(1, 0, ENTITY::MAIN);

                if (!player1NewActorData.baseAddr) {
                    continue;
                }
                auto& player1ActorData = *reinterpret_cast<PlayerActorData*>(player1NewActorData.baseAddr);
                if (!player2NewActorData.baseAddr) {
                    continue;
                }
                auto& player2ActorData = *reinterpret_cast<PlayerActorData*>(player2NewActorData.baseAddr);

                if (playerIndex == 0) {
                    [&]() {
                        auto dataAddr =
                            reinterpret_cast<byte8*>(player2ActorData.newModelPhysicsMetadataPool[player2ActorData.activeModelIndex][3]);
                        if (!dataAddr) {
                            return;
                        }

                        dataAddr = *reinterpret_cast<byte8**>(dataAddr + 0x110);
                        if (!dataAddr) {
                            return;
                        }

                        auto& data = *reinterpret_cast<vec4*>(dataAddr + 0x30);

                        actorData.lockOnData.targetPosition = data;
                    }();
                } else {
                    [&]() {
                        auto dataAddr =
                            reinterpret_cast<byte8*>(player1ActorData.newModelPhysicsMetadataPool[player1ActorData.activeModelIndex][3]);
                        if (!dataAddr) {
                            return;
                        }

                        dataAddr = *reinterpret_cast<byte8**>(dataAddr + 0x110);
                        if (!dataAddr) {
                            return;
                        }

                        auto& data = *reinterpret_cast<vec4*>(dataAddr + 0x30);

                        actorData.lockOnData.targetPosition = data;
                    }();
                }

                return true;
            }
        }
    }

    return false;
}

bool SetLockOnTargetPositionGUI(byte8* dest) {
    //candidate 7
    if (!dest || !activeConfig.enablePVPFixes || (activeConfig.Actor.playerCount < 2)) {
        return false;
    }

    auto& position = *reinterpret_cast<vec4*>(dest);

    auto& player2NewActorData = GetNewActorData(1, 0, ENTITY::MAIN);

    if (!player2NewActorData.baseAddr) {
        return false;
    }
    auto& player2ActorData = *reinterpret_cast<PlayerActorData*>(player2NewActorData.baseAddr);

    auto dataAddr = reinterpret_cast<byte8*>(player2ActorData.newModelPhysicsMetadataPool[player2ActorData.activeModelIndex][3]);
    if (!dataAddr) {
        return false;
    }

    dataAddr = *reinterpret_cast<byte8**>(dataAddr + 0x110);
    if (!dataAddr) {
        return false;
    }

    auto& data = *reinterpret_cast<vec4*>(dataAddr + 0x30);

    position = data;

    return true;
}

// Hack to avoid xmm registers.

uint32 GetHitPoints(uint32 value) {

    // if (!activeConfig.enablePVPFixes)
    // {
    // 	return value;
    // }
    //candidate 8
    if (!activeConfig.enablePVPFixes || (activeConfig.Actor.playerCount < 2)) {
        return value;
    }

    auto& player2NewActorData = GetNewActorData(1, 0, ENTITY::MAIN);

    if (!player2NewActorData.baseAddr) {
        return value;
    }
    auto& player2ActorData = *reinterpret_cast<PlayerActorData*>(player2NewActorData.baseAddr);

    return *reinterpret_cast<uint32*>(&player2ActorData.hitPoints);

    // return hitPoints;
}

uint32 GetMaxHitPoints(uint32 value) {
    //candidate 9
    if (!activeConfig.enablePVPFixes || (activeConfig.Actor.playerCount < 2)) {
        return value;
    }

    auto& player2NewActorData = GetNewActorData(1, 0, ENTITY::MAIN);

    if (!player2NewActorData.baseAddr) {
        return value;
    }
    auto& player2ActorData = *reinterpret_cast<PlayerActorData*>(player2NewActorData.baseAddr);

    return *reinterpret_cast<uint32*>(&player2ActorData.maxHitPoints);
}

uint32 PlayMotionRebellionDrive(PlayerActorData& actorData, uint32 group, uint32 index) {
    if (actorData.newQuickDrive) {
        actorData.newQuickDrive = false;

        index = 30;
    }

    return index;
}

#pragma endregion

#pragma region Mobility

bool MobilityFunction(PlayerActorData& actorData, uint8& var, uint8 (&array)[2]) {
    uint8 index = (actorData.devil) ? 1 : 0;

    if (var >= array[index]) {
        return false;
    }

    var++;

    return true;
}

bool AirHike(PlayerActorData& actorData) {
    if (actorData.character != CHARACTER::DANTE) {
        return false;
    }

    return MobilityFunction(actorData, actorData.newAirHikeCount, activeCrimsonGameplay.Cheats.Mobility.airHikeCount);
}

bool KickJump(PlayerActorData& actorData) {
    return MobilityFunction(actorData, actorData.newKickJumpCount, activeCrimsonGameplay.Cheats.Mobility.kickJumpCount);
}

bool WallHike(PlayerActorData& actorData) {
    return MobilityFunction(actorData, actorData.newWallHikeCount, activeCrimsonGameplay.Cheats.Mobility.wallHikeCount);
}

template <uint32 event> uint32 MobilityFunction(PlayerActorData& actorData, uint8 action, uint8& var, uint8* array) {
    uint8 index = (actorData.devil) ? 1 : 0;

    // Required, because there is no reset when hitting the floor.
    if constexpr (event != ACTOR_EVENT::TRICKSTER_DASH) {
        if (actorData.state & STATE::ON_FLOOR) {
            var = 0;
        }
    }

    if (var >= array[index]) {
        return 0;
    }

    var++;

    actorData.lastAction = actorData.action;
    actorData.action     = action;

    return event;
}

uint32 Dash(PlayerActorData& actorData, uint8 action) {
    static uint8 dashCount0[2] = {1, 1};
    static uint8 dashCount1[2] = {2, 2};

    uint8* dashCount = (actorData.styleLevel == 0) ? dashCount0 : (actorData.styleLevel == 1) ? dashCount1 : activeCrimsonGameplay.Cheats.Mobility.dashCount;
    if (activeConfig.Actor.playerCount == 1 && arkhamFightData.fightActive && arkhamFightData.dantePartner) {
        return MobilityFunction<ACTOR_EVENT::TRICKSTER_AIR_TRICK>(actorData, action, actorData.newAirTrickCount, activeCrimsonGameplay.Cheats.Mobility.danteAirTrickCount);
    }

    // Disabled for now: START pauses the game, so players 2+ can no longer TeleportToPlayer
    //if (activeConfig.Actor.playerCount > 1 ) {
    //    auto& gamepad = GetGamepad(actorData.newGamepad);
    //    if(actorData.newPlayerIndex >= 1 && ((gamepad.buttons[0] & GAMEPAD::START) != 0))
    //        return MobilityFunction<ACTOR_EVENT::TRICKSTER_AIR_TRICK>(actorData, action, actorData.newAirTrickCount, activeCrimsonGameplay.Cheats.Mobility.danteAirTrickCount);
    //}

    return MobilityFunction<ACTOR_EVENT::TRICKSTER_DASH>(actorData, action, actorData.newDashCount, dashCount);
}

uint32 SkyStar(PlayerActorData& actorData, uint8 action) {
    if (actorData.styleLevel < 1) {
        return 0;
    }
    if (activeConfig.Actor.playerCount == 1 && arkhamFightData.fightActive && arkhamFightData.dantePartner) {
        return MobilityFunction<ACTOR_EVENT::TRICKSTER_AIR_TRICK>(actorData, action, actorData.newAirTrickCount, activeCrimsonGameplay.Cheats.Mobility.danteAirTrickCount);
    }
    return MobilityFunction<ACTOR_EVENT::TRICKSTER_SKY_STAR>(actorData, action, actorData.newSkyStarCount, activeCrimsonGameplay.Cheats.Mobility.skyStarCount);
}

uint32 AirTrickDante(PlayerActorData& actorData, uint8 action) {
    if (actorData.styleLevel < 2) {
        return 0;
    }

    actorData.recoverState[26] = (actorData.state & STATE::ON_FLOOR) ? 1 : 0;

    return MobilityFunction<ACTOR_EVENT::TRICKSTER_AIR_TRICK>(
        actorData, action, actorData.newAirTrickCount, activeCrimsonGameplay.Cheats.Mobility.danteAirTrickCount);
}

uint32 AirTrickVergil(PlayerActorData& actorData, uint8 action) {

    if (activeConfig.Actor.playerCount == 1 && arkhamFightData.fightActive && !arkhamFightData.dantePartner) {
        return MobilityFunction<ACTOR_EVENT::DARK_SLAYER_AIR_TRICK>(
            actorData, action, actorData.newAirTrickCount, activeCrimsonGameplay.Cheats.Mobility.vergilAirTrickCount);
    }
    if (activeCrimsonGameplay.Gameplay.Vergil.trickUpNoLockOn && !actorData.lockOn && actorData.styleLevel > 1) {
		return MobilityFunction<ACTOR_EVENT::DARK_SLAYER_TRICK_UP>(
			actorData, action, actorData.newTrickUpCount, activeCrimsonGameplay.Cheats.Mobility.trickUpCount);
    }

    return MobilityFunction<ACTOR_EVENT::DARK_SLAYER_AIR_TRICK>(
        actorData, action, actorData.newAirTrickCount, activeCrimsonGameplay.Cheats.Mobility.vergilAirTrickCount);
}

uint32 TrickUp(PlayerActorData& actorData, uint8 action) {
    if (activeConfig.Actor.playerCount == 1 && arkhamFightData.fightActive && !arkhamFightData.dantePartner) {
        return MobilityFunction<ACTOR_EVENT::DARK_SLAYER_AIR_TRICK>(
            actorData, action, actorData.newAirTrickCount, activeCrimsonGameplay.Cheats.Mobility.vergilAirTrickCount);
    }
    if (actorData.styleLevel < 1) {
        return 0;
    }

    return MobilityFunction<ACTOR_EVENT::DARK_SLAYER_TRICK_UP>(actorData, action, actorData.newTrickUpCount, activeCrimsonGameplay.Cheats.Mobility.trickUpCount);
}

uint32 TrickDown(PlayerActorData& actorData, uint8 action) {
    if (activeConfig.Actor.playerCount == 1 && arkhamFightData.fightActive && !arkhamFightData.dantePartner) {
        return MobilityFunction<ACTOR_EVENT::DARK_SLAYER_AIR_TRICK>(
            actorData, action, actorData.newAirTrickCount, activeCrimsonGameplay.Cheats.Mobility.vergilAirTrickCount);
    }
    if (actorData.styleLevel < 2) {
        return 0;
    }

    return MobilityFunction<ACTOR_EVENT::DARK_SLAYER_TRICK_DOWN>(
        actorData, action, actorData.newTrickDownCount, activeCrimsonGameplay.Cheats.Mobility.trickDownCount);
}

void ResetDash(PlayerActorData& actorData) {
    if constexpr (debug) {
        LogFunction(actorData.operator byte8*());
    }

    actorData.newDashCount = 0;
}

void ResetSkyStar(PlayerActorData& actorData) {
    DebugLogFunction(actorData.operator byte8*());

    bool inAir     = (actorData.state & STATE::IN_AIR);
    bool lastInAir = (actorData.lastState & STATE::IN_AIR);
    auto event     = actorData.eventData[0].event;

    DebugLog("action     %u", actorData.action);
    DebugLog("lastAction %u", actorData.lastAction);
    DebugLog("inAir      %u", inAir);
    DebugLog("lastInAir  %u", lastInAir);

	auto& playerIndex = actorData.newPlayerIndex;
    auto& actionTimer = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
	auto& airCounts = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].airCounts : crimsonPlayer[playerIndex].airCountsClone;

    if ((event == ACTOR_EVENT::JUMP) || (event == ACTOR_EVENT::JUMP_CANCEL)) {
        actorData.newAirStingerCount = 0;
    }

    if (event == ACTOR_EVENT::JUMP_CANCEL) {
		airCounts.airTornado = 0;
		airCounts.airRisingSunLaunch = 0;
		airCounts.airAgniRudraWhirlwind = 0;
		airCounts.airLunarPhase = 0;
        actorData.newAirRisingSunCount = 0;
    }
 
    if (
        // Dante Air Stinger
		((actorData.character == CHARACTER::DANTE) && (actorData.action == 0) &&
			(actorData.lastAction == ACTION_DANTE::REBELLION_STINGER_LEVEL_2) && !inAir && lastInAir) ||
        // Dante Air Rising Dragon Launch
        ((actorData.character == CHARACTER::DANTE) && (actorData.action == ACTION_DANTE::BEOWULF_RISING_DRAGON_LAUNCH) && inAir && lastInAir) ||
		// Dante Agni Rudra Whirlwind
		((actorData.character == CHARACTER::DANTE) && (actorData.action == ACTION_DANTE::AGNI_RUDRA_WHIRLWIND_LAUNCH) && inAir && lastInAir) ||
		// Dante Air Tornado
		((actorData.character == CHARACTER::DANTE) && (actorData.action == ACTION_DANTE::BEOWULF_TORNADO) && inAir && lastInAir) ||
        // Vergil Air Rising Sun
        ((actorData.character == CHARACTER::VERGIL) && (actorData.action == ACTION_VERGIL::BEOWULF_RISING_SUN) && inAir && lastInAir) ||
        // Vergil Air Lunar Phase
        ((actorData.character == CHARACTER::VERGIL) && (actorData.action == ACTION_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_1 || actorData.action == ACTION_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_2) && inAir && lastInAir) ||
        // Vergil Air Stinger
        ((actorData.character == CHARACTER::VERGIL) && (actorData.action == 0) &&
            (actorData.lastAction == ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_2) && !inAir && lastInAir)) {
        return;
    }

    actorData.newAirHikeCount    = 0;
    actorData.newKickJumpCount   = 0;
    actorData.newWallHikeCount   = 0;
    actorData.newDashCount       = 0;
    actorData.newSkyStarCount    = 0;
    actorData.newAirTrickCount   = 0;
    actorData.newTrickUpCount    = 0;
    actorData.newTrickDownCount  = 0;
    airCounts.airTornado = 0;
    airCounts.airRisingSunLaunch = 0;
	airCounts.airAgniRudraWhirlwind = 0;
    airCounts.airLunarPhase = 0;
    

	if ((actorData.character == CHARACTER::VERGIL) && (actorData.action == ACTION_VERGIL::BEOWULF_RISING_SUN) && inAir && !lastInAir) {
		actorData.newAirRisingSunCount = 1;
	} else {
		actorData.newAirRisingSunCount = 0;
	}

    if (actorData.state & STATE::ON_FLOOR) {
        switch (actorData.character) {
        case CHARACTER::DANTE: {
            switch (event) {
            case ACTOR_EVENT::TRICKSTER_AIR_TRICK: {
                actorData.newAirTrickCount = 1;

                break;
            }
            }

            break;
        }
        case CHARACTER::VERGIL: {
            switch (event) {
            case ACTOR_EVENT::DARK_SLAYER_AIR_TRICK: {
                actorData.newAirTrickCount = 1;

                break;
            }
            case ACTOR_EVENT::DARK_SLAYER_TRICK_UP: {
                actorData.newTrickUpCount = 1;

                break;
            }
            case ACTOR_EVENT::DARK_SLAYER_TRICK_DOWN: {
                actorData.newTrickDownCount = 1;

                break;
            }
            }

            break;
        }
        }
    }
}

void ToggleMobility(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Air Hike
    {
        WriteAddress((appBaseAddr + 0x1E9AB0), (enable) ? (appBaseAddr + 0x1E9AB6) : (appBaseAddr + 0x1E9B3A), 6);
        /*
        dmc3.exe+1E9AB0 - 0F8E 84000000  - jng dmc3.exe+1E9B3A
        dmc3.exe+1E9AB6 - 48 89 7C 24 30 - mov [rsp+30],rdi
        */
    }
    {
        auto addr     = (appBaseAddr + 0x1E9B4E);
        auto jumpAddr = (appBaseAddr + 0x1E9B53);
        /*
        dmc3.exe+1E9B4E - BA 02000000 - mov edx,00000002
        dmc3.exe+1E9B53 - 48 8B CB    - mov rcx,rbx
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                         // test al,al
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00, // je dmc3.exe+1E9B3A
        };
        constexpr uint32 size0 = 5;
        constexpr uint32 size1 = sizeof(sect1);
        constexpr uint32 size2 = sizeof(sect2);

        if (!run) {
            func = old_CreateFunction(AirHike, jumpAddr, true, false, size0, size1, size2);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            CopyMemory(func.sect2, sect2, size2);
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1E9B3A), 6);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Kick Jump
    {
        WriteAddress((appBaseAddr + 0x1EA231), (enable) ? (appBaseAddr + 0x1EA233) : (appBaseAddr + 0x1EA222), 2);
        /*
        dmc3.exe+1EA231 - 7E EF          - jle dmc3.exe+1EA222
        dmc3.exe+1EA233 - 48 89 7C 24 48 - mov [rsp+48],rdi
        */
    }
    {
        auto addr     = (appBaseAddr + 0x1EA384);
        auto jumpAddr = (appBaseAddr + 0x1EA389);
        /*
        dmc3.exe+1EA384 - BA 03000000       - mov edx,00000003
        dmc3.exe+1EA389 - C6 83 093F0000 04 - mov byte ptr [rbx+00003F09],04
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                         // test al,al
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00, // je dmc3.exe+1EA3DF
        };
        constexpr uint32 size0 = 5;
        constexpr uint32 size1 = sizeof(sect1);
        constexpr uint32 size2 = sizeof(sect2);

        if (!run) {
            func = old_CreateFunction(KickJump, jumpAddr, true, false, size0, size1, size2);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            CopyMemory(func.sect2, sect2, size2);
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1EA3DF), 6);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Wall Hike
    {
        WriteAddress((appBaseAddr + 0x1E6084), (enable) ? (appBaseAddr + 0x1E608A) : (appBaseAddr + 0x1E62B5), 6);
        /*
        dmc3.exe+1E6084 - 0F8E 2B020000     - jng dmc3.exe+1E62B5
        dmc3.exe+1E608A - 48 8B 83 E83D0000 - mov rax,[rbx+00003DE8]
        */
    }
    {
        auto addr     = (appBaseAddr + 0x1E6549);
        auto jumpAddr = (appBaseAddr + 0x1E654E);
        /*
        dmc3.exe+1E6549 - E8 F2A1FFFF - call dmc3.exe+1E0740
        dmc3.exe+1E654E - B0 01       - mov al,01
        */

        static Function func = {};

        constexpr byte8 sect2[] = {
            0x84, 0xC0,                         // test al,al
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00, // je dmc3.exe+1E64A9
            0xE8, 0x00, 0x00, 0x00, 0x00,       // call dmc3.exe+1E0740
        };
        constexpr uint32 size0 = 5;
        constexpr uint32 size2 = sizeof(sect2);

        if (!run) {
            func = old_CreateFunction(WallHike, jumpAddr, true, false, 0, 0, size2);
            CopyMemory(func.sect2, sect2, size2);
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1E64A9), 6);
            WriteCall((func.sect2 + 8), (appBaseAddr + 0x1E0740));
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr);
        } else {
            backupHelper.Restore(addr);
        }
    }

    auto CreateMobilityFunction = [](void* funcAddr) {
        auto jumpAddr = (appBaseAddr + 0x1E666D);

        constexpr byte8 sect1[] = {
            0x48, 0x8B, 0xCB, // mov rcx,rbx
            0x8A, 0x57, 0x08, // mov dl,[rdi+08]
        };
        constexpr byte8 sect2[] = {
            0x85, 0xC0,                         // test eax,eax
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00, // je dmc3.exe+1E64A9
            0x8B, 0xD0,                         // mov edx,eax
        };
        constexpr uint32 size1 = sizeof(sect1);
        constexpr uint32 size2 = sizeof(sect2);
        auto func              = old_CreateFunction(funcAddr, jumpAddr, true, false, 0, size1, size2);
        CopyMemory(func.sect1, sect1, size1);
        CopyMemory(func.sect2, sect2, size2);
        WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1E64A9), 6);

        return func;
    };

    // Dash
    {
        auto addr = (appBaseAddr + 0x1E66CB);
        /*
        dmc3.exe+1E66CB - 8B 8B 58630000 - mov ecx,[rbx+00006358]
        dmc3.exe+1E66D1 - 85 C9          - test ecx,ecx
        */

        static Function func = {};

        constexpr uint32 size0 = 6;

        if (!run) {
            func = CreateMobilityFunction(Dash);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Sky Star
    {
        auto addr = (appBaseAddr + 0x1E6689);
        /*
        dmc3.exe+1E6689 - 83 BB 58630000 01 - cmp dword ptr [rbx+00006358],01
        dmc3.exe+1E6690 - 0F8C 13FEFFFF     - jl dmc3.exe+1E64A9
        */

        static Function func = {};

        constexpr uint32 size0 = 7;

        if (!run) {
            func = CreateMobilityFunction(SkyStar);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Air Trick Dante
    {
        auto addr = (appBaseAddr + 0x1E6612);
        /*
        dmc3.exe+1E6612 - 83 BB 58630000 02 - cmp dword ptr [rbx+00006358],02
        dmc3.exe+1E6619 - 0F85 8AFEFFFF     - jne dmc3.exe+1E64A9
        */

        static Function func = {};

        constexpr uint32 size0 = 7;

        if (!run) {
            func = CreateMobilityFunction(AirTrickDante);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Air Trick Vergil
    {
        auto addr = (appBaseAddr + 0x1E6842);
        /*
        dmc3.exe+1E6842 - 8B 83 643E0000 - mov eax,[rbx+00003E64]
        dmc3.exe+1E6848 - A8 01          - test al,01
        */

        static Function func = {};

        constexpr uint32 size0 = 6;

        if (!run) {
            func = CreateMobilityFunction(AirTrickVergil);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Trick Up
    {
        auto addr = (appBaseAddr + 0x1E67D5);
        /*
        dmc3.exe+1E67D5 - 83 BB 58630000 01 - cmp dword ptr [rbx+00006358],01
        dmc3.exe+1E67DC - 0F8C C7FCFFFF     - jl dmc3.exe+1E64A9
        */

        static Function func = {};

        constexpr uint32 size0 = 7;

        if (!run) {
            func = CreateMobilityFunction(TrickUp);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Trick Down
    {
        auto addr = (appBaseAddr + 0x1E6768);
        /*
        dmc3.exe+1E6768 - 83 BB 58630000 02 - cmp dword ptr [rbx+00006358],02
        dmc3.exe+1E676F - 0F85 34FDFFFF     - jne dmc3.exe+1E64A9
        */

        static Function func = {};

        constexpr uint32 size0 = 7;

        if (!run) {
            func = CreateMobilityFunction(TrickDown);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Reset Dash
    {
        auto addr     = (appBaseAddr + 0x1E0AFE);
        auto jumpAddr = (appBaseAddr + 0x1E0B05);
        /*
        dmc3.exe+1E0AFE - 40 88 BB 5C630000 - mov [rbx+0000635C],dil
        dmc3.exe+1E0B05 - 8B 83 003E0000    - mov eax,[rbx+00003E00]
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr uint32 size0 = 7;
        constexpr uint32 size1 = sizeof(sect1);

        if (!run) {
            func = old_CreateFunction(ResetDash, jumpAddr, true, true, size0, size1);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }
    {
        auto addr     = (appBaseAddr + 0x1F8059);
        auto jumpAddr = (appBaseAddr + 0x1F8060);
        /*
        dmc3.exe+1F8059 - 40 88 BB 5C630000 - mov [rbx+0000635C],dil
        dmc3.exe+1F8060 - C6 83 153F0000 04 - mov byte ptr [rbx+00003F15],04
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr uint32 size0 = 7;
        constexpr uint32 size1 = sizeof(sect1);

        if (!run) {
            func = old_CreateFunction(ResetDash, jumpAddr, true, true, size0, size1);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }
    {
        auto addr     = (appBaseAddr + 0x1F8383);
        auto jumpAddr = (appBaseAddr + 0x1F838A);
        /*
        dmc3.exe+1F8383 - 40 88 BB 5C630000 - mov [rbx+0000635C],dil
        dmc3.exe+1F838A - 48 89 BB C43E0000 - mov [rbx+00003EC4],rdi
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr uint32 size0 = 7;
        constexpr uint32 size1 = sizeof(sect1);

        if (!run) {
            func = old_CreateFunction(ResetDash, jumpAddr, true, true, size0, size1);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Reset Sky Star
    {
        auto addr     = (appBaseAddr + 0x1DFEAE);
        auto jumpAddr = (appBaseAddr + 0x1DFEB4);
        /*
        dmc3.exe+1DFEAE - 88 8B 5D630000 - mov [rbx+0000635D],cl
        dmc3.exe+1DFEB4 - 89 AB 74630000 - mov [rbx+00006374],ebp
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr uint32 size0 = 6;
        constexpr uint32 size1 = sizeof(sect1);

        if (!run) {
            func = old_CreateFunction(ResetSkyStar, jumpAddr, true, true, size0, size1);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }
    {
        auto addr     = (appBaseAddr + 0x1DFFB6);
        auto jumpAddr = (appBaseAddr + 0x1DFFBC);
        /*
        dmc3.exe+1DFFB6 - 88 8B 5D630000    - mov [rbx+0000635D],cl
        dmc3.exe+1DFFBC - 40 88 AB AE3F0000 - mov [rbx+00003FAE],bpl
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr uint32 size0 = 6;
        constexpr uint32 size1 = sizeof(sect1);

        if (!run) {
            func = old_CreateFunction(ResetSkyStar, jumpAddr, true, true, size0, size1);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }
    {
        auto addr     = (appBaseAddr + 0x1E07A2);
        auto jumpAddr = (appBaseAddr + 0x1E07A9);
        /*
        dmc3.exe+1E07A2 - 41 88 89 5D630000 - mov [r9+0000635D],cl
        dmc3.exe+1E07A9 - EB 06             - jmp dmc3.exe+1E07B1
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_r9,
        };
        constexpr uint32 size0 = 7;
        constexpr uint32 size1 = sizeof(sect1);

        if (!run) {
            func = old_CreateFunction(ResetSkyStar, jumpAddr, true, true, size0, size1);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }
    {
        auto addr     = (appBaseAddr + 0x1E0D81);
        auto jumpAddr = (appBaseAddr + 0x1E0D87);
        /*
        dmc3.exe+1E0D81 - 88 8B 5D630000 - mov [rbx+0000635D],cl
        dmc3.exe+1E0D87 - 39 7B 78       - cmp [rbx+78],edi
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr uint32 size0 = 6;
        constexpr uint32 size1 = sizeof(sect1);

        if (!run) {
            func = old_CreateFunction(ResetSkyStar, jumpAddr, true, true, size0, size1);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }
    {
        auto addr     = (appBaseAddr + 0x1E0F64);
        auto jumpAddr = (appBaseAddr + 0x1E0F6B);
        /*
        dmc3.exe+1E0F64 - 41 88 88 5D630000 - mov [r8+0000635D],cl
        dmc3.exe+1E0F6B - EB 5E             - jmp dmc3.exe+1E0FCB
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_r8,
        };
        constexpr uint32 size0 = 7;
        constexpr uint32 size1 = sizeof(sect1);

        if (!run) {
            func = old_CreateFunction(ResetSkyStar, jumpAddr, true, true, size0, size1);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }
    {
        auto addr     = (appBaseAddr + 0x1E0FBD);
        auto jumpAddr = (appBaseAddr + 0x1E0FC4);
        /*
        dmc3.exe+1E0FBD - 41 88 88 5D630000 - mov [r8+0000635D],cl
        dmc3.exe+1E0FC4 - 41 FE 88 133F0000 - dec [r8+00003F13]
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_r8,
        };
        constexpr uint32 size0 = 7;
        constexpr uint32 size1 = sizeof(sect1);

        if (!run) {
            func = old_CreateFunction(ResetSkyStar, jumpAddr, true, true, size0, size1);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }
    {
        auto addr     = (appBaseAddr + 0x1E16D2);
        auto jumpAddr = (appBaseAddr + 0x1E16D8);
        /*
        dmc3.exe+1E16D2 - 88 8B 5D630000 - mov [rbx+0000635D],cl
        dmc3.exe+1E16D8 - 39 7B 78       - cmp [rbx+78],edi
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr uint32 size0 = 6;
        constexpr uint32 size1 = sizeof(sect1);

        if (!run) {
            func = old_CreateFunction(ResetSkyStar, jumpAddr, true, true, size0, size1);
            CopyMemory(func.sect0, addr, size0, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, size1);
            backupHelper.Save(addr, size0);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size0 - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

void PlayQuicksilverMotion(byte8* actorBaseAddr, uint32 archiveIndex, uint32 fileIndex) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

    auto PlayMotion = [&]() { PlayAnimation_1EFB90(actorBaseAddr, archiveIndex, fileIndex, -1.0f, -1, 2, 5); };

    if (actorData.character == CHARACTER::VERGIL) {
        auto& motionArchive    = actorData.motionArchives[3];
        auto lastMotionArchive = motionArchive;

        motionArchive = File_staticFiles[pl000_00_25];

        PlayMotion();

        motionArchive = lastMotionArchive;
    } else {
        PlayMotion();
    }
}

#pragma endregion

#pragma region Color

void SetAirHikeColor(PlayerActorDataDante& actorData, byte8* dest) {
    uint8 meleeWeaponIndex = static_cast<uint8>(actorData.meleeWeaponIndex);
    if (meleeWeaponIndex >= MELEE_WEAPON_COUNT_DANTE) {
        meleeWeaponIndex = 0;
    }

    CopyMemory(dest, activeCrimsonConfig.Color.airHike[meleeWeaponIndex], 4);
}

void SetDevilAuraColor(PlayerActorData& actorData, uint8* dest) {
    uint8 character = static_cast<uint8>(actorData.character);

    switch (character) {
    case CHARACTER::DANTE: {
        auto& actorData2 = *reinterpret_cast<PlayerActorDataDante*>(&actorData);

        if (styleChanged[0]) {
            CopyMemory(dest, activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[1] , 4);
        } else if (styleChanged[1]) {
            CopyMemory(dest, activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[2], 4);
        } else if (styleChanged[2]) {
            CopyMemory(dest, activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[0], 4);
        } else if (styleChanged[3]) {
            CopyMemory(dest, activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[3], 4);
        } else if (styleChanged[4]) {
            CopyMemory(dest, activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[4], 4);
        } else if (styleChanged[5]) {
            CopyMemory(dest, activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[5], 4);
        } else {
            if (actorData2.sparda) {
                CopyMemory(dest, activeCrimsonConfig.Color.Aura.sparda, 4);
            } else {
                uint8 meleeWeaponIndex = static_cast<uint8>(actorData2.meleeWeaponIndex);
                if (meleeWeaponIndex >= MELEE_WEAPON_COUNT_DANTE) {
                    meleeWeaponIndex = 0;
                }

                CopyMemory(dest, activeCrimsonConfig.Color.Aura.dante[meleeWeaponIndex], 4);
            }
        }

        break;
    }
    case CHARACTER::VERGIL: {
        auto& actorData2 = *reinterpret_cast<PlayerActorDataVergil*>(&actorData);

        if (actorData2.neroAngelo) {
            CopyMemory(dest, activeCrimsonConfig.Color.Aura.neroAngelo, 4);
        } else {
            uint8 activeMeleeWeaponIndex = static_cast<uint8>(actorData2.activeMeleeWeaponIndex);
            if (activeMeleeWeaponIndex >= MELEE_WEAPON_COUNT_VERGIL) {
                activeMeleeWeaponIndex = 0;
            }

            CopyMemory(dest, activeCrimsonConfig.Color.Aura.vergil[activeMeleeWeaponIndex], 4);
        }
        break;
    }
    }
}

void ToggleColor(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Air Hike
    {
        auto addr             = (appBaseAddr + 0x1F66DD);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1F66DD - E8 1E66E9FF   - call dmc3.exe+8CD00
        dmc3.exe+1F66E2 - 0FB6 44 24 44 - movzx eax,byte ptr [rsp+44]
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetAirHikeColor, 0, true, true, 0, sizeof(sect1));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteCall(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Trickster Sky Star
    {
        auto addr             = (appBaseAddr + 0x8E330);
        auto jumpAddr         = (appBaseAddr + 0x8E340);
        constexpr uint32 size = 9;
        /*
        dmc3.exe+8E330 - 66 C7 80 E0000000 FF00  - mov word ptr [rax+000000E0],00FF
        dmc3.exe+8E340 - C7 80 DC000000 02000000 - mov [rax+000000DC],00000002
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            push_rcx,
            0x48,
            0xB9,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00, // mov rcx
            0x8B,
            0x09, // mov ecx,[rcx]
            0x89,
            0x88,
            0xE0,
            0x00,
            0x00,
            0x00, // mov [rax+000000E0],ecx
            pop_rcx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint8**>(func.sect0 + 3) = activeCrimsonConfig.Color.Trickster.skyStar;
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Royalguard Ultimate Start
    {
        auto addr             = (appBaseAddr + 0x8E83C);
        auto jumpAddr         = (appBaseAddr + 0x8E84C);
        constexpr uint32 size = 9;
        /*
        dmc3.exe+8E83C - 66 C7 80 E0000000 8F70  - mov word ptr [rax+000000E0],708F
        dmc3.exe+8E84C - C7 80 DC000000 02000000 - mov [rax+000000DC],00000002
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            push_rcx,
            0x48,
            0xB9,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00, // mov rcx
            0x8B,
            0x09, // mov ecx,[rcx]
            0x89,
            0x88,
            0xE0,
            0x00,
            0x00,
            0x00, // mov [rax+000000E0],ecx
            pop_rcx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint8**>(func.sect0 + 3) = activeCrimsonConfig.Color.Royalguard.ultimate;
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Royalguard Ultimate End
    {
        auto addr             = (appBaseAddr + 0x91144);
        auto jumpAddr         = (appBaseAddr + 0x91154);
        constexpr uint32 size = 9;
        /*
        dmc3.exe+91144 - 66 C7 80 E0000000 8F70  - mov word ptr [rax+000000E0],708F
        dmc3.exe+91154 - C7 80 DC000000 02000000 - mov [rax+000000DC],00000002
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            push_rcx,
            0x48,
            0xB9,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00,
            0x00, // mov rcx
            0x8B,
            0x09, // mov ecx,[rcx]
            0x89,
            0x88,
            0xE0,
            0x00,
            0x00,
            0x00, // mov [rax+000000E0],ecx
            pop_rcx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint8**>(func.sect0 + 3) = activeCrimsonConfig.Color.Royalguard.ultimate;
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Doppelganger Clone
    {
        auto addr             = (appBaseAddr + 0x1FCD73);
        auto jumpAddr         = (appBaseAddr + 0x1FCD7D);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+1FCD73 - C7 87 283A0000 10101030 - mov [rdi+00003A28],30101010
        dmc3.exe+1FCD7D - 89 87 243A0000          - mov [rdi+00003A24],eax
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetCloneOverlayColor, jumpAddr, true, true, 0, sizeof(sect1));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Devil Aura Start
    {
        auto addr             = (appBaseAddr + 0x8E452);
        auto jumpAddr         = (appBaseAddr + 0x8E457);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+8E452 - BA 01000000 - mov edx,00000001
        dmc3.exe+8E457 - E8 34C61600 - call dmc3.exe+1FAA90
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0x8D, 0x45, 0xA7, // lea rax,[rbp-59]
        };
        constexpr byte8 sect1[] = {
            mov_rdx_rax,
            mov_rcx_rbx,
            OPCODE_CALL,
            mov_rcx_rax,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetDevilAuraColor, jumpAddr, true, true, sizeof(sect0), sizeof(sect1), size);
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, addr, size, MemoryFlags_VirtualProtectSource);
            WriteCall((func.sect1 + 6), GetPlayerActorBaseAddressByEffectData);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Devil Aura Loop
    {
        auto addr             = (appBaseAddr + 0x90C9D);
        auto jumpAddr         = (appBaseAddr + 0x90CA4);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+90C9D - 0FB6 8F D4000000 - movzx ecx,byte ptr [rdi+000000D4]
        dmc3.exe+90CA4 - 85 C9            - test ecx,ecx
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0x8D, 0x44, 0x24, 0x30, // lea rax,[rsp+30]
        };
        constexpr byte8 sect1[] = {
            mov_rdx_rax,
            mov_rcx_rdi,
            OPCODE_CALL,
            mov_rcx_rax,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetDevilAuraColor, jumpAddr, true, true, sizeof(sect0), sizeof(sect1), size);
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, addr, size, MemoryFlags_VirtualProtectSource);
            WriteCall((func.sect1 + 6), GetPlayerActorBaseAddressByEffectData);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Devil Aura Vergil Fix
    {
        auto addr             = (appBaseAddr + 0x90C32);
        constexpr uint32 size = 4;
        /*
        dmc3.exe+90C32 - 44 0FB6 EB        - movzx r13d,bl
        dmc3.exe+90C36 - C6 05 6322C000 0E - mov byte ptr [dmc3.exe+C92EA0],0E
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

#pragma endregion

#pragma region Speed

// byte8 * UpdateActorSpeedAddr = 0;

// When hit by Geryon's Time Lag, Quicksilver is turned off.

// @Todo: Simplify again and if nothing matches use player1LeadActorData value.
// @Todo: Add IsEnemy lambda.

/*

if no match check type id for player and apply player 1 speed





*/

void ToggleCerberusDamage(bool enable) {

    static bool run = false;
    {
        auto addr1            = (appBaseAddr + 0x10CCBA);
        auto addr2            = (appBaseAddr + 0x10CCD3);
        auto addr3            = (appBaseAddr + 0x10CCF4);
        auto addr4            = (appBaseAddr + 0x10CD15);
        constexpr uint32 size = 8;

        if (!run) {
            backupHelper.Save(addr1, size);
            backupHelper.Save(addr2, size);
            backupHelper.Save(addr3, size);
            backupHelper.Save(addr4, size);
        }

        if (enable) {
            SetMemory(addr1, 0x90, size, MemoryFlags_VirtualProtectDestination);
            SetMemory(addr2, 0x90, size, MemoryFlags_VirtualProtectDestination);
            SetMemory(addr3, 0x90, size, MemoryFlags_VirtualProtectDestination);
            SetMemory(addr4, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr1);
            backupHelper.Restore(addr2);
            backupHelper.Restore(addr3);
            backupHelper.Restore(addr4);
        }
    }

    run = true;
}

void UpdateActorSpeed(byte8* baseAddr) {

    if (!baseAddr) {
        return;
    }

    auto& player1LeadNewActorData = GetNewActorData(0, 0, ENTITY::MAIN);

    if (!player1LeadNewActorData.baseAddr) {
        return;
    }
    auto& player1LeadActorData = *reinterpret_cast<PlayerActorData*>(player1LeadNewActorData.baseAddr);

    auto& quicksilver      = player1LeadActorData.quicksilver;
    auto& quicksilverStage = player1LeadActorData.quicksilverStage;

    // IntroduceMainActorData
    auto pool_12857 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
    if (!pool_12857 || !pool_12857[3]) {
        return;
    }
    auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_12857[3]);

    float frameResponsiveMultiplier = 1.0f;
	if (g_FrameRateTimeMultiplier > 0.0f) {
		frameResponsiveMultiplier = g_FrameRateTimeMultiplier;
	}
    
	CrimsonPatches::InertiaFixes();
    CrimsonDetours::ToggleGuardGravityAlteration(activeCrimsonGameplay.Gameplay.General.inertia);
   

    // Sky Launch needs to be called from here for maximum on tick speed so that its position is properly
    // applied in real-time. - Mia
	//candidate 10 CONFIRM

    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
    auto pool_328 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
    if (!pool_328 || !pool_328[8]) {
        return;
    }
    auto& eventData = *reinterpret_cast<EventData*>(pool_328[8]);
    auto pool_19337 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E30);
    if (!pool_19337 || !pool_19337[1]) {
        return;
    }
    auto eventFlags = reinterpret_cast<byte32*>(pool_19337[1]);

    uint8 playercount =
        (activeConfig.Actor.playerCount == 1 &&
            arkhamFightData.fightActive) ? 2 : activeConfig.Actor.playerCount;

    for (uint8 playerIndex = 0; playerIndex < playercount; ++playerIndex) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& characterData = GetCharacterData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
		auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);

		if (!newActorData.baseAddr) {
			return;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
		auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr);

		CrimsonGameplay::SkyLaunchAirTauntController(actorData);
		CrimsonGameplay::SkyLaunchAirTauntController(cloneActorData);
	}

    
    auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(mainActorData.cloneActorBaseAddr);
    // AirTauntToggleController(cloneActorData);
    // SkyLaunchProperties(cloneActorData);


    CrimsonFX::DTReadySFX();
    // CheckSkyLaunch(mainActorData);

    // Each player's own actor: the global main actor can point at either player.
    for (uint8 announcerPlayer = 0; announcerPlayer < playercount; ++announcerPlayer) {
        auto& announcerPlayerData = GetPlayerData(announcerPlayer);
        auto& announcerActorData = GetNewActorData(announcerPlayer, announcerPlayerData.activeCharacterIndex, ENTITY::MAIN);
        if (!announcerActorData.baseAddr) {
            continue;
        }
        auto& announcerActor = *reinterpret_cast<PlayerActorData*>(announcerActorData.baseAddr);
        CrimsonSDL::StyleRankAnnouncerController(announcerPlayer, announcerActor.styleData.rank);
    }

    // NewActorData

    old_for_all(uint8, playerIndex, PLAYER_COUNT) {
        old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
            old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                auto& playerData = GetPlayerData(playerIndex);

                auto& characterData = GetCharacterData(playerIndex, characterIndex, entityIndex);
                auto& newActorData = GetNewActorData(playerIndex, characterIndex, entityIndex);

                auto& activeCharacterData = GetCharacterData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
                auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);

                auto& leadCharacterData = GetCharacterData(playerIndex, 0, ENTITY::MAIN);
                auto& leadNewActorData = GetNewActorData(playerIndex, 0, ENTITY::MAIN);

                auto& mainCharacterData = GetCharacterData(playerIndex, characterIndex, ENTITY::MAIN);
                auto& mainNewActorData = GetNewActorData(playerIndex, characterIndex, ENTITY::MAIN);


                auto actorBaseAddr = newActorData.baseAddr;

                if (baseAddr != actorBaseAddr) {
                    // At this point we only know it's not the actor, but it could be a weapon from that actor.

                    if (characterData.character >= CHARACTER::MAX) {
                        continue;
                    }

                    if (!actorBaseAddr) {
                        continue;
                    }
                    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);


                    bool match = false;

                    old_for_all(uint8, weaponIndex, countof(actorData.newWeaponDataAddr)) {
                        auto weaponDataAddr = actorData.newWeaponDataAddr[weaponIndex];
                        if (!weaponDataAddr) {
                            continue;
                        }
                        auto& weaponData = *weaponDataAddr;

                        if (baseAddr == weaponData.baseAddr) {
                            match = true;

                            actorBaseAddr = weaponData.actorBaseAddr;

                            break;
                        }
                    }

                    if (!match) {
                        continue;
                    }
                }

                // At this point we know it's one of our actors.

                if (!actorBaseAddr) {
                    continue;
                }
                auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
                auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr);
                float limit = 0.3f;

                auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));
                auto tiltDirection = GetRelativeTiltDirection(actorData);
                auto& gamepad = GetGamepad(actorData.newGamepad);
                auto& actionTimer = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer :
                    crimsonPlayer[playerIndex].actionTimerClone;
                auto& inRisingStar = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].inRisingStar :
                    crimsonPlayer[playerIndex].inRisingStarClone;
                auto* vergilMoves = (actorData.newEntityIndex == 0) ? &crimsonPlayer[playerIndex].vergilMoves :
                    &crimsonPlayer[playerIndex].vergilMovesClone;

                
                //if (activeCrimsonGameplay.Gameplay.General.sprint) {
                //    CrimsonGameplay::SprintAbility(actorBaseAddr);
                //}

                bool sprintUnlocked = activeCrimsonGameplay.Gameplay.General.extramoves &&
                    ((actorData.character == CHARACTER::DANTE && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::SPRINT]) ||
                     (actorData.character == CHARACTER::VERGIL && ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::SPRINT]));
                if (sprintUnlocked) {
                    CrimsonGameplay::SprintAbility(actorBaseAddr);
                } else {
                    CrimsonGameplay::StopSprintAbility(actorBaseAddr);
                }
                // InertiaController(actorData.cloneActorBaseAddr);
                CrimsonGameplay::VergilAdjustAirMovesPos(actorBaseAddr);
                CrimsonGameplay::GravityCorrections(actorBaseAddr);

                if (activeCrimsonGameplay.Cheats.Dante.shotgunAirShotTweaks) {
                    CrimsonGameplay::ShotgunAirShotTweaks(actorBaseAddr);
                }

                if (activeCrimsonGameplay.Gameplay.Dante.aerialMovesTweaks) {
                    CrimsonGameplay::AerialRaveGravityTweaks(actorBaseAddr);
                    CrimsonGameplay::AirFlickerGravityTweaks(actorBaseAddr);
                    CrimsonGameplay::SkyDanceGravityTweaks(actorBaseAddr);
					CrimsonGameplay::EbonyAndIvoryAerialTweaks(actorBaseAddr);
                }

                CrimsonGameplay::FreeformSoftLockController(actorBaseAddr);

                if (activeCrimsonGameplay.Gameplay.General.inertia) {
                    CrimsonGameplay::StoreInertia(actorBaseAddr);
                    CrimsonGameplay::InertiaController(actorBaseAddr);
                }

                CrimsonGameplay::DMC4Mobility(actorBaseAddr);
                if (activeCrimsonGameplay.Gameplay.Dante.advDoppelganger) {
                    // Doppelganger's attacks can now hold/increase your style meter
                    CrimsonGameplay::StyleMeterDoppelganger(actorBaseAddr);
                }

                CrimsonGameplay::InCombatDetection();


                //                 if (!g_haywireNeoGenerator) {
                //                     actorData.mode = ACTOR_MODE::MISSION_19;
                //                 }

                                //CrimsonGameplay::FasterDarkslayerTricks();
                                // FasterDTRapidSlash(actorBaseAddr);


                                // actorData.styleData.meter = 200;


                relativeTiltController = (actorData.cameraDirection - (gamepad.leftStickPosition));

                auto value = GetCurrentGameSpeed();
                const auto* devilSpeedActor = &actorData;


                if (mainActorData.styleData.rank >= STYLE_RANK::SWEET) {
                    value *= 1.05f;
                }

                using namespace QUICKSILVER_STAGE;

                if (quicksilver) {
                    // Weird, but that's the default behaviour.
                    if ((quicksilverStage == TO_ON) && (actorData.action != 0)) {
                        value = 0;
                    } else if (quicksilverStage == ON) {
                        value *= activeCrimsonGameplay.Cheats.Speed.quicksilverPlayer;
                    }

                    goto Return;
                } else {
                    // At this point we only know that OUR Quicksilver is off.
                    // Geryon's Quicksilver could be on.

                    switch (quicksilverStage) {
                    case TO_ON:
                    {
                        value = 0;

                        goto Return;
                    }
                    case ON:
                    {
                        value *= 0.2f;

                        goto Return;
                    }
                    }
                }

                // At this point we know that neither our own nor another Quicksilver is on.


                // actorData.horizontalPullMultiplier = 0.005f;


                // SPRINT ABILITY
                /*
                if(actorData.state == 524289) {
                        activeConfig.Speed.human = 1.5f;
                } else {
                        activeConfig.Speed.human = 1;
                }*/


                /*if (actorData.buttons[2] & GetBinding(BINDING::TAUNT))
                {
                        actorData.permissions = 0x1C1B;
                }*/

                if (characterData.character >= CHARACTER::MAX) {
                    goto Return;
                }

                if (entityIndex == ENTITY::CLONE &&
                    actorData.character == CHARACTER::VERGIL &&
                    activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger &&
                    mainNewActorData.baseAddr) {
                    const auto& owner = *reinterpret_cast<const PlayerActorData*>(mainNewActorData.baseAddr);
                    if (owner.character == CHARACTER::VERGIL &&
                        owner.doppelganger &&
                        owner.cloneActorBaseAddr == actorBaseAddr &&
                        owner.devil) {
                        // The clone uses Vergil's DT speed while he's transformed.
                        devilSpeedActor = &owner;
                    }
                }

                if (!devilSpeedActor->devil) {
                    // IF IN AIR RISING SUN -- reduce initial wind up
                    if (actorData.character == CHARACTER::VERGIL &&
                        actorData.action == ACTION_VERGIL::BEOWULF_RISING_SUN &&
                        (actionTimer < 0.3f) && !inRisingStar && actorData.newAirRisingSunCount >= 1 &&
                        !vergilMoves->startingRisingSunFromGround) {
                        value *= (activeCrimsonGameplay.Cheats.Speed.human + 2.4f);
                    } else {
                        value *= (activeCrimsonGameplay.Cheats.Speed.human);
                    }
                    goto Return;
                }

                //                 if (!actorData.devil) {
                // 					value *= (activeCrimsonGameplay.Cheats.Speed.human);
                // 					
                // 					goto Return;
                //                 }

                switch (actorData.character) {
                case CHARACTER::DANTE:
                {
                    auto devilIndex = actorData.meleeWeaponIndex;
                    if (devilIndex > 4) {
                        devilIndex = 0;
                    }

                    if (actorData.sparda) {
                        devilIndex = DEVIL_SPEED::DANTE_SPARDA;
                    }

                    value *= activeCrimsonGameplay.Cheats.Speed.dTDante[devilIndex];

                    break;
                }
                case CHARACTER::VERGIL:
                {
                    auto devilIndex = devilSpeedActor->queuedMeleeWeaponIndex;
                    if (devilIndex > 2) {
                        devilIndex = 0;
                    }

                    if (devilSpeedActor->neroAngelo) {
                        if (devilIndex > 1) {
                            devilIndex = 0;
                        }

                        devilIndex += 3;
                    }
                    static bool inRapidSlashPlayers[PLAYER_COUNT][ENTITY_COUNT] = { false };
                    auto& inRapidSlashPlayer = inRapidSlashPlayers[playerIndex][entityIndex];
                    if ((actorData.motionData[0].index == 8 || actorData.motionData[0].index == 10) &&
                        (actorData.action == ACTION_VERGIL::YAMATO_RAPID_SLASH_LEVEL_1 || actorData.action == ACTION_VERGIL::YAMATO_RAPID_SLASH_LEVEL_2)) {

                        inRapidSlashPlayer = true;
                    } else {
                        inRapidSlashPlayer = false;
                    }

                    if (!activeCrimsonGameplay.Gameplay.Vergil.fasterDTRapidSlash) {
                        value *= activeCrimsonGameplay.Cheats.Speed.dTVergil[devilIndex];
                    } else {

                        if (inRapidSlashPlayer) {
                            value *= (activeCrimsonGameplay.Cheats.Speed.dTVergil[devilIndex] + 0.8f);
                        } else if (actorData.action == ACTION_VERGIL::BEOWULF_RISING_SUN &&
                            (actionTimer < 0.3f) && !inRisingStar && actorData.newAirRisingSunCount >= 1
                            && !vergilMoves->startingRisingSunFromGround) {
                            value *= (activeCrimsonGameplay.Cheats.Speed.dTVergil[devilIndex] + 2.4f);
                        } else {
                            value *= (activeCrimsonGameplay.Cheats.Speed.dTVergil[devilIndex]);
                        }

                    }

                    break;
                }
                }

            Return:;
                bool isMainActiveSprintActor = crimsonPlayer[playerIndex].sprint.isSprinting &&
                    (actorData.newCharacterIndex == playerData.activeCharacterIndex) &&
                    (actorData.newEntityIndex == ENTITY::MAIN);
                if (!isMainActiveSprintActor) {
                    actorData.speed = value * frameResponsiveMultiplier;
                } else {
                    actorData.speed *= frameResponsiveMultiplier;
                }


                if (characterData.character >= CHARACTER::MAX) {
                    return;
                }

                old_for_all(uint8, weaponIndex, countof(actorData.newWeaponDataAddr)) {
                    auto weaponDataAddr = actorData.newWeaponDataAddr[weaponIndex];
                    if (!weaponDataAddr) {
                        continue;
                    }
                    auto& weaponData = *weaponDataAddr;

                    weaponData.speed = value * frameResponsiveMultiplier;
                }

                return;
            }
        }
    }
}

void ToggleSpeed(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Update Actor Speed
    {
        auto addr             = (appBaseAddr + 0x3261CD);
        auto jumpAddr         = (appBaseAddr + 0x3261D2);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+3261CD - F3 0F11 43 14 - movss [rbx+14],xmm0
        dmc3.exe+3261D2 - 48 83 C4 20   - add rsp,20
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(UpdateActorSpeed, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Devil Speed Values Dante
    {
        auto items = reinterpret_cast<float*>(appBaseAddr + 0x58B0B8);
        /*
        dmc3.exe+1F8C24 - F3 41 0F10 84 8C B8B05800 - MOVSS XMM0,[R12+RCX*4+0058B0B8]
        */

        if (enable) {
            old_for_all(uint8, itemIndex, countof(activeCrimsonGameplay.Cheats.Speed.dTDante)) {
                auto& item = items[itemIndex];

                Write<float>(&item, 1.0f);
            }
        } else {
            CopyMemory(
                items, defaultCrimsonGameplay.Cheats.Speed.dTDante, sizeof(defaultCrimsonGameplay.Cheats.Speed.dTDante), MemoryFlags_VirtualProtectDestination);
        }
    }

    // Devil Speed Values Vergil
    {
        auto items = reinterpret_cast<float*>(appBaseAddr + 0x58B0D8);
        /*
        dmc3.exe+1F8C48 - F3 41 0F10 84 8C D8B05800 - MOVSS XMM0,[R12+RCX*4+0058B0D8]
        */

        if (enable) {
            old_for_all(uint8, itemIndex, countof(activeCrimsonGameplay.Cheats.Speed.dTVergil)) {
                auto& item = items[itemIndex];

                Write<float>(&item, 1.0f);
            }
        } else {
            CopyMemory(
                items, defaultCrimsonGameplay.Cheats.Speed.dTVergil, sizeof(defaultCrimsonGameplay.Cheats.Speed.dTVergil), MemoryFlags_VirtualProtectDestination);
        }
    }

    run = true;
}

#pragma endregion

#pragma region Damage

float ApplyDamage(byte8* dest, float value) {
    if constexpr (debug) {
        Log("%llX %f", dest, value);
    }

    bool match = false;

    // Main Actor
    [&]() {
        auto pool_13234 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
        if (!pool_13234 || !pool_13234[3]) {
            return;
        }
        auto actorBaseAddr = pool_13234[3];
        auto& actorData    = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

        if (((dest + 8) - offsetof(PlayerActorData, hitPoints)) == actorBaseAddr) {
            match = true;

            value *= activeCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult;
            if (activeCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable)
                value = 0.0f;
            
        }
    }();

    // Actor
    if (!match) {
        old_for_all(uint32, actorIndex, g_playerActorBaseAddrs.count) {
            auto actorBaseAddr = g_playerActorBaseAddrs[actorIndex];
            if (!actorBaseAddr) {
                continue;
            }
            auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

            if (((dest + 8) - offsetof(PlayerActorData, hitPoints)) != actorBaseAddr) {
                continue;
            }

            match = true;

            value *= activeCrimsonGameplay.Cheats.Damage.playerReceivedDmgMult;
            if (activeCrimsonGameplay.Cheats.Damage.playerReceiveDmgDisable)
                value = 0.0f;

            // Better Arkham 2: the AI partner is invincible until 2P takes control (playerCount becomes 2).
            if (activeConfig.Actor.playerCount == 1 && IsArkham2Actor(actorData))
                value = 0.0f;
            break;
        }
    }

    // Enemy
    if (!match) {
        value *= activeCrimsonGameplay.Cheats.Damage.enemyReceivedDmgMult;
        if (activeCrimsonGameplay.Cheats.Damage.enemyRecieveDmgDisable)
            value = 0.0f;
        auto pool_13274 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
        if (!pool_13274 || !pool_13274[3]) {
            return value;
        }

        {
            auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_13274[3]);


            if (actorData.styleData.rank < activeCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode) {
                return 0;
            }
        }
    }

    return value;
}

#pragma endregion

// @Todo: Recheck and move to Toggle.
void ToggleMainActorFixes(bool enable) {
    LogFunction(enable);

    // Disable Doppelganger rotation update during camera angle update.
    Write<byte8>((appBaseAddr + 0x55F6F), (enable) ? 0xEB : 0x75);
    /*
    dmc3.exe+55F6F - 75 10       - jne dmc3.exe+55F81
    dmc3.exe+55F71 - 48 8B 49 20 - mov rcx,[rcx+20]
    */

    static bool run = false;

    run = true;

    {
        auto dest = (appBaseAddr + 0x1F83D7);
        if (enable) {
            SetMemory(dest, 0x90, 18, MemoryFlags_VirtualProtectDestination);
            constexpr byte8 buffer[] = {
                0x40, 0x38, 0xB7, 0x62, 0x63, 0x00, 0x00, // cmp [rdi+00006362],sil
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        } else {
            constexpr byte8 buffer[] = {
                0x48, 0x8B, 0x0D, 0x4A, 0x8A, 0xA9, 0x00, // mov rcx,[dmc3.exe+C90E28]
                0x48, 0x8B, 0x41, 0x18,                   // mov rax,[rcx+18]
                0x40, 0x38, 0xB0, 0x62, 0x63, 0x00, 0x00, // cmp [rax+00006362],sil
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        }
        /*
        dmc3.exe+1F83D7 - 48 8B 0D 4A8AA900 - mov rcx,[dmc3.exe+C90E28]
        dmc3.exe+1F83DE - 48 8B 41 18       - mov rax,[rcx+18]
        dmc3.exe+1F83E2 - 40 38 B0 62630000 - cmp [rax+00006362],sil
        dmc3.exe+1F83E9 - 75 0E             - jne dmc3.exe+1F83F9
        */
    }

    // @Todo: Update comments.
    Write<uint32>((appBaseAddr + 0x1F5FC6 + 2), (enable) ? offsetof(PlayerActorData, newIsClone) : offsetof(PlayerActorData, isClone));
    /*
    dmc3.exe+1F5FC6 - 83 B9 C8CA0100 01 - cmp dword ptr [rcx+0001CAC8],01
    dmc3.exe+1F5FCD - 48 8B D9          - mov rbx,rcx
    */

    // Crimson clones skip UpdatePlayerInput's live pad refill, otherwise the
    // delayed Doppelganger input would be overwritten every frame.
    Write<uint32>(
        (appBaseAddr + 0x1EBD17 + 2), (enable) ? offsetof(PlayerActorData, newIsClone) : offsetof(PlayerActorData, id));
    /*
    dmc3.exe+1EBD17 - 80 B9 18010000 00 - cmp byte ptr [rcx+00000118],00
    dmc3.exe+1EBD1E - 0F85 9B000000    - jnz dmc3.exe+1EBDBF
    */
}

// @Update
void ToggleStyleFixes(bool enable) {
    // Disable Menu Controller
    Write<bool>((appBaseAddr + 0x23B110 + 1), (enable) ? false : true); // dmc3.exe+23B110 - B0 01 - mov al,01
    Write<bool>((appBaseAddr + 0x23B15D + 1), (enable) ? false : true); // dmc3.exe+23B15D - B0 01 - mov al,01
    Write<bool>((appBaseAddr + 0x23B1A1 + 1), (enable) ? false : true); // dmc3.exe+23B1A1 - B0 01 - mov al,01
    Write<bool>((appBaseAddr + 0x23B1E5 + 1), (enable) ? false : true); // dmc3.exe+23B1E5 - B0 01 - mov al,01

    // Force Style Updates
    {
        WriteAddress((appBaseAddr + 0x1F87BB), (enable) ? (appBaseAddr + 0x1F87DC) : (appBaseAddr + 0x1F8AC6),
            6); // dmc3.exe+1F87BB - 0F84 05030000 - je dmc3.exe+1F8AC6
        WriteAddress((appBaseAddr + 0x1F87C4), (enable) ? (appBaseAddr + 0x1F87DC) : (appBaseAddr + 0x1F8AAC),
            6); // dmc3.exe+1F87C4 - 0F84 E2020000 - je dmc3.exe+1F8AAC
        WriteAddress((appBaseAddr + 0x1F87CD), (enable) ? (appBaseAddr + 0x1F87DC) : (appBaseAddr + 0x1F8A00),
            6); // dmc3.exe+1F87CD - 0F84 2D020000 - je dmc3.exe+1F8A00
        WriteAddress((appBaseAddr + 0x1F87D6), (enable) ? (appBaseAddr + 0x1F87DC) : (appBaseAddr + 0x1F8AF8),
            6); // dmc3.exe+1F87D6 - 0F85 1C030000 - jne dmc3.exe+1F8AF8
        // Doppelganger
        WriteAddress((appBaseAddr + 0x1F880B), (enable) ? (appBaseAddr + 0x1F8A00) : (appBaseAddr + 0x1F8AF8),
            6); // dmc3.exe+1F880B - 0F85 E7020000 - jne dmc3.exe+1F8AF8
        WriteAddress((appBaseAddr + 0x1F8852), (enable) ? (appBaseAddr + 0x1F8A00) : (appBaseAddr + 0x1F8AF8),
            6); // dmc3.exe+1F8852 - 0F85 A0020000 - jne dmc3.exe+1F8AF8
        WriteAddress((appBaseAddr + 0x1F8862), (enable) ? (appBaseAddr + 0x1F8A00) : (appBaseAddr + 0x1F8AF8),
            5); // dmc3.exe+1F8862 - E9 91020000   - jmp dmc3.exe+1F8AF8
        WriteAddress((appBaseAddr + 0x1F886E), (enable) ? (appBaseAddr + 0x1F8A00) : (appBaseAddr + 0x1F8AF8),
            6); // dmc3.exe+1F886E - 0F84 84020000 - je dmc3.exe+1F8AF8
        WriteAddress((appBaseAddr + 0x1F89E1), (enable) ? (appBaseAddr + 0x1F8A00) : (appBaseAddr + 0x1F8AF8),
            6); // dmc3.exe+1F89E1 - 0F82 11010000 - jb dmc3.exe+1F8AF8
        WriteAddress((appBaseAddr + 0x1F89FB), (enable) ? (appBaseAddr + 0x1F8A00) : (appBaseAddr + 0x1F8AF8),
            5); // dmc3.exe+1F89FB - E9 F8000000   - jmp dmc3.exe+1F8AF8
        // Quicksilver
        WriteAddress((appBaseAddr + 0x1F8A07), (enable) ? (appBaseAddr + 0x1F8AAC) : (appBaseAddr + 0x1F8AF8),
            6); // dmc3.exe+1F8A07 - 0F85 EB000000 - jne dmc3.exe+1F8AF8
        WriteAddress((appBaseAddr + 0x1F8A7D), (enable) ? (appBaseAddr + 0x1F8AAC) : (appBaseAddr + 0x1F8AF8),
            2); // dmc3.exe+1F8A7D - 72 79         - jb dmc3.exe+1F8AF8
        WriteAddress((appBaseAddr + 0x1F8AAA), (enable) ? (appBaseAddr + 0x1F8AAC) : (appBaseAddr + 0x1F8AF8),
            2); // dmc3.exe+1F8AAA - EB 4C         - jmp dmc3.exe+1F8AF8
        // Royalguard
        WriteAddress((appBaseAddr + 0x1F8AC4), (enable) ? (appBaseAddr + 0x1F8AC6) : (appBaseAddr + 0x1F8AF8),
            2); // dmc3.exe+1F8AC4 - EB 32 - jmp dmc3.exe+1F8AF8
    }

    // Gunslinger Fixes
    {
        // Allow Wild Stomp
        Write<byte8>((appBaseAddr + 0x1E7F5F), (enable) ? 0xEB : 0x74);
        /*
        dmc3.exe+1E7F55 - 83 B9 38630000 01 - cmp dword ptr [rcx+00006338],01
        dmc3.exe+1E7F5F - 74 15             - je dmc3.exe+1E7F76
        */
    }

    // Disable Dante Check
    Write<byte8>((appBaseAddr + 0x1E8F98), (enable) ? 0xEB : 0x74);
    /*
    dmc3.exe+1E8F98 - 74 0D - je dmc3.exe+1E8FA7
    dmc3.exe+1E8F9A - 32 C0 - xor al,al
    */
}

namespace Actor {
void ToggleFreeGunCharge(bool ccsEnabled) {
    bool enable = ccsEnabled && activeCrimsonGameplay.Gameplay.Dante.freeGunCharge;

    // Allow Charging
    WriteAddress((appBaseAddr + 0x21607C), (enable) ? (appBaseAddr + 0x216082) : (appBaseAddr + 0x216572), 6);
    /*
    dmc3.exe+21606F - 83 BF 38630000 01 - cmp dword ptr [rdi+00006338],01
    dmc3.exe+21607C - 0F85 F0040000     - jne dmc3.exe+216572
    dmc3.exe+216082 - 83 BF 943E0000 02 - cmp dword ptr [rdi+00003E94],02
    */

    // Allow Charged Shot
    WriteAddress((appBaseAddr + 0x1E6AAD), (enable) ? (appBaseAddr + 0x1E6AB3) : (appBaseAddr + 0x1E64A9), 6);
    /*
    dmc3.exe+1E6AA7 - 3B 83 38630000 - cmp eax,[rbx+00006338]
    dmc3.exe+1E6AAD - 0F85 F6F9FFFF  - jne dmc3.exe+1E64A9
    dmc3.exe+1E6AB3 - 83 7B 78 00    - cmp dword ptr [rbx+78],00
    */
}
}

bool DevilButtonCheck(PlayerActorData& actorData) {
    auto& playerData = GetPlayerData(actorData);

    bool condition = IsControllerSwitchPressed(actorData, BINDING::SWITCH_BUTTON, actorData.buttons[0], CONTROLLER_SWITCH_HELD);

    if (actorData.newEntityIndex == ENTITY::MAIN) {
        if (condition) {
            return false;
        }
    } else {
        if (!condition) {
            return false;
        }
    }

    return true;
}

void UpdateColorMatrices(PlayerActorData& actorData) {
    if constexpr (debug) {
        LogFunction(actorData.operator byte8*());
    }

    if (actorData.visibility != 0) {
        actorData.visibility = (g_quicksilver) ? 2 : 1;
    }

    uint16 value = (g_quicksilver) ? 128 : 0;

    old_for_all(uint8, index, countof(actorData.newModelData)) {
        if (!actorData.newModelData[index].visible) {
            continue;
        }

        auto dest = reinterpret_cast<byte8*>(&actorData.newModelData[index]);

        *reinterpret_cast<uint16*>(dest + 0x80 + 0x214) = value;
    }

    if (actorData.character == CHARACTER::BOB) {
        auto dest = reinterpret_cast<byte8*>(&actorData);

        *reinterpret_cast<uint16*>(dest + 0x13E10 + 0x214) = value;
    }

    old_for_all(uint8, weaponIndex, WEAPON_COUNT) {
        auto& weapon = actorData.newWeapons[weaponIndex];
        if (weapon >= WEAPON::MAX) {
            continue;
        }

        auto weaponDataAddr = actorData.newWeaponDataAddr[weaponIndex];
        if (!weaponDataAddr) {
            continue;
        }

        auto dest = reinterpret_cast<byte8*>(weaponDataAddr);

        constexpr uint32 offs[WEAPON::MAX] = {
            0x280,
            0x880,
            0x340,
            0x300,
            0x3C0,
            0,
            0x280,
            0x400,
            0x200,
            0x280,
            0,
            0,
            0x3C0,
            0x280,
            0,
        };

        auto off = offs[weapon];

        switch (weapon) {
        case WEAPON::EBONY_IVORY: {
            *reinterpret_cast<uint16*>(dest + 0x200 + 0x214) = value;
            *reinterpret_cast<uint16*>(dest + 0x980 + 0x214) = value;

            break;
        }
        case WEAPON::YAMATO_VERGIL:
        case WEAPON::YAMATO_BOB: {
            *reinterpret_cast<uint16*>(dest + 0xF00 + 0x214)  = value;
            *reinterpret_cast<uint16*>(dest + 0x1680 + 0x214) = value;

            break;
        }
        default: {
            *reinterpret_cast<uint16*>(dest + off + 0x214) = value;

            break;
        }
        }
    }
}

inline void QuicksilverFunction(byte8* actorBaseAddr, bool enable) {
    if (!actorBaseAddr) {
        return;
    }

    g_quicksilver = enable;

    old_for_all(uint32, index, g_playerActorBaseAddrs.count) {
        auto actorBaseAddr2 = g_playerActorBaseAddrs[index];
        if (!actorBaseAddr2) {
            continue;
        }
        auto& actorData2 = *reinterpret_cast<PlayerActorData*>(actorBaseAddr2);

        UpdateColorMatrices(actorData2);
    }
}

void ActivateQuicksilver(byte8* actorBaseAddr) {
    if constexpr (debug) {
        LogFunction(actorBaseAddr);
    }

    QuicksilverFunction(actorBaseAddr, true);

    CrimsonSDL::PlayQuicksilverIn();
}

void DeactivateQuicksilver(byte8* actorBaseAddr) {
    if constexpr (debug) {
        LogFunction(actorBaseAddr);
    }

    if (g_quicksilver) {
        CrimsonSDL::PlayQuicksilverOut();
    }

    QuicksilverFunction(actorBaseAddr, false);
}

bool DeactivateDoppelgangerDeathCheck(PlayerActorData& actorData) {
    if (!actorData.cloneActorBaseAddr) {
        return true;
    }

    if (actorData.dead) {
        DeactivateDoppelganger(actorData);

        actorData.guard = 0;
        /*
        dmc3.exe+1E2AD8 - C6 81 62630000 00       - mov byte ptr [rcx+00006362],00
        dmc3.exe+1E2ADF - C6 80 62630000 00       - mov byte ptr [rax+00006362],00
        dmc3.exe+1E2AEC - C7 81 40630000 00000000 - mov [rcx+00006340],00000000
        dmc3.exe+1E2AF6 - C7 81 54640000 00000000 - mov [rcx+00006454],00000000
        */

        return true;
    }

    if (actorData.newEntityIndex == ENTITY::MAIN &&
        actorData.newPlayerIndex < PLAYER_COUNT &&
        actorData.newCharacterIndex < CHARACTER_COUNT) {
        auto& cloneNewActorData = GetNewActorData(actorData.newPlayerIndex, actorData.newCharacterIndex, ENTITY::CLONE);
        if (cloneNewActorData.baseAddr == actorData.cloneActorBaseAddr) {
            bool cloneActive = actorData.doppelganger || actorData.cloneStatus == CLONE_STATUS::ACTIVE ||
                (actorData.cloneStatus == CLONE_STATUS::DECOMMISSION && cloneNewActorData.visibility != Visibility_Hide);
            if (cloneActive) {
                auto& cloneActorData = *reinterpret_cast<PlayerActorData*>(cloneNewActorData.baseAddr);
                ClearDoppelgangerState(actorData, cloneActorData);
            }
        }
    }

    return false;
}

void DecommissionDoppelgangers() {
    old_for_all(uint64, actorIndex, g_playerActorBaseAddrs.count) {
        if (!g_playerActorBaseAddrs[actorIndex]) {
            continue;
        }
        auto& actorData = *reinterpret_cast<PlayerActorData*>(g_playerActorBaseAddrs[actorIndex]);

        if ((actorData.newEntityIndex != ENTITY::MAIN) ||
            (!actorData.doppelganger && actorData.cloneStatus != CLONE_STATUS::ACTIVE)) {
            continue;
        }

        DeactivateDoppelganger(actorData);
    }
}

bool EbonyIvoryRainStormCheck(PlayerActorData& actorData) {
    if (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) {
        return true;
    }

    return false;
}

bool DotShadowCheck(byte8* dest) {
    if (!dest) {
        return false;
    }

    switch (activeConfig.dotShadow) {
    case DOT_SHADOW::DISABLE: {
        return true;
    }
    case DOT_SHADOW::DISABLE_PLAYER_ACTORS_ONLY: {
        auto baseAddr = *reinterpret_cast<byte8**>(dest + 0xC0);
        if (!baseAddr) {
            break;
        }

        // Main Actor
        {
            auto pool_13672 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
            if (!pool_13672 || !pool_13672[3]) {
                break;
            }
            auto actorBaseAddr = pool_13672[3];
            auto& actorData    = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

            if (baseAddr == actorBaseAddr) {
                return true;
            }
        }

        // Actor
        {
            if (!activeConfig.Actor.enable) {
                break;
            }

            old_for_all(uint32, actorIndex, g_playerActorBaseAddrs.count) {
                auto actorBaseAddr = g_playerActorBaseAddrs[actorIndex];
                if (!actorBaseAddr) {
                    continue;
                }
                auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

                if (baseAddr == actorBaseAddr) {
                    return true;
                }
            }
        }

        break;
    }
    }

    return false;
}

uint8 VisibilityCheck(byte8* baseAddr) {
    if (!baseAddr) {
        return 0;
    }

    old_for_all(uint8, entityIndex, ENTITY_COUNT) {
        auto& newActorData = g_defaultNewActorData[entityIndex];

        if (!newActorData.baseAddr) {
            continue;
        }
        auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

        if (baseAddr == newActorData.baseAddr) {
            return newActorData.visibility;
        }

        old_for_all(uint8, weaponIndex, WEAPON_COUNT) {
            auto weaponDataAddr = actorData.newWeaponDataAddr[weaponIndex];
            auto weaponBaseAddr = reinterpret_cast<byte8*>(weaponDataAddr);

            if (baseAddr == weaponBaseAddr) {
                return newActorData.visibility;
            }
        }
    }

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

                if (baseAddr == newActorData.baseAddr) {
                    return newActorData.visibility;
                }

                // Could be boss.
                if (characterData.character >= CHARACTER::MAX) {
                    continue;
                }

                old_for_all(uint8, weaponIndex, WEAPON_COUNT) {
                    auto weaponDataAddr = actorData.newWeaponDataAddr[weaponIndex];
                    auto weaponBaseAddr = reinterpret_cast<byte8*>(weaponDataAddr);

                    if (baseAddr == weaponBaseAddr) {
                        return newActorData.visibility;
                    }
                }
            }
        }
    }

    return 0;
}

bool CollisionCheck(byte8* collisionDataAddr) {
    if (!collisionDataAddr) {
        return false;
    }

    old_for_all(uint8, entityIndex, ENTITY_COUNT) {
        auto& newActorData = g_defaultNewActorData[entityIndex];

        auto baseAddr = (collisionDataAddr - offsetof(PlayerActorData, collisionData));

        if (baseAddr != newActorData.baseAddr) {
            continue;
        }

        return !newActorData.enableCollision;
    }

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


                byte8* baseAddr = 0;

                if (characterData.character == CHARACTER::BOSS_LADY) {
                    baseAddr = (collisionDataAddr - offsetof(EnemyActorDataLady, collisionData));
                } else if (characterData.character == CHARACTER::BOSS_VERGIL) {
                    baseAddr = (collisionDataAddr - offsetof(EnemyActorDataVergil, collisionData));
                } else {
                    baseAddr = (collisionDataAddr - offsetof(PlayerActorData, collisionData));
                }

                if (baseAddr != newActorData.baseAddr) {
                    continue;
                }

                return !newActorData.enableCollision;
            }
        }
    }

    return false;
}

bool VerticalPullCheck(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return false;
    }

    old_for_all(uint8, entityIndex, ENTITY_COUNT) {
        auto& newActorData = g_defaultNewActorData[entityIndex];

        if (actorBaseAddr != newActorData.baseAddr) {
            continue;
        }

        return !newActorData.enableCollision;
    }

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


                if (actorBaseAddr != newActorData.baseAddr) {
                    continue;
                }

                return !newActorData.enableCollision;
            }
        }
    }

    return false;
}

void ResetVisibility(PlayerActorData& actorData) {
    if (actorData.visibility != 0) {
        actorData.visibility = (g_quicksilver) ? 2 : 1;
    }
}

float* GetRebellionStingerDuration(PlayerActorData& actorData) {
    uint8 index = (actorData.devil) ? 1 : 0;

    return (actorData.state & STATE::IN_AIR) ? &activeConfig.Rebellion.airStingerDuration[index]
                                             : &activeConfig.Rebellion.stingerDuration[index];
}

float* GetRebellionStingerRange(PlayerActorData& actorData) {
    uint8 index = (actorData.devil) ? 1 : 0;

    return (actorData.state & STATE::IN_AIR) ? &activeConfig.Rebellion.airStingerRange[index] : &activeConfig.Rebellion.stingerRange[index];
}

float* GetYamatoForceEdgeStingerDuration(PlayerActorData& actorData) {
    uint8 index = (actorData.devil) ? 1 : 0;

    return (actorData.state & STATE::IN_AIR) ? &activeConfig.YamatoForceEdge.airStingerDuration[index]
                                             : &activeConfig.YamatoForceEdge.stingerDuration[index];
}

float* GetYamatoForceEdgeStingerRange(PlayerActorData& actorData) {
    uint8 index = (actorData.devil) ? 1 : 0;

    return (actorData.state & STATE::IN_AIR) ? &activeConfig.YamatoForceEdge.airStingerRange[index]
                                             : &activeConfig.YamatoForceEdge.stingerRange[index];
}

uint32 GetYamatoJudgementCutCount(PlayerActorData& actorData) {
    uint8 index = (actorData.devil) ? 1 : 0;
    if (activeCrimsonGameplay.Gameplay.Vergil.judgementCutRework && ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1]) {
        return static_cast<uint32>(0);
    }

    return static_cast<uint32>(activeCrimsonGameplay.Cheats.Vergil.judgementCutCount[index]);
}

void SetAction(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	using namespace ACTION_DANTE;
	using namespace ACTION_VERGIL;

    CrimsonAnimation::OnNewAction(actorBaseAddr);

    uint8 index = (actorData.devil) ? 1 : 0;

    auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));


    auto tiltDirection = GetRelativeTiltDirection(actorData);
    

    auto playerIndex = actorData.newPlayerIndex;
	auto entityIndex = actorData.newEntityIndex;
    auto& actionTimer =
        (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
	auto& airCounts = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].airCounts : crimsonPlayer[playerIndex].airCountsClone;
    auto& gamepad = GetGamepad(actorData.newGamepad);
    auto& action = actorData.action;
    auto& lastAction = actorData.lastAction;
    auto& lastActionTime = (actorData.newEntityIndex == 0) ? crimsonPlayer[playerIndex].lastActionTime :
        crimsonPlayer[playerIndex].lastActionTimeClone;
    bool inRebellionAttack = (action == REBELLION_COMBO_1_PART_1 || action == REBELLION_COMBO_1_PART_2 ||
        action == REBELLION_COMBO_1_PART_3 || action == REBELLION_COMBO_2_PART_2 || action == REBELLION_COMBO_2_PART_3);
    bool wasRebellionAttack = (lastAction == REBELLION_COMBO_1_PART_1 || lastAction == REBELLION_COMBO_1_PART_2 ||
        lastAction == REBELLION_COMBO_1_PART_3 || lastAction == REBELLION_COMBO_2_PART_2 || lastAction == REBELLION_COMBO_2_PART_3);
	auto& drive = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].drive : crimsonPlayer[playerIndex].driveClone;
	auto& characterData = GetCharacterData(actorData);
	auto meleeWeaponEquipped = characterData.meleeWeapons[characterData.meleeWeaponIndex];

	auto& inYamatoHighTime = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].inYamatoHighTime :
		crimsonPlayer[playerIndex].inYamatoHighTimeClone;
    auto& inAirTornado = (entityIndex == 0) ? crimsonPlayer[playerIndex].inAirTornado : 
        crimsonPlayer[playerIndex].inAirTornadoClone;
	auto& inAirLunarPhase = (entityIndex == 0) ? crimsonPlayer[playerIndex].inAirLunarPhase : 
        crimsonPlayer[playerIndex].inAirLunarPhaseClone;
	auto& inAirTauntRose = (entityIndex == 0) ? crimsonPlayer[playerIndex].inAirTauntRose :
		crimsonPlayer[playerIndex].inAirTauntRoseClone;
	cDrawReverse playerVergilcDraw = actorData.newModelData[actorData.activeModelIndexMirror]; // activeModelIndex == which DT or Non-DT model
	Matrix44Ptr* playerBoneMatrix = reinterpret_cast<Matrix44Ptr*>(playerVergilcDraw.bonesMatrixesPtr);



    DebugLog("%s %llX %u", FUNC_NAME, actorBaseAddr, actorData.action);


    switch (actorData.character) {
    case CHARACTER::DANTE: {
        const auto selectedAerialMove = CrimsonAerialTweaks::GetSelectedAerialMove(actorData);

        // Ecstasy cancelled by a new Swing
        if (inAirTauntRose && actorData.action == CERBERUS_SWING) {
            // Any cancel drops the rose: Ecstasy only throws it if the move runs on.
            CrimsonGameplay::CancelPendingRoseSpawn(actorBaseAddr);
			inAirTauntRose = false;
        }

        // AIR STINGER
        if (selectedAerialMove == CrimsonAerialTweaks::AerialMove::DanteAirStinger) {
            actorData.action = REBELLION_STINGER_LEVEL_2;
            CrimsonAerialTweaks::MarkSelectedAerialMoveApplied(actorData, CrimsonAerialTweaks::AerialMove::DanteAirStinger);
            CrimsonAerialTweaks::MarkPending(actorData, CrimsonAerialTweaks::AerialMove::DanteAirStinger, REBELLION_STINGER_LEVEL_2);

        // DRIVE
        } else if (activeCrimsonGameplay.Gameplay.Dante.driveRework &&
            ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::REBELLION_DRIVE]
            && !wasRebellionAttack &&
                   (actorData.action == REBELLION_STINGER_LEVEL_2 || actorData.action == REBELLION_STINGER_LEVEL_1 || 
                       action == REBELLION_COMBO_1_PART_1) &&
                   CrimsonGameplay::IsBackToForward(actorData)) {

            CrimsonGameplay::ConsumeBackToForward(actorData);
            CrimsonGameplay::ToggleRebellionHoldDrive(true);
            actorData.action = REBELLION_DRIVE_1;
            CrimsonAnimation::SwapArchive(actorBaseAddr, MOTION_GROUP_DANTE::REBELLION, newDrivePart1_pl000_00_3,
                { REBELLION_DRIVE_1, REBELLION_DRIVE_2 });

        // AIR REVOLVER
        } else if (activeCrimsonGameplay.Gameplay.General.extramoves && 
            ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::CERBERUS_REVOLVER_AIR] &&
            (actorData.action == CERBERUS_SWING) && lockOn &&
                   (tiltDirection == TILT_DIRECTION::UP)) {
            actorData.action = CERBERUS_REVOLVER_LEVEL_2;

        // NEW VORTEX INPUT
        } else if (activeCrimsonGameplay.Gameplay.Dante.altNevanVortex && (actorData.action == NEVAN_AIR_PLAY) && actorData.devil &&
                   (tiltDirection != TILT_DIRECTION::NEUTRAL)) {
            actorData.action = NEVAN_VORTEX;
        }

        // QUICK DRIVE
        if (activeCrimsonGameplay.Gameplay.Dante.driveRework &&
            ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::REBELLION_DRIVE] &&
            (wasRebellionAttack) && (demo_pl000_00_3 != 0) &&
            (actorData.action == REBELLION_STINGER_LEVEL_2 || actorData.action == REBELLION_STINGER_LEVEL_1 || 
            action == REBELLION_COMBO_1_PART_1 ||  action == REBELLION_COMBO_1_PART_2) &&
            CrimsonGameplay::IsBackToForward(actorData)) {
            CrimsonGameplay::ConsumeBackToForward(actorData);
            actorData.action = REBELLION_DRIVE_1;

            drive.inQuickDrive = true;

            // Only enable hold for QuickDrive charging if OverDrive is unlocked; otherwise fire immediately (original behavior)
            CrimsonGameplay::ToggleRebellionHoldDrive(ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::REBELLION_OVERDRIVE]);
            CrimsonAnimation::SwapArchive(actorBaseAddr, MOTION_GROUP_DANTE::REBELLION, demo_pl000_00_3,
                { REBELLION_DRIVE_1, REBELLION_DRIVE_2 });

            actorData.newQuickDrive = true;

        } else {
            drive.inQuickDrive = false;
        }

        // BACKSLIDE -- let's guarantee Buffering works properly without Fireworks overlap
        // but the main implementation is inside CrimsonGameplay::DanteShotgunBackslide
        if (lockOn && tiltDirection == TILT_DIRECTION::DOWN && actorData.action == SHOTGUN_FIREWORKS &&
            (activeCrimsonGameplay.Gameplay.General.extramoves && 
                ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::GUNSLINGER_MODDED_MOVES])) {
            CrimsonPatches::ToggleKillPointBlankCCEffects(true);
            actorData.action = SHOTGUN_POINT_BLANK;
        }

        // Swap Sword Pierce and Dance Macabre
        if (activeCrimsonGameplay.Gameplay.Dante.swapDancePierceInputs) {
            if ((actorData.action == REBELLION_SWORD_PIERCE)) {

                if (actorData.lastAction != REBELLION_DANCE_MACABRE_PART_1) {
                    actorData.action = REBELLION_DANCE_MACABRE_PART_1;
                } else {
                    actorData.action = REBELLION_DANCE_MACABRE_PART_2;
                }
            }

            if ((actorData.action == REBELLION_DANCE_MACABRE_PART_1 || actorData.action == REBELLION_DANCE_MACABRE_PART_2 ||
                actorData.action == REBELLION_DANCE_MACABRE_PART_3 || actorData.action == REBELLION_DANCE_MACABRE_PART_4 ||
                actorData.action == REBELLION_DANCE_MACABRE_PART_5 || actorData.action == REBELLION_DANCE_MACABRE_PART_6 ||
                actorData.action == REBELLION_DANCE_MACABRE_PART_7 || actorData.action == REBELLION_DANCE_MACABRE_PART_8) &&
                (actorData.style == STYLE::SWORDMASTER) && lockOn && (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) &&
                (tiltDirection == TILT_DIRECTION::DOWN)) {

                actorData.action = REBELLION_SWORD_PIERCE;
            }
        }


		// Swap Beowulf The Hammer and Volcano Inputs if Air Tornado is enabled
        if (selectedAerialMove != CrimsonAerialTweaks::AerialMove::DanteTornado &&
            activeCrimsonGameplay.Gameplay.Dante.swapHammerVocalnoInputs && (activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::SWORDMASTER_MODDED_MOVES])) {
			if ((actorData.action == BEOWULF_THE_HAMMER) && lockOn && (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) &&
				(tiltDirection == TILT_DIRECTION::DOWN)) {

				actorData.action = BEOWULF_AIR_VOLCANO;
			}

			if ((actorData.action == BEOWULF_AIR_VOLCANO) && lockOn && (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) &&
				(tiltDirection == TILT_DIRECTION::UP)) {

				actorData.action = BEOWULF_THE_HAMMER;
			}
		}

        // Air Tornado  // Taking Swap Logic in mind
        if (selectedAerialMove == CrimsonAerialTweaks::AerialMove::DanteTornado) {
            actorData.action = BEOWULF_TORNADO;
            CrimsonAerialTweaks::MarkSelectedAerialMoveApplied(actorData, CrimsonAerialTweaks::AerialMove::DanteTornado);
            CrimsonAerialTweaks::MarkPending(actorData, CrimsonAerialTweaks::AerialMove::DanteTornado, BEOWULF_TORNADO);
            inAirTornado = true;
            CrimsonPatches::ToggleKillTornadoCCEffects(true);
        }
		else if (actorData.action != BEOWULF_TORNADO) {
            inAirTornado = false;
            CrimsonPatches::ToggleKillTornadoCCEffects(false);
        }

		// Air Dragon
		if (selectedAerialMove == CrimsonAerialTweaks::AerialMove::DanteRisingDragon) {
            actorData.action = BEOWULF_RISING_DRAGON_LAUNCH;
            CrimsonAerialTweaks::MarkSelectedAerialMoveApplied(actorData, CrimsonAerialTweaks::AerialMove::DanteRisingDragon);
            if (CrimsonAerialTweaks::MarkPending(actorData, CrimsonAerialTweaks::AerialMove::DanteRisingDragon, BEOWULF_RISING_DRAGON_LAUNCH)) {
                CrimsonAerialTweaks::IncrementSaturating(airCounts.airRisingSunLaunch);
            }
		}

        // Air Agni & Rudra Whirlwind
		if (selectedAerialMove == CrimsonAerialTweaks::AerialMove::DanteWhirlwind) {
                actorData.action = AGNI_RUDRA_WHIRLWIND_LAUNCH;
                CrimsonAerialTweaks::MarkSelectedAerialMoveApplied(actorData, CrimsonAerialTweaks::AerialMove::DanteWhirlwind);
                if (CrimsonAerialTweaks::MarkPending(actorData, CrimsonAerialTweaks::AerialMove::DanteWhirlwind, AGNI_RUDRA_WHIRLWIND_LAUNCH)) {
                    CrimsonAerialTweaks::IncrementSaturating(airCounts.airAgniRudraWhirlwind);
                }
		}

        // Part of SkyDanceTweaks
        if (activeCrimsonGameplay.Gameplay.Dante.aerialMovesTweaks) {
            if ((actorData.action == AGNI_RUDRA_SKY_DANCE_PART_1 || actorData.action == AGNI_RUDRA_SKY_DANCE_PART_2) &&
                (actorData.style == STYLE::SWORDMASTER)) {

                if ((lockOn && tiltDirection == TILT_DIRECTION::UP)) {
                    actorData.action = AGNI_RUDRA_SKY_DANCE_PART_3;
                }
            }

            if ((actorData.action == AGNI_RUDRA_SKY_DANCE_PART_3)) {
                if (!(lockOn && tiltDirection == TILT_DIRECTION::UP)) {

                    actorData.action = AGNI_RUDRA_SKY_DANCE_PART_1;
                }
            }
        }

        break;
    }
    case CHARACTER::VERGIL: {
        using namespace ACTION_VERGIL;

        const auto selectedAerialMove = CrimsonAerialTweaks::GetSelectedAerialMove(actorData);

        if (selectedAerialMove == CrimsonAerialTweaks::AerialMove::VergilRisingSun) {
            auto& vergilMoves = (entityIndex == 0) ? crimsonPlayer[playerIndex].vergilMoves :
                crimsonPlayer[playerIndex].vergilMovesClone;
            actorData.action = BEOWULF_RISING_SUN;
            vergilMoves.startingRisingSunFromGround = false;
            vergilMoves.storedRisingSunPosY = actorData.position.y;
            CrimsonAerialTweaks::MarkSelectedAerialMoveApplied(actorData, CrimsonAerialTweaks::AerialMove::VergilRisingSun);
            if (CrimsonAerialTweaks::MarkPending(actorData, CrimsonAerialTweaks::AerialMove::VergilRisingSun, BEOWULF_RISING_SUN)) {
                CrimsonAerialTweaks::IncrementSaturating(actorData.newAirRisingSunCount);
            }
        }

        // AIR LUNAR PHASE
        if (selectedAerialMove == CrimsonAerialTweaks::AerialMove::VergilLunarPhase) {
            const uint8 targetAction = ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_2]
                ? BEOWULF_LUNAR_PHASE_LEVEL_2
                : BEOWULF_LUNAR_PHASE_LEVEL_1;
            const bool groundChain = CrimsonAerialTweaks::IsSelectedAerialGroundChain(actorData);
            actorData.action = targetAction;
            CrimsonAerialTweaks::MarkSelectedAerialMoveApplied(actorData, CrimsonAerialTweaks::AerialMove::VergilLunarPhase);

            if (groundChain) {
                inAirLunarPhase = false;
            } else {
                CrimsonAerialTweaks::MarkPending(actorData, CrimsonAerialTweaks::AerialMove::VergilLunarPhase, targetAction);

                CrimsonGameplay::StoreAirCountsVergil(actorData);

                // For some god-forsaken reason this was cancelling Vergil's Trick Air Counts so this prevents it from happening
                std::thread darkslayerCountsTracker(CrimsonGameplay::AirCancelCountsTrackerVergil, actorBaseAddr);
                darkslayerCountsTracker.detach();

                inAirLunarPhase = true;
            }
        }
        else if (actorData.action != BEOWULF_LUNAR_PHASE_LEVEL_1 && actorData.action != BEOWULF_LUNAR_PHASE_LEVEL_2) {
            inAirLunarPhase = false;
        }
		
        // FORCE EDGE AIR STINGER
        if (selectedAerialMove == CrimsonAerialTweaks::AerialMove::VergilAirStinger) {
            actorData.action = YAMATO_FORCE_EDGE_STINGER_LEVEL_2;
            CrimsonAerialTweaks::MarkSelectedAerialMoveApplied(actorData, CrimsonAerialTweaks::AerialMove::VergilAirStinger);
            CrimsonAerialTweaks::MarkPending(actorData, CrimsonAerialTweaks::AerialMove::VergilAirStinger, YAMATO_FORCE_EDGE_STINGER_LEVEL_2);
        } 
        // ROUND TRIP TWEAKS
        else if (activeCrimsonGameplay.Gameplay.Vergil.roundTripTweaks &&
                   (actorData.action == YAMATO_FORCE_EDGE_STINGER_LEVEL_1 
                       || actorData.action == YAMATO_FORCE_EDGE_STINGER_LEVEL_2 ||
                       actorData.action == YAMATO_FORCE_EDGE_COMBO_PART_1 || 
                       actorData.action == YAMATO_FORCE_EDGE_COMBO_PART_2 ||
                       actorData.action == YAMATO_FORCE_EDGE_COMBO_PART_3 ||
                       actorData.action == YAMATO_FORCE_EDGE_COMBO_PART_4) &&
                   CrimsonGameplay::IsBackToForward(actorData)) {
            CrimsonGameplay::ConsumeBackToForward(actorData);
            actorData.action = YAMATO_FORCE_EDGE_ROUND_TRIP;
        }
        // GROUNDED YAMATO HIGH TIME (AFTER UPPER SLASH 1)
		else if ((actorData.action == YAMATO_UPPER_SLASH_PART_2) &&
			actorData.lockOn && (tiltDirection == TILT_DIRECTION::DOWN)
            && meleeWeaponEquipped == WEAPON::YAMATO_VERGIL
            && (ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::YAMATO_HIGH_TIME] && activeCrimsonGameplay.Gameplay.General.extramoves)) 
        {

			actorData.motionArchives[MOTION_GROUP_VERGIL::YAMATO_FORCE_EDGE] = newYamatoHighTime_pl021_00_5; // Swap Force Edge High Time animation
			actorData.action = YAMATO_FORCE_EDGE_HIGH_TIME;

            inYamatoHighTime = true;
		}

        break;
    }
    }
}

bool AirActionCheck(PlayerActorData& actorData) {
    auto& jCut = (actorData.newEntityIndex == 0) ? crimsonPlayer[actorData.newPlayerIndex].jCut :
		crimsonPlayer[actorData.newPlayerIndex].jCutClone;

    switch (actorData.character) {
    case CHARACTER::DANTE: {
        if ((actorData.state & STATE::IN_AIR) && (actorData.action == ACTION_DANTE::REBELLION_STINGER_LEVEL_2) &&
            (actorData.motionData[1].group == MOTION_GROUP_DANTE::REBELLION)) {
            return true;
        } else if ((actorData.state & STATE::IN_AIR) && (actorData.action == ACTION_DANTE::CERBERUS_REVOLVER_LEVEL_2) &&
                   (actorData.motionData[1].group == MOTION_GROUP_DANTE::CERBERUS)) {
            return true;
        }

        if ((actorData.state & STATE::IN_AIR) && (actorData.action == ACTION_DANTE::BEOWULF_RISING_DRAGON_LAUNCH) &&
            (actorData.motionData[1].group == MOTION_GROUP_DANTE::BEOWULF)) {
            return true;
        }

		if ((actorData.state & STATE::IN_AIR) && (actorData.action == ACTION_DANTE::AGNI_RUDRA_WHIRLWIND_LAUNCH) &&
			(actorData.motionData[1].group == MOTION_GROUP_DANTE::AGNI_RUDRA)) {
			return true;
		}

        if ((actorData.state & STATE::IN_AIR) && (actorData.action == ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH) &&
            (actorData.motionData[1].group == MOTION_GROUP_DANTE::DARKSLAYER)) {
            return true;
        }

        break;
    }
    case CHARACTER::VERGIL: {
        if ((actorData.state & STATE::IN_AIR) && (actorData.action == ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_2) &&
            (actorData.motionData[1].group == MOTION_GROUP_VERGIL::YAMATO_FORCE_EDGE)) {
            return true;
        }

		if ((actorData.state & STATE::IN_AIR) && (actorData.action == ACTION_VERGIL::BEOWULF_LUNAR_PHASE_LEVEL_1) &&
			(actorData.motionData[1].group == MOTION_GROUP_VERGIL::BEOWULF)) {
			return true;
		}


		if ((actorData.state & STATE::IN_AIR) && (actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_2) &&
            (actorData.motionData[1].group == MOTION_GROUP_VERGIL::YAMATO) && activeCrimsonGameplay.Gameplay.Vergil.judgementCutRework
            && ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1]) {
			return true;
		}

        break;
    }
    }

    return false;
}

bool EndActionLedge(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return false;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;

    if (AirActionCheck(actorData)) {
        return true;
    }

    return false;
}

bool DecreaseAltitude(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return false;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    auto playerIndex = actorData.newPlayerIndex;

    if (AirActionCheck(actorData)) {
        return true;
    }

    return false;
}

// export void Actor_Init()
// {
// 	LogFunction();

// 	// Reset Actor Mode
// 	{
// 		constexpr byte8 sect0[] =
// 		{
// 			0x48, 0x8B, 0x5C, 0x24, 0x50, // mov rbx,[rsp+50]
// 		};
// 		auto func = old_CreateFunction(ResetActorMode, (appBaseAddr + 0x1E14E6), true, true, sizeof(sect0));
// 		CopyMemory(func.sect0, sect0, sizeof(sect0));
// 		ResetActorModeAddr = func.addr;
// 		/*
// 		dmc3.exe+1E14E1 - 48 8B 5C 24 50 - mov rbx,[rsp+50]
// 		dmc3.exe+1E14E6 - 48 83 C4 40    - add rsp,40
// 		*/
// 	}
// }

void UpdateLockOns(byte8* dataAddr) {
    // Update Lock Ons will now turn on or off automatically based on if doppelganger is summoned or multiple player actors are in-game.

    // 	if (!activeConfig.updateLockOns)
    // 	{
    // 		return;
    // 	}

    auto pool_14299 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
    if (!pool_14299 || !pool_14299[3]) {
        return;
    }
    auto mainActorBaseAddr = pool_14299[3];
    auto& mainActorData    = *reinterpret_cast<PlayerActorData*>(mainActorBaseAddr);
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	auto pool_328 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_328 || !pool_328[8]) {
		return;
	}
	auto& eventData = *reinterpret_cast<EventData*>(pool_328[8]);
	auto pool_19337 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E30);
	if (!pool_19337 || !pool_19337[1]) {
		return;
	}
	auto eventFlags = reinterpret_cast<byte32*>(pool_19337[1]);

    /*

    dmc3.exe+215ED5 - 83 BC 87 70CA0100 02  - cmp dword ptr [rdi+rax*4+0001CA70],02 { 2 }


    */

    // // Artemis Fix // Disables Update Lock-Ons when Charging Artemis (has the downside of
    // basically breaking doppel/multiplayer lock-on stuff while this is happening).
    /*{
            auto& actorData = *reinterpret_cast<PlayerActorDataDante*>(mainActorBaseAddr);

            auto rangedWeapon = actorData.newWeapons[actorData.rangedWeaponIndex];

            if
                    (
                            (actorData.character == CHARACTER::DANTE) &&
                            (rangedWeapon == WEAPON::ARTEMIS) &&
                            (actorData.artemisStatus != 0) &&
                            (
                                    (actorData.buttons[0] & GetBinding(BINDING::SHOOT)) ||
                                    (
                                            (actorData.style == STYLE::GUNSLINGER) &&
                                            (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION))
                                            )
                                    )
                            )
            {
                    return;
            }
    }*/
    //candidate 11
    if (mainActorData.doppelganger || (activeConfig.Actor.playerCount > 1 || 
		(activeConfig.Actor.playerCount == 1 &&
			sessionData.mission == 19 &&
			eventFlags[20] == 2))) {
        for_all(actorIndex, g_playerActorBaseAddrs.count) {
            auto actorBaseAddr = g_playerActorBaseAddrs[actorIndex];
            if (!actorBaseAddr) {
                continue;
            }
            auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

            // if (actorBaseAddr == mainActorBaseAddr)
            // {
            // 	continue;
            // }
            if (actorBaseAddr != mainActorBaseAddr) {
                UpdateLockOn(actorBaseAddr, dataAddr);
            }
        }
    }
}

void ToggleDeplete(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Deplete Quicksilver
    {
        auto addr             = (appBaseAddr + 0x1F8A40);
        auto jumpAddr         = (appBaseAddr + 0x1F8A48);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+1F8A40 - F3 0F59 88 70010000 - mulss xmm1,[rax+00000170]
        dmc3.exe+1F8A48 - E8 238DFEFF         - call dmc3.exe+1E1770
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax
            0xF3, 0x0F, 0x59, 0x08,                                     // mulss xmm1,[rax]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<float**>(func.sect0 + 2) = &activeCrimsonGameplay.Cheats.Misc.quicksilverDepletion;
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Deplete Doppelganger
    {
        auto addr             = (appBaseAddr + 0x1F89D1);
        auto jumpAddr         = (appBaseAddr + 0x1F89D9);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+1F89D1 - F3 0F59 88 74010000 - mulss xmm1,[rax+00000174]
        dmc3.exe+1F89D9 - E8 928DFEFF         - call dmc3.exe+1E1770
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax
            0xF3, 0x0F, 0x59, 0x08,                                     // mulss xmm1,[rax]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<float**>(func.sect0 + 2) = &activeCrimsonGameplay.Cheats.Misc.doppelgangerDepletion;
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Deplete Devil
    {
        auto addr             = (appBaseAddr + 0x1F8B49);
        auto jumpAddr         = (appBaseAddr + 0x1F8B51);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+1F8B49 - F3 0F59 88 78010000 - mulss xmm1,[rax+00000178]
        dmc3.exe+1F8B51 - E8 1A8CFEFF         - call dmc3.exe+1E1770
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax
            0xF3, 0x0F, 0x59, 0x08,                                     // mulss xmm1,[rax]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<float**>(func.sect0 + 2) = &activeCrimsonGameplay.Cheats.Misc.dTDepletion;
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

void ToggleOrbReach(bool enable) {
    LogFunction(enable);

    static bool run = false;

    {
        auto addr             = (appBaseAddr + 0x1B655F);
        auto jumpAddr         = (appBaseAddr + 0x1B6567);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+1B655F - F3 0F10 35 2DFB3000 - movss xmm6,[dmc3.exe+4C6094]
        dmc3.exe+1B6567 - EB 2B               - jmp dmc3.exe+1B6594
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x50,                                                       // push rax
            0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax
            0xF3, 0x0F, 0x10, 0x30,                                     // movss xmm6,[rax]
            0x58,                                                       // pop rax
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<float**>(func.sect0 + 3) = &activeCrimsonGameplay.Cheats.Misc.orbReach;
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

void ToggleDamage(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Apply Damage
    {
        auto addr             = (appBaseAddr + 0x88512);
        auto jumpAddr         = (appBaseAddr + 0x88517);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+88512 - F3 0F10 40 08 - movss xmm0,[rax+08]
        dmc3.exe+88517 - F3 41 0F5C C0 - subss xmm0,xmm8
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rax, 0xF3, 0x41, 0x0F, 0x10, 0xC8, // movss xmm1,xmm8
        };

        constexpr byte8 sect2[] = {
            0xF3, 0x44, 0x0F, 0x10, 0xC0, // movss xmm8,xmm0
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(ApplyDamage, jumpAddr, true, true, 0, sizeof(sect1), (sizeof(sect2) + size), 0, 0, true, true, false);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            CopyMemory((func.sect2 + sizeof(sect2)), addr, size, MemoryFlags_VirtualProtectSource);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

byte8* SaveFix(byte8* actorBaseAddr) {
    auto newActorBaseAddr = g_playerActorBaseAddrs[0];
    if (newActorBaseAddr != 0) {
        return newActorBaseAddr;
    }

    return actorBaseAddr;
}

// // @Remove
// bool WriteVisibleFalse(byte8 * baseAddr)
// {
// 	if (!baseAddr)
// 	{
// 		return false;
// 	}

// 	if (g_visible)
// 	{
// 		return true;
// 	}

// 	return false;
// }

// // @Remove
// bool WriteVisibleTrue(byte8 * baseAddr)
// {
// 	if (!baseAddr)
// 	{
// 		return false;
// 	}

// 	if (g_visible)
// 	{
// 		return true;
// 	}

// 	return false;
// }

bool SetVisible(byte8* actorBaseAddr) {

    if (!actorBaseAddr) {
        return false;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

    auto playerIndex    = actorData.newPlayerIndex;
    auto characterIndex = actorData.newCharacterIndex;
    auto entityIndex    = actorData.newEntityIndex;

    auto& playerData = GetPlayerData(playerIndex);

    if (g_quicksilver && (actorBaseAddr == g_playerActorBaseAddrs[2]) && (actorData.newCharacterIndex != playerData.activeCharacterIndex)) {
        return true;
    }

    return false;
}

void ToggleDergil(uint8 value) {
    LogFunction(value);

    static bool run = false;

    using namespace DERGIL;

    // New Color
    {
        auto addr             = (appBaseAddr + 0x18412F);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+18412F - 83 79 78 03 - cmp dword ptr [rcx+78],03
        dmc3.exe+184133 - 75 0F       - jne dmc3.exe+184144
        dmc3.exe+184135 - 49 8B 45 00 - mov rax,[r13+00]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        backupHelper.Restore(addr);

        if (value == FORCE_OFF) {
            Write<byte8>((addr + 4), 0xEB);
        } else if (value == FORCE_ON) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        }
    }

    // New Color 2
    {
        auto addr             = (appBaseAddr + 0x184251);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+184251 - 83 79 78 03 - cmp dword ptr [rcx+78],03
        dmc3.exe+184255 - 75 0E       - jne dmc3.exe+184265
        dmc3.exe+184257 - 48 8B 07    - mov rax,[rdi]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        backupHelper.Restore(addr);

        if (value == FORCE_OFF) {
            Write<byte8>((addr + 4), 0xEB);
        } else if (value == FORCE_ON) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        }
    }

    // Teleport
    {
        auto addr             = (appBaseAddr + 0x180C1B);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+180C1B - 83 7A 78 03       - cmp dword ptr [rdx+78],03
        dmc3.exe+180C1F - 75 2F             - jne dmc3.exe+180C50
        dmc3.exe+180C21 - 83 B9 10EF0000 01 - cmp dword ptr [rcx+0000EF10],01
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        backupHelper.Restore(addr);

        if (value == FORCE_OFF) {
            Write<byte8>((addr + 4), 0xEB);
        } else if (value == FORCE_ON) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        }
    }

    // Teleport 2
    {
        auto addr             = (appBaseAddr + 0x17A68E);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+17A68E - 83 7A 78 03       - cmp dword ptr [rdx+78],03
        dmc3.exe+17A692 - 0F85 BE030000     - jne dmc3.exe+17AA56
        dmc3.exe+17A698 - 83 BB 10EF0000 01 - cmp dword ptr [rbx+0000EF10],01
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        backupHelper.Restore(addr);

        if (value == FORCE_OFF) {
            Write<byte16>((addr + 4), 0xE990);
        } else if (value == FORCE_ON) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        }
    }

    // Color
    {
        auto addr             = (appBaseAddr + 0x186414);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+186414 - 83 7A 78 03    - cmp dword ptr [rdx+78],03
        dmc3.exe+186418 - 0F85 84010000  - jne dmc3.exe+1865A2
        dmc3.exe+18641E - 48 89 5C 24 30 - mov [rsp+30],rbx
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        backupHelper.Restore(addr);

        if (value == FORCE_OFF) {
            Write<byte16>((addr + 4), 0xE990);
        } else if (value == FORCE_ON) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        }
    }

    // Color 2
    {
        auto addr             = (appBaseAddr + 0x18642F);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+18642F - 83 7A 78 03 - cmp dword ptr [rdx+78],03
        dmc3.exe+186433 - 75 63       - jne dmc3.exe+186498
        dmc3.exe+186435 - 48 8B 03    - mov rax,[rbx]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        backupHelper.Restore(addr);

        if (value == FORCE_ON) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        }
    }

    // Color 3
    {
        auto addr             = (appBaseAddr + 0x1864A8);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+1864A8 - 83 79 78 03 - cmp dword ptr [rcx+78],03
        dmc3.exe+1864AC - 75 6F       - jne dmc3.exe+18651D
        dmc3.exe+1864AE - 48 8B 03    - mov rax,[rbx]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        backupHelper.Restore(addr);

        if (value == FORCE_ON) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        }
    }

    // Color 4
    {
        auto addr             = (appBaseAddr + 0x186534);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+186534 - 83 79 78 03 - cmp dword ptr [rcx+78],03
        dmc3.exe+186538 - 75 63       - jne dmc3.exe+18659D
        dmc3.exe+18653A - 48 8B 03    - mov rax,[rbx]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        backupHelper.Restore(addr);

        if (value == FORCE_ON) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        }
    }

    // Sparda Aura
    {
        auto addr             = (appBaseAddr + 0x178A04);
        constexpr uint32 size = 2;
        /*
        dmc3.exe+178A04 - 75 05       - jne dmc3.exe+178A0B
        dmc3.exe+178A06 - BA F7000000 - mov edx,000000F7
        dmc3.exe+178A0B - E8 90F21600 - call dmc3.exe+2E7CA0
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        backupHelper.Restore(addr);

        if (value == FORCE_OFF) {
            Write<byte8>(addr, 0xEB);
        } else if (value == FORCE_ON) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        }
    }

    // Devil Aura
    {
        auto addr             = (appBaseAddr + 0x178A59);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+178A59 - 83 79 78 03      - cmp dword ptr [rcx+78],03
        dmc3.exe+178A5D - 0F84 B1000000    - je dmc3.exe+178B14
        dmc3.exe+178A63 - 0F28 05 164B1E00 - movaps xmm0,[dmc3.exe+35D580]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        backupHelper.Restore(addr);

        if (value == FORCE_OFF) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else if (value == FORCE_ON) {
            Write<byte16>((addr + 4), 0xE990);
        }
    }

    run = true;
}

// $ActorToggleStart

namespace Actor {

void Toggle(bool enable) {
    LogFunction(enable);

    static bool run = false;

    if (!run) {
        if (!g_playerActorBaseAddrs.Init(512)) {
            Log("g_playerActorBaseAddrs.Init failed.");

            return;
        }
        // else if (!g_enemyActorBaseAddrs.Init(512))
        // {
        // 	Log("g_enemyActorBaseAddrs.Init failed.");

        // 	return;
        // }
        // else if (!g_enableCollisions.Init(512))
        // {
        // 	Log("g_enableCollisions.Init failed.");

        // 	return;
        // }
    }

    // Register Weapon
    {
        if (!run) {
            RegisterWeapon[WEAPON::REBELLION]         = func_2310B0;
            RegisterWeapon[WEAPON::CERBERUS]          = func_22EC90;
            RegisterWeapon[WEAPON::AGNI_RUDRA]        = func_227870;
            RegisterWeapon[WEAPON::NEVAN]             = func_22A1E0;
            RegisterWeapon[WEAPON::BEOWULF_DANTE]     = func_228CF0;
            RegisterWeapon[WEAPON::EBONY_IVORY]       = func_22B0C0;
            RegisterWeapon[WEAPON::SHOTGUN]           = func_2306B0;
            RegisterWeapon[WEAPON::ARTEMIS]           = func_22C4A0;
            RegisterWeapon[WEAPON::SPIRAL]            = func_2300A0;
            RegisterWeapon[WEAPON::KALINA_ANN]        = func_22BA30;
            RegisterWeapon[WEAPON::YAMATO_VERGIL]     = func_22D960;
            RegisterWeapon[WEAPON::BEOWULF_VERGIL]    = func_228CF0;
            RegisterWeapon[WEAPON::YAMATO_FORCE_EDGE] = func_2298E0;
            RegisterWeapon[WEAPON::YAMATO_BOB]        = func_231A30;
        }
    }

    // Actor Data Size
    {
        constexpr uint32 size = (128 * 1024);
        // Dante
        Write<uint32>((appBaseAddr + 0x1DEBE1 + 1),
            (enable) ? size : PLAYER_ACTOR_DATA_SIZE::DANTE); // dmc3.exe+1DEBE1 - BA C0B80000 - mov edx,0000B8C0
        // Bob
        Write<uint32>((appBaseAddr + 0x1DEAC8 + 1),
            (enable) ? size : PLAYER_ACTOR_DATA_SIZE::BOB); // dmc3.exe+1DEAC8 - BA 80B60000 - mov edx,0000B680
        // Lady
        Write<uint32>((appBaseAddr + 0x1DE9CC + 1),
            (enable) ? size : PLAYER_ACTOR_DATA_SIZE::LADY); // dmc3.exe+1DE9CC - BA 80820000 - mov edx,00008280
        // Vergil
        Write<uint32>((appBaseAddr + 0x1DE8B3 + 1),
            (enable) ? size : PLAYER_ACTOR_DATA_SIZE::VERGIL); // dmc3.exe+1DE8B3 - BA C0B80000 - mov edx,0000B8C0
    }

    Actor::ToggleBase(enable);
    Actor::ToggleRelocations(enable);
    Sound::ToggleRelocations(enable);
    Actor::ToggleModelCountAdjustments(enable);
    Actor::ToggleWeaponCountAdjustments(enable);
    Actor::ToggleEffectRelocations(enable);

    // ToggleHideDefaultActors(enable);

    // Model Physics Metadata Pool Offsets
    {
        static uint32* offs = 0;
        auto defaultOffs    = reinterpret_cast<uint32*>(appBaseAddr + 0x4E0328);

        if (!run) {
            offs = reinterpret_cast<uint32*>(HighAlloc(64));
            if (!offs) {
                Log("HighAlloc failed.");

                return;
            }

            old_for_all(uint32, index, 7) {
                offs[index] = (index * 24);
            }
        }

        WriteAddress(
            (appBaseAddr + 0x1FA60B), (enable) ? offs : defaultOffs, 7); // dmc3.exe+1FA60B - 48 8D 0D 165D2E00 - lea rcx,[dmc3.exe+4E0328]
        WriteAddress(
            (appBaseAddr + 0x1FAA57), (enable) ? offs : defaultOffs, 7); // dmc3.exe+1FAA57 - 48 8D 0D CA582E00 - lea rcx,[dmc3.exe+4E0328]
        WriteAddress(
            (appBaseAddr + 0x1FAA77), (enable) ? offs : defaultOffs, 7); // dmc3.exe+1FAA77 - 48 8D 15 AA582E00 - lea rdx,[dmc3.exe+4E0328]
        WriteAddress(
            (appBaseAddr + 0x1FAA97), (enable) ? offs : defaultOffs, 7); // dmc3.exe+1FAA97 - 4C 8D 05 8A582E00 - lea r8,[dmc3.exe+4E0328]
        WriteAddress(
            (appBaseAddr + 0x1FB031), (enable) ? offs : defaultOffs, 7); // dmc3.exe+1FB031 - 48 8D 3D F0522E00 - lea rdi,[dmc3.exe+4E0328]
        WriteAddress(
            (appBaseAddr + 0x1FBAC4), (enable) ? offs : defaultOffs, 7); // dmc3.exe+1FBAC4 - 48 8D 3D 5D482E00 - lea rdi,[dmc3.exe+4E0328]
    }

    // Update Model Dante
    {
        auto addr             = (appBaseAddr + 0x212CB3);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+212CB3 - E8 98200000       - call dmc3.exe+214D50
        dmc3.exe+212CB8 - 48 8D 86 A0380000 - lea rax,[rsi+000038A0]
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(UpdateModel<PlayerActorDataDante>);
        }

        if (enable) {
            WriteCall(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Update Model Vergil
    {
        auto addr             = (appBaseAddr + 0x220A30);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+220A30 - E8 AB150000          - call dmc3.exe+221FE0
        dmc3.exe+220A35 - 49 8D 84 24 A0380000 - lea rax,[r12+000038A0]
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(UpdateModel<PlayerActorDataVergil>);
        }

        if (enable) {
            WriteCall(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Coat Update Dante
    {
        auto addr             = (appBaseAddr + 0x2120C4);
        auto jumpAddr         = (appBaseAddr + 0x2120CB);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+2120C4 - 48 8B 96 98180000 - mov rdx,[rsi+00001898]
        dmc3.exe+2120CB - 48 8D 8E 40750000 - lea rcx,[rsi+00007540]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x80, 0xBE, 0x00, 0x00, 0x00, 0x00, 0x01, // cmp byte ptr [rsi+0000B8C0],01
            0x75, 0x12,                               // jne short
            0x80, 0xBE, 0x00, 0x00, 0x00, 0x00, 0x00, // cmp byte ptr [rsi+0000B8C0],02
            0x75, 0x09,                               // jne short
            0x48, 0x8B, 0x96, 0x00, 0x00, 0x00, 0x00, // mov rdx,[rsi+000018A8]
            0xEB, 0x07,                               // jmp short
            0x48, 0x8B, 0x96, 0x00, 0x00, 0x00, 0x00, // mov rdx,[rsi+00001898]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint32*>(func.sect0 + 2)    = offsetof(PlayerActorData, newForceFiles);
            *reinterpret_cast<uint32*>(func.sect0 + 0xB)  = offsetof(PlayerActorData, newForceFilesCharacter);
            *reinterpret_cast<uint8*>(func.sect0 + 0xF)   = CHARACTER::LADY;
            *reinterpret_cast<uint32*>(func.sect0 + 0x15) = offsetof(PlayerActorData, newModelPhysicsMetadataPool[0][5]);
            *reinterpret_cast<uint32*>(func.sect0 + 0x1E) = offsetof(PlayerActorData, newModelPhysicsMetadataPool[0][3]);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Coat Update Vergil
    {
        auto addr             = (appBaseAddr + 0x220506);
        auto jumpAddr         = (appBaseAddr + 0x22050D);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+220506 - 48 8B 96 98180000 - mov rdx,[rsi+00001898]
        dmc3.exe+22050D - 48 8D 8E 40750000 - lea rcx,[rsi+00007540]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x80, 0xBE, 0xC0, 0xB8, 0x00, 0x00, 0x01, // cmp byte ptr [rsi+0000B8C0],01
            0x75, 0x12,                               // jne short
            0x80, 0xBE, 0x00, 0x00, 0x00, 0x00, 0x00, // cmp byte ptr [rsi+0000B8C0],02
            0x75, 0x09,                               // jne short
            0x48, 0x8B, 0x96, 0x00, 0x00, 0x00, 0x00, // mov rdx,[rsi+000018A8]
            0xEB, 0x07,                               // jmp short
            0x48, 0x8B, 0x96, 0x00, 0x00, 0x00, 0x00, // mov rdx,[rsi+00001898]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint32*>(func.sect0 + 2)    = offsetof(PlayerActorData, newForceFiles);
            *reinterpret_cast<uint32*>(func.sect0 + 0xB)  = offsetof(PlayerActorData, newForceFilesCharacter);
            *reinterpret_cast<uint8*>(func.sect0 + 0xF)   = CHARACTER::LADY;
            *reinterpret_cast<uint32*>(func.sect0 + 0x15) = offsetof(PlayerActorData, newModelPhysicsMetadataPool[0][5]);
            *reinterpret_cast<uint32*>(func.sect0 + 0x1E) = offsetof(PlayerActorData, newModelPhysicsMetadataPool[0][3]);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Devil Coat Update Ignore Range Check
    {
        WriteAddress((appBaseAddr + 0x218982), (enable) ? (appBaseAddr + 0x218988) : (appBaseAddr + 0x218F81), 6);
        /*
        dmc3.exe+218982 - 0F87 F9050000     - ja dmc3.exe+218F81
        dmc3.exe+218988 - 83 BF 183A0000 01 - cmp dword ptr [rdi+00003A18],01
        */
    }

    // Update Model Partitions Dante
    {
        auto addr             = (appBaseAddr + 0x215577);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+215577 - E8 74140000       - call dmc3.exe+2169F0
        dmc3.exe+21557C - 48 81 C7 40750000 - add rdi,00007540
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Update Model Partitions Vergil
    {
        auto addr             = (appBaseAddr + 0x22285C);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+22285C - E8 BF0B0000       - call dmc3.exe+223420
        dmc3.exe+222861 - 48 8D B7 40750000 - lea rsi,[rdi+00007540]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Position Update Ebony & Ivory
    {
        auto addr             = (appBaseAddr + 0x22B60F);
        auto jumpAddr         = (appBaseAddr + 0x22B616);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+22B60F - 0FB6 90 9E3E0000 - movzx edx,byte ptr [rax+00003E9E]
        dmc3.exe+22B616 - 8D 42 FD         - lea eax,[rdx-03]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x80, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x01, // cmp byte ptr [rax+0000B8C0],01
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00,       // je dmc3.exe+22B7E2
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, (sizeof(sect0) + size));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            CopyMemory((func.sect0 + sizeof(sect0)), addr, size, MemoryFlags_VirtualProtectSource);
            *reinterpret_cast<uint32*>(func.sect0 + 2) = offsetof(PlayerActorData, newForceFiles);
            WriteAddress((func.sect0 + 7), (appBaseAddr + 0x22B7E2), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Position Update Artemis
    {
        auto addr             = (appBaseAddr + 0x22EC27);
        auto jumpAddr         = (appBaseAddr + 0x22EC2E);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+22EC27 - 0FB6 82 9E3E0000 - movzx eax,byte ptr [rdx+00003E9E]
        dmc3.exe+22EC2E - 3C 07            - cmp al,07
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x80, 0xBA, 0x00, 0x00, 0x00, 0x00, 0x01, // cmp byte ptr [rdx+0000B8C0],01
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00,       // je dmc3.exe+22EC65
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, (sizeof(sect0) + size));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            CopyMemory((func.sect0 + sizeof(sect0)), addr, size, MemoryFlags_VirtualProtectSource);
            *reinterpret_cast<uint32*>(func.sect0 + 2) = offsetof(PlayerActorData, newForceFiles);
            WriteAddress((func.sect0 + 7), (appBaseAddr + 0x22EC65), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Input Update Wrapper
    {
        auto addr             = (appBaseAddr + 0x1F84F1);
        auto addr2            = (appBaseAddr + 0x1F7C05);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1F84F1 - call dmc3.exe+1EBCF0 { in PreCPlController }
        dmc3.exe+1F7C05 - call dmc3.exe+1EBCF0 { in UpdatePlayerActorInput }
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            backupHelper.Save(addr2, size);
            func = old_CreateFunction(UpdatePlayerInputWrapper, 0, true, false);
        }

        if (enable) {
            WriteCall(addr, func.addr, (size - 5));
            WriteCall(addr2, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
            backupHelper.Restore(addr2);
        }
    }

    // Model Effect Mode Wrapper
    {
        auto addr             = (appBaseAddr + 0x1F7CC4);
        auto addr2            = (appBaseAddr + 0x1F7D4A);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1F7CC4 - call dmc3.exe+1FCB10 { in UpdatePlayerActorInput, non-clone: mode 7 }
        dmc3.exe+1F7D4A - call dmc3.exe+1FCB10 { in UpdatePlayerActorInput, clone: mode 6, Vergil 7 }
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            backupHelper.Save(addr2, size);
            func = old_CreateFunction(SetModelEffectModeWrapper, 0, true, false);
        }

        if (enable) {
            WriteCall(addr, func.addr, (size - 5));
            WriteCall(addr2, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
            backupHelper.Restore(addr2);
        }
    }

    // Weapon Switch Controller Dante
    {
        auto addr             = (appBaseAddr + 0x1E25EB);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1E25EB - E8 F0820000 - call dmc3.exe+1EA8E0
        dmc3.exe+1E25F0 - 48 8B CB    - mov rcx,rbx
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(WeaponSwitchController<PlayerActorDataDante>, 0, true, false);
        }

        if (enable) {
            WriteCall(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Weapon Switch Controller Vergil
    {
        auto addr             = (appBaseAddr + 0x1E25E1);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1E25E1 - E8 EA470000 - call dmc3.exe+1E6DD0
        dmc3.exe+1E25E6 - EB 08       - jmp dmc3.exe+1E25F0
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(WeaponSwitchController<PlayerActorDataVergil>, 0, true, false);
        }

        if (enable) {
            WriteCall(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Activate Quicksilver
    {
        auto addr             = (appBaseAddr + 0x1E94AA);
        auto jumpAddr         = (appBaseAddr + 0x1E94B1);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+1E94AA - C6 87 61630000 01       - mov byte ptr [rdi+00006361],01
        dmc3.exe+1E94B1 - C7 87 40630000 02000000 - mov [rdi+00006340],00000002
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(ActivateQuicksilver, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Deactivate Quicksilver
    {
        auto addr             = (appBaseAddr + 0x1E9551);
        auto jumpAddr         = (appBaseAddr + 0x1E9558);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+1E9551 - 40 88 B7 61630000 - mov [rdi+00006361],sil
        dmc3.exe+1E9558 - 89 B7 40630000    - mov [rdi+00006340],esi
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(DeactivateQuicksilver, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    /*
    dmc3.exe+1F8AEE - C7 87 20010000 01000000 - mov [rdi+00000120],00000001 { 1 }

    */

    // Deactivate Quicksilver 2
    {
        auto addr             = (appBaseAddr + 0x1EAC19);
        auto jumpAddr         = (appBaseAddr + 0x1EAC20);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+1EAC19 - C6 81 61630000 00       - mov byte ptr [rcx+00006361],00
        dmc3.exe+1EAC20 - C7 81 40630000 00000000 - mov [rcx+00006340],00000000
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(DeactivateQuicksilver, jumpAddr, true, true, size);
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Activate Doppelganger
    {
        auto addr             = (appBaseAddr + 0x1E9235);
        auto jumpAddr         = (appBaseAddr + 0x1E930E);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+1E9235 - C7 87 54640000 01000000 - mov [rdi+00006454],00000001
        dmc3.exe+1E923F - 8B 88 EC010000          - mov ecx,[rax+000001EC]
        dmc3.exe+1E930E - B0 01                   - mov al,01
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(ActivateDoppelganger, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // DeactivateDoppelganger manual
    {
        auto addr             = (appBaseAddr + 0x1E933B);
        auto jumpAddr         = (appBaseAddr + 0x1E930E);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+1E933B - C7 87 54640000 02000000 - mov [rdi+00006454],00000002
        dmc3.exe+1E9345 - 8B 88 EC010000          - mov ecx,[rax+000001EC]
        dmc3.exe+1E930E - B0 01                   - mov al,01
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(DeactivateDoppelgangerManual, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // DeactivateDoppelganger 2
    {
        auto addr             = (appBaseAddr + 0x1F89E9);
        auto jumpAddr         = (appBaseAddr + 0x1F8A00);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+1F89E9 - C7 87 54640000 02000000 - mov [rdi+00006454],00000002
        dmc3.exe+1F89F3 - 48 8B CF                - mov rcx,rdi
        dmc3.exe+1F8A00 - 80 BF 61630000 01       - cmp byte ptr [rdi+00006361],01
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(DeactivateDoppelganger, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // DeactivateDoppelgangerDeathCheck
    {
        auto addr             = (appBaseAddr + 0x1E2AD1);
        auto jumpAddr         = (appBaseAddr + 0x1E2AD8);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+1E2AD1 - 48 8B 81 78640000 - mov rax,[rcx+00006478]
        dmc3.exe+1E2AD8 - C6 81 62630000 00 - mov byte ptr [rcx+00006362],00
        */

        static Function func = {};

        constexpr byte8 sect2[] = {
            0x84, 0xC0,                               // test al,al
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00,       // jne dmc3.exe+1E2B63
            0x48, 0x8B, 0x81, 0x78, 0x64, 0x00, 0x00, // mov rax,[rcx+00006478]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(DeactivateDoppelgangerDeathCheck, jumpAddr, true, false, 0, 0, sizeof(sect2));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1E2B63), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Disable Doppelganger Rate Controller
    {
        Write<byte8>((appBaseAddr + 0x1E25C8), (enable) ? 0xEB : 0x75);
        /*
        dmc3.exe+1E25C8 - 75 08    - jne dmc3.exe+1E25D2
        dmc3.exe+1E25CA - 48 8B CB - mov rcx,rbx
        */
        // The vanilla delay cycler is called from DoppelgangerInputDelayController instead.
    }

    // Devil Disable Doppelganger Check
    {
        auto addr             = (appBaseAddr + 0x1E776E);
        auto jumpAddr         = (appBaseAddr + 0x1E7785);
        constexpr uint32 size = 9;
        /*
        dmc3.exe+1E776E - 80 BF 62630000 01 - cmp byte ptr [rdi+00006362],01
        dmc3.exe+1E7775 - 75 0E             - jne dmc3.exe+1E7785
        dmc3.exe+1E7777 - 40 88 B7 AF3E0000 - mov [rdi+00003EAF],sil
        dmc3.exe+1E777E - 32 C0             - xor al,al
        dmc3.exe+1E7780 - E9 xxxxxxxx       - jmp dmc3.exe+1E7926
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                         // test al,al
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00, // jne dmc3.exe+1E7777
            0xE9, 0x00, 0x00, 0x00, 0x00,       // jmp dmc3.exe+1E7785
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(DoppelgangerBlocksDevilTrigger, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1E7777), 6);
            WriteAddress((func.sect2 + 8), (appBaseAddr + 0x1E7785), 5);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Devil Button Check
    {
        auto addr             = (appBaseAddr + 0x1E77DC);
        auto jumpAddr         = (appBaseAddr + 0x1E77E9);
        constexpr uint32 size = 13;
        /*
        dmc3.exe+1E77DC - 40 38 B7 9B3E0000   - cmp [rdi+00003E9B],sil
        dmc3.exe+1E77E3 - 0F85 D4000000       - jne dmc3.exe+1E78BD
        dmc3.exe+1E77E9 - F3 0F10 87 B83E0000 - movss xmm0,[rdi+00003EB8]
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                         // test al,al
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00, // je dmc3.exe+1E7926
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(DevilButtonCheck, jumpAddr, true, false, 0, sizeof(sect1), (sizeof(sect2) + size));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            CopyMemory((func.sect2 + sizeof(sect2)), addr, size, MemoryFlags_VirtualProtectSource);
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1E7926), 6);
            WriteAddress((func.sect2 + sizeof(sect2) + 7), (appBaseAddr + 0x1E78BD), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Activate Devil Disable Flux
    {
        auto addr             = (appBaseAddr + 0x1E78A5);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1E78A5 - E8 161A0100 - call dmc3.exe+1F92C0
        dmc3.exe+1E78AA - B2 01       - mov dl,01
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Activate Devil
    {
        auto addr             = (appBaseAddr + 0x1E78AF);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1E78AF - E8 1C1C0100       - call dmc3.exe+1F94D0
        dmc3.exe+1E78B4 - C6 87 AE3E0000 01 - mov byte ptr [rdi+00003EAE],01
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(ActivateDevil);
        }

        if (enable) {
            WriteCall(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Deactivate Devil Disable Flux
    {
        auto addr             = (appBaseAddr + 0x1E78C9);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1E78C9 - E8 F2190100       - call dmc3.exe+1F92C0
        dmc3.exe+1E78CE - 48 8B 87 E83D0000 - mov rax,[rdi+00003DE8]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Deactivate Devil
    {
        auto addr             = (appBaseAddr + 0x1E78E6);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1E78E6 - E8 E51B0100 - call dmc3.exe+1F94D0
        dmc3.exe+1E78EB - BA 01000000 - mov edx,00000001
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(DeactivateDevil);
        }

        if (enable) {
            WriteCall(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Input Update Disable Actor Id Check
    {
        WriteAddress((appBaseAddr + 0x1EBD1E), (enable) ? (appBaseAddr + 0x1EBD24) : (appBaseAddr + 0x1EBDBF), 6);
        /*
        dmc3.exe+1EBD1E - 0F85 9B000000 - jne dmc3.exe+1EBDBF
        dmc3.exe+1EBD24 - 33 D2         - xor edx,edx
        */
    }

    // Input Update
    {
        auto addr             = (appBaseAddr + 0x1EBD2D);
        auto jumpAddr         = (appBaseAddr + 0x1EBD32);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1EBD2D - E8 3E0F1400 - call dmc3.exe+32CC70
        dmc3.exe+1EBD32 - 33 D2       - xor edx,edx
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x0F, 0xB6, 0x93, 0x00, 0x00, 0x00, 0x00, // movzx edx,byte ptr [rbx+0000B8C0]
            0xE8, 0x00, 0x00, 0x00, 0x00,             // call dmc3.exe+32CC70
            0x66, 0x23, 0x83, 0x00, 0x00, 0x00, 0x00, // and ax,[rbx+0000B8C0]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint32*>(func.sect0 + 3) = offsetof(PlayerActorData, newGamepad);
            WriteCall((func.sect0 + 7), (appBaseAddr + 0x32CC70));
            *reinterpret_cast<uint32*>(func.sect0 + 0xF) = offsetof(PlayerActorData, newButtonMask);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Input Update 2
    {
        auto addr             = (appBaseAddr + 0x1EBD42);
        auto jumpAddr         = (appBaseAddr + 0x1EBD47);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1EBD42 - E8 390F1400      - call dmc3.exe+32CC80
        dmc3.exe+1EBD47 - 0FB7 93 E0740000 - movzx edx,word ptr [rbx+000074E0]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x0F, 0xB6, 0x93, 0x00, 0x00, 0x00, 0x00, // movzx edx,byte ptr [rbx+0000B8C0]
            0xE8, 0x00, 0x00, 0x00, 0x00,             // call dmc3.exe+32CC80
            0x66, 0x23, 0x83, 0x00, 0x00, 0x00, 0x00, // and ax,[rbx+0000B8C0]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint32*>(func.sect0 + 3) = offsetof(PlayerActorData, newGamepad);
            WriteCall((func.sect0 + 7), (appBaseAddr + 0x32CC80));
            *reinterpret_cast<uint32*>(func.sect0 + 0xF) = offsetof(PlayerActorData, newButtonMask);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Input Update 3
    {
        auto addr             = (appBaseAddr + 0x1EBD64);
        auto jumpAddr         = (appBaseAddr + 0x1EBD6B);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+1EBD64 - 66 89 8B E4740000 - mov [rbx+000074E4],cx
        dmc3.exe+1EBD6B - 66 23 D0          - and dx,ax
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x66, 0x23, 0x8B, 0x00, 0x00, 0x00, 0x00, // and cx,[rbx+0000B8C0]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, (sizeof(sect0) + size));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            CopyMemory((func.sect0 + sizeof(sect0)), addr, size, MemoryFlags_VirtualProtectSource);
            *reinterpret_cast<uint32*>(func.sect0 + 3) = offsetof(PlayerActorData, newButtonMask);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Input Update 4
    {
        auto addr             = (appBaseAddr + 0x1EBD75);
        auto jumpAddr         = (appBaseAddr + 0x1EBD7C);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+1EBD75 - 66 89 93 E6740000 - mov [rbx+000074E6],dx
        dmc3.exe+1EBD7C - 33 D2             - xor edx,edx
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x66, 0x23, 0x93, 0x00, 0x00, 0x00, 0x00, // and dx,[rbx+0000B8C0]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, (sizeof(sect0) + size));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            CopyMemory((func.sect0 + sizeof(sect0)), addr, size, MemoryFlags_VirtualProtectSource);
            *reinterpret_cast<uint32*>(func.sect0 + 3) = offsetof(PlayerActorData, newButtonMask);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Input Update 5
    {
        auto addr             = (appBaseAddr + 0x1EBD7E);
        auto jumpAddr         = (appBaseAddr + 0x1EBD83);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1EBD7E - E8 8D0E1400 - call dmc3.exe+32CC10
        dmc3.exe+1EBD83 - 33 D2       - xor edx,edx
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x0F, 0xB6, 0x93, 0x00, 0x00, 0x00, 0x00, // movzx edx,byte ptr [rbx+0000B8C0]
            0xE8, 0x00, 0x00, 0x00, 0x00,             // call dmc3.exe+32CC10
            0x80, 0xBB, 0x00, 0x00, 0x00, 0x00, 0x01, // cmp byte ptr [rbx+0000B8C0],01
            0x74, 0x03,                               // je short
            0x66, 0x31, 0xC0,                         // xor ax,ax
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint32*>(func.sect0 + 3) = offsetof(PlayerActorData, newGamepad);
            WriteCall((func.sect0 + 7), (appBaseAddr + 0x32CC10));
            *reinterpret_cast<uint32*>(func.sect0 + 0xE) = offsetof(PlayerActorData, newEnableRightStick);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Input Update 6
    {
        auto addr             = (appBaseAddr + 0x1EBD97);
        auto jumpAddr         = (appBaseAddr + 0x1EBD9C);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1EBD97 - E8 740E1400 - call dmc3.exe+32CC10
        dmc3.exe+1EBD9C - 45 33 C0    - xor r8d,r8d
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x0F, 0xB6, 0x93, 0x00, 0x00, 0x00, 0x00, // movzx edx,byte ptr [rbx+0000B8C0]
            0xE8, 0x00, 0x00, 0x00, 0x00,             // call dmc3.exe+32CC10
            0x80, 0xBB, 0x00, 0x00, 0x00, 0x00, 0x01, // cmp byte ptr [rbx+0000B8C0],01
            0x74, 0x03,                               // je short
            0x66, 0x31, 0xC0,                         // xor ax,ax
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint32*>(func.sect0 + 3) = offsetof(PlayerActorData, newGamepad);
            WriteCall((func.sect0 + 7), (appBaseAddr + 0x32CC10));
            *reinterpret_cast<uint32*>(func.sect0 + 0xE) = offsetof(PlayerActorData, newEnableLeftStick);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Input Update 7
    {
        auto addr             = (appBaseAddr + 0x1EBDAF);
        auto jumpAddr         = (appBaseAddr + 0x1EBDB4);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1EBDAF - E8 9C0E1400 - call dmc3.exe+32CC50
        dmc3.exe+1EBDB4 - 33 D2       - xor edx,edx
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x0F, 0xB6, 0x93, 0x00, 0x00, 0x00, 0x00, // movzx edx,byte ptr [rbx+0000B8C0]
            0xE8, 0x00, 0x00, 0x00, 0x00,             // call dmc3.exe+32CC50
            0x80, 0xBB, 0x00, 0x00, 0x00, 0x00, 0x01, // cmp byte ptr [rbx+0000B8C0],01
            0x74, 0x03,                               // je short
            0x66, 0x31, 0xC0,                         // xor ax,ax
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint32*>(func.sect0 + 3) = offsetof(PlayerActorData, newGamepad);
            WriteCall((func.sect0 + 7), (appBaseAddr + 0x32CC50));
            *reinterpret_cast<uint32*>(func.sect0 + 0xE) = offsetof(PlayerActorData, newEnableRightStick);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Input Update 8
    {
        auto addr             = (appBaseAddr + 0x1EBE98);
        auto jumpAddr         = (appBaseAddr + 0x1EBE9D);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1EBE98 - E8 B30D1400       - call dmc3.exe+32CC50
        dmc3.exe+1EBE9D - 66 89 83 0A750000 - mov [rbx+0000750A],ax
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x0F, 0xB6, 0x93, 0x00, 0x00, 0x00, 0x00, // movzx edx,byte ptr [rbx+0000B8C0]
            0xE8, 0x00, 0x00, 0x00, 0x00,             // call dmc3.exe+32CC50
            0x80, 0xBB, 0x00, 0x00, 0x00, 0x00, 0x01, // cmp byte ptr [rbx+0000B8C0],01
            0x74, 0x03,                               // je short
            0x66, 0x31, 0xC0,                         // xor ax,ax
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<uint32*>(func.sect0 + 3) = offsetof(PlayerActorData, newGamepad);
            WriteCall((func.sect0 + 7), (appBaseAddr + 0x32CC50));
            *reinterpret_cast<uint32*>(func.sect0 + 0xE) = offsetof(PlayerActorData, newEnableLeftStick);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Extend Input Loop
    {
        WriteAddress((appBaseAddr + 0x32D0AA), (enable) ? (appBaseAddr + 0x32D0B0) : (appBaseAddr + 0x32D346), 6);
        /*
        dmc3.exe+32D0AA - 0F85 96020000  - jne dmc3.exe+32D346
        dmc3.exe+32D0B0 - 4C 8D 44 24 38 - lea r8,[rsp+38]
        */
    }

    // Extend Input Loop 2
    {
        Write<uint8>((appBaseAddr + 0x2AF8F + 2), (enable) ? 3 : 1);
        /*
        dmc3.exe+2AF8F - 83 F9 01 - cmp ecx,01
        dmc3.exe+2AF92 - 76 11    - jna dmc3.exe+2AFA5
        */
    }

    // Extend Input Loop 3
    {
        auto addr             = (appBaseAddr + 0x2AFA5);
        auto jumpAddr         = (appBaseAddr + 0x2AFC6);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+2AFA5 - E8 26FDFFFF - call dmc3.exe+2ACD0
        dmc3.exe+2AFC6 - 49 6B C8 2C - imul rcx,r8,2C
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0xE8, 0x00, 0x00, 0x00, 0x00, // call dmc3.exe+2ACD0
            0x44, 0x8B, 0xC7,             // mov r8d,edi
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteCall(func.sect0, (appBaseAddr + 0x2ACD0));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Extend Input Loop 4
    {
        Write<byte32>((appBaseAddr + 0x32CFB6 + 3), (enable) ? 0x63C : 0x624);
        /*
        dmc3.exe+32CFB6 - 48 81 FE 24060000 - cmp rsi,00000624
        dmc3.exe+32CFBD - 0F8C 7DFEFFFF     - jl dmc3.exe+32CE40
        */
    }

    // New Reset Lock-On
    {
        static Function func = {};

        constexpr byte8 sect0[] = {
            0x4C, 0x8D, 0x81, 0xC0, 0x41, 0x00, 0x00, // lea r8,[rcx+000041C0]
            0x41, 0xB9, 0xFF, 0x00, 0x00, 0x00,       // mov r9d,000000FF
            0xBA, 0x01, 0x00, 0x00, 0x00,             // mov edx,00000001
            0x45, 0x33, 0xDB,                         // xor r11d,r11d
            0x49, 0x8D, 0x40, 0x10,                   // lea rax,[r8+10]
            0x4D, 0x89, 0x98, 0x10, 0x10, 0x00, 0x00, // mov [r8+00001010],r11
            0x49, 0x89, 0x80, 0x18, 0x10, 0x00, 0x00, // mov [r8+00001018],rax
            0x49, 0x8D, 0x40, 0x18,                   // lea rax,[r8+18]
            0x90,                                     // nop
            0x90,                                     // nop
            0x90,                                     // nop
            0x90,                                     // nop
            0x90,                                     // nop
            0x48, 0x63, 0xCA,                         // movsxd  rcx,edx
            0x48, 0x8D, 0x40, 0x10,                   // lea rax,[rax+10]
            0x48, 0xC1, 0xE1, 0x04,                   // shl rcx,04
            0xFF, 0xC2,                               // inc edx
            0x48, 0x83, 0xC1, 0x10,                   // add rcx,10
            0x49, 0x03, 0xC8,                         // add rcx,r8
            0x48, 0x89, 0x48, 0xF0,                   // mov [rax-10],rcx
            0x49, 0x83, 0xE9, 0x01,                   // sub r9,01
            0x75, 0xE2,                               // jne short
            0x4D, 0x89, 0x98, 0x08, 0x10, 0x00, 0x00, // mov [r8+00001008],r11
            0x45, 0x89, 0x98, 0x48, 0x20, 0x00, 0x00, // mov [r8+00002048],r11d
            0xC3,                                     // ret
        };

        if (!run) {
            // backupHelper.Save(addr, size);
            func = old_CreateFunction(0, 0, false, true, sizeof(sect0), 0, 0, 0, 0, true);
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            ResetLockOn = reinterpret_cast<ResetLockOn_t>(func.addr);
        }

        // if (enable)
        // {
        // 	WriteJump(addr, func.addr, (size - 5));
        // }
        // else
        // {
        // 	backupHelper.Restore(addr);
        // }
    }

    // // Old Reset Lock-On
    // {
    // 	static Function func = {};

    // 	constexpr byte8 sect0[] =
    // 	{
    // 		0x41, 0xB9, 0xFF, 0x00, 0x00, 0x00,       // mov r9d,000000FF
    // 		0x4C, 0x8D, 0x81, 0xC8, 0x41, 0x00, 0x00, // lea r8,[rcx+000041C8]
    // 		0xBA, 0x01, 0x00, 0x00, 0x00,             // mov edx,00000001
    // 		0x45, 0x33, 0xDB,                         // xor r11d,r11d
    // 		0x49, 0x8D, 0x40, 0x08,                   // lea rax,[r8+08]
    // 		0x4D, 0x89, 0x98, 0x08, 0x10, 0x00, 0x00, // mov [r8+00001008],r11
    // 		0x49, 0x89, 0x80, 0x10, 0x10, 0x00, 0x00, // mov [r8+00001010],rax
    // 		0x49, 0x8D, 0x40, 0x10,                   // lea rax,[r8+10]
    // 		0x48, 0x63, 0xCA,                         // movsxd rcx,edx
    // 		0x48, 0x8D, 0x40, 0x10,                   // lea rax,[rax+10]
    // 		0x48, 0xC1, 0xE1, 0x04,                   // shl rcx,04
    // 		0xFF, 0xC2,                               // inc edx
    // 		0x48, 0x83, 0xC1, 0x08,                   // add rcx,08
    // 		0x49, 0x03, 0xC8,                         // add rcx,r8
    // 		0x48, 0x89, 0x48, 0xF0,                   // mov [rax-10],rcx
    // 		0x49, 0x83, 0xE9, 0x01,                   // sub r9,01
    // 		0x75, 0xE2,                               // jne short
    // 		0x4D, 0x89, 0x98, 0x00, 0x10, 0x00, 0x00, // mov [r8+00001000],r11
    // 		0x45, 0x89, 0x98, 0x40, 0x20, 0x00, 0x00, // mov [r8+00002040],r11d
    // 		0xC3,                                     // ret
    // 	};

    // 	if (!run)
    // 	{
    // 		func = old_CreateFunction(0, 0, false, true, sizeof(sect0), 0, 0, 0, 0, true);
    // 		CopyMemory(func.sect0, sect0, sizeof(sect0));
    // 		ResetLockOn = reinterpret_cast<ResetLockOn_t>(func.addr);
    // 	}
    // }

    // Reset Lock-On 2
    {
        auto addr             = (appBaseAddr + 0x1F8408);
        auto jumpAddr         = (appBaseAddr + 0x1F840D);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1F8408 - E8 5321FCFF         - call dmc3.exe+1BA560
        dmc3.exe+1F840D - 44 0FB6 87 18010000 - movzx r8d,byte ptr [rdi+00000118]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            mov_rcx_rdi,
            OPCODE_CALL,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteCall((func.sect0 + 3), ResetLockOn);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Reset Lock-On 3
    {
        auto addr             = (appBaseAddr + 0x1F90CB);
        auto jumpAddr         = (appBaseAddr + 0x1F90D0);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1F90CB - E8 9014FCFF      - call dmc3.exe+1BA560
        dmc3.exe+1F90D0 - 0FBF 87 C0000000 - movsx eax,word ptr [rdi+000000C0]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            mov_rcx_rdi,
            OPCODE_CALL,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteCall((func.sect0 + 3), ResetLockOn);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

#if g_enableLockOnFixes

    // New Update Lock-On
    {
        static Function func = {};

        constexpr byte8 sect0[] = {
            0x53,                                     // push rbx
            0x48, 0x8B, 0xDA,                         // mov rbx,rdx
            0xFF, 0x81, 0x08, 0x62, 0x00, 0x00,       // inc [rcx+00006208]
            0x48, 0x8B, 0x91, 0xD8, 0x51, 0x00, 0x00, // mov rdx,[rcx+000051D8]
            0x48, 0x85, 0xD2,                         // test rdx,rdx
            0x74, 0x20,                               // je short
            0x48, 0x8B, 0x42, 0x08,                   // mov rax,[rdx+08]
            0x48, 0x89, 0x81, 0xD8, 0x51, 0x00, 0x00, // mov [rcx+000051D8],rax
            0x48, 0x89, 0x1A,                         // mov [rdx],rbx
            0x48, 0x8B, 0x81, 0xD0, 0x51, 0x00, 0x00, // mov rax,[rcx+000051D0]
            0x48, 0x89, 0x42, 0x08,                   // mov [rdx+08],rax
            0x48, 0x89, 0x91, 0xD0, 0x51, 0x00, 0x00, // mov [rcx+000051D0],rdx
            0x5B,                                     // pop rbx
            0xC3,                                     // ret
        };

        if (!run) {
            func = old_CreateFunction(0, 0, false, true, sizeof(sect0), 0, 0, 0, 0, true);
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            UpdateLockOn = reinterpret_cast<UpdateLockOn_t>(func.addr);
        }
    }

    {
        auto addr             = (appBaseAddr + 0x1BB77C);
        auto jumpAddr         = (appBaseAddr + 0x1BB781);
        constexpr uint64 size = 5;
        /*
        dmc3.exe+1BB77C - 48 8B 5C 24 30 - mov rbx,[rsp+30]
        dmc3.exe+1BB781 - 48 83 C4 20    - add rsp,20
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(UpdateLockOns, jumpAddr, true, true, 0, sizeof(sect1), size);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, addr, size, MemoryFlags_VirtualProtectSource);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    {
        auto addr             = (appBaseAddr + 0x1BB789);
        auto jumpAddr         = (appBaseAddr + 0x1BB78E);
        constexpr uint64 size = 5;
        /*
        dmc3.exe+1BB789 - 48 8B 5C 24 30 - mov rbx,[rsp+30]
        dmc3.exe+1BB78E - 48 83 C4 20    - add rsp,20
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(UpdateLockOns, jumpAddr, true, true, 0, sizeof(sect1), size);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, addr, size, MemoryFlags_VirtualProtectSource);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // // Old Update Lock-On
    // {
    // 	static Function func = {};

    // 	constexpr byte8 sect0[] =
    // 	{
    // 		0x53,                                     // push rbx
    // 		0x48, 0x8B, 0xDA,                         // mov rbx,rdx
    // 		0xFF, 0x81, 0x08, 0x62, 0x00, 0x00,       // inc [rcx+00006208]
    // 		0x48, 0x8B, 0x91, 0xD8, 0x51, 0x00, 0x00, // mov rdx,[rcx+000051D8]
    // 		0x48, 0x85, 0xD2,                         // test rdx,rdx
    // 		0x74, 0x24,                               // je short
    // 		0x48, 0x8B, 0x42, 0x08,                   // mov rax,[rdx+08]
    // 		0x48, 0x89, 0x81, 0xD8, 0x51, 0x00, 0x00, // mov [rcx+000051D8],rax
    // 		0x48, 0x89, 0x1A,                         // mov [rdx],rbx
    // 		0x48, 0x8B, 0x81, 0xD0, 0x51, 0x00, 0x00, // mov rax,[rcx+000051D0]
    // 		0x48, 0x89, 0x42, 0x08,                   // mov [rdx+08],rax
    // 		0x48, 0x89, 0x91, 0xD0, 0x51, 0x00, 0x00, // mov [rcx+000051D0],rdx
    // 		0xB0, 0x01,                               // mov al,01
    // 		0x5B,                                     // pop rbx
    // 		0xC3,                                     // ret
    // 		0x30, 0xC0,                               // xor al,al
    // 		0x5B,                                     // pop rbx
    // 		0xC3,                                     // ret
    // 	};

    // 	if (!run)
    // 	{
    // 		func = old_CreateFunction(0, 0, false, false, sizeof(sect0), 0, 0, 0, 0, true);
    // 		CopyMemory(func.sect0, sect0, sizeof(sect0));
    // 		UpdateLockOn = reinterpret_cast<UpdateLockOn_t>(func.addr);
    // 	}
    // }

    // // Old Update Lock-On 2
    // {
    // 	auto addr     = (appBaseAddr + 0x1BB6FC);
    // 	auto jumpAddr = (appBaseAddr + 0x1BB706);
    // 	constexpr uint32 size = 10;
    // 	/*
    // 	dmc3.exe+1BB6FC - 48 8B 47 18    - mov rax,[rdi+18]
    // 	dmc3.exe+1BB700 - FF 80 08620000 - inc [rax+00006208]
    // 	dmc3.exe+1BB706 - 48 8B 47 20    - mov rax,[rdi+20]
    // 	*/

    // 	static Function func = {};

    // 	constexpr byte8 sect1[] =
    // 	{
    // 		mov_rcx_rbx,
    // 	};

    // 	if (!run)
    // 	{
    // 		backupHelper.Save(addr, size);
    // 		func = old_CreateFunction(UpdateLockOns, jumpAddr, true, true, 0, sizeof(sect1), size);
    // 		CopyMemory(func.sect1, sect1, sizeof(sect1));
    // 		CopyMemory(func.sect2, addr, size, MemoryFlags_VirtualProtectSource);
    // 	}

    // 	if (enable)
    // 	{
    // 		WriteJump(addr, func.addr, (size - 5));
    // 	}
    // 	else
    // 	{
    // 		backupHelper.Restore(addr);
    // 	}
    // }

#endif

    // Dot Shadow Check
    {
        auto addr             = (appBaseAddr + 0x93D60);
        auto jumpAddr         = (appBaseAddr + 0x93D66);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+93D60 - 40 53       - push rbx
        dmc3.exe+93D62 - 48 83 EC 20 - sub rsp,20
        dmc3.exe+93D66 - 48 8B D9    - mov rbx,rcx
        */

        static Function func = {};

        constexpr byte8 sect2[] = {
            0x84, 0xC0, // test al,al
            0x74, 0x01, // je short
            0xC3,       // ret
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(DotShadowCheck, jumpAddr, true, false, 0, 0, (sizeof(sect2) + size));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            CopyMemory((func.sect2 + sizeof(sect2)), addr, size, MemoryFlags_VirtualProtectSource);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Reset Visibility Air Trick Dante
    {
        auto addr             = (appBaseAddr + 0x1F1F2C);
        auto jumpAddr         = (appBaseAddr + 0x1F1F32);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+1F1F2C - 89 8F 20010000 - mov [rdi+00000120],ecx
        dmc3.exe+1F1F32 - 48 8B CF       - mov rcx,rdi
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(ResetVisibility, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Reset Visibility Air Trick Vergil, Trick Up & Trick Down
    {
        auto addr             = (appBaseAddr + 0x1F071E);
        auto jumpAddr         = (appBaseAddr + 0x1F0724);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+1F071E - 89 BB 20010000    - mov [rbx+00000120],edi
        dmc3.exe+1F0724 - 66 39 BB 1A3E0000 - cmp [rbx+00003E1A],di
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(ResetVisibility, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Play Quicksilver Motion
    {
        auto addr             = (appBaseAddr + 0x1F63B2);
        auto jumpAddr         = (appBaseAddr + 0x1F63B7);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1F63B2 - E8 D997FFFF - call dmc3.exe+1EFB90
        dmc3.exe+1F63B7 - BA 01000000 - mov edx,00000001
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(PlayQuicksilverMotion, jumpAddr);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Play Quicksilver Motion 2
    {
        auto addr             = (appBaseAddr + 0x1F63D6);
        auto jumpAddr         = (appBaseAddr + 0x1F63DB);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1F63D6 - E8 B597FFFF    - call dmc3.exe+1EFB90
        dmc3.exe+1F63DB - FE 83 103E0000 - inc byte ptr [rbx+00003E10]
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(PlayQuicksilverMotion, jumpAddr);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Disable Set Style Data
    {
        auto addr             = (appBaseAddr + 0x2BAA90);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+2BAA90 - 48 89 91 103D0000 - mov [rcx+00003D10],rdx
        dmc3.exe+2BAA97 - C3                - ret
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma region Mostly Air Stinger Stuff

    // Set Action Melee Attack
    {
        auto addr             = (appBaseAddr + 0x1E6D8A);
        auto jumpAddr         = (appBaseAddr + 0x1E6D90);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+1E6D8A - 88 83 A43F0000    - mov [rbx+00003FA4],al
        dmc3.exe+1E6D90 - 48 63 83 90640000 - movsxd  rax,dword ptr [rbx+00006490]
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetAction, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Set Action Style Attack
    {
        auto addr             = (appBaseAddr + 0x1E65CF);
        auto jumpAddr         = (appBaseAddr + 0x1E65D5);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+1E65CF - 88 83 A43F0000 - mov [rbx+00003FA4],al
        dmc3.exe+1E65D5 - 41 8D 51 12    - lea edx,[r9+12]
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetAction, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Set Action Lock-On
    {
        auto addr             = (appBaseAddr + 0x1E699C);
        auto jumpAddr         = (appBaseAddr + 0x1E69A2);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+1E699C - 88 83 A43F0000 - mov [rbx+00003FA4],al
        dmc3.exe+1E69A2 - 0FB6 4F 13     - movzx ecx,byte ptr [rdi+13]
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetAction, jumpAddr, true, true, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Get Rebellion Stinger Duration
    {
        auto addr             = (appBaseAddr + 0x20932C);
        auto jumpAddr         = (appBaseAddr + 0x209331);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+20932C - F3 0F10 48 28       - movss xmm1,[rax+28]
        dmc3.exe+209331 - F3 0F11 8F 343E0000 - movss [rdi+00003E34],xmm1
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };
        constexpr byte8 sect2[] = {
            0xF3, 0x0F, 0x10, 0x08, // movss xmm1,[rax]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(GetRebellionStingerDuration, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Get Rebellion Stinger Range
    {
        auto addr             = (appBaseAddr + 0x209340);
        auto jumpAddr         = (appBaseAddr + 0x209345);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+209340 - F3 0F10 40 2C - movss xmm0,[rax+2C]
        dmc3.exe+209345 - F3 0F5E C1    - divss xmm0,xmm1
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };
        constexpr byte8 sect2[] = {
            0xF3, 0x0F, 0x10, 0x00, // movss xmm0,[rax]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(GetRebellionStingerRange, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Air Stinger Dante
    {
        auto addr             = (appBaseAddr + 0x209199);
        auto jumpAddr         = (appBaseAddr + 0x2091A0);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+209199 - C6 87 2A3E0000 00 - mov byte ptr [rdi+00003E2A],00
        dmc3.exe+2091A0 - 48 8B CF          - mov rcx,rdi
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0xF6, 0x87, 0x64, 0x3E, 0x00, 0x00, 0x02,                   // test byte ptr [rdi+00003E64],02
            0x74, 0x0A,                                                 // je short
            0xC7, 0x87, 0x60, 0x3E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov [rdi+00003E60]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, (size + sizeof(sect0)));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory((func.sect0 + size), sect0, sizeof(sect0));
            *reinterpret_cast<byte32*>(func.sect0 + size + 0xF) = 0xC08;
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Air Stinger Dante 2
    {
        auto addr             = (appBaseAddr + 0x209459);
        auto jumpAddr         = (appBaseAddr + 0x209462);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+209459 - 80 BF 2A3E0000 01 - cmp byte ptr [rdi+00003E2A],01
        dmc3.exe+209460 - 75 45             - jne dmc3.exe+2094A7
        dmc3.exe+209462 - 0FB7 97 C0000000  - movzx edx,word ptr [rdi+000000C0]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0xF6, 0x87, 0x64, 0x3E, 0x00, 0x00, 0x02, // test byte ptr [rdi+00003E64],02
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00,       // jne dmc3.exe+2094A7
            0x80, 0xBF, 0x2A, 0x3E, 0x00, 0x00, 0x01, // cmp byte ptr [rdi+00003E2A],01
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00,       // jne dmc3.exe+2094A7
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            WriteAddress((func.sect0 + 7), (appBaseAddr + 0x2094A7), 6);
            WriteAddress((func.sect0 + 0x14), (appBaseAddr + 0x2094A7), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Get Yamato Judgement Cut Count
    {
        auto addr             = (appBaseAddr + 0x21C94E);
        auto jumpAddr         = (appBaseAddr + 0x21C95D);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+21C94E - 48 8B 83 F83D0000   - mov rax,[rbx+00003DF8]
        dmc3.exe+21C955 - F3 0F2C 88 88010000 - cvttss2si ecx,[rax+00000188]
        dmc3.exe+21C95D - 66 39 8B 1A3E0000   - cmp [rbx+00003E1A],cx
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr byte8 sect2[] = {
            mov_ecx_eax,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(GetYamatoJudgementCutCount, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Get Yamato & Force Edge Stinger Duration
    {
        auto addr             = (appBaseAddr + 0x21F69E);
        auto jumpAddr         = (appBaseAddr + 0x21F6A6);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+21F69E - F3 0F10 88 9C000000 - movss xmm1,[rax+0000009C]
        dmc3.exe+21F6A6 - F3 0F11 8F 343E0000 - movss [rdi+00003E34],xmm1
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };
        constexpr byte8 sect2[] = {
            0xF3, 0x0F, 0x10, 0x08, // movss xmm1,[rax]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(GetYamatoForceEdgeStingerDuration, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Get Yamato & Force Edge Stinger Range
    {
        auto addr             = (appBaseAddr + 0x21F6B5);
        auto jumpAddr         = (appBaseAddr + 0x21F6BD);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+21F6B5 - F3 0F10 80 A0000000 - movss xmm0,[rax+000000A0]
        dmc3.exe+21F6BD - F3 0F5E C1          - divss xmm0,xmm1
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };
        constexpr byte8 sect2[] = {
            0xF3, 0x0F, 0x10, 0x00, // movss xmm0,[rax]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(GetYamatoForceEdgeStingerRange, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Air Stinger Vergil
    {
        auto addr             = (appBaseAddr + 0x21F555);
        auto jumpAddr         = (appBaseAddr + 0x21F55C);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+21F555 - C6 87 2A3E0000 00 - mov byte ptr [rdi+00003E2A],00
        dmc3.exe+21F55C - 48 8B CF          - mov rcx,rdi
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0xF6, 0x87, 0x64, 0x3E, 0x00, 0x00, 0x02,                   // test byte ptr [rdi+00003E64],02
            0x74, 0x0A,                                                 // je short
            0xC7, 0x87, 0x60, 0x3E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov [rdi+00003E60],00000000
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, (size + sizeof(sect0)));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory((func.sect0 + size), sect0, sizeof(sect0));
            *reinterpret_cast<byte32*>(func.sect0 + size + 0xF) = 0xC08;
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Air Stinger Vergil 2
    {
        auto addr              = (appBaseAddr + 0x21F7CA);
        auto jumpAddr          = (appBaseAddr + 0x21F7DD);
        constexpr uint32 size  = 7;
        auto addr2             = (appBaseAddr + 0x21F7D1);
        constexpr uint32 size2 = 10;
        /*
        dmc3.exe+21F7CA - 80 BF 2A3E0000 01 - cmp byte ptr [rdi+00003E2A],01
        dmc3.exe+21F7D1 - 0F28 7C 24 40     - movaps xmm7,[rsp+40]
        dmc3.exe+21F7D6 - 0F28 74 24 50     - movaps xmm6,[rsp+50]
        dmc3.exe+21F7DB - 75 4A             - jne dmc3.exe+21F827
        dmc3.exe+21F7DD - 0FB7 97 C0000000  - movzx edx,word ptr [rdi+000000C0]
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0xF6, 0x87, 0x64, 0x3E, 0x00, 0x00, 0x02, // test byte ptr [rdi+00003E64],02
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00,       // jne dmc3.exe+21F827
            0x80, 0xBF, 0x2A, 0x3E, 0x00, 0x00, 0x01, // cmp byte ptr [rdi+00003E2A],01
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00,       // jne dmc3.exe+21F827
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, (size2 + sizeof(sect0)));
            CopyMemory(func.sect0, addr2, size2, MemoryFlags_VirtualProtectSource);
            CopyMemory((func.sect0 + size2), sect0, sizeof(sect0));
            WriteAddress((func.sect0 + size2 + 7), (appBaseAddr + 0x21F827), 6);
            WriteAddress((func.sect0 + size2 + 0x14), (appBaseAddr + 0x21F827), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // EndActionLedge
    {
        auto addr             = (appBaseAddr + 0x1E7BF2);
        auto jumpAddr         = (appBaseAddr + 0x1E7BF7);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1E7BF2 - E8 A981FFFF - call dmc3.exe+1DFDA0
        dmc3.exe+1E7BF7 - B0 01       - mov al,01
        */

        static Function func = {};

        constexpr byte8 sect2[] = {
            0x84, 0xC0,                   // test al,al
            0x75, 0x05,                   // jne short
            0xE8, 0x00, 0x00, 0x00, 0x00, // call dmc3.exe+1DFDA0
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(EndActionLedge, jumpAddr, true, false, 0, 0, sizeof(sect2));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteCall((func.sect2 + 4), (appBaseAddr + 0x1DFDA0));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Decrease Altitude
    {
        auto addr             = (appBaseAddr + 0x1F9189);
        auto jumpAddr         = (appBaseAddr + 0x1F9191);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+1F9189 - F3 0F5C 05 AFCD2C00 - subss xmm0,[dmc3.exe+4C5F40]
        dmc3.exe+1F9191 - F3 0F11 87 84000000 - movss [rdi+00000084],xmm0
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };
        constexpr byte8 sect2[] = {
            0x84, 0xC0, // test al,al
            0x75, 0x08, // jne short
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(DecreaseAltitude, jumpAddr, true, false, 0, sizeof(sect1), (sizeof(sect2) + size));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            CopyMemory((func.sect2 + sizeof(sect2)), addr, size, MemoryFlags_VirtualProtectSource);
            WriteAddress((func.sect2 + sizeof(sect2)), (appBaseAddr + 0x4C5F40), size);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma endregion

    // Disable Default Free Clone Data
    {
        auto addr             = (appBaseAddr + 0x212013);
        constexpr uint32 size = 24;
        /*
        dmc3.exe+212013 - 48 8D 8B 10640000 - lea rcx,[rbx+00006410]
        dmc3.exe+21201A - E8 A1BF0D00       - call dmc3.exe+2EDFC0
        dmc3.exe+21201F - 48 8D 8B 58640000 - lea rcx,[rbx+00006458]
        dmc3.exe+212026 - E8 E5561200       - call dmc3.exe+337710
        dmc3.exe+21202B - 48 8B 8B 78640000 - mov rcx,[rbx+00006478]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    ToggleMainActorFixes(enable);
    ToggleStyleFixes(enable);
    Actor::ToggleFreeGunCharge(enable);
    ToggleIsWeaponReady(enable);
    ToggleMobility(enable);
    ToggleColor(enable);
    ToggleSpeed(enable);
    ToggleFixWeaponShadows(enable);
    Actor::ToggleFixDevilAura(enable);
    // ToggleSound           (enable);

    // Save Fix
    {
        auto addr             = (appBaseAddr + 0x32B0DF);
        auto jumpAddr         = (appBaseAddr + 0x32B0E6);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+32B0DF - 48 8D 93 6C010000 - lea rdx,[rbx+0000016C]
        dmc3.exe+32B0E6 - 48 8B 01          - mov rax,[rcx]
        */

        static Function func = {};

        constexpr byte8 sect2[] = {
            mov_rcx_rax,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SaveFix, jumpAddr, true, false, size, 0, sizeof(sect2));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect2, sect2, sizeof(sect2));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Visibility Check
    {
        auto addr             = (appBaseAddr + 0x326890);
        auto jumpAddr         = (appBaseAddr + 0x326896);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+326890 - 80 7B 5D 01 - cmp byte ptr [rbx+5D],01
        dmc3.exe+326894 - 75 09       - jne dmc3.exe+32689F
        dmc3.exe+326896 - 48 8B 03    - mov rax,[rbx]
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr byte8 sect2[] = {
            0x3C, 0x01,                         // cmp al,01
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00, // je dmc3.exe+326896
            0x3C, 0x02,                         // cmp al,02
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00, // je dmc3.exe+32689F
            0x80, 0x7B, 0x5D, 0x01,             // cmp byte ptr [rbx+5D],01
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00, // jne dmc3.exe+32689F
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(VisibilityCheck, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x326896), 6);
            WriteAddress((func.sect2 + 0xA), (appBaseAddr + 0x32689F), 6);
            WriteAddress((func.sect2 + 0x14), (appBaseAddr + 0x32689F), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // SetVisible
    {
        auto addr             = (appBaseAddr + 0x1F8AEE);
        auto jumpAddr         = (appBaseAddr + 0x1F8AF8);
        constexpr uint32 size = 10;
        /*
        dmc3.exe+1F8AEE - C7 87 20010000 01000000 - mov [rdi+00000120],00000001
        dmc3.exe+1F8AF8 - 80 BF 9B3E0000 01       - cmp byte ptr [rdi+00003E9B],01
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            push_rax,
        };
        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };
        constexpr byte8 sect2[] = {
            0x84,
            0xC0, // test al,al
            0x75,
            0x0A, // jne short
            0xC7,
            0x87,
            0x20,
            0x01,
            0x00,
            0x00,
            0x01,
            0x00,
            0x00,
            0x00, // mov [rdi+00000120],00000001
            pop_rax,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetVisible, jumpAddr, true, false, sizeof(sect0), sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // VerticalPullCheck
    {
        auto addr             = (appBaseAddr + 0x1FB3BA);
        auto jumpAddr         = (appBaseAddr + 0x1FB3C2);
        constexpr uint32 size = 8;
        /*
        dmc3.exe+1FB3BA - F3 0F58 97 94000000 - addss xmm2,dword ptr [rdi+00000094]
        dmc3.exe+1FB3C2 - 0F2F C2             - comiss xmm0,xmm2
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdi,
        };
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                                     // test al,al
            0x75, 0x08,                                     // jne short
            0xF3, 0x0F, 0x58, 0x97, 0x94, 0x00, 0x00, 0x00, // addss xmm2,dword ptr [rdi+00000094]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(VerticalPullCheck, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // SetCollisionData
    {
        auto addr             = (appBaseAddr + 0x5C310);
        auto jumpAddr         = (appBaseAddr + 0x5C317);
        constexpr uint32 size = 7;
        /*
        dmc3.exe+5C310 - 0F29 81 80020000 - movaps [rcx+00000280],xmm0
        dmc3.exe+5C317 - C3               - ret
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetCollisionData, jumpAddr, true, true, size);
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // CollisionCheck
    {
        auto addr             = (appBaseAddr + 0x5C320);
        auto jumpAddr         = (appBaseAddr + 0x5C325);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+5C320 - 48 89 5C 24 08 - mov [rsp+08],rbx
        dmc3.exe+5C325 - 48 89 74 24 10 - mov [rsp+10],rsi
        */

        static Function func = {};

        constexpr byte8 sect2[] = {
            0x84, 0xC0, // test al,al
            0x74, 0x01, // je short
            0xC3,       // ret
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(CollisionCheck, jumpAddr, true, false, 0, 0, (sizeof(sect2) + size));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            CopyMemory((func.sect2 + sizeof(sect2)), addr, size, MemoryFlags_VirtualProtectSource);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma region Enemy

    // SetNewEventEnemy
    {
        auto addr             = (appBaseAddr + 0x65880);
        auto jumpAddr         = (appBaseAddr + 0x65890);
        constexpr uint32 size = 16;
        /*
        dmc3.exe+65880 - 89 91 F4000000          - mov [rcx+000000F4],edx
        dmc3.exe+65886 - C7 81 F8000000 00000000 - mov [rcx+000000F8],00000000
        dmc3.exe+65890 - C3                      - ret
        */

        static Function func = {};

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetNewEventEnemy, jumpAddr, true, true, size);
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // SetNewEventBossLady
    {
        auto addr             = (appBaseAddr + 0x16E9F4);
        auto jumpAddr         = (appBaseAddr + 0x16EA01);
        constexpr uint32 size = 13;
        /*
        dmc3.exe+16E9F4 - 89 91 08580000    - mov [rcx+00005808],edx
        dmc3.exe+16E9FA - C6 81 14580000 00 - mov byte ptr [rcx+00005814],00
        dmc3.exe+16EA01 - C3                - ret
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            0x48, 0x81, 0xE9, 0x80, 0x01, 0x00, 0x00, // sub rcx,00000180
        };
        /*
        dmc3.exe+171A45 - 48 8D 8B 80010000 - lea rcx,[rbx+00000180]
        dmc3.exe+171A51 - FF 90 58010000    - call qword ptr [rax+00000158]
        */

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetNewEventBossLady, jumpAddr, true, true, 0, sizeof(sect1));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // SetNewEventBossVergil
    {
        auto addr             = (appBaseAddr + 0x17F4DC);
        auto jumpAddr         = (appBaseAddr + 0x17F4E9);
        constexpr uint32 size = 13;
        /*
        dmc3.exe+17F4DC - 89 B3 F4EB0000    - mov [rbx+0000EBF4],esi
        dmc3.exe+17F4E2 - C6 83 04EC0000 00 - mov byte ptr [rbx+0000EC04],00
        dmc3.exe+17F4E9 - 40 80 FD 01       - cmp bpl,01
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
            0x48,
            0x81,
            0xE9,
            0x80,
            0x01,
            0x00,
            0x00, // sub rcx,00000180
            mov_edx_esi,
        };
        /*
        dmc3.exe+17B7FD - 48 8D 8E 80010000 - lea rcx,[rsi+00000180]
        dmc3.exe+17B80C - FF 90 58010000    - call qword ptr [rax+00000158]
        */

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetNewEventBossVergil, jumpAddr, true, true, 0, sizeof(sect1));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Enemy Get Main Actor Position
    {
        auto addr             = (appBaseAddr + 0x616EB);
        auto jumpAddr         = (appBaseAddr + 0x616F2);
        constexpr uint32 size = 7;
        /*\
        dmc3.exe+616EB - 0F28 82 80000000 - movaps xmm0,[rdx+00000080]
        dmc3.exe+616F2 - 0F29 41 40       - movaps [rcx+40],xmm0
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            0x48, 0x81, 0xE9, 0x80, 0x01, 0x00, 0x00, // sub rcx,00000180
        };
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                               // test al,al
            0x74, 0x09,                               // je short
            0x0F, 0x28, 0x82, 0x00, 0x63, 0x00, 0x00, // movaps xmm0,[rdx+00006300]
            0xEB, 0x07,                               // jmp short
            0x0F, 0x28, 0x82, 0x80, 0x00, 0x00, 0x00, // movaps xmm0,[rdx+00000080]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(BelongsToPlayer, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
        }

//         if (enable) {
//             WriteJump(addr, func.addr, (size - 5));
//         } else {
//             backupHelper.Restore(addr);
//         }
    }

    // Enemy Update AI Timer
    {
        auto addr             = (appBaseAddr + 0x60DB7);
        auto jumpAddr         = (appBaseAddr + 0x60DBC);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+60DB7 - F3 0F58 43 58 - addss xmm0,dword ptr [rbx+58]
        dmc3.exe+60DBC - F3 0F11 43 58 - movss [rbx+58],xmm0
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            0x48, 0x8D, 0x8B, 0x80, 0xFE, 0xFF, 0xFF, // lea rcx,[rbx-00000180]
        };

        constexpr byte8 sect2[] = {
            0x84, 0xC0,                   // test al,al
            0x74, 0x05,                   // je short
            0x0F, 0x57, 0xC0,             // xorps xmm0,xmm0
            0xEB, 0x05,                   // jmp short
            0xF3, 0x0F, 0x58, 0x43, 0x58, // addss xmm0,dword ptr [rbx+58]
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(BelongsToPlayer, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma endregion

#pragma region PVP Fixes

#if g_enableLockOnFixes

    // SetLockOnTargetPosition
    {
        auto addr             = (appBaseAddr + 0x1BAEBE);
        auto jumpAddr         = (appBaseAddr + 0x1BAEC3);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1BAEBE - 8B 42 30 - mov eax,[rdx+30]
        dmc3.exe+1BAEC1 - 89 06    - mov [rsi],eax
        dmc3.exe+1BAEC3 - 8B 42 34 - mov eax,[rdx+34]
        dmc3.exe+1BAED6 - 48 8B C1 - mov rax,rcx
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rsi,
        };
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                         // test al,al
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00, // jne dmc3.exe+1BAED6
            0x8B, 0x42, 0x30,                   // mov eax,[rdx+30]
            0x89, 0x06,                         // mov [rsi],eax
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetLockOnTargetPosition, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1BAED6), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // SetLockOnTargetPositionGUI
    {
        auto addr             = (appBaseAddr + 0x1BB676);
        auto jumpAddr         = (appBaseAddr + 0x1BB67B);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1BB676 - 8B 41 30          - mov eax,[rcx+30]
        dmc3.exe+1BB679 - 89 02             - mov [rdx],eax
        dmc3.exe+1BB67B - 8B 41 34          - mov eax,[rcx+34]
        dmc3.exe+1BB68E - 48 8B 05 9357AD00 - mov rax,[dmc3.exe+C90E28]
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rdx,
        };
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                         // test al,al
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00, // jne dmc3.exe+1BB68E
            0x8B, 0x41, 0x30,                   // mov eax,[rcx+30]
            0x89, 0x02,                         // mov [rdx],eax
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(SetLockOnTargetPositionGUI, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x1BB68E), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

#endif

    // GetHitPoints
    {
        auto addr             = (appBaseAddr + 0x1C20F0);
        auto jumpAddr         = (appBaseAddr + 0x1C20F6);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+1C20F0 - 8B 81 FC2D0000 - mov eax,[rcx+00002DFC]
        dmc3.exe+1C20F6 - 89 02          - mov [rdx],eax
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_ecx_eax,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(GetHitPoints, jumpAddr, true, false, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // GetMaxHitPoints
    {
        auto addr             = (appBaseAddr + 0x1C2100);
        auto jumpAddr         = (appBaseAddr + 0x1C2106);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+1C2100 - 8B 81 CC2D0000 - mov eax,[rcx+00002DCC]
        dmc3.exe+1C2106 - 89 02          - mov [rdx],eax
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_ecx_eax,
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(GetMaxHitPoints, jumpAddr, true, false, size, sizeof(sect1));
            CopyMemory(func.sect0, addr, size, MemoryFlags_VirtualProtectSource);
            CopyMemory(func.sect1, sect1, sizeof(sect1));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

#pragma endregion

    // PlayMotionRebellionDrive
    {
        auto addr             = (appBaseAddr + 0x21189A);
        auto jumpAddr         = (appBaseAddr + 0x21189F);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+21189A - E8 F1E2FDFF       - call dmc3.exe+1EFB90
        dmc3.exe+21189F - 48 8B 86 F83D0000 - mov rax,[rsi+00003DF8]
        */

        static Function func = {};

        constexpr byte8 sect2[] = {
            0x44, 0x8B, 0xC0,             // mov r8d,eax
            0xE8, 0x00, 0x00, 0x00, 0x00, // call dmc3.exe+1EFB90
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(PlayMotionRebellionDrive, jumpAddr, true, false, 0, 0, sizeof(sect2));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteAddress((func.sect2 + 3), (appBaseAddr + 0x1EFB90), 5);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Disable Default Set Player Actor Speed
    {
        auto dest = (appBaseAddr + 0x1F8CC0);
        /*
        dmc3.exe+1F8CC0 - C6 05 65A1AF00 01 - mov byte ptr [dmc3.exe+CF2E2C],01
        dmc3.exe+1F8CC7 - 48 8B CF          - mov rcx,rdi
        */

        {
            auto addr             = (appBaseAddr + 0x1F8C2E);
            constexpr uint32 size = 5;
            /*
            dmc3.exe+1F8C2E - E9 85000000       - jmp dmc3.exe+1F8CB8
            dmc3.exe+1F8C33 - 80 BF 9F3E0000 01 - cmp byte ptr [rdi+00003E9F],01
            */

            if (!run) {
                backupHelper.Save(addr, size);
            }

            if (enable) {
                WriteAddress(addr, dest, size);
            } else {
                backupHelper.Restore(addr);
            }
        }

        {
            auto addr             = (appBaseAddr + 0x1F8C52);
            constexpr uint32 size = 2;
            /*
            dmc3.exe+1F8C52 - EB 64             - jmp dmc3.exe+1F8CB8
            dmc3.exe+1F8C54 - 48 63 87 88640000 - movsxd  rax,dword ptr [rdi+00006488]
            */

            if (!run) {
                backupHelper.Save(addr, size);
            }

            if (enable) {
                WriteAddress(addr, dest, size);
            } else {
                backupHelper.Restore(addr);
            }
        }

        {
            auto addr             = (appBaseAddr + 0x1F8C65);
            constexpr uint32 size = 2;
            /*
            dmc3.exe+1F8C65 - EB 51             - jmp dmc3.exe+1F8CB8
            dmc3.exe+1F8C67 - 83 BF 943E0000 03 - cmp dword ptr [rdi+00003E94],03
            */

            if (!run) {
                backupHelper.Save(addr, size);
            }

            if (enable) {
                WriteAddress(addr, dest, size);
            } else {
                backupHelper.Restore(addr);
            }
        }

        {
            auto addr             = (appBaseAddr + 0x1F8CAE);
            constexpr uint32 size = 2;
            /*
            dmc3.exe+1F8CAE - EB 08               - jmp dmc3.exe+1F8CB8
            dmc3.exe+1F8CB0 - F3 0F10 05 40602D00 - movss xmm0,[dmc3.exe+4CECF8]
            */

            if (!run) {
                backupHelper.Save(addr, size);
            }

            if (enable) {
                WriteAddress(addr, dest, size);
            } else {
                backupHelper.Restore(addr);
            }
        }

        // @Todo: Move up.
        {
            auto addr             = (appBaseAddr + 0x1F8C90);
            constexpr uint32 size = 7;
            /*
            dmc3.exe+1F8C90 - 83 BF 1C010000 01 - cmp dword ptr [rdi+0000011C],01
            dmc3.exe+1F8C97 - 74 2E             - je dmc3.exe+1F8CC7
            */

            if (!run) {
                backupHelper.Save(addr, size);
            }

            if (enable) {
                WriteNop(addr, size);
                WriteShortJump(addr, dest);
            } else {
                backupHelper.Restore(addr);
            }
        }
    }

    run = true;
}

}; // namespace Actor

// $ActorToggleEnd

void ToggleAirHikeCoreAbility(bool enable) {
    LogFunction(enable);

    Write<byte8>((appBaseAddr + 0x1E9B0E), (enable) ? 0xEB : 0x74);
    /*
    dmc3.exe+1E9B0E - 74 32    - je dmc3.exe+1E9B42
    dmc3.exe+1E9B10 - 80 F9 02 - cmp cl,02
    */
}

// @Update
void ToggleRebellionInfiniteSwordPierce(bool enable) {
    LogFunction(enable);

    {
        auto dest = (appBaseAddr + 0x1CC9A4);
        if (enable) {
            SetMemory(dest, 0x90, 5, MemoryFlags_VirtualProtectDestination);
        } else {
            constexpr byte8 buffer[] = {
                0xF3, 0x0F, 0x5C, 0x4B, 0x14, // subss xmm1,[rbx+14]
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        }
        /*
        dmc3.exe+1CC9A4 - F3 0F5C 4B 14 - subss xmm1,[rbx+14]
        dmc3.exe+1CC9A9 - 0F2F C1       - comiss xmm0,xmm1
        */
    }
    {
        auto dest = (appBaseAddr + 0x1CDA1B);
        if (enable) {
            SetMemory(dest, 0x90, 4, MemoryFlags_VirtualProtectDestination);
        } else {
            constexpr byte8 buffer[] = {
                0xF3, 0x0F, 0x5C, 0xC1, // subss xmm0,xmm1
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        }
        /*
        dmc3.exe+1CDA1B - F3 0F5C C1             - subss xmm0,xmm1
        dmc3.exe+1CDA1F - 44 0F29 9C 24 A0000000 - movaps [rsp+000000A0],xmm11
        */
    }
    {
        auto dest = (appBaseAddr + 0x1CDD64);
        if (enable) {
            SetMemory(dest, 0x90, 5, MemoryFlags_VirtualProtectDestination);
        } else {
            constexpr byte8 buffer[] = {
                0xF3, 0x0F, 0x5C, 0x4B, 0x14, // subss xmm1,[rbx+14]
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        }
        /*
        dmc3.exe+1CDD64 - F3 0F5C 4B 14 - subss xmm1,[rbx+14]
        dmc3.exe+1CDD69 - 0F2F C1       - comiss xmm0,xmm1
        */
    }
    {
        auto dest = (appBaseAddr + 0x1CDDCE);
        if (enable) {
            SetMemory(dest, 0x90, 4, MemoryFlags_VirtualProtectDestination);
        } else {
            constexpr byte8 buffer[] = {
                0xF3, 0x0F, 0x5C, 0xCA, // subss xmm1,xmm2
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        }
        /*
        dmc3.exe+1CDDCE - F3 0F5C CA - subss xmm1,xmm2
        dmc3.exe+1CDDD2 - 0F2F C1    - comiss xmm0,xmm1
        */
    }
    {
        auto dest = (appBaseAddr + 0x21562E);
        if (enable) {
            SetMemory(dest, 0x90, 5, MemoryFlags_VirtualProtectDestination);
        } else {
            constexpr byte8 buffer[] = {
                0xF3, 0x0F, 0x5C, 0x47, 0x14, // subss xmm0,[rdi+14]
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        }
        /*
        dmc3.exe+21562E - F3 0F5C 47 14 - subss xmm0,[rdi+14]
        dmc3.exe+215633 - 0F2F F0       - comiss xmm6,xmm0
        */
    }
}

void ToggleYamatoForceEdgeInfiniteRoundTrip(bool enable) {
    LogFunction(enable);

    {
        auto dest = (appBaseAddr + 0x1D86DD);
        if (enable) {
            SetMemory(dest, 0x90, 5, MemoryFlags_VirtualProtectDestination);
        } else {
            constexpr byte8 buffer[] = {
                0xF3, 0x0F, 0x5C, 0x47, 0x14, // subss xmm0,[rdi+14]
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        }
        /*
        dmc3.exe+1D86DD - F3 0F5C 47 14 - subss xmm0,[rdi+14]
        dmc3.exe+1D86E2 - 0F2F F0       - comiss xmm6,xmm0
        */
    }
    {
        auto dest = (appBaseAddr + 0x222921);
        if (enable) {
            SetMemory(dest, 0x90, 5, MemoryFlags_VirtualProtectDestination);
        } else {
            constexpr byte8 buffer[] = {
                0xF3, 0x0F, 0x5C, 0x47, 0x14, // subss xmm0,[rdi+14]
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        }
        /*
        dmc3.exe+222921 - F3 0F5C 47 14 - subss xmm0,[rdi+14]
        dmc3.exe+222926 - 0F2F F0       - comiss xmm6,xmm0
        */
    }
}

void ToggleEbonyIvoryFoursomeTime(bool enable) {
    LogFunction(enable);

    WriteAddress((appBaseAddr + 0x1E24F6), (enable) ? (appBaseAddr + 0x1E24FC) : (appBaseAddr + 0x1E259C), 6);
    /*
    dmc3.exe+1E24F6 - 0F85 A0000000  - jne dmc3.exe+1E259C
    dmc3.exe+1E24FC - 48 89 7C 24 30 - mov [rsp+30],rdi
    */

    WriteAddress((appBaseAddr + 0x20D188), (enable) ? (appBaseAddr + 0x20D18A) : (appBaseAddr + 0x20D1AB), 2);
    /*
    dmc3.exe+20D188 - 75 21               - jne dmc3.exe+20D1AB
    dmc3.exe+20D18A - F3 0F10 83 2C690000 - movss xmm0,[rbx+0000692C]
    */
}

void ToggleEbonyIvoryInfiniteRainStorm(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Rain Storm Check
    {
        auto addr             = (appBaseAddr + 0x20CC0F);
        auto jumpAddr         = (appBaseAddr + 0x20CC14);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+20CC0F - 0FA3 C1             - bt ecx,eax
        dmc3.exe+20CC12 - 72 0C               - jb dmc3.exe+20CC20
        dmc3.exe+20CC14 - BF 01000000         - mov edi,00000001
        dmc3.exe+20CC19 - 66 89 BB 1C3E0000   - mov [rbx+00003E1C],di
        dmc3.exe+20CC20 - F3 0F10 83 383E0000 - movss xmm0,[rbx+00003E38]
        */

        static Function func = {};

        constexpr byte8 sect1[] = {
            mov_rcx_rbx,
        };
        constexpr byte8 sect2[] = {
            0x84, 0xC0,                         // test al,al
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00, // jne dmc3.exe+20CC20
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(EbonyIvoryRainStormCheck, jumpAddr, true, false, 0, sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x20CC20), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

void ToggleArtemisSwapNormalShotAndMultiLock(bool enable) {
    LogFunction(enable);

    {
        auto dest = (appBaseAddr + 0x215C78);
        if (enable) {
            constexpr byte8 buffer[] = {
                0xC6, 0x87, 0x80, 0xB8, 0x00, 0x00, 0x01, // mov byte ptr [rdi+0000B880],01
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        } else {
            constexpr byte8 buffer[] = {
                0x44, 0x88, 0xB7, 0x80, 0xB8, 0x00, 0x00, // mov [rdi+0000B880],r14l
            };
            CopyMemory(dest, buffer, sizeof(buffer), MemoryFlags_VirtualProtectDestination);
        }
        /*
        dmc3.exe+215C78 - 44 88 B7 80B80000 - mov [rdi+0000B880],r14l
        dmc3.exe+215C7F - 83 F8 02          - cmp eax,02
        */
    }

    Write<uint8>((appBaseAddr + 0x215CD4 + 6), (enable) ? 0 : 1);
    /*
    dmc3.exe+215CD4 - C6 87 80B80000 01 - mov byte ptr [rdi+0000B880],01
    dmc3.exe+215CDB - 44 0F28 C7        - movaps xmm8,xmm7
    */
}

// void ToggleArtemisInstantFullCharge(bool enable) {
//     LogFunction(enable);
// 
//     WriteAddress((appBaseAddr + 0x215E42), (enable) ? (appBaseAddr + 0x215E48) : (appBaseAddr + 0x215F78), 6);
//     /*
//     dmc3.exe+215E42 - 0F82 30010000 - jb dmc3.exe+215F78
//     dmc3.exe+215E48 - 0F2F C1       - comiss xmm0,xmm1
//     */
// }

void UpdateCrazyComboLevelMultiplier() {
	LogFunction();
	static uint8 previousMashRequirement = 0;

	uint8 currentMashRequirement = activeCrimsonGameplay.Gameplay.General.crazyComboMashRequirement;

	// Override if HoldToCrazyCombo is enabled
	if (activeCrimsonGameplay.Gameplay.General.holdToCrazyCombo) {
		currentMashRequirement = 3;
	}

	// Only update if the value changed
	if (previousMashRequirement == currentMashRequirement) {
		return;
	}

	Write<uint8>((appBaseAddr + 0x5898DE), currentMashRequirement);
	Write<uint8>((appBaseAddr + 0x58999E), currentMashRequirement);
	Write<uint8>((appBaseAddr + 0x589A5E), currentMashRequirement);

	previousMashRequirement = currentMashRequirement;
}

// @Todo: Update name.
void ToggleChronoSwords(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Quicksilver Check
    {
        auto addr             = (appBaseAddr + 0x1DB8F8);
        auto jumpAddr         = (appBaseAddr + 0x1DB8FD);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+1DB8F8 - F3 0F5C 43 14 - subss xmm0,[rbx+14]
        dmc3.exe+1DB8FD - 0F2F F0       - comiss xmm6,xmm0
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax
            0x8A, 0x00,                                                 // mov al,[rax]
            0x84, 0xC0,                                                 // test al,al
            0x0F, 0x85, 0x00, 0x00, 0x00, 0x00,                         // jne dmc3.exe+1DB8FD
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, (sizeof(sect0) + size));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<bool**>(func.sect0 + 2) = &g_quicksilver;
            WriteAddress((func.sect0 + 0xE), (appBaseAddr + 0x1DB8FD), 6);
            CopyMemory((func.sect0 + sizeof(sect0)), addr, size, MemoryFlags_VirtualProtectSource);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

void ToggleDisablePlayerActorIdleTimer(bool enable) {
    LogFunction(enable);

    static bool run = false;

    // Dante
    {
        auto addr                 = (appBaseAddr + 0x1F2A38);
        constexpr new_size_t size = 5;
        /*
        dmc3.exe+1F2A38 - F3 0F5C 4B 14 - subss xmm1,[rbx+14]
        dmc3.exe+1F2A3D - 0F2F C1       - comiss xmm0,xmm1
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Vergil
    {
        auto addr                 = (appBaseAddr + 0x1F29AE);
        constexpr new_size_t size = 5;
        /*
        dmc3.exe+1F29AE - F3 0F5C 4B 14 - subss xmm1,[rbx+14]
        dmc3.exe+1F29B3 - 0F2F C1       - comiss xmm0,xmm1
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            SetMemory(addr, 0x90, size, MemoryFlags_VirtualProtectDestination);
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}

uint8 RebellionShredderCheck(PlayerActorData& actorData) {
    if (actorData.action == ACTION_DANTE::REBELLION_SHREDDER) {
        return (actorData.buttons[0] & GetBinding(BINDING::STYLE_ACTION)) ? 1 : 2;
    }

    return 0;
}

void ToggleRebellionInfiniteShredder(bool enable) {
    LogFunction(enable);

    static bool run = false;

    {
        auto addr                 = (appBaseAddr + 0x211D02);
        auto jumpAddr             = (appBaseAddr + 0x211D07);
        constexpr new_size_t size = 5;
        /*
        dmc3.exe+211D02 - 0FA3 C1                - bt ecx,eax
        dmc3.exe+211D05 - 73 41                  - jae dmc3.exe+211D48
        dmc3.exe+211D07 - 0F2F D1                - comiss xmm2,xmm1
        dmc3.exe+211D0A - 77 3C                  - ja dmc3.exe+211D48
        dmc3.exe+211D0C - F3 41 0F10 80 9CB80000 - movss xmm0,[r8+0000B89C]
        */

        static Function func = {};

        constexpr byte64 flags = (FunctionFlags_SaveRegisters | FunctionFlags_SaveXMMRegisters | FunctionFlags_NoXMMResult);

        constexpr byte8 sect0[] = {
            mov_edx_eax,
        };
        constexpr byte8 sect1[] = {
            mov_rcx_r8, // dmc3.exe+211C80 - 4C 8B C1 - mov r8,rcx
        };
        constexpr byte8 sect2[] = {
            0x3C, 0x01,                         // cmp al,01
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00, // je dmc3.exe+211D0C
            0x3C, 0x02,                         // cmp al,02
            0x0F, 0x84, 0x00, 0x00, 0x00, 0x00, // je dmc3.exe+211D48
            0x8B, 0xC2,                         // mov eax,edx
            0x0F, 0xA3, 0xC1,                   // bt ecx,eax
            0x0F, 0x83, 0x00, 0x00, 0x00, 0x00, // jae dmc3.exe+211D48
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = CreateFunction(RebellionShredderCheck, jumpAddr, flags, sizeof(sect0), sizeof(sect1), sizeof(sect2));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            CopyMemory(func.sect1, sect1, sizeof(sect1));
            CopyMemory(func.sect2, sect2, sizeof(sect2));
            WriteAddress((func.sect2 + 2), (appBaseAddr + 0x211D0C), 6);
            WriteAddress((func.sect2 + 0xA), (appBaseAddr + 0x211D48), 6);
            WriteAddress((func.sect2 + 0x15), (appBaseAddr + 0x211D48), 6);
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;
}


#pragma region Events

namespace Actor {

void EventCreateMainActor(byte8* actorBaseAddr) {

    // Old actors are gone; their clips and archive swaps must not write into the new ones.
    CrimsonAnimation::Reset();
    CrimsonShootingStar::Reset();

    if (!activeConfig.Actor.enable) {
        return;
    }

    LogFunction(actorBaseAddr);

    ClearActorData();


    g_playerActorBaseAddrs[0]    = actorBaseAddr;
    g_playerActorBaseAddrs.count = 2;

    g_defaultNewActorData[0].baseAddr = actorBaseAddr;

    g_defaultNewActorData[0].visibility = Visibility_Hide;

    // @Remove
    File_dynamicFiles.Clear();
}

void EventCreateCloneActor(byte8* actorBaseAddr) {

    if (!activeConfig.Actor.enable) {
        return;
    }

    LogFunction(actorBaseAddr);

    g_playerActorBaseAddrs[1] = actorBaseAddr;

    g_defaultNewActorData[1].baseAddr = actorBaseAddr;
}

void EventDelete() {

    if (updateConfig) {
        updateConfig = false;

        // We only get here if updateConfig was set by SceneGame.
        // So if we're here, the actor module was off.

        activeConfig.Actor.enable = actorLastEnable;

        Log("Config updated.");

        return;
    }

    if (!activeConfig.Actor.enable) {
        return;
    }

    for (int playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
        crimsonPlayer[playerIndex].skyLaunch.executing = false;
    }

    LogFunction();

    // Copy Data - copying of Data has moved to Spawn Actor instead, to preserve data between multiple players.
    [&]() {
        if (!g_newActorData[0][0][0].baseAddr) {
            return;
        }

        auto& actorData = *reinterpret_cast<PlayerActorData*>(g_defaultNewActorData[0].baseAddr);
        auto playerIndex = actorData.newPlayerIndex;
        auto& activeActorData = *reinterpret_cast<PlayerActorData*>(g_newActorData[0][0][0].baseAddr);
        if (!g_defaultNewActorData[0].baseAddr) {
            return;
        }

//         actorData.hitPoints      = activeActorData.hitPoints;
//         actorData.maxHitPoints   = activeActorData.maxHitPoints;
//         //actorData.magicPoints    = activeActorData.magicPoints;
//         //actorData.maxMagicPoints = activeActorData.maxMagicPoints;
// 
           actorData.mode = activeActorData.mode;
// 
//         // actorData.devil = activeActorData.devil;
        actorData.style                   = activeActorData.style;
//         actorData.royalguardReleaseDamage = activeActorData.royalguardReleaseDamage;
// 
        actorData.styleData.rank     = crimsonPlayer[0].styleData.rank;
        actorData.styleData.meter    = crimsonPlayer[0].styleData.meter;
        actorData.styleData.quotient = crimsonPlayer[0].styleData.quotient;
        actorData.styleData.dividend = crimsonPlayer[0].styleData.dividend;
        actorData.styleData.divisor  = crimsonPlayer[0].styleData.divisor;


        DebugLog("EventDelete Copy StyleData");
    }();

    SetMainActor(0);

    // Log("SetMainActor");

    // HoboBreak();

    old_for_all(uint64, index, g_playerActorBaseAddrs.count) {
        auto actorBaseAddr = g_playerActorBaseAddrs[index];
        if (!actorBaseAddr) {
            continue;
        }
        auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
       

        if (actorData.newEntityIndex == ENTITY::MAIN) {
            func_2EDFC0(actorData.inputHistory);
            func_337710(actorData.var_6458);
            /*
            dmc3.exe+212013 - 48 8D 8B 10640000 - lea rcx,[rbx+00006410]
            dmc3.exe+21201A - E8 A1BF0D00       - call dmc3.exe+2EDFC0
            dmc3.exe+21201F - 48 8D 8B 58640000 - lea rcx,[rbx+00006458]
            dmc3.exe+212026 - E8 E5561200       - call dmc3.exe+337710
            dmc3.exe+21202B - 48 8B 8B 78640000 - mov rcx,[rbx+00006478]
            */
        }
    }

    ClearActorData();

    // @Remove
    File_dynamicFiles.Clear();

    g_allActorsSpawned = false;
}

void EventDeath() {
    if (!activeConfig.Actor.enable) {
        return;
    }

    LogFunction();


    DecommissionDoppelgangers();

    // Force-clear any pending character hides on death
    if (g_charSwitchDelayedHide) {
        old_for_all(uint8, playerIndex, activeConfig.Actor.playerCount) {
            auto& pendingHide = crimsonPlayer[playerIndex].charSwitchPendingHide;
            if (pendingHide.pending) {
                auto& oldCharacterData = GetCharacterData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                auto& oldNewActorData  = GetNewActorData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                ToggleActor(oldCharacterData, oldNewActorData, false);
                pendingHide.pending = false;
            }
        }
    }
}

// export void EventContinue()
// {
// 	if (!activeConfig.Actor.enable)
// 	{
// 		return;
// 	}

// 	LogFunction();

// 	SetMainActor(0);
// }

// export void EventTeleport()
// {
// 	if (!activeConfig.Actor.enable)
// 	{
// 		return;
// 	}

// 	LogFunction();

// 	SetMainActor(0);
// }

void InGameCutsceneStart() {

    if (!activeConfig.Actor.enable) {
        return;
    }

    LogFunction();

    if (!g_playerActorBaseAddrs[0]) {
        return;
    }
    auto& mainActorData = *reinterpret_cast<PlayerActorData*>(g_playerActorBaseAddrs[0]);

    using namespace MOTION_GROUP;

    old_for_each(uint64, actorIndex, 2, g_playerActorBaseAddrs.count) {
        if (!g_playerActorBaseAddrs[actorIndex]) {
            continue;
        }
        auto& actorData = *reinterpret_cast<PlayerActorData*>(g_playerActorBaseAddrs[actorIndex]);

        actorData.motionArchives[CUTSCENE] = mainActorData.motionArchives[CUTSCENE];
    }

    DecommissionDoppelgangers();

    // Force-clear any pending character hides when entering a cutscene
    if (g_charSwitchDelayedHide) {
        old_for_all(uint8, playerIndex, activeConfig.Actor.playerCount) {
            auto& pendingHide = crimsonPlayer[playerIndex].charSwitchPendingHide;
            if (pendingHide.pending) {
                auto& oldCharacterData = GetCharacterData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                auto& oldNewActorData  = GetNewActorData(playerIndex, pendingHide.characterIndex, ENTITY::MAIN);
                ToggleActor(oldCharacterData, oldNewActorData, false);
                pendingHide.pending = false;
            }
        }
    }
}

// export void EventInGameCutsceneEnd()
// {
// 	LogFunction();

// }

void EventMain() {
	if (!activeConfig.Actor.enable) {
		return;
	}
   
    LogFunction();

    SpawnActors();
    CrimsonDarkslayer::OnActorsSpawned();

    [&]() {
        if (!activeConfig.enemyAutoSpawn) {
            return;
        }

        old_for_all(uint8, index, activeConfig.enemyCount) {
            auto& configCreateEnemyActorData = activeConfig.configCreateEnemyActorData[index];

            CreateEnemyActor(configCreateEnemyActorData);
        }
    }();

    g_allActorsSpawned = true;
}

void PlayerActorLoop(byte8* actorBaseAddr) {
    if (!activeConfig.Actor.enable) {
        return;
    }


    if (!actorBaseAddr) {
        return;
    }
    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

    if (!actorData.newActorLoopRun) {
        actorData.newActorLoopRun = true;

        LogFunction(actorBaseAddr);
    }

    UpdateModelPartitions(actorData);

    if (actorData.character == CHARACTER::VERGIL) {
        IsMeleeWeaponReadyVergilFix(actorData);
    }
}

void SetNextScreen(EventData& eventData) {
    if (!activeConfig.Actor.enable) {
        return;
    }

    LogFunction();

    using namespace SCREEN;

    if (eventData.nextScreen == MISSION_START) {
        eventData.nextScreen = MISSION_SELECT;

        g_missionSelectForceConfirm = true;

        ToggleSkipCutscenes(true);
    }
}

}; // namespace Actor

#pragma endregion

#pragma region Scenes

namespace Actor {

void SceneMissionStart() {

    // IntroduceSessionData();

    // DebugLog("mission %u", sessionData.mission);

    // HoboBreak();

    LogFunction();

    old_for_all(uint8, playerIndex, PLAYER_COUNT) {
        auto& playerData = GetPlayerData(playerIndex);

        playerData.activeCharacterIndex = playerData.lastCharacterIndex = playerData.characterIndex = 0;

        g_activeLoadoutIndex[playerIndex] = 0;

        ResetLoadoutSlots(playerIndex);

        old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
            old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                auto& characterData = GetCharacterData(playerIndex, characterIndex, entityIndex);

                SetMemory(characterData.styleIndices, 0, sizeof(characterData.styleIndices));

                characterData.styleButtonIndex = 0;

                characterData.lastMeleeWeaponIndex = characterData.meleeWeaponIndex = 0;

                characterData.lastRangedWeaponIndex = characterData.rangedWeaponIndex = 0;
            }
        }
    }

    ToggleSkipCutscenes(activeConfig.skipCutscenes);
    InitBindings();

    // if (!activeConfig.Actor.enable)
    // {
    // 	return;
    // }
}

void SceneGame() {
    // Preserve Indices

    old_for_all(uint8, playerIndex, PLAYER_COUNT) {
        auto& activePlayerData = GetActivePlayerData(playerIndex);
        auto& queuedPlayerData = GetQueuedPlayerData(playerIndex);

        bool profileChanged = queuedConfig.Actor.playerProfileData[playerIndex].profileIndex != activeConfig.Actor.playerProfileData[playerIndex].profileIndex;

        g_playerProfile[playerIndex] = queuedConfig.Actor.playerProfileData[playerIndex].profileIndex;

        if (profileChanged) {
            //New profile takes over next room, start it clean instead of carrying the old indices over.
            queuedPlayerData.characterIndex       = 0;
            queuedPlayerData.lastCharacterIndex   = 0;
            queuedPlayerData.activeCharacterIndex = 0;

            old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
                old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                    auto& queuedCharacterData = GetQueuedCharacterData(playerIndex, characterIndex, entityIndex);

                    SetMemory(queuedCharacterData.styleIndices, 0, sizeof(queuedCharacterData.styleIndices));

                    queuedCharacterData.styleButtonIndex = 0;

                    queuedCharacterData.lastMeleeWeaponIndex = queuedCharacterData.meleeWeaponIndex = 0;

                    queuedCharacterData.lastRangedWeaponIndex = queuedCharacterData.rangedWeaponIndex = 0;
                }
            }

            g_activeLoadoutIndex[playerIndex] = 0;

            ResetLoadoutSlots(playerIndex);

            //Mission result reads this back, keep it on the new profile.
            ExpConfig::missionProfileData[playerIndex].profileIndex = queuedConfig.Actor.playerProfileData[playerIndex].profileIndex;

            continue;
        }

        queuedPlayerData.characterIndex       = activePlayerData.characterIndex;
        queuedPlayerData.lastCharacterIndex   = activePlayerData.lastCharacterIndex;
        queuedPlayerData.activeCharacterIndex = activePlayerData.activeCharacterIndex;

        old_for_all(uint8, characterIndex, CHARACTER_COUNT) {
            old_for_all(uint8, entityIndex, ENTITY_COUNT) {
                auto& activeCharacterData = GetActiveCharacterData(playerIndex, characterIndex, entityIndex);
                auto& queuedCharacterData = GetQueuedCharacterData(playerIndex, characterIndex, entityIndex);

                CopyMemory(queuedCharacterData.styleIndices, activeCharacterData.styleIndices, sizeof(queuedCharacterData.styleIndices));

                queuedCharacterData.styleButtonIndex = activeCharacterData.styleButtonIndex;

                queuedCharacterData.meleeWeaponIndex     = activeCharacterData.meleeWeaponIndex;
                queuedCharacterData.lastMeleeWeaponIndex = activeCharacterData.lastMeleeWeaponIndex;

                queuedCharacterData.rangedWeaponIndex     = activeCharacterData.rangedWeaponIndex;
                queuedCharacterData.lastRangedWeaponIndex = activeCharacterData.lastRangedWeaponIndex;
            }
        }
    }

    // // Update Hit & Magic Points

    // old_for_all(uint8, playerIndex, PLAYER_COUNT)
    // {
    // 	IntroducePlayerCharacterNewActorData(playerIndex, continue);

    // 	IntroduceData(activeNewActorData.baseAddr, activeActorData, PlayerActorData, continue);

    // 	lastHitPoints  [playerIndex] = activeActorData.hitPoints;
    // 	lastMagicPoints[playerIndex] = activeActorData.magicPoints;
    // }

    if (!updateConfig) {
        ExpConfig::SyncLoadoutOnModeSwitch(activeConfig.Actor.enable, queuedConfig.Actor.enable);
    }

    CopyMemory(&activeConfig.Actor, &queuedConfig.Actor, sizeof(activeConfig.Actor));

    //SceneGame runs on every room load, so re-apply the current loadout instead of resetting it.
    old_for_all(uint8, playerIndex, PLAYER_COUNT) {
        uint8 loadoutCount = GetActivePlayerData(playerIndex).getLoadoutCount();

        if (loadoutCount < 2 || g_activeLoadoutIndex[playerIndex] >= loadoutCount) {
            g_activeLoadoutIndex[playerIndex] = 0;

            ResetLoadoutSlots(playerIndex);
        }

        if (g_activeLoadoutIndex[playerIndex] != 0) {
            ApplyLoadoutData(playerIndex, g_activeLoadoutIndex[playerIndex]);
        }
    }

    auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

    auto pool_19315 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
    if (!pool_19315 || !pool_19315[8]) {
        return;
    }
    auto& eventData = *reinterpret_cast<EventData*>(pool_19315[8]);

    auto pool_19326 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
    if (!pool_19326 || !pool_19326[12]) {
        return;
    }
    auto& nextEventData = *reinterpret_cast<NextEventData*>(pool_19326[12]);

    auto pool_19337 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E30);
    if (!pool_19337 || !pool_19337[1]) {
        return;
    }
    auto eventFlags = reinterpret_cast<byte32*>(pool_19337[1]);


    LogFunction();


    // This determines that the Actor System gets temporarily deactivated at certain points 
    // where it would crash the game otherwise (mission 19 Battle of Brothers, as an example). - Mia
    if (((sessionData.mission == 19) && (nextEventData.room == 421) && (eventFlags[20] == 1))) {
        actorLastEnable                = activeConfig.Actor.enable;
        updateConfig              = true;
        activeConfig.Actor.enable = false;
    } 

    Actor::Toggle(activeConfig.Actor.enable);
    CrimsonDetours::ToggleFreeformSoftLockHelper(activeConfig.Actor.enable && activeCrimsonGameplay.Gameplay.General.freeformSoftLock);
}

}; // namespace Actor

#pragma endregion
