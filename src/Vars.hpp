#pragma once

#include <vector>
#include <cstddef>
#include <cstdint>

#include "Core/Core.hpp"
#include "ImGuiExtra.hpp"
#include "Core/Macros.h"
#include "DebugDrawDX11.hpp"
#include <string>
#include "Effekseer.h"
#include "CrimsonEfk.hpp"

struct ScreenShakeState {
	float countdown;         // scene +0x230
	std::uint32_t flags;     // scene +0x234
	std::int16_t targetRange; // scene +0x238
	std::int16_t currentRange; // scene +0x23A
};
static_assert(sizeof(ScreenShakeState) == 0xC);
static_assert(offsetof(ScreenShakeState, countdown) == 0x0);
static_assert(offsetof(ScreenShakeState, flags) == 0x4);
static_assert(offsetof(ScreenShakeState, targetRange) == 0x8);
static_assert(offsetof(ScreenShakeState, currentRange) == 0xA);
struct SceneScreenShakeLayout {
	std::uint8_t pad[0x230];
	ScreenShakeState shake;
};
static_assert(offsetof(SceneScreenShakeLayout, shake) == 0x230);

struct ResourceRequest_t {
	uint32 unk_00;
	uint32 state;                    // 0 free/failed, 3 loaded, anything else loading
	uint16 flags;                    // 0x08
	byte8 unk_0A[6];
	void* userData;                  // 0x10
	const uint16* entry;             // 0x18 GetResourceFileEntry result, first word is the archive/type indicator
	byte8* data;                     // 0x20
	byte8 heapHandle[0x20];          // 0x28 CKernelHeapHandle_t
};
static_assert(offsetof(ResourceRequest_t, state) == 0x4);
static_assert(offsetof(ResourceRequest_t, flags) == 0x8);
static_assert(offsetof(ResourceRequest_t, userData) == 0x10);
static_assert(offsetof(ResourceRequest_t, entry) == 0x18);
static_assert(offsetof(ResourceRequest_t, data) == 0x20);
static_assert(offsetof(ResourceRequest_t, heapHandle) == 0x28);
static_assert(sizeof(ResourceRequest_t) == 0x48);

struct CSceneStartMenuTitleStep {
	std::uint8_t pad00[0x18];
	std::uint32_t step;              // 0 = waiting on the load, 1 = create, 2 = running
	std::uint32_t pad1C;
	byte8* title;                    // CUIDTitle
	ResourceRequest_t* request;      // the id900 request
};
static_assert(offsetof(CSceneStartMenuTitleStep, step) == 0x18);
static_assert(offsetof(CSceneStartMenuTitleStep, title) == 0x20);
static_assert(offsetof(CSceneStartMenuTitleStep, request) == 0x28);

#pragma push_macro("VOID")
#pragma push_macro("IGNORE")
#undef VOID
#undef IGNORE

namespace UNLOCK_DANTE {
enum {
    REBELLION_STINGER_LEVEL_1,
    REBELLION_STINGER_LEVEL_2,
    REBELLION_DRIVE,
    REBELLION_AIR_HIKE,

    CERBERUS_REVOLVER_LEVEL_2,
    CERBERUS_WINDMILL,

    AGNI_RUDRA_JET_STREAM_LEVEL_2,
    AGNI_RUDRA_JET_STREAM_LEVEL_3,
    AGNI_RUDRA_WHIRLWIND,
    AGNI_RUDRA_AIR_HIKE,

    NEVAN_REVERB_SHOCK_LEVEL_1,
    NEVAN_REVERB_SHOCK_LEVEL_2,
    NEVAN_BAT_RIFT_LEVEL_2,
    NEVAN_AIR_RAID,
    NEVAN_VOLUME_UP,

    BEOWULF_STRAIGHT_LEVEL_2,
    BEOWULF_BEAST_UPPERCUT,
    BEOWULF_RISING_DRAGON,
    BEOWULF_AIR_HIKE,

    EBONY_IVORY_LEVEL_2,
    EBONY_IVORY_LEVEL_3,

    SHOTGUN_LEVEL_2,
    SHOTGUN_LEVEL_3,

    ARTEMIS_LEVEL_2,
    ARTEMIS_LEVEL_3,

    SPIRAL_LEVEL_2,
    SPIRAL_LEVEL_3,

    KALINA_ANN_LEVEL_2,
    KALINA_ANN_LEVEL_3,

    COUNT,
    //Modded moves start
    REBELLION_STINGER_AIR,

    CERBERUS_REVOLVER_AIR,

    AGNI_RUDRA_WHIRLWIND_AIR,

    BEOWULF_RISING_DRAGON_AIR,
    
    //BEOWULF_TORNADO_AIR,
    SWORDMASTER_MODDED_MOVES,
    //GROUND_TRICK,
    TRICKSTER_MODDED_MOVES,
    //DT_ROYAL_GUARD,
    ROYALGUARD_MODDED_MOVES,

    SPRINT,
    ECSTASY_AIR_TAUNT,

    //Backslide
    GUNSLINGER_MODDED_MOVES,

    //Requires REBELLION_DRIVE — enables OverDrive (Part 2 & Part 3) for both Regular Drive and QuickDrive
    REBELLION_OVERDRIVE,

    DARKSLAYER_STYLE,
    MOD_COUNT,
};
};

namespace UNLOCK_VERGIL {
enum {
    YAMATO_RAPID_SLASH_LEVEL_1,
    YAMATO_RAPID_SLASH_LEVEL_2,
    YAMATO_JUDGEMENT_CUT_LEVEL_1,
    YAMATO_JUDGEMENT_CUT_LEVEL_2,

    BEOWULF_STARFALL_LEVEL_2,
    BEOWULF_RISING_SUN,
    BEOWULF_LUNAR_PHASE_LEVEL_2,

    YAMATO_FORCE_EDGE_HELM_BREAKER_LEVEL_2,
    YAMATO_FORCE_EDGE_STINGER_LEVEL_1,
    YAMATO_FORCE_EDGE_STINGER_LEVEL_2,
    YAMATO_FORCE_EDGE_ROUND_TRIP,

    SUMMONED_SWORDS_LEVEL_2,
    SUMMONED_SWORDS_LEVEL_3,
    SPIRAL_SWORDS,

    COUNT,
    //Modded moves start
    BEOWULF_RISING_SUN_AIR,
    BEOWULF_LUNAR_PHASE_AIR,

    YAMATO_HIGH_TIME,
    YAMATO_RISING_STAR,

    YAMATO_FORCE_EDGE_STINGER_AIR,

    DARK_SLAYER_MODDED_MOVES,

    MIRAGE_TRIGGER,

    SPRINT,
    SHOOTING_STAR_AIR_TAUNT,
    SUMMON_SWORDS_LEVEL_4,
    STORM_SWORDS_MODDED,
    MOD_COUNT,
};
};

namespace MISSION {
enum {
    BLOODY_PALACE = 21,
};
};

#pragma region Enums

enum {
    CopyStateFlags_EventData      = 1 << 0,
    CopyStateFlags_Mode           = 1 << 1,
    CopyStateFlags_FixPermissions = 1 << 2,
};

enum {
    CreateEnemyActorFlags_Reset = 1 << 0,
};

// @Todo: Use new enum.
enum {
    Visibility_Default,
    Visibility_Show,
    Visibility_Hide,
};

enum {
    LOWER_BODY,
    UPPER_BODY,
};

enum {
    PLAYER_COUNT              = 4,
    PROFILE_COUNT             = 2,
    LOADOUT_COUNT             = 3,
    ENTITY_COUNT              = 2,
    CHARACTER_COUNT           = 3,
    STYLE_COUNT               = 4,
    WEAPON_COUNT              = 10,
    WEAPON_COUNT_DANTE        = 10,
    WEAPON_COUNT_BOB          = 1,
    WEAPON_COUNT_VERGIL       = 3,
    MELEE_WEAPON_COUNT        = 5,
    MELEE_WEAPON_COUNT_DANTE  = 5,
    MELEE_WEAPON_COUNT_BOB    = 1,
    MELEE_WEAPON_COUNT_VERGIL = 3,
    RANGED_WEAPON_COUNT       = 5,
    RANGED_WEAPON_COUNT_DANTE = 5,
    CREATE_ENEMY_COUNT        = 30,
    SAVE_COUNT                = 10,
    HOTKEY_COUNT              = 9,
};


enum {
    RIGHT_STICK,
    LEFT_STICK,
    RIGHT_STICK_DEADZONE = 90,
    LEFT_STICK_DEADZONE  = 52,
};

namespace GAMEPAD {
enum {
    LEFT_TRIGGER = 0x1,
    RIGHT_TRIGGER = 0x2,
    LEFT_SHOULDER = 0x4,
    RIGHT_SHOULDER = 0x8,
    Y = 0x10,
    B = 0x20,
    A = 0x40,
    X = 0x80,
    BACK = 0x100,
    LEFT_STICK_CLICK = 0x200,
    RIGHT_STICK_CLICK = 0x400,
    LEFT_PLUS_RIGHT_STICK_CLICK = LEFT_STICK_CLICK | RIGHT_STICK_CLICK,
    START          = 0x800,
    // Direction ids are the same for dpad, left stick and right stick.
    UP    = 0x1000,
    RIGHT = 0x2000,
    DOWN  = 0x4000,
    LEFT  = 0x8000,

    // Touchpad zones — use values > 0xFFFF to distinguish from XInput wButtons bits.
    // These are never stored directly in the 16-bit BindTable; instead, when the
    // touchpad is pressed, the OTHER slot's standard button is injected into the
    // gamepad state so the BindTable comparison succeeds.
    TOUCHPAD_LEFT          = 0x00010001,
    TOUCHPAD_RIGHT         = 0x00010002,
    TOUCHPAD_TOP_LEFT      = 0x00010003,
    TOUCHPAD_TOP_RIGHT     = 0x00010004,
    TOUCHPAD_BOTTOM_LEFT   = 0x00010005,
    TOUCHPAD_BOTTOM_RIGHT  = 0x00010006,
    TOUCHPAD_FIRST = TOUCHPAD_LEFT,
    TOUCHPAD_LAST  = TOUCHPAD_BOTTOM_RIGHT,
};

// Returns a display name for a gamepad button code (uint32_t to accommodate touchpad sentinels).
inline const char* ButtonName(uint32_t code) {
    switch (code) {
        case 0:                           return "---";
        case LEFT_TRIGGER:                return "LEFT TRIGGER";
        case RIGHT_TRIGGER:               return "RIGHT TRIGGER";
        case LEFT_SHOULDER:               return "LEFT SHOULDER";
        case RIGHT_SHOULDER:              return "RIGHT SHOULDER";
        case Y:                           return "Y";
        case B:                           return "B";
        case A:                           return "A";
        case X:                           return "X";
        case BACK:                        return "BACK";
        case LEFT_STICK_CLICK:            return "LEFT THUMB";
        case RIGHT_STICK_CLICK:           return "RIGHT THUMB";
        case LEFT_PLUS_RIGHT_STICK_CLICK: return "L3+R3";
        case START:                       return "START";
        case UP:                          return "DPAD UP";
        case RIGHT:                       return "DPAD RIGHT";
        case DOWN:                        return "DPAD DOWN";
        case LEFT:                        return "DPAD LEFT";
        // Touchpad zones
        case TOUCHPAD_LEFT:               return "TOUCHPAD LEFT";
        case TOUCHPAD_RIGHT:              return "TOUCHPAD RIGHT";
        case TOUCHPAD_TOP_LEFT:           return "TOUCHPAD TOP-LEFT";
        case TOUCHPAD_TOP_RIGHT:          return "TOUCHPAD TOP-RIGHT";
        case TOUCHPAD_BOTTOM_LEFT:        return "TOUCHPAD BOTTOM-LEFT";
        case TOUCHPAD_BOTTOM_RIGHT:       return "TOUCHPAD BOTTOM-RIGHT";
        default:                          return "???";
    }
}

// Returns true if a touchpad zone binding matches a pressed touchpad zone.
// Half-zone bindings (LEFT/RIGHT) match all sub-quadrants on that side.
// Quadrant bindings match exactly.
inline bool TouchpadZoneMatches(uint32_t binding, uint32_t pressedZone) {
    if (binding == pressedZone) return true;
    // Half-zone LEFT matches all left-side quadrants
    if (binding == TOUCHPAD_LEFT && (pressedZone == TOUCHPAD_TOP_LEFT || pressedZone == TOUCHPAD_BOTTOM_LEFT))
        return true;
    // Half-zone RIGHT matches all right-side quadrants
    if (binding == TOUCHPAD_RIGHT && (pressedZone == TOUCHPAD_TOP_RIGHT || pressedZone == TOUCHPAD_BOTTOM_RIGHT))
        return true;
    return false;
}

// Returns true if a code is a touchpad zone.
inline bool IsTouchpadZone(uint32_t code) {
    return code >= TOUCHPAD_FIRST && code <= TOUCHPAD_LAST;
}

// Converts standard XInput wButtons bitmask to the game's internal GAMEPAD format.
inline uint32_t FromXInput(uint16_t wButtons) {
    uint32_t result = 0;
    // Standard XInput constants → game's GAMEPAD format mapping
    if (wButtons & 0x0001) result |= UP;                // XINPUT_GAMEPAD_DPAD_UP → GAMEPAD::UP
    if (wButtons & 0x0002) result |= DOWN;              // XINPUT_GAMEPAD_DPAD_DOWN → GAMEPAD::DOWN
    if (wButtons & 0x0004) result |= LEFT;              // XINPUT_GAMEPAD_DPAD_LEFT → GAMEPAD::LEFT
    if (wButtons & 0x0008) result |= RIGHT;             // XINPUT_GAMEPAD_DPAD_RIGHT → GAMEPAD::RIGHT
    if (wButtons & 0x0010) result |= START;             // XINPUT_GAMEPAD_START → GAMEPAD::START
    if (wButtons & 0x0020) result |= BACK;              // XINPUT_GAMEPAD_BACK → GAMEPAD::BACK
    if (wButtons & 0x0040) result |= LEFT_STICK_CLICK;  // XINPUT_GAMEPAD_LEFT_THUMB → GAMEPAD::LEFT_STICK_CLICK
    if (wButtons & 0x0080) result |= RIGHT_STICK_CLICK; // XINPUT_GAMEPAD_RIGHT_THUMB → GAMEPAD::RIGHT_STICK_CLICK
    if (wButtons & 0x0100) result |= LEFT_SHOULDER;     // XINPUT_GAMEPAD_LEFT_SHOULDER → GAMEPAD::LEFT_SHOULDER
    if (wButtons & 0x0200) result |= RIGHT_SHOULDER;    // XINPUT_GAMEPAD_RIGHT_SHOULDER → GAMEPAD::RIGHT_SHOULDER
    if (wButtons & 0x1000) result |= A;                 // XINPUT_GAMEPAD_A → GAMEPAD::A
    if (wButtons & 0x2000) result |= B;                 // XINPUT_GAMEPAD_B → GAMEPAD::B
    if (wButtons & 0x4000) result |= X;                 // XINPUT_GAMEPAD_X → GAMEPAD::X
    if (wButtons & 0x8000) result |= Y;                 // XINPUT_GAMEPAD_Y → GAMEPAD::Y
    return result;
}

// Converts a single game's GAMEPAD bit to the corresponding standard XInput bit.
// Returns 0 if the GAMEPAD value is a touchpad zone (no XInput equivalent).
inline uint16_t ToXInput(uint32_t gameBit) {
    switch (gameBit) {
        case UP:               return 0x0001; // XINPUT_GAMEPAD_DPAD_UP
        case DOWN:             return 0x0002; // XINPUT_GAMEPAD_DPAD_DOWN
        case LEFT:             return 0x0004; // XINPUT_GAMEPAD_DPAD_LEFT
        case RIGHT:            return 0x0008; // XINPUT_GAMEPAD_DPAD_RIGHT
        case START:            return 0x0010; // XINPUT_GAMEPAD_START
        case BACK:             return 0x0020; // XINPUT_GAMEPAD_BACK
        case LEFT_STICK_CLICK: return 0x0040; // XINPUT_GAMEPAD_LEFT_THUMB
        case RIGHT_STICK_CLICK:return 0x0080; // XINPUT_GAMEPAD_RIGHT_THUMB
        case LEFT_SHOULDER:    return 0x0100; // XINPUT_GAMEPAD_LEFT_SHOULDER
        case RIGHT_SHOULDER:   return 0x0200; // XINPUT_GAMEPAD_RIGHT_SHOULDER
        case A:                return 0x1000; // XINPUT_GAMEPAD_A
        case B:                return 0x2000; // XINPUT_GAMEPAD_B
        case X:                return 0x4000; // XINPUT_GAMEPAD_X
        case Y:                return 0x8000; // XINPUT_GAMEPAD_Y
        default:               return 0;      // touchpad or combo, no XInput equivalent
    }
}

};

namespace DIRECTION {
enum {
    UP,
    RIGHT,
    DOWN,
    LEFT,
    MAX,
};
};

namespace BINDING {
enum {
    ITEM_SCREEN,  // UP
    EQUIP_SCREEN, // DOWN
    MAP_SCREEN,   // RIGHT
    FILE_SCREEN,  // LEFT
    MELEE_ATTACK,
    JUMP,
    STYLE_ACTION,
    SHOOT,
    DEVIL_TRIGGER,
    CHANGE_GUN,
    CHANGE_TARGET,
    LOCK_ON,
    CHANGE_DEVIL_ARMS,
    DEFAULT_CAMERA,
    TAUNT,
    START,
    SWITCH_BUTTON,
    BACKWARDS_SWITCH,
};
};

namespace SCENE {
enum {
    BOOT,
    INTRO,
    MAIN,
    MISSION_SELECT,
    LOAD,
    GAME,
    CUTSCENE,
    MISSION_START,
    MISSION_RESULT,
    GAME_OVER,
    COUNT,
};
};

namespace EVENT {
enum {
    INIT,
    MAIN,
    TELEPORT,
    PAUSE,
    STATUS,
    OPTIONS,
    DEATH,
    ITEM,
    MESSAGE,
    CUSTOMIZE,
    SAVE,
    DELETE,
    END,
    COUNT,
};
};

namespace SCREEN {
enum {
    MISSION_CLEAR = 5,
    GAME_OVER,
    MISSION_START,
    MISSION_SELECT,
};
};

namespace DIFFICULTY_MODE {
enum {
    FORCE_DIFFICULTY_OFF = -1,
    EASY = 0,
    NORMAL,
    HARD,
    VERY_HARD,
    DANTE_MUST_DIE,
    COUNT,
    HEAVEN_OR_HELL, // Does not exist! Just kept for convenience.
};
};

namespace COLLISION_GROUP {
enum {
    PLAYER = 0,
    ENEMY  = 2,
};
};

enum {
    CollisionFlags_Player = 0x30443, // dmc3.exe+173B5D - C7 86 D0020000 43040300 - mov [rsi+000002D0],00030443
    CollisionFlags_Enemy  = 0x3050C, // dmc3.exe+173B76 - C7 86 D0020000 0C050300 - mov [rsi+000002D0],0003050C
};

namespace PLAYER_ACTOR_DATA_SIZE {
enum {
    DANTE  = 47296,
    BOB    = 46720,
    LADY   = 33408,
    VERGIL = 47296,
};
};

namespace ENTITY {
enum {
    MAIN,
    CLONE,
};
};
/// <summary>
/// Types of camera used in game.
/// Needs more research but important for us is Third person camera is value 4.
/// </summary>
namespace CAMERA_TYPE {
    enum {
        FIXED,
        TYPE1,
        TYPE2,
        TYPE3,
        THIRD_PERSON,
        THIRD_PERSON_KEEP_POSE
    };
};

namespace PROFILE {
    enum {
        DANTE,
        VERGIL,
        MAX,
    };
};
//Per player hotswap mode. OFF = no swapping, CHARACTER = swap characters, LOADOUT = swap weapon loadouts.
//TAGTEAM is not ready yet, hidden in the GUI.
namespace HOTSWAPTYPE {
    enum {
        OFF,
        CHARACTER,
        LOADOUT,
        TAGTEAM,
    };
};


namespace CHARACTER {
enum {
    DANTE,
    BOB,
    LADY,
    VERGIL,
    MAX,
    BOSS_LADY,
    BOSS_VERGIL,
};
};

namespace COSTUME {
enum {
    DANTE_DEFAULT,
    DANTE_DEFAULT_NO_COAT,
    DANTE_DEFAULT_TORN,
    DANTE_DMC1,
    DANTE_DMC1_NO_COAT,
    DANTE_SPARDA,
    DANTE_DEFAULT_TORN_INFINITE_MAGIC_POINTS,
    DANTE_SPARDA_INFINITE_MAGIC_POINTS,
    BOB_DEFAULT  = 0,
    LADY_DEFAULT = 0,
    LADY_LEATHER_JUMPSUIT,
    VERGIL_DEFAULT = 0,
    VERGIL_DEFAULT_NO_COAT,
    VERGIL_DEFAULT_INFINITE_MAGIC_POINTS,
    VERGIL_NERO_ANGELO,
    VERGIL_NERO_ANGELO_INFINITE_MAGIC_POINTS,
    MAX        = 8,
    MAX_DANTE  = 8,
    MAX_BOB    = 1,
    MAX_LADY   = 2,
    MAX_VERGIL = 5,
};
};

namespace DANTE_AMULET {
enum {
    OFF,
    ON,
    PERMANENT,
};
};

namespace STYLE {
enum {
    SWORDMASTER,
    GUNSLINGER,
    TRICKSTER,
    ROYALGUARD,
    QUICKSILVER,
    DOPPELGANGER,
    DARK_SLAYER = 2,
    MAX         = 6,
};
};

// The style Crimson shows for a display style. Never written to actor.style, Darkslayer keeps the game's
// Swordmaster (0) so every engine table indexed by style stays in range.
namespace STYLE_DISPLAY {
enum {
    DANTE_DARKSLAYER = 6,
    MAX              = 7,
};
};

namespace STYLE_LEVEL {
    enum {
        LEVEL_ONE,
        LEVEL_TWO,
        LEVEL_THREE,
    };
};

namespace STYLE_LEVEL_EXP {
    enum {
        LEVEL_ONE = 0,
        LEVEL_TWO = 30000,
        LEVEL_THREE = 99999,
    };
};

namespace STYLE_UNLOCKS {
    enum {
        SWORDMASTER_LEVEL_TWO,
        SWORDMASTER_LEVEL_THREE,
        GUNSLINGER_LEVEL_TWO,
        GUNSLINGER_LEVEL_THREE,
        TRICKSTER_LEVEL_TWO,
        TRICKSTER_LEVEL_THREE,
        ROYALGUARD_LEVEL_TWO,
        ROYALGUARD_LEVEL_THREE,
        QUICKSILVER_LEVEL_TWO,
        QUICKSILVER_LEVEL_THREE,
        DOPPELGANGER_LEVEL_TWO,
        DOPPELGANGER_LEVEL_THREE,
        DARK_SLAYER_LEVEL_TWO,
        DARK_SLAYER_LEVEL_THREE,
    };
};

namespace STYLE_RANK {
enum {
    NONE,
    DOPE,
    CRAZY,
    BLAST,
    ALRIGHT,
    SWEET,
    SHOWTIME,
    STYLISH,
    COUNT,
};
};

namespace WEAPON {
enum {
    REBELLION,
    CERBERUS,
    AGNI_RUDRA,
    NEVAN,
    BEOWULF_DANTE,
    EBONY_IVORY,
    SHOTGUN,
    ARTEMIS,
    SPIRAL,
    KALINA_ANN,
    YAMATO_VERGIL = 11,
    BEOWULF_VERGIL,
    YAMATO_FORCE_EDGE,
    YAMATO_BOB,
    MAX,
    VOID = 255,
};
};

namespace WEAPON_SWITCH_TYPE {
enum {
    LINEAR,
    ARBITRARY,
    COUNT,
};
};

namespace WEAPON_STATUS {
enum {
    READY,
    ACTIVE,
    RETURN,
    END,
    DISABLED,
};
};

namespace MOTION_GROUP_DANTE {
enum {
    BASE,
    DAMAGE,
    TAUNTS,
    REBELLION,
    CERBERUS,
    AGNI_RUDRA,
    NEVAN,
    BEOWULF,
    EBONY_IVORY,
    SHOTGUN,
    ARTEMIS,
    SPIRAL,
    KALINA_ANN,
    SWORDMASTER_REBELLION,
    SWORDMASTER_CERBERUS,
    SWORDMASTER_AGNI_RUDRA,
    SWORDMASTER_NEVAN,
    SWORDMASTER_BEOWULF,
    GUNSLINGER_EBONY_IVORY,
    GUNSLINGER_SHOTGUN,
    GUNSLINGER_ARTEMIS,
    GUNSLINGER_SPIRAL,
    GUNSLINGER_KALINA_ANN,
    TRICKSTER,
    ROYALGUARD,
    QUICKSILVER,
    DOPPELGANGER,
    // Crimson-owned bank. 27..33 are unused by the game and match no weapon motion group, so the melee weapon
    // keeps its default pose while these clips play.
    DARKSLAYER = 27,
};
};

namespace MOTION_GROUP_BOB {
enum {
    BASE,
    DAMAGE,
    TAUNTS,
    YAMATO = 31,
};
};

namespace MOTION_GROUP_LADY {
enum {
    BASE,
    DAMAGE,
    TAUNTS,
};
};

namespace MOTION_GROUP_VERGIL {
enum {
    BASE,
    DAMAGE,
    TAUNTS,
    YAMATO,
    BEOWULF,
    YAMATO_FORCE_EDGE,
    DARK_SLAYER,
    NERO_ANGELO_YAMATO,
    NERO_ANGELO_BEOWULF,
    NERO_ANGELO_FORCE_EDGE,
};
};

namespace MOTION_GROUP {
enum {
    CUTSCENE = 33,
    MAX      = 34,
};
};

namespace ACTION_DANTE {
enum {
    REBELLION_COMBO_1_PART_1 = 1,
    REBELLION_COMBO_1_PART_2,
    REBELLION_COMBO_1_PART_3,
    REBELLION_COMBO_2_PART_2,
    REBELLION_COMBO_2_PART_3,
    REBELLION_HELM_BREAKER,
    REBELLION_STINGER_LEVEL_1,
    REBELLION_STINGER_LEVEL_2,
    REBELLION_STINGER_LEAP,
    REBELLION_HIGH_TIME,
    REBELLION_HIGH_TIME_LAUNCH,
    REBELLION_KICK_1,
    REBELLION_DRIVE_1,
    REBELLION_MILLION_STAB,
    REBELLION_SWORD_PIERCE,
    REBELLION_PROP,
    REBELLION_DIVEKICK,
    REBELLION_KICK_2,
    REBELLION_AERIAL_RAVE_PART_1,
    REBELLION_AERIAL_RAVE_PART_2,
    REBELLION_AERIAL_RAVE_PART_3,
    REBELLION_AERIAL_RAVE_PART_4,
    REBELLION_SWORD_PIERCE_RETURN,
    REBELLION_SHREDDER,
    REBELLION_DRIVE_2,
    CERBERUS_COMBO_1_PART_1 = 30,
    CERBERUS_COMBO_1_PART_2,
    CERBERUS_COMBO_1_PART_3,
    CERBERUS_COMBO_1_PART_4,
    CERBERUS_COMBO_1_PART_5,
    CERBERUS_COMBO_2_PART_3,
    CERBERUS_COMBO_2_PART_4,
    CERBERUS_WINDMILL,
    CERBERUS_REVOLVER_LEVEL_1,
    CERBERUS_REVOLVER_LEVEL_2,
    CERBERUS_SWING,
    CERBERUS_SATELLITE,
    CERBERUS_FLICKER,
    CERBERUS_AIR_FLICKER,
    CERBERUS_CRYSTAL,
    CERBERUS_MILLION_CARATS,
    CERBERUS_ICE_AGE,
    AGNI_RUDRA_COMBO_1_PART_1 = 50,
    AGNI_RUDRA_COMBO_1_PART_2,
    AGNI_RUDRA_COMBO_1_PART_3,
    AGNI_RUDRA_COMBO_1_PART_4,
    AGNI_RUDRA_COMBO_1_PART_5,
    AGNI_RUDRA_COMBO_2_PART_2,
    AGNI_RUDRA_COMBO_2_PART_3,
    AGNI_RUDRA_COMBO_3_PART_3,
    AGNI_RUDRA_JET_STREAM_LEVEL_1,
    AGNI_RUDRA_JET_STREAM_LEVEL_2,
    AGNI_RUDRA_JET_STREAM_LEVEL_3,
    AGNI_RUDRA_AERIAL_CROSS,
    AGNI_RUDRA_WHIRLWIND,
    AGNI_RUDRA_WHIRLWIND_LAUNCH,
    AGNI_RUDRA_MILLION_SLASH,
    AGNI_RUDRA_CROSSED_SWORDS,
    AGNI_RUDRA_CRAWLER,
    AGNI_RUDRA_TWISTER,
    AGNI_RUDRA_SKY_DANCE_PART_1,
    AGNI_RUDRA_SKY_DANCE_PART_2,
    AGNI_RUDRA_SKY_DANCE_PART_3,
    AGNI_RUDRA_TEMPEST,
    NEVAN_TUNE_UP = 80,
    NEVAN_COMBO_1,
    NEVAN_COMBO_2,
    NEVAN_JAM_SESSION,
    NEVAN_BAT_RIFT_LEVEL_1,
    NEVAN_BAT_RIFT_LEVEL_2,
    NEVAN_REVERB_SHOCK_LEVEL_1,
    NEVAN_REVERB_SHOCK_LEVEL_2,
    NEVAN_AIR_PLAY,
    NEVAN_SLASH,
    NEVAN_AIR_SLASH_PART_1,
    NEVAN_AIR_SLASH_PART_2,
    NEVAN_FEEDBACK,
    NEVAN_CRAZY_ROLL,
    NEVAN_DISTORTION,
    NEVAN_VORTEX,
    NEVAN_THUNDER_BOLT,
    BEOWULF_COMBO_1_PART_1 = 110,
    BEOWULF_COMBO_1_PART_2,
    BEOWULF_COMBO_1_PART_3,
    BEOWULF_COMBO_2_PART_3,
    BEOWULF_COMBO_2_PART_4,
    BEOWULF_HYPER_FIST,
    BEOWULF_KILLER_BEE,
    BEOWULF_BEAST_UPPERCUT,
    BEOWULF_RISING_DRAGON,
    BEOWULF_RISING_DRAGON_LAUNCH,
    BEOWULF_RISING_DRAGON_WHIRLWIND,
    BEOWULF_STRAIGHT_LEVEL_1,
    BEOWULF_STRAIGHT_LEVEL_2,
    BEOWULF_ZODIAC,
    BEOWULF_VOLCANO,
    BEOWULF_AIR_VOLCANO,
    BEOWULF_TORNADO,
    BEOWULF_THE_HAMMER,
    BEOWULF_REAL_IMPACT,
    EBONY_IVORY_NORMAL_SHOT = 130,
    EBONY_IVORY_CHARGED_SHOT,
    EBONY_IVORY_AIR_NORMAL_SHOT,
    EBONY_IVORY_AIR_CHARGED_SHOT,
    EBONY_IVORY_TWOSOME_TIME,
    EBONY_IVORY_RAIN_STORM,
    EBONY_IVORY_WILD_STOMP,
    SHOTGUN_NORMAL_SHOT = 140,
    SHOTGUN_CHARGED_SHOT,
    SHOTGUN_AIR_NORMAL_SHOT,
    SHOTGUN_AIR_CHARGED_SHOT,
    SHOTGUN_FIREWORKS,
    SHOTGUN_AIR_FIREWORKS,
    SHOTGUN_GUN_STINGER,
    SHOTGUN_POINT_BLANK,
    ARTEMIS_NORMAL_SHOT = 150,
    ARTEMIS_AIR_NORMAL_SHOT,
    ARTEMIS_MULTI_LOCK_SHOT,
    ARTEMIS_AIR_MULTI_LOCK_SHOT,
    ARTEMIS_SPHERE,
    ARTEMIS_ACID_RAIN,
    SPIRAL_NORMAL_SHOT = 160,
    SPIRAL_SNIPER,
    SPIRAL_TRICK_SHOT,
    KALINA_ANN_NORMAL_SHOT = 170,
    KALINA_ANN_HYSTERIC,
    KALINA_ANN_GRAPPLE,
    TRICKSTER_DASH = 180,
    TRICKSTER_SKY_STAR,
    TRICKSTER_AIR_TRICK,
    TRICKSTER_WALL_HIKE,
    ROYALGUARD_RELEASE_1 = 190,
    ROYALGUARD_RELEASE_2,
    ROYALGUARD_RELEASE_3,
    ROYALGUARD_RELEASE_4,
    ROYALGUARD_AIR_RELEASE_1,
    ROYALGUARD_AIR_RELEASE_2,
    ROYALGUARD_AIR_RELEASE_3,
    ROYALGUARD_AIR_RELEASE_4,
    REBELLION_DANCE_MACABRE_PART_1 = 200,
    REBELLION_DANCE_MACABRE_PART_2,
    REBELLION_DANCE_MACABRE_PART_3,
    REBELLION_DANCE_MACABRE_PART_4,
    REBELLION_DANCE_MACABRE_PART_5,
    REBELLION_DANCE_MACABRE_PART_6,
    REBELLION_DANCE_MACABRE_PART_7,
    REBELLION_DANCE_MACABRE_PART_8,
    REBELLION_CRAZY_DANCE,
    POLE_PLAY,
    ROYAL_BLOCK,
    ROYAL_AIR_BLOCK,
    REBELLION_QUICK_DRIVE,
    DARKSLAYER_COMBO_PART_1,
    DARKSLAYER_COMBO_PART_2,
    DARKSLAYER_COMBO_PART_3,
    DARKSLAYER_AERIAL_RAVE_PART_1,
    DARKSLAYER_AERIAL_RAVE_PART_2,
    DARKSLAYER_UPPER_SLASH,
    DARKSLAYER_STINGER,
    DARKSLAYER_DIMENSION_SLASH,
    DARKSLAYER_AIR_DIMENSION_SLASH,
    DARKSLAYER_AERIAL_CLEAVE,
};
};

namespace ACTION_VERGIL {
enum {
    YAMATO_COMBO_PART_1 = 1,
    YAMATO_COMBO_PART_2,
    YAMATO_COMBO_PART_3,
    YAMATO_RAPID_SLASH_LEVEL_1,
    YAMATO_RAPID_SLASH_LEVEL_2,
    YAMATO_LEAP,
    YAMATO_UPPER_SLASH_PART_1,
    YAMATO_UPPER_SLASH_PART_2,
    YAMATO_JUDGEMENT_CUT_LEVEL_1,
    YAMATO_JUDGEMENT_CUT_LEVEL_2,
    YAMATO_AERIAL_RAVE_PART_1,
    YAMATO_AERIAL_RAVE_PART_2,
    BEOWULF_COMBO_PART_1 = 20,
    BEOWULF_COMBO_PART_2,
    BEOWULF_COMBO_PART_3,
    BEOWULF_STARFALL_LEVEL_1,
    BEOWULF_STARFALL_LEVEL_2,
    BEOWULF_RISING_SUN,
    BEOWULF_LUNAR_PHASE_LEVEL_1,
    BEOWULF_LUNAR_PHASE_LEVEL_2,
    YAMATO_FORCE_EDGE_COMBO_PART_1 = 30,
    YAMATO_FORCE_EDGE_COMBO_PART_2,
    YAMATO_FORCE_EDGE_COMBO_PART_3,
    YAMATO_FORCE_EDGE_COMBO_PART_4,
    YAMATO_FORCE_EDGE_HELM_BREAKER_LEVEL_1,
    YAMATO_FORCE_EDGE_HELM_BREAKER_LEVEL_2,
    YAMATO_FORCE_EDGE_HIGH_TIME,
    YAMATO_FORCE_EDGE_HIGH_TIME_LAUNCH,
    YAMATO_FORCE_EDGE_STINGER_LEVEL_1,
    YAMATO_FORCE_EDGE_STINGER_LEVEL_2,
    YAMATO_FORCE_EDGE_ROUND_TRIP,
    YAMATO_FORCE_EDGE_KICK,
    SUMMONED_SWORDS_SHOOT = 52,
    SUMMONED_SWORDS_SPIRAL_SWORDS,
    SUMMONED_SWORDS_BLISTERING_SWORDS,
    SUMMONED_SWORDS_SWORD_STORM,
    DARK_SLAYER_AIR_TRICK = 60,
    DARK_SLAYER_TRICK_UP,
    DARK_SLAYER_TRICK_DOWN,
    NERO_ANGELO_COMBO_1_PART_1 = 70,
    NERO_ANGELO_COMBO_1_PART_2,
    NERO_ANGELO_COMBO_1_PART_3,
    NERO_ANGELO_HELM_BREAKER,
    NERO_ANGELO_HIGH_TIME,
    NERO_ANGELO_HIGH_TIME_LAUNCH,
    NERO_ANGELO_STINGER,
    NERO_ANGELO_FIREBALL_1,
    NERO_ANGELO_COMBO_2_PART_1 = 90,
    NERO_ANGELO_COMBO_2_PART_2,
    NERO_ANGELO_COMBO_2_PART_3,
    NERO_ANGELO_DIVEKICK,
    NERO_ANGELO_ROUNDHOUSE_KICK,
    NERO_ANGELO_UPPERCUT,
    NERO_ANGELO_FIREBALL_2,
};
};

// $ActorEventStart

namespace ACTOR_EVENT {
enum {
    UNKNOWN_0,
    IDLE,
    UNKNOWN_2,
    UNKNOWN_3,
    UNKNOWN_4,
    JUMP,
    UNKNOWN_5,
    AIR_HIKE,
    LANDING,
    AIR_TRICK_END,
    LOCK_ON,
    UNKNOWN_8,
    UNKNOWN_9,
    UNKNOWN_10,
    UNKNOWN_11,
    UNKNOWN_12,
    UNKNOWN_13,
    ATTACK,
    TAUNT,
    ROYALGUARD_BLOCK,
    ROYALGUARD_BLOCK_CONNECT,
    ROYALGUARD_RELEASE_BLOCKED,
    TRICKSTER_DASH,
    TRICKSTER_SKY_STAR,
    TRICKSTER_AIR_TRICK,
    QUICKSILVER_TIME_LAG,
    UNKNOWN_14,
    DARK_SLAYER_AIR_TRICK,
    DARK_SLAYER_TRICK_UP,
    DARK_SLAYER_TRICK_DOWN,
    MELEE_ATTACK_BLOCKED,
    UNKNOWN_15,
    UNKNOWN_16,
    JUMP_CANCEL,
    UNKNOWN_18,
    UNKNOWN_19,
    UNKNOWN_20,
    UNKNOWN_21,
    UNKNOWN_22,
    UNKNOWN_23,
    NEVAN_AIR_RAID,
    SUPER_JUMP,
    UNKNOWN_24,
    HOLY_WATER,
    STAGGER,
    DEATH,
    NEVAN_KISS,
    COUNT,
    TRICKSTER_GROUND_TRICK,
};
};

// $ActorEventEnd

static_assert(ACTOR_EVENT::IDLE == 1);
static_assert(ACTOR_EVENT::JUMP == 5);
static_assert(ACTOR_EVENT::TRICKSTER_DASH == 22);
static_assert(ACTOR_EVENT::TRICKSTER_SKY_STAR == 23);
static_assert(ACTOR_EVENT::TRICKSTER_AIR_TRICK == 24);
static_assert(ACTOR_EVENT::DARK_SLAYER_AIR_TRICK == 27);
static_assert(ACTOR_EVENT::DARK_SLAYER_TRICK_UP == 28);
static_assert(ACTOR_EVENT::DARK_SLAYER_TRICK_DOWN == 29);
static_assert(ACTOR_EVENT::NEVAN_AIR_RAID == 40);
static_assert(ACTOR_EVENT::COUNT == 47);

namespace EVENT_ENEMY {
enum {
    IDLE = 13,
    SPAWN,
    DEATH = 20,
};
};

namespace EVENT_BOSS_LADY {
enum {
    PISTOL_LOCK_ON_WALK = 23,
    PISTOL_LOCK_ON,
    PISTOL_SHOT,
    SMG_ROUNDHOUSE,
    KALINA_ANN_CHARGED_SHOT,
    KALINA_ANN_HYSTERIC,
    KALINA_ANN_HOOK,
    GRENADE_THROW,
    FALL_BACK,
    FALL_BACK_SHOOT,
    FALL_BACK_RECOVER,
    FALL_BACK_RECOVER_CROSSBOW,
    FALL_BACK_HIT_FLOOR,
    TROOPER_ROLL,
    WHEEL_BACK,
    WHEEL_RIGHT,
    WHEEL_LEFT,
    RUN,
    BLOCK,
    BLOCK_2,
    BLOCK_3,
    PISTOL_RELOAD,
    SMG_RELOAD,
    DEATH,
    RUN_SHORT,
    PISTOL_LOCK_ON_WALK_2,
    SMG_ROUNDHOUSE_2,
    KALINA_ANN_CHARGED_SHOT_2,
    IDLE,
};
};

static_assert(EVENT_BOSS_LADY::IDLE == 51);

namespace EVENT_BOSS_VERGIL {
enum {
    IDLE = 23,
    DEATH,
    WALK,
    IDLE_2,
    IDLE_3,
    WALK_2,
    STRAFE,
    STRAFE_2,
    IDLE_4,
    TAUNT,
    YAMATO_COMBO,
    YAMATO_COMBO_2,
    YAMATO_FORCE_EDGE_COMBO,
    YAMATO_FORCE_EDGE_COMBO_2,
    YAMATO_UPPER_SLASH,
    BEOWULF_COMBO,
    BEOWULF_COMBO_2,
    AIR_TRICK,
    CRASH,
    TRICK_UP,
    TRICK_DOWN,
    YAMATO_3_JUDGEMENT_CUTS,
    YAMATO_RAPID_SLASH,
    FORCE_EDGE_STINGER,
    YAMATO_JUDGEMENT_CUT,
    YAMATO_3_JUDGEMENT_CUTS_2,
    AIR_TRICK_2,
    DAMAGE,
    BLOCK,
    DAMAGE_2,
    DAMAGE_3,
    DAMAGE_4,
    DAMAGE_5,
    TAUNT_2,
    STRONG_SHIELD,
    FORCE_EDGE_ROUND_TRIP,
    FORCE_EDGE_HELM_BREAKER,
    FORCE_EDGE_4_HELM_BREAKERS,
    CRASH_2,
    TRICK_BACK,
    YAMATO_SUPER_JUDGEMENT_CUT,
    YAMATO_SUPER_JUDGEMENT_CUT_FOLLOW,
    SHIELD,
    YAMATO_DEFLECT,
    LEAVE_DEVIL_FORM,
    REST_IN_PEACE,
};
};

static_assert(EVENT_BOSS_VERGIL::LEAVE_DEVIL_FORM == 67);

namespace ACTOR_MODE {
enum {
    DEFAULT,
    MISSION_12,
    MISSION_18,
    MISSION_19,
};
};

namespace CLONE_STATUS {
enum {
    IDLE,
    ACTIVE,
    DECOMMISSION,
};
};

namespace DEVIL {
enum {
    REBELLION,
    CERBERUS,
    AGNI_RUDRA,
    NEVAN,
    BEOWULF,
    SPARDA,
    NERO_ANGELO,
    YAMATO = 0,
    MAX    = 7,
};
};

namespace DEVIL_FLUX {
enum {
    START    = 1,
    END      = 2,
    GLOW_ON  = 3,
    GLOW_OFF = 4,
};
};

namespace NEXT_ACTION_REQUEST_POLICY {
enum {
    IGNORE,
    BUFFER,
    EXECUTE,
    // Indices
    MELEE_ATTACK           = 0,
    SWORDMASTER_GUNSLINGER = 4,
    JUMP_ROLL              = 5,
    ROYALGUARD             = 6,
    TRICKSTER_DARK_SLAYER  = 8,
    RANGED_ATTACK          = 10,
    END                    = 15,
};
};

namespace PERMISSION {
enum {
    UPDATE                   = 1,
    WALK_RUN                 = 2,
    JUMP_ROLL                = 8,
    TARGET                   = 0x10,
    RELEASE                  = 0x20,
    INTERACTION_STYLE_ATTACK = 0x400,
    TRICKSTER_DARK_SLAYER    = 0x1000000,
};
};

namespace STATE {
enum {
    ON_FLOOR = 1,
    IN_AIR   = 2,
    BUSY     = 0x10000,
};
};

namespace QUICKSILVER_STAGE {
enum {
    DEFAULT,
    TO_ON,
    ON,
    TO_OFF,
    OFF,
};
};

namespace WALL_HIKE_DIRECTION {
enum {
    RIGHT,
    LEFT,
    FORWARD,
};
};

namespace SPEED {
enum {
    GLOBAL,
    GLOBAL_2,
    GLOBAL_3,
    PLAYER_ACTOR,
    ENEMY_ACTOR,
    PLAYER_ACTOR_2,
    ENEMY_ACTOR_2,
    GLOBAL_4,
};
};

namespace DEVIL_SPEED {
enum {
    DANTE_REBELLION,
    DANTE_CERBERUS,
    DANTE_AGNI_RUDRA,
    DANTE_NEVAN,
    DANTE_BEOWULF,
    DANTE_SPARDA,
    VERGIL_YAMATO = 0,
    VERGIL_BEOWULF,
    VERGIL_YAMATO_FORCE_EDGE,
    VERGIL_NERO_ANGELO_YAMATO,
    VERGIL_NERO_ANGELO_BEOWULF,
};
};

namespace EFFECT {
enum {
    CLEAR = 0x8000000, // dmc3.exe+1F7CD2 - 81 8B F4CA0100 00000008 - or [rbx+0001CAF4],08000000
};
};

namespace FILE_MODE {
enum {
    MEMORY,
    ARCHIVE,
    LOCAL,
};
};

namespace CHANNEL {
enum {
    SYSTEM,
    COMMON,
    STYLE_WEAPON,
    WEAPON1,
    WEAPON2,
    WEAPON3,
    WEAPON4,
    ENEMY,
    ROOM,
    MUSIC,
    DEMO,
    MAX,
};
};

namespace HUD_TOP {
enum {
    UPPER_HIT_POINTS_FRAME,
    UPPER_HIT_POINTS_BAR,
    UPPER_HIT_POINTS_BACKGROUND,
    LOWER_HIT_POINTS_FRAME,
    LOWER_HIT_POINTS_BAR,
    LOWER_HIT_POINTS_BACKGROUND,
    MAGIC_ORBS,
    STYLE_ICON,
    RED_ORB_COUNTER,
    UNKNOWN_0,
    UNKNOWN_1,
    FLUX,
    DTEXPLOSION,
};
};

namespace HUD_BOTTOM {
enum {
    RANGED_WEAPON_1,
    RANGED_WEAPON_2,
    MELEE_WEAPON_1,
    MELEE_WEAPON_2,
};
};

namespace DOT_SHADOW {
enum {
    DEFAULT,
    DISABLE,
    DISABLE_PLAYER_ACTORS_ONLY,
};
};

namespace DERGIL {
enum {
    DEFAULT,
    FORCE_OFF,
    FORCE_ON,
};
};

namespace ROOM {
enum {
	DANTES_OFFICE = 0,
	DANTES_OFFICE_FRONT = 1,
	SLUM_66_AVENUE = 2,
	BULLSEYE = 3,
	LOVE_PLANET = 4,
	AVENUE_13TH = 5,
	ICE_GUARDIANS_CHAMBER = 6,
	LOVE_PLANET_2 = 7,
	AVENUE_13TH_AFTER = 8,
	DANTES_OFFICE_FRONT_2 = 9,
	DANTES_OFFICE_FRONT_3 = 10,
	SLUM_66_AVENUE_2 = 11,
	CREDITS = 12,
	CHAMBER_OF_ECHOES = 100,
	ENTRANCEWAY = 101,
	LIVING_STATUE_ROOM = 102,
	SILENCE_STATUARY = 103,
	CHAMBER_OF_SINS = 104,
	CURSED_SKULL_CHAMBER = 105,
	SUN_MOON_CHAMBER = 106,
	ICE_GUARDIANS_CHAMBER_2 = 107,
	ENTRANCEWAY_2 = 108,
	CHAMBER_OF_SINS_2 = 109,
	INCANDESCENT_SPACE = 110,
	GIANTWALKER_CHAMBER = 111,
	ENDLESS_INFERNUM = 112,
	SURGE_OF_FORTUNAS = 113,
	HEAVENRISE_CHAMBER = 114,
	THE_DIVINE_LIBRARY = 115,
	INCANDESCENT_SPACE_2 = 116,
	ENDLESS_INFERNUM_2 = 117,
	SURGE_OF_FORTUNAS_2 = 118,
	HIGH_FLY_ZONE = 119,
	AZURE_GARDEN = 120,
	FIRESTORM_CHAMBER = 121,
	MUTE_GODDESS_CHAMBER = 122,
	CHAMBER_OF_3_TRIALS = 123,
	TRIAL_OF_THE_WARRIOR = 124,
	TRIAL_OF_SKILL = 125,
	TRIAL_OF_WISDOM = 126,
	THE_DARK_CORRIDOR = 127,
	GOD_CUBE_CHAMBER = 128,
	TRI_SEALED_ANTECHAMBER = 129,
	TRIAL_OF_THE_WARRIOR_2 = 130,
	TRIAL_OF_SKILL_2 = 131,
	TRIAL_OF_WISDOM_2 = 132,
	THE_DARK_CORRIDOR_2 = 133,
	PITCH_BLACK_VOID = 134,
	SKULL_SPIRE = 135,
	TRANQUIL_SOULS_ROOM = 136,
	LIFT_ROOM = 137,
	MOONLIGHT_MILE = 138,
	APPARITION_INCARNATE = 139,
	PITCH_BLACK_VOID_2 = 140,
	SKULL_SPIRE_2 = 141,
	PEAK_OF_DARKNESS = 142,
	DARK_PACT_CHAMBER = 143,
	PEAK_OF_DARKNESS_2 = 144,
	ASTRAL_CHAMBER = 145,
	WAKING_SUN_CHAMBER = 146,
	FORBIDDEN_LAND_FRONT = 200,
	THE_ROTATING_BRIDGE = 201,
	PROVISIONS_STOREROOM = 202,
	SUBTERRANEAN_GARDEN = 203,
	SUBGROUND_WATER_VEIN = 204,
	ROUNDED_PATHWAY = 205,
	SUBTERRANEAN_LAKE = 206,
	ROUNDED_PATHWAY_2 = 207,
	PROVISIONS_STOREROOM_2 = 208,
	LIMESTONE_CAVERN = 209,
	SUNKEN_OPERA_HOUSE = 210,
	MARBLE_THROUGHWAY = 211,
	GEARS_OF_MADNESS = 212,
	ALTAR_OF_EVIL_PATHWAY = 213,
	ALTAR_OF_EVIL = 214,
	DEBUG_ROOM = 215,
	TEMPERANCE_WAGON = 216,
	TORTURE_CHAMBER = 217,
	SPIRAL_CORRIDOR = 218,
	DEVILSPROUT_LIFT = 219,
	DEBUG_ROOM_2 = 220,
	SUBTERRAN_GARDEN = 221,
	UPPER_SUBTERRAN_GARDEN = 222,
	DEBUG_ROOM_3 = 223,
	ROUNDED_PATHWAY_3 = 224,
	SUBTERRAN_LAKE = 225,
	TOP_SUBTERRIA_LACK = 226,
	ROUNDED_PATHWAY_4 = 227,
	UNDERGROUND_ARENA = 228,
	EFFERVESCENCE_CORRIDOR = 229,
	SPIRAL_STAIRCASE = 230,
	TOP_OBSIDIAN_PATH = 231,
	OBSIDIAN_PATH = 232,
	VESTIBULE = 233,
	LAIR_OF_JUDGEMENT = 234,
	UNDERWATER_ELEVATOR = 235,
	HELLS_HIGHWAY = 236,
	LAIR_OF_JUDGEMENT_RUINS = 237,
	UNDERGROUND_ARENA_2 = 238,
	TEMPERANCE_WAGON_2 = 239,
	TEMPERANCE_WAGON_3 = 240,
	LUX_LUMINOUS_CORRIDOR = 241,
	LEVIATHANS_STOMACH = 300,
	LEVIATHANS_INTESTINES = 301,
	LEVIATHANS_HEARTCORE = 302,
	LEVIATHANS_INTESTINES_2 = 303,
	LEVIATHANS_INTESTINES_3 = 304,
	LEVIATHANS_RETINA = 305,
	LEVIATHANS_INTESTINES_4 = 306,
	LEVIATHANS_INTESTINES_5 = 307,
	LEVIATHANS_STOMACH_2 = 308,
	LEVIATHANS_INTESTINES_6 = 309,
	LEVIATHANS_HEARTCORE_DEBUG = 310,
	LEVIATHANS_INTESTINES_7 = 311,
	LEVIATHANS_INTESTINES_8 = 312,
	LEVIATHANS_RETINA_2 = 313,
	UNSACRED_HELLGATE = 400,
	DAMNED_CHESS_BOARD = 401,
	ROAD_TO_DESPAIR = 402,
	LOST_SOULS_NIRVANA = 403,
	INFINITY_NIRVANA = 404,
	NIRVANA_OF_ILLUSIONS = 405,
	ROOM_OF_FALLEN_ONES = 406,
	DEBUG_ROOM_4 = 407,
	END_OF_THE_LINE = 408,
	FORBIDDEN_NIRVANA = 409,
	NO_USE = 410,
	UNSACRED_HELLGATE_2 = 411,
	ICE_GUARDIAN_REBORN = 412,
	GIANTWALKER_REBORN = 413,
	FIRESTORM_REBORN = 414,
	LIGHTNING_WITCH_REBORN = 415,
	LIGHTBEAST_REBORN = 416,
	TIMESTEED_REBORN = 417,
	DEATHVOID_REBORN = 418,
	EVIL_GOD_BEAST_REBORN = 419,
	DEMON_ARMY_REBORN = 420,
	FORBIDDEN_NIRVANA_2 = 421,
	DEMON_CLOWN_CHAMBER = 422,
	BLOODY_PALACE_1 = 423,
	BLOODY_PALACE_2 = 424,
	BLOODY_PALACE_3 = 425,
	BLOODY_PALACE_4 = 426,
	BLOODY_PALACE_5 = 427,
	BLOODY_PALACE_6 = 428,
	BLOODY_PALACE_7 = 429,
	BLOODY_PALACE_8 = 430,
	BLOODY_PALACE_9 = 431,
	BLOODY_PALACE_10 = 432,
	BLOODY_PALACE_BOSS_1 = 433,
	BLOODY_PALACE_BOSS_2 = 434,
	BLOODY_PALACE_BOSS_3 = 435,
	BLOODY_PALACE_BOSS_4 = 436,
	BLOODY_PALACE_BOSS_5 = 437,
	BLOODY_PALACE_BOSS_6 = 438,
	BLOODY_PALACE_BOSS_7 = 439,
	BLOODY_PALACE_BOSS_8 = 440,
	BLOODY_PALACE_BOSS_9 = 441,
	BLOODY_PALACE_BOSS_10 = 442,
	BLOODY_PALACE_BOSS_11 = 443,
	BLOODY_PALACE_BOSS_12 = 444,
	BLOODY_PALACE_BOSS_13 = 445,
	BLOODY_PALACE_BOSS_14 = 446,
	BLOODY_PALACE_BOSS_15 = 447,
	DEMON_CLOWN_CHAMBER_2 = 448,
	DEMON_CLOWN_CHAMBER_3 = 449,
	SECRET_MISSION_1 = 600,
	SECRET_MISSION_2 = 601,
	SECRET_MISSION_3 = 602,
	SECRET_MISSION_4 = 603,
	SECRET_MISSION_5 = 604,
	SECRET_MISSION_6 = 605,
	SECRET_MISSION_7 = 606,
	SECRET_MISSION_8 = 607,
	SECRET_MISSION_9 = 608,
	SECRET_MISSION_10 = 609,
	SECRET_MISSION_11 = 610,
	SECRET_MISSION_12 = 611,
	DEBUG_ROOM_5 = 900,
	DEBUG_ROOM_6 = 901,
	DEBUG_ROOM_7 = 902,
	DEBUG_ROOM_8 = 903,
	DEBUG_ROOM_9 = 904,
	DEBUG_ROOM_10 = 905,
	DEBUG_ROOM_11 = 906,
	DEBUG_ROOM_12 = 907,
	DEBUG_ROOM_13 = 908,
	DEBUG_ROOM_14 = 909,
	DEBUG_ROOM_15 = 910,
	ROOMS_COUNT   = 171
};
}

enum {
    ARCHIVE_METADATA_SIZE   = 8,
    HEAD_METADATA_SIZE      = 32,
    PROG_SECT_ITEM_SIZE     = 14,
    PROG_SECT_METADATA_SIZE = 8,
    PROG_METADATA_SIZE      = 16,
    SMPL_ITEM_SIZE          = 12,
    SMPL_METADATA_SIZE      = 16,
    VAGI_ITEM_SIZE          = 16,
    VAGI_METADATA_SIZE      = 16,
    WAVE_METADATA_SIZE      = 64,
    SOUND_DATA_SIZE         = 24,
    DBST_METADATA_SIZE      = 16,
    DBST_ITEM_SIZE          = 32,
};

enum {
    PROG_SECT_REBELLION,
    PROG_SECT_CERBERUS,
    PROG_SECT_AGNI_RUDRA,
    PROG_SECT_NEVAN,
    PROG_SECT_BEOWULF_DANTE,
    PROG_SECT_EBONY_IVORY,
    PROG_SECT_SHOTGUN,
    PROG_SECT_ARTEMIS,
    PROG_SECT_SPIRAL,
    PROG_SECT_KALINA_ANN,
    PROG_SECT_YAMATO = 11,
    PROG_SECT_BEOWULF_VERGIL,
    PROG_SECT_YAMATO_FORCE_EDGE,
    PROG_SECT_SWORDMASTER = 100,
    PROG_SECT_GUNSLINGER,
    PROG_SECT_TRICKSTER,
    PROG_SECT_ROYALGUARD,
    PROG_SECT_QUICKSILVER,
    PROG_SECT_DOPPELGANGER,
    PROG_SECT_BATTLE_OF_BROTHERS,
    PROG_SECT_DARK_SLAYER,
    MAX_PROG_SECT,
};

enum {
    HELPER_COMMON_DANTE_DEFAULT,
    HELPER_COMMON_DANTE_NO_COAT,
    HELPER_COMMON_VERGIL_DEFAULT,
    HELPER_COMMON_VERGIL_NERO_ANGELO,
    HELPER_STYLE_WEAPON_DANTE,
    HELPER_STYLE_WEAPON_VERGIL_DEFAULT,
    HELPER_STYLE_WEAPON_VERGIL_NERO_ANGELO,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_GIGAPEDE,
    HELPER_ENEMY_CERBERUS,
    HELPER_ENEMY_AGNI_RUDRA,
    HELPER_ENEMY_NEVAN,
    HELPER_ENEMY_GERYON,
    HELPER_ENEMY_BEOWULF,
    HELPER_ENEMY_DOPPELGANGER,
    HELPER_ENEMY_ARKHAM,
    HELPER_ENEMY_LADY,
    HELPER_ENEMY_VERGIL,
    HELPER_ENEMY_JESTER,
    HELPER_COUNT,
};

#pragma endregion

#pragma region Cache

// $CacheFileStart

enum {
    pl000,
    pl011,
    pl013,
    pl015,
    pl016,
    pl018,
    pl005,
    pl006,
    pl007,
    pl008,
    pl009,
    pl017,
    pl000_00_0,
    pl000_00_1,
    pl000_00_2,
    pl000_00_3,
    pl000_00_4,
    pl000_00_5,
    pl000_00_6,
    pl000_00_7,
    pl000_00_8,
    pl000_00_9,
    pl000_00_10,
    pl000_00_11,
    pl000_00_12,
    pl000_00_13,
    pl000_00_14,
    pl000_00_15,
    pl000_00_16,
    pl000_00_17,
    pl000_00_18,
    pl000_00_19,
    pl000_00_20,
    pl000_00_21,
    pl000_00_22,
    pl000_00_23,
    pl000_00_24,
    pl000_00_25,
    pl000_00_26,
    plwp_sword,
    plwp_sword2,
    plwp_sword3,
    plwp_nunchaku,
    plwp_2sword,
    plwp_guitar,
    plwp_fight,
    plwp_gun,
    plwp_shotgun,
    plwp_laser,
    plwp_rifle,
    plwp_ladygun,
    snd_com0,
    snd_com0a,
    snd_sty02,
    snd_sty03,
    snd_sty04,
    snd_sty05,
    snd_sty06,
    snd_wp00b,
    snd_wp01b,
    snd_wp02b,
    snd_wp03b,
    snd_wp04b,
    snd_wp05b,
    snd_wp06b,
    snd_wp07b,
    snd_wp08b,
    snd_wp09b,
    pl001,
    pl001_00_0,
    pl001_00_1,
    pl001_00_2,
    pl001_00_31,
    plwp_vergilsword,
    pl002,
    pl002_00_0,
    pl002_00_1,
    pl002_00_2,
    pl021,
    pl023,
    pl026,
    pl010,
    pl014,
    pl025,
    pl021_00_0,
    pl021_00_1,
    pl021_00_2,
    pl021_00_3,
    pl021_00_4,
    pl021_00_5,
    pl021_00_6,
    pl021_00_7,
    pl021_00_8,
    pl021_00_9,
    plwp_newvergilsword,
    plwp_newvergilfight,
    plwp_forceedge,
    plwp_nerosword,
    snd_com3,
    snd_com3a,
    snd_sty07,
    snd_sty08,
    snd_wp11a,
    snd_wp11b,
    snd_wp12a,
    snd_wp12b,
    snd_wp13a,
    snd_wp13b,
    em000,
    em006,
    em007,
    em008,
    em010,
    em011,
    em012,
    em013,
    em014,
    em016,
    em017,
    em021,
    em023,
    em025,
    em026,
    em027,
    em028,
    em029,
    em030,
    em031,
    em032,
    em034,
    em035,
    em037,
    snd_em00a,
    snd_em00b,
    snd_em06,
    snd_em07,
    snd_em08,
    snd_em10,
    snd_em11,
    snd_em12,
    snd_em13,
    snd_em14,
    snd_em16,
    snd_em17,
    snd_em21,
    snd_em23,
    snd_em25,
    snd_em26,
    snd_em27,
    snd_em28,
    snd_em29,
    snd_em30,
    snd_em31,
    snd_em32,
    snd_em34,
    snd_em35,
    snd_em37,
    snd_emsr,
    snd_stay,
    id100,
    id100V,
    CACHE_FILE_COUNT,
};

struct CacheFileHelper {
    const char* filename;
    const char* typeName;
};

constexpr CacheFileHelper cacheFileHelpers[CACHE_FILE_COUNT] = {
    {"pl000.pac", "obj\\pl000.pac"},
    {"pl011.pac", "obj\\pl011.pac"},
    {"pl013.pac", "obj\\pl013.pac"},
    {"pl015.pac", "obj\\pl015.pac"},
    {"pl016.pac", "obj\\pl016.pac"},
    {"pl018.pac", "obj\\pl018.pac"},
    {"pl005.pac", "obj\\pl005.pac"},
    {"pl006.pac", "obj\\pl006.pac"},
    {"pl007.pac", "obj\\pl007.pac"},
    {"pl008.pac", "obj\\pl008.pac"},
    {"pl009.pac", "obj\\pl009.pac"},
    {"pl017.pac", "obj\\pl017.pac"},
    {"pl000_00_0.pac", "motion\\pl000\\pl000_00_0.pac"},
    {"pl000_00_1.pac", "motion\\pl000\\pl000_00_1.pac"},
    {"pl000_00_2.pac", "motion\\pl000\\pl000_00_2.pac"},
    {"pl000_00_3.pac", "motion\\pl000\\pl000_00_3.pac"},
    {"pl000_00_4.pac", "motion\\pl000\\pl000_00_4.pac"},
    {"pl000_00_5.pac", "motion\\pl000\\pl000_00_5.pac"},
    {"pl000_00_6.pac", "motion\\pl000\\pl000_00_6.pac"},
    {"pl000_00_7.pac", "motion\\pl000\\pl000_00_7.pac"},
    {"pl000_00_8.pac", "motion\\pl000\\pl000_00_8.pac"},
    {"pl000_00_9.pac", "motion\\pl000\\pl000_00_9.pac"},
    {"pl000_00_10.pac", "motion\\pl000\\pl000_00_10.pac"},
    {"pl000_00_11.pac", "motion\\pl000\\pl000_00_11.pac"},
    {"pl000_00_12.pac", "motion\\pl000\\pl000_00_12.pac"},
    {"pl000_00_13.pac", "motion\\pl000\\pl000_00_13.pac"},
    {"pl000_00_14.pac", "motion\\pl000\\pl000_00_14.pac"},
    {"pl000_00_15.pac", "motion\\pl000\\pl000_00_15.pac"},
    {"pl000_00_16.pac", "motion\\pl000\\pl000_00_16.pac"},
    {"pl000_00_17.pac", "motion\\pl000\\pl000_00_17.pac"},
    {"pl000_00_18.pac", "motion\\pl000\\pl000_00_18.pac"},
    {"pl000_00_19.pac", "motion\\pl000\\pl000_00_19.pac"},
    {"pl000_00_20.pac", "motion\\pl000\\pl000_00_20.pac"},
    {"pl000_00_21.pac", "motion\\pl000\\pl000_00_21.pac"},
    {"pl000_00_22.pac", "motion\\pl000\\pl000_00_22.pac"},
    {"pl000_00_23.pac", "motion\\pl000\\pl000_00_23.pac"},
    {"pl000_00_24.pac", "motion\\pl000\\pl000_00_24.pac"},
    {"pl000_00_25.pac", "motion\\pl000\\pl000_00_25.pac"},
    {"pl000_00_26.pac", "motion\\pl000\\pl000_00_26.pac"},
    {"plwp_sword.pac", "obj\\plwp_sword.pac"},
    {"plwp_sword2.pac", "obj\\plwp_sword2.pac"},
    {"plwp_sword3.pac", "obj\\plwp_sword3.pac"},
    {"plwp_nunchaku.pac", "obj\\plwp_nunchaku.pac"},
    {"plwp_2sword.pac", "obj\\plwp_2sword.pac"},
    {"plwp_guitar.pac", "obj\\plwp_guitar.pac"},
    {"plwp_fight.pac", "obj\\plwp_fight.pac"},
    {"plwp_gun.pac", "obj\\plwp_gun.pac"},
    {"plwp_shotgun.pac", "obj\\plwp_shotgun.pac"},
    {"plwp_laser.pac", "obj\\plwp_laser.pac"},
    {"plwp_rifle.pac", "obj\\plwp_rifle.pac"},
    {"plwp_ladygun.pac", "obj\\plwp_ladygun.pac"},
    {"snd_com0.pac", "se\\snd_com0.pac"},
    {"snd_com0a.pac", "se\\snd_com0a.pac"},
    {"snd_sty02.pac", "se\\snd_sty02.pac"},
    {"snd_sty03.pac", "se\\snd_sty03.pac"},
    {"snd_sty04.pac", "se\\snd_sty04.pac"},
    {"snd_sty05.pac", "se\\snd_sty05.pac"},
    {"snd_sty06.pac", "se\\snd_sty06.pac"},
    {"snd_wp00b.pac", "se\\snd_wp00b.pac"},
    {"snd_wp01b.pac", "se\\snd_wp01b.pac"},
    {"snd_wp02b.pac", "se\\snd_wp02b.pac"},
    {"snd_wp03b.pac", "se\\snd_wp03b.pac"},
    {"snd_wp04b.pac", "se\\snd_wp04b.pac"},
    {"snd_wp05b.pac", "se\\snd_wp05b.pac"},
    {"snd_wp06b.pac", "se\\snd_wp06b.pac"},
    {"snd_wp07b.pac", "se\\snd_wp07b.pac"},
    {"snd_wp08b.pac", "se\\snd_wp08b.pac"},
    {"snd_wp09b.pac", "se\\snd_wp09b.pac"},
    {"pl001.pac", "obj\\pl001.pac"},
    {"pl001_00_0.pac", "motion\\pl001\\pl001_00_0.pac"},
    {"pl001_00_1.pac", "motion\\pl001\\pl001_00_1.pac"},
    {"pl001_00_2.pac", "motion\\pl001\\pl001_00_2.pac"},
    {"pl001_00_31.pac", "motion\\pl001\\pl001_00_31.pac"},
    {"plwp_vergilsword.pac", "obj\\plwp_vergilsword.pac"},
    {"pl002.pac", "obj\\pl002.pac"},
    {"pl002_00_0.pac", "motion\\pl002\\pl002_00_0.pac"},
    {"pl002_00_1.pac", "motion\\pl002\\pl002_00_1.pac"},
    {"pl002_00_2.pac", "motion\\pl002\\pl002_00_2.pac"},
    {"pl021.pac", "obj\\pl021.pac"},
    {"pl023.pac", "obj\\pl023.pac"},
    {"pl026.pac", "obj\\pl026.pac"},
    {"pl010.pac", "obj\\pl010.pac"},
    {"pl014.pac", "obj\\pl014.pac"},
    {"pl025.pac", "obj\\pl025.pac"},
    {"pl021_00_0.pac", "motion\\pl021\\pl021_00_0.pac"},
    {"pl021_00_1.pac", "motion\\pl021\\pl021_00_1.pac"},
    {"pl021_00_2.pac", "motion\\pl021\\pl021_00_2.pac"},
    {"pl021_00_3.pac", "motion\\pl021\\pl021_00_3.pac"},
    {"pl021_00_4.pac", "motion\\pl021\\pl021_00_4.pac"},
    {"pl021_00_5.pac", "motion\\pl021\\pl021_00_5.pac"},
    {"pl021_00_6.pac", "motion\\pl021\\pl021_00_6.pac"},
    {"pl021_00_7.pac", "motion\\pl021\\pl021_00_7.pac"},
    {"pl021_00_8.pac", "motion\\pl021\\pl021_00_8.pac"},
    {"pl021_00_9.pac", "motion\\pl021\\pl021_00_9.pac"},
    {"plwp_newvergilsword.pac", "obj\\plwp_newvergilsword.pac"},
    {"plwp_newvergilfight.pac", "obj\\plwp_newvergilfight.pac"},
    {"plwp_forceedge.pac", "obj\\plwp_forceedge.pac"},
    {"plwp_nerosword.pac", "obj\\plwp_nerosword.pac"},
    {"snd_com3.pac", "se\\snd_com3.pac"},
    {"snd_com3a.pac", "se\\snd_com3a.pac"},
    {"snd_sty07.pac", "se\\snd_sty07.pac"},
    {"snd_sty08.pac", "se\\snd_sty08.pac"},
    {"snd_wp11a.pac", "se\\snd_wp11a.pac"},
    {"snd_wp11b.pac", "se\\snd_wp11b.pac"},
    {"snd_wp12a.pac", "se\\snd_wp12a.pac"},
    {"snd_wp12b.pac", "se\\snd_wp12b.pac"},
    {"snd_wp13a.pac", "se\\snd_wp13a.pac"},
    {"snd_wp13b.pac", "se\\snd_wp13b.pac"},
    {"em000.pac", "obj\\em000.pac"},
    {"em006.pac", "obj\\em006.pac"},
    {"em007.pac", "obj\\em007.pac"},
    {"em008.pac", "obj\\em008.pac"},
    {"em010.pac", "obj\\em010.pac"},
    {"em011.pac", "obj\\em011.pac"},
    {"em012.pac", "obj\\em012.pac"},
    {"em013.pac", "obj\\em013.pac"},
    {"em014.pac", "obj\\em014.pac"},
    {"em016.pac", "obj\\em016.pac"},
    {"em017.pac", "obj\\em017.pac"},
    {"em021.pac", "obj\\em021.pac"},
    {"em023.pac", "obj\\em023.pac"},
    {"em025.pac", "obj\\em025.pac"},
    {"em026.pac", "obj\\em026.pac"},
    {"em027.pac", "obj\\em027.pac"},
    {"em028.pac", "obj\\em028.pac"},
    {"em029.pac", "obj\\em029.pac"},
    {"em030.pac", "obj\\em030.pac"},
    {"em031.pac", "obj\\em031.pac"},
    {"em032.pac", "obj\\em032.pac"},
    {"em034.pac", "obj\\em034.pac"},
    {"em035.pac", "obj\\em035.pac"},
    {"em037.pac", "obj\\em037.pac"},
    {"snd_em00a.pac", "se\\snd_em00a.pac"},
    {"snd_em00b.pac", "se\\snd_em00b.pac"},
    {"snd_em06.pac", "se\\snd_em06.pac"},
    {"snd_em07.pac", "se\\snd_em07.pac"},
    {"snd_em08.pac", "se\\snd_em08.pac"},
    {"snd_em10.pac", "se\\snd_em10.pac"},
    {"snd_em11.pac", "se\\snd_em11.pac"},
    {"snd_em12.pac", "se\\snd_em12.pac"},
    {"snd_em13.pac", "se\\snd_em13.pac"},
    {"snd_em14.pac", "se\\snd_em14.pac"},
    {"snd_em16.pac", "se\\snd_em16.pac"},
    {"snd_em17.pac", "se\\snd_em17.pac"},
    {"snd_em21.pac", "se\\snd_em21.pac"},
    {"snd_em23.pac", "se\\snd_em23.pac"},
    {"snd_em25.pac", "se\\snd_em25.pac"},
    {"snd_em26.pac", "se\\snd_em26.pac"},
    {"snd_em27.pac", "se\\snd_em27.pac"},
    {"snd_em28.pac", "se\\snd_em28.pac"},
    {"snd_em29.pac", "se\\snd_em29.pac"},
    {"snd_em30.pac", "se\\snd_em30.pac"},
    {"snd_em31.pac", "se\\snd_em31.pac"},
    {"snd_em32.pac", "se\\snd_em32.pac"},
    {"snd_em34.pac", "se\\snd_em34.pac"},
    {"snd_em35.pac", "se\\snd_em35.pac"},
    {"snd_em37.pac", "se\\snd_em37.pac"},
    {"snd_emsr.pac", "se\\snd_emsr.pac"},
    {"snd_stay.pac", "se\\snd_stay.pac"},
    {"id100.pac", "id\\id100\\id100.pac"},
    {"id100V.pac", "id\\id100\\id100V.pac"},
};

static_assert(countof(cacheFileHelpers) == CACHE_FILE_COUNT);

// $CacheFileEnd

#pragma endregion

#pragma region constexpr

constexpr uint16 costumeFileIdsDante[COSTUME::MAX_DANTE] = {
    pl000,
    pl011,
    pl013,
    pl015,
    pl016,
    pl018,
    pl013,
    pl018,
};

constexpr uint16 costumeFileIdsBob[COSTUME::MAX_BOB] = {
    pl001,
};

constexpr uint16 costumeFileIdsLady[COSTUME::MAX_LADY] = {
    pl002,
    em034,
};

constexpr uint16 costumeFileIdsVergil[COSTUME::MAX_VERGIL] = {
    pl021,
    pl023,
    pl021,
    pl026,
    pl026,
};

constexpr uint8 costumeCounts[CHARACTER::MAX] = {
    COSTUME::MAX_DANTE,
    COSTUME::MAX_BOB,
    COSTUME::MAX_LADY,
    COSTUME::MAX_VERGIL,
};

constexpr uint16 devilFileIdsDante[6] = {
    pl005,
    pl006,
    pl007,
    pl008,
    pl009,
    pl017,
};

constexpr uint8 weaponDevilIds[WEAPON::MAX] = {
    DEVIL::REBELLION,
    DEVIL::CERBERUS,
    DEVIL::AGNI_RUDRA,
    DEVIL::NEVAN,
    DEVIL::BEOWULF,
    0,
    0,
    0,
    0,
    0,
    0,
    DEVIL::YAMATO,
    DEVIL::BEOWULF,
    DEVIL::YAMATO,
    DEVIL::YAMATO,
};

constexpr uint32 hudTopOffs[] = {
    0x700,
    0xE80,
    0x1600,
    0x1D80,
    0x2500,
    0x2C80,
    0x3400,
    0x3B80,
    0x4300,
    0x4A80,
    0x5200,
    0x5980,
    0x6100,
};

constexpr uint32 hudBottomOffs[] = {
    0x880,
    0x1000,
    0x1780,
    0x1F00,
};

constexpr uint32 itemVitalStarSmallPrices[] = {
    500,
    750,
    1200,
    1800,
    2500,
    3500,
    5000,
};

constexpr uint32 itemVitalStarLargePrices[] = {
    2000,
    3000,
    4500,
    6000,
    7500,
    10000,
};

constexpr uint32 itemDevilStarPrices[] = {
    3000,
    5000,
    7000,
    9000,
    10000,
};

constexpr uint32 itemHolyWaterPrices[] = {
    10000,
    15000,
    20000,
    25000,
    30000,
};

constexpr uint32 itemBlueOrbPrices[] = {
    5000,
    10000,
    15000,
    20000,
    30000,
    50000,
};

constexpr uint32 itemPurpleOrbPrices[] = {
    3000,
    5000,
    7000,
    9000,
    10000,
    20000,
    30000,
};

constexpr uint32 itemGoldOrbPrices[] = {
    10000,
    15000,
    20000,
};

constexpr uint32 itemYellowOrbPrices[] = {
    1000,
    1500,
    2000,
    3000,
};

constexpr uint32 motionArchivesOffs[] = {
    0x698,  // Damned Chessmen Pawn, Knight, Bishop, Rook, Queen, King
    0x6C0,  // Blood-Goyle
    0x6D0,  // Pride, Gluttony, Lust, Sloth, Wrath, Envy
    0x780,  // Soul Eater
    0xA58,  // Enigma
    0xA98,  // Doppelganger
    0x1130, // Geryon
    0x1158, // Agni & Rudra
    0x14F0, // The Fallen
    0x1B48, // Arkham
    0x2160, // Dullahan
    0x23C0, // Jester
    0x2C20, // Arachne
    0x2E18, // Nevan
    0x38A0, // Player Actor
    0x3940, // Greed, Abyss
    0x4020, // Beowulf
    0x49C8, // Hell Vanguard
    0x5410, // Lady
    0xD7B0, // Cerberus
    0xE7D0, // Vergil
};

// $ItemStart
// For use within sessionData.itemcounts and missionData.itemCounts
namespace ITEM {
enum {
    UNKNOWN_0,
    UNKNOWN_1,
    UNKNOWN_2,
    UNKNOWN_3,
    UNKNOWN_4,
    GOLD_ORB,
    YELLOW_ORB,
    BLUE_ORB,
    PURPLE_ORB,
    BLUE_ORB_FRAGMENT,
    UNKNOWN_5,
    UNKNOWN_6,
    UNKNOWN_7,
    UNKNOWN_8,
    UNKNOWN_9,
    UNKNOWN_10,
    VITAL_STAR_LARGE,
    VITAL_STAR_SMALL,
    DEVIL_STAR,
    HOLY_WATER,
    UNKNOWN_11,
    UNKNOWN_12,
    UNKNOWN_13,
    CERBERUS,
    AGNI_RUDRA,
    UNKNOWN_16,
    NEVAN,
    BEOWULF,
    UNKNOWN_19,
    SHOTGUN,
    ARTEMIS,
    SPIRAL,
    UNKNOWN_23,
    KALINA_ANN,
    UNKNOWN_25,
    UNKNOWN_26,
    ASTRONOMICAL_BOARD,
    VAJURA,
    UNKNOWN_27,
    SOUL_OF_STEEL,
    ESSENCE_OF_FIGHTING,
    ESSENCE_OF_TECHNIQUE,
    ESSENCE_OF_INTELLIGENCE,
    ORIHALCON_FRAGMENT,
    SIRENS_SHRIEK,
    CRYSTAL_SKULL,
    IGNIS_FATUUS,
    AMBROSIA,
    STONE_MASK,
    NEO_GENERATOR,
    HAYWIRE_NEO_GENERATOR,
    ORIHALCON,
    ORIHALCON_FRAGMENT_RIGHT,
    ORIHALCON_FRAGMENT_BOTTOM,
    ORIHALCON_FRAGMENT_LEFT,
    GOLDEN_SUN,
    ONYX_MOONSHARD,
    SAMSARA,
    UNKNOWN_28,
    UNKNOWN_29,
    UNKNOWN_30,
    UNKNOWN_31,
    COUNT,
};
};

extern const char* itemNames[ITEM::COUNT];

// For use within sessionData.weaponStyleUnlocks
namespace WEAPONANDSTYLEUNLOCKS {
	enum {
		UNKNOWN_0,
        CERBERUS,
        AGNI_RUDRA,
        UNKNOWN_1, 
        NEVAN,
        BEOWULF,
        UNKNOWN_2,
        SHOTGUN,
        ARTEMIS,
        SPIRAL,
        UNKNOWN_3,
        KALINA_ANN,
        QUICKSILVER,
        DOPPELGANGER,
		COUNT,
	};
};

extern const char* weaponStyleUnlocksNames[WEAPONANDSTYLEUNLOCKS::COUNT];

namespace BUY {
enum {
    VITAL_STAR_SMALL,
    VITAL_STAR_LARGE,
    DEVIL_STAR,
    HOLY_WATER,
    BLUE_ORB,
    PURPLE_ORB,
    GOLD_ORB,
    YELLOW_ORB,
    COUNT,
};
};

extern const char* buyNames[BUY::COUNT];

// $ItemEnd

// $EnemyStart

namespace ENEMY {
enum {
    PRIDE_1,
    PRIDE_2,
    PRIDE_3,
    PRIDE_4,
    GLUTTONY_1,
    GLUTTONY_2,
    GLUTTONY_3,
    GLUTTONY_4,
    LUST_1,
    LUST_2,
    LUST_3,
    LUST_4,
    SLOTH_1,
    SLOTH_2,
    SLOTH_3,
    SLOTH_4,
    WRATH_1,
    WRATH_2,
    WRATH_3,
    WRATH_4,
    GREED_1,
    GREED_2,
    GREED_3,
    GREED_4,
    ABYSS,
    ENVY,
    HELL_VANGUARD,
    UNKNOWN_0,
    ARACHNE,
    THE_FALLEN,
    DULLAHAN,
    ENIGMA,
    BLOOD_GOYLE,
    UNKNOWN_1,
    SOUL_EATER,
    DAMNED_CHESSMEN_PAWN,
    DAMNED_CHESSMEN_KNIGHT,
    DAMNED_CHESSMEN_BISHOP,
    DAMNED_CHESSMEN_ROOK,
    DAMNED_CHESSMEN_QUEEN,
    DAMNED_CHESSMEN_KING,
    GIGAPEDE,
    UNKNOWN_2,
    CERBERUS,
    AGNI_RUDRA_ALL,
    AGNI_RUDRA,
    AGNI_RUDRA_BLACK,
    AGNI_RUDRA_RED,
    AGNI_RUDRA_BLUE,
    NEVAN,
    GERYON,
    BEOWULF,
    DOPPELGANGER,
    ARKHAM,
    ARKHAM_LEECHES,
    LADY,
    UNKNOWN_4,
    UNKNOWN_5,
    VERGIL,
    UNKNOWN_6,
    LEVIATHAN_HEART,
    LEVIATHAN_OTHER,
    JESTER,
    UNKNOWN_7,
    COUNT,
};
};

extern const char* enemyNames[ENEMY::COUNT];

constexpr uint8 enemyHelperIndices[] = {
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    0,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    0,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_GIGAPEDE,
    0,
    HELPER_ENEMY_CERBERUS,
    HELPER_ENEMY_AGNI_RUDRA,
    HELPER_ENEMY_AGNI_RUDRA,
    HELPER_ENEMY_AGNI_RUDRA,
    HELPER_ENEMY_AGNI_RUDRA,
    HELPER_ENEMY_AGNI_RUDRA,
    HELPER_ENEMY_NEVAN,
    HELPER_ENEMY_GERYON,
    HELPER_ENEMY_BEOWULF,
    HELPER_ENEMY_DOPPELGANGER,
    HELPER_ENEMY_ARKHAM,
    0,
    HELPER_ENEMY_LADY,
    0,
    0,
    HELPER_ENEMY_VERGIL,
    0,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_LESSER_ENEMIES,
    HELPER_ENEMY_JESTER,
    0,
};

// $EnemyEnd

static_assert(ENEMY::LADY == 55);
static_assert(ENEMY::VERGIL == 58);
static_assert(ENEMY::COUNT == 64);
static_assert(countof(enemyHelperIndices) == ENEMY::COUNT);

enum {
    ENEMY_FILE_DATA_EM000,
    ENEMY_FILE_DATA_EM006,
    ENEMY_FILE_DATA_EM007,
    ENEMY_FILE_DATA_EM008,
    ENEMY_FILE_DATA_EM010,
    ENEMY_FILE_DATA_EM011,
    ENEMY_FILE_DATA_EM012,
    ENEMY_FILE_DATA_EM013,
    ENEMY_FILE_DATA_EM014,
    ENEMY_FILE_DATA_EM016,
    ENEMY_FILE_DATA_EM017,
    ENEMY_FILE_DATA_EM021,
    ENEMY_FILE_DATA_EM023,
    ENEMY_FILE_DATA_EM025,
    ENEMY_FILE_DATA_EM026,
    ENEMY_FILE_DATA_EM027,
    ENEMY_FILE_DATA_EM028,
    ENEMY_FILE_DATA_EM029,
    ENEMY_FILE_DATA_EM030,
    ENEMY_FILE_DATA_EM031,
    ENEMY_FILE_DATA_EM032,
    ENEMY_FILE_DATA_EM034,
    ENEMY_FILE_DATA_EM035,
    ENEMY_FILE_DATA_EM037,
    ENEMY_FILE_DATA_COUNT,
};

enum {
    ENEMY_FILE_SET_EM000,
    ENEMY_FILE_SET_EM006,
    ENEMY_FILE_SET_EM007,
    ENEMY_FILE_SET_EM008,
    ENEMY_FILE_SET_EM000_2,
    ENEMY_FILE_SET_EM010,
    ENEMY_FILE_SET_EM011,
    ENEMY_FILE_SET_EM012,
    ENEMY_FILE_SET_EM013,
    ENEMY_FILE_SET_EM014,
    ENEMY_FILE_SET_EM000_3,
    ENEMY_FILE_SET_EM016,
    ENEMY_FILE_SET_EM017,
    ENEMY_FILE_SET_EM021,
    ENEMY_FILE_SET_EM023,
    ENEMY_FILE_SET_EM000_4,
    ENEMY_FILE_SET_EM025,
    ENEMY_FILE_SET_EM026,
    ENEMY_FILE_SET_EM026_2,
    ENEMY_FILE_SET_EM028,
    ENEMY_FILE_SET_EM029,
    ENEMY_FILE_SET_EM030,
    ENEMY_FILE_SET_EM031,
    ENEMY_FILE_SET_EM032,
    ENEMY_FILE_SET_EM032_2,
    ENEMY_FILE_SET_EM034,
    ENEMY_FILE_SET_EM035,
    ENEMY_FILE_SET_EM037,
    ENEMY_FILE_SET_EM000_5,
    ENEMY_FILE_SET_EM000_6,
    ENEMY_FILE_SET_COUNT,
};

#pragma endregion

#pragma region Structs

#define _(size)                                     \
    struct {                                        \
        byte8 Prep_Merge(padding_, __LINE__)[size]; \
    }

#pragma pack(push, 1)

IntroduceSizeStruct(32);
IntroduceSizeStruct(112);
IntroduceSizeStruct(192);
IntroduceSizeStruct(240);
IntroduceSizeStruct(288);
IntroduceSizeStruct(768);


// $BloodyPalaceDataStart

struct BloodyPalaceData {
    _(2084);
    uint16 level;     // 0x824
    uint16 lastLevel; // 0x826
};

static_assert(offsetof(BloodyPalaceData, level) == 0x824);
static_assert(offsetof(BloodyPalaceData, lastLevel) == 0x826);

static_assert(sizeof(BloodyPalaceData) == 2088);

// $BloodyPalaceDataEnd

// $EventDataStart

constexpr size_t ROOMS_COUNT = 189;
extern const char* roomNames[ROOMS_COUNT];
extern const uint16 roomsMap[ROOMS_COUNT];
extern const uint32 roomsMapu32[ROOMS_COUNT];

struct EventData {
    _(24);
    uint32 room;       // 0x18
    uint32 position;   // 0x1C
    uint32 event;      // 0x20
    uint32 subevent;   // 0x24
    uint32 screen;     // 0x28
    uint32 nextScreen; // 0x2C
};

using CSceneGameMain = EventData;

static_assert(offsetof(EventData, room) == 0x18);
static_assert(offsetof(EventData, position) == 0x1C);
static_assert(offsetof(EventData, event) == 0x20);
static_assert(offsetof(EventData, subevent) == 0x24);
static_assert(offsetof(EventData, screen) == 0x28);
static_assert(offsetof(EventData, nextScreen) == 0x2C);

static_assert(sizeof(EventData) == 48);

// $EventDataEnd

// $GameFontObjectStart

// dmc3.exe+0xCAC970, the text shader used by FontPrintf_sub_1402EB1F0.
struct GameFontObject {
    _(1);
    uint8 drawEnabled; // 0x01 set while glyphs are being emitted
    uint8 measureOnly; // 0x02 set while only measuring, no glyphs drawn
    _(1);
    uint8 fontType;    // 0x04 8 = the taller font, glyph height comes out at 12/10
    _(0x8F);
    int32 sizeX;       // 0x94
    int32 sizeY;       // 0x98
    uint8 altSize;     // 0x9C non zero uses altSizeX/altSizeY
    _(3);
    int32 altSizeX;    // 0xA0
    int32 altSizeY;    // 0xA4
    int32 penX;        // 0xA8 advances as glyphs are emitted
    int32 penY;        // 0xAC
};

static_assert(offsetof(GameFontObject, drawEnabled) == 0x01);
static_assert(offsetof(GameFontObject, measureOnly) == 0x02);
static_assert(offsetof(GameFontObject, fontType) == 0x04);
static_assert(offsetof(GameFontObject, sizeX) == 0x94);
static_assert(offsetof(GameFontObject, sizeY) == 0x98);
static_assert(offsetof(GameFontObject, altSize) == 0x9C);
static_assert(offsetof(GameFontObject, altSizeX) == 0xA0);
static_assert(offsetof(GameFontObject, altSizeY) == 0xA4);
static_assert(offsetof(GameFontObject, penX) == 0xA8);
static_assert(offsetof(GameFontObject, penY) == 0xAC);

static_assert(sizeof(GameFontObject) == 0xB0);

// $GameFontObjectEnd

// $MenuHitRectStart

// Frame-pixel hit rect for the menu mouse tables, one index per row.
struct MenuHitRect {
    int16 x;
    int16 y;
    int16 w;
    int16 h;
};

static_assert(offsetof(MenuHitRect, x) == 0x00);
static_assert(offsetof(MenuHitRect, y) == 0x02);
static_assert(offsetof(MenuHitRect, w) == 0x04);
static_assert(offsetof(MenuHitRect, h) == 0x06);

static_assert(sizeof(MenuHitRect) == 8);

// $MenuHitRectEnd

// $MeshDrawPacketStart

// One display list mesh packet, the draw DrawMeshPacket_sub_140044310 submits.
struct MeshDrawPacket {
    void* indices;       // 0x00
    void* positions;     // 0x08 stream 0
    void* stream2;       // 0x10
    void* stream8;       // 0x18
    void* blendIndices;  // 0x20 stream 7
    void* colours;       // 0x28
    void* vertexFlags;   // 0x30 u16 per vertex
    uint32 flags;        // 0x38
    _(4);                // 0x3C
    uint32 topology;     // 0x40
    uint32 indexCount;   // 0x44
    uint32 vertexCount;  // 0x48
    _(4);                // 0x4C
    void* colourPacket;  // 0x50
};

static_assert(offsetof(MeshDrawPacket, indices) == 0x00);
static_assert(offsetof(MeshDrawPacket, positions) == 0x08);
static_assert(offsetof(MeshDrawPacket, stream2) == 0x10);
static_assert(offsetof(MeshDrawPacket, stream8) == 0x18);
static_assert(offsetof(MeshDrawPacket, blendIndices) == 0x20);
static_assert(offsetof(MeshDrawPacket, colours) == 0x28);
static_assert(offsetof(MeshDrawPacket, vertexFlags) == 0x30);
static_assert(offsetof(MeshDrawPacket, flags) == 0x38);
static_assert(offsetof(MeshDrawPacket, topology) == 0x40);
static_assert(offsetof(MeshDrawPacket, indexCount) == 0x44);
static_assert(offsetof(MeshDrawPacket, vertexCount) == 0x48);
static_assert(offsetof(MeshDrawPacket, colourPacket) == 0x50);

static_assert(sizeof(MeshDrawPacket) == 0x58);

// $MeshDrawPacketEnd

// $CDrawMeshHeaderStart

// Head of one mesh in the model mesh array (stride 0x380, or 0x3C0 with the large flag).
struct CDrawMeshHeader {
    uint32 flags;       // 0x00 bit0 used, bit1 shown
    _(0x4C);            // 0x04
    void* cmdPacket[2]; // 0x50
    void* cmdTail[2];   // 0x60
};

static_assert(offsetof(CDrawMeshHeader, flags) == 0x00);
static_assert(offsetof(CDrawMeshHeader, cmdPacket) == 0x50);
static_assert(offsetof(CDrawMeshHeader, cmdTail) == 0x60);

// $CDrawMeshHeaderEnd

// $DmaTagStart

// PS2 DMA tag, as walked by ExecuteDisplayList_sub_140029880.
struct DmaTag {
    uint32 qwcId; // low 16 bits qwc, bits 28..30 id
    uint32 addr;  // offset from GlobalRenderTable_qword_1405D9EA8, odd means null
    uint32 vif[2];
};

static_assert(offsetof(DmaTag, qwcId) == 0x00);
static_assert(offsetof(DmaTag, addr) == 0x04);
static_assert(offsetof(DmaTag, vif) == 0x08);

static_assert(sizeof(DmaTag) == 0x10);

// $DmaTagEnd

// $CMcAppliStart

// Global CMcAppli at dmc3.exe+0xCF3310, the memory card save/load screen state.
struct CMcAppli {
    _(0x08);
    uint32 flags;      // 0x08 0x10000000 = the slot list is taking input
    int32 yesNo;       // 0x0C
    int32 messageId;   // 0x10
    int32 choice;      // 0x14
    int32 slot;        // 0x18 0..9 with wrap
    _(0x25C);
    uint8 slotHasData; // 0x278 recomputed by sub_14032AB60 every frame
    _(0x07);
    uint32 step;       // 0x280
    _(0xBC);
};

static_assert(offsetof(CMcAppli, flags) == 0x08);
static_assert(offsetof(CMcAppli, yesNo) == 0x0C);
static_assert(offsetof(CMcAppli, messageId) == 0x10);
static_assert(offsetof(CMcAppli, choice) == 0x14);
static_assert(offsetof(CMcAppli, slot) == 0x18);
static_assert(offsetof(CMcAppli, slotHasData) == 0x278);
static_assert(offsetof(CMcAppli, step) == 0x280);

static_assert(sizeof(CMcAppli) == 0x340);

// $CMcAppliEnd

// DMC3::PCFullMotionVideo (vtable 0x1403713B8), the .wmv cutscene player.
struct PCFullMotionVideo {
    _(0x274);
    bool paused;           // 0x274
    bool stopped;          // 0x275
    bool finished;         // 0x276 GetState reports 4 (done) once set and Update stops touching the video
    _(0x21);
    void* xaudio2;         // 0x298 IXAudio2 (2.7)
    void* masteringVoice;  // 0x2A0
    void* sourceVoice;     // 0x2A8
    _(0x08);
    void* bufferEndEvent;  // 0x2B8 worker sleeps on this between audio cycles
    _(0xC0);
    uint32 audioPending;   // 0x380 VideoUpdate re-runs VideoAudioInit_sub_14003C7E0 while non zero
};

static_assert(offsetof(PCFullMotionVideo, paused) == 0x274);
static_assert(offsetof(PCFullMotionVideo, finished) == 0x276);
static_assert(offsetof(PCFullMotionVideo, xaudio2) == 0x298);
static_assert(offsetof(PCFullMotionVideo, masteringVoice) == 0x2A0);
static_assert(offsetof(PCFullMotionVideo, sourceVoice) == 0x2A8);
static_assert(offsetof(PCFullMotionVideo, bufferEndEvent) == 0x2B8);
static_assert(offsetof(PCFullMotionVideo, audioPending) == 0x380);

// $NextEventDataStart

struct NextEventData {
    _(356);
    uint16 room;     // 0x164
    uint16 position; // 0x166
};

static_assert(offsetof(NextEventData, room) == 0x164);
static_assert(offsetof(NextEventData, position) == 0x166);

static_assert(sizeof(NextEventData) == 360);

// $NextEventDataEnd

// @Todo: Update names.
// $SessionDataStart

struct SessionData {
    uint32 mission; // 0
    _(4);
    uint32 room; // 0x8
    uint32 difficultyMode;     // 0xC
    bool oneHitKill; // 0x10
    _(1);
    bool enableTutorial; // 0x12
    bool useGoldOrb;     // 0x13
    uint8 character;     // 0x14
    _(7);
    bool bloodyPalace; // 0x1C
    _(15);
    uint32 redOrbs;       // 0x2C
    uint8 itemCounts[20]; // 0x30
    _(2);
    bool weaponAndStyleUnlocks[14]; // 0x46 // For weapons and quicksilverStyle/doppelganger
    _(48);
    uint8 weapons[8]; // 0x84
    _(20);
    uint32 rangedWeaponLevels[5]; // 0xA0
    _(20);
    uint32 meleeWeaponIndex;  // 0xC8
    uint32 rangedWeaponIndex; // 0xCC
    uint8 costume;            // 0xD0
    bool unlockDevilTrigger;  // 0xD1
    _(2);
    float hitPoints;         // 0xD4
    float magicPoints;       // 0xD8
    uint32 style;            // 0xDC
    uint32 styleLevels[6];   // 0xE0
    float styleExpPoints[6]; // 0xF8
    byte32 expertise[8];     // 0x110
};

static_assert(offsetof(SessionData, mission) == 0);
static_assert(offsetof(SessionData, room) == 0x8);
static_assert(offsetof(SessionData, difficultyMode) == 0xC);
static_assert(offsetof(SessionData, oneHitKill) == 0x10);
static_assert(offsetof(SessionData, enableTutorial) == 0x12);
static_assert(offsetof(SessionData, useGoldOrb) == 0x13);
static_assert(offsetof(SessionData, character) == 0x14);
static_assert(offsetof(SessionData, bloodyPalace) == 0x1C);
static_assert(offsetof(SessionData, redOrbs) == 0x2C);
static_assert(offsetof(SessionData, itemCounts) == 0x30);
static_assert(offsetof(SessionData, weaponAndStyleUnlocks) == 0x46);
static_assert(offsetof(SessionData, weapons) == 0x84);
static_assert(offsetof(SessionData, rangedWeaponLevels) == 0xA0);
static_assert(offsetof(SessionData, meleeWeaponIndex) == 0xC8);
static_assert(offsetof(SessionData, rangedWeaponIndex) == 0xCC);
static_assert(offsetof(SessionData, costume) == 0xD0);
static_assert(offsetof(SessionData, unlockDevilTrigger) == 0xD1);
static_assert(offsetof(SessionData, hitPoints) == 0xD4);
static_assert(offsetof(SessionData, magicPoints) == 0xD8);
static_assert(offsetof(SessionData, style) == 0xDC);
static_assert(offsetof(SessionData, styleLevels) == 0xE0);
static_assert(offsetof(SessionData, styleExpPoints) == 0xF8);
static_assert(offsetof(SessionData, expertise) == 0x110);

static_assert(sizeof(SessionData) == 304);

// $SessionDataEnd

// $MissionDataStart

struct MissionData {
	_(8);
    uintptr_t CEventMissionAddr; // 0x8
    _(40);
    uint32 redOrbs;       // 0x38
    uint8 itemCounts[62]; // 0x3C
    uint8 buyCounts[8];   // 0x7A
    _(38);
    uint32 frameCount;    // 0xA8
    uint32 damage;        // 0xAC
    uint32 orbsCollected; // 0xB0
    uint32 itemsUsed;     // 0xB4
    uint32 killCount;     // 0xB8
    _(4);
};

using CGameW = MissionData;

static_assert(offsetof(MissionData, CEventMissionAddr) == 0x8);
static_assert(offsetof(MissionData, redOrbs) == 0x38);
static_assert(offsetof(MissionData, itemCounts) == 0x3C);
static_assert(offsetof(MissionData, buyCounts) == 0x7A);
static_assert(offsetof(MissionData, frameCount) == 0xA8);
static_assert(offsetof(MissionData, damage) == 0xAC);
static_assert(offsetof(MissionData, orbsCollected) == 0xB0);
static_assert(offsetof(MissionData, itemsUsed) == 0xB4);
static_assert(offsetof(MissionData, killCount) == 0xB8);

static_assert(sizeof(MissionData) == 192);

// $MissionDataEnd

// Entry in a room cfg ITM block, also what CItemKey_Create_sub_1401B55E0 copies into obj+0x60
struct ItemPlacementEntry {
    uint8 itemId; // 0
    _(3);
    float x; // 4
    float y; // 8
    float z; // 0xC
    float rotY; // 0x10, degrees
};

static_assert(offsetof(ItemPlacementEntry, itemId) == 0);
static_assert(offsetof(ItemPlacementEntry, x) == 4);
static_assert(offsetof(ItemPlacementEntry, y) == 8);
static_assert(offsetof(ItemPlacementEntry, z) == 0xC);
static_assert(offsetof(ItemPlacementEntry, rotY) == 0x10);

static_assert(sizeof(ItemPlacementEntry) == 0x14);

// $QueuedMissionActorDataStart

struct QueuedMissionActorData {
    uint8 weapons[5]; // 0
    _(75);
    float hitPoints;         // 0x50
    float magicPoints;       // 0x54
    uint32 style;            // 0x58
    uint32 styleLevels[6];   // 0x5C
    float styleExpPoints[6]; // 0x74
    byte32 expertise[8];     // 0x8C
};

static_assert(offsetof(QueuedMissionActorData, weapons) == 0);
static_assert(offsetof(QueuedMissionActorData, hitPoints) == 0x50);
static_assert(offsetof(QueuedMissionActorData, magicPoints) == 0x54);
static_assert(offsetof(QueuedMissionActorData, style) == 0x58);
static_assert(offsetof(QueuedMissionActorData, styleLevels) == 0x5C);
static_assert(offsetof(QueuedMissionActorData, styleExpPoints) == 0x74);
static_assert(offsetof(QueuedMissionActorData, expertise) == 0x8C);

static_assert(sizeof(QueuedMissionActorData) == 172);

// $QueuedMissionActorDataEnd

// $ActiveMissionActorDataStart

struct ActiveMissionActorData {
    uint8 weapons[5]; // 0
    _(51);
    uint32 style;         // 0x38
    uint32 styleLevel;    // 0x3C
    byte32 expertise[8];  // 0x40
    float styleExpPoints; // 0x60
    float hitPoints;      // 0x64
    float maxHitPoints;   // 0x68
    float magicPoints;    // 0x6C
    float maxMagicPoints; // 0x70
};

static_assert(offsetof(ActiveMissionActorData, weapons) == 0);
static_assert(offsetof(ActiveMissionActorData, style) == 0x38);
static_assert(offsetof(ActiveMissionActorData, styleLevel) == 0x3C);
static_assert(offsetof(ActiveMissionActorData, expertise) == 0x40);
static_assert(offsetof(ActiveMissionActorData, styleExpPoints) == 0x60);
static_assert(offsetof(ActiveMissionActorData, hitPoints) == 0x64);
static_assert(offsetof(ActiveMissionActorData, maxHitPoints) == 0x68);
static_assert(offsetof(ActiveMissionActorData, magicPoints) == 0x6C);
static_assert(offsetof(ActiveMissionActorData, maxMagicPoints) == 0x70);

static_assert(sizeof(ActiveMissionActorData) == 116);

// $ActiveMissionActorDataEnd

struct SavingInGameData {
	_(16396);
	byte32 expertise[8]; // 0x400C
};

static_assert(offsetof(SavingInGameData, expertise) == 0x400C);

// Save payload filled from SessionData by BuildNativeSavePayload_sub_14032B080, same fields at SessionData offset - 0x28
struct NativeSavePayload {
    _(120);
    uint32 rangedWeaponLevels[5]; // 0x78
    _(44);
    uint32 styleLevels[6];   // 0xB8
    float styleExpPoints[6]; // 0xD0
    byte32 expertise[8];     // 0xE8
};

static_assert(offsetof(NativeSavePayload, rangedWeaponLevels) == 0x78);
static_assert(offsetof(NativeSavePayload, styleLevels) == 0xB8);
static_assert(offsetof(NativeSavePayload, styleExpPoints) == 0xD0);
static_assert(offsetof(NativeSavePayload, expertise) == 0xE8);

// $StyleDataStart

struct StyleData {
    uint32 rank; // 0
    float meter; // 4
    _(328);
    float quotient; // 0x150
    float dividend; // 0x154
    float divisor;  // 0x158
    _(4);
};

static_assert(offsetof(StyleData, rank) == 0);
static_assert(offsetof(StyleData, meter) == 4);
static_assert(offsetof(StyleData, quotient) == 0x150);
static_assert(offsetof(StyleData, dividend) == 0x154);
static_assert(offsetof(StyleData, divisor) == 0x158);

static_assert(sizeof(StyleData) == 352);

// $StyleDataEnd

struct Matrix44Ptr {
	float matrix1[16]; //0x00
	float matrix2[16];
	float matrix3[16];
	float matrix4[16];
	float matrix5[16];
	float matrix6[16];
	float matrix7[16];
	float matrix8[16];
	float matrix9[16];
	float matrix10[16];
	float matrix11[16];
	float matrix12[16];
	float matrix13[16];
	float matrix14[16];
	float matrix15[16];
	float matrix16[16];
	float matrix17[16];
	float matrix18[16];
	float matrix19[16];
	float matrix20[16];
	float matrix21[16];
	float matrix22[16];
    float matrix23[16];
};

//static_assert(sizeof(Matrix44Ptr) == 0x40);

// $CollisionDataMetadataStart

struct CollisionDataMetadata {
    uint32 state; // 0x0
    uint8 initialized; // 0x4
    _(7);
    uint32 instanceId; //0xC
    uint32 hitFlags; // 0x10, written by the collision pass: 0x100 = the attack sphere hit an actor, 0x30000 = the stage probe hit the world
    uint32 targetMask; // 0x14, bits 0x40..0x800 pick the six target collision lists
    float radiusCopy; // 0x18
    float radiusScale; // 0x1C
    byte8* sourceMatrixAddr; // 0x20
    _(8);
    float matrix1[16]; // 0x30
    float matrix2[16];
    _(32);
    void* collisionDataAddr; // 0xD0
    _(8);
    vec4 pos2[3];   // 0xE0
    byte8* files[2]; // 0x110
    uint32 mode;     // 0x120
    _(12);
    vec4 hitboxPos;             // 0x130
    float hitboxRadius; // 0x140
    _(444);
    byte8* owner; // 0x300
    _(8);
    byte8* dmgDataAddr; // 0x310
    CollisionDataMetadata* nextAttack; // 0x318
    CollisionDataMetadata* nextHurt; // 0x320
};

static_assert(offsetof(CollisionDataMetadata, state) == 0x0);
static_assert(offsetof(CollisionDataMetadata, initialized) == 0x4);
static_assert(offsetof(CollisionDataMetadata, instanceId) == 0xC);
static_assert(offsetof(CollisionDataMetadata, hitFlags) == 0x10);
static_assert(offsetof(CollisionDataMetadata, targetMask) == 0x14);
static_assert(offsetof(CollisionDataMetadata, radiusCopy) == 0x18);
static_assert(offsetof(CollisionDataMetadata, radiusScale) == 0x1C);
static_assert(offsetof(CollisionDataMetadata, sourceMatrixAddr) == 0x20);
static_assert(offsetof(CollisionDataMetadata, matrix1) == 0x30);
static_assert(offsetof(CollisionDataMetadata, collisionDataAddr) == 0xD0);
static_assert(offsetof(CollisionDataMetadata, pos2) == 0xE0);
static_assert(offsetof(CollisionDataMetadata, files) == 0x110);
static_assert(offsetof(CollisionDataMetadata, mode) == 0x120);
static_assert(offsetof(CollisionDataMetadata, hitboxPos) == 0x130);
static_assert(offsetof(CollisionDataMetadata, hitboxRadius) == 0x140);
static_assert(offsetof(CollisionDataMetadata, owner) == 0x300);
static_assert(offsetof(CollisionDataMetadata, dmgDataAddr) == 0x310);
static_assert(offsetof(CollisionDataMetadata, nextAttack) == 0x318);
static_assert(offsetof(CollisionDataMetadata, nextHurt) == 0x320);


// $CollisionDataMetadataEnd

// $CollisionDataStart

// Entry of a player pac's subfile 6. The u8 index in a motion spawn chunk picks one; shape indexes the 0x50-byte
// records of subfile 7, and bit 0 of mask makes it an attack that gets the selected DamageData.
struct CollisionRecord {
    uint8 mask;   // 0
    uint8 joint;  // 1
    uint16 shape; // 2
};

static_assert(sizeof(CollisionRecord) == 4);
static_assert(offsetof(CollisionRecord, joint) == 1);
static_assert(offsetof(CollisionRecord, shape) == 2);

// One 0x50-byte entry of subfile 7. The record's shape index picks one, the runtime re-reads it every frame.
struct CollisionShape {
    uint32 type;     // 0  2 = sphere, 6 = point + scalar, etc
    _(12);           // 0x4
    float offset[3]; // 0x10 local offset, transformed by the joint the record names
    _(4);            // 0x1C
    float radius;    // 0x20
    _(44);           // 0x24
};

static_assert(sizeof(CollisionShape) == 0x50);
static_assert(offsetof(CollisionShape, type) == 0x0);
static_assert(offsetof(CollisionShape, offset) == 0x10);
static_assert(offsetof(CollisionShape, radius) == 0x20);

struct CollisionData {
    _(4);
    uint32 group; // 4
    _(128);
    CollisionDataMetadata* metadataAddr; // 0x88
    _(120);
    CollisionRecord* recordTable; // 0x108
    byte8* shapeTable;            // 0x110
    byte8* damageTable;           // 0x118, 0x50-byte DamageData entries picked by motion chunk 6/7
    byte8* currentDamage;         // 0x120
    _(8);
    byte8* baseAddr; // 0x130
    _(8);
    byte32 flags; // 0x140
    _(204);
    vec4 data[8]; // 0x210
    _(272);
	byte8* playerBaseAddr; // 0x3A0
};

static_assert(offsetof(CollisionData, group) == 4);
static_assert(offsetof(CollisionData, metadataAddr) == 0x88);
static_assert(offsetof(CollisionData, recordTable) == 0x108);
static_assert(offsetof(CollisionData, shapeTable) == 0x110);
static_assert(offsetof(CollisionData, damageTable) == 0x118);
static_assert(offsetof(CollisionData, currentDamage) == 0x120);
static_assert(offsetof(CollisionData, baseAddr) == 0x130);
static_assert(offsetof(CollisionData, flags) == 0x140);
static_assert(offsetof(CollisionData, data) == 0x210);
static_assert(offsetof(CollisionData, playerBaseAddr) == 0x3A0);

struct CollisionDataActor {
	_(4);
	uint32 group; // 4
	_(6);
	uint16 activeSlots;          // 0xE
	uint16 slotRecord[16];       // 0x10 record index per slot, 0xFFFF = free
	uint8 slotManual[16];        // 0x30 1 = no lifetime countdown
	float slotTimer[16];         // 0x40 lifetime in frames
	_(8);
	union {
		CollisionDataMetadata* metadataAddr; // 0x88
		CollisionDataMetadata* slotMetadata[16];
	};
	CollisionRecord* recordTable; // 0x108
	byte8* shapeTable;            // 0x110
	byte8* damageTable;           // 0x118
	byte8* currentDamage;         // 0x120
	_(8);
	byte8* baseAddr; // 0x130
	_(8);
	byte32 flags; // 0x140
	_(204);
	vec4 data[8]; // 0x210
};

static_assert(offsetof(CollisionDataActor, activeSlots) == 0xE);
static_assert(offsetof(CollisionDataActor, slotRecord) == 0x10);
static_assert(offsetof(CollisionDataActor, slotManual) == 0x30);
static_assert(offsetof(CollisionDataActor, slotTimer) == 0x40);
static_assert(offsetof(CollisionDataActor, metadataAddr) == 0x88);
static_assert(offsetof(CollisionDataActor, slotMetadata) == 0x88);
static_assert(offsetof(CollisionDataActor, recordTable) == 0x108);
static_assert(offsetof(CollisionDataActor, shapeTable) == 0x110);
static_assert(offsetof(CollisionDataActor, damageTable) == 0x118);
static_assert(offsetof(CollisionDataActor, currentDamage) == 0x120);
static_assert(sizeof(CollisionDataActor) == 656);

// $CollisionDataEnd

struct CameraControlMetadata {
	_(1200);
	uintptr_t fixedCameraAddr; // 0x4B0
};  

static_assert(offsetof(CameraControlMetadata, fixedCameraAddr) == 0x4B0);

/// <summary>
/// An ingame data structure that corresponds to a single camera currently loaded in the room.
/// </summary>
struct CameraSwitchData {
    _(1);
    /// <summary>
    /// the type of camera.
    /// offset is 1.
    /// see CAMERA_TYPE for possible values.
    /// </summary>
    uint8 type; // 0x20
    _(30);
};

static_assert(sizeof(CameraSwitchData) == 32);
/// <summary>
/// An ingame data structure that stores references to cameras in the current room.
/// </summary>
struct CameraSwitchArrayData {
    _(152); //0x98
    /// <summary>
    /// an array of CameraSwitchData that stores data about each camera currently in the room.
    /// offset is 0x98. The size of these elements is wider than a standard pointer at 32 bytes.
    /// Thus, element 1 is at switches[4], element 2 is at switches[8], etc.
    /// </summary>
    CameraSwitchData* switches[80];
    _(384); // 0x498
    uintptr_t currentCamera; // 0x498
    uintptr_t playerCamera; // 0x4A0
    _(8777); // 0x26F1
    /// <summary>
    /// the key used to access the camera in switches the game is currently using.
    /// offset is 0x26F1.
    /// When this value is -1 or 255, the game can't find a camera to swap to. 
    /// We can use this to surpress transitions to fixed cameras for the forced TPS camera option.
    /// </summary>
    uint8 currentCamIndex; // 0x26F1
    uint8 prevCamIndex; // 0x26F2
};

const static int value = offsetof(CameraSwitchArrayData, currentCamIndex);
static_assert(offsetof(CameraSwitchArrayData, switches) == 0x98);
static_assert(offsetof(CameraSwitchArrayData, currentCamera) == 0x498);
static_assert(offsetof(CameraSwitchArrayData, playerCamera) == 0x4A0);
static_assert(offsetof(CameraSwitchArrayData, currentCamIndex) == 0x26F1);
static_assert(offsetof(CameraSwitchArrayData, prevCamIndex) == 0x26F2);
// $CameraDataStart

struct CameraData {
    _(32);
    float fov; // 0x20
    float roll; // 0x24
    _(72);
    vec4 data[2]; // 0x70
    uint8 transitionToLockOnCam; // 0x90
    bool holdUntilTargetMoves; // 0x91 camera idles until the target moves away from lastTargetPos
    _(14);
    vec4 lastTargetPos; // 0xA0
    byte8* targetBaseAddr; // 0xB0
    _(8);
    vec4 lockOnTargetPos; // 0xC0 locked target, filled by SelectCameraMode_sub_140056950
    float height;   // 0xD0
    float tilt;     // 0xD4
    float distanceCam; // 0xD8
    _(4);
    float distanceLockOn; // 0xE0
    _(172);
    vec4 camcoords1; //0x190 desired lookat
    vec4 camcoords1b; //0x1A0 desired eye
    vec4 camcoords2; //0x1B0 previous eye
    _(16);
    float orbitYaw; // 0x1D0
    float orbitSpeed; // 0x1D4 right stick turn speed, set per key press (sensitivity patch)
    int8 orbitDirection; // 0x1D8 -1 left, 0 idle, 1 right
    int8 recenterDirection; // 0x1D9 camera-reset swing, same sign convention
    _(2);
    float recenterYaw; // 0x1DC target yaw of the camera-reset swing
    float cameraLag; // 0x1E0
    _(28);
};

static_assert(offsetof(CameraData, fov) == 0x20);
static_assert(offsetof(CameraData, roll) == 0x24);
static_assert(offsetof(CameraData, data) == 0x70);
static_assert(offsetof(CameraData, transitionToLockOnCam) == 0x90);
static_assert(offsetof(CameraData, holdUntilTargetMoves) == 0x91);
static_assert(offsetof(CameraData, lastTargetPos) == 0xA0);
static_assert(offsetof(CameraData, targetBaseAddr) == 0xB0);
static_assert(offsetof(CameraData, lockOnTargetPos) == 0xC0);
static_assert(offsetof(CameraData, height) == 0xD0);
static_assert(offsetof(CameraData, tilt) == 0xD4);
static_assert(offsetof(CameraData, distanceCam) == 0xD8);
static_assert(offsetof(CameraData, distanceLockOn) == 0xE0);
static_assert(offsetof(CameraData, camcoords1) == 0x190);
static_assert(offsetof(CameraData, camcoords1b) == 0x1A0);
static_assert(offsetof(CameraData, camcoords2) == 0x1B0);
static_assert(offsetof(CameraData, orbitYaw) == 0x1D0);
static_assert(offsetof(CameraData, orbitSpeed) == 0x1D4);
static_assert(offsetof(CameraData, orbitDirection) == 0x1D8);
static_assert(offsetof(CameraData, recenterDirection) == 0x1D9);
static_assert(offsetof(CameraData, recenterYaw) == 0x1DC);
static_assert(offsetof(CameraData, cameraLag) == 0x1E0);

static_assert(sizeof(CameraData) == 512);

// $CameraDataEnd

struct NewArchiveMetadata {
    byte8 signature[4];
    uint32 fileCount;
    uint32 fileOffs[1];

    byte8* operator[](uint32 fileIndex) {
        if (fileIndex >= fileCount) {
            return 0;
        }

        auto file = reinterpret_cast<byte8*>(this);

        auto fileOff = fileOffs[fileIndex];

        return (file + fileOff);
    }
};

struct ArchiveMetadata {
    byte8 signature[4];
    uint32 fileCount;
    uint32 fileOffs[1];
};

struct GfxTextureData {
    uint16 type;  // 0
    uint16 _2;    // 2
    uint32 size;  // 4
    byte8* data;  // 8
};

static_assert(offsetof(GfxTextureData, size) == 4);
static_assert(offsetof(GfxTextureData, data) == 8);
static_assert(sizeof(GfxTextureData) == 0x10);

// The HD "tm2" textures are this object followed by the DDS, at +0x70
struct GfxTexture {
    void* vtable;                // 0
    _(8);
    uint16 width;                // 0x10
    uint16 height;               // 0x12
    _(0xC);
    GfxTextureData* textureData; // 0x20
    void* d3dTexture;            // 0x28
    void* shaderResourceView;    // 0x30
    _(0x20);
    uint8 created;               // 0x58
    _(7);
};

static_assert(offsetof(GfxTexture, width) == 0x10);
static_assert(offsetof(GfxTexture, height) == 0x12);
static_assert(offsetof(GfxTexture, textureData) == 0x20);
static_assert(offsetof(GfxTexture, d3dTexture) == 0x28);
static_assert(offsetof(GfxTexture, shaderResourceView) == 0x30);
static_assert(offsetof(GfxTexture, created) == 0x58);
static_assert(sizeof(GfxTexture) == 0x60);

// $FileDataStatusStart

namespace FILE_DATA_STATUS {
enum {
    FREE,
    UNKNOWN_0,
    UNKNOWN_1,
    IN_USE,
};
};

// $FileDataStatusEnd

static_assert(FILE_DATA_STATUS::IN_USE == 3);

// $FileDataTypeDataStart

struct FileDataTypeData {
    _(8);
    const char* typeName; // 8
};

static_assert(offsetof(FileDataTypeData, typeName) == 8);

static_assert(sizeof(FileDataTypeData) == 16);

// $FileDataTypeDataEnd

// $FileDataStart

struct FileData {
    uint32 group;  // 0
    uint32 status; // 4
    _(16);
    FileDataTypeData* typeDataAddr; // 0x18
    byte8* file;                    // 0x20
    _(32);
};

static_assert(offsetof(FileData, group) == 0);
static_assert(offsetof(FileData, status) == 4);
static_assert(offsetof(FileData, typeDataAddr) == 0x18);
static_assert(offsetof(FileData, file) == 0x20);

static_assert(sizeof(FileData) == 72);

// $FileDataEnd

// $FileDataMetadataStart

struct FileDataMetadata {
    void* funcAddrs;        // 0
    void* lastAddr;         // 8
    void* nextAddr;         // 0x10
    FileData* fileDataAddr; // 0x18
    _(4);
    uint32 category;     // 0x24
    uint32 fileSetIndex; // 0x28
    _(4);
};

static_assert(offsetof(FileDataMetadata, funcAddrs) == 0);
static_assert(offsetof(FileDataMetadata, lastAddr) == 8);
static_assert(offsetof(FileDataMetadata, nextAddr) == 0x10);
static_assert(offsetof(FileDataMetadata, fileDataAddr) == 0x18);
static_assert(offsetof(FileDataMetadata, category) == 0x24);
static_assert(offsetof(FileDataMetadata, fileSetIndex) == 0x28);

static_assert(sizeof(FileDataMetadata) == 48);

// $FileDataMetadataEnd

struct RegionData {
    byte8* metadataAddr;
    byte8* dataAddr;
    uint32 capacity;
    uint32 boundary;
    uint32 size;
    uint32 pipe;
    uint32 count;
    _(4);
};

struct PS2_GAMEPAD {
    _(16);
    uint8 vibration[4];
    byte16 buttons[6];
    uint8 rightStickX;
    uint8 rightStickY;
    uint8 leftStickX;
    uint8 leftStickY;
    _(12);
    uint16 rightStickDirection[4];
    uint16 leftStickDirection[4];
    uint16 rightStickDirectionFast[2];
    uint16 leftStickDirectionFast[2];
    uint16 rightStickPosition;
    uint16 leftStickPosition;
    uint16 rightStickDifference;
    uint16 leftStickDifference;
};

struct ENGINE_GAMEPAD {
    byte16 buttons[4];
    uint16 buttonsTimer[2];
    uint16 rightStickDirection[4];
    uint16 rightStickTimer[2];
    int16 rightStickPosition;
    int16 rightStickRadius;
    uint16 leftStickDirection[4];
    uint16 leftStickTimer[2];
    int16 leftStickPosition;
    int16 leftStickRadius;
};

struct ActorEventData {
    uint32 event;
    uint32 lastEvent;
};

struct MotionData {
    uint8 index;
    uint8 group;
};

struct InputData {
    byte8 flags[8];
    float32 value;
};

struct ShadowData {
    _(192);
};

static_assert(sizeof(ShadowData) == 0xC0);

struct PhysicsData {
    _(0x30);
    vec4 bonePosition; // 0x30
    _(0xB0);
};

static_assert(offsetof(PhysicsData, bonePosition) == 0x30);
static_assert(sizeof(PhysicsData) == 0xF0);

struct PhysicsLinkData {
    _(40);
    bool32 enable;
    _(4);
    PhysicsData* physicsData;
    _(72);
    vec4 data[4];
};

static_assert(offsetof(PhysicsLinkData, enable) == 0x28);
static_assert(offsetof(PhysicsLinkData, physicsData) == 0x30);
static_assert(offsetof(PhysicsLinkData, data) == 0x80);
static_assert(sizeof(PhysicsLinkData) == 0xC0);

struct PhysicsMetadata {
    _(256);
    PhysicsLinkData* physicsLinkData;
    vec4* vertices;
    PhysicsData* physicsData;
    _(40);
};

static_assert(offsetof(PhysicsMetadata, physicsLinkData) == 0x100);
static_assert(offsetof(PhysicsMetadata, vertices) == 0x108);
static_assert(offsetof(PhysicsMetadata, physicsData) == 0x110);
static_assert(sizeof(PhysicsMetadata) == 0x140);

struct ModelPartitionData {
    uint8 value;
    _(895);
};

static_assert(sizeof(ModelPartitionData) == 0x380);

// class cDrawReverse
// {
// public:
// 	_(24); //0x0000
// 	uint8_t drawBool; //0x0018
// 	_(495); //0x0019
// 	Matrix44Ptr* bonesMatrixesPtr; //0x0208
// 	_(1384); //0x0210
// 	uint64_t end; //0x0778
// }; //Size: 0x0780
// 
// static_assert(offsetof(cDrawReverse, bonesMatrixesPtr) == 0x208);

struct ModelData {
    _(8);
    byte8** funcAddrs; // 8
    _(8);
    bool visible; // 0x18
    bool physics; // 0x19
    _(358);
    ModelPartitionData* modelPartitionData; // 0x180
    _(128);
    Matrix44Ptr* bonesMatrixesPtr; // 0x208
    _(752);
    struct {
        _(84);
        float duration[2]; // 0x554
        _(56);
        float duration2[2]; // 0x594
        _(244);
        bool init; // 0x690
        _(35);
		float timer[2]; // 0x6B4 //upperBodyFrame and lowerBodyFrame are here
    } Motion;           // 0x500
    _(196);
};

using cDrawReverse = ModelData;

static_assert(offsetof(ModelData, funcAddrs) == 8);
static_assert(offsetof(ModelData, visible) == 0x18);
static_assert(offsetof(ModelData, physics) == 0x19);
static_assert(offsetof(ModelData, modelPartitionData) == 0x180);
static_assert(offsetof(ModelData, bonesMatrixesPtr) == 0x208);
static_assert(offsetof(ModelData, Motion.duration) == 0x554);
static_assert(offsetof(ModelData, Motion.duration2) == 0x594);
static_assert(offsetof(ModelData, Motion.init) == 0x690);
static_assert(offsetof(ModelData, Motion.timer) == 0x6B4);

static_assert(sizeof(ModelData) == 1920);

// The effect state of a CDraw, at ModelData + 0x80 (the block ModelEffect_* in dmc3.exe work on). The colour
// shown is lerp(base colour, target, blend) per channel, stepped by ModelEffect_Tick_sub_1402F6AA0.
struct CDrawEffectBlock {
    byte8 pad_00[0xB0];
    uint8 type;       // 0xB0 0 none, 0xA/0xB flash in, 0x14/0x29 hold, 0x1E/0x28 fade out, 0x32 idle (blend frozen)
    uint8 prevType;   // 0xB1
    uint8 phase;      // 0xB2
    byte8 pad_B3;
    float hold;       // 0xB4
    float step;       // 0xB8 blend change per ModelEffect_Tick call
    float blend;      // 0xBC 0 = base colour, 1.0 = target
    uint32 target[4]; // 0xC0 R, G, B, A as ints
    float holdTimer;  // 0xD0
    byte8 pad_D4[0xC];
    uint32 flags;     // 0xE0 0x10000 = effect active
    byte8 pad_E4[0x14C];
    uint32 color[4];  // 0x230 current R, G, B, A
};

static_assert(offsetof(CDrawEffectBlock, type) == 0xB0);
static_assert(offsetof(CDrawEffectBlock, blend) == 0xBC);
static_assert(offsetof(CDrawEffectBlock, target) == 0xC0);
static_assert(offsetof(CDrawEffectBlock, flags) == 0xE0);
static_assert(offsetof(CDrawEffectBlock, color) == 0x230);

// $BodyPartDataStart

// One motion player (lower / upper body). SetMotion_sub_14005A290 binds a clip, MotionPlayerUpdateFrame_sub_140059AF0 advances it.
struct BodyPartData {
    _(32);
    byte8* chunkArchive;      // 0x20 motion chunk table, u16 offsets by group then index
    byte8* chunkStream;       // 0x28 current chunk, re-parsed by ParseMotionChunks_sub_140058FE0 at chunk ends
    byte8* skeletonTable;     // 0x30 skeleton chunks look their (group, index) up here for the layer / motion id records
    _(24);
    float frame;              // 0x50
    float duration;           // 0x54
    uint32 group;             // 0x58
    uint32 index;             // 0x5C
    uint32 layerId;           // 0x60 chunks only apply when their id byte matches
    _(4);
    byte8** motionArchives;   // 0x68 -> actor motionArchives, re-read on every chunk parse
    ModelData* modelDataAddr; // 0x70
    _(8);
    int16 startFrame;         // 0x80 frame the event list rewinds to
    uint8 blendFlag;          // 0x82 0xFF = chunk default; consumed (reset to 0xFF) by the first skeleton chunk
    uint8 loopMode;           // 0x83 same
    uint8 blendFrames;        // 0x84 same
    _(27);
    byte8** joints;           // 0xA0 joint pointers, a joint's world matrix is at +0x110
    _(10);
    int16 chunkEndFrame;      // 0xB2 0x7FFF = none
    uint8 motionFlags;        // 0xB4 from the chunk terminator: 1 = stop at the clip end, 2 = chunk end frame applies
    _(4);
    uint8 paused;             // 0xB9 update returns early
    bool ended;               // 0xBA set when a stop-at-end clip reaches its end, the update stops advancing
    _(5);
    uint32 status;            // 0xC0 4 = finished
    _(92);
};

static_assert(offsetof(BodyPartData, chunkArchive) == 0x20);
static_assert(offsetof(BodyPartData, chunkStream) == 0x28);
static_assert(offsetof(BodyPartData, skeletonTable) == 0x30);
static_assert(offsetof(BodyPartData, frame) == 0x50);
static_assert(offsetof(BodyPartData, duration) == 0x54);
static_assert(offsetof(BodyPartData, group) == 0x58);
static_assert(offsetof(BodyPartData, index) == 0x5C);
static_assert(offsetof(BodyPartData, layerId) == 0x60);
static_assert(offsetof(BodyPartData, motionArchives) == 0x68);
static_assert(offsetof(BodyPartData, modelDataAddr) == 0x70);
static_assert(offsetof(BodyPartData, startFrame) == 0x80);
static_assert(offsetof(BodyPartData, blendFrames) == 0x84);
static_assert(offsetof(BodyPartData, joints) == 0xA0);
static_assert(offsetof(BodyPartData, chunkEndFrame) == 0xB2);
static_assert(offsetof(BodyPartData, motionFlags) == 0xB4);
static_assert(offsetof(BodyPartData, paused) == 0xB9);
static_assert(offsetof(BodyPartData, ended) == 0xBA);
static_assert(offsetof(BodyPartData, status) == 0xC0);

static_assert(sizeof(BodyPartData) == 288);

// $BodyPartDataEnd

struct ModelMetadata {
    uint8 count;
    _(15);
    vec4 vertices[3];
    _(16);
};

static_assert(sizeof(ModelMetadata) == 80);

struct DevilModelMetadata {
    uint8 modelIndex;
    uint8 modelPhysicsMetadataIndex;
};

struct DevilSubmodelMetadata {
    uint8 submodelIndex;
    uint8 devilModelPhysicsMetadataIndex;
    uint8 devilSubmodelIndex;
};

struct DevilModelMetadata1 : DevilModelMetadata {
    DevilSubmodelMetadata devilSubmodelMetadata;
};

struct DevilModelMetadata2 : DevilModelMetadata {
    DevilSubmodelMetadata devilSubmodelMetadata[2];
};

struct DevilModelMetadataDante {
    DevilModelMetadata2 Rebellion;
    DevilModelMetadata1 Cerberus;
    DevilModelMetadata AgniRudra;
    DevilModelMetadata2 Nevan;
    DevilModelMetadata1 Beowulf;
    DevilModelMetadata1 Sparda;

    DevilModelMetadata2& operator[](uint8 index) {
        switch (index) {
        case DEVIL::REBELLION: {
            return Rebellion;
        }
        case DEVIL::CERBERUS: {
            return *reinterpret_cast<DevilModelMetadata2*>(&Cerberus);
        }
        case DEVIL::AGNI_RUDRA: {
            return *reinterpret_cast<DevilModelMetadata2*>(&AgniRudra);
        }
        case DEVIL::NEVAN: {
            return Nevan;
        }
        case DEVIL::BEOWULF: {
            return *reinterpret_cast<DevilModelMetadata2*>(&Beowulf);
        }
        case DEVIL::SPARDA: {
            return *reinterpret_cast<DevilModelMetadata2*>(&Sparda);
        }
        }
        return Rebellion;
    }
};

static_assert(sizeof(DevilModelMetadataDante) == 33);

struct RecoveryData {
    byte8** functions;
    _(24);
    bool init;
    _(15);
    vec4 data[4];
};

static_assert(offsetof(RecoveryData, init) == 0x20);
static_assert(offsetof(RecoveryData, data) == 0x30);
static_assert(sizeof(RecoveryData) == 0x70);

// $WeaponDataStart

// One entry of PlayerWeaponAttachTable_14058DAE0. The state comes from the animation (actor+0x39C3):
// 0 = sheathed on the back, 1 = right hand, 2..11 = the per weapon hold poses.
struct PlayerWeaponAttachDef {
    uint8 bone;         // 0x00 player bone the model hangs off; 0 = sheathed
    uint8 secondBone;   // 0x01
    uint8 unk_02;       // 0x02
    uint8 playerBone;   // 0x03 bone whose matrix the model follows
    _(12);
    float offset[3];   // 0x10 local translation
    _(4);
    float rotation[3]; // 0x20 local rotation
    _(4);
};

static_assert(offsetof(PlayerWeaponAttachDef, offset) == 0x10);
static_assert(offsetof(PlayerWeaponAttachDef, rotation) == 0x20);
static_assert(sizeof(PlayerWeaponAttachDef) == 0x30);

struct YamatoAttachDef;

// CPlWpNewVergilSword_GetAnchor_sub_140231E90 (vtable +0x38) hands out WeaponData::anchors[n].
struct WeaponAnchor {
    _(0x108);
    float* parentMatrix; // 0x108
    float* matrix;       // 0x110
};
static_assert(offsetof(WeaponAnchor, parentMatrix) == 0x108);
static_assert(offsetof(WeaponAnchor, matrix) == 0x110);

// CPlWpNewVergilSword_ApplyAttach_sub_14022DC60 reads the DT body joints (bone >= 0x32) through this.
struct DevilJointNode {
    _(0x110);
    float* matrix; // 0x110
};
static_assert(offsetof(DevilJointNode, matrix) == 0x110);

struct DevilJointSource {
    _(0xA410);
    DevilJointNode* joints[0x20A]; // 0xA410
    _(4);
    int32 jointBase; // 0xB464
};
static_assert(offsetof(DevilJointSource, joints) == 0xA410);
static_assert(offsetof(DevilJointSource, jointBase) == 0xB464);

struct WeaponData {
    _(20);
    float speed;           // 0x14
    float speedMultiplier; // 0x18
    _(44);
    byte8* baseAddr; // 0x48
    _(194);
    uint8 weapon; // 0x112
    _(1);
    uint8 playerBoneAttachment; // 0x114
    uint8 sheathPlayerBoneAttachment; // 0x115
    _(2);
    uint8 attachState; // 0x118 indexed into PlayerWeaponAttachTable_14058DAE0
    _(7);
    byte8* actorBaseAddr; // 0x120
	YamatoAttachDef** attachTable; // 0x128 Yamato: pose -> attach def
	ModelData* weaponCDraw; // 0x130
	_(0x18);
	uint8 lastActorAttachState; // 0x150 last actor weaponMotionState[3] key
	_(0x197);
	WeaponAnchor* anchors[3]; // 0x2E8 blade joints hang from these
	_(0xB70);
	bool hideYamatoTip; // 0xE70
	uint8 appliedBladePose; // 0xE71 last blade pose the update started, a mismatch restarts the clip
	_(0xE);
	byte8 bladeCDraw[0x780];      // 0xE80 embedded CDraw, vtable first (blade)
	byte8 sheathCDraw[0x8A0];     // 0x1600 embedded CDraw (sheath)
	float bladeAttachMatrix[16];  // 0x1EA0 from CPlayerWeapon_BuildAttachMatrix2_sub_1401FD8F0
	float sheathAttachMatrix[16]; // 0x1EE0
	float bladeWorldMatrix[16];   // 0x1F20 handed to the blade draw
	float sheathWorldMatrix[16];  // 0x1F60
};

static_assert(offsetof(WeaponData, speed) == 0x14);
static_assert(offsetof(WeaponData, speedMultiplier) == 0x18);
static_assert(offsetof(WeaponData, baseAddr) == 0x48);
static_assert(offsetof(WeaponData, weapon) == 0x112);
static_assert(offsetof(WeaponData, playerBoneAttachment) == 0x114);
static_assert(offsetof(WeaponData, sheathPlayerBoneAttachment) == 0x115);
static_assert(offsetof(WeaponData, attachState) == 0x118);
static_assert(offsetof(WeaponData, actorBaseAddr) == 0x120);
static_assert(offsetof(WeaponData, attachTable) == 0x128);
static_assert(offsetof(WeaponData, weaponCDraw) == 0x130);
static_assert(offsetof(WeaponData, lastActorAttachState) == 0x150);
static_assert(offsetof(WeaponData, anchors) == 0x2E8);
static_assert(offsetof(WeaponData, hideYamatoTip) == 0xE70);
static_assert(offsetof(WeaponData, appliedBladePose) == 0xE71);
static_assert(offsetof(WeaponData, bladeCDraw) == 0xE80);
static_assert(offsetof(WeaponData, sheathCDraw) == 0x1600);
static_assert(offsetof(WeaponData, bladeAttachMatrix) == 0x1EA0);
static_assert(offsetof(WeaponData, sheathAttachMatrix) == 0x1EE0);
static_assert(offsetof(WeaponData, bladeWorldMatrix) == 0x1F20);
static_assert(offsetof(WeaponData, sheathWorldMatrix) == 0x1F60);

using Sword = WeaponData;

// $WeaponDataEnd

// One entry of the table the Yamato weapon keeps at +0x128; index is the pose byte the actor writes to
// +0x39C7 (blade) and +0x39C8 (sheath).
struct YamatoAttachDef {
	uint8 followBone0; // 0x00 -> weapon+0x11A
	uint8 followBone1; // 0x01 -> weapon+0x11B
	uint8 bladeExtra;  // 0x02 -> weapon+0x116
	uint8 bladeBone;   // 0x03 -> weapon+0x114, 0 leaves the blade undrawn
	_(12);
	vec4 bladeOffset;   // 0x10
	vec4 bladeRotation; // 0x20
	uint8 sheathExtra;  // 0x30 -> weapon+0x117
	uint8 sheathBone;   // 0x31 -> weapon+0x115, 0 leaves the sheath undrawn
	_(14);
	vec4 sheathOffset;   // 0x40
	vec4 sheathRotation; // 0x50
};

static_assert(offsetof(YamatoAttachDef, bladeBone) == 0x03);
static_assert(offsetof(YamatoAttachDef, bladeOffset) == 0x10);
static_assert(offsetof(YamatoAttachDef, bladeRotation) == 0x20);
static_assert(offsetof(YamatoAttachDef, sheathBone) == 0x31);
static_assert(offsetof(YamatoAttachDef, sheathOffset) == 0x40);
static_assert(offsetof(YamatoAttachDef, sheathRotation) == 0x50);
static_assert(sizeof(YamatoAttachDef) == 0x60);

// Pose bytes Vergil's Yamato moves write to weaponMotionState[7] (they match the clip ids); also indices into
// YamatoAttachTable_14058F770. The weapon update adds 0x32 to the pose byte in Devil Trigger.
namespace YAMATO_POSE {
enum {
	SHEATHED    = 1,    // blade in the sheath at the hip
	HAND        = 2,    // blade in the right hand, sheath at the hip
	COMBO_3     = 5,
	RAVE_2      = 7,
	UPPER_SLASH = 0xB,
	SLASH_TAIL  = 0x10,
	TABLE_SIZE  = 0x40,
	DT_OFFSET   = 0x32,
};
};

// One record of a character's move table (actionData[2]), walked by CPlTriggerMoves_sub_1401E5B90. The table
// ends with a record of kind END.
namespace MOVE_RECORD {
enum {
	KIND_MELEE   = 0,
	KIND_SHOOT   = 1,
	KIND_COMMAND = 2,
	KIND_STYLE   = 3,
	KIND_END     = 5,
	FLAG_FROM_NEUTRAL = 0x100, // can start while the actor is not busy
	FLAG_CHAIN        = 0x200, // can cancel a busy move
	FLAG_CONDITION    = 0x400, // runs CPlMoveTriggerCondition_sub_1401E5FB0 with triggerCondition
	TRIGGER_NONE = 0,
	TRIGGER_HELM_BREAKER_HEIGHT = 6,
	TRIGGER_RAVE_HEIGHT = 7,
	TRIGGER_YAMATO_RAVE_HEIGHT = 0xB,
	INPUT_COMMAND     = 1,     // command is a bit of the stick-command bitset
	AIR_GROUND = 1,
	AIR_AIR    = 2,
	CONDITION_POLICY   = 0x80000000, // | index: nextActionRequestPolicy[index] must be 1 (buffer) or 2 (open)
	CONDITION_OVERRIDE = 0x00800000, // with CONDITION_POLICY: an open policy satisfies the whole record
	CONDITION_ACTION   = 0x40000000, // | action: one of these must be the running action
	ANY_WEAPON = 0xFF,
	ANY_STATE  = -1,
};
};

struct MoveRecord {
	uint8 kind;             // 0x00
	_(3);
	int32 state;            // 0x04 // -1 any
	uint8 action;           // 0x08
	uint8 chainLevel;       // 0x09 // a busy move only chains into a higher level of the same kind
	_(2);
	byte32 flags;           // 0x0C
	uint8 inputSource;      // 0x10
	uint8 command;          // 0x11
	uint8 var_12;           // 0x12
	uint8 weapon;           // 0x13
	uint8 weaponCondition;  // 0x14
	uint8 style;            // 0x15
	uint8 triggerCondition; // 0x16
	uint8 var_17;           // 0x17
	byte32 airState;        // 0x18
	byte32 conditions[5];   // 0x1C
};

static_assert(offsetof(MoveRecord, state) == 0x04);
static_assert(offsetof(MoveRecord, action) == 0x08);
static_assert(offsetof(MoveRecord, flags) == 0x0C);
static_assert(offsetof(MoveRecord, inputSource) == 0x10);
static_assert(offsetof(MoveRecord, weapon) == 0x13);
static_assert(offsetof(MoveRecord, style) == 0x15);
static_assert(offsetof(MoveRecord, airState) == 0x18);
static_assert(offsetof(MoveRecord, conditions) == 0x1C);
static_assert(sizeof(MoveRecord) == 0x30);

struct SummonedSwordsData {
    _(1376);
    byte8* actorBaseAddr;
};

static_assert(offsetof(SummonedSwordsData, actorBaseAddr) == 0x560);

// struct LockOnData
// {
// 	struct Item
// 	{
// 		byte8 * addr;
// 		byte8 * nextAddr;
// 	};

// 	_(8);
// 	Item items[255];
// 	_(8);
// 	byte8 * var_1000;
// 	byte8 * var_1008;
// 	Item * var_1010;
// 	_(4136);
// 	uint32 var_2040;
// };

// static_assert(offsetof(LockOnData, items) == 8);
// static_assert(offsetof(LockOnData, var_1000) == 0x1000);
// static_assert(offsetof(LockOnData, var_1008) == 0x1008);
// static_assert(offsetof(LockOnData, var_1010) == 0x1010);
// static_assert(offsetof(LockOnData, var_2040) == 0x2040);
// static_assert(sizeof(LockOnData) == 8260);


// $LockOnDataStart

struct LockOnEntry_t {
    uint8 inSortedList;       // 0x00
    uint8 onScreen;           // 0x01
    uint16 requiredRange;     // 0x02 range flags the target needs (bit 0x10 unrestricted)
    uint16 currentRange;      // 0x04 8 within 3000, 1 within 300, 2 within 600, 4 within 900 from viewer
    byte8 unk_06[2];          // 0x06
    byte8* owner;             // 0x08 raw owner actor base (PlayerActorData* for corpse entries)
    byte8 unk_10[8];          // 0x10
    byte8* posObject;         // 0x18 object with the position vec4 at +0x30
    vec4 position;            // 0x20
    float distance;           // 0x30 from viewer
    uint32 primary;           // 0x34 selected target
    uint32 locked;            // 0x38 holds locks
    uint16 lockCount;         // 0x3C
    uint16 lockSlots[10];     // 0x3E lock id per table slot, 0xFFFF free
};

static_assert(offsetof(LockOnEntry_t, inSortedList) == 0x00);
static_assert(offsetof(LockOnEntry_t, onScreen) == 0x01);
static_assert(offsetof(LockOnEntry_t, requiredRange) == 0x02);
static_assert(offsetof(LockOnEntry_t, currentRange) == 0x04);
static_assert(offsetof(LockOnEntry_t, owner) == 0x08);
static_assert(offsetof(LockOnEntry_t, unk_10) == 0x10);
static_assert(offsetof(LockOnEntry_t, posObject) == 0x18);
static_assert(offsetof(LockOnEntry_t, position) == 0x20);
static_assert(offsetof(LockOnEntry_t, distance) == 0x30);
static_assert(offsetof(LockOnEntry_t, primary) == 0x34);
static_assert(offsetof(LockOnEntry_t, locked) == 0x38);
static_assert(offsetof(LockOnEntry_t, lockCount) == 0x3C);
static_assert(offsetof(LockOnEntry_t, lockSlots) == 0x3E);
static_assert(sizeof(LockOnEntry_t) == 0x52);

struct LockOnEntryNode {
    LockOnEntry_t* entry;     // 0x00
    LockOnEntryNode* next;    // 0x08
};

static_assert(offsetof(LockOnEntryNode, entry) == 0x00);
static_assert(offsetof(LockOnEntryNode, next) == 0x08);
static_assert(sizeof(LockOnEntryNode) == 0x10);

struct LockOnAnchor_t {
    _(0x30);
    vec4 position;            // 0x30
};

static_assert(offsetof(LockOnAnchor_t, position) == 0x30);
static_assert(sizeof(LockOnAnchor_t) == 0x40);

struct LockOnData {
    byte8* var_0; // 0
    _(8);
    LockOnEntryNode rawNodes[255]; // 0x10
    _(8);
    byte8* var_1008; // 01008
    union {
        LockOnEntryNode* rawListHead; // 0x1010
        byte8* var_1010; // 0x1010
    };
    union {
        LockOnEntryNode* rawListFree; // 0x1018
        byte8* var_1018; // 0x1018
    };
    LockOnEntryNode* rawListIterator; // 0x1020
    _(8);
    LockOnEntryNode sortedNodes[255]; // 0x1030
    _(16);
    LockOnEntryNode* sortedListHead; // 0x2030
    LockOnEntryNode* sortedListFree; // 0x2038
    LockOnEntryNode* sortedListIterator; // 0x2040
    union {
        uint32 targetCount; // 0x2048 raw candidate count
        uint32 rawListCount; // 0x2048
    };
    uint32 sortedListCount; // 0x204C
    uint32 selectedIndex; // 0x2050
    float cycleTimer; // 0x2054
    uint8 cycleActive; // 0x2058
    uint8 unk_2059; // 0x2059
    uint8 nextLockId; // 0x205A
    uint8 lockIds[10]; // 0x205B lock id per slot, 0xFF free
    _(3);
    uint8 lockOnUpdated; // 0x2068 set after FetchPlayerLockOnTarget's candidate update
    uint8 targetState; // 0x2069 0 = no lock-on target, 1 = locked on
    _(12);
    uint16 rotationTowardsTarget; // 0x2076
    _(200);
    vec4 targetPosition; // 0x2140
    _(24);
    byte8* targetBaseAddr60; // 0x2168 lock-on owner + 0x60, vtable interface for any lockable object, not only enemies
    byte8* targetEntry;      // 0x2170 LockOnEntry_t*, owner at +8
};

static_assert(offsetof(LockOnData, var_0) == 0);
static_assert(offsetof(LockOnData, rawNodes) == 0x10);
static_assert(offsetof(LockOnData, var_1008) == 0x1008);
static_assert(offsetof(LockOnData, var_1010) == 0x1010);
static_assert(offsetof(LockOnData, rawListHead) == 0x1010);
static_assert(offsetof(LockOnData, var_1018) == 0x1018);
static_assert(offsetof(LockOnData, rawListFree) == 0x1018);
static_assert(offsetof(LockOnData, rawListIterator) == 0x1020);
static_assert(offsetof(LockOnData, sortedNodes) == 0x1030);
static_assert(offsetof(LockOnData, sortedListHead) == 0x2030);
static_assert(offsetof(LockOnData, sortedListFree) == 0x2038);
static_assert(offsetof(LockOnData, sortedListIterator) == 0x2040);
static_assert(offsetof(LockOnData, targetCount) == 0x2048);
static_assert(offsetof(LockOnData, rawListCount) == 0x2048);
static_assert(offsetof(LockOnData, sortedListCount) == 0x204C);
static_assert(offsetof(LockOnData, selectedIndex) == 0x2050);
static_assert(offsetof(LockOnData, cycleTimer) == 0x2054);
static_assert(offsetof(LockOnData, cycleActive) == 0x2058);
static_assert(offsetof(LockOnData, nextLockId) == 0x205A);
static_assert(offsetof(LockOnData, lockIds) == 0x205B);
static_assert(offsetof(LockOnData, lockOnUpdated) == 0x2068);
static_assert(offsetof(LockOnData, targetState) == 0x2069);
static_assert(offsetof(LockOnData, rotationTowardsTarget) == 0x2076);
static_assert(offsetof(LockOnData, targetPosition) == 0x2140);
static_assert(offsetof(LockOnData, targetBaseAddr60) == 0x2168);
static_assert(offsetof(LockOnData, targetEntry) == 0x2170);

static_assert(sizeof(LockOnData) == 8568);

// $LockOnDataEnd

// New data used by both player and enemy actors.

struct NewActorData {
    byte8* baseAddr;
    uint8 visibility;
    bool enableCollision;
};

struct CharacterData {
    uint8 character;
    uint8 costume;
    bool ignoreCostume;
    bool forceFiles;
    uint8 forceFilesCharacter;
    uint8 forceFilesCostume;

    uint8 styles[STYLE_COUNT][2];
    uint8 styleIndices[STYLE_COUNT];
    byte16 styleButtons[STYLE_COUNT];
    uint8 styleButtonIndex;

    uint8 meleeWeaponCount;
    uint8 meleeWeapons[MELEE_WEAPON_COUNT];
    uint8 meleeWeaponIndex;
    uint8 lastMeleeWeaponIndex;
    uint8 meleeWeaponSwitchType;
    uint8 meleeWeaponSwitchStick;

    uint8 rangedWeaponCount;
    uint8 rangedWeapons[RANGED_WEAPON_COUNT];
    uint8 rangedWeaponIndex;
    uint8 lastRangedWeaponIndex;
    uint8 rangedWeaponSwitchType;
    uint8 rangedWeaponSwitchStick;

    bool sparda = false;
    bool neloAngelo = false;
};

struct LoadoutData {
    uint8 meleeWeaponCount;
    uint8 meleeWeapons[MELEE_WEAPON_COUNT];
    uint8 rangedWeaponCount;
    uint8 rangedWeapons[RANGED_WEAPON_COUNT];
};

struct PlayerData {
    uint8 collisionGroup;
    uint8 hotswapType; // HOTSWAPTYPE

    uint8 characterCount;
    uint8 characterIndex;
    uint8 lastCharacterIndex;
    uint8 activeCharacterIndex;

    CharacterData characterData[CHARACTER_COUNT][ENTITY_COUNT];

    uint8 loadoutCount;
    LoadoutData extraLoadouts[LOADOUT_COUNT - 1];

    bool removeBusyFlag;
    //Returns a smart character count based on whether the hotswapType is a character swap value.
    uint8 getCharacterCount() {
        return (hotswapType == HOTSWAPTYPE::CHARACTER || hotswapType == HOTSWAPTYPE::TAGTEAM) ? characterCount : 1;
    };
    uint8 getLoadoutCount() {
        return (hotswapType == HOTSWAPTYPE::LOADOUT) ? loadoutCount : 1;
    };
    byte16 removeBusyFlagButtons[4] = {
        GAMEPAD::UP,
        GAMEPAD::RIGHT,
        GAMEPAD::DOWN,
        GAMEPAD::LEFT,
    };
};


struct PlayerProfileData {
    uint8 profileIndex = 0;
    bool profileChosen = false;
    PlayerData playerData[PROFILE_COUNT] = {};
    PlayerData& GetPlayerData() {
        return playerData[profileIndex < PROFILE_COUNT ? profileIndex : 0];
    };
};


// $ActorDataStart

struct ActorDataBase {
    _(8);
    uint8 status; // 8
    _(11);
    float speed;           // 0x14
    float speedMultiplier; // 0x18
    _(12);
    byte8* lastBaseAddr; // 0x28
    byte8* nextBaseAddr; // 0x30
    _(16);
    byte8* baseAddr; // 0x48
    _(13);
    bool visible; // 0x5D
    _(26);
    union {
        uint32 character; // 0x78
        uint32 enemy;     // 0x78
    };                    // 0x78
    _(4);
    vec4 position; // 0x80
    _(4);
    float verticalPull; // 0x94
    _(12);
    float verticalPullMultiplier; // 0xA4
    _(12);
    float facingAngle; // 0xB4
    _(8);
    uint16 rotation; // 0xC0
    _(6);
};

static_assert(offsetof(ActorDataBase, facingAngle) == 0xB4);

/*static_assert(offsetof(ActorDataBase, speed) == 0x14);
static_assert(offsetof(ActorDataBase, speedMultiplier) == 0x18);
static_assert(offsetof(ActorDataBase, lastBaseAddr) == 0x28);
static_assert(offsetof(ActorDataBase, nextBaseAddr) == 0x30);
static_assert(offsetof(ActorDataBase, baseAddr) == 0x48);
static_assert(offsetof(ActorDataBase, visible) == 0x5D);
static_assert(offsetof(ActorDataBase, character) == 0x78);
static_assert(offsetof(ActorDataBase, enemy) == 0x78);
static_assert(offsetof(ActorDataBase, position) == 0x80);
static_assert(offsetof(ActorDataBase, verticalPull) == 0x94);
static_assert(offsetof(ActorDataBase, verticalPullMultiplier) == 0xA4);
static_assert(offsetof(ActorDataBase, rotation) == 0xC0);*/


// static_assert(sizeof(ActorDataBase) == 200);

class CharSettings1 {
public:
	char pad_0000[276]; //0x0000
	float raveHeightRestriction; //0x0114
	char pad_0118[480]; //0x0118
	float rainstormHeightRestriction; //0x02F8
	float helmBreakerHeightRestriction; //0x02FC
	char pad_0300[0x2C]; //0x0300
	float yamatoRaveHeightRestriction; //0x032C
	char pad_0330[0x98]; //0x0330
}; //Size: 0x03C8

static_assert(offsetof(CharSettings1, raveHeightRestriction) == 0x114);
static_assert(offsetof(CharSettings1, rainstormHeightRestriction) == 0x2F8);
static_assert(offsetof(CharSettings1, helmBreakerHeightRestriction) == 0x2FC);
static_assert(offsetof(CharSettings1, yamatoRaveHeightRestriction) == 0x32C);

class CharSettings2 {
public:
	float attackTurnSpeed; //0x0000
	char pad_0004[72]; //0x0004
	float bufferedAttackTurnSpeed; //0x004C
	char pad_0050[60]; //0x0050
	float millionStabDuration; //0x008C
	char pad_0090[40]; //0x0090
	float roundTripHitDelay; //0x00B8
	float roundTripDuration; //0x00BC
	char pad_00C0[112]; //0x00C0
	float jdcRadius; //0x0130
	float jdcDelay1; //0x0134
	float jdcDelay2; //0x0138
	float jdcConeAngle; //0x013C full width, degrees
	float jdcMaxRange; //0x0140
	float jdcDefaultDistance; //0x0144
	float jdcMaxHeightDiff; //0x0148
	char pad_014C[68]; //0x014C
	float rainstormPop; //0x0190
	char pad_0194[0xAC]; //0x0194
	float summonedSwordCollideDelay; //0x240
	char pad_0244[0x208]; //0x244
}; //Size: 0x044C

static_assert(offsetof(CharSettings2, attackTurnSpeed) == 0x0);
static_assert(offsetof(CharSettings2, bufferedAttackTurnSpeed) == 0x4C);
static_assert(offsetof(CharSettings2, millionStabDuration) == 0x8C);
static_assert(offsetof(CharSettings2, roundTripHitDelay) == 0xB8);
static_assert(offsetof(CharSettings2, roundTripDuration) == 0xBC);
static_assert(offsetof(CharSettings2, jdcRadius) == 0x130);
static_assert(offsetof(CharSettings2, jdcDelay1) == 0x134);
static_assert(offsetof(CharSettings2, jdcDelay2) == 0x138);
static_assert(offsetof(CharSettings2, jdcConeAngle) == 0x13C);
static_assert(offsetof(CharSettings2, jdcMaxRange) == 0x140);
static_assert(offsetof(CharSettings2, jdcDefaultDistance) == 0x144);
static_assert(offsetof(CharSettings2, jdcMaxHeightDiff) == 0x148);
static_assert(offsetof(CharSettings2, rainstormPop) == 0x190);
static_assert(offsetof(CharSettings2, summonedSwordCollideDelay) == 0x240);

class DamageData {
public:
	uint32_t knockbackAnimation; //0x0000
	uint32_t attackReactionIdx; //0x0004
	uint32_t enemyDefenseIdx; //0x0008
	float dmgValue; //0x000C
	float bonusStunDisplacementChance; //0x0010
	float displacement; //0x0014
	float angle; //0x0018
	float stun; //0x001C
	int32_t knockbackUnk2; //0x0020
	float unk4Float; //0x0024
	uint32_t unk5Uint32; //0x0028
	float styleMeterIncrease; //0x002C
	float knockbackUnk3; //0x0030
	float hitStopDuration; //0x0034
	float forceHit; //0x0038
	uint16_t unk6Uint16; //0x003C
	uint16_t unk7Uint16; //0x003E
	float knockbackImpact; //0x0040
	float unk5Float; //0x0044
	float unk6Float; //0x0048
	int32_t unk7StructEnd; //0x004C
}; //Size: 0x0050


static_assert(offsetof(DamageData, knockbackAnimation) == 0x0);
static_assert(offsetof(DamageData, attackReactionIdx) == 0x4);
static_assert(offsetof(DamageData, enemyDefenseIdx) == 0x8);
static_assert(offsetof(DamageData, dmgValue) == 0xC);
static_assert(offsetof(DamageData, bonusStunDisplacementChance) == 0x10);
static_assert(offsetof(DamageData, displacement) == 0x14);
static_assert(offsetof(DamageData, angle) == 0x18);
static_assert(offsetof(DamageData, stun) == 0x1C);
static_assert(offsetof(DamageData, knockbackUnk2) == 0x20);
static_assert(offsetof(DamageData, unk4Float) == 0x24);
static_assert(offsetof(DamageData, unk5Uint32) == 0x28);
static_assert(offsetof(DamageData, styleMeterIncrease) == 0x2C);
static_assert(offsetof(DamageData, hitStopDuration) == 0x34);
static_assert(offsetof(DamageData, forceHit) == 0x38);
static_assert(offsetof(DamageData, unk6Uint16) == 0x3C);
static_assert(offsetof(DamageData, unk7Uint16) == 0x3E);
static_assert(offsetof(DamageData, knockbackImpact) == 0x40);
static_assert(offsetof(DamageData, unk5Float) == 0x44);
static_assert(offsetof(DamageData, unk6Float) == 0x48);
static_assert(offsetof(DamageData, unk7StructEnd) == 0x4C);

static_assert(sizeof(DamageData) == 0x50);

struct DamageDataAddrOffsets {
    // All these offsets are added to AppBaseAddr
    // --- Dante ---
    uintptr_t rebellionHelmBreakerDive = 0x5C6B90;   // entry 9, the dive
    uintptr_t rebellionHelmBreakerImpact = 0x5C6BE0; // entry 10, the landing
    uintptr_t rebellionStingerHit = 0x5C6C80;
    uintptr_t rebellionHighTime = 0x5C6C30;
    uintptr_t rebellionRave1 = 0x5C95C0;
	uintptr_t rebellionRave2 = 0x5C9610;
	uintptr_t rebellionRave3 = 0x5C9660;
	uintptr_t rebellionRave4 = 0x5C96B0;
	uintptr_t drivePhysicalHit = 0x5C6D20;
	uintptr_t driveShl = 0x5CB1E0;
    uintptr_t shotgunShl = 0x5CAE70;
    uintptr_t shotgunShl2 = 0x5CB000;
	uintptr_t shotgunChargedShl = 0x5CAF60;
	uintptr_t shotgunChargedShl2 = 0x5CB0A0;
    uintptr_t shotgunPointBlankSlide = 0x5CA600; // slide
    uintptr_t shotgunPointBlankInitialShl = 0x5CBF00; // initial / faraway shot
    uintptr_t shotgunPointBlankShl2 = 0x5CBEB0; // subsequent shots
    uintptr_t shotgunGunStingerShl = 0x5CB6E0;
    uintptr_t shotgunGunStingerShl2 = 0x5CB690;
    uintptr_t nevanShl = 0x5CB4B0; // Ecstasy (Air Taunt Rose) uses it
    uintptr_t goldRoyalRelease = 0x5CAA10; // Sky Launch uses it

	// --- Vergil ---
	uintptr_t jdcShl = 0x5CDF40;
    uintptr_t summonedSwordShl = 0x5CDD10;
    uintptr_t summonedSwordStormSwordsShl = 0x5CDE50; // Sword Formation around Enemies
    uintptr_t summonedSwordBlisteringSwordsShl = 0x5CDEA0;
    uintptr_t yamatoUpperSlash1Hit = 0x5CCE10;
    uintptr_t yamatoRave1Hit = 0x5CCF00;
	uintptr_t yamatoRave2Hit = 0x5CCF50;
    uintptr_t beowulfStarfallHit = 0x5CD130;
	uintptr_t risingSunHit1 = 0x5CD360;
    uintptr_t risingSunHit2 = 0x5CD3B0;
    uintptr_t forceEdgeHighTimeHit = 0x5CD630;
};
extern DamageDataAddrOffsets damageDataOffsets;


struct PlayerActorDataBase : ActorDataBase {
    _(56);
    byte8* shadowObject; // 0x100 // created by CPlSetShadowMode_sub_1401FC7E0 when shadow == 2
    _(16);
    uint8 id; // 0x118
    _(3);
    bool32 isClone;    // 0x11C // vanilla clone flag, CPlIsClone_sub_1401F78B0; ~60 engine functions branch on it
    uint32 visibility; // 0x120 // 0 hidden (vanilla clone), 1 shown, 2 quicksilver colour (CPlayer_SetVisibility_sub_1401FCA20)
    _(44);
    vec4 scale; // 0x150 // (1, 1, 1, 1), scales the rows of the actor matrix at 0x180
    _(96);
    float horizontalPull;           // 0x1C0
    float horizontalPullMultiplier; // 0x1C4
    byte8* devilJointSource; // 0x1C8
    _(48);
    ModelData modelData[3];                           // 0x200
    PhysicsMetadata* modelPhysicsMetadataPool[4][24]; // 0x1880
    uint32 modelAllocationDataCount;                  // 0x1B80
    _(4);
    Size_32 modelAllocationData[209]; // 0x1B88
    _(748);
    float motionSpeed;           // 0x3894
    float motionSpeedMultiplier; // 0x3898
    _(4);
    byte8* motionArchives[34];      // 0x38A0
    MotionData motionData[2];       // 0x39B0
    MotionData motionDataMirror[3]; // 0x39B4
    _(2);
    uint32 var_39BC;                    // 0x39BC
    uint8 weaponMotionState[16];        // 0x39C0
    uint32 nextActionRequestPolicy[16]; // 0x39D0
    uint8 weaponEffect;                 // 0x3A10 // top bits (0xC0) of the motion's weaponMotionState[3] key, turns on weapon trails/glow
    uint8 lastWeaponMotionState3;       // 0x3A11 // weaponMotionState[3] before this frame's motion read
    uint8 lastWeaponMotionState4;       // 0x3A12
    _(1);
    uint8 weaponMotionState4Latched;    // 0x3A14 // last weaponMotionState[4] key with bit 0x40 set
    uint8 effectMatrixIndex;            // 0x3A15 // which effectMatrices slot the next air-rave effect follows
    uint8 lastWeaponMotionState7;       // 0x3A16
    uint8 lastWeaponMotionState8;       // 0x3A17
    uint32 shadow;                      // 0x3A18 // 0 off, 1 on, 2 shadow object at 0x100, 3 locked
    uint32 lastShadow;                  // 0x3A1C // shadow request deferred while doppelganger is set (0x6362)
    uint32 modelEffectMode;             // 0x3A20 // CPlSetModelEffectMode_sub_1401FCB10, 6 = clone dark overlay, 7 = clear
    float modelEffectParam;             // 0x3A24
    byte32 color; // 0x3A28 // overlay RGBA of the model effect modes (mode 6: Doppelganger colour)
    _(212);
    RecoveryData recoveryData[3]; // 0x3B00
    byte8 var_3C50[2];            // 0x3C50
    _(254);
    float effectMatrices[2][16]; // 0x3D50 // yaw-only matrices Vergil's air raves hand to PlayVFX2_sub_14008BF30
    byte8* actionData[6];        // 0x3DD0 // All Character Settings,
	// CharSettings1 is 0x3DE8 (actionData[3]), CharSettings2 is 0x3DF8 (actionData[5])
    ActorEventData eventData[2]; // 0x3E00
    uint8 recoverState[32];          // 0x3E10
    _(4);
    float motionTimer; // 0x3E34
    float idleTimer;   // 0x3E38
    _(36);
    byte32 permissions;      // 0x3E60
    byte32 state;            // 0x3E64
    byte32 lastState;        // 0x3E68
    uint32 activeModelIndex; // 0x3E6C
    uint32 queuedModelIndex; // 0x3E70
    uint32 devilModels[3];   // 0x3E74
    uint8 modelState;        // 0x3E80
    _(3);
    bool32 lockOn;                 // 0x3E84
    uint32 activeModelIndexMirror; // 0x3E88
    uint32 activeDevil;            // 0x3E8C
    uint32 airRaid;                // 0x3E90
    uint32 mode;                   // 0x3E94
    _(1);
    bool dead; // 0x3E99
    _(1);
    bool devil; // 0x3E9B
    _(2);
    uint8 costume; // 0x3E9E
    union {
        bool sparda;     // 0x3E9F6
        bool neroAngelo; // 0x3E9F
    };                   // 0x3E9F
    _(4);
    bool useHolyWater; // 0x3EA4
    _(11);
    float dtExplosionCharge; // 0x3EB0
    _(4);
    float magicPoints;    // 0x3EB8
    float maxMagicPoints; // 0x3EBC
    _(4);
    float var_3EC4; // 0x3EC4
    float var_3EC8; // 0x3EC8
    _(4);
    uint16 inertiaRotation; // 0x3ED0
    uint16 inertiaRotation2; // 0x3ED2
    _(4);
    uint16 cameraDirection; // 0x3ED8
    uint16 cameraDirectionHoldStick; // 0x3EDA
    float cameraDirectionHold; // 0x3EDC
    _(49);
    uint8 airHikeCount;  // 0x3F11
    uint8 kickJumpCount; // 0x3F12
    uint8 wallHikeCount; // 0x3F13
    bool enableAirRaid;  // 0x3F14
    _(4);
    bool weaponSwitchLocked; // 0x3F19 // set blocks the weapon switch (sub_1401EA8E0 returns early)
    _(6);
    float enemyStepCooldown; // 0x3F20 // native cooldown on a missed enemy step
    _(12);
    float groundHeight; // 0x3F30 // floor Y used by the native height restrictions
    _(112);
    uint8 action;     // 0x3FA4
    uint8 lastAction; // 0x3FA5
    _(2);
    uint8 bufferedAction; // 0x3FA8
    _(2);
    uint8 airGunAttackCount;   // 0x3FAB
    uint8 airSwordAttackCount; // 0x3FAC
    _(1);
    uint8 sumAttackCount; // 0x3FAE
    _(1);
    uint16 rotationOffset; // 0x3FB0
    _(2);
    float vanishTimer; // 0x3FB4 counts down by speed, while > 0 the Yamato update skips drawing and collision is off (tricks)
    _(20);
    float effectAnchor[3]; // 0x3FCC // position the effectMatrices are rebuilt around every frame
    _(20);
    byte32 activeExpertise[8]; // 0x3FEC
    byte32 ownedExpertise[8]; // 0x400C
    byte32 queuedExpertise[8]; // 0x402C
    _(160);
    float maxHitPoints; // 0x40EC
    _(44);
    float hitPoints; // 0x411C
    _(160);
    LockOnData lockOnData;    // 0x41C0
    uint32 style;             // 0x6338
    uint32 wallHikeDirection; // 0x633C
    bool guard;          // 0x6340
    _(23);
    uint32 styleLevel;    // 0x6358
    uint8 dashCount;      // 0x635C
    uint8 skyStarCount;   // 0x635D
    uint8 airTrickCount;  // 0x635E
    uint8 trickUpCount;   // 0x635F
    uint8 trickDownCount; // 0x6360
    bool quicksilver;     // 0x6361
    bool doppelganger;    // 0x6362
    _(1);
    float styleExpPoints; // 0x6364
    uint8 royalBlock; //0x6368
    _(7);
    uint32 royalguardBlockType; // 0x6370
    _(4);
    bool airGuard; // 0x6378
    _(7);
    uint16 royalguardReleaseLevel;       // 0x6380
    uint8 royalguardReleaseEffectIndex; // 0x6381
    _(1);
    float royalguardReleaseDamage; // 0x6384
    float guardTimer;                // 0x6388
    float var_638C;                // 0x638C
    _(64);
    uint32 var_63D0;         // 0x63D0
    uint32 quicksilverStage; // 0x63D4
    _(56);
    byte8 inputHistory[40]; // 0x6410 // CPlInputHistory ring: +0x28 buffer, +0x30 capacity (61), +0x38 index, +0x3C ready; 0x2E bytes per snapshot
    byte8* var_6438;    // 0x6438 // ring buffer (same as inputHistory + 0x28)
    uint32 var_6440;    // 0x6440 // ring capacity (same as inputHistory + 0x30)
    _(12);
    uint32 cloneRate;               // 0x6450
    uint32 cloneStatus;             // 0x6454
    byte8 var_6458[32];             // 0x6458
    byte8* cloneActorBaseAddr;      // 0x6478
    bool cloneIsControlledByPlayer; // 0x6480
    _(3);
    uint32 activeMeleeWeaponIndex; // 0x6484
    uint32 queuedMeleeWeaponIndex; // 0x6488
    _(1);
    uint8 activeWeapon; // 0x648D
    _(2);
    uint32 meleeWeaponIndex;  // 0x6490
    uint32 rangedWeaponIndex; // 0x6494
    uint8 weapons[5];         // 0x6498
    _(3);
    WeaponData* weaponDataAddr[5]; // 0x64A0
    uint32 weaponStatus[5];        // 0x64C8
    uint32 weaponLevels[5];        // 0x64DC
    uint8 activeMeleeWeapon;       // 0x64F0
    uint8 activeRangedWeapon;      // 0x64F1
    _(2);
    float weaponTimers[5];           // 0x64F4
    float meleeWeaponSwitchTimeout;  // 0x6508
    float rangedWeaponSwitchTimeout; // 0x650C
    StyleData styleData;             // 0x6510
    float var_6670;                  // 0x6670
    InputData inputData[58];         // 0x6674
    _(36);
    BodyPartData bodyPartData[3][2]; // 0x6950
    _(576);
    CollisionDataActor collisionData; // 0x7250
    byte16 buttons[4];           // 0x74E0
    _(16);
    uint16 rightStickPosition; // 0x74F8
    uint16 rightStickRadius;   // 0x74FA
    _(12);
    uint16 leftStickPosition;    // 0x7508
    uint16 leftStickRadius;      // 0x750A
    uint16 actorCameraDirection; // 0x750C
    _(14);
    uint32 leftStickDirection[2]; // 0x751C
    _(28);

    operator byte8*() { return reinterpret_cast<byte8*>(this); }
};

static_assert(offsetof(PlayerActorDataBase, isClone) == 0x11C);static_assert(offsetof(PlayerActorDataBase, visibility) == 0x120);
static_assert(offsetof(PlayerActorDataBase, horizontalPull) == 0x1C0);
static_assert(offsetof(PlayerActorDataBase, horizontalPullMultiplier) == 0x1C4);
static_assert(offsetof(PlayerActorDataBase, devilJointSource) == 0x1C8);
static_assert(offsetof(PlayerActorDataBase, modelData) == 0x200);
static_assert(offsetof(PlayerActorDataBase, modelPhysicsMetadataPool) == 0x1880);
static_assert(offsetof(PlayerActorDataBase, modelAllocationDataCount) == 0x1B80);
static_assert(offsetof(PlayerActorDataBase, modelAllocationData) == 0x1B88);
static_assert(offsetof(PlayerActorDataBase, motionSpeed) == 0x3894);
static_assert(offsetof(PlayerActorDataBase, motionSpeedMultiplier) == 0x3898);
static_assert(offsetof(PlayerActorDataBase, motionArchives) == 0x38A0);
static_assert(offsetof(PlayerActorDataBase, motionData) == 0x39B0);
static_assert(offsetof(PlayerActorDataBase, motionDataMirror) == 0x39B4);
static_assert(offsetof(PlayerActorDataBase, var_39BC) == 0x39BC);
static_assert(offsetof(PlayerActorDataBase, weaponMotionState) == 0x39C0);
static_assert(offsetof(PlayerActorDataBase, nextActionRequestPolicy) == 0x39D0);
static_assert(offsetof(PlayerActorDataBase, weaponEffect) == 0x3A10);
static_assert(offsetof(PlayerActorDataBase, lastWeaponMotionState3) == 0x3A11);
static_assert(offsetof(PlayerActorDataBase, weaponMotionState4Latched) == 0x3A14);
static_assert(offsetof(PlayerActorDataBase, effectMatrixIndex) == 0x3A15);
static_assert(offsetof(PlayerActorDataBase, lastWeaponMotionState8) == 0x3A17);
static_assert(offsetof(PlayerActorDataBase, shadow) == 0x3A18);
static_assert(offsetof(PlayerActorDataBase, lastShadow) == 0x3A1C);
static_assert(offsetof(PlayerActorDataBase, modelEffectMode) == 0x3A20);
static_assert(offsetof(PlayerActorDataBase, modelEffectParam) == 0x3A24);
static_assert(offsetof(PlayerActorDataBase, shadowObject) == 0x100);
static_assert(offsetof(PlayerActorDataBase, scale) == 0x150);
static_assert(offsetof(PlayerActorDataBase, color) == 0x3A28);
static_assert(offsetof(PlayerActorDataBase, recoveryData) == 0x3B00);
static_assert(offsetof(PlayerActorDataBase, var_3C50) == 0x3C50);
static_assert(offsetof(PlayerActorDataBase, effectMatrices) == 0x3D50);
static_assert(offsetof(PlayerActorDataBase, actionData) == 0x3DD0);
static_assert(offsetof(PlayerActorDataBase, eventData) == 0x3E00);
static_assert(offsetof(PlayerActorDataBase, recoverState) == 0x3E10);
static_assert(offsetof(PlayerActorDataBase, motionTimer) == 0x3E34);
static_assert(offsetof(PlayerActorDataBase, idleTimer) == 0x3E38);
static_assert(offsetof(PlayerActorDataBase, permissions) == 0x3E60);
static_assert(offsetof(PlayerActorDataBase, state) == 0x3E64);
static_assert(offsetof(PlayerActorDataBase, lastState) == 0x3E68);
static_assert(offsetof(PlayerActorDataBase, activeModelIndex) == 0x3E6C);
static_assert(offsetof(PlayerActorDataBase, queuedModelIndex) == 0x3E70);
static_assert(offsetof(PlayerActorDataBase, devilModels) == 0x3E74);
static_assert(offsetof(PlayerActorDataBase, modelState) == 0x3E80);
static_assert(offsetof(PlayerActorDataBase, lockOn) == 0x3E84);
static_assert(offsetof(PlayerActorDataBase, activeModelIndexMirror) == 0x3E88);
static_assert(offsetof(PlayerActorDataBase, activeDevil) == 0x3E8C);
static_assert(offsetof(PlayerActorDataBase, airRaid) == 0x3E90);
static_assert(offsetof(PlayerActorDataBase, mode) == 0x3E94);
static_assert(offsetof(PlayerActorDataBase, dead) == 0x3E99);
static_assert(offsetof(PlayerActorDataBase, devil) == 0x3E9B);
static_assert(offsetof(PlayerActorDataBase, costume) == 0x3E9E);
static_assert(offsetof(PlayerActorDataBase, sparda) == 0x3E9F);
static_assert(offsetof(PlayerActorDataBase, neroAngelo) == 0x3E9F);
static_assert(offsetof(PlayerActorDataBase, useHolyWater) == 0x3EA4);
static_assert(offsetof(PlayerActorDataBase, dtExplosionCharge) == 0x3EB0);
static_assert(offsetof(PlayerActorDataBase, magicPoints) == 0x3EB8);
static_assert(offsetof(PlayerActorDataBase, maxMagicPoints) == 0x3EBC);
static_assert(offsetof(PlayerActorDataBase, var_3EC4) == 0x3EC4);
static_assert(offsetof(PlayerActorDataBase, var_3EC8) == 0x3EC8);
static_assert(offsetof(PlayerActorDataBase, inertiaRotation) == 0x3ED0);
static_assert(offsetof(PlayerActorDataBase, inertiaRotation2) == 0x3ED2);
static_assert(offsetof(PlayerActorDataBase, cameraDirection) == 0x3ED8);
static_assert(offsetof(PlayerActorDataBase, cameraDirectionHoldStick) == 0x3EDA);
static_assert(offsetof(PlayerActorDataBase, cameraDirectionHold) == 0x3EDC);
static_assert(offsetof(PlayerActorDataBase, airHikeCount) == 0x3F11);
static_assert(offsetof(PlayerActorDataBase, kickJumpCount) == 0x3F12);
static_assert(offsetof(PlayerActorDataBase, wallHikeCount) == 0x3F13);
static_assert(offsetof(PlayerActorDataBase, enableAirRaid) == 0x3F14);
static_assert(offsetof(PlayerActorDataBase, weaponSwitchLocked) == 0x3F19);
static_assert(offsetof(PlayerActorDataBase, enemyStepCooldown) == 0x3F20);
static_assert(offsetof(PlayerActorDataBase, groundHeight) == 0x3F30);
static_assert(offsetof(PlayerActorDataBase, action) == 0x3FA4);
static_assert(offsetof(PlayerActorDataBase, lastAction) == 0x3FA5);
static_assert(offsetof(PlayerActorDataBase, bufferedAction) == 0x3FA8);
static_assert(offsetof(PlayerActorDataBase, airGunAttackCount) == 0x3FAB);
static_assert(offsetof(PlayerActorDataBase, airSwordAttackCount) == 0x3FAC);
static_assert(offsetof(PlayerActorDataBase, sumAttackCount) == 0x3FAE);
static_assert(offsetof(PlayerActorDataBase, rotationOffset) == 0x3FB0);
static_assert(offsetof(PlayerActorDataBase, vanishTimer) == 0x3FB4);
static_assert(offsetof(PlayerActorDataBase, effectAnchor) == 0x3FCC);
static_assert(offsetof(PlayerActorDataBase, activeExpertise) == 0x3FEC);
static_assert(offsetof(PlayerActorDataBase, ownedExpertise) == 0x400C);
static_assert(offsetof(PlayerActorDataBase, queuedExpertise) == 0x402C);
static_assert(offsetof(PlayerActorDataBase, maxHitPoints) == 0x40EC);
static_assert(offsetof(PlayerActorDataBase, hitPoints) == 0x411C);
static_assert(offsetof(PlayerActorDataBase, lockOnData) == 0x41C0);
static_assert(offsetof(PlayerActorDataBase, style) == 0x6338);
static_assert(offsetof(PlayerActorDataBase, wallHikeDirection) == 0x633C);
static_assert(offsetof(PlayerActorDataBase, guard) == 0x6340);
static_assert(offsetof(PlayerActorDataBase, styleLevel) == 0x6358);
static_assert(offsetof(PlayerActorDataBase, dashCount) == 0x635C);
static_assert(offsetof(PlayerActorDataBase, skyStarCount) == 0x635D);
static_assert(offsetof(PlayerActorDataBase, airTrickCount) == 0x635E);
static_assert(offsetof(PlayerActorDataBase, trickUpCount) == 0x635F);
static_assert(offsetof(PlayerActorDataBase, trickDownCount) == 0x6360);
static_assert(offsetof(PlayerActorDataBase, quicksilver) == 0x6361);
static_assert(offsetof(PlayerActorDataBase, doppelganger) == 0x6362);
static_assert(offsetof(PlayerActorDataBase, styleExpPoints) == 0x6364);
static_assert(offsetof(PlayerActorDataBase, royalBlock) == 0x6368);
static_assert(offsetof(PlayerActorDataBase, royalguardBlockType) == 0x6370);
static_assert(offsetof(PlayerActorDataBase, airGuard) == 0x6378);
static_assert(offsetof(PlayerActorDataBase, royalguardReleaseLevel) == 0x6380);
//static_assert(offsetof(PlayerActorDataBase, royalguardReleaseEffectIndex) == 0x6381);
static_assert(offsetof(PlayerActorDataBase, royalguardReleaseDamage) == 0x6384);
static_assert(offsetof(PlayerActorDataBase, guardTimer) == 0x6388);
static_assert(offsetof(PlayerActorDataBase, var_638C) == 0x638C);
static_assert(offsetof(PlayerActorDataBase, var_63D0) == 0x63D0);
static_assert(offsetof(PlayerActorDataBase, quicksilverStage) == 0x63D4);
static_assert(offsetof(PlayerActorDataBase, inputHistory) == 0x6410);
static_assert(offsetof(PlayerActorDataBase, var_6438) == 0x6438);
static_assert(offsetof(PlayerActorDataBase, var_6440) == 0x6440);
static_assert(offsetof(PlayerActorDataBase, cloneRate) == 0x6450);
static_assert(offsetof(PlayerActorDataBase, cloneStatus) == 0x6454);
static_assert(offsetof(PlayerActorDataBase, var_6458) == 0x6458);
static_assert(offsetof(PlayerActorDataBase, cloneActorBaseAddr) == 0x6478);
static_assert(offsetof(PlayerActorDataBase, cloneIsControlledByPlayer) == 0x6480);
static_assert(offsetof(PlayerActorDataBase, activeMeleeWeaponIndex) == 0x6484);
static_assert(offsetof(PlayerActorDataBase, queuedMeleeWeaponIndex) == 0x6488);
static_assert(offsetof(PlayerActorDataBase, activeWeapon) == 0x648D);
static_assert(offsetof(PlayerActorDataBase, meleeWeaponIndex) == 0x6490);
static_assert(offsetof(PlayerActorDataBase, rangedWeaponIndex) == 0x6494);
static_assert(offsetof(PlayerActorDataBase, weapons) == 0x6498);
static_assert(offsetof(PlayerActorDataBase, weaponDataAddr) == 0x64A0);
static_assert(offsetof(PlayerActorDataBase, weaponStatus) == 0x64C8);
static_assert(offsetof(PlayerActorDataBase, weaponLevels) == 0x64DC);
static_assert(offsetof(PlayerActorDataBase, activeMeleeWeapon) == 0x64F0);
static_assert(offsetof(PlayerActorDataBase, activeRangedWeapon) == 0x64F1);
static_assert(offsetof(PlayerActorDataBase, weaponTimers) == 0x64F4);
static_assert(offsetof(PlayerActorDataBase, meleeWeaponSwitchTimeout) == 0x6508);
static_assert(offsetof(PlayerActorDataBase, rangedWeaponSwitchTimeout) == 0x650C);
static_assert(offsetof(PlayerActorDataBase, styleData) == 0x6510);
static_assert(offsetof(PlayerActorDataBase, var_6670) == 0x6670);
static_assert(offsetof(PlayerActorDataBase, inputData) == 0x6674);
static_assert(offsetof(PlayerActorDataBase, bodyPartData) == 0x6950);
static_assert(offsetof(PlayerActorDataBase, collisionData) == 0x7250);
static_assert(offsetof(PlayerActorDataBase, buttons) == 0x74E0);
static_assert(offsetof(PlayerActorDataBase, rightStickPosition) == 0x74F8);
static_assert(offsetof(PlayerActorDataBase, rightStickRadius) == 0x74FA);
static_assert(offsetof(PlayerActorDataBase, leftStickPosition) == 0x7508);
static_assert(offsetof(PlayerActorDataBase, leftStickRadius) == 0x750A);
static_assert(offsetof(PlayerActorDataBase, actorCameraDirection) == 0x750C);
static_assert(offsetof(PlayerActorDataBase, leftStickDirection) == 0x751C);

static_assert(sizeof(PlayerActorDataBase) == 0x7540);

struct PlayerActorData : PlayerActorDataBase {
	_(17192);
	float artemisCharge; // 0xB868
    _(84);
    uint32 newFirstVar; // 0xB8C0
    _(12);
    ModelData newModelData[6];                           // 0xB8D0
    PhysicsMetadata* newModelPhysicsMetadataPool[7][24]; // 0xE5D0
    Size_32 newModelAllocationData[512];                 // 0xEB10
    RecoveryData newRecoveryData[6];                     // 0x12B10
    uint32 newDevilModels[6];                            // 0x12DB0
    _(8);
    BodyPartData newBodyPartData[7][2]; // 0x12DD0
    ModelData newSubmodelData[11];      // 0x13D90
    bool newSubmodelInit[11];           // 0x19010
    _(5);
    ShadowData newModelShadowData[6];                         // 0x19020
    ShadowData newSubmodelShadowData[11];                     // 0x194A0
    PhysicsMetadata* newDevilModelPhysicsMetadataPool[5][36]; // 0x19CE0
    PhysicsData newDevilSubmodelPhysicsData[10];              // 0x1A280
    PhysicsLinkData newDevilSubmodelPhysicsLinkData[10][4];   // 0x1ABE0
    uint8 newWeapons[10];                                     // 0x1C9E0
    _(6);
    WeaponData* newWeaponDataAddr[10]; // 0x1C9F0
    uint32 newWeaponStatus[10];        // 0x1CA40
    _(8);
    uint32 newWeaponLevels[10]; // 0x1CA70
    _(8);
    float newWeaponTimers[10];    // 0x1CAA0
    bool32 newIsClone;            // 0x1CAC8
    uint8 newPlayerIndex;         // 0x1CACC
    uint8 newCharacterIndex;      // 0x1CACD
    uint8 newEntityIndex;         // 0x1CACE
    bool newForceFiles;           // 0x1CACF
    uint8 newForceFilesCharacter; // 0x1CAD0
    uint8 newForceFilesCostume;   // 0x1CAD1
    bool newEnableVisibility;     // 0x1CAD2
    uint8 newGamepad;             // 0x1CAD3
    byte16 newButtonMask;         // 0x1CAD4
    bool newEnableRightStick;     // 0x1CAD6
    bool newEnableLeftStick;      // 0x1CAD7
    bool newQuickDrive;           // 0x1CAD8
    bool newEnableCollision;      // 0x1CAD9
    bool newActorLoopRun;         // 0x1CADA
    uint8 newAirHikeCount;        // 0x1CADB
    uint8 newKickJumpCount;       // 0x1CADC
    uint8 newWallHikeCount;       // 0x1CADD
    uint8 newDashCount;           // 0x1CADE
    uint8 newSkyStarCount;        // 0x1CADF
    uint8 newAirTrickCount;       // 0x1CAE0
    uint8 newTrickUpCount;        // 0x1CAE1
    uint8 newTrickDownCount;      // 0x1CAE2
    uint8 newAirStingerCount;     // 0x1CAE3
    uint8 newAirRisingSunCount;   // 0x1CAE4
    _(11);
    uint32 newEffectIndices[12]; // 0x1CAF0
    uint32 newLastVar;           // 0x1CB20
};

static_assert(offsetof(PlayerActorData, artemisCharge) == 0xB868);
static_assert(offsetof(PlayerActorData, newFirstVar) == 0xB8C0);
static_assert(offsetof(PlayerActorData, newModelData) == 0xB8D0);
static_assert(offsetof(PlayerActorData, newModelPhysicsMetadataPool) == 0xE5D0);
static_assert(offsetof(PlayerActorData, newModelAllocationData) == 0xEB10);
static_assert(offsetof(PlayerActorData, newRecoveryData) == 0x12B10);
static_assert(offsetof(PlayerActorData, newDevilModels) == 0x12DB0);
static_assert(offsetof(PlayerActorData, newBodyPartData) == 0x12DD0);
static_assert(offsetof(PlayerActorData, newSubmodelData) == 0x13D90);
static_assert(offsetof(PlayerActorData, newSubmodelInit) == 0x19010);
static_assert(offsetof(PlayerActorData, newModelShadowData) == 0x19020);
static_assert(offsetof(PlayerActorData, newSubmodelShadowData) == 0x194A0);
static_assert(offsetof(PlayerActorData, newDevilModelPhysicsMetadataPool) == 0x19CE0);
static_assert(offsetof(PlayerActorData, newDevilSubmodelPhysicsData) == 0x1A280);
static_assert(offsetof(PlayerActorData, newDevilSubmodelPhysicsLinkData) == 0x1ABE0);
static_assert(offsetof(PlayerActorData, newWeapons) == 0x1C9E0);
static_assert(offsetof(PlayerActorData, newWeaponDataAddr) == 0x1C9F0);
static_assert(offsetof(PlayerActorData, newWeaponStatus) == 0x1CA40);
static_assert(offsetof(PlayerActorData, newWeaponLevels) == 0x1CA70);
static_assert(offsetof(PlayerActorData, newWeaponTimers) == 0x1CAA0);
static_assert(offsetof(PlayerActorData, newIsClone) == 0x1CAC8);
static_assert(offsetof(PlayerActorData, newPlayerIndex) == 0x1CACC);
static_assert(offsetof(PlayerActorData, newCharacterIndex) == 0x1CACD);
static_assert(offsetof(PlayerActorData, newEntityIndex) == 0x1CACE);
static_assert(offsetof(PlayerActorData, newForceFiles) == 0x1CACF);
static_assert(offsetof(PlayerActorData, newForceFilesCharacter) == 0x1CAD0);
static_assert(offsetof(PlayerActorData, newForceFilesCostume) == 0x1CAD1);
static_assert(offsetof(PlayerActorData, newEnableVisibility) == 0x1CAD2);
static_assert(offsetof(PlayerActorData, newGamepad) == 0x1CAD3);
static_assert(offsetof(PlayerActorData, newButtonMask) == 0x1CAD4);
static_assert(offsetof(PlayerActorData, newEnableRightStick) == 0x1CAD6);
static_assert(offsetof(PlayerActorData, newEnableLeftStick) == 0x1CAD7);
static_assert(offsetof(PlayerActorData, newQuickDrive) == 0x1CAD8);
static_assert(offsetof(PlayerActorData, newEnableCollision) == 0x1CAD9);
static_assert(offsetof(PlayerActorData, newActorLoopRun) == 0x1CADA);
static_assert(offsetof(PlayerActorData, newAirHikeCount) == 0x1CADB);
static_assert(offsetof(PlayerActorData, newKickJumpCount) == 0x1CADC);
static_assert(offsetof(PlayerActorData, newWallHikeCount) == 0x1CADD);
static_assert(offsetof(PlayerActorData, newDashCount) == 0x1CADE);
static_assert(offsetof(PlayerActorData, newSkyStarCount) == 0x1CADF);
static_assert(offsetof(PlayerActorData, newAirTrickCount) == 0x1CAE0);
static_assert(offsetof(PlayerActorData, newTrickUpCount) == 0x1CAE1);
static_assert(offsetof(PlayerActorData, newTrickDownCount) == 0x1CAE2);
static_assert(offsetof(PlayerActorData, newAirStingerCount) == 0x1CAE3);
static_assert(offsetof(PlayerActorData, newAirRisingSunCount) == 0x1CAE4);
static_assert(offsetof(PlayerActorData, newEffectIndices) == 0x1CAF0);
static_assert(offsetof(PlayerActorData, newLastVar) == 0x1CB20);

// Every CDraw array of a player actor: the vanilla one (modelData) and the ones the Actor System loads
// (newModelData, newSubmodelData). A CCS actor only registers the new arrays, so modelData is skipped
// by the liveness check there. The coat is one of the submodels.
struct ActorCDrawArray {
    uintptr_t offset;
    uint32 count;
};
static constexpr ActorCDrawArray kActorCDrawArrays[] = {
    {offsetof(PlayerActorData, modelData), 3},
    {offsetof(PlayerActorData, newModelData), 6},
    {offsetof(PlayerActorData, newSubmodelData), 11},
};

struct PlayerActorDataDante : PlayerActorDataBase {
    ModelData submodelData[5]; // 0x7540
    bool submodelInit[5];      // 0x9AC0
    _(11);
    ShadowData modelShadowData[3];                    // 0x9AD0
    ShadowData submodelShadowData[5];                 // 0x9D10
    PhysicsMetadata* submodelPhysicsMetadataPool[39]; // 0xA0D0
    _(8);
    PhysicsData submodelPhysicsData;                       // 0xA210
    PhysicsMetadata* devilModelPhysicsMetadataPool[2][36]; // 0xA300
    PhysicsData devilSubmodelPhysicsData[4];               // 0xA540
    _(256);
    PhysicsLinkData devilSubmodelPhysicsLinkData[4][4]; // 0xAA00
    DevilModelMetadataDante devilModelMetadata;         // 0xB600
    _(15);
    ModelMetadata modelMetadata[6]; // 0xB630
    _(88);
    float artemisChargeValues[2]; // 0xB868
    _(14);
    uint8 artemisStatus; // 0xB87E
    _(1);
    bool artemisMultiLock;        // 0xB880
    bool artemisMultiLockCharged; // 0xB881
    _(62);
    uint32 newFirstVar; // 0xB8C0
    _(12);
    ModelData newModelData[6];                           // 0xB8D0
    PhysicsMetadata* newModelPhysicsMetadataPool[7][24]; // 0xE5D0
    Size_32 newModelAllocationData[512];                 // 0xEB10
    RecoveryData newRecoveryData[6];                     // 0x12B10
    uint32 newDevilModels[6];                            // 0x12DB0
    _(8);
    BodyPartData newBodyPartData[7][2]; // 0x12DD0
    ModelData newSubmodelData[11];      // 0x13D90
    bool newSubmodelInit[11];           // 0x19010
    _(5);
    ShadowData newModelShadowData[6];                         // 0x19020
    ShadowData newSubmodelShadowData[11];                     // 0x194A0
    PhysicsMetadata* newDevilModelPhysicsMetadataPool[5][36]; // 0x19CE0
    PhysicsData newDevilSubmodelPhysicsData[10];              // 0x1A280
    PhysicsLinkData newDevilSubmodelPhysicsLinkData[10][4];   // 0x1ABE0
    uint8 newWeapons[10];                                     // 0x1C9E0
    _(6);
    WeaponData* newWeaponDataAddr[10]; // 0x1C9F0
    uint32 newWeaponStatus[10];        // 0x1CA40
    _(8);
    uint32 newWeaponLevels[10]; // 0x1CA70
    _(8);
    float newWeaponTimers[10];    // 0x1CAA0
    bool32 newIsClone;            // 0x1CAC8
    uint8 newPlayerIndex;         // 0x1CACC
    uint8 newCharacterIndex;      // 0x1CACD
    uint8 newEntityIndex;         // 0x1CACE
    bool newForceFiles;           // 0x1CACF
    uint8 newForceFilesCharacter; // 0x1CAD0
    uint8 newForceFilesCostume;   // 0x1CAD1
    bool newEnableVisibility;     // 0x1CAD2
    uint8 newGamepad;             // 0x1CAD3
    byte16 newButtonMask;         // 0x1CAD4
    bool newEnableRightStick;     // 0x1CAD6
    bool newEnableLeftStick;      // 0x1CAD7
    bool newQuickDrive;           // 0x1CAD8
    bool newEnableCollision;      // 0x1CAD9
    bool newActorLoopRun;         // 0x1CADA
    uint8 newAirHikeCount;        // 0x1CADB
    uint8 newKickJumpCount;       // 0x1CADC
    uint8 newWallHikeCount;       // 0x1CADD
    uint8 newDashCount;           // 0x1CADE
    uint8 newSkyStarCount;        // 0x1CADF
    uint8 newAirTrickCount;       // 0x1CAE0
    uint8 newTrickUpCount;        // 0x1CAE1
    uint8 newTrickDownCount;      // 0x1CAE2
    uint8 newAirStingerCount;     // 0x1CAE3
    uint8 newAirRisingSunCount;   // 0x1CAE4
    _(11);
    uint32 newEffectIndices[12]; // 0x1CAF0
    uint32 newLastVar;           // 0x1CB20
    bool newAmuletActive;        // 0x1CB24 CrimsonDanteAmulet
    bool newAmuletNeedsSnap;     // 0x1CB25
    _(10);
    vec4 newAmuletPrevMatrix[4];          // 0x1CB30
    ModelMetadata newAmuletModelMetadata; // 0x1CB70
};

static_assert(offsetof(PlayerActorDataDante, newAmuletActive) == 0x1CB24);
static_assert(offsetof(PlayerActorDataDante, newAmuletPrevMatrix) == 0x1CB30);
static_assert(offsetof(PlayerActorDataDante, newAmuletModelMetadata) == 0x1CB70);
static_assert(sizeof(PlayerActorDataDante) <= (128 * 1024));

static_assert(offsetof(PlayerActorDataDante, submodelData) == 0x7540);
static_assert(offsetof(PlayerActorDataDante, submodelInit) == 0x9AC0);
static_assert(offsetof(PlayerActorDataDante, modelShadowData) == 0x9AD0);
static_assert(offsetof(PlayerActorDataDante, submodelShadowData) == 0x9D10);
static_assert(offsetof(PlayerActorDataDante, submodelPhysicsMetadataPool) == 0xA0D0);
static_assert(offsetof(PlayerActorDataDante, submodelPhysicsData) == 0xA210);
static_assert(offsetof(PlayerActorDataDante, devilModelPhysicsMetadataPool) == 0xA300);
static_assert(offsetof(PlayerActorDataDante, devilSubmodelPhysicsData) == 0xA540);
static_assert(offsetof(PlayerActorDataDante, devilSubmodelPhysicsLinkData) == 0xAA00);
static_assert(offsetof(PlayerActorDataDante, devilModelMetadata) == 0xB600);
static_assert(offsetof(PlayerActorDataDante, modelMetadata) == 0xB630);
static_assert(offsetof(PlayerActorDataDante, artemisChargeValues) == 0xB868);
static_assert(offsetof(PlayerActorDataDante, artemisStatus) == 0xB87E);
static_assert(offsetof(PlayerActorDataDante, artemisMultiLock) == 0xB880);
static_assert(offsetof(PlayerActorDataDante, artemisMultiLockCharged) == 0xB881);
static_assert(offsetof(PlayerActorDataDante, newFirstVar) == 0xB8C0);
static_assert(offsetof(PlayerActorDataDante, newModelData) == 0xB8D0);
static_assert(offsetof(PlayerActorDataDante, newModelPhysicsMetadataPool) == 0xE5D0);
static_assert(offsetof(PlayerActorDataDante, newModelAllocationData) == 0xEB10);
static_assert(offsetof(PlayerActorDataDante, newRecoveryData) == 0x12B10);
static_assert(offsetof(PlayerActorDataDante, newDevilModels) == 0x12DB0);
static_assert(offsetof(PlayerActorDataDante, newBodyPartData) == 0x12DD0);
static_assert(offsetof(PlayerActorDataDante, newSubmodelData) == 0x13D90);
static_assert(offsetof(PlayerActorDataDante, newSubmodelInit) == 0x19010);
static_assert(offsetof(PlayerActorDataDante, newModelShadowData) == 0x19020);
static_assert(offsetof(PlayerActorDataDante, newSubmodelShadowData) == 0x194A0);
static_assert(offsetof(PlayerActorDataDante, newDevilModelPhysicsMetadataPool) == 0x19CE0);
static_assert(offsetof(PlayerActorDataDante, newDevilSubmodelPhysicsData) == 0x1A280);
static_assert(offsetof(PlayerActorDataDante, newDevilSubmodelPhysicsLinkData) == 0x1ABE0);
static_assert(offsetof(PlayerActorDataDante, newWeapons) == 0x1C9E0);
static_assert(offsetof(PlayerActorDataDante, newWeaponDataAddr) == 0x1C9F0);
static_assert(offsetof(PlayerActorDataDante, newWeaponStatus) == 0x1CA40);
static_assert(offsetof(PlayerActorDataDante, newWeaponLevels) == 0x1CA70);
static_assert(offsetof(PlayerActorDataDante, newWeaponTimers) == 0x1CAA0);
static_assert(offsetof(PlayerActorDataDante, newIsClone) == 0x1CAC8);
static_assert(offsetof(PlayerActorDataDante, newPlayerIndex) == 0x1CACC);
static_assert(offsetof(PlayerActorDataDante, newCharacterIndex) == 0x1CACD);
static_assert(offsetof(PlayerActorDataDante, newEntityIndex) == 0x1CACE);
static_assert(offsetof(PlayerActorDataDante, newForceFiles) == 0x1CACF);
static_assert(offsetof(PlayerActorDataDante, newForceFilesCharacter) == 0x1CAD0);
static_assert(offsetof(PlayerActorDataDante, newForceFilesCostume) == 0x1CAD1);
static_assert(offsetof(PlayerActorDataDante, newEnableVisibility) == 0x1CAD2);
static_assert(offsetof(PlayerActorDataDante, newGamepad) == 0x1CAD3);
static_assert(offsetof(PlayerActorDataDante, newButtonMask) == 0x1CAD4);
static_assert(offsetof(PlayerActorDataDante, newEnableRightStick) == 0x1CAD6);
static_assert(offsetof(PlayerActorDataDante, newEnableLeftStick) == 0x1CAD7);
static_assert(offsetof(PlayerActorDataDante, newQuickDrive) == 0x1CAD8);
static_assert(offsetof(PlayerActorDataDante, newEnableCollision) == 0x1CAD9);
static_assert(offsetof(PlayerActorDataDante, newActorLoopRun) == 0x1CADA);
static_assert(offsetof(PlayerActorDataDante, newAirHikeCount) == 0x1CADB);
static_assert(offsetof(PlayerActorDataDante, newKickJumpCount) == 0x1CADC);
static_assert(offsetof(PlayerActorDataDante, newWallHikeCount) == 0x1CADD);
static_assert(offsetof(PlayerActorDataDante, newDashCount) == 0x1CADE);
static_assert(offsetof(PlayerActorDataDante, newSkyStarCount) == 0x1CADF);
static_assert(offsetof(PlayerActorDataDante, newAirTrickCount) == 0x1CAE0);
static_assert(offsetof(PlayerActorDataDante, newTrickUpCount) == 0x1CAE1);
static_assert(offsetof(PlayerActorDataDante, newTrickDownCount) == 0x1CAE2);
static_assert(offsetof(PlayerActorDataDante, newAirStingerCount) == 0x1CAE3);
static_assert(offsetof(PlayerActorDataDante, newAirRisingSunCount) == 0x1CAE4);
static_assert(offsetof(PlayerActorDataDante, newEffectIndices) == 0x1CAF0);
static_assert(offsetof(PlayerActorDataDante, newLastVar) == 0x1CB20);

struct PlayerActorDataBob : PlayerActorDataBase {
    _(17280);
    uint32 newFirstVar; // 0xB8C0
    _(12);
    ModelData newModelData[6];                           // 0xB8D0
    PhysicsMetadata* newModelPhysicsMetadataPool[7][24]; // 0xE5D0
    Size_32 newModelAllocationData[512];                 // 0xEB10
    RecoveryData newRecoveryData[6];                     // 0x12B10
    uint32 newDevilModels[6];                            // 0x12DB0
    _(8);
    BodyPartData newBodyPartData[7][2]; // 0x12DD0
    ModelData newSubmodelData[11];      // 0x13D90
    bool newSubmodelInit[11];           // 0x19010
    _(5);
    ShadowData newModelShadowData[6];                         // 0x19020
    ShadowData newSubmodelShadowData[11];                     // 0x194A0
    PhysicsMetadata* newDevilModelPhysicsMetadataPool[5][36]; // 0x19CE0
    PhysicsData newDevilSubmodelPhysicsData[10];              // 0x1A280
    PhysicsLinkData newDevilSubmodelPhysicsLinkData[10][4];   // 0x1ABE0
    uint8 newWeapons[10];                                     // 0x1C9E0
    _(6);
    WeaponData* newWeaponDataAddr[10]; // 0x1C9F0
    uint32 newWeaponStatus[10];        // 0x1CA40
    _(8);
    uint32 newWeaponLevels[10]; // 0x1CA70
    _(8);
    float newWeaponTimers[10];    // 0x1CAA0
    bool32 newIsClone;            // 0x1CAC8
    uint8 newPlayerIndex;         // 0x1CACC
    uint8 newCharacterIndex;      // 0x1CACD
    uint8 newEntityIndex;         // 0x1CACE
    bool newForceFiles;           // 0x1CACF
    uint8 newForceFilesCharacter; // 0x1CAD0
    uint8 newForceFilesCostume;   // 0x1CAD1
    bool newEnableVisibility;     // 0x1CAD2
    uint8 newGamepad;             // 0x1CAD3
    byte16 newButtonMask;         // 0x1CAD4
    bool newEnableRightStick;     // 0x1CAD6
    bool newEnableLeftStick;      // 0x1CAD7
    bool newQuickDrive;           // 0x1CAD8
    bool newEnableCollision;      // 0x1CAD9
    bool newActorLoopRun;         // 0x1CADA
    uint8 newAirHikeCount;        // 0x1CADB
    uint8 newKickJumpCount;       // 0x1CADC
    uint8 newWallHikeCount;       // 0x1CADD
    uint8 newDashCount;           // 0x1CADE
    uint8 newSkyStarCount;        // 0x1CADF
    uint8 newAirTrickCount;       // 0x1CAE0
    uint8 newTrickUpCount;        // 0x1CAE1
    uint8 newTrickDownCount;      // 0x1CAE2
    uint8 newAirStingerCount;     // 0x1CAE3
    uint8 newAirRisingSunCount;   // 0x1CAE4
    _(11);
    uint32 newEffectIndices[12]; // 0x1CAF0
    uint32 newLastVar;           // 0x1CB20
};

static_assert(offsetof(PlayerActorDataBob, newFirstVar) == 0xB8C0);
static_assert(offsetof(PlayerActorDataBob, newModelData) == 0xB8D0);
static_assert(offsetof(PlayerActorDataBob, newModelPhysicsMetadataPool) == 0xE5D0);
static_assert(offsetof(PlayerActorDataBob, newModelAllocationData) == 0xEB10);
static_assert(offsetof(PlayerActorDataBob, newRecoveryData) == 0x12B10);
static_assert(offsetof(PlayerActorDataBob, newDevilModels) == 0x12DB0);
static_assert(offsetof(PlayerActorDataBob, newBodyPartData) == 0x12DD0);
static_assert(offsetof(PlayerActorDataBob, newSubmodelData) == 0x13D90);
static_assert(offsetof(PlayerActorDataBob, newSubmodelInit) == 0x19010);
static_assert(offsetof(PlayerActorDataBob, newModelShadowData) == 0x19020);
static_assert(offsetof(PlayerActorDataBob, newSubmodelShadowData) == 0x194A0);
static_assert(offsetof(PlayerActorDataBob, newDevilModelPhysicsMetadataPool) == 0x19CE0);
static_assert(offsetof(PlayerActorDataBob, newDevilSubmodelPhysicsData) == 0x1A280);
static_assert(offsetof(PlayerActorDataBob, newDevilSubmodelPhysicsLinkData) == 0x1ABE0);
static_assert(offsetof(PlayerActorDataBob, newWeapons) == 0x1C9E0);
static_assert(offsetof(PlayerActorDataBob, newWeaponDataAddr) == 0x1C9F0);
static_assert(offsetof(PlayerActorDataBob, newWeaponStatus) == 0x1CA40);
static_assert(offsetof(PlayerActorDataBob, newWeaponLevels) == 0x1CA70);
static_assert(offsetof(PlayerActorDataBob, newWeaponTimers) == 0x1CAA0);
static_assert(offsetof(PlayerActorDataBob, newIsClone) == 0x1CAC8);
static_assert(offsetof(PlayerActorDataBob, newPlayerIndex) == 0x1CACC);
static_assert(offsetof(PlayerActorDataBob, newCharacterIndex) == 0x1CACD);
static_assert(offsetof(PlayerActorDataBob, newEntityIndex) == 0x1CACE);
static_assert(offsetof(PlayerActorDataBob, newForceFiles) == 0x1CACF);
static_assert(offsetof(PlayerActorDataBob, newForceFilesCharacter) == 0x1CAD0);
static_assert(offsetof(PlayerActorDataBob, newForceFilesCostume) == 0x1CAD1);
static_assert(offsetof(PlayerActorDataBob, newEnableVisibility) == 0x1CAD2);
static_assert(offsetof(PlayerActorDataBob, newGamepad) == 0x1CAD3);
static_assert(offsetof(PlayerActorDataBob, newButtonMask) == 0x1CAD4);
static_assert(offsetof(PlayerActorDataBob, newEnableRightStick) == 0x1CAD6);
static_assert(offsetof(PlayerActorDataBob, newEnableLeftStick) == 0x1CAD7);
static_assert(offsetof(PlayerActorDataBob, newQuickDrive) == 0x1CAD8);
static_assert(offsetof(PlayerActorDataBob, newEnableCollision) == 0x1CAD9);
static_assert(offsetof(PlayerActorDataBob, newActorLoopRun) == 0x1CADA);
static_assert(offsetof(PlayerActorDataBob, newAirHikeCount) == 0x1CADB);
static_assert(offsetof(PlayerActorDataBob, newKickJumpCount) == 0x1CADC);
static_assert(offsetof(PlayerActorDataBob, newWallHikeCount) == 0x1CADD);
static_assert(offsetof(PlayerActorDataBob, newDashCount) == 0x1CADE);
static_assert(offsetof(PlayerActorDataBob, newSkyStarCount) == 0x1CADF);
static_assert(offsetof(PlayerActorDataBob, newAirTrickCount) == 0x1CAE0);
static_assert(offsetof(PlayerActorDataBob, newTrickUpCount) == 0x1CAE1);
static_assert(offsetof(PlayerActorDataBob, newTrickDownCount) == 0x1CAE2);
static_assert(offsetof(PlayerActorDataBob, newAirStingerCount) == 0x1CAE3);
static_assert(offsetof(PlayerActorDataBob, newAirRisingSunCount) == 0x1CAE4);
static_assert(offsetof(PlayerActorDataBob, newEffectIndices) == 0x1CAF0);
static_assert(offsetof(PlayerActorDataBob, newLastVar) == 0x1CB20);

struct PlayerActorDataLady : PlayerActorDataBase {
    _(17280);
    uint32 newFirstVar; // 0xB8C0
    _(12);
    ModelData newModelData[6];                           // 0xB8D0
    PhysicsMetadata* newModelPhysicsMetadataPool[7][24]; // 0xE5D0
    Size_32 newModelAllocationData[512];                 // 0xEB10
    RecoveryData newRecoveryData[6];                     // 0x12B10
    uint32 newDevilModels[6];                            // 0x12DB0
    _(8);
    BodyPartData newBodyPartData[7][2]; // 0x12DD0
    ModelData newSubmodelData[11];      // 0x13D90
    bool newSubmodelInit[11];           // 0x19010
    _(5);
    ShadowData newModelShadowData[6];                         // 0x19020
    ShadowData newSubmodelShadowData[11];                     // 0x194A0
    PhysicsMetadata* newDevilModelPhysicsMetadataPool[5][36]; // 0x19CE0
    PhysicsData newDevilSubmodelPhysicsData[10];              // 0x1A280
    PhysicsLinkData newDevilSubmodelPhysicsLinkData[10][4];   // 0x1ABE0
    uint8 newWeapons[10];                                     // 0x1C9E0
    _(6);
    WeaponData* newWeaponDataAddr[10]; // 0x1C9F0
    uint32 newWeaponStatus[10];        // 0x1CA40
    _(8);
    uint32 newWeaponLevels[10]; // 0x1CA70
    _(8);
    float newWeaponTimers[10];    // 0x1CAA0
    bool32 newIsClone;            // 0x1CAC8
    uint8 newPlayerIndex;         // 0x1CACC
    uint8 newCharacterIndex;      // 0x1CACD
    uint8 newEntityIndex;         // 0x1CACE
    bool newForceFiles;           // 0x1CACF
    uint8 newForceFilesCharacter; // 0x1CAD0
    uint8 newForceFilesCostume;   // 0x1CAD1
    bool newEnableVisibility;     // 0x1CAD2
    uint8 newGamepad;             // 0x1CAD3
    byte16 newButtonMask;         // 0x1CAD4
    bool newEnableRightStick;     // 0x1CAD6
    bool newEnableLeftStick;      // 0x1CAD7
    bool newQuickDrive;           // 0x1CAD8
    bool newEnableCollision;      // 0x1CAD9
    bool newActorLoopRun;         // 0x1CADA
    uint8 newAirHikeCount;        // 0x1CADB
    uint8 newKickJumpCount;       // 0x1CADC
    uint8 newWallHikeCount;       // 0x1CADD
    uint8 newDashCount;           // 0x1CADE
    uint8 newSkyStarCount;        // 0x1CADF
    uint8 newAirTrickCount;       // 0x1CAE0
    uint8 newTrickUpCount;        // 0x1CAE1
    uint8 newTrickDownCount;      // 0x1CAE2
    uint8 newAirStingerCount;     // 0x1CAE3
    uint8 newAirRisingSunCount;   // 0x1CAE4
    _(11);
    uint32 newEffectIndices[12]; // 0x1CAF0
    uint32 newLastVar;           // 0x1CB20
};

static_assert(offsetof(PlayerActorDataLady, newFirstVar) == 0xB8C0);
static_assert(offsetof(PlayerActorDataLady, newModelData) == 0xB8D0);
static_assert(offsetof(PlayerActorDataLady, newModelPhysicsMetadataPool) == 0xE5D0);
static_assert(offsetof(PlayerActorDataLady, newModelAllocationData) == 0xEB10);
static_assert(offsetof(PlayerActorDataLady, newRecoveryData) == 0x12B10);
static_assert(offsetof(PlayerActorDataLady, newDevilModels) == 0x12DB0);
static_assert(offsetof(PlayerActorDataLady, newBodyPartData) == 0x12DD0);
static_assert(offsetof(PlayerActorDataLady, newSubmodelData) == 0x13D90);
static_assert(offsetof(PlayerActorDataLady, newSubmodelInit) == 0x19010);
static_assert(offsetof(PlayerActorDataLady, newModelShadowData) == 0x19020);
static_assert(offsetof(PlayerActorDataLady, newSubmodelShadowData) == 0x194A0);
static_assert(offsetof(PlayerActorDataLady, newDevilModelPhysicsMetadataPool) == 0x19CE0);
static_assert(offsetof(PlayerActorDataLady, newDevilSubmodelPhysicsData) == 0x1A280);
static_assert(offsetof(PlayerActorDataLady, newDevilSubmodelPhysicsLinkData) == 0x1ABE0);
static_assert(offsetof(PlayerActorDataLady, newWeapons) == 0x1C9E0);
static_assert(offsetof(PlayerActorDataLady, newWeaponDataAddr) == 0x1C9F0);
static_assert(offsetof(PlayerActorDataLady, newWeaponStatus) == 0x1CA40);
static_assert(offsetof(PlayerActorDataLady, newWeaponLevels) == 0x1CA70);
static_assert(offsetof(PlayerActorDataLady, newWeaponTimers) == 0x1CAA0);
static_assert(offsetof(PlayerActorDataLady, newIsClone) == 0x1CAC8);
static_assert(offsetof(PlayerActorDataLady, newPlayerIndex) == 0x1CACC);
static_assert(offsetof(PlayerActorDataLady, newCharacterIndex) == 0x1CACD);
static_assert(offsetof(PlayerActorDataLady, newEntityIndex) == 0x1CACE);
static_assert(offsetof(PlayerActorDataLady, newForceFiles) == 0x1CACF);
static_assert(offsetof(PlayerActorDataLady, newForceFilesCharacter) == 0x1CAD0);
static_assert(offsetof(PlayerActorDataLady, newForceFilesCostume) == 0x1CAD1);
static_assert(offsetof(PlayerActorDataLady, newEnableVisibility) == 0x1CAD2);
static_assert(offsetof(PlayerActorDataLady, newGamepad) == 0x1CAD3);
static_assert(offsetof(PlayerActorDataLady, newButtonMask) == 0x1CAD4);
static_assert(offsetof(PlayerActorDataLady, newEnableRightStick) == 0x1CAD6);
static_assert(offsetof(PlayerActorDataLady, newEnableLeftStick) == 0x1CAD7);
static_assert(offsetof(PlayerActorDataLady, newQuickDrive) == 0x1CAD8);
static_assert(offsetof(PlayerActorDataLady, newEnableCollision) == 0x1CAD9);
static_assert(offsetof(PlayerActorDataLady, newActorLoopRun) == 0x1CADA);
static_assert(offsetof(PlayerActorDataLady, newAirHikeCount) == 0x1CADB);
static_assert(offsetof(PlayerActorDataLady, newKickJumpCount) == 0x1CADC);
static_assert(offsetof(PlayerActorDataLady, newWallHikeCount) == 0x1CADD);
static_assert(offsetof(PlayerActorDataLady, newDashCount) == 0x1CADE);
static_assert(offsetof(PlayerActorDataLady, newSkyStarCount) == 0x1CADF);
static_assert(offsetof(PlayerActorDataLady, newAirTrickCount) == 0x1CAE0);
static_assert(offsetof(PlayerActorDataLady, newTrickUpCount) == 0x1CAE1);
static_assert(offsetof(PlayerActorDataLady, newTrickDownCount) == 0x1CAE2);
static_assert(offsetof(PlayerActorDataLady, newAirStingerCount) == 0x1CAE3);
static_assert(offsetof(PlayerActorDataLady, newAirRisingSunCount) == 0x1CAE4);
static_assert(offsetof(PlayerActorDataLady, newEffectIndices) == 0x1CAF0);
static_assert(offsetof(PlayerActorDataLady, newLastVar) == 0x1CB20);

struct PlayerActorDataVergil : PlayerActorDataBase {
    ModelData submodelData[5]; // 0x7540
    bool submodelInit[5];      // 0x9AC0
    _(43);
    ShadowData modelShadowData[3];                    // 0x9AF0
    ShadowData submodelShadowData[5];                 // 0x9D30
    PhysicsMetadata* submodelPhysicsMetadataPool[39]; // 0xA0F0
    _(8);
    PhysicsData submodelPhysicsData; // 0xA230
    _(4896);
    ModelMetadata modelMetadata[6]; // 0xB640
    _(160);
    uint32 newFirstVar; // 0xB8C0
    _(12);
    ModelData newModelData[6];                           // 0xB8D0
    PhysicsMetadata* newModelPhysicsMetadataPool[7][24]; // 0xE5D0
    Size_32 newModelAllocationData[512];                 // 0xEB10
    RecoveryData newRecoveryData[6];                     // 0x12B10
    uint32 newDevilModels[6];                            // 0x12DB0
    _(8);
    BodyPartData newBodyPartData[7][2]; // 0x12DD0
    ModelData newSubmodelData[11];      // 0x13D90
    bool newSubmodelInit[11];           // 0x19010
    _(5);
    ShadowData newModelShadowData[6];                         // 0x19020
    ShadowData newSubmodelShadowData[11];                     // 0x194A0
    PhysicsMetadata* newDevilModelPhysicsMetadataPool[5][36]; // 0x19CE0
    PhysicsData newDevilSubmodelPhysicsData[10];              // 0x1A280
    PhysicsLinkData newDevilSubmodelPhysicsLinkData[10][4];   // 0x1ABE0
    uint8 newWeapons[10];                                     // 0x1C9E0
    _(6);
    WeaponData* newWeaponDataAddr[10]; // 0x1C9F0
    uint32 newWeaponStatus[10];        // 0x1CA40
    _(8);
    uint32 newWeaponLevels[10]; // 0x1CA70
    _(8);
    float newWeaponTimers[10];    // 0x1CAA0
    bool32 newIsClone;            // 0x1CAC8
    uint8 newPlayerIndex;         // 0x1CACC
    uint8 newCharacterIndex;      // 0x1CACD
    uint8 newEntityIndex;         // 0x1CACE
    bool newForceFiles;           // 0x1CACF
    uint8 newForceFilesCharacter; // 0x1CAD0
    uint8 newForceFilesCostume;   // 0x1CAD1
    bool newEnableVisibility;     // 0x1CAD2
    uint8 newGamepad;             // 0x1CAD3
    byte16 newButtonMask;         // 0x1CAD4
    bool newEnableRightStick;     // 0x1CAD6
    bool newEnableLeftStick;      // 0x1CAD7
    bool newQuickDrive;           // 0x1CAD8
    bool newEnableCollision;      // 0x1CAD9
    bool newActorLoopRun;         // 0x1CADA
    uint8 newAirHikeCount;        // 0x1CADB
    uint8 newKickJumpCount;       // 0x1CADC
    uint8 newWallHikeCount;       // 0x1CADD
    uint8 newDashCount;           // 0x1CADE
    uint8 newSkyStarCount;        // 0x1CADF
    uint8 newAirTrickCount;       // 0x1CAE0
    uint8 newTrickUpCount;        // 0x1CAE1
    uint8 newTrickDownCount;      // 0x1CAE2
    uint8 newAirStingerCount;     // 0x1CAE3
    uint8 newAirRisingSunCount;   // 0x1CAE4
    _(11);
    uint32 newEffectIndices[12]; // 0x1CAF0
    uint32 newLastVar;           // 0x1CB20
};

static_assert(offsetof(PlayerActorDataVergil, submodelData) == 0x7540);
static_assert(offsetof(PlayerActorDataVergil, submodelInit) == 0x9AC0);
static_assert(offsetof(PlayerActorDataVergil, modelShadowData) == 0x9AF0);
static_assert(offsetof(PlayerActorDataVergil, submodelShadowData) == 0x9D30);
static_assert(offsetof(PlayerActorDataVergil, submodelPhysicsMetadataPool) == 0xA0F0);
static_assert(offsetof(PlayerActorDataVergil, submodelPhysicsData) == 0xA230);
static_assert(offsetof(PlayerActorDataVergil, modelMetadata) == 0xB640);
static_assert(offsetof(PlayerActorDataVergil, newFirstVar) == 0xB8C0);
static_assert(offsetof(PlayerActorDataVergil, newModelData) == 0xB8D0);
static_assert(offsetof(PlayerActorDataVergil, newModelPhysicsMetadataPool) == 0xE5D0);
static_assert(offsetof(PlayerActorDataVergil, newModelAllocationData) == 0xEB10);
static_assert(offsetof(PlayerActorDataVergil, newRecoveryData) == 0x12B10);
static_assert(offsetof(PlayerActorDataVergil, newDevilModels) == 0x12DB0);
static_assert(offsetof(PlayerActorDataVergil, newBodyPartData) == 0x12DD0);
static_assert(offsetof(PlayerActorDataVergil, newSubmodelData) == 0x13D90);
static_assert(offsetof(PlayerActorDataVergil, newSubmodelInit) == 0x19010);
static_assert(offsetof(PlayerActorDataVergil, newModelShadowData) == 0x19020);
static_assert(offsetof(PlayerActorDataVergil, newSubmodelShadowData) == 0x194A0);
static_assert(offsetof(PlayerActorDataVergil, newDevilModelPhysicsMetadataPool) == 0x19CE0);
static_assert(offsetof(PlayerActorDataVergil, newDevilSubmodelPhysicsData) == 0x1A280);
static_assert(offsetof(PlayerActorDataVergil, newDevilSubmodelPhysicsLinkData) == 0x1ABE0);
static_assert(offsetof(PlayerActorDataVergil, newWeapons) == 0x1C9E0);
static_assert(offsetof(PlayerActorDataVergil, newWeaponDataAddr) == 0x1C9F0);
static_assert(offsetof(PlayerActorDataVergil, newWeaponStatus) == 0x1CA40);
static_assert(offsetof(PlayerActorDataVergil, newWeaponLevels) == 0x1CA70);
static_assert(offsetof(PlayerActorDataVergil, newWeaponTimers) == 0x1CAA0);
static_assert(offsetof(PlayerActorDataVergil, newIsClone) == 0x1CAC8);
static_assert(offsetof(PlayerActorDataVergil, newPlayerIndex) == 0x1CACC);
static_assert(offsetof(PlayerActorDataVergil, newCharacterIndex) == 0x1CACD);
static_assert(offsetof(PlayerActorDataVergil, newEntityIndex) == 0x1CACE);
static_assert(offsetof(PlayerActorDataVergil, newForceFiles) == 0x1CACF);
static_assert(offsetof(PlayerActorDataVergil, newForceFilesCharacter) == 0x1CAD0);
static_assert(offsetof(PlayerActorDataVergil, newForceFilesCostume) == 0x1CAD1);
static_assert(offsetof(PlayerActorDataVergil, newEnableVisibility) == 0x1CAD2);
static_assert(offsetof(PlayerActorDataVergil, newGamepad) == 0x1CAD3);
static_assert(offsetof(PlayerActorDataVergil, newButtonMask) == 0x1CAD4);
static_assert(offsetof(PlayerActorDataVergil, newEnableRightStick) == 0x1CAD6);
static_assert(offsetof(PlayerActorDataVergil, newEnableLeftStick) == 0x1CAD7);
static_assert(offsetof(PlayerActorDataVergil, newQuickDrive) == 0x1CAD8);
static_assert(offsetof(PlayerActorDataVergil, newEnableCollision) == 0x1CAD9);
static_assert(offsetof(PlayerActorDataVergil, newActorLoopRun) == 0x1CADA);
static_assert(offsetof(PlayerActorDataVergil, newAirHikeCount) == 0x1CADB);
static_assert(offsetof(PlayerActorDataVergil, newKickJumpCount) == 0x1CADC);
static_assert(offsetof(PlayerActorDataVergil, newWallHikeCount) == 0x1CADD);
static_assert(offsetof(PlayerActorDataVergil, newDashCount) == 0x1CADE);
static_assert(offsetof(PlayerActorDataVergil, newSkyStarCount) == 0x1CADF);
static_assert(offsetof(PlayerActorDataVergil, newAirTrickCount) == 0x1CAE0);
static_assert(offsetof(PlayerActorDataVergil, newTrickUpCount) == 0x1CAE1);
static_assert(offsetof(PlayerActorDataVergil, newTrickDownCount) == 0x1CAE2);
static_assert(offsetof(PlayerActorDataVergil, newAirStingerCount) == 0x1CAE3);
static_assert(offsetof(PlayerActorDataVergil, newAirRisingSunCount) == 0x1CAE4);
static_assert(offsetof(PlayerActorDataVergil, newEffectIndices) == 0x1CAF0);
static_assert(offsetof(PlayerActorDataVergil, newLastVar) == 0x1CB20);

namespace CREATE_EFFECT_BONE_LOOKUP {
constexpr uint32 BONES_PER_MODEL_VARIANT = 0x18;
constexpr uint32 BASE_POOL_MODEL_VARIANTS = 4;
constexpr uint32 NEW_POOL_MODEL_VARIANTS = 7;
constexpr uint32 BASE_POOL_BONE_SLOTS = BASE_POOL_MODEL_VARIANTS * BONES_PER_MODEL_VARIANT;
constexpr uint32 NEW_POOL_BONE_SLOTS = NEW_POOL_MODEL_VARIANTS * BONES_PER_MODEL_VARIANT;

inline uint32 GetCreateEffectBoneSlot(const PlayerActorData& actorData, uint32 effectBoneIdx) {
    // Mirrors CreateEffect.asm logic:
    // if devil trigger model or clone model is in use, offset by 0x18 * activeModelIndexMirror.
    if (actorData.devil || actorData.newEntityIndex != ENTITY::MAIN) {
        return effectBoneIdx + (BONES_PER_MODEL_VARIANT * actorData.activeModelIndexMirror);
    }

    return effectBoneIdx;
}

inline PhysicsMetadata* GetBoneMetadataFromBasePool(PlayerActorDataBase& actorDataBase, uint32 boneSlot) {
    if (boneSlot >= BASE_POOL_BONE_SLOTS) {
        return nullptr;
    }

    auto* flatPool = &actorDataBase.modelPhysicsMetadataPool[0][0];
    return flatPool[boneSlot];
}

inline PhysicsMetadata* GetBoneMetadataFromNewPool(PlayerActorData& actorData, uint32 boneSlot) {
    if (boneSlot >= NEW_POOL_BONE_SLOTS) {
        return nullptr;
    }

    auto* flatPool = &actorData.newModelPhysicsMetadataPool[0][0];
    return flatPool[boneSlot];
}

inline PhysicsData* GetBonePhysicsData(PhysicsMetadata* boneMetadata) {
    // CreateEffect uses [boneMetadata + 0x110], which maps to PhysicsMetadata::physicsData.
    return boneMetadata ? boneMetadata->physicsData : nullptr;
}
}

class CGenerator {
public:
	char pad_0000[24]; //0x0000
	float speed; //0x0018
	char pad_001C[44]; //0x001C
	uintptr_t itselfBaseAddr; //0x0048
	char pad_0050[96]; //0x0050
	vec4 position; //0x00B0
	Matrix44Ptr* matrixPtr; //0x00C0
	char pad_00C8[24]; //0x00C8
	uint32_t color; //0x00E0
	char pad_00E4[28]; //0x00E4
}; //Size: 0x0100

static_assert(offsetof(CGenerator, speed) == 0x18);
static_assert(offsetof(CGenerator, itselfBaseAddr) == 0x48);
static_assert(offsetof(CGenerator, position) == 0xB0);
static_assert(offsetof(CGenerator, matrixPtr) == 0xC0);
static_assert(offsetof(CGenerator, color) == 0xE0);

struct CValue_t { // 0x150, PlayVFX group 3 work object (CValue)
    void* vftable; // 0x00
    uint8 state; // 0x08
    _(7);
    uint32 speedMask; // 0x10
    float speed; // 0x14
    float speedScale; // 0x18
    uint32 lifeState; // 0x1C
    _(0x10);
    CValue_t* next; // 0x30 CWork layer list link
    _(0x28);
    int32 endSignal; // 0x60
    uint8 paused; // 0x64
    uint8 ownerFlag; // 0x65
    uint8 hidden; // 0x66
    _(1);
    int32 group; // 0x68
    uint16 index; // 0x6C
    _(2);
    float startDelay; // 0x70
    _(4);
    void* owner; // 0x78
    float matrix[16]; // 0x80
    void* parentMatrix; // 0xC0
    float* spawnMatrix; // 0xC8 one-shot, composed into matrix on the first tick then cleared
    uint8 endAsLoop; // 0xD0
    _(7);
    uint32 attachFlag; // 0xD8 1 = native attachment
    uint32 colorMode; // 0xDC 2 = custom colour, RGB only, inherited by children
    uint32 color; // 0xE0 packed AABBGGRR
    _(0xC);
    float elapsed; // 0xF0 child delay timer
    _(4);
    void* children[8]; // 0xF8 child effect pointers
    _(0x10);
    void* dataRecord; // 0x148 VfxValueTable record
};

static_assert(offsetof(CValue_t, vftable) == 0x00);
static_assert(offsetof(CValue_t, state) == 0x08);
static_assert(offsetof(CValue_t, speedMask) == 0x10);
static_assert(offsetof(CValue_t, speed) == 0x14);
static_assert(offsetof(CValue_t, speedScale) == 0x18);
static_assert(offsetof(CValue_t, lifeState) == 0x1C);
static_assert(offsetof(CValue_t, next) == 0x30);
static_assert(offsetof(CValue_t, endSignal) == 0x60);
static_assert(offsetof(CValue_t, paused) == 0x64);
static_assert(offsetof(CValue_t, ownerFlag) == 0x65);
static_assert(offsetof(CValue_t, hidden) == 0x66);
static_assert(offsetof(CValue_t, group) == 0x68);
static_assert(offsetof(CValue_t, index) == 0x6C);
static_assert(offsetof(CValue_t, startDelay) == 0x70);
static_assert(offsetof(CValue_t, owner) == 0x78);
static_assert(offsetof(CValue_t, matrix) == 0x80);
static_assert(offsetof(CValue_t, parentMatrix) == 0xC0);
static_assert(offsetof(CValue_t, spawnMatrix) == 0xC8);
static_assert(offsetof(CValue_t, endAsLoop) == 0xD0);
static_assert(offsetof(CValue_t, attachFlag) == 0xD8);
static_assert(offsetof(CValue_t, colorMode) == 0xDC);
static_assert(offsetof(CValue_t, color) == 0xE0);
static_assert(offsetof(CValue_t, elapsed) == 0xF0);
static_assert(offsetof(CValue_t, children) == 0xF8);
static_assert(offsetof(CValue_t, dataRecord) == 0x148);
static_assert(sizeof(CValue_t) == 0x150);

struct CEfcPub_t { // 0xE0, PlayVFX2 pub work object (CEfcPub)
    _(0xA8);
    CValue_t* firstEffect; // 0xA8 slot 0, first spawned effect
    CValue_t* secondEffect; // 0xB0 slot 1, Rave 1 standalone flash
    _(8);
    PlayerActorData* owner; // 0xC0
    _(8);
    uint32 kind; // 0xD0 PlayVFX2 effect id
    _(0xC);
};

static_assert(offsetof(CEfcPub_t, firstEffect) == 0xA8);
static_assert(offsetof(CEfcPub_t, secondEffect) == 0xB0);
static_assert(offsetof(CEfcPub_t, owner) == 0xC0);
static_assert(offsetof(CEfcPub_t, kind) == 0xD0);
static_assert(sizeof(CEfcPub_t) == 0xE0);

class CPl021Shl02Actor { // JDCShl
public:
	uint8_t aliveStatus; //0x0008
	char pad_0009[11]; //0x0009
	float speed; //0x0014
	float speedMultiplier; //0x0018
	char pad_001C[44]; //0x001C
	uintptr_t itselfBaseAddr; //0x0048
	char pad_0048[16];
	uintptr_t shlVfTable; //0x0060
	char pad_0070[24];
	vec4 position; //0x0080
    char pad_0090[36];
	float facingAngle; //0x00B4
	char pad_00B8[8]; //0x00B8
	uint16_t rotation; //0x00C0
	char pad_00C2[30]; //0x00C2
	bool justFrame; //0x00E0 -- Random ass offset I chose for this flag, deosn't break anything for JDCShl. -- Berthrage
	char pad_00E1[95]; //0x00E1
	vec3 direction; //0x0140
	char pad_014C[84]; //0x014C
	float matrix[16]; //0x01A0
	CollisionDataActor collisionDataStart; //0x01E0
	char pad_01E4[176]; //0x01E4
	uintptr_t CGeneratorPtr; //0x0520
	float delay; //0x0528
	char pad_052C[4]; //0x052C
	uintptr_t playerActorAddr; //0x0530
	int8_t idk538; //0x0538
	char pad_0539[4159]; //0x0539

	virtual void DestroyJDC_sub_1401DC0C0();
	virtual void UpdateJDC_sub_1401DC620(uintptr_t shlActorAddr);
	virtual void Function2();
	virtual void Function3();
	virtual void Function4();
	virtual void Function5();
	virtual void Function6();
	virtual void Function7();
	virtual void Function8();
	virtual void Function9();
	virtual void Function10();
	virtual void Function11();
	virtual void Function12();
	virtual void Function13();
	virtual void Function14();
	virtual void Function15();
	virtual void Function16();
	virtual void Function17();
	virtual void Function18();
	virtual void Function19();
	virtual void Function20();
	virtual void Function21();
	virtual void Function22();
	virtual void Function23();
	virtual void Function24();
	virtual void Function25();
	virtual void Function26();
	virtual void Function27();
	virtual void Function28();
	virtual void Function29();
	virtual void Function30();
	virtual void Function31();
	virtual void Function32();
	virtual void Function33();
	virtual void Function34();
	virtual void Function35();
	virtual void Function36();
	virtual void Function37();
	virtual void SpawnJDCShl_sub_1401DC320(uintptr_t shlAddr);
	virtual void DestroyJDCActor_sub_1401DC0A0();
}; //Size: 0x1578

static_assert(offsetof(CPl021Shl02Actor, aliveStatus) == 0x8);
static_assert(offsetof(CPl021Shl02Actor, speed) == 0x14);
static_assert(offsetof(CPl021Shl02Actor, speedMultiplier) == 0x18);
static_assert(offsetof(CPl021Shl02Actor, itselfBaseAddr) == 0x48);
static_assert(offsetof(CPl021Shl02Actor, shlVfTable) == 0x60);
static_assert(offsetof(CPl021Shl02Actor, position) == 0x80);
static_assert(offsetof(CPl021Shl02Actor, facingAngle) == 0xB4);
static_assert(offsetof(CPl021Shl02Actor, rotation) == 0xC0);
static_assert(offsetof(CPl021Shl02Actor, justFrame) == 0xE0);
static_assert(offsetof(CPl021Shl02Actor, direction) == 0x140);
static_assert(offsetof(CPl021Shl02Actor, matrix) == 0x1A0);
static_assert(offsetof(CPl021Shl02Actor, collisionDataStart) == 0x1E0);
static_assert(offsetof(CPl021Shl02Actor, CGeneratorPtr) == 0x520);
static_assert(offsetof(CPl021Shl02Actor, delay) == 0x528);
static_assert(offsetof(CPl021Shl02Actor, playerActorAddr) == 0x530);
static_assert(sizeof(CPl021Shl02Actor) == 0x1578);

class CPl000Shl02Actor { // DriveShl 
public:
	_(8);
    uint8_t aliveStatus; //0x0008
    char pad_0009[11]; 
    float speed; //0x0014
    float speedMultiplier; //0x0018
    char pad_001C[44]; 
    uintptr_t itselfBaseAddr; //0x0048
    char pad_0048[16];
    uintptr_t shlVfTable; //0x0060
    char pad_0070[24];
    vec4 position; //0x0080
    char pad_0090[20];
	uint8 damageLevel; //0x00A4 -- Reserved from Crimson
    char pad_00A5[1179];
	uintptr_t playerActorAddr; //0x0540
};

static_assert(offsetof(CPl000Shl02Actor, aliveStatus) == 0x8);
static_assert(offsetof(CPl000Shl02Actor, speed) == 0x14);
static_assert(offsetof(CPl000Shl02Actor, speedMultiplier) == 0x18);
static_assert(offsetof(CPl000Shl02Actor, itselfBaseAddr) == 0x48);
static_assert(offsetof(CPl000Shl02Actor, shlVfTable) == 0x60);
static_assert(offsetof(CPl000Shl02Actor, position) == 0x80);
static_assert(offsetof(CPl000Shl02Actor, damageLevel) == 0xA4);
static_assert(offsetof(CPl000Shl02Actor, playerActorAddr) == 0x540);

class CPl000Shl10eActor { // NevanShl
public:
	char pad_0000[8]; //0x0000
	uint8_t aliveStatus; //0x0008
	uint8_t setTravel; //0x0009
	char pad_000A[10]; //0x000A
	float speed; //0x0014
	float speedMultiplier; //0x0018
	uint8_t state1; //0x001C
	char pad_001D[43]; //0x001D
	void* itselfBaseAddr; //0x0048
	char pad_0050[36]; //0x0050
	uint8_t state2; //0x0074
	char pad_0075[11]; //0x0075
	vec4 position; //0x0080
	char pad_0090[48]; //0x0090
	uint16_t rotation; //0x00C0
	char pad_00C2[30]; //0x00C2
	bool roseMode; //0x00E0
	char pad_00E1[191]; //0x00E1
	uint64_t collisionDataStart; //0x01A0
	char pad_01A8[128]; //0x01A8
	CollisionDataMetadata* stageProbe; //0x0228 collision slot 0, only sees the stage
	CollisionDataMetadata* attackHitbox; //0x0230 collision slot 1, the one that damages actors
	char pad_0238[513]; //0x0238
	bool randomTravelDirection; //0x0439
	char pad_043A[6]; //0x043A
	uint64_t matrixPtr; //0x0440
	char pad_0448[88]; //0x0448
	vec3 travelVelocity; //0x04A0
	char pad_04AC[4]; //0x04AC
	float travelTime; //0x04B0
	char pad_04B4[4]; //0x04B4
	float delayToInitTravel; //0x04B8
	char pad_04BC[4]; //0x04BC
	uint64_t playerActorAddr; //0x04C0
	char pad_04C8[467]; //0x04C8
}; //Size: 0x069B

static_assert(offsetof(CPl000Shl10eActor, aliveStatus) == 0x8);
static_assert(offsetof(CPl000Shl10eActor, setTravel) == 0x9);
static_assert(offsetof(CPl000Shl10eActor, speed) == 0x14);
static_assert(offsetof(CPl000Shl10eActor, speedMultiplier) == 0x18);
static_assert(offsetof(CPl000Shl10eActor, state1) == 0x1C);
static_assert(offsetof(CPl000Shl10eActor, itselfBaseAddr) == 0x48);
static_assert(offsetof(CPl000Shl10eActor, state2) == 0x74);
static_assert(offsetof(CPl000Shl10eActor, position) == 0x80);
static_assert(offsetof(CPl000Shl10eActor, rotation) == 0xC0);
static_assert(offsetof(CPl000Shl10eActor, collisionDataStart) == 0x1A0);
static_assert(offsetof(CPl000Shl10eActor, stageProbe) == 0x228);
static_assert(offsetof(CPl000Shl10eActor, attackHitbox) == 0x230);
static_assert(offsetof(CPl000Shl10eActor, roseMode) == 0xE0);
static_assert(offsetof(CPl000Shl10eActor, randomTravelDirection) == 0x439);
static_assert(offsetof(CPl000Shl10eActor, matrixPtr) == 0x440);
static_assert(offsetof(CPl000Shl10eActor, travelVelocity) == 0x4A0);
static_assert(offsetof(CPl000Shl10eActor, travelTime) == 0x4B0);
static_assert(offsetof(CPl000Shl10eActor, delayToInitTravel) == 0x4B8);
static_assert(offsetof(CPl000Shl10eActor, playerActorAddr) == 0x4C0);

class CPl021Shl01Actor { // SummonedSwordShl
public:
    _(8);
    uint8 aliveStatus; // 0x08
    uint8 formation; // 0x09
    uint8 travelState; // 0x0A
    _(9);
    float speedScale; // 0x14
    _(4);
    uint32 field1C; // 0x1C
    _(0x28);
    uintptr_t itselfBaseAddr; // 0x48
    _(0x10);
    uintptr_t shlVfTable; // 0x60
    _(0xC);
    uint32 field74; // 0x74
    uint32 characterId; // 0x78
    _(4);
    vec4 position; // 0x80
    _(0x24);
    float facingAngle; // 0xB4
    _(8);
    uint16 rotation; // 0xC0
    _(0x7E);
    vec4 direction; // 0x140
    _(0x10);
    float speed; // 0x160
    _(0x6C);
    float matrix[16]; // 0x1D0
    float collisionScale[4]; // 0x210
    CollisionDataActor collision; // 0x220
    CollisionRecord records[2]; // 0x4B0
    _(8);
    CollisionShape shapes[2]; // 0x4C0
    byte8* playerActorAddr; // 0x560
    _(0x840);
    uint32 slot; // 0xDA8
    uint32 spawnFormation; // 0xDAC
    uint32 hitFlags; // 0xDB0
    int32 collisionPause; // 0xDB4
    uint32 hitCheckEnabled; // 0xDB8
    _(4);
    vec4 targetPosition; // 0xDC0
    float lifetime; // 0xDD0
    float postWait; // 0xDD4
    _(0x10);
    uint8 startGate; // 0xDE8
    uint8 visibleRequest; // 0xDE9
    uint8 collisionOn; // 0xDEA
    uint8 fieldDEB; // 0xDEB
    uint8 fieldDEC; // 0xDEC
    uint8 hasTarget; // 0xDED
    uint8 targetCached; // 0xDEE
    uint8 fieldDEF; // 0xDEF
    uint16 forwardAngle; // 0xDF0
    uint8 levelByte; // 0xDF2
    uint8 targetIndex; // 0xDF3
    _(2);
    uint8 stageProbeEnabled; // 0xDF6
    _(9);
};

static_assert(offsetof(CPl021Shl01Actor, aliveStatus) == 0x08);
static_assert(offsetof(CPl021Shl01Actor, formation) == 0x09);
static_assert(offsetof(CPl021Shl01Actor, travelState) == 0x0A);
static_assert(offsetof(CPl021Shl01Actor, speedScale) == 0x14);
static_assert(offsetof(CPl021Shl01Actor, itselfBaseAddr) == 0x48);
static_assert(offsetof(CPl021Shl01Actor, shlVfTable) == 0x60);
static_assert(offsetof(CPl021Shl01Actor, position) == 0x80);
static_assert(offsetof(CPl021Shl01Actor, facingAngle) == 0xB4);
static_assert(offsetof(CPl021Shl01Actor, rotation) == 0xC0);
static_assert(offsetof(CPl021Shl01Actor, direction) == 0x140);
static_assert(offsetof(CPl021Shl01Actor, direction) + offsetof(vec4, z) == 0x148);
static_assert(offsetof(CPl021Shl01Actor, speed) == 0x160);
static_assert(offsetof(CPl021Shl01Actor, matrix) == 0x1D0);
static_assert(offsetof(CPl021Shl01Actor, collisionScale) == 0x210);
static_assert(offsetof(CPl021Shl01Actor, collision) == 0x220);
static_assert(offsetof(CPl021Shl01Actor, records) == 0x4B0);
static_assert(offsetof(CPl021Shl01Actor, shapes) == 0x4C0);
static_assert(offsetof(CPl021Shl01Actor, playerActorAddr) == 0x560);
static_assert(offsetof(CPl021Shl01Actor, slot) == 0xDA8);
static_assert(offsetof(CPl021Shl01Actor, spawnFormation) == 0xDAC);
static_assert(offsetof(CPl021Shl01Actor, hitFlags) == 0xDB0);
static_assert(offsetof(CPl021Shl01Actor, collisionPause) == 0xDB4);
static_assert(offsetof(CPl021Shl01Actor, hitCheckEnabled) == 0xDB8);
static_assert(offsetof(CPl021Shl01Actor, targetPosition) == 0xDC0);
static_assert(offsetof(CPl021Shl01Actor, lifetime) == 0xDD0);
static_assert(offsetof(CPl021Shl01Actor, postWait) == 0xDD4);
static_assert(offsetof(CPl021Shl01Actor, startGate) == 0xDE8);
static_assert(offsetof(CPl021Shl01Actor, visibleRequest) == 0xDE9);
static_assert(offsetof(CPl021Shl01Actor, collisionOn) == 0xDEA);
static_assert(offsetof(CPl021Shl01Actor, hasTarget) == 0xDED);
static_assert(offsetof(CPl021Shl01Actor, forwardAngle) == 0xDF0);
static_assert(offsetof(CPl021Shl01Actor, levelByte) == 0xDF2);
static_assert(offsetof(CPl021Shl01Actor, stageProbeEnabled) == 0xDF6);
static_assert(sizeof(CPl021Shl01Actor) == 0xE00);

struct EnemyActorData : ActorDataBase {
	_(152);
    byte8* CDamageAddr; // 0x160
    _(88);
    vec4 targetPositionDullahan; // 0x1C0
    _(104);
	float maxHitPointsDullahan; // 0x238
	_(756);
	float maxHitPointsChess; // 0x530
	_(220);
	float maxHitPointsBloodgoyle; // 0x610
	_(92);
    float maxHitPointsSoulEater; // 0x670
	_(424);
	float maxHitPointsDoppelganger; // 0x81C
	_(44);
	float hitPointsDoppelganger; // 0x84C
	_(552);
	float hitPointsLeviathanOther; // 0xA78 // left one max HP is 2000 and right one max hp is 1500, couldn't find a good addr that works for both
	_(120);
	float hitPointsLeviathan; // 0xAF4
	_(880);
	float hitPointsArkhamLeech; // 0xE68
	_(252);
	byte8* gigapedePartAddr; // 0xF68 // check if this is null, if isn't then it's a gigapede part and we must fetch using +95E4 / +9B60 from the gigapedePartAddr
	_(64);
	float maxHitPointsGeryon; // 0xFB0
	_(20);
	float hitPointsGeryon; // 0xFC8
	_(32);
	float maxHitPointsAgniRudra; // 0xFEC
	_(44);
	float hitPointsAgniRudra; // 0x101C
	_(640);
	float maxHitPointsArkhamLeech; // 0x12A0
	_(116);
	float hitPointsChess; // 0x1318
	_(380);
	float hitPointsBloodgoyle; // 0x1498
	_(52);
    byte8* bloodgoyleCDamageCalcAddr; // 0x14D0
    _(816);
	float hitPointsTheFallen; // 0x1808
	_(52);
	float maxHitPointsTheFallen; // 0x1840
	_(468);
	float hitPointsSoulEater; // 0x1A18
	_(2652);
	float hitPointsDullahan; // 0x2478
	_(556);
	float hitPointsArkham; // 0x26A8
	_(220);
	float maxHitPointsArkham; // 0x2788
    float healthGateHitPointsArkham; // 0x278C
	_(1692);
	float maxHitPointsHells; // 0x2E2C
	_(44);
	float hitPointsHells; // 0x2E5C
	_(1208);
	byte8* hellsCDamageCalcAddr; // 0x3318 // +10 from this addr is the stun displacement hells Struct
    _(1592);
	float hitPointsEnigma; // 0x3958
	_(36);
	vec4 targetPosition; // 0x3980 - needs to sum with 60 from ActorDataBase
    byte8* enigmaCDamageCalcAddr; // 0x3990
	_(8);
	vec4 targetPositionGreed; // 0x39A0
    _(64);
	vec4 targetPositionEnvy; // 0x39F0
    _(16);
	vec4 targetPositionAbyss; // 0x3A10
    _(244);
	float maxHitPointsEnigma; // 0x3B14
	_(1492);
    float maxHitPointsArachne; // 0x40EC
    _(128);
    float hitPointsArachne; // 0x4170
	_(452);
	float hitPointsBeowulf; // 0x4338
	_(396);
	byte8* arachneCDamageCalcAddr; // 0x44C8 
    _(288);
	float maxHitPointsBeowulf; // 0x45F0
	_(4452);
	float hitPointsLady; // 0x5758
	_(500);
	float maxHitPointsLady; // 0x5950
	_(1604);
	float hitPointsJester; // 0x5F98
	_(580);
	float maxHitPointsJester; // 0x61E0
	_(812);
    byte8* shieldedNevanAddr; // 0x6510 // +224 from this addr is currentShield amount and +A24 is maxShield amount
    _(960);
	float hitPointsNevan; // 0x68D8
	_(228);
	float maxHitPointsNevan; // 0x69C0
    _(7388);
    vec4 targetPositionHellVanguard; // 0x86A0
	_(3892);
	float maxHitPointsGigapede; // 0x95E4
	_(1496);
	float hitPointsGigapede; // 0x9BC0
	_(18028);
	float hitPointsCerberusPart1; // 0xE230 // max cerberus part1 hp is always 2400
	float hitPointsCerberusPart2Head1Red; // 0xE234 
	float hitPointsCerberusPart2Head2Green; // 0xE238
	float hitPointsCerberusPart2Head3Blue; // 0xE23C
	float hitPointsCerberusTotal; // 0xE240 // max cerberus hp is always 7200
	_(2276);
	float hitPointsVergil; // 0xEB28
	_(500);
	float maxHitPointsVergil; // 0xED20
	_(30560);
	float maxHitPointsGeryonCarriage; // 0x16484
	_(4);
	float hitPointsGeryonCarriage; // 0x1648C // detect whether aiming at carriage or horse by checking if this is 0
	_(3393524);
	float maxHitPointsCerberusTotal; // 0x352C84
	_(68424);
	float maxHitPointsCerberusPart1; // 0x3637D0 // or dmc3.exe + 5728F0
	_(151728);
	float maxHitPointsLeviathan; // 0x388884
};

static_assert(offsetof(EnemyActorData, CDamageAddr) == 0x160);
static_assert(offsetof(EnemyActorData, targetPositionDullahan) == 0x1C0);
static_assert(offsetof(EnemyActorData, maxHitPointsDullahan) == 0x238);
static_assert(offsetof(EnemyActorData, maxHitPointsChess) == 0x530);
static_assert(offsetof(EnemyActorData, maxHitPointsBloodgoyle) == 0x610);
static_assert(offsetof(EnemyActorData, maxHitPointsSoulEater) == 0x670);
static_assert(offsetof(EnemyActorData, maxHitPointsDoppelganger) == 0x81C);
static_assert(offsetof(EnemyActorData, hitPointsDoppelganger) == 0x84C);
static_assert(offsetof(EnemyActorData, hitPointsLeviathanOther) == 0xA78);
static_assert(offsetof(EnemyActorData, hitPointsLeviathan) == 0xAF4);
static_assert(offsetof(EnemyActorData, hitPointsArkhamLeech) == 0xE68);
static_assert(offsetof(EnemyActorData, gigapedePartAddr) == 0xF68);
static_assert(offsetof(EnemyActorData, maxHitPointsGeryon) == 0xFB0);
static_assert(offsetof(EnemyActorData, hitPointsGeryon) == 0xFC8);
static_assert(offsetof(EnemyActorData, maxHitPointsAgniRudra) == 0xFEC);
static_assert(offsetof(EnemyActorData, hitPointsAgniRudra) == 0x101C);
static_assert(offsetof(EnemyActorData, maxHitPointsArkhamLeech) == 0x12A0);
static_assert(offsetof(EnemyActorData, hitPointsChess) == 0x1318);
static_assert(offsetof(EnemyActorData, hitPointsBloodgoyle) == 0x1498);
static_assert(offsetof(EnemyActorData, bloodgoyleCDamageCalcAddr) == 0x14D0);
static_assert(offsetof(EnemyActorData, hitPointsTheFallen) == 0x1808);
static_assert(offsetof(EnemyActorData, maxHitPointsTheFallen) == 0x1840);
static_assert(offsetof(EnemyActorData, hitPointsSoulEater) == 0x1A18);
static_assert(offsetof(EnemyActorData, hitPointsDullahan) == 0x2478);
static_assert(offsetof(EnemyActorData, hitPointsArkham) == 0x26A8);
static_assert(offsetof(EnemyActorData, maxHitPointsArkham) == 0x2788);
static_assert(offsetof(EnemyActorData, healthGateHitPointsArkham) == 0x278C);
//const bool x = (offsetof(EnemyActorData, maxHitPointsHells) == 0x2E2C);
static_assert(offsetof(EnemyActorData, maxHitPointsHells) == 0x2E2C);
static_assert(offsetof(EnemyActorData, hitPointsHells) == 0x2E5C);
static_assert(offsetof(EnemyActorData, hellsCDamageCalcAddr) == 0x3318); 
static_assert(offsetof(EnemyActorData, hitPointsEnigma) == 0x3958);
static_assert(offsetof(EnemyActorData, targetPosition) == 0x3980);
static_assert(offsetof(EnemyActorData, enigmaCDamageCalcAddr) == 0x3990);
static_assert(offsetof(EnemyActorData, targetPositionGreed) == 0x39A0);
static_assert(offsetof(EnemyActorData, targetPositionEnvy) == 0x39F0);
static_assert(offsetof(EnemyActorData, targetPositionAbyss) == 0x3A10);
static_assert(offsetof(EnemyActorData, maxHitPointsEnigma) == 0x3B14);
static_assert(offsetof(EnemyActorData, maxHitPointsArachne) == 0x40EC);
static_assert(offsetof(EnemyActorData, hitPointsArachne) == 0x4170);
static_assert(offsetof(EnemyActorData, hitPointsBeowulf) == 0x4338);
static_assert(offsetof(EnemyActorData, arachneCDamageCalcAddr) == 0x44C8);
static_assert(offsetof(EnemyActorData, maxHitPointsBeowulf) == 0x45F0);
static_assert(offsetof(EnemyActorData, hitPointsLady) == 0x5758);
static_assert(offsetof(EnemyActorData, maxHitPointsLady) == 0x5950);
static_assert(offsetof(EnemyActorData, hitPointsJester) == 0x5F98);
static_assert(offsetof(EnemyActorData, maxHitPointsJester) == 0x61E0);
static_assert(offsetof(EnemyActorData, shieldedNevanAddr) == 0x6510);
static_assert(offsetof(EnemyActorData, hitPointsNevan) == 0x68D8);
static_assert(offsetof(EnemyActorData, maxHitPointsNevan) == 0x69C0);
static_assert(offsetof(EnemyActorData, targetPositionHellVanguard) == 0x86A0);
static_assert(offsetof(EnemyActorData, maxHitPointsGigapede) == 0x95E4);
static_assert(offsetof(EnemyActorData, hitPointsGigapede) == 0x9BC0);
static_assert(offsetof(EnemyActorData, hitPointsCerberusPart1) == 0xE230);
static_assert(offsetof(EnemyActorData, hitPointsCerberusPart2Head1Red) == 0xE234);
static_assert(offsetof(EnemyActorData, hitPointsCerberusPart2Head2Green) == 0xE238);
static_assert(offsetof(EnemyActorData, hitPointsCerberusPart2Head3Blue) == 0xE23C);
static_assert(offsetof(EnemyActorData, hitPointsCerberusTotal) == 0xE240);
static_assert(offsetof(EnemyActorData, hitPointsVergil) == 0xEB28);
static_assert(offsetof(EnemyActorData, maxHitPointsVergil) == 0xED20);
static_assert(offsetof(EnemyActorData, maxHitPointsGeryonCarriage) == 0x16484);
static_assert(offsetof(EnemyActorData, hitPointsGeryonCarriage) == 0x1648C);
static_assert(offsetof(EnemyActorData, maxHitPointsCerberusTotal) == 0x352C84);
static_assert(offsetof(EnemyActorData, maxHitPointsCerberusPart1) == 0x3637D0);
static_assert(offsetof(EnemyActorData, maxHitPointsLeviathan) == 0x388884);

struct StunDisplacementData {
	_(12);
	float displacement; // 0xC
	float stun; // 0x10
};

static_assert(offsetof(StunDisplacementData, displacement) == 0xC);
static_assert(offsetof(StunDisplacementData, stun) == 0x10);

class StunDisplacementMaxData {
public:
	char pad_0000[48]; 
	float maxStun; //0x0030
	float maxDisplacement; //0x0034
}; //Size: 0x0038

static_assert(offsetof(StunDisplacementMaxData, maxStun) == 0x30);
static_assert(offsetof(StunDisplacementMaxData, maxDisplacement) == 0x34);

class CDamage {
public:
	char pad_0000[40]; 
	byte8* CDamageCalcAddr; //0x0028
}; //Size: 0x0030

static_assert(offsetof(CDamage, CDamageCalcAddr) == 0x28);

struct CDamageCalc {
    _(8);
    StunDisplacementMaxData* maxStunDisplacementData; // 0x08
    StunDisplacementData* stunDisplacementData; // 0x10
};

static_assert(offsetof(CDamageCalc, maxStunDisplacementData) == 0x08);
static_assert(offsetof(CDamageCalc, stunDisplacementData) == 0x10);


struct ShieldedNevanData {
    _(548);
	float currentShield; // 0x224
    _(2044);
	float maxShield; // 0xA24
};

static_assert(offsetof(ShieldedNevanData, currentShield) == 0x224);
static_assert(offsetof(ShieldedNevanData, maxShield) == 0xA24);

struct EnemyActorDataPride : ActorDataBase {
    _(11620);
    float maxHitPoints; // 0x2E2C
    _(44);
    float hitPoints; // 0x2E5C
    _(3028);
    uint32 event; // 0x3A34
    uint8 state;  // 0x3A38
};

static_assert(offsetof(EnemyActorDataPride, maxHitPoints) == 0x2E2C);
static_assert(offsetof(EnemyActorDataPride, hitPoints) == 0x2E5C);
static_assert(offsetof(EnemyActorDataPride, event) == 0x3A34);
static_assert(offsetof(EnemyActorDataPride, state) == 0x3A38);

struct EnemyActorDataLady : ActorDataBase {
    _(21400);
    CollisionDataActor collisionData; // 0x5460
    _(104);
    float hitPoints; // 0x5758
    _(556);
    uint32 event; // 0x5988
    _(8);
    uint8 state; // 0x5994
    _(11);
    uint32 pistolBullets; // 0x59A0
    _(12);
    uint32 grenades; // 0x59B0
    _(4);
    uint32 smgBullets; // 0x59B8
    _(4);
    vec4 nextPosition; // 0x59C0
    _(76);
    uint32 phase;     // 0x5A1C
    uint16 rotation2; // 0x5A20
    _(12);
    bool friendly; // 0x5A2E
    _(97);
    uint32 pistolRounds; // 0x5A90
};

static_assert(offsetof(EnemyActorDataLady, collisionData) == 0x5460);
static_assert(offsetof(EnemyActorDataLady, hitPoints) == 0x5758);
static_assert(offsetof(EnemyActorDataLady, event) == 0x5988);
static_assert(offsetof(EnemyActorDataLady, state) == 0x5994);
static_assert(offsetof(EnemyActorDataLady, pistolBullets) == 0x59A0);
static_assert(offsetof(EnemyActorDataLady, grenades) == 0x59B0);
static_assert(offsetof(EnemyActorDataLady, smgBullets) == 0x59B8);
static_assert(offsetof(EnemyActorDataLady, nextPosition) == 0x59C0);
static_assert(offsetof(EnemyActorDataLady, phase) == 0x5A1C);
static_assert(offsetof(EnemyActorDataLady, rotation2) == 0x5A20);
static_assert(offsetof(EnemyActorDataLady, friendly) == 0x5A2E);
static_assert(offsetof(EnemyActorDataLady, pistolRounds) == 0x5A90);

struct EnemyActorDataVergil : ActorDataBase {
    _(272);
    float nextEventTimer; // 0x1D8
    _(58964);
    CollisionDataActor collisionData; // 0xE830
    _(104);
    float hitPoints; // 0xEB28
    _(584);
    uint32 event; // 0xED74
    _(8);
    uint32 var_ED80; // 0xED80
    uint8 state;     // 0xED84
    _(391);
    uint32 variant; // 0xEF0C
    _(9);
    bool toggleDevil; // 0xEF19
    _(1);
    bool devil; // 0xEF1B
};

static_assert(offsetof(EnemyActorDataVergil, nextEventTimer) == 0x1D8);
static_assert(offsetof(EnemyActorDataVergil, collisionData) == 0xE830);
static_assert(offsetof(EnemyActorDataVergil, hitPoints) == 0xEB28);
static_assert(offsetof(EnemyActorDataVergil, event) == 0xED74);
static_assert(offsetof(EnemyActorDataVergil, var_ED80) == 0xED80);
static_assert(offsetof(EnemyActorDataVergil, state) == 0xED84);
static_assert(offsetof(EnemyActorDataVergil, variant) == 0xEF0C);
static_assert(offsetof(EnemyActorDataVergil, toggleDevil) == 0xEF19);
static_assert(offsetof(EnemyActorDataVergil, devil) == 0xEF1B);

// $ActorDataEnd

struct ConfigCreateEnemyActorData {
    uint32 enemy;
    uint32 variant;
    vec4 position;
    uint16 rotation;
    bool useMainActorData = true;
    uint16 spawnMethod;
};

// $CreateEnemyActorDataStart

struct CreateEnemyActorData {
    uint32 enemy; // 0
    _(12);
    vec4 position;      // 0x10
    uint16 rotation;    // 0x20
    uint16 spawnMethod; // 0x22
    _(4);
    uint32 variant; // 0x28
    _(84);
};

static_assert(offsetof(CreateEnemyActorData, enemy) == 0);
static_assert(offsetof(CreateEnemyActorData, position) == 0x10);
static_assert(offsetof(CreateEnemyActorData, rotation) == 0x20);
static_assert(offsetof(CreateEnemyActorData, spawnMethod) == 0x22);
static_assert(offsetof(CreateEnemyActorData, variant) == 0x28);

static_assert(sizeof(CreateEnemyActorData) == 128);

// $CreateEnemyActorDataEnd

struct EnemyVectorDataMetadata {
    byte8* baseAddr;
    union {
        EnemyVectorDataMetadata* lastAddr;
        EnemyVectorDataMetadata* nextAddr;
    };
};

static_assert(sizeof(EnemyVectorDataMetadata) == 0x10);

// $EnemyVectorDataStart

struct EnemyVectorData {
    _(40);
    uint32 count; // 0x28
    _(28);
    EnemyVectorDataMetadata metadata[50]; // 0x48
    _(3296);
    EnemyVectorDataMetadata* lastMetadataAddr; // 0x1048
    EnemyVectorDataMetadata* nextMetadataAddr; // 0x1050
};

static_assert(offsetof(EnemyVectorData, count) == 0x28);
static_assert(offsetof(EnemyVectorData, metadata) == 0x48);
static_assert(offsetof(EnemyVectorData, lastMetadataAddr) == 0x1048);
static_assert(offsetof(EnemyVectorData, nextMetadataAddr) == 0x1050);

static_assert(sizeof(EnemyVectorData) == 4184);

class CUIDCockpit00
{
public:
	char pad_0000[1792]; //0x0000
	ModelData CDrawUpperHPFrame; //0x0700
    ModelData CDrawUpperHPBar; //0x0E80
    ModelData CDrawUpperHPRed; //0x1600
	ModelData CDrawLowerHPFrame; //0x1D80
	ModelData CDrawLowerHPBar; //0x2500
	ModelData CDrawLowerHPRed; //0x2C80
	ModelData CDrawDTOrbs; //0x3400
	ModelData CDrawStyleIcons; //0x3B80
    ModelData CDrawRedOrbCounter; //0x4300
    ModelData CDrawUnknown1; //0x4A80
	ModelData CDrawUnknown2; //0x5200
	ModelData CDrawDTFlux; //0x5980
	ModelData CDrawDTExplosion; //0x6100
	char pad_6880[152]; //0x6880
	float topLeftAlphaTimer; //0x6918
	char pad_691C[4]; //0x691C
	uint8_t topLeftAlpha; //0x6920
	char pad_6921[23]; //0x6921
	float orbsCountAlphaTimer; //0x6938
	uint8_t orbsCountAlpha; //0x693C
	char pad_693D[1795]; //0x693D
}; //Size: 0x7040

using HUDData = CUIDCockpit00;

static_assert(offsetof(CUIDCockpit00, topLeftAlphaTimer) == 0x6918);
static_assert(offsetof(CUIDCockpit00, topLeftAlpha) == 0x6920);
static_assert(offsetof(CUIDCockpit00, orbsCountAlphaTimer) == 0x6938);
static_assert(offsetof(CUIDCockpit00, orbsCountAlpha) == 0x693C);

class CUIDCockpit01
{
public:
	char pad_0000[9]; // 0x0000
	uint8_t phase; // 0x0009
	char pad_000A[2106]; // 0x000A
	float nativeY; // 0x0844
	char pad_0848[8]; // 0x0848
	float extend; // 0x0850
	float hpFraction; // 0x0854
	float trailFraction; // 0x0858
	char pad_085C[12]; // 0x085C
	uint32_t layout; // 0x0868
	char pad_086C[36]; // 0x086C
	uint16_t opacity; // 0x0890
	char pad_0892[2]; // 0x0892
};

static_assert(offsetof(CUIDCockpit01, phase) == 0x0009);
static_assert(offsetof(CUIDCockpit01, nativeY) == 0x0844);
static_assert(offsetof(CUIDCockpit01, extend) == 0x0850);
static_assert(offsetof(CUIDCockpit01, hpFraction) == 0x0854);
static_assert(offsetof(CUIDCockpit01, trailFraction) == 0x0858);
static_assert(offsetof(CUIDCockpit01, layout) == 0x0868);
static_assert(offsetof(CUIDCockpit01, opacity) == 0x0890);

class CUIDLockOnCursor
{
public:
	char pad_0000[128]; //0x0000
	ModelData CDrawStart; //0x0080 // 0x1E0 uiVisibility
	char pad_0800[95]; //0x0800
}; //Size: 0x085F

static_assert(offsetof(CUIDLockOnCursor, CDrawStart) == 0x80);

// Screen fade at dmc3.exe+5CFA90, ticked by UpdateCFadeControl_sub_1402E8B10
struct CFadeControl {
    void* vtable;        // 0x00
    uint32 startColour;  // 0x08
    uint32 colour;       // 0x0C live ARGB, alpha 0x80 means the screen is fully black
    uint32 targetColour; // 0x10
    float elapsed;       // 0x14
    float duration;      // 0x18
    bool done;           // 0x1C
    byte8 pad_1D[3];     // 0x1D
    uint32 layer;        // 0x20
};

static_assert(offsetof(CFadeControl, startColour) == 0x08);
static_assert(offsetof(CFadeControl, colour) == 0x0C);
static_assert(offsetof(CFadeControl, targetColour) == 0x10);
static_assert(offsetof(CFadeControl, elapsed) == 0x14);
static_assert(offsetof(CFadeControl, duration) == 0x18);
static_assert(offsetof(CFadeControl, done) == 0x1C);
static_assert(offsetof(CFadeControl, layer) == 0x20);

// $EnemyVectorDataEnd

// struct ExperienceData
// {


// 	Data Dante;
// 	Data Vergil;
// };

// Blending effects system, 16 instances at dmc3.exe+CD9B80.
struct BlendEffectInstance {
    uint8 type;             // 0x00 0 free, 1 ghosting, 2 dof, 5 color filter, 8/9 bloom, 0xB warp, 0xD mist
    uint8 group;            // 0x01
    uint8 priority;         // 0x02
    uint8 active;           // 0x03
    uint16 flags;           // 0x04 bit0 skip, bit2 destroy
    uint16 paramSize;       // 0x06
    int32 lastParam;        // 0x08 param hash of the last tick
    uint16 bufferDirtyMask; // 0x0C one bit per double-buffer slot, a set bit drops that slot's cached commands
    _(2);
    void* drawResource;     // 0x10
    uint32 ghostColor;      // 0x18 R, G, B, A bytes
    int32 ghostTop;         // 0x1C
    int32 ghostBottom;      // 0x20
    int32 ghostLeft;        // 0x24
    int32 ghostRight;       // 0x28 0..4000
    _(0x254);
};

static_assert(offsetof(BlendEffectInstance, flags) == 0x04);
static_assert(offsetof(BlendEffectInstance, bufferDirtyMask) == 0x0C);
static_assert(offsetof(BlendEffectInstance, drawResource) == 0x10);
static_assert(offsetof(BlendEffectInstance, ghostColor) == 0x18);
static_assert(offsetof(BlendEffectInstance, ghostRight) == 0x28);
static_assert(sizeof(BlendEffectInstance) == 0x280);

#pragma pack(pop)

#undef _

#pragma endregion

#pragma region Helpers

struct MotionArchiveHelper {
    uint8 group;
    uint16 cacheFileId;
};

constexpr MotionArchiveHelper motionArchiveHelperDante[] = {
    {MOTION_GROUP_DANTE::BASE, pl000_00_0},
    {MOTION_GROUP_DANTE::DAMAGE, pl000_00_1},
    {MOTION_GROUP_DANTE::TAUNTS, pl000_00_2},
    {MOTION_GROUP_DANTE::REBELLION, pl000_00_3},
    {MOTION_GROUP_DANTE::CERBERUS, pl000_00_4},
    {MOTION_GROUP_DANTE::AGNI_RUDRA, pl000_00_5},
    {MOTION_GROUP_DANTE::NEVAN, pl000_00_6},
    {MOTION_GROUP_DANTE::BEOWULF, pl000_00_7},
    {MOTION_GROUP_DANTE::EBONY_IVORY, pl000_00_8},
    {MOTION_GROUP_DANTE::SHOTGUN, pl000_00_9},
    {MOTION_GROUP_DANTE::ARTEMIS, pl000_00_10},
    {MOTION_GROUP_DANTE::SPIRAL, pl000_00_11},
    {MOTION_GROUP_DANTE::KALINA_ANN, pl000_00_12},
    {MOTION_GROUP_DANTE::SWORDMASTER_REBELLION, pl000_00_13},
    {MOTION_GROUP_DANTE::SWORDMASTER_CERBERUS, pl000_00_14},
    {MOTION_GROUP_DANTE::SWORDMASTER_AGNI_RUDRA, pl000_00_15},
    {MOTION_GROUP_DANTE::SWORDMASTER_NEVAN, pl000_00_16},
    {MOTION_GROUP_DANTE::SWORDMASTER_BEOWULF, pl000_00_17},
    {MOTION_GROUP_DANTE::GUNSLINGER_EBONY_IVORY, pl000_00_18},
    {MOTION_GROUP_DANTE::GUNSLINGER_SHOTGUN, pl000_00_19},
    {MOTION_GROUP_DANTE::GUNSLINGER_ARTEMIS, pl000_00_20},
    {MOTION_GROUP_DANTE::GUNSLINGER_SPIRAL, pl000_00_21},
    {MOTION_GROUP_DANTE::GUNSLINGER_KALINA_ANN, pl000_00_22},
    {MOTION_GROUP_DANTE::TRICKSTER, pl000_00_23},
    {MOTION_GROUP_DANTE::ROYALGUARD, pl000_00_24},
    {MOTION_GROUP_DANTE::QUICKSILVER, pl000_00_25},
    {MOTION_GROUP_DANTE::DOPPELGANGER, pl000_00_26},
};

constexpr MotionArchiveHelper motionArchiveHelperBob[] = {
    {MOTION_GROUP_BOB::BASE, pl001_00_0},
    {MOTION_GROUP_BOB::DAMAGE, pl001_00_1},
    {MOTION_GROUP_BOB::TAUNTS, pl001_00_2},
    {MOTION_GROUP_BOB::YAMATO, pl001_00_31},
};

constexpr MotionArchiveHelper motionArchiveHelperLady[] = {
    {MOTION_GROUP_LADY::BASE, pl002_00_0},
    {MOTION_GROUP_LADY::DAMAGE, pl002_00_1},
    {MOTION_GROUP_LADY::TAUNTS, pl002_00_2},
};

constexpr MotionArchiveHelper motionArchiveHelperVergil[] = {
    {MOTION_GROUP_VERGIL::BASE, pl021_00_0},
    {MOTION_GROUP_VERGIL::DAMAGE, pl021_00_1},
    {MOTION_GROUP_VERGIL::TAUNTS, pl021_00_2},
    {MOTION_GROUP_VERGIL::YAMATO, pl021_00_3},
    {MOTION_GROUP_VERGIL::BEOWULF, pl021_00_4},
    {MOTION_GROUP_VERGIL::YAMATO_FORCE_EDGE, pl021_00_5},
    {MOTION_GROUP_VERGIL::DARK_SLAYER, pl021_00_6},
    {MOTION_GROUP_VERGIL::NERO_ANGELO_YAMATO, pl021_00_7},
    {MOTION_GROUP_VERGIL::NERO_ANGELO_BEOWULF, pl021_00_8},
    {MOTION_GROUP_VERGIL::NERO_ANGELO_FORCE_EDGE, pl021_00_9},
};

struct MissionStartHelper {
    uint16 room;
    uint16 position;
};

constexpr MissionStartHelper missionStartHelpers[] = {
    {0, 0},   // Movie
    {0, 0},   // Mission 1
    {1, 0},   // Mission 2
    {2, 0},   // Mission 3
    {100, 0}, // Mission 4
    {111, 2}, // Mission 5
    {122, 0}, // Mission 6
    {127, 2}, // Mission 7
    {300, 0}, // Mission 8
    {201, 0}, // Mission 9
    {209, 2}, // Mission 10
    {212, 1}, // Mission 11
    {217, 1}, // Mission 12
    {229, 0}, // Mission 13
    {237, 1}, // Mission 14
    {222, 1}, // Mission 15
    {106, 0}, // Mission 16
    {133, 1}, // Mission 17
    {400, 0}, // Mission 18
    {406, 0}, // Mission 19
    {411, 0}, // Mission 20
    {423, 0}, // Bloody Palace
};

struct FloorHelper {
    uint16 room;
    uint16 position;
};

constexpr FloorHelper floorHelpers[] = {
    {423, 0}, // Floor 1
    {424, 0}, // Floor 2
    {425, 0}, // Floor 3
    {426, 0}, // Floor 4
    {427, 0}, // Floor 5
    {428, 0}, // Floor 6
    {429, 0}, // Floor 7
    {430, 0}, // Floor 8
    {431, 0}, // Floor 9
    {432, 0}, // Floor 10
    {433, 0}, // Cerberus
    {434, 0}, // Gigapede
    {435, 0}, // Agni & Rudra
    {436, 0}, // Nevan
    {437, 0}, // Beowulf
    {438, 2}, // Geryon
    {439, 0}, // Doppelganger
    {440, 0}, // Heart of Leviathan
    {441, 0}, // Damned Chessmen
    {442, 0}, // Vergil 1
    {443, 0}, // Vergil 2
    {444, 0}, // Vergil 3
    {445, 2}, // Lady
    {446, 0}, // Arkham
    {422, 0}, // Jester 1
    {448, 0}, // Jester 2
    {449, 0}, // Jester 3
};

namespace BOSS {
enum {
    CERBERUS,
    GIGAPEDE,
    JESTER_1,
    AGNI_RUDRA,
    VERGIL_1,
    LEVIATHAN,
    NEVAN,
    BEOWULF,
    JESTER_2,
    GERYON_PART_1,
    GERYON_PART_2,
    VERGIL_2,
    LADY,
    JESTER_3,
    DOPPELGANGER,
    TAIZAI_REBORN,
    CERBERUS_REBORN,
    GIGAPEDE_REBORN,
    AGNI_RUDRA_REBORN,
    LEVIATHAN_REBORN,
    NEVAN_REBORN,
    BEOWULF_REBORN,
    GERYON_REBORN,
    DOPPELGANGER_REBORN,
    ARKHAM_PART_1,
    ARKHAM_PART_2,
    VERGIL_3,
};
};

struct BossHelper {
    uint16 room;
    uint16 position;
    const char* track;
};

struct ColorPresets {
    struct StyleSwitchFlux {
		uint8 defaultColors[8][4] = {
			// r   g  b  a 
			{ 250, 237, 54, 255 }, //trick  
			{ 252, 45, 45, 255 }, //sword  
			{ 72, 49, 255, 255 }, //gun    
			{ 47, 255, 72, 255 }, //royal  
			{ 255, 55, 221, 255 }, //quick  
			{ 255, 146, 65, 255 }, //doppel 
            { 66, 223, 237, 255 }, //darkslayer 
			{ 0, 25, 30, 255 } // vergil
		};

		uint8 dMC3Switch[8][4] = {
			// r   g  b  a 
			{ 240, 255, 0, 255 }, //trick  
			{ 255, 0, 0, 255 }, //sword  
			{ 28, 0, 255, 255 }, //gun    
			{ 0, 255, 35, 255 }, //royal  
			{ 255, 0, 215, 255 }, //quick  
			{ 255, 109, 0, 255 }, //doppel 
            { 153, 0, 254, 255 }, //darkslayer 
			{ 0, 25, 30, 255 } // vergil
		};

		uint8 allRed[8][4] = {
			// r   g  b  a 
			{ 252, 43, 51, 255 }, //trick  
            { 252, 43, 51, 255 }, //sword  
            { 252, 43, 51, 255 }, //gun    
            { 252, 43, 51, 255 }, //royal  
            { 252, 43, 51, 255 }, //quick  
            { 252, 43, 51, 255 }, //doppel 
            { 252, 43, 51, 255 }, //darkslayer 
            { 0, 25, 30, 255 } // vergil
		};
    } StyleSwitchFlux;

    struct StyleSwitchText {
		uint8 midnight[9][4] = {
			{ 155, 85, 250, 255 }, //trick  
			{ 155, 85, 250, 255 }, //sword  
			{ 155, 85, 250, 255 }, //gun    
			{ 155, 85, 250, 255 }, //royal  
			{ 155, 85, 250, 255 }, //quick  
			{ 155, 85, 250, 255 }, //doppel 
			{ 155, 85, 250, 255 }, //dt     
			{ 155, 85, 250, 255 }, //dte    
			{ 155, 85, 250, 255 }, //ready  
		};

		uint8 allWhite[9][4] = {
			{ 255, 255, 255, 255 }, //trick  
			{ 255, 255, 255, 255 }, //sword  
			{ 255, 255, 255, 255 }, //gun    
			{ 255, 255, 255, 255 }, //royal  
			{ 255, 255, 255, 255 }, //quick  
			{ 255, 255, 255, 255 }, //doppel 
			{ 255, 255, 255, 255 }, //dt     
			{ 255, 255, 255, 255 }, //dte    
			{ 255, 255, 255, 255 }, //ready  
		};

		uint8 colorfulClear[9][4] = {
			// r   g  b  a  // though alpha is used in maxAlpha instead
			{ 255, 255, 176, 255 }, //trick  
			{ 248, 153, 153, 255 }, //sword  
			{ 168, 186, 246, 255 }, //gun    
			{ 190, 252, 200, 200 }, //royal  
			{ 237, 195, 252, 255 }, //quick  
			{ 252, 226, 203, 255 }, //doppel 
			{ 255, 255, 255, 255 }, //dt     
			{ 255, 255, 255, 255 }, //dte    
			{ 255, 255, 255, 255 }, //ready  
		};

		uint8 colorful[9][4] = {
			{ 240, 240, 0, 255 }, //trick  
			{ 255, 1, 1, 255 }, //sword  
			{ 0, 56, 239, 255 }, //gun    
			{ 5, 250, 47, 255 }, //royal  
			{ 189, 0, 255, 255 }, //quick  
			{ 255, 121, 4, 255 }, //doppel 
			{ 255, 255, 255, 255 }, //dt     
			{ 255, 255, 255, 255 }, //dte    
			{ 255, 255, 255, 255 }, //ready  
		};
    } StyleSwitchText;

	struct ColorCrimson {
		uint8 airHike[5][4] = {
			{128, 0, 16, 200},
			{128, 0, 16, 200},
			{128, 0, 16, 200},
			{128, 0, 16, 200},
			{128, 0, 16, 200},
		};

		struct  {
			uint8 skyStar[4] = { 128, 0, 16, 200 };
		} Trickster;
		struct {
			uint8 ultimate[4] = { 128, 0, 16, 200 };
		} Royalguard;
		struct {
			uint8 clone[4] = { 131, 3, 3, 110 };
			uint8 vergilClone[4] = { 7, 100, 180, 126 };
		} Doppelganger;
		struct {
			uint8 dante[5][4] = {
				{128, 0, 16, 200},
				{128, 0, 16, 200},
				{128, 0, 16, 200},
				{128, 0, 16, 200},
				{128, 0, 16, 200},
			};
			uint8 sparda[4] = { 128, 0, 0, 200 };
			uint8 vergil[3][4] = {
				{32, 64, 128, 200},
				{32, 64, 128, 200},
				{32, 64, 128, 200},
			};
			uint8 neroAngelo[4] = { 64, 0, 255, 200 };
		} Aura;
	} ColorCrimson;
};

extern ColorPresets colorPresets;

struct Toggle {
    int disableHeightRestriction  = 2;
    int improvedBufferedReversals = 2;
    int increasedJCSpheres        = 2;
    int disableAirSlashKnockback  = 2;
    int cameraSensitivity         = 5;
    int disableJCRestriction      = 2;
    int bulletStop                = 2;
    int rainstormLift             = 2;
    int inertiaFixes              = 2;
    int disableDriveHold          = 2;
};

extern Toggle toggle;

extern bool g_disableRightStickCenterCamera;
extern bool g_VergilUnlocked;

struct CrimsonHudData {
    volatile uint16_t redOrbAlpha = 0; // goes up to 127
    float redOrbAlphaDurationToAlpha = 200.0f;
    std::vector<ImVec2> playerOutViewIconPositions = std::vector<ImVec2>(PLAYER_COUNT * PLAYER_COUNT, ImVec2(0.0f, 0.0f)); // [view][player]
};

extern CrimsonHudData crimsonHud;

struct CheatsPopUpData {
    const char* cheatText = "Toggled Infinite HP On";
    float popupTime = 2.0f;
    bool showPopUp = false;
};

extern CheatsPopUpData cheatsPopUp;

namespace DEVILARMUNLOCKS {
enum {
	CERBERUS,
	AGNI_RUDRA,
	NEVAN,
	BEOWULF,
	COUNT 
};
};

namespace GUNUNLOCKS {
enum {
	SHOTGUN,
	ARTEMIS,
	SPIRAL,
	KALINA_ANN,
	COUNT 
};
};

struct WeaponProgressionData {
    uint8 devilArmsUnlockedQtt = 1;
	uint8 gunsUnlockedQtt = 1;
    bool devilArmUnlocks[DEVILARMUNLOCKS::COUNT] = { false };
    bool gunUnlocks[GUNUNLOCKS::COUNT] = { false };
	// These are the currently unlocked weapons
	std::vector<std::string> meleeWeaponNames = { "Rebellion" };
	std::vector<uint8> meleeWeaponIds = { WEAPON::REBELLION };
	// "Natural" ids are the ids that are used by default when all weapons are unlocked
    std::vector<uint8> meleeWeaponNaturalIds = { WEAPON::REBELLION, WEAPON::CERBERUS, 
        WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE };
    std::vector<uint8> meleeWeaponNaturalIdsVergil = { WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL,
        WEAPON::YAMATO_FORCE_EDGE };
    std::vector<std::string> rangedWeaponNames = { "Ebony & Ivory" };
    std::vector<uint8> rangedWeaponIds = { WEAPON::EBONY_IVORY };
    std::vector<uint8> rangedWeaponNaturalIds = { WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, 
		WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN };
};

extern WeaponProgressionData weaponProgression;

namespace CHEATS {
enum {
	TRAINING,
	DAMAGE,
	SPEED,
	MOBILITY,
    DEBUG,
    RMS,
    IJT,
	COUNT
};
}

namespace LDKMODE {
enum {
	OFF,
	LDK,
	SUPER_LDK,
	SUPER_LDK_BOSSES,
};
}

namespace ENEMYDTMODE {
enum {
	DEFAULT,
	INSTANT_DT,
	NO_ENEMY_DT,
};
}

struct GameModeData {
    uint8 missionResultGameMode = 2;
    int32 missionResultCustomSlot = -1;
    uint8 ldkNissionResult = LDKMODE::OFF;
    uint32 mustStyleMissionResult = STYLE_RANK::NONE;
    uint8 enemyDTMissionResult = ENEMYDTMODE::DEFAULT;
    bool forceDifficultyResult = false;
	std::vector<std::string> names = {
		"VANILLA MODE",
		"STYLE SWITCHER MODE",
		"CRIMSON MODE",
		"CUSTOM MODE",
		"UNRATED GAME MODE",
	};
    std::vector<uint32> colors = {
        0xFFFFFFFF,
        0xE8BA18FF,
        0xDA1B53FF,
        0x4050FFFF,
        0xFFFFFFFF,
    };
	std::vector<std::string> cheatsNames = {
		"TRAINING",
		"DAMAGE",
		"SPEED",
		"MOBILITY",
        "DEBUG",
        "RMS",
        "IJT",
	};
    std::array<std::string, DIFFICULTY_MODE::COUNT> difficultyModeNames = {
        "Easy",
        "Normal",
        "Hard",
        "Very Hard",
        "Dante Must Die",
    };
    std::vector<uint8> currentlyUsedCheats = { };
    std::vector<uint8> missionUsedCheats = { };
    bool isMissionInitializedGameModeMResult = false;
    bool isMissionInitializedCheatsUsedMission = false;
    bool arcadeMissionEnabled = false;
    bool bossRushMissionEnabled = false;
    bool characterSwitchingEnabled = false;
    bool multiplayerEnabled = false;
};

extern GameModeData gameModeData;

extern bool ebonyIvoryCancel;

extern bool triggerVFX;

extern int styleVFXCount;
extern int styleVFXCountMax;

extern float siytimer;
extern float rainstormMomentum;
extern float highTimeRotation;

struct DoubleTap {
    int bufferDuration  = 200;
    int buffer          = bufferDuration;
    bool canChange      = false;
    bool trackerRunning = false;
	std::chrono::steady_clock::time_point lastTapTime = {};
	int tapCount = 0;
};

extern DoubleTap quickDoubleTap[PLAYER_COUNT];
extern DoubleTap doppDoubleTap[PLAYER_COUNT];
extern DoubleTap darkDoubleTap[PLAYER_COUNT];
extern DoubleTap darkDoubleTapClone[PLAYER_COUNT];
extern DoubleTap charSwitchDoubleTap[PLAYER_COUNT];

struct CharSwitchStyleState {
    int preSwitchStyle = -1;                                       // style before D-pad Up was pressed
    bool preSwitchDarkslayer = false;                              // Dante was in Darkslayer before D-pad Up
    std::chrono::steady_clock::time_point styleChangeTime = {};   // when D-pad Up changed the style
    bool revertPending = false;                                    // restore preSwitchStyle on next activation
};
extern CharSwitchStyleState charSwitchStyleState[PLAYER_COUNT][CHARACTER_COUNT];

extern bool inGunShoot;
extern bool gunShootInverted;
extern bool gunShootNormalized;
extern float distanceToEnemy;

extern float storedRisingSunTauntPosY;
extern float storedRisingSunTauntPosYClone;
extern float storedLunarPhasePosY;

struct RankAnnouncer {
    int turn            = 0;
	float timer = 0.0f;
    bool trackerRunning = false;
    bool offCooldown    = true;
    bool wasHit = true;
};

extern RankAnnouncer rankAnnouncer[7];

extern uint16 relativeTiltController;

extern float doppSeconds;
extern float doppSecondsDT;
extern bool doppTimeTrackerRunning;
extern float currentDTDoppOn;
extern float currentDTDoppDTOn;
extern float doppDuration;
extern float doppDurationDT;

struct StoredAirCounts {
	uint8 trickUp = 0;
    uint8 trickDown = 0;
    uint8 airTrick = 0;
    uint8 airRisingSun = 0;

    uint8 skyStar = 0;
    uint8 airHike = 0;
    uint8 airTornado = 0;
    uint8 airSwordAttack = 0;
    uint8 airGunAttack = 0;
    bool cancelTrackerRunning = false;
};

struct AirCounts {
    uint8 airRisingSunLaunch = 0;
    uint8 airAgniRudraWhirlwind = 0;
    uint8 airTornado = 0;
    uint8 airLunarPhase = 0;
};

struct FasterDarkslayer {
    float newSpeed            = 2.0f;
    bool newSpeedSet          = false;
    float storedSpeedHuman    = 1;
    float storedSpeedDevil[4] = {1.2f, 1.2f, 1.2f, 1.2f};
};

extern FasterDarkslayer fasterDarkslayer;
;

struct FasterRapidSlash {
    float newSpeed            = 2.0f;
    bool newSpeedSet          = false;
    float storedSpeedHuman    = 1;
    float storedSpeedDevil[4] = {1.2f, 1.2f, 1.2f, 1.2f};
};

extern FasterRapidSlash fasterRapidSlash;

extern bool inRapidSlash;

extern bool styleChanged[6];

extern float g_FrameRate;
extern "C" float g_deltaTime;
extern "C" float g_FrameRateTimeMultiplier;
extern "C" float g_cameraUpdateTimeMultiplier;
extern "C" int g_cameraUpdateSteps;
extern "C" float g_cerbDamageValue;
extern "C" float g_FrameRateTimeMultiplierRounded;
extern "C" float g_missionTimer;
extern "C" bool g_screenBreakTriggered;
extern "C" bool g_inMissionResultScreen;
extern "C" bool g_inMissionResultBPScreen;
extern "C" bool g_inTotalResultsScreen;
extern "C" uint8 g_vibrationPlayerIndex;
extern "C" float g_currentVibrationIntensity;
extern "C" bool g_skipVibration;
extern bool g_inCombat;
extern bool g_inBossfight;
extern bool g_inCredits;
extern int g_bossQuantity;
extern bool g_inGameDelayed;
extern bool g_inGameCutscene;
extern bool g_inMainMenu;
extern bool g_inGUIPause;
extern bool g_levelFullyLoadedDelay;
extern bool g_allActorsSpawned;
extern bool g_HudVisible;
extern std::string g_gameTrackPlaying;
extern uint8 g_playerProfile[PLAYER_COUNT];

extern bool exceptionShot;

struct SkyLaunch {
    bool setVolume = false;
    bool forceJustFrameReleaseToggledOff = false;
    bool trackerRunning = false;
    bool executing = false;
    bool appliedProperties = false;
    float storedRank = 0;
    uint16 storedReleaseLevel = 0;
    float storedDevilTrigger = 0;
    vec3 storedPos;
};

struct RoyalRelease {
    bool executing = false;
    bool trackerRunning = false;
};

struct Sprint {
    bool canSprint                  = false;
    float duration                  = 0.65f;
    float durationCombatHuman       = 3.80f;
    float durationCombatDevil       = 1.40f;
    float timer                     = duration;
    bool runTimer                   = false;
    bool isSprinting                = false;
    bool SFXPlayed                  = false;
    bool VFXPlayed                  = false;
    float footstepFrame             = 0; // lower-body motion frame the last footstep was checked at
    float storedSpeedHuman          = 0;
    float storedSpeedDevilDante[6]  = {};
    float storedSpeedDevilVergil[5] = {};
};

struct SprintVFX {
    int bank = 3;
    int id   = 141;
};

extern SprintVFX sprintVFX;

extern int notHoldingMelee;

struct DanteDriveRework {
	EffekseerHandle chargeEffectHandle;
    EffekseerHandle quickDriveChargeEffectHandle;
	EffekseerHandle level1EffectHandle;
	EffekseerHandle level2EffectHandle;
    EffekseerHandle level3EffectHandle;
    bool quickDriveEffectPlayed = false;
    bool chargeEffectPlayed = false;
    bool level1EffectPlayed = false;
    bool level2EffectPlayed = false;
    bool level3EffectPlayed = false;
    float levelTimer             = 0;
    bool runLevelTimer           = false;
    bool inQuickDrive = false;
    bool part2Played = false;
    bool part3Played = false;
    bool inPart2 = false;
    bool inPart3 = false;
    bool meleePressedForOverdrive = false;
    float motion19Timer = 0.0f;
    bool resetMotion19Timer = false;
    float effectInterruptTime = 8.0f;
    bool sfxLooped = false;

    // QuickDrive charging (new)
    float quickChargeTimer = 0.0f;
    bool quickChargeComplete = false;
    bool quickChargeVfxPlaying = false;
    EffekseerHandle quickChargeVfxHandle;
    bool quickLevelUpEffectPlayed = false;
    bool quickChargeSfxPlayed = false;

    // QuickDrive OverDrive (new)
    bool quickMeleePressedForOverdrive = false;
    bool quickPart2Played = false;
    bool quickPart3Played = false;
    bool quickInPart2 = false;
    bool quickInPart3 = false;
};
;

extern bool crazyComboHold;

struct TrickUpCancel {
    int cooldownDuration = 1300;
    int cooldown         = cooldownDuration;
    bool canTrickUp      = true;
    bool trackerRunning  = false;
};

extern TrickUpCancel trickUpCancel;

struct GunsCancel {
    int cooldownDuration = 1300;
    int cooldown         = cooldownDuration;
    bool canGun          = true;
    bool trackerRunning  = false;
};

extern GunsCancel gunsCancel;

struct RainstormCancel {
    int cooldownDuration = 1700;
    int cooldown         = cooldownDuration;
    bool canGun          = true;
    bool trackerRunning  = false;
};

extern RainstormCancel rainstormCancel;

struct ImprovedCancels {
    float trickCooldownDuration     = 0.7f;
    float gunsCooldownDuration      = 0.7f;
    float rainstormCooldownDuration = 0.75f;
    float trickCooldown             = trickCooldownDuration;
    float gunsCooldown              = gunsCooldownDuration;
    float rainstormCooldown         = rainstormCooldownDuration;
    bool canTrick                   = true;
    bool canGun                     = true;
    bool canRainstorm               = true;
    float revolverTimer = 0.0f;
    bool revolverTimerRunning = false;
};

struct BackToForward {
    uint8 step        = 0; // 0 = wait neutral, 1 = wait back, 2 = wait forward
    float stepTimer   = 0.0f;
    float activeTimer = 0.0f; // > 0 while B2F is live for the melee press
};

struct StyleSwitchVFX {
    EffekseerHandle handles[10] = { 0 };
    EffekseerHandle swooshHandles[10] = { 0 };
};

struct StyleSwitchTextEntry {
    int handle = -1;
    int style = 0;
    float side = 0;       // screen right
    float height = 0;     // above the root bone
    float scale = 0;
    float matrix[16] = {}; // base matrix the effect follows
};

struct StyleSwitchText {
    static constexpr int kEntryCount = 8;
    StyleSwitchTextEntry entries[kEntryCount];
};

struct DTESFX {
    bool started = false;
    bool looped = false;
    bool finished = false;
    float releaseVolumeMult = 0;
};

struct DTEVFX {
    bool started = false;
    bool finished = false;
    float time = 0;
};

struct MoveGravityTweak {
    float gravity           = 0;
    bool gravityPre4Changed = false;
    bool gravity4Changed    = false;
    bool hasAppliedVerticalPullMultiplier = false;
};

extern bool inertiaFixesEnabled;

struct MoveProperties {
    float cachedPull;
    float cachedRotation;
};


struct Inertia {
    MoveProperties aerialRave;
    MoveProperties airFlicker;
    MoveProperties swing;
    MoveProperties skyDance;
    MoveProperties airSlash;
    MoveProperties theHammer;
    MoveProperties tornado;
    MoveProperties killerBee;

    MoveProperties skyStar;
    MoveProperties jumpCancel;
    MoveProperties airHike;
    MoveProperties airGuard;

    MoveProperties rainstorm;
    MoveProperties fireworks;
    MoveProperties artemisShot;
    MoveProperties artemisMultiLockShot;
    MoveProperties ebonyShot;
    MoveProperties shotgunShot;

    MoveProperties yamatoRave;
    float guardflyTimer = 0;
};

struct VergilMoveAdjustments {
    float storedRisingSunPosY;
    bool startingRisingSunFromGround = false;
};

struct DelayedComboFX {
	float duration = 0.5f;
	int playCount = 0;
	uint8 weaponThatStartedMove = 20;
	int bank = 3;
	int id = 143;
    bool transitioningToHyperFist = false;
    EffekseerHandle efkHandle = 0;
};

constexpr float maxMiragePointsAmount = 10000;

struct VergilDoppelganger {
    float miragePoints = 0;
    float maxMiragePoints = 10000;
    float cooldownTime = 0;
    float cooldownDuration = 1.0f;
    float drainTime = 0;
    float totalDrainDuration = 12.0f;
    bool drainStart = false;
    uint8 activationDirection = 0xFF; // 0xFF = none, else 0 right/haste, 1 up/medium, 2 left/max
    // Up is shared with the double-tap character switch: an Up summon waits out the window first.
    bool upSummonPending = false;
    std::chrono::steady_clock::time_point upSummonTime = {};
    uint32 handledUpTap = 0;
};

namespace JDC_STATE {
    enum {
        NORMAL_GROUNDED,
        NORMAL_AIR,
        JUST_FRAME_GROUNDED,
        JUST_FRAME_AIR,
    };
};

struct VergilJudgementCut {
    uint8 state = JDC_STATE::NORMAL_GROUNDED;
    uint32 actionWhenChargeStarted = 100;
    float meleeButtonHold = 0.0f;
    float meleeHoldTime = 0.0f;
    float meleeMaxHoldTime = 0.0f;
    bool isJustFrameCharged = false;
    bool isAfterJustFrameCharged = false;
    bool inJustFrameJDC = false;
    bool fireSound = true;
    int16 fireSoundChainCount = 0;
    bool windupVFXPlayed = false;
    bool windupVFXRealigned = false;
    uint8 consecutiveJdcCount = 0;
};

struct DanteStingerInput {
    float meleeButtonHold = 0.0f;
    bool meleeReleasedStinger = false;
};

struct VergilRisingStarInput {
    float meleeButtonHold = 0.0f;
	bool meleeReleasedRisingStar = false;
};

struct DanteBackslide {
    bool performing = false;
    bool pendingFire = false;
};

struct BulletMagnetism {
    float gunButtonTimer = 0;
};

extern bool inRoyalBlock;
extern bool inGuardfly;
extern float rainstormPull;

extern float storedHP;
extern float storedDT;

namespace BUFFER_ROYAL {
	enum {
		NONE,
        ROYAL_BLOCK,
        ROYAL_RELEASE,
		ROYAL_AIR_BLOCK,
        ROYAL_AIR_RELEASE
	};
}

namespace BUFFER_SWORD_FORMATION {
	enum {
		SPIRAL_SWORDS,
		STORM_SWORDS,
		BLISTERING_SWORDS,
	};
}

struct SwordFormationTracker {
    float gracePeriodTimer = 0.0;
	uint8 bufferedFormation = BUFFER_SWORD_FORMATION::SPIRAL_SWORDS;
	bool formationBuffered = false;
    float resetTimer = 0.0f; 
};

struct CharSwitchTeleportData {
	bool pending = false;
	bool setupDone = false;
	bool outgoingWasGrounded = false;
	float targetX = 0.0f;
	float targetY = 0.0f;
	float targetZ = 0.0f;
	float storedHorizontalPull = 0.0f;
	float storedHorizontalPullMultiplier = 0.0f;
	uint16 storedInertiaRotation = 0;
	bool hasStoredInertia = false;
};

struct CharSwitchPendingHide {
	bool pending = false;
	float timer = 0.0f;         
	uint8 characterIndex = 0;   
	bool collisionRestored = false; 
	bool jumpTriggered = false;      
	static constexpr float duration = 2.0f;
	static constexpr float collisionDisableDuration = 0.3f;
	static constexpr float jumpDelay = 0.1f;
};


namespace DARKSLAYER_YAMATO_STATE {
enum {
    HIDDEN,
    FADING_IN,
    SHOWN,
    FADING_OUT,
};
};

// Darkslayer, Dante's Yamato style. Stored per entity, next to the existing x / xClone pairs.
struct DarkslayerState {
    bool active = false;       // mode on for this entity; main and clone each keep their own
    byte8* yamato = nullptr;   // our CPlWpNewVergilSword instance, never in the actor's weapon slots
    uintptr_t yamatoOwner = 0; // actor the instance was created for
    uint8 yamatoState = DARKSLAYER_YAMATO_STATE::HIDDEN;
    float fadeElapsed = 0;     // seconds into the current fade
    float fadeDuration = 0;    // 0 when not fading
    uint8 currentMove = 0;     // running Darkslayer action, 0 when idle
    uint8 bladePose = YAMATO_POSE::HAND; // weaponMotionState[7] the running move asks for
    uint8 sheathJointFlag = 0; // Vergil's recoverState[0x1A]: 1 while the clip has the blade near the sheath
    uint8 ownerPlayerIndex = 0;
    uint8 ownerCharacterIndex = 0;
    uint8 ownerEntityIndex = 0;
    bool styleFlashActive = false;
    bool styleFlashAwarded = false;
    float styleSwitchLastFrame = 0; // switch clip frame last update, a drop means the clip wrapped
    bool engineMove = false;   // a game action (the Stinger placeholder) runs instead of one of ours
    bool quicksilverMatrix = false; // blade and sheath CDraws are in the quicksilver colour mode
    EffekseerHandle fadeInEfk = 0;
    EffekseerHandle fadeOutEfk = 0;
    EffekseerHandle scabbardEfk = 0;
    float fadeOutLocal[16] = {};  // blade relative to the right hand when it vanished
    float fadeOutMatrix[16] = {}; // rebuilt from the hand every frame, the fade out follows this
    uint8 fadeOutMeleeIndex = 0; // meleeWeaponIndex when the fade out started, a switch cuts it
    EffekseerHandle moveEfk = 0;
    int8 pendingMoveSfx = -1;     // CrimsonSDL::DARKSLAYER_MOVE_SFX waiting on its delay, -1 when none
    uint8 pendingMoveSfxMove = 0; // action that queued it, a different move drops it
    float pendingMoveSfxTimer = 0; // seconds left
    // Dimension Slash windup i-frames and cancel delay, native frame units, sampled once at the backward root motion start.
    bool dimensionSlashInvulnActive = false;
    bool dimensionSlashWindupSampled = false;
    float dimensionSlashInvulnRemainingFrames = 0.0f;
    float dimensionSlashCancelRemainingFrames = 0.0f;
    uintptr_t dimensionSlashInvulnOwner = 0;
    bool dimensionSlashMovementArmed = false;
    bool dimensionSlashAerial = false;       // the aerial variant, cancels once its shell spawned
    bool dimensionSlashShellSpawned = false; // FireDimensionSlash actually spawned the shell this cast
    // Owned aerial windup retiming, restored before another clip or once the cast ends.
    uintptr_t dimensionSlashWindupRetimeOwner = 0;
    float dimensionSlashWindupOriginalRate = 0.0f;
    float dimensionSlashWindupAppliedRate = 0.0f;
    // Aerial Cleave, the Helm Breaker engine move running our clip in Rebellion's group
    bool aerialCleave = false;
    bool aerialCleaveClipChecked = false; // high-up variant word swapped back to clip 0xA
    bool aerialCleaveFxPlayed = false;
    bool aerialCleaveFxAdvancePending = false;
    bool aerialCleaveSheathFxPlayed = false;
    bool aerialCleaveSheathSoundPlayed = false;
    bool aerialCleaveWindupStarted = false;
    bool aerialCleaveWindupDone = false; // vanilla Helm Breaker inertia re-seeded at the windup end
    int8 aerialCleaveSeekedStage = -1; // stage whose blade clip was already seeked
    int8 aerialCleaveStage = -1;       // stage the blade is on, -1 before the draw
    uintptr_t aerialCleavePub = 0;     // 0x87 pub, kept alive by pointer while the action runs
    alignas(16) float aerialCleaveFxMatrix[16] = {}; // the pub keeps this pointer and uses aligned loads
    float aerialCleaveRootMatrix[16] = {}; // blade root override, the anchor points here
    vec4 aerialCleavePausePosition = {};   // where the freeze landed, held while it runs
    // Actor bytes the weapon update detour overrides around the original call, weaponMotionState[6..8] and
    // lastWeaponMotionState7/8, which the update compares the pose against.
    uint8 savedWeaponMotionState[5] = {};
    uint32 savedActiveMeleeWeaponIndex = 0;
    uint32 savedActiveModelIndex = 0;
};

static_assert(offsetof(DarkslayerState, aerialCleaveFxMatrix) % 16 == 0);
static_assert(alignof(DarkslayerState) >= 16);

struct CrimsonPlayerData {
    uintptr_t playerPtr;
    uint8 action     = 0;
    uint8 lastAction = 0;
    uint8 motion     = 0;
    uint32 event     = 0;
    uint32 lastEvent = 0;
    byte32 state;
    byte32 lastState;
    float speed      = 0;
	float hitPoints = 20000;
    float maxHitPoints = 20000;
    float magicPoints = 10000;
    float maxMagicPoints = 10000;
    uint32 style = 1;
    float royalguardReleaseDamage = 0;
    float dtExplosionCharge = 0;
    StyleData styleData;
    uint32 actorMode;
    uint32 character = 0;
    ENGINE_GAMEPAD gamepad;
    uint8 tiltDirection;
    bool lockOn;
    int currentAction = 0;
    int currentAnim   = 0;
    float actionTimer = 0;
    float actionTimerNotEventChange = 0;
    float actionTimerNotTrickChange = 0;
    float lastActionTime = 0;
    float motionTimer   = 0;
    float eventTimer = 0;
    float trickDashTimer = 0;
    float eAndIShotTimer = 0;
    uint32 currentEvent = 0;
    bool active;
    bool inNewDrive   = false;
    Sprint sprint;
    DanteDriveRework drive;
    std::vector<uint32> lastEvents{0};
    int lastLastEvent = 0;
    std::vector<byte32> lastStates{0};
    byte32 lastLastState = 0;
    bool canRoyalMagnetism = true;
    float horizontalPull;
    VergilMoveAdjustments vergilMoves;
    Inertia inertia;
    SkyLaunch skyLaunch;
    RoyalRelease royalRelease;
    ImprovedCancels cancels;
    BackToForward b2F;
    StyleSwitchVFX styleSwitchVFX;
    StyleSwitchText styleSwitchText;
    DTESFX dTESFX;
    DTEVFX dTEVFX;
    DelayedComboFX delayedComboFX;
    VergilDoppelganger vergilDoppelganger;
    float fluxtime = 0;
    bool fluxCanStart = true;
    bool fluxCanEnd = false;
    bool fluxCanEndConfirm = false;
    float cameraPlayerDistance = 0;
    int cameraPlayerDistanceClamped = 0;
    float playerTo1PDistance = 0;
    SimpleVec3 playerScreenPosition = { 0,0,0 };
	float cameraLockedEnemyDistance = 0;
    int cameraLockedEnemyDistanceClamped = 0;
    SimpleVec3 lockedEnemyScreenPosition = { 0,0,0 };
    int playerScreenAngle = 0;
    bool playerOutOfView = false;
    uint16 rotationTowardsEnemy = 0;
	bool isCloseToEnemy = false;
    StoredAirCounts storedAirCounts;
	AirCounts airCounts;
    float lockedOnEnemyHP = 0;
	float lockedOnEnemyMaxHP = 0;
	float lockedOnEnemyShield = 0;
	float lockedOnEnemyMaxShield = 0;
    float lockedOnEnemyStun = 0;
    float lockedOnEnemyDisplacement = 0;
    float lockedOnEnemyMaxStun = 0;
	float lockedOnEnemyMaxDisplacement = 0;
    float lockedOnEnemyMinusStun = 0;
	float lockedOnEnemyMinusDisplacement = 0;
    MoveGravityTweak airFlickerTweak;
    MoveGravityTweak skyDanceTweak;
    MoveGravityTweak ebonyIvoryTweak;
    MoveGravityTweak lunarPhaseTweak;
    bool inRisingStar = false;
    bool inYamatoHighTime = false;
    DarkslayerState darkslayer;
    bool inAirTauntRose = false;
    bool roseSpawnPending = false;
    float roseSpawnTimer = 0;
    bool roseSpawnInProgress = false;
    bool roseSpawnFired = false;
    bool inAirLunarPhase = false;
    bool inAirTornado = false;
    EffekseerHandle yamatoGroundedHighTimeHandle;
    VergilJudgementCut jCut;
    DanteBackslide backslide;
    DanteStingerInput stingerInput;
	VergilRisingStarInput risingStarInput;
    BulletMagnetism bulletMagnetism;
    uint8 bufferRoyal = 0;
	SwordFormationTracker swordFormationTracker;
    //this isn't a value mirrored between player & doppelganger, it's only for the player and it effects doppelganger behavior.
    bool lockCloneStyle = false;
    CharSwitchTeleportData charSwitchTeleport;
    CharSwitchPendingHide charSwitchPendingHide;

    uintptr_t clonePtr;
    uint8 actionClone     = 0;
    uint8 lastActionClone = 0;
    uint8 motionClone     = 0;
    uint32 eventClone     = 0;
    uint32 lastEventClone = 0;
    byte32 stateClone;
    byte32 lastStateClone;
    float speedClone = 0;
    int currentActionClone = 0;
    int currentAnimClone   = 0;
    float actionTimerClone = 0;
	float actionTimerNotEventChangeClone = 0;
    float actionTimerNotTrickChangeClone = 0;
    float lastActionTimeClone = 0;
    float motionTimerClone   = 0;
    float eventTimerClone = 0;
    float trickDashTimerClone = 0;
    float eAndIShotTimerClone = 0;
    uint32 currentEventClone = 0;
    std::vector<uint32> lastEventsClone{0};
    int lastLastEventClone = 0;
    std::vector<byte32> lastStatesClone{0};
    byte32 lastLastStateClone = 0;
	bool canRoyalMagnetismClone = true;
    float horizontalPullClone;
    DanteDriveRework driveClone;
    RoyalRelease royalReleaseClone;
    SkyLaunch skyLaunchClone;
    StyleSwitchVFX styleSwitchVFXClone;
    VergilMoveAdjustments vergilMovesClone;
    ImprovedCancels cancelsClone;
    BackToForward b2FClone;
    Inertia inertiaClone;
    DelayedComboFX delayedComboFXClone;
    float cameraCloneDistance = 0;
    float cameraCloneDistanceClamped = 0;
    float cloneTo1PDistance = 0;
    SimpleVec3 cloneScreenPosition = { 0,0,0 };
	float cameraCloneLockedEnemyDistance = 0;
	int cameraCloneLockedEnemyDistanceClamped = 0;
	SimpleVec3 cloneLockedEnemyScreenPosition = { 0,0,0 };
	int cloneScreenAngle = 0;
    bool cloneOutOfView = false;
    uint16 rotationCloneTowardsEnemy = 0;
	bool isCloseToEnemyClone = false;
    StoredAirCounts storedAirCountsClone;
    AirCounts airCountsClone;
	float lockedOnEnemyHPClone = 0;
	float lockedOnEnemyMaxHPClone = 0;
	float lockedOnEnemyShieldClone = 0;
	float lockedOnEnemyMaxShieldClone = 0;
	float lockedOnEnemyStunClone = 0;
	float lockedOnEnemyDisplacementClone = 0;
	float lockedOnEnemyMaxStunClone = 0;
	float lockedOnEnemyMaxDisplacementClone = 0;
	float lockedOnEnemyMinusStunClone = 0;
	float lockedOnEnemyMinusDisplacementClone = 0;
	MoveGravityTweak airFlickerTweakClone;
	MoveGravityTweak skyDanceTweakClone;
    MoveGravityTweak ebonyIvoryTweakClone;
    MoveGravityTweak lunarPhaseTweakClone;
    bool inRisingStarClone = false;
	bool inYamatoHighTimeClone = false;
    DarkslayerState darkslayerClone;
    bool inAirTauntRoseClone = false;
    bool roseSpawnPendingClone = false;
    float roseSpawnTimerClone = 0;
    bool roseSpawnInProgressClone = false;
    bool roseSpawnFiredClone = false;
	bool inAirTornadoClone = false;
    bool inAirLunarPhaseClone = false;
    EffekseerHandle yamatoGroundedHighTimeHandleClone;
	VergilJudgementCut jCutClone;
	DanteBackslide backslideClone;
    DanteStingerInput stingerInputClone;
	VergilRisingStarInput risingStarInputClone;
    BulletMagnetism bulletMagnetismClone;
	uint8 bufferRoyalClone = 0;
	SwordFormationTracker swordFormationTrackerClone;
    CharSwitchTeleportData charSwitchTeleportClone;
    CharSwitchPendingHide charSwitchPendingHideClone;
};

extern CrimsonPlayerData crimsonPlayer[20];


struct HeldStyleExpData {
    float styleExpPoints = 0;
    int styleLevel = 0;
    int accumulatedStyleLevels[6] = { 0 };
    float accumulatedStylePoints[6] = { 0 };
    int missionStyleLevels[6] = { 0 };
};

extern HeldStyleExpData heldStyleExpDataDante;
extern HeldStyleExpData heldStyleExpDataVergil;

namespace ARKHAM_MOD_FIGHT_PHASE {
    enum {
        PHASE_1, //arkham lobby 1
        PHASE_2, //cerberus
        PHASE_3,//arkham lobby 2
        PHASE_4, //agni rudra
        PHASE_5, //arkham lobby 3
        PHASE_6, //beowulf
        PHASE_7, //arkham lobby final
        PHASE_VANILLA,
    };
}

struct ArkhamFightData {
    bool fightActive{ false };
    bool fightEnding{ false };
    bool dantePartner { false };
    //current phase of the fight
    int fightPhase = ARKHAM_MOD_FIGHT_PHASE::PHASE_1;
    //the queued next phase of the fight.
    //due to the flow logic being done on tic, we need this variable to make sure we don't accidentally skip phases.
    int nextFightPhase = ARKHAM_MOD_FIGHT_PHASE::PHASE_1;
};
extern ArkhamFightData arkhamFightData;
extern bool devilTriggerReadyPlayed;

extern bool missionClearSongPlayed;

extern float frameRateSpeedMultiplier;

// 0 - 1P, 1 - 1P clone, 2 - 2P, 3 - 2P clone, 4 - 3P, 5 - 3P clone, 6 - 4P, 7 - 4P clone
extern std::array<float, PLAYER_COUNT * 2> g_plEntityCameraDistances;
extern std::array<bool, PLAYER_COUNT * 2> g_plEntityOutOfView;
extern std::array<SimpleVec3, PLAYER_COUNT * 2> g_plEntityPositions;
extern int g_activeClonesCount;
extern int g_activePlayableEntitiesCount;
extern int g_activeAllEntitiesCount;
extern bool g_isMPCamActive;
extern bool g_isParanoramicCamActive;

extern __declspec(align(16)) float g_customCameraPos[4];
extern __declspec(align(16)) float g_customCameraPos2[4];
// Camera used in multiplayer sessions: per-player cameras composited into views (splitscreen), the shared camera
// that frames every player, or the single player camera following player 1. The config holds the default
// (CrimsonConfig Camera.multiplayerCameraMode); the hotkey switches g_multiplayerCameraMode for the rest of the session.
namespace MULTIPLAYERCAMERA {
enum {
    SPLITSCREEN,
    SHARED_CAM,
    SINGLE_PLAYER_CAM,
    COUNT,
};
}
extern uint8 g_multiplayerCameraMode;
extern uint8 g_viewedCameraPlayer;
extern float g_splitscreenPlayerPos[PLAYER_COUNT][4]; // smoothed per-player camera targets
constexpr size_t SPLITSCREEN_CAM_COPY_SIZE = 0x100;
// Camera object of each player's view as of its last drawn frame.
extern uint8 g_splitscreenCamCopy[PLAYER_COUNT][SPLITSCREEN_CAM_COPY_SIZE];
extern bool g_splitscreenCamCopyValid[PLAYER_COUNT];
// False when 3-4 player views could not be downscaled and show a centre crop instead.
extern bool g_splitscreenQuadScaled;
extern __declspec(align(16)) float g_customCameraSensitivity;
extern bool g_cameraHittingWall;

constexpr BossHelper bossHelpers[] = {
    {6, 2, "afs/sound/Boss_01.adx"},      // Cerberus
    {111, 0, "afs/sound/T_Boss.adx"},     // Gigapede
    {422, 0, "afs/sound/Jester.adx"},     // Jester 1
    {121, 3, "afs/sound/Boss_02.adx"},    // Agni & Rudra
    {144, 0, "afs/sound/Versil_01.adx"},  // Vergil 1
    {302, 0, "afs/sound/Boss_08.adx"},    // Leviathan
    {210, 2, "afs/sound/Boss_03.adx"},    // Nevan
    {217, 2, "afs/sound/Boss_04.adx"},    // Beowulf
    {448, 0, "afs/sound/Jester.adx"},     // Jester 2
    {228, 0, "afs/sound/Boss_05.adx"},    // Geryon Part 1
    {228, 2, "afs/sound/Boss_05.adx"},    // Geryon Part 2
    {234, 0, "afs/sound/Versil_02.adx"},  // Vergil 2
    {115, 2, "afs/sound/Lady.adx"},       // Lady
    {449, 0, "afs/sound/Jester.adx"},     // Jester 3
    {139, 0, "afs/sound/Boss_06.adx"},    // Doppelganger
    {420, 0, "afs/sound/Battle_01B.adx"}, // Taizai Reborn
    {412, 0, "afs/sound/Boss_01B.adx"},   // Cerberus Reborn
    {413, 0, "afs/sound/T_BossB.adx"},    // Gigapede Reborn
    {414, 0, "afs/sound/Boss_02B.adx"},   // Agni & Rudra Reborn
    {419, 0, "afs/sound/Boss_08B.adx"},   // Leviathan Reborn
    {415, 0, "afs/sound/Boss_03B.adx"},   // Nevan Reborn
    {416, 0, "afs/sound/Boss_04B.adx"},   // Beowulf Reborn
    {417, 0, "afs/sound/Boss_05B.adx"},   // Geryon Reborn
    {418, 0, "afs/sound/Boss_06B.adx"},   // Doppelganger Reborn
    {421, 0, "afs/sound/Hine_01.adx"},    // Arkham Part 1
    {421, 0, "afs/sound/Hine_02.adx"},    // Arkham Part 2
    {411, 0, "afs/sound/Versil_03.adx"},  // Vergil 3
};

#pragma endregion

#pragma pop_macro("VOID")
#pragma pop_macro("IGNORE")