// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include "DMC3Input.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonHighFPSFixes.hpp"
#include "CrimsonShootingStar.hpp"
#include "Config.hpp"
#include "CrimsonInput.hpp"
#include "Global.hpp"
#include "Vars.hpp"

#include <array>
#include <vector>
#include <memory>
#include <cstring>
#include <string>
#include "Core/DataTypes.hpp"
#include "Utility/Detour.hpp"
#include "Xinput.h"
#include "Core/GUI.hpp"
#include "Core/Input.hpp"
#include "ImGuiExtra.hpp"
#include "CrimsonGUI.hpp"
#include "CrimsonConfig.hpp"
#include "Camera.hpp"
#include "CrimsonSDL.hpp"
#include "CrimsonVibration.hpp"
#include "CrimsonMouse.hpp"
#include "CrimsonMouseMenu.hpp"
#include "CrimsonMouseCamera.hpp"
#include "CrimsonMultiplayerBars.hpp"
#include "Actor.hpp"

#define NUM_BINDS_WITHOUT_START 18

// NOTE(): writing bind table at that particular place seems to work fine for me... idk, needs testing?
static std::unique_ptr<Utility::Detour_t> s_ButtonToActionHook;
// NOTE(): to show custom imgoo menu when opening settings, idk if there is a better way tbqh
static std::unique_ptr<Utility::Detour_t> s_CUIDControlConsHook; // Constructor
static std::unique_ptr<Utility::Detour_t> s_CUIDControlDestHook; // Destructor
// Function-level detour on the game's XInput wrapper, covering call sites not patched by Hooks.cpp
static std::unique_ptr<Utility::Detour_t> s_XInputWrapperHook;
static std::unique_ptr<Utility::Detour_t> s_XInputGetStateHook;

// Per-player defaults (historical behavior). These are copied into per-character slots at runtime.
static BindTable s_PlayerDefaultBinds[PLAYER_COUNT] = {
    {
        .up = GAMEPAD::UP,
        .down = GAMEPAD::DOWN,
        .right = GAMEPAD::RIGHT,
        .left = GAMEPAD::LEFT,
        .melee_atk = GAMEPAD::Y,
        .jump = GAMEPAD::A,
        .style = GAMEPAD::B,
        .shoot = GAMEPAD::X,
        .dt = GAMEPAD::LEFT_SHOULDER,
        .change_gun = GAMEPAD::LEFT_TRIGGER,
        .change_target = GAMEPAD::LEFT_STICK_CLICK,
        .lock_on = GAMEPAD::RIGHT_SHOULDER,
        .change_sword = GAMEPAD::RIGHT_TRIGGER,
        .default_camera = GAMEPAD::RIGHT_STICK_CLICK,
        .taunt = GAMEPAD::BACK,
        .start = GAMEPAD::START,
        .switch_button = GAMEPAD::RIGHT_STICK_CLICK
    },
#ifdef MY_BINDS_TEST
    {
        .up = GAMEPAD::UP,
        .down = GAMEPAD::DOWN,
        .right = GAMEPAD::RIGHT,
        .left = GAMEPAD::LEFT,
        .melee_atk = GAMEPAD::A,
        .jump = GAMEPAD::B,
        .style = GAMEPAD::Y,
        .shoot = GAMEPAD::X,
        .dt = GAMEPAD::LEFT_SHOULDER,
        .change_gun = GAMEPAD::LEFT_TRIGGER,
        .change_target = GAMEPAD::LEFT_STICK_CLICK,
        .lock_on = GAMEPAD::RIGHT_SHOULDER,
        .change_sword = GAMEPAD::RIGHT_TRIGGER,
        .default_camera = GAMEPAD::RIGHT_STICK_CLICK,
        .taunt = GAMEPAD::BACK,
        .start = GAMEPAD::START,
        .switch_button = GAMEPAD::RIGHT_STICK_CLICK
    },
#else
    {
        .up = GAMEPAD::UP,
        .down = GAMEPAD::DOWN,
        .right = GAMEPAD::RIGHT,
        .left = GAMEPAD::LEFT,
        .melee_atk = GAMEPAD::Y,
        .jump = GAMEPAD::A,
        .style = GAMEPAD::B,
        .shoot = GAMEPAD::X,
        .dt = GAMEPAD::LEFT_SHOULDER,
        .change_gun = GAMEPAD::LEFT_TRIGGER,
        .change_target = GAMEPAD::LEFT_STICK_CLICK,
        .lock_on = GAMEPAD::RIGHT_SHOULDER,
        .change_sword = GAMEPAD::RIGHT_TRIGGER,
        .default_camera = GAMEPAD::RIGHT_STICK_CLICK,
        .taunt = GAMEPAD::BACK,
        .start = GAMEPAD::START,
        .switch_button = GAMEPAD::RIGHT_STICK_CLICK
    },
#endif
    {
        .up = GAMEPAD::UP,
        .down = GAMEPAD::DOWN,
        .right = GAMEPAD::RIGHT,
        .left = GAMEPAD::LEFT,
        .melee_atk = GAMEPAD::Y,
        .jump = GAMEPAD::A,
        .style = GAMEPAD::B,
        .shoot = GAMEPAD::X,
        .dt = GAMEPAD::LEFT_SHOULDER,
        .change_gun = GAMEPAD::LEFT_TRIGGER,
        .change_target = GAMEPAD::LEFT_STICK_CLICK,
        .lock_on = GAMEPAD::RIGHT_SHOULDER,
        .change_sword = GAMEPAD::RIGHT_TRIGGER,
        .default_camera = GAMEPAD::RIGHT_STICK_CLICK,
        .taunt = GAMEPAD::BACK,
        .start = GAMEPAD::START,
        .switch_button = GAMEPAD::RIGHT_STICK_CLICK
    },
    {
        .up = GAMEPAD::UP,
        .down = GAMEPAD::DOWN,
        .right = GAMEPAD::RIGHT,
        .left = GAMEPAD::LEFT,
        .melee_atk = GAMEPAD::Y,
        .jump = GAMEPAD::A,
        .style = GAMEPAD::B,
        .shoot = GAMEPAD::X,
        .dt = GAMEPAD::LEFT_SHOULDER,
        .change_gun = GAMEPAD::LEFT_TRIGGER,
        .change_target = GAMEPAD::LEFT_STICK_CLICK,
        .lock_on = GAMEPAD::RIGHT_SHOULDER,
        .change_sword = GAMEPAD::RIGHT_TRIGGER, 
        .default_camera = GAMEPAD::RIGHT_STICK_CLICK,
        .taunt = GAMEPAD::BACK,
        .start = GAMEPAD::START,
        .switch_button = GAMEPAD::RIGHT_STICK_CLICK
    },
};


// References to active/queued config inputs for each player and character.
// Each bind is a BindPair (slotA, slotB).
CrimsonInput::BindPair(*activeConfigInputs[PLAYER_COUNT][2])[NUM_GAMEPADBINDS] = {
	{ &activeCrimsonInput.ButtonConfig.dante1P,
	  &activeCrimsonInput.ButtonConfig.vergil1P },
	{ &activeCrimsonInput.ButtonConfig.dante2P,
	  &activeCrimsonInput.ButtonConfig.vergil2P },
	{ &activeCrimsonInput.ButtonConfig.dante3P,
	  &activeCrimsonInput.ButtonConfig.vergil3P },
	{ &activeCrimsonInput.ButtonConfig.dante4P,
	  &activeCrimsonInput.ButtonConfig.vergil4P }
};

CrimsonInput::BindPair(*queuedConfigInputs[PLAYER_COUNT][2])[NUM_GAMEPADBINDS] = {
	{ &queuedCrimsonInput.ButtonConfig.dante1P,
	  &queuedCrimsonInput.ButtonConfig.vergil1P },
	{ &queuedCrimsonInput.ButtonConfig.dante2P,
	  &queuedCrimsonInput.ButtonConfig.vergil2P },
	{ &queuedCrimsonInput.ButtonConfig.dante3P,
	  &queuedCrimsonInput.ButtonConfig.vergil3P },
	{ &queuedCrimsonInput.ButtonConfig.dante4P,
	  &queuedCrimsonInput.ButtonConfig.vergil4P }
};

// Default bindings in the new dual-slot format (BindPair).
// Slot A = traditional GAMEPAD value, Slot B = 0 unbound (except TAUNT: TOUCHPAD_RIGHT).
static const CrimsonInput::BindPair s_defaultBinds[NUM_GAMEPADBINDS] = {
	{ GAMEPAD::UP,                  0 },                          // UP
	{ GAMEPAD::DOWN,                0 },                          // DOWN
	{ GAMEPAD::RIGHT,               0 },                          // RIGHT
	{ GAMEPAD::LEFT,                0 },                          // LEFT
	{ GAMEPAD::Y,                   0 },                          // MELEE ATK
	{ GAMEPAD::A,                   0 },                          // JUMP
	{ GAMEPAD::B,                   0 },                          // STYLE
	{ GAMEPAD::X,                   0 },                          // SHOOT
	{ GAMEPAD::LEFT_SHOULDER,       0 },                          // DT
	{ GAMEPAD::LEFT_TRIGGER,        0 },                          // CHANGE GUN
	{ GAMEPAD::LEFT_STICK_CLICK,    0 },                          // CHANGE TARGET
	{ GAMEPAD::RIGHT_SHOULDER,      0 },                          // LOCK ON
	{ GAMEPAD::RIGHT_TRIGGER,       0 },                          // CHANGE SWORD
	{ GAMEPAD::RIGHT_STICK_CLICK,   0 },                          // DEFAULT CAMERA
	{ GAMEPAD::BACK,                GAMEPAD::TOUCHPAD_RIGHT },    // TAUNT
	{ GAMEPAD::START,               0 },                          // START
	{ GAMEPAD::RIGHT_STICK_CLICK,   0 },                          // DOPPEL_SWITCH_BUTTON (16)
	{ GAMEPAD::BACK,                GAMEPAD::TOUCHPAD_RIGHT },    // BACKWARDS SWITCH (17)
};

// Action names for the new UI (matches BTImGuiCtx old action names)
static const char* s_gamepadActionNames[NUM_BINDS_WITHOUT_START] = {
	"UP", "DOWN", "RIGHT", "LEFT",
	"MELEE ATK", "JUMP", "STYLE", "SHOOT",
	"DT", "CHANGE GUN", "CHANGE TARGET", "LOCK ON",
	"CHANGE SWORD", "DEFAULT CAMERA", "TAUNT", "START",
	"DOPPEL SWITCH", "BACKWARDS SWITCH",
};

// 0 = Dante, 1 = Vergil bind set.
static uint8_t GetCharacterBindSlot(uint8 character) {
    const auto characterIndex = character;

    // Only Dante/Vergil are relevant for activeButtonConfig switching.
    if (characterIndex == static_cast<uint8_t>(CHARACTER::VERGIL)) {
        return 1;
    }
    if (characterIndex == static_cast<uint8_t>(CHARACTER::DANTE)) {
        return 0;
    }

    // Fallback: if the game uses raw 0/1 slots, honor them.
    if (characterIndex == 1) {
        return 1;
    }

    // If CHARACTER_COUNT is a constexpr/enum (not a macro), #if won't work. Use a runtime check.
    if (CHARACTER_COUNT > 1 && characterIndex < CHARACTER_COUNT) {
        return characterIndex;
    }

    return 0;
}

bool IsControllerSwitchPressedImpl(uint8 playerIndex, uint8 characterIndex, uint8 entityIndex, uint8 character,
    uint8 gamepadIndex, uint8 binding, uint16 buttons, uint8 wordSelect, bool forHotswap) {
    const bool validPlayer = playerIndex < PLAYER_COUNT;

    PlayerActorData* pairedMainActor = nullptr;
    // Advanced Doppel can run another character's model but replays its paired main's input,
    // so it reads the main's bind set.
    if (entityIndex == ENTITY::CLONE && validPlayer && characterIndex < CHARACTER_COUNT) {
        auto& mainActorData = GetNewActorData(playerIndex, characterIndex, ENTITY::MAIN);
        if (mainActorData.baseAddr) {
            pairedMainActor = reinterpret_cast<PlayerActorData*>(mainActorData.baseAddr);
            character = static_cast<uint8>(pairedMainActor->character);
        }
    }

    if (!validPlayer) {
        playerIndex = 0;
    }

    if (binding == BINDING::SWITCH_BUTTON && playerIndex == 0 && CrimsonMouse::DoppelSwitchBindDown()) {
        return true;
    }

    const auto characterSlot = GetCharacterBindSlot(character);
    const CrimsonInput::BindPair* binds = activeCrimsonInput.GamepadBinds(playerIndex, characterSlot);
    const CrimsonInput::BindPair& bind = binds[binding];

    // Pad bits only, touchpad zones are above the mask.
    auto standardMask = [](const CrimsonInput::BindPair& pair) -> uint16 {
        return static_cast<uint16>((pair.slotA <= 0xFFFF ? pair.slotA : 0) | (pair.slotB <= 0xFFFF ? pair.slotB : 0));
    };

    // Canonical 1P pad records carry default action bits, so custom switch actions read the raw
    // controller bits sampled with that record instead. Clones use the delayed sample's side channel.
    uint16 matchButtons = buttons;
    bool rawPath = false;
    uint32 rawTouchZone = 0;
    const bool canonicalSource = (entityIndex == ENTITY::CLONE)
        ? (pairedMainActor != nullptr)
        : (gamepadIndex == 0);
    if (canonicalSource) {
        uint16 rawHeld = 0;
        uint16 rawPressed = 0;
        bool haveRaw = false;
        if (entityIndex == ENTITY::CLONE) {
            haveRaw = CrimsonHighFPSFixes::GetDelayedRawButtons(pairedMainActor->inputHistory, rawHeld, rawPressed, &rawTouchZone);
        }
        else if (UseIndependentPlayerOneInput()) {
            haveRaw = GetIndependentPlayerOneRawButtons(rawHeld, rawPressed, &rawTouchZone);
        }
        if (haveRaw) {
            rawPath = true;
            if (wordSelect == CONTROLLER_SWITCH_HELD) {
                matchButtons = rawHeld;
            }
            else if (wordSelect == CONTROLLER_SWITCH_PRESSED) {
                matchButtons = rawPressed;
            }
            else {
                matchButtons = static_cast<uint16>(rawHeld | rawPressed);
            }
        }
    }

    // Hotswap shortcut, the L3+R3 chord is a combo of the actor's own camera and change target
    // buttons, the other slot still fires on its own.
    CrimsonInput::BindPair alternate = bind;
    if (forHotswap && activeCrimsonConfig.GUI.disableGamepadShortcut
        && (alternate.slotA == GAMEPAD::LEFT_PLUS_RIGHT_STICK_CLICK || alternate.slotB == GAMEPAD::LEFT_PLUS_RIGHT_STICK_CLICK)) {
        if ((matchButtons & standardMask(binds[BINDING::DEFAULT_CAMERA])) != 0
            && (matchButtons & standardMask(binds[BINDING::CHANGE_TARGET])) != 0) return true;
        if (alternate.slotA == GAMEPAD::LEFT_PLUS_RIGHT_STICK_CLICK) alternate.slotA = 0;
        if (alternate.slotB == GAMEPAD::LEFT_PLUS_RIGHT_STICK_CLICK) alternate.slotB = 0;
    }

    // The pad drops START when the START action no longer includes it, so a START-only bind
    // falls back to the action's default button, same as the BindTable correction.
    uint16 mask = standardMask(alternate);
    if (!rawPath && mask == GAMEPAD::START && (standardMask(binds[BINDING::START]) & GAMEPAD::START) == 0) {
        mask = static_cast<uint16>(s_defaultBinds[binding].slotA);
    }

    bool pressed = (matchButtons & mask) != 0;
    if (!pressed && (alternate.slotA > 0xFFFF || alternate.slotB > 0xFFFF)) {
        if (rawPath) {
            if (rawTouchZone != 0) {
                pressed = GAMEPAD::TouchpadZoneMatches(alternate.slotA, rawTouchZone)
                    || GAMEPAD::TouchpadZoneMatches(alternate.slotB, rawTouchZone);
            }
        }
        else if (!CrimsonMouseMenu::ImGuiMouseOpen()) {
            pressed = CrimsonSDL::IsTouchpadBindingActive(playerIndex, alternate.slotA, alternate.slotB);
        }
    }
    if (!pressed) return false;

    // Change target owns the pad shortcut, pressing switch while it is held does nothing.
    if (forHotswap && !activeCrimsonConfig.GUI.disableGamepadShortcut
        && (matchButtons & standardMask(binds[BINDING::CHANGE_TARGET])) != 0) return false;

    return true;
}

static uint8_t GetCharacterBindSlotFromPlayerIndex(uint8 playerIndex) {
	PlayerActorData* actorDataPtr = nullptr;
	auto& playerData = GetPlayerData(playerIndex);

	if (activeConfig.Actor.enable) {
		auto& activeNewActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (activeNewActorData.baseAddr) {
			actorDataPtr = reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
		}
	}
	else {
		actorDataPtr = GetVanillaPlayerActor();
	}
	if (!actorDataPtr) {
		return 0;
	}
	auto& actorData = *actorDataPtr;

	return GetCharacterBindSlot(static_cast<uint8>(actorData.character));
}

static uint32& SelectedProfileIndex(CrimsonInput& input, int characterSlot) {
	return (characterSlot == 1) ? input.vergilInputProfile : input.danteInputProfile;
}

static CrimsonInput::InputProfile* FindProfile(CrimsonInput& input, int characterSlot, int profileIndex) {
	if (profileIndex < 0 || profileIndex >= static_cast<int>(input.inputProfiles.size())) {
		return nullptr;
	}
	return &input.inputProfiles[profileIndex];
}

static CrimsonInput::InputProfile* SelectedProfileFor(CrimsonInput& input, int characterSlot) {
	if (input.inputProfiles.empty()) input.inputProfiles.push_back(CrimsonInput::MakeDefaultProfile());
	auto& selected = SelectedProfileIndex(input, characterSlot);
	if (selected >= input.inputProfiles.size()) selected = 0;
	return &input.inputProfiles[selected];
}

static void CommitInputProfile(int characterSlot, uint32 index, CrimsonInput::InputProfile profile) {
	if (index >= activeCrimsonInput.inputProfiles.size() || index >= queuedCrimsonInput.inputProfiles.size()
		|| CrimsonInput::SameProfileSettings(activeCrimsonInput.inputProfiles[index], profile)) return;
	if (index == 0) {
		unsigned int number = 1;
		for (;;) {
			profile.name = "New Profile " + std::to_string(number++);
			bool exists = false;
			for (const auto& entry : activeCrimsonInput.inputProfiles) if (entry.name == profile.name) { exists = true; break; }
			if (!exists) break;
		}
		activeCrimsonInput.inputProfiles.push_back(profile);
		queuedCrimsonInput.inputProfiles.push_back(profile);
		index = static_cast<uint32>(activeCrimsonInput.inputProfiles.size() - 1);
		SelectedProfileIndex(activeCrimsonInput, characterSlot) = index;
		SelectedProfileIndex(queuedCrimsonInput, characterSlot) = index;
	} else {
		activeCrimsonInput.inputProfiles[index] = profile;
		queuedCrimsonInput.inputProfiles[index] = profile;
	}
	ApplySelectedKeyboardProfile();
	GUI::save = true;
}

static void CommitControllerProfile(int player, int character, uint32 index, CrimsonInput::ControllerProfile profile) {
	if (index >= activeCrimsonInput.controllerProfiles.size() || index >= queuedCrimsonInput.controllerProfiles.size()
		|| CrimsonInput::SameControllerBinds(activeCrimsonInput.controllerProfiles[index], profile)) return;
	if (index == 0) {
		unsigned int number = 1;
		for (;;) {
			profile.name = "New Profile " + std::to_string(number++);
			bool exists = false;
			for (const auto& entry : activeCrimsonInput.controllerProfiles) if (entry.name == profile.name) { exists = true; break; }
			if (!exists) break;
		}
		activeCrimsonInput.controllerProfiles.push_back(profile);
		queuedCrimsonInput.controllerProfiles.push_back(profile);
		index = static_cast<uint32>(activeCrimsonInput.controllerProfiles.size() - 1);
		activeCrimsonInput.ControllerProfileIndex(player, character) = index;
		queuedCrimsonInput.ControllerProfileIndex(player, character) = index;
	} else {
		activeCrimsonInput.controllerProfiles[index] = profile;
		queuedCrimsonInput.controllerProfiles[index] = profile;
	}
	activeCrimsonInput.ApplyControllerProfiles();
	queuedCrimsonInput.ApplyControllerProfiles();
	GUI::save = true;
}

uint8 GetRuntimeCharacterSlot() {
	static uint8 s_lastSlot = 0;

	PlayerActorData* actorData = nullptr;
	auto& playerData = GetPlayerData(0);

	if (activeConfig.Actor.enable) {
		auto& newActorData = GetNewActorData(0, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (newActorData.baseAddr) {
			actorData = reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
		}
	} else {
		actorData = GetVanillaPlayerActor();
	}

	if (!actorData) {
		// Nothing spawned yet, keep the last character we saw.
		return s_lastSlot;
	}

	s_lastSlot = (actorData->character == CHARACTER::VERGIL) ? 1 : 0;
	return s_lastSlot;
}

CrimsonInput::InputProfile& GetRuntimeProfile(CrimsonInput& input) {
	return *SelectedProfileFor(input, GetRuntimeCharacterSlot());
}

namespace {

struct IndependentPlayerOneSample {
    bool active = false;
    bool havePreviousRaw = false;
    uint16 rawHeld = 0;
    uint16 rawPressed = 0;
    uint16 previousRawHeld = 0;
    uint32 rawTouchZone = 0;
};

IndependentPlayerOneSample s_playerOneSample;

void UpdateIndependentPlayerOneSample(uint16 rawHeld, uint32 rawTouchZone) {
    if (!s_playerOneSample.havePreviousRaw) {
        s_playerOneSample.previousRawHeld = rawHeld;
        s_playerOneSample.havePreviousRaw = true;
        s_playerOneSample.rawPressed = 0;
    }
    else {
        s_playerOneSample.rawPressed = static_cast<uint16>(rawHeld & ~s_playerOneSample.previousRawHeld);
        s_playerOneSample.previousRawHeld = rawHeld;
    }
    s_playerOneSample.rawHeld = rawHeld;
    s_playerOneSample.rawTouchZone = rawTouchZone;
    s_playerOneSample.active = true;
}

} // namespace

bool UseIndependentPlayerOneInput() {
    return s_playerOneSample.active;
}

bool GetIndependentPlayerOneRawButtons(uint16& held, uint16& pressed, uint32* touchZone) {
    if (!s_playerOneSample.active) {
        return false;
    }
    held = s_playerOneSample.rawHeld;
    pressed = s_playerOneSample.rawPressed;
    if (touchZone) {
        *touchZone = s_playerOneSample.rawTouchZone;
    }
    return true;
}

void ResetIndependentPlayerOneInput() {
    s_playerOneSample = {};
}

void NormalizePlayerOneController(XINPUT_STATE* state, bool allowTouchpad) {
    if (!state) {
        return;
    }

    const XINPUT_GAMEPAD raw = state->Gamepad;
    uint16 rawHeld = static_cast<uint16>(GAMEPAD::FromXInput(raw.wButtons));
    if (raw.bLeftTrigger > 0x80) rawHeld |= GAMEPAD::LEFT_TRIGGER;
    if (raw.bRightTrigger > 0x80) rawHeld |= GAMEPAD::RIGHT_TRIGGER;

    uint32 rawTouchZone = 0;
    if (allowTouchpad) {
        if (SDL_Gamepad* pad = CrimsonSDL::GetControllerForPlayer(0)) {
            rawTouchZone = CrimsonSDL::GetTouchpadZone(pad);
        }
    }
    UpdateIndependentPlayerOneSample(rawHeld, rawTouchZone);

    const auto characterSlot = GetRuntimeCharacterSlot();
    const CrimsonInput::BindPair* binds = activeCrimsonInput.GamepadBinds(0, characterSlot);

    uint16 actionButtons = 0;
    bool leftTrigger = false;
    bool rightTrigger = false;
    for (int action = 0; action < 16; action++) {
        const CrimsonInput::BindPair& bind = binds[action];
        bool active = false;
        for (int slot = 0; slot < 2 && !active; slot++) {
            const uint32 value = (slot == 0) ? bind.slotA : bind.slotB;
            if (value == 0) {
                continue;
            }
            if (value <= 0xFFFF) {
                if ((rawHeld & static_cast<uint16>(value)) != 0) {
                    active = true;
                }
            }
            else if (rawTouchZone != 0 && GAMEPAD::TouchpadZoneMatches(value, rawTouchZone)) {
                active = true;
            }
        }
        if (!active) {
            continue;
        }

        // Each action resolves to the default bit the native BindTable and keyboard merge share.
        const uint16 actionBit = static_cast<uint16>(s_defaultBinds[action].slotA);
        if (actionBit == GAMEPAD::LEFT_TRIGGER) {
            leftTrigger = true;
        }
        else if (actionBit == GAMEPAD::RIGHT_TRIGGER) {
            rightTrigger = true;
        }
        else {
            actionButtons = static_cast<uint16>(actionButtons | GAMEPAD::ToXInput(actionBit));
        }
    }

    state->Gamepad.wButtons = actionButtons;
    state->Gamepad.bLeftTrigger = leftTrigger ? 0xFF : 0;
    state->Gamepad.bRightTrigger = rightTrigger ? 0xFF : 0;
}

uint16 g_crimsonExtraBinds[2] = {};

static void __fastcall sub_1401EB170(PlayerActorData* a1) {
    if (!a1) {
        s_ButtonToActionHook->GetTrampoline<decltype(&sub_1401EB170)>()(a1);
        return;
    }

    // Resolved here, then only the game's own entries are written to its table (see GAME_BIND_TABLE_ENTRIES).
    BindTable resolvedBinds = {};
    BindTable* mainBinds = &resolvedBinds;

    const auto playerIndex = (static_cast<uint32_t>(a1->newPlayerIndex) < PLAYER_COUNT) ? a1->newPlayerIndex : 0;
    const auto characterSlot = GetCharacterBindSlot(static_cast<uint8>(a1->character));

    if (characterSlot >= 2) {
        s_ButtonToActionHook->GetTrampoline<decltype(&sub_1401EB170)>()(a1);
        return;
    }

    const CrimsonInput::BindPair* configBinds = (*activeConfigInputs[playerIndex][characterSlot]);

    // Combine both slots. Touchpad zones (> 0xFFFF) are excluded from BindTable
    // and handled via gamepad state injection in Hooked_XInputGetState.
    #define BINDVAL(idx) (uint16_t)( \
        ((configBinds[idx].slotA <= 0xFFFF ? configBinds[idx].slotA : 0) | \
         (configBinds[idx].slotB <= 0xFFFF ? configBinds[idx].slotB : 0)) & 0xFFFF)

    if (UseIndependentPlayerOneInput() && (!activeConfig.Actor.enable || a1->newGamepad == 0)) {
        // Controller bits are already canonical default action bits for this pad, so the
        // native keyboard merge and Crimson's extra binds share the same 15 entries.
        mainBinds->up              = static_cast<uint16_t>(s_defaultBinds[0].slotA);
        mainBinds->down            = static_cast<uint16_t>(s_defaultBinds[1].slotA);
        mainBinds->right           = static_cast<uint16_t>(s_defaultBinds[2].slotA);
        mainBinds->left            = static_cast<uint16_t>(s_defaultBinds[3].slotA);
        mainBinds->melee_atk       = static_cast<uint16_t>(s_defaultBinds[4].slotA);
        mainBinds->jump            = static_cast<uint16_t>(s_defaultBinds[5].slotA);
        mainBinds->style           = static_cast<uint16_t>(s_defaultBinds[6].slotA);
        mainBinds->shoot           = static_cast<uint16_t>(s_defaultBinds[7].slotA);
        mainBinds->dt              = static_cast<uint16_t>(s_defaultBinds[8].slotA);
        mainBinds->change_gun      = static_cast<uint16_t>(s_defaultBinds[9].slotA);
        mainBinds->change_target   = static_cast<uint16_t>(s_defaultBinds[10].slotA);
        mainBinds->lock_on         = static_cast<uint16_t>(s_defaultBinds[11].slotA);
        mainBinds->change_sword    = static_cast<uint16_t>(s_defaultBinds[12].slotA);
        mainBinds->default_camera  = static_cast<uint16_t>(s_defaultBinds[13].slotA);
        mainBinds->taunt           = static_cast<uint16_t>(s_defaultBinds[14].slotA);
        mainBinds->start           = static_cast<uint16_t>(s_defaultBinds[15].slotA);
        mainBinds->switch_button   = BINDVAL(16);
    }
    else {
        mainBinds->up              = BINDVAL(0);
        mainBinds->down            = BINDVAL(1);
        mainBinds->right           = BINDVAL(2);
        mainBinds->left            = BINDVAL(3);
        mainBinds->melee_atk       = BINDVAL(4);
        mainBinds->jump            = BINDVAL(5);
        mainBinds->style           = BINDVAL(6);
        mainBinds->shoot           = BINDVAL(7);
        mainBinds->dt              = BINDVAL(8);
        mainBinds->change_gun      = BINDVAL(9);
        mainBinds->change_target   = BINDVAL(10);
        mainBinds->lock_on         = BINDVAL(11);
        mainBinds->change_sword    = BINDVAL(12);
        mainBinds->default_camera  = BINDVAL(13);
        mainBinds->taunt           = BINDVAL(14);
        mainBinds->start           = BINDVAL(15);
        mainBinds->switch_button   = BINDVAL(16);

        // START-rebound BindTable correction
        // When the START action (index 15) no longer includes GAMEPAD::START,
        // any other action bound ONLY to START would break: Hooked_XInputGetState
        // strips 0x0010 from wButtons, leaving nothing to match the BindTable.
        // Fix: replace those entries with the action's default button.
        if ((mainBinds->start & GAMEPAD::START) == 0) {
            uint16_t* fields = &mainBinds->up;
            for (int a = 0; a < 17; a++) {
                if (a == 15) continue;
                if (fields[a] == GAMEPAD::START) {
                    fields[a] = (uint16_t)s_defaultBinds[a].slotA;
                }
            }
        }

        // Touchpad-only BindTable correction
        // When an action's only bindings are touchpad zones (>0xFFFF), the
        // BindTable entry is 0. Fix by setting a non-conflicting standard
        // button so the game's comparison works when Hooked_XInputGetState
        // injects that button into wButtons. Runs here (not in the XInput
        // hook) so sub_1401EB170 never overwrites the correction.
        {
            uint16_t* fields = &mainBinds->up;

            // Read touchpad state for this player's physical slot
            int physSlot = (int)activeCrimsonInput.xinputSlots[playerIndex];
            SDL_Gamepad* pad = NULL;
            if (physSlot >= 0 && physSlot < 4)
                pad = CrimsonSDL::GetControllerByPhysicalSlot(physSlot);
            else if (physSlot >= 4) {
                size_t ei = (size_t)(physSlot - 4);
                if (ei < CrimsonSDL::sdlGamepadsExtra.size())
                    pad = CrimsonSDL::sdlGamepadsExtra[ei];
            }
            uint32_t touchZone = pad ? CrimsonSDL::GetTouchpadZone(pad) : 0;

            // Snapshot physical buttons for suppression gating
            XINPUT_STATE xiState = {};
            bool xiValid = false;
            if (physSlot >= 0 && physSlot < 4) {
                if (CrimsonSDL::PopulateXInputStateFromSdlSlot(physSlot, &xiState))
                    xiValid = true;
            }
            if (!xiValid && physSlot >= 0 && physSlot < 4) {
                if (XI::new_XInputGetState && XI::new_XInputGetState((DWORD)physSlot, &xiState) == ERROR_SUCCESS)
                    xiValid = true;
            }
            uint32_t physicalButtons = xiValid ? GAMEPAD::FromXInput(xiState.Gamepad.wButtons) : 0;

            for (int a = 0; a < 17; a++) {
                if (fields[a] != 0) continue;

                uint32_t rawA = configBinds[a].slotA;
                uint32_t rawB = configBinds[a].slotB;
                bool hasTouchpad = (rawA > 0xFFFF) || (rawB > 0xFFFF);
                bool hasStandard = (rawA > 0 && rawA <= 0xFFFF) || (rawB > 0 && rawB <= 0xFFFF);
                if (hasStandard || !hasTouchpad) continue;

                // Only correct when the matching touchpad zone is pressed
                // (touchZone==0 means no touchpad press — leave BindTable at 0).
                if (touchZone == 0) continue;
                bool zoneMatches = (rawA > 0xFFFF && GAMEPAD::TouchpadZoneMatches(rawA, touchZone))
                                || (rawB > 0xFFFF && GAMEPAD::TouchpadZoneMatches(rawB, touchZone));
                if (!zoneMatches) continue;

                // Resolve a non-conflicting fallback button
                uint32_t btn = s_defaultBinds[a].slotA;

                bool conflicts = false;
                for (int other = 0; other < 17; other++) {
                    if (other == a) continue;
                    if (fields[other] & btn) { conflicts = true; break; }
                }

                if (conflicts) {
                    static constexpr uint32_t candidates[] = {
                        GAMEPAD::LEFT_TRIGGER, GAMEPAD::RIGHT_TRIGGER,
                        GAMEPAD::LEFT_SHOULDER, GAMEPAD::RIGHT_SHOULDER,
                        GAMEPAD::Y, GAMEPAD::B, GAMEPAD::A, GAMEPAD::X,
                        GAMEPAD::BACK, GAMEPAD::LEFT_STICK_CLICK, GAMEPAD::RIGHT_STICK_CLICK,
                        GAMEPAD::UP, GAMEPAD::RIGHT, GAMEPAD::DOWN, GAMEPAD::LEFT,
                    };
                    bool found = false;
                    for (uint32_t bit : candidates) {
                        if (bit == GAMEPAD::START) continue;
                        bool bitOk = true;
                        for (int other = 0; other < 17; other++) {
                            if (other == a) continue;
                            if (fields[other] & bit) { bitOk = false; break; }
                        }
                        if (bitOk) { btn = bit; found = true; break; }
                    }

                    if (!found && physicalButtons == 0) {
                        // Suppress conflicting button from other actions'
                        // BindTable entries (touchpad is sole input).
                        for (int other = 0; other < 17; other++) {
                            if (other == a) continue;
                            if (fields[other] & btn)
                                fields[other] &= ~((uint16_t)btn);
                        }
                    }
                }

                fields[a] = (uint16_t)btn;
            }
        }
    }

    #undef BINDVAL

    CopyMemory(appBaseAddr + 0xD6CE80 + 0xA, mainBinds, GAME_BIND_TABLE_SIZE);
    g_crimsonExtraBinds[0] = mainBinds->start;
    g_crimsonExtraBinds[1] = mainBinds->switch_button;

    // Replays a buffered Ecstasy cancel before the game decodes these buttons into commands.
    CrimsonGameplay::BufferEcstasyCancelInput(*a1);
    CrimsonShootingStar::BufferCancelInput(*a1);

    s_ButtonToActionHook->GetTrampoline<decltype(&sub_1401EB170)>()(a1);
}

class CUIDControl
{
public:
	char pad_0000[8]; //0x0000
	uint32_t someFlag; //0x0008
	uint32_t N000020E2; //0x000C
	char pad_0010[8]; //0x0010
	float N00000052; //0x0018
	char pad_001C[11812]; //0x001C
	uint8_t visible; //0x2E40
	uint8_t cursor; //0x2E41
	uint8_t N000020DC; //0x2E42
	uint8_t N000020DF; //0x2E43
}; //Size: 0x2E44
static_assert(offsetof(CUIDControl, visible) == 0x2E40);

CUIDControl* g_control_ui = nullptr;

bool IsControlUIOpen() {
	// Main menu keeps CUIDControl alive after exit (+8 == 2), only in-game destroys it.
	return g_control_ui && (g_control_ui->someFlag & 0xFF) != 2;
}
bool g_showControllerRemap = false;
uint32 g_hdcKeybinds[NUM_KEYBINDS];

static CUIDControl* __fastcall CUIDControl__CUIDControl_sub_1402817C0(__int64 a1) {
    auto result = s_CUIDControlConsHook->GetTrampoline<decltype(&CUIDControl__CUIDControl_sub_1402817C0)>()(a1);
    g_control_ui = result;
    return result;
}

static uintptr_t __fastcall CUIDControl_Destructor_sub_140281840(uintptr_t block, char a2) {
    g_control_ui = nullptr;
    return s_CUIDControlDestHook->GetTrampoline<decltype(&CUIDControl_Destructor_sub_140281840)>()(block, a2);
}

static void CUIDControl_Close() {
    assert(g_control_ui && "CUIDControl instance is null!");
    g_control_ui->cursor = 15; // CUID exit button index
    g_control_ui->someFlag = 2; // idk some cWork thing?
}

static const char* GetXInputControllerName(DWORD userIndex) {
    // Sentinel values ≥ 4 indicate SDL slots
    if (userIndex >= 4) {
        static std::string s_sdlNames[8];
        size_t extrasIdx = (size_t)(userIndex - 4);
        const char* name = CrimsonSDL::GetControllerNameForXInputSlot((int)userIndex);
        if (name && name[0]) {
            s_sdlNames[extrasIdx] = name;
        } else {
            s_sdlNames[extrasIdx] = "SDL Controller";
        }
        return s_sdlNames[extrasIdx].c_str();
    }

    static std::string s_names[PLAYER_COUNT];
    static bool        s_isSdlName[PLAYER_COUNT] = { false };
    static DWORD       s_lastCheck[PLAYER_COUNT] = {};
    static DWORD       s_tick = 0;
    ++s_tick;

    if (userIndex >= (DWORD)PLAYER_COUNT) return "Unknown";

    // Refresh every ~300 calls (UI frames) to catch connect/disconnect
    if ((s_tick - s_lastCheck[userIndex]) <= 300u && !s_names[userIndex].empty())
        return s_names[userIndex].c_str();
    s_lastCheck[userIndex] = s_tick;

    XINPUT_CAPABILITIES caps = {};
    if (XInputGetCapabilities(userIndex, XINPUT_FLAG_GAMEPAD, &caps) != ERROR_SUCCESS) {
        s_names[userIndex] = "Disconnected";
        s_isSdlName[userIndex] = false;
        return s_names[userIndex].c_str();
    }

    // Prefer the real controller name from SDL (bypasses Steam Input emulated names).
    // Once we get an SDL name, stick with it — never fall back to HID names
    // for this slot, which prevents flickering between real/emulated names.
    const char* sdlName = CrimsonSDL::GetControllerNameForXInputSlot((int)userIndex);
    if (sdlName && sdlName[0]) {
        s_names[userIndex] = sdlName;
        s_isSdlName[userIndex] = true;
        return s_names[userIndex].c_str();
    }

    // If we previously had an SDL name, keep using it even if SDL temporarily
    // can't provide one (e.g. during controller remap). It will refresh next cycle.
    if (s_isSdlName[userIndex] && !s_names[userIndex].empty()) {
        return s_names[userIndex].c_str();
    }

    // Attempt to read the HID product string via Raw Input + dynamically loaded hid.dll
    auto tryGetProductName = [&]() -> std::string {
        UINT count = 0;
        if (GetRawInputDeviceList(nullptr, &count, sizeof(RAWINPUTDEVICELIST)) != 0 || count == 0)
            return {};

        std::vector<RAWINPUTDEVICELIST> list(count);
        if (GetRawInputDeviceList(list.data(), &count, sizeof(RAWINPUTDEVICELIST)) == (UINT)-1)
            return {};

        // Load hid.dll at runtime so hid.lib is not required
        static HMODULE hHid = LoadLibraryA("hid.dll");
        typedef BOOLEAN(WINAPI* PFN_HidD_GetProductString)(HANDLE, PVOID, ULONG);
        static auto pfnGetProductString = hHid
            ? (PFN_HidD_GetProductString)GetProcAddress(hHid, "HidD_GetProductString")
            : nullptr;

        // XInput HID devices contain "IG_" in their Raw Input path.
        // Their enumeration order corresponds to XInput user indices.
        DWORD xiSlot = 0;
        for (const auto& dev : list) {
            if (dev.dwType != RIM_TYPEHID) continue;

            UINT len = 0;
            GetRawInputDeviceInfoA(dev.hDevice, RIDI_DEVICENAME, nullptr, &len);
            if (len == 0) continue;

            std::string path(len, '\0');
            GetRawInputDeviceInfoA(dev.hDevice, RIDI_DEVICENAME, path.data(), &len);

            if (path.find("IG_") == std::string::npos) continue;
            if (xiSlot++ != userIndex) continue;

            if (pfnGetProductString) {
                HANDLE hDev = CreateFileA(path.c_str(), 0,
                    FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
                if (hDev != INVALID_HANDLE_VALUE) {
                    WCHAR ws[128] = {};
                    if (pfnGetProductString(hDev, ws, sizeof(ws))) {
                        char mb[128] = {};
                        WideCharToMultiByte(CP_UTF8, 0, ws, -1, mb, sizeof(mb), nullptr, nullptr);
                        CloseHandle(hDev);
                        return std::string(mb);
                    }
                    CloseHandle(hDev);
                }
            }
            break;
        }
        return {};
    };

    std::string name = tryGetProductName();
    if (!name.empty()) {
        s_names[userIndex] = name;
        return s_names[userIndex].c_str();
    }

    // Fallback: use capability subtype when the product string is unavailable
    switch (caps.SubType) {
        case XINPUT_DEVSUBTYPE_GAMEPAD:      s_names[userIndex] = "Gamepad";      break;
        case XINPUT_DEVSUBTYPE_WHEEL:        s_names[userIndex] = "Wheel";        break;
        case XINPUT_DEVSUBTYPE_ARCADE_STICK: s_names[userIndex] = "Arcade Stick"; break;
        case XINPUT_DEVSUBTYPE_FLIGHT_STICK: s_names[userIndex] = "Flight Stick"; break;
        case XINPUT_DEVSUBTYPE_DANCE_PAD:    s_names[userIndex] = "Dance Pad";    break;
        case XINPUT_DEVSUBTYPE_GUITAR:       s_names[userIndex] = "Guitar";       break;
        case XINPUT_DEVSUBTYPE_DRUM_KIT:     s_names[userIndex] = "Drum Kit";     break;
        default:                             s_names[userIndex] = "Controller";   break;
    }
    return s_names[userIndex].c_str();
}

static const char* s_keybindActionNames[NUM_KEYBINDS] = {
    "SELECT / TAUNT",
    "LB / DEVIL TRIGGER",
    "LS / CHANGE TARGET",
    "DPAD UP / ITEM SCREEN",
    "DPAD RIGHT / MAP SCREEN",
    "DPAD DOWN / EQUIP SCREEN",
    "DPAD LEFT / FILE SCREEN",
    "START",
    "RB / LOCK ON",
    "RS / DEFAULT CAMERA",
    "Y / MELEE ATK",
    "B / STYLE",
    "A / JUMP",
    "X / SHOOT",
    "LEFT ANALOG UP",
    "LEFT ANALOG RIGHT",
    "LEFT ANALOG DOWN",
    "LEFT ANALOG LEFT",
    "RIGHT ANALOG UP",
    "RIGHT ANALOG RIGHT",
    "RIGHT ANALOG DOWN",
    "RIGHT ANALOG LEFT",
    "LT / CHANGE GUN",
    "RT / CHANGE DEVIL ARM",
};

static const char* s_directWeaponActionNames[NUM_DIRECT_WEAPON_BINDS] = {
    "MELEE SLOT 1",
    "MELEE SLOT 2",
    "MELEE SLOT 3",
    "MELEE SLOT 4",
    "MELEE SLOT 5",
    "GUN SLOT 1",
    "GUN SLOT 2",
    "GUN SLOT 3",
    "GUN SLOT 4",
    "GUN SLOT 5",
};

static const char* s_menuActionNames[NUM_MENU_BINDS] = {
    "CONFIRM",
    "BACK",
    "PAUSE",
    "TAB LEFT (L1)",
    "TAB RIGHT (R1)",
    "INFO",
};

static const char* s_styleActionNames[NUM_STYLE_BINDS] = {
    "QUICKSILVER",
    "DOPPELGANGER",
    "DARKSLAYER",
};

static const char* s_doppelSwitchActionName = "DOPPEL SWITCH";

// The M&K bind lists a bind can live in.
enum {
    BIND_GROUP_KEYS,
    BIND_GROUP_DIRECT_WEAPON,
    BIND_GROUP_MENU,
    BIND_GROUP_STYLE,
    BIND_GROUP_DOPPEL_SWITCH,
};

static const char* BindActionName(int group, int index) {
    switch (group) {
        case BIND_GROUP_DIRECT_WEAPON: return s_directWeaponActionNames[index];
        case BIND_GROUP_MENU: return s_menuActionNames[index];
        case BIND_GROUP_STYLE: return s_styleActionNames[index];
        case BIND_GROUP_DOPPEL_SWITCH: return s_doppelSwitchActionName;
        default: return s_keybindActionNames[index];
    }
}

static CrimsonInput::BindPair& BindAt(CrimsonInput::InputProfile& profile, int group, int index) {
    switch (group) {
        case BIND_GROUP_DIRECT_WEAPON: return profile.directWeaponBinds[index];
        case BIND_GROUP_MENU: return profile.menuBinds[index];
        case BIND_GROUP_STYLE: return profile.styleBinds[index];
        case BIND_GROUP_DOPPEL_SWITCH: return profile.doppelSwitchBind;
        default: return profile.binds[index];
    }
}

// The mk*SwitchMode that belongs to a style bind.
static uint8& MkStyleSwitchMode(CrimsonInput& input, int styleBind) {
    switch (styleBind) {
        case CrimsonInput::STYLE_BIND_QUICKSILVER: return input.mkQuicksilverSwitchMode;
        case CrimsonInput::STYLE_BIND_DOPPELGANGER: return input.mkDoppelgangerSwitchMode;
        default: return input.mkDarkslayerSwitchMode;
    }
}

static const char* s_mouseButtonNames[CrimsonMouse::ACTION_COUNT] = {
    "Left Click",
    "Right Click",
    "Middle Click",
    "Mouse 4",
    "Mouse 5",
    "Wheel Up",
    "Wheel Down",
};

static const char* BindName(uint32 bind) {
    if (bind == 0) {
        return "UNBOUND";
    }
    if (CrimsonInput::IsKeyBind(bind)) {
        return DI8::keyNames[bind];
    }
    if (CrimsonInput::IsMouseBind(bind)) {
        return s_mouseButtonNames[bind - CrimsonInput::MOUSE_BIND];
    }
    return "???";
}

// Names of the other actions already on this bind, comma separated. Used for the warning only, a
// shared bind is still allowed. Menu binds only warn against other menu binds, the gameplay groups
// (keys, direct weapon, style) warn among themselves and ignore the menu ones, Left Click being
// Confirm and Melee is intended.
static bool FindBindUsers(const CrimsonInput::InputProfile& profile, uint32 bind, int group, int index, char* out, size_t size) {
    if (bind == 0 || !out || size == 0) {
        return false;
    }
    out[0] = '\0';
    bool any = false;

    auto appendName = [&](const char* name) {
        size_t used = strlen(out);
        if (used + 1 >= size) {
            return;
        }
        if (any) {
            strncat(out, ", ", size - used - 1);
            used = strlen(out);
            if (used + 1 >= size) {
                return;
            }
        }
        strncat(out, name, size - used - 1);
        any = true;
    };

    struct Group {
        int id;
        const CrimsonInput::BindPair* binds;
        int count;
    };
    const Group groups[] = {
        {BIND_GROUP_KEYS, profile.binds, NUM_KEYBINDS},
        {BIND_GROUP_DIRECT_WEAPON, profile.directWeaponBinds, NUM_DIRECT_WEAPON_BINDS},
        {BIND_GROUP_MENU, profile.menuBinds, NUM_MENU_BINDS},
        {BIND_GROUP_STYLE, profile.styleBinds, NUM_STYLE_BINDS},
        {BIND_GROUP_DOPPEL_SWITCH, &profile.doppelSwitchBind, 1},
    };

    const bool menuGroup = (group == BIND_GROUP_MENU);
    for (const auto& entry : groups) {
        if (menuGroup != (entry.id == BIND_GROUP_MENU)) {
            continue;
        }
        for (int i = 0; i < entry.count; i++) {
            if (entry.id == group && i == index) {
                continue;
            }
            if (entry.binds[i].slotA == bind || entry.binds[i].slotB == bind) {
                appendName(BindActionName(entry.id, i));
            }
        }
    }

    return any;
}

// Same as FindBindUsers, for the pad's bind list.
static bool FindGamepadBindUsers(const CrimsonInput::BindPair* binds, uint32 bind, int index, char* out, size_t size) {
    if (bind == 0 || !out || size == 0) {
        return false;
    }
    out[0] = '\0';
    bool any = false;

    auto appendName = [&](const char* name) {
        size_t used = strlen(out);
        if (used + 1 >= size) {
            return;
        }
        if (any) {
            strncat(out, ", ", size - used - 1);
            used = strlen(out);
            if (used + 1 >= size) {
                return;
            }
        }
        strncat(out, name, size - used - 1);
        any = true;
    };

    for (int j = 0; j < NUM_GAMEPADBINDS; j++) {
        if (j == index) {
            continue;
        }
        if (binds[j].slotA == bind || binds[j].slotB == bind) {
            appendName(s_gamepadActionNames[j]);
        }
    }

    return any;
}

// One capture for both slots, keys and mouse buttons alike.
struct BindCaptureState {
    bool   open           = false;
    int    index          = -1;
    int    slot           = 0;
    int    group          = BIND_GROUP_KEYS;
    uint32 preview        = 0;
    bool   armed          = false;
    bool   buttonWasDown[5] = {};
    int    wheelRemainder = 0;
    bool   executes[256]  = {};
    char   warning[160]   = {};
    int    characterSlot  = 0;
    int    profileIndex   = 0;
};

static BindCaptureState s_bindCapture;
bool g_showKeyboardConfig = false;

static uint32& BindSlot(CrimsonInput::BindPair& bind, int slot) {
    return (slot == 0) ? bind.slotA : bind.slotB;
}

// Writes a bind into the capture's slot and closes the popup.
static bool CommitBindCapture(uint32 value) {
    auto* profile = FindProfile(activeCrimsonInput, s_bindCapture.characterSlot, s_bindCapture.profileIndex);
    if (!profile || !FindProfile(queuedCrimsonInput, s_bindCapture.characterSlot, s_bindCapture.profileIndex)) {
        s_bindCapture.open = false;
        s_bindCapture.index = -1;
        return false;
    }

    const int slot = s_bindCapture.slot;
    CrimsonInput::InputProfile edited = *profile;
    CrimsonInput::BindPair& bind = BindAt(edited, s_bindCapture.group, s_bindCapture.index);

    BindSlot(bind, slot) = value;

    // The same action can't hold the same bind twice.
    if (BindSlot(bind, 1 - slot) == value) {
        BindSlot(bind, 1 - slot) = 0;
    }

    CommitInputProfile(s_bindCapture.characterSlot, s_bindCapture.profileIndex, edited);

    s_bindCapture.open = false;
    s_bindCapture.index = -1;
    s_bindCapture.group = BIND_GROUP_KEYS;
    s_bindCapture.warning[0] = '\0';
    return true;
}

// Copies the selected controller profile, writes one bind and commits it back.
static void CommitControllerBind(int player, int character, int action, int slot, uint32 value) {
    const uint32 profileIndex = activeCrimsonInput.ControllerProfileIndex(player, character);
    if (profileIndex >= activeCrimsonInput.controllerProfiles.size()) return;
    auto profile = activeCrimsonInput.controllerProfiles[profileIndex];
    BindSlot(profile.binds[action], slot) = value;
    CommitControllerProfile(player, character, profileIndex, profile);
}

struct GPCaptureState {
    bool   open          = false;
    int    playerIndex   = -1;
    int    actionIndex   = -1;
    int    slotIndex     = 0;     // 0 = A (primary), 1 = B (secondary)
    int    characterSlot = 0;     // panel character when the capture started
    uint32_t previewButton = 0;
    bool   waitingForRelease = false; // skip the button that opened the popup
    std::chrono::steady_clock::time_point bHoldStart;
    bool   bHoldTracking = false;       // B-track is being held; updated every frame
};

static GPCaptureState s_gpCapture;

void CloseButtonConfigWindow() {
	if (IsControlUIOpen()) {
		CUIDControl_Close();
	}
	g_showControllerRemap = false;
	g_showKeyboardConfig  = false;
}

bool IsBindCaptureOpen() {
	return s_bindCapture.open || s_gpCapture.open;
}

static int s_imguiBackTarget = IMGUI_BACK::NONE;
static bool s_imguiBackPressed = false;

// A fresh press on either slot this frame.
static bool IsBindPressed(const CrimsonInput::BindPair& bind) {
	auto& io = ImGui::GetIO();
	for (int slot = 0; slot < 2; slot++) {
		const uint32 value = (slot == 0) ? bind.slotA : bind.slotB;
		if (CrimsonInput::IsKeyBind(value)) {
			const int key = static_cast<int>(value);
			if (io.KeysDown[key] && io.KeysDownDuration[key] == 0.0f) {
				return true;
			}
		} else if (CrimsonInput::IsMouseBind(value)) {
			const int button = static_cast<int>(value - CrimsonInput::MOUSE_BIND);
			if (button < 5 && io.MouseClicked[button]) {
				return true;
			}
		}
	}
	return false;
}

static bool IsMenuBackPressed() {
	return IsBindPressed(GetRuntimeProfile(activeCrimsonInput).menuBinds[CrimsonInput::MENU_BIND_BACK]);
}

// B / STYLE, dmc3.exe+5611CC
static constexpr int KEYBIND_STYLE = 11;

void UpdateImGuiBack() {
	auto& io = ImGui::GetIO();
	s_imguiBackTarget = IMGUI_BACK::NONE;
	s_imguiBackPressed = false;

	// Typing, an active item or a popup owns the keyboard and mouse.
	if (IsBindCaptureOpen() || io.WantTextInput || ImGui::IsAnyItemActive()
		|| ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel)) {
		return;
	}

	if (IsControlUIOpen() || g_showControllerRemap || g_showKeyboardConfig) {
		s_imguiBackTarget = IMGUI_BACK::BUTTON_CONFIG;
	} else if (g_showShop) {
		s_imguiBackTarget = IMGUI_BACK::SHOP;
	} else if (g_showMain) {
		s_imguiBackTarget = IMGUI_BACK::MAIN;
	}

	if (s_imguiBackTarget != IMGUI_BACK::NONE) {
		// Cancel clears the nav highlight on the first press, then closes, same as the shop used to.
		const bool padBack = io.NavInputs[ImGuiNavInput_Cancel] > 0.0f
			&& io.NavInputsDownDuration[ImGuiNavInput_Cancel] == 0.0f && !io.NavVisible;
		// The shop also takes the game's B / Style keys, same as the game's own menus.
		s_imguiBackPressed = IsMenuBackPressed() || padBack
			|| (s_imguiBackTarget == IMGUI_BACK::SHOP && IsBindPressed(GetRuntimeProfile(activeCrimsonInput).binds[KEYBIND_STYLE]));
	}
}

bool ImGuiBackFor(int target) {
	return s_imguiBackTarget == target && s_imguiBackPressed;
}

// Column header, ImGui::Separator spans the current table cell so every player's panel gets its divider.
static void PlayerPanelTitle(const char* title) {
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[UI::g_UIContext.DefaultFontSize * 1.1f]);
	ImGui::Text(title);
	ImGui::PopFont();
	ImGui::Separator();
	ImGui::Text("");
}

// Dante/Vergil selector, shared by the controller panels and the Mouse & Keyboard tab.
// Returns true when the view switched character.
static bool CharacterSelector(int& characterSlot, const ImVec4& activeColor) {
	const int previous = characterSlot;
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[UI::g_UIContext.DefaultFontSize * 1.1f]);
	ImGui::PushStyleColor(ImGuiCol_Button, characterSlot == 0 ? activeColor : ImGui::GetStyle().Colors[ImGuiCol_Button]);
	if (ImGui::Button("DANTE")) { characterSlot = 0; }
	ImGui::PopStyleColor();
	ImGui::SameLine();
	ImGui::PushStyleColor(ImGuiCol_Button, characterSlot == 1 ? activeColor : ImGui::GetStyle().Colors[ImGuiCol_Button]);
	if (ImGui::Button("VERGIL")) { characterSlot = 1; }
	ImGui::PopStyleColor();
	ImGui::PopFont();
	return characterSlot != previous;
}

void ShowButtonConfigWindow() {
	static bool s_wasOpen = false;
	// Which character's profiles the Mouse & Keyboard tab is editing, 0 = Dante, 1 = Vergil.
	static int s_mkCharacterSlot = 0;
	static char s_newProfileName[64] = {};
	static char s_profileError[128] = {};
	static char s_gpNewProfileName[PLAYER_COUNT][64] = {};
	static char s_gpProfileError[PLAYER_COUNT][128] = {};
	// Which character each player's controller panel is editing, 0 = Dante, 1 = Vergil.
	static int s_gpCharacterSlots[PLAYER_COUNT] = {};

	const bool gameOpen = IsControlUIOpen();
	// CUIDControl_Update keeps +0x2E40 set during the exit fade, CUIDControlHost_Update_sub_1401C85A0 clears it or destroys the object once the fade is done
	const bool gameVisible = g_control_ui && g_control_ui->visible == 1;
	const bool standalone = g_showControllerRemap || g_showKeyboardConfig;
	bool isOpen = gameOpen || standalone;

	if (isOpen != s_wasOpen) {
		s_wasOpen = isOpen;
		ToggleCursor();
		s_mkCharacterSlot = GetRuntimeCharacterSlot();
		s_gpCharacterSlots[0] = GetRuntimeCharacterSlot();
		for (int i = 1; i < PLAYER_COUNT; ++i) {
			s_gpCharacterSlots[i] = (GetCharacterBindSlotFromPlayerIndex(static_cast<uint8>(i)) == 1) ? 1 : 0;
		}
		s_gpCapture.open = false;
		s_gpCapture.actionIndex = -1;
		s_gpCapture.playerIndex = -1;
		if (!isOpen && gameVisible) {
			s_bindCapture.open = false;
			s_bindCapture.index = -1;
			s_bindCapture.group = BIND_GROUP_KEYS;
			s_bindCapture.warning[0] = '\0';
		}
		s_profileError[0] = '\0';
		for (int i = 0; i < PLAYER_COUNT; ++i) {
			s_gpProfileError[i][0] = '\0';
		}
	}

	if (!gameVisible && !standalone) {
		return;
	}

	const bool interactive = gameVisible ? gameOpen : standalone;

	// Poll gamepad capture state while window is open
	if (interactive) {
		UpdateGamepadConfigCapture();
	}

	// If opened specifically via g_showKeyboardConfig, start on the mouse & keyboard tab.
	static int s_tab = 0; // 0 = Controller, 1 = Mouse & Keyboard
	if (g_showKeyboardConfig && !g_showControllerRemap && !IsControlUIOpen()) {
		s_tab = 1;
	}

	const auto nplayers = queuedConfig.Actor.playerCount;
	bool shouldClose = false;

	static std::array<int, PLAYER_COUNT> s_comboSelection = {};

	static const char* s_weaponWheelStickNames[2] = { "Right Stick", "Left Stick" };
	static constexpr uint8 s_weaponWheelStickMap[2] = { RIGHT_STICK, LEFT_STICK };

	static const char* s_cameraOrbitModeNames[] = { "Locked Off", "Full Orbit", "Off (Vanilla)" };
	static const char* s_styleSwitchModeNames[] = { "Double Tap", "Cycling" };

	const float scaleY      = CrimsonGUI::scaleFactorY;
	const float scaleF      = (CrimsonGUI::scaleFactorX + CrimsonGUI::scaleFactorY) * 0.5f;
	float width             = g_uiSize.x / 1.40f;
	float height            = g_uiSize.y / 1.10f;

	const float fadeAlpha = gameVisible ? 1.0f - GetScreenFadeBlackness() : 1.0f;
	if (fadeAlpha <= 0.0f) {
		return;
	}
	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * fadeAlpha);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,  ImVec2(20.0f * scaleF, 20.0f * scaleF));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 20.0f * scaleF);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(0, 0));
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.1f, 0.1f, 0.1f, 1.0f));

	ImGui::SetNextWindowSize(ImVec2(width, height));
	ImGui::SetNextWindowPos(ImVec2(g_uiSize.x * 0.5f, g_uiSize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));

	ImGui::Begin("Button Configuration", &shouldClose,
		ImGuiWindowFlags_NoTitleBar | (interactive ? 0 : ImGuiWindowFlags_NoInputs)); {
		ImGui::SetWindowFontScale(scaleY);

		// Background faded text (like the "Divinity Statue" text in the shop)
		{
			const char* fadedText = "Button Configuration";
			ImFont* fadedFont = UI::g_ImGuiFont_Benguiat256;
			float fadedFontSize = CrimsonGUI::scaledFontSize * 4.8f;
			ImVec2 fadedTextSize = ImGui::CalcTextSize(fadedText, nullptr, false, fadedFontSize);
			ImVec2 winPos = ImGui::GetWindowPos();
			ImVec2 winSize = ImGui::GetWindowSize();
			float rightMargin = 780.0f * scaleY;
			float x = winPos.x + winSize.x - fadedTextSize.x - rightMargin;
			float y = winPos.y + 15.0f * scaleY;
			ImGui::GetWindowDrawList()->AddText(
				fadedFont, fadedFontSize,
				ImVec2(x, y),
				ImGui::GetColorU32(UI::SwapColorEndianness(0xFFFFFF10)),
				fadedText
			);
		}

		const bool closeClicked = GUI_CloseX();
		if (interactive && (closeClicked || ImGuiBackFor(IMGUI_BACK::BUTTON_CONFIG))) {
			if (IsControlUIOpen()) {
				CUIDControl_Close();
			}
			g_showControllerRemap = false;
			g_showKeyboardConfig  = false;
		}

		ImGui::Text("");

		// Tab buttons
		const auto defaultFontSize  = UI::g_UIContext.DefaultFontSize;
		const ImVec4 tabActiveColor = ImVec4(0.79f, 0.06f, 0.21f, 1.0f);
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[defaultFontSize * 1.1f]);
		ImGui::PushStyleColor(ImGuiCol_Button, s_tab == 0 ? tabActiveColor : ImGui::GetStyle().Colors[ImGuiCol_Button]);
		if (ImGui::Button("CONTROLLERS")) { s_tab = 0; }
		ImGui::PopStyleColor();
		ImGui::SameLine();
		ImGui::PushStyleColor(ImGuiCol_Button, s_tab == 1 ? tabActiveColor : ImGui::GetStyle().Colors[ImGuiCol_Button]);
		if (ImGui::Button("MOUSE & KEYBOARD")) { s_tab = 1; }
		ImGui::PopStyleColor();
		ImGui::PopFont();

		ImGui::Separator();
		ImGui::Text("");

		if (s_tab == 0) {
			// ======================== CONTROLLER TAB ========================
			char buffer[64] = {};
			const float gpRowLabelX = 170.0f * scaleY;
			const float gpSlotButtonW = 172.5f * scaleY;
			const float gpClearButtonW = 22.0f * scaleY;

			ImGui::BeginChild("##gp_scroll", ImVec2(0, 0), false, interactive ? 0 : ImGuiWindowFlags_NoInputs); {

		ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(20.0f * scaleF, 20.0f * scaleF));
			if (ImGui::BeginTable("##players", 2, ImGuiTableFlags_BordersInnerV)) {

			for (int i = 0; i < nplayers && i < PLAYER_COUNT; i++) {
				ImGui::TableNextColumn();
				ImGui::PushID(i);
				ImGui::Separator();
				{
					const float iconSize = 24.0f * scaleY;
					const ImVec2 iconMin = ImGui::GetCursorScreenPos();
					ImGui::Dummy(ImVec2(iconSize, iconSize));
					CrimsonMultiplayerBars::DrawPlayerIcon(ImGui::GetWindowDrawList(),
						ImVec2(iconMin.x + iconSize * 0.5f, iconMin.y + iconSize * 0.5f), iconSize, i, 1.0f);
				}
				ImGui::SameLine();
				ImGui::TextDisabled("[%s]", GetXInputControllerName((DWORD)activeCrimsonInput.xinputSlots[i]));

				// XInput/SDL slot selector (cached)
				{
					static char s_slotLabels[4 + 8][64];
					static const char* s_slotPtrs[4 + 8];
					static int s_slotCount = 0;
					static size_t s_cachedSdlExtrasSize = (size_t)-1;

					if (s_cachedSdlExtrasSize != CrimsonSDL::sdlGamepadsExtra.size()) {
						s_cachedSdlExtrasSize = CrimsonSDL::sdlGamepadsExtra.size();
						s_slotCount = 0;
						for (int s = 0; s < 4; s++) {
							snprintf(s_slotLabels[s_slotCount], sizeof(s_slotLabels[s_slotCount]),
								"XInput %d  [%s]", s, GetXInputControllerName((DWORD)s));
							s_slotPtrs[s_slotCount] = s_slotLabels[s_slotCount];
							s_slotCount++;
						}
						for (size_t s = 0; s < CrimsonSDL::sdlGamepadsExtra.size() && s_slotCount < 12; s++) {
							const char* name = "Unknown";
							if (CrimsonSDL::sdlGamepadsExtra[s] != NULL) {
								name = CrimsonSDL::GetControllerNameForXInputSlot((int)(s + 4));
								if (!name || !name[0]) name = "SDL Controller";
							}
							snprintf(s_slotLabels[s_slotCount], sizeof(s_slotLabels[s_slotCount]),
								"SDL %zu  [%s]", s, name);
							s_slotPtrs[s_slotCount] = s_slotLabels[s_slotCount];
							s_slotCount++;
						}
					}

					int slotCount = s_slotCount;
					uint8 cfgSlot = activeCrimsonInput.xinputSlots[i];
					int currentSlot = (cfgSlot >= 4) ? (int)(cfgSlot - 4 + 4) : (int)cfgSlot;
					sprintf(buffer, "##ctrl%d", i);
					if (ImGui::Combo(buffer, &currentSlot, s_slotPtrs, slotCount)) {
						if (currentSlot < 4) {
							activeCrimsonInput.xinputSlots[i] = (uint8)currentSlot;
							queuedCrimsonInput.xinputSlots[i] = (uint8)currentSlot;
						} else {
							uint8 sentinel = (uint8)(4 + (currentSlot - 4));
							activeCrimsonInput.xinputSlots[i] = sentinel;
							queuedCrimsonInput.xinputSlots[i] = sentinel;
						}
						GUI::save = true;
					}
					ImGui::SameLine();
					sprintf(buffer, "<##prev%d", i);
					if (ImGui::Button(buffer)) {
						currentSlot = (currentSlot == 0) ? (slotCount - 1) : (currentSlot - 1);
						s_comboSelection[i] = currentSlot;
						if (currentSlot < 4) {
							activeCrimsonInput.xinputSlots[i] = (uint8)currentSlot;
							queuedCrimsonInput.xinputSlots[i] = (uint8)currentSlot;
						} else {
							uint8 sentinel = (uint8)(4 + (currentSlot - 4));
							activeCrimsonInput.xinputSlots[i] = sentinel;
							queuedCrimsonInput.xinputSlots[i] = sentinel;
						}
						GUI::save = true;
					}
					ImGui::SameLine();
					sprintf(buffer, ">##next%d", i);
					if (ImGui::Button(buffer)) {
						currentSlot = (currentSlot + 1) % slotCount;
						s_comboSelection[i] = currentSlot;
						if (currentSlot < 4) {
							activeCrimsonInput.xinputSlots[i] = (uint8)currentSlot;
							queuedCrimsonInput.xinputSlots[i] = (uint8)currentSlot;
						} else {
							uint8 sentinel = (uint8)(4 + (currentSlot - 4));
							activeCrimsonInput.xinputSlots[i] = sentinel;
							queuedCrimsonInput.xinputSlots[i] = sentinel;
						}
						GUI::save = true;
					}
				}

				GUI_Color2("Player Color", activeCrimsonConfig.PlayerProperties.playerColor[i],
					queuedCrimsonConfig.PlayerProperties.playerColor[i]);
				ImGui::SameLine();
				if (GUI_Button("D")) {
					CopyMemory(&activeCrimsonConfig.PlayerProperties.playerColor[i],
						&defaultCrimsonConfig.PlayerProperties.playerColor[i],
						sizeof(activeCrimsonConfig.PlayerProperties.playerColor[i]));
					CopyMemory(&queuedCrimsonConfig.PlayerProperties.playerColor[i],
						&defaultCrimsonConfig.PlayerProperties.playerColor[i],
						sizeof(queuedCrimsonConfig.PlayerProperties.playerColor[i]));
					GUI::save = true;
				}

				GUI_Checkbox2("Use Character Color for Lock-On (Multiplayer)",
					activeCrimsonConfig.CrimsonHudAddons.lockOnMultiplayerCharacterColor[i],
					queuedCrimsonConfig.CrimsonHudAddons.lockOnMultiplayerCharacterColor[i]);
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("Checked: Lock-On reticle uses this player's character color.\n"
						"Unchecked: Lock-On reticle uses this player's Player Color.");
				}

				if (i == 0) {
					GUI_Checkbox2("Use Character Color for Lock-On (Single Player)",
						activeCrimsonConfig.CrimsonHudAddons.lockOnColorsCharacter,
						queuedCrimsonConfig.CrimsonHudAddons.lockOnColorsCharacter);
					if (ImGui::IsItemHovered()) {
						ImGui::SetTooltip("Checked: Lock-On reticle uses the character's color.\n"
							"Unchecked: Lock-On reticle uses the Player Color.");
					}
				}

				// Each player picks the character whose profile this panel edits.
				if (CharacterSelector(s_gpCharacterSlots[i], tabActiveColor) && s_gpCapture.playerIndex == i) {
					s_gpCapture.open = false;
				}

				// Dante/Vergil share one profile library, each player picks their own per character.
				{
					auto& activeProfiles = activeCrimsonInput.controllerProfiles;
					auto& queuedProfiles = queuedCrimsonInput.controllerProfiles;
					auto& activeSelected = activeCrimsonInput.ControllerProfileIndex(i, s_gpCharacterSlots[i]);
					auto& queuedSelected = queuedCrimsonInput.ControllerProfileIndex(i, s_gpCharacterSlots[i]);
					if (activeSelected >= activeProfiles.size()) activeSelected = 0;
					if (queuedSelected >= queuedProfiles.size()) queuedSelected = 0;

					std::vector<std::string> profileNames;
					profileNames.reserve(activeProfiles.size());
					for (const auto& profile : activeProfiles) {
						profileNames.push_back(profile.name);
					}

					ImGui::Text("Profile");
					ImGui::SameLine(gpRowLabelX);
					ImGui::PushItemWidth(240.0f * scaleY);
					int selectedProfile = static_cast<int>(activeSelected);
					if (UI::ComboVectorString("##gp_profile", profileNames, selectedProfile)) {
						activeSelected = static_cast<uint32>(selectedProfile);
						queuedSelected = static_cast<uint32>(selectedProfile);
						s_gpCapture.open = false;
						activeCrimsonInput.ApplyControllerProfiles();
						queuedCrimsonInput.ApplyControllerProfiles();
						GUI::save = true;
					}
					ImGui::PopItemWidth();
					ImGui::SameLine();
					ImGui::PushItemFlag(ImGuiItemFlags_Disabled, activeSelected == 0);
					if (GUI_Button("Delete Profile")) {
						const auto index = activeSelected;
						if (index > 0 && index < activeProfiles.size() && index < queuedProfiles.size()) {
							activeProfiles.erase(activeProfiles.begin() + index);
							queuedProfiles.erase(queuedProfiles.begin() + index);
							for (int player = 0; player < PLAYER_COUNT; ++player) {
								for (int character = 0; character < 2; ++character) {
									auto adjust = [index](uint32& selected) {
										if (selected == index) selected = 0;
										else if (selected > index) --selected;
									};
									adjust(activeCrimsonInput.ControllerProfileIndex(player, character));
									adjust(queuedCrimsonInput.ControllerProfileIndex(player, character));
								}
							}
							s_gpCapture.open = false;
							activeCrimsonInput.ApplyControllerProfiles();
							queuedCrimsonInput.ApplyControllerProfiles();
							GUI::save = true;
						}
					}
					ImGui::PopItemFlag();

					ImGui::Text("Profile Name");
					ImGui::SameLine(gpRowLabelX);
					ImGui::PushItemWidth(240.0f * scaleY);
					ImGui::InputText("##gp_new_profile", s_gpNewProfileName[i], (int)sizeof(s_gpNewProfileName[i]));
					ImGui::PopItemWidth();
					ImGui::SameLine();
					if (GUI_Button("Add Profile")) {
						const std::string name = s_gpNewProfileName[i];
						bool valid = !name.empty();
						for (const auto& profile : activeProfiles) {
							if (profile.name == name) {
								valid = false;
								break;
							}
						}
						if (!valid) {
							snprintf(s_gpProfileError[i], sizeof(s_gpProfileError[i]), "%s",
								name.empty() ? "Enter a profile name" : "That profile name is already in use");
						} else {
							CrimsonInput::ControllerProfile copy = activeProfiles[activeSelected];
							copy.name = name;
							activeProfiles.push_back(copy);
							queuedProfiles.push_back(copy);
							activeSelected = static_cast<uint32>(activeProfiles.size() - 1);
							queuedSelected = activeSelected;
							s_gpCapture.open = false;
							s_gpNewProfileName[i][0] = '\0';
							s_gpProfileError[i][0] = '\0';
							activeCrimsonInput.ApplyControllerProfiles();
							queuedCrimsonInput.ApplyControllerProfiles();
							GUI::save = true;
						}
					}
					ImGui::SameLine();
					ImGui::PushItemFlag(ImGuiItemFlags_Disabled, activeSelected == 0);
					if (GUI_Button("Rename")) {
						const std::string name = s_gpNewProfileName[i];
						bool valid = !name.empty();
						for (size_t index = 0; index < activeProfiles.size(); ++index) {
							if (index != activeSelected && activeProfiles[index].name == name) {
								valid = false;
								break;
							}
						}
						if (!valid) {
							snprintf(s_gpProfileError[i], sizeof(s_gpProfileError[i]), "%s",
								name.empty() ? "Enter a profile name" : "That profile name is already in use");
						} else if (activeSelected < activeProfiles.size() && activeSelected < queuedProfiles.size()) {
							activeProfiles[activeSelected].name = name;
							queuedProfiles[activeSelected].name = name;
							s_gpNewProfileName[i][0] = '\0';
							s_gpProfileError[i][0] = '\0';
							GUI::save = true;
						}
					}
					ImGui::PopItemFlag();
					if (s_gpProfileError[i][0] != '\0') {
						ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", s_gpProfileError[i]);
					}
				}

				CrimsonInput::BindPair* activeButtonConfig  = (*activeConfigInputs[i][s_gpCharacterSlots[i]]);

				for (int j = 0; j < NUM_GAMEPADBINDS; j++) {
					ImGui::PushID(j);

					// Action label
					ImGui::Text("%s", s_gamepadActionNames[j]);
					if (j == 16 && ImGui::IsItemHovered()) {
						ImGui::SetTooltip("Hold the button while pressing CHANGE GUN/CHANGE SWORD to switch Doppelganger's weapons while it's active.\n"
							"Double Tap D-pad Up to switch characters. The Doppel Switch Button can also be set to Switch Characters with a toggle.");
					}
					if (j == 17 && ImGui::IsItemHovered()) {
						ImGui::SetTooltip("Hold this button while switching weapons to reverse direction.");
					}

					// Slot A button
					ImGui::SameLine(gpRowLabelX);
					ImGui::PushID(0); // slot 0
					uint32* slotAPtr = &activeButtonConfig[j].slotA;
					const char* slotAName = GAMEPAD::ButtonName(*slotAPtr);
					char usersA[128] = {};
					const bool sharedA = FindGamepadBindUsers(activeButtonConfig, *slotAPtr, j, usersA, sizeof(usersA));
					if (sharedA) {
						ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
					}
					sprintf(buffer, "%s##A", slotAName);
					if (GUI_Button(buffer, ImVec2(gpSlotButtonW, 0))) {
						if (!s_gpCapture.open) {
							s_gpCapture.open          = true;
							s_gpCapture.playerIndex   = i;
							s_gpCapture.actionIndex   = j;
							s_gpCapture.slotIndex     = 0;
							s_gpCapture.characterSlot = s_gpCharacterSlots[i];
							s_gpCapture.previewButton = *slotAPtr;
							s_gpCapture.waitingForRelease = true;
						}
					}
					if (sharedA) {
						ImGui::PopStyleColor();
						if (ImGui::IsItemHovered()) {
							ImGui::SetTooltip("Also bound to: %s", usersA);
						}
					} else {
						if (j == 16 && ImGui::IsItemHovered()) {
							ImGui::SetTooltip("Hold the button while pressing CHANGE GUN/CHANGE SWORD to switch Doppelganger's weapons while it's active.\n"
								"Double Tap D-pad Up to switch characters. The Doppel Switch Button can also be set to Switch Characters with a toggle.");
						}
						if (j == 17 && ImGui::IsItemHovered()) {
							ImGui::SetTooltip("Hold this button while switching weapons to reverse direction.");
						}
					}
					ImGui::SameLine();
					// Clear slot A
					sprintf(buffer, "X##clrA");
					if (GUI_Button(buffer, ImVec2(gpClearButtonW, 0))) {
						CommitControllerBind(i, s_gpCharacterSlots[i], j, 0, 0);
					}
					ImGui::PopID();

					// Slot B button
					ImGui::SameLine(gpRowLabelX + gpSlotButtonW + gpClearButtonW + 10.0f * scaleF);
					ImGui::PushID(1); // slot 1
					uint32* slotBPtr = &activeButtonConfig[j].slotB;
					const char* slotBName = GAMEPAD::ButtonName(*slotBPtr);
					char usersB[128] = {};
					const bool sharedB = FindGamepadBindUsers(activeButtonConfig, *slotBPtr, j, usersB, sizeof(usersB));
					if (sharedB) {
						ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
					}
					sprintf(buffer, "%s##B", slotBName);
					if (GUI_Button(buffer, ImVec2(gpSlotButtonW, 0))) {
						if (!s_gpCapture.open) {
							s_gpCapture.open          = true;
							s_gpCapture.playerIndex   = i;
							s_gpCapture.actionIndex   = j;
							s_gpCapture.slotIndex     = 1;
							s_gpCapture.characterSlot = s_gpCharacterSlots[i];
							s_gpCapture.previewButton = *slotBPtr;
							s_gpCapture.waitingForRelease = true;
						}
					}
					if (sharedB) {
						ImGui::PopStyleColor();
						if (ImGui::IsItemHovered()) {
							ImGui::SetTooltip("Also bound to: %s", usersB);
						}
					} else {
						if (j == 16 && ImGui::IsItemHovered()) {
							ImGui::SetTooltip("Hold the button while pressing CHANGE GUN/CHANGE SWORD to switch Doppelganger's weapons while it's active.\n"
								"Double Tap D-pad Up to switch characters. The Doppel Switch Button can also be set to Switch Characters with a toggle.");
						}
						if (j == 17 && ImGui::IsItemHovered()) {
							ImGui::SetTooltip("Hold this button while switching weapons to reverse direction.");
						}
					}
					ImGui::SameLine();
					// Clear slot B
					sprintf(buffer, "X##clrB");
					if (GUI_Button(buffer, ImVec2(gpClearButtonW, 0))) {
						CommitControllerBind(i, s_gpCharacterSlots[i], j, 1, 0);
					}
					ImGui::PopID();

					ImGui::PopID();
				}

				ImGui::PushItemWidth(240.0f * scaleY);
				// Doppel Switch character switch toggle
				GUI_Checkbox2("Use Doppel Switch Button for Hotswap Action",
					activeCrimsonInput.switchButtonCharSwitch[i],
					queuedCrimsonInput.switchButtonCharSwitch[i]);

				// Vibration intensity
				GUI_Slider2Float("Vibration Intensity",
					activeCrimsonInput.vibrationIntensity[i],
					queuedCrimsonInput.vibrationIntensity[i],
					0.0f, 100.0f, 1.0f, "%.0f%%");

				ImGui::Text("");
				PlayerPanelTitle("WEAPON WHEEL CONTROL");

				if (GUI_Checkbox2("Analog Weapon Switching",
					activeCrimsonInput.weaponWheelAnalogSwitching[i],
					queuedCrimsonInput.weaponWheelAnalogSwitching[i])) {
					activeCrimsonInput.weaponWheelDisableCameraRotation[i] = queuedCrimsonInput.weaponWheelAnalogSwitching[i];
					queuedCrimsonInput.weaponWheelDisableCameraRotation[i] = queuedCrimsonInput.weaponWheelAnalogSwitching[i];
				}

				GUI_PushDisable(!activeCrimsonInput.weaponWheelAnalogSwitching[i]);
				UI::ComboMapValue2("Weapon Wheel Stick", s_weaponWheelStickNames, s_weaponWheelStickMap,
					activeCrimsonInput.weaponWheelStick[i], queuedCrimsonInput.weaponWheelStick[i]);
				GUI_PopDisable(!activeCrimsonInput.weaponWheelAnalogSwitching[i]);

				const bool wheelCameraLockAllowed = activeCrimsonInput.weaponWheelAnalogSwitching[i] &&
					(activeCrimsonInput.weaponWheelStick[i] == RIGHT_STICK);
				GUI_PushDisable(!wheelCameraLockAllowed);
				GUI_Checkbox2("Disable Camera Control When Wheel Active",
					activeCrimsonInput.weaponWheelDisableCameraRotation[i],
					queuedCrimsonInput.weaponWheelDisableCameraRotation[i]);
				GUI_PopDisable(!wheelCameraLockAllowed);

				ImGui::Text("");
				PlayerPanelTitle("CAMERA CONTROL");

				uint8& cameraSensitivityLevel = (i == 0) ? activeCrimsonConfig.Camera.sensitivityLevel : activeCrimsonInput.cameraSensitivityLevel[i];
				uint8& queuedCameraSensitivityLevel = (i == 0) ? queuedCrimsonConfig.Camera.sensitivityLevel : queuedCrimsonInput.cameraSensitivityLevel[i];
				GUI_Slider2<uint8>("Camera Sensitivity", cameraSensitivityLevel, queuedCameraSensitivityLevel, 0, 10);
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("0 is vanilla, 5 is the default.");
				}

				uint8& cameraOrbitMode = (i == 0) ? activeCrimsonConfig.Camera.orbitMode : activeCrimsonInput.cameraOrbitMode[i];
				uint8& queuedCameraOrbitMode = (i == 0) ? queuedCrimsonConfig.Camera.orbitMode : queuedCrimsonInput.cameraOrbitMode[i];
				UI::Combo2("Orbit Mode", s_cameraOrbitModeNames, cameraOrbitMode, queuedCameraOrbitMode);

				bool& cameraInvertX = (i == 0) ? activeCrimsonConfig.Camera.invertX : activeCrimsonInput.cameraInvertX[i];
				bool& queuedCameraInvertX = (i == 0) ? queuedCrimsonConfig.Camera.invertX : queuedCrimsonInput.cameraInvertX[i];
				if (GUI_Checkbox2("Invert X", cameraInvertX, queuedCameraInvertX) && i == 0) {
					Camera::ToggleInvertX(activeCrimsonConfig.Camera.invertX);
				}

				bool& cameraInvertY = (i == 0) ? activeCrimsonConfig.Camera.invertY : activeCrimsonInput.cameraInvertY[i];
				bool& queuedCameraInvertY = (i == 0) ? queuedCrimsonConfig.Camera.invertY : queuedCrimsonInput.cameraInvertY[i];
				GUI_Checkbox2("Invert Y", cameraInvertY, queuedCameraInvertY);

				bool& cameraAutoCenter = (i == 0) ? activeCrimsonConfig.Camera.autoCenterVertical : activeCrimsonInput.cameraAutoCenterVertical[i];
				bool& queuedCameraAutoCenter = (i == 0) ? queuedCrimsonConfig.Camera.autoCenterVertical : queuedCrimsonInput.cameraAutoCenterVertical[i];
				float& cameraAcceleration = (i == 0) ? activeCrimsonConfig.Camera.acceleration : activeCrimsonInput.cameraAcceleration[i];
				float& queuedCameraAcceleration = (i == 0) ? queuedCrimsonConfig.Camera.acceleration : queuedCrimsonInput.cameraAcceleration[i];
				float& cameraSmoothingMs = (i == 0) ? activeCrimsonConfig.Camera.smoothingMs : activeCrimsonInput.cameraSmoothingMs[i];
				float& queuedCameraSmoothingMs = (i == 0) ? queuedCrimsonConfig.Camera.smoothingMs : queuedCrimsonInput.cameraSmoothingMs[i];
				GUI_PushDisable(cameraOrbitMode != ORBITMODE::FULL_ORBIT);
				GUI_Checkbox2("Auto-Center Vertically", cameraAutoCenter, queuedCameraAutoCenter);
				GUI_Slider2Float("Camera Acceleration", cameraAcceleration, queuedCameraAcceleration,
					CrimsonMouseCamera::MIN_ACCELERATION, CrimsonMouseCamera::MAX_ACCELERATION, 0.05f, "%.2f");
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("Full Orbit only. Response curve, eases the start of a stick push so small movements aim finer, 1 is linear.");
				}
				GUI_Slider2Float("Camera Smoothing (ms)", cameraSmoothingMs, queuedCameraSmoothingMs,
					0.0f, CrimsonMouseCamera::MAX_SMOOTHING_MS, 1.0f, "%.0f ms");
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("Full Orbit only. Eases the stick's turn over time, 0 turns it off.");
				}
				GUI_PopDisable(cameraOrbitMode != ORBITMODE::FULL_ORBIT);

				ImGui::Text("");
				PlayerPanelTitle("STYLE SWITCHING CONTROL");

				{
					uint16 minRebound = 0;
					uint16 maxRebound = 100;
					uint16& queuedRebound = queuedCrimsonInput.styleSwitchRebound[i];
					if (ImGui::SliderScalar("Style Switch Rebound", ImGuiDataType_U16, &queuedRebound, &minRebound, &maxRebound, "%u ms")) {
						activeCrimsonInput.styleSwitchRebound[i] = queuedRebound;
						GUI::save = true;
					}
					if (ImGui::IsItemHovered()) {
						ImGui::SetTooltip("Ignores style switch inputs for this long after one, for D-pads that fire twice. If unsure, leave at 0.");
					}
				}

				UI::Combo2("Quicksilver Switch", s_styleSwitchModeNames,
					activeCrimsonInput.quicksilverSwitchMode[i], queuedCrimsonInput.quicksilverSwitchMode[i]);
				UI::Combo2("Doppelganger Switch", s_styleSwitchModeNames,
					activeCrimsonInput.doppelgangerSwitchMode[i], queuedCrimsonInput.doppelgangerSwitchMode[i]);
				UI::Combo2("Darkslayer Switch", s_styleSwitchModeNames,
					activeCrimsonInput.darkslayerSwitchMode[i], queuedCrimsonInput.darkslayerSwitchMode[i]);

				ImGui::PopItemWidth();
				// Restore Defaults
				if (GUI_Button("Restore Defaults")) {
					// The whole bind set lives in the profile, so the reset edits that profile.
					const uint32 profileIndex = activeCrimsonInput.ControllerProfileIndex(i, s_gpCharacterSlots[i]);
					if (profileIndex > 0 && profileIndex < activeCrimsonInput.controllerProfiles.size()) {
						auto profile = activeCrimsonInput.controllerProfiles[profileIndex];
						const auto defaults = CrimsonInput::MakeDefaultControllerProfile();
						for (int j = 0; j < NUM_GAMEPADBINDS; ++j) profile.binds[j] = defaults.binds[j];
						CommitControllerProfile(i, s_gpCharacterSlots[i], profileIndex, profile);
					}

					activeCrimsonInput.switchButtonCharSwitch[i] = defaultCrimsonInput.switchButtonCharSwitch[i];
					queuedCrimsonInput.switchButtonCharSwitch[i] = defaultCrimsonInput.switchButtonCharSwitch[i];
					activeCrimsonInput.vibrationIntensity[i] = defaultCrimsonInput.vibrationIntensity[i];
					queuedCrimsonInput.vibrationIntensity[i] = defaultCrimsonInput.vibrationIntensity[i];
					activeCrimsonInput.weaponWheelAnalogSwitching[i] = defaultCrimsonInput.weaponWheelAnalogSwitching[i];
					queuedCrimsonInput.weaponWheelAnalogSwitching[i] = defaultCrimsonInput.weaponWheelAnalogSwitching[i];
					activeCrimsonInput.weaponWheelDisableCameraRotation[i] = defaultCrimsonInput.weaponWheelDisableCameraRotation[i];
					queuedCrimsonInput.weaponWheelDisableCameraRotation[i] = defaultCrimsonInput.weaponWheelDisableCameraRotation[i];
					activeCrimsonInput.weaponWheelStick[i] = defaultCrimsonInput.weaponWheelStick[i];
					queuedCrimsonInput.weaponWheelStick[i] = defaultCrimsonInput.weaponWheelStick[i];
					activeCrimsonInput.cameraSensitivityLevel[i] = defaultCrimsonInput.cameraSensitivityLevel[i];
					queuedCrimsonInput.cameraSensitivityLevel[i] = defaultCrimsonInput.cameraSensitivityLevel[i];
					activeCrimsonInput.cameraInvertX[i] = defaultCrimsonInput.cameraInvertX[i];
					queuedCrimsonInput.cameraInvertX[i] = defaultCrimsonInput.cameraInvertX[i];
					activeCrimsonInput.cameraInvertY[i] = defaultCrimsonInput.cameraInvertY[i];
					queuedCrimsonInput.cameraInvertY[i] = defaultCrimsonInput.cameraInvertY[i];
					activeCrimsonInput.cameraOrbitMode[i] = defaultCrimsonInput.cameraOrbitMode[i];
					queuedCrimsonInput.cameraOrbitMode[i] = defaultCrimsonInput.cameraOrbitMode[i];
					activeCrimsonInput.cameraAutoCenterVertical[i] = defaultCrimsonInput.cameraAutoCenterVertical[i];
					queuedCrimsonInput.cameraAutoCenterVertical[i] = defaultCrimsonInput.cameraAutoCenterVertical[i];
					activeCrimsonInput.cameraAcceleration[i] = defaultCrimsonInput.cameraAcceleration[i];
					queuedCrimsonInput.cameraAcceleration[i] = defaultCrimsonInput.cameraAcceleration[i];
					activeCrimsonInput.cameraSmoothingMs[i] = defaultCrimsonInput.cameraSmoothingMs[i];
					queuedCrimsonInput.cameraSmoothingMs[i] = defaultCrimsonInput.cameraSmoothingMs[i];
					activeCrimsonInput.styleSwitchRebound[i] = defaultCrimsonInput.styleSwitchRebound[i];
					queuedCrimsonInput.styleSwitchRebound[i] = defaultCrimsonInput.styleSwitchRebound[i];
					activeCrimsonInput.quicksilverSwitchMode[i] = defaultCrimsonInput.quicksilverSwitchMode[i];
					queuedCrimsonInput.quicksilverSwitchMode[i] = defaultCrimsonInput.quicksilverSwitchMode[i];
					activeCrimsonInput.doppelgangerSwitchMode[i] = defaultCrimsonInput.doppelgangerSwitchMode[i];
					queuedCrimsonInput.doppelgangerSwitchMode[i] = defaultCrimsonInput.doppelgangerSwitchMode[i];
					activeCrimsonInput.darkslayerSwitchMode[i] = defaultCrimsonInput.darkslayerSwitchMode[i];
					queuedCrimsonInput.darkslayerSwitchMode[i] = defaultCrimsonInput.darkslayerSwitchMode[i];
					if (i == 0) {
						activeCrimsonConfig.Camera.sensitivityLevel = defaultCrimsonConfig.Camera.sensitivityLevel;
						queuedCrimsonConfig.Camera.sensitivityLevel = defaultCrimsonConfig.Camera.sensitivityLevel;
						activeCrimsonConfig.Camera.invertX = defaultCrimsonConfig.Camera.invertX;
						queuedCrimsonConfig.Camera.invertX = defaultCrimsonConfig.Camera.invertX;
						activeCrimsonConfig.Camera.invertY = defaultCrimsonConfig.Camera.invertY;
						queuedCrimsonConfig.Camera.invertY = defaultCrimsonConfig.Camera.invertY;
						activeCrimsonConfig.Camera.orbitMode = defaultCrimsonConfig.Camera.orbitMode;
						queuedCrimsonConfig.Camera.orbitMode = defaultCrimsonConfig.Camera.orbitMode;
						activeCrimsonConfig.Camera.autoCenterVertical = defaultCrimsonConfig.Camera.autoCenterVertical;
						queuedCrimsonConfig.Camera.autoCenterVertical = defaultCrimsonConfig.Camera.autoCenterVertical;
						activeCrimsonConfig.Camera.acceleration = defaultCrimsonConfig.Camera.acceleration;
						queuedCrimsonConfig.Camera.acceleration = defaultCrimsonConfig.Camera.acceleration;
						activeCrimsonConfig.Camera.smoothingMs = defaultCrimsonConfig.Camera.smoothingMs;
						queuedCrimsonConfig.Camera.smoothingMs = defaultCrimsonConfig.Camera.smoothingMs;
						Camera::ToggleInvertX(activeCrimsonConfig.Camera.invertX);
					}
					GUI::save = true;
				}
				ImGui::PopID();
			}

			ImGui::EndTable();
			ImGui::PopStyleVar();
			}
			}
			ImGui::EndChild();

		} else {
			// ======================== MOUSE & KEYBOARD TAB ========================
			// Character tabs pick which selection this window edits.
			CharacterSelector(s_mkCharacterSlot, tabActiveColor);

			ImGui::TextWrapped("Keyboard and mouse profiles do not change controller profiles and can be used together in 1P.");

			ImGui::Separator();

			auto& activeProfiles = activeCrimsonInput.inputProfiles;
			auto& queuedProfiles = queuedCrimsonInput.inputProfiles;
			SelectedProfileFor(activeCrimsonInput, s_mkCharacterSlot);
			SelectedProfileFor(queuedCrimsonInput, s_mkCharacterSlot);
			auto& activeSelected = SelectedProfileIndex(activeCrimsonInput, s_mkCharacterSlot);
			auto& queuedSelected = SelectedProfileIndex(queuedCrimsonInput, s_mkCharacterSlot);

			std::vector<std::string> profileNames;
			profileNames.reserve(activeProfiles.size());
			for (const auto& profile : activeProfiles) {
				profileNames.push_back(profile.name);
			}
			ImGui::Text("Profile");
			ImGui::SameLine(170.0f * scaleY);
			ImGui::PushItemWidth(240.0f * scaleY);
			int selectedProfile = activeSelected;
			if (UI::ComboVectorString("##mk_profile", profileNames, selectedProfile)) {
				activeSelected = static_cast<uint32>(selectedProfile);
				queuedSelected = static_cast<uint32>(selectedProfile);
				s_bindCapture.open = false;
				ApplySelectedKeyboardProfile();
				GUI::save = true;
			}
			ImGui::PopItemWidth();
			ImGui::SameLine();
			ImGui::PushItemFlag(ImGuiItemFlags_Disabled, activeSelected == 0);
			if (GUI_Button("Delete Profile")) {
				const auto index = activeSelected;
				if (index > 0 && index < activeProfiles.size() && index < queuedProfiles.size()) {
					activeProfiles.erase(activeProfiles.begin() + index);
					queuedProfiles.erase(queuedProfiles.begin() + index);
					for (int character = 0; character < 2; ++character) {
						auto adjust = [index](uint32& selected) {
							if (selected == index) selected = 0;
							else if (selected > index) --selected;
						};
						adjust(SelectedProfileIndex(activeCrimsonInput, character));
						adjust(SelectedProfileIndex(queuedCrimsonInput, character));
					}
					s_bindCapture.open = false;
					ApplySelectedKeyboardProfile();
					GUI::save = true;
				}
			}
			ImGui::PopItemFlag();

			ImGui::Text("Profile Name");
			ImGui::SameLine(170.0f * scaleY);
			ImGui::PushItemWidth(240.0f * scaleY);
			ImGui::InputText("##mk_new_profile", s_newProfileName, (int)sizeof(s_newProfileName));
			ImGui::PopItemWidth();
			ImGui::SameLine();
			if (GUI_Button("Add Profile")) {
				const std::string name = s_newProfileName;
				bool valid = !name.empty();
				for (const auto& profile : activeProfiles) {
					if (profile.name == name) {
						valid = false;
						break;
					}
				}
				if (!valid) {
					snprintf(s_profileError, sizeof(s_profileError), "%s",
						name.empty() ? "Enter a profile name" : "That profile name is already in use");
				} else {
					CrimsonInput::InputProfile copy = activeProfiles[activeSelected];
					copy.name = name;
					activeProfiles.push_back(copy);
					queuedProfiles.push_back(copy);
					activeSelected = static_cast<uint32>(activeProfiles.size() - 1);
					queuedSelected = activeSelected;
					s_bindCapture.open = false;
					s_newProfileName[0] = '\0';
					s_profileError[0] = '\0';
					ApplySelectedKeyboardProfile();
					GUI::save = true;
				}
			}
			ImGui::SameLine();
			ImGui::PushItemFlag(ImGuiItemFlags_Disabled, activeSelected == 0);
			if (GUI_Button("Rename")) {
				const std::string name = s_newProfileName;
				bool valid = !name.empty();
				for (size_t index = 0; index < activeProfiles.size(); ++index) {
					if (index != activeSelected && activeProfiles[index].name == name) {
						valid = false;
						break;
					}
				}
				if (!valid) {
					snprintf(s_profileError, sizeof(s_profileError), "%s",
						name.empty() ? "Enter a profile name" : "That profile name is already in use");
				} else if (activeSelected < activeProfiles.size() && activeSelected < queuedProfiles.size()) {
					activeProfiles[activeSelected].name = name;
					queuedProfiles[activeSelected].name = name;
					s_newProfileName[0] = '\0';
					s_profileError[0] = '\0';
					GUI::save = true;
				}
			}
			ImGui::PopItemFlag();
			if (s_profileError[0] != '\0') {
				ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", s_profileError);
			}

			const uint32 editIndex = activeSelected;
			CrimsonInput::InputProfile activeEdit = activeProfiles[editIndex];
			CrimsonInput::InputProfile queuedEdit = queuedProfiles[editIndex];
			CrimsonInput::InputProfile* activeProfile = &activeEdit;
			CrimsonInput::InputProfile* queuedProfile = &queuedEdit;
			if (activeProfile && queuedProfile) {
				ImGui::Separator();

				ImGui::Text("");

				// One list for every bind, mouse buttons are just another bind value.
				CrimsonInput::BindPair* activeBinds = activeProfile->binds;
				CrimsonInput::BindPair* queuedBinds = queuedProfile->binds;
				CrimsonInput::BindPair* dwActiveBinds = activeProfile->directWeaponBinds;
				CrimsonInput::BindPair* dwQueuedBinds = queuedProfile->directWeaponBinds;
				CrimsonInput::BindPair* menuActiveBinds = activeProfile->menuBinds;
				CrimsonInput::BindPair* menuQueuedBinds = queuedProfile->menuBinds;
				CrimsonInput::BindPair* styleActiveBinds = activeProfile->styleBinds;
				CrimsonInput::BindPair* styleQueuedBinds = queuedProfile->styleBinds;

				const float bindRowLabelX = 210.0f * scaleY;
				const float bindButtonW = 150.0f * scaleY;
				const float bindClearW = 22.0f * scaleY;
				const float bindClearX = bindRowLabelX + bindButtonW + 6.0f * scaleY;
				const float bind2X = bindClearX + bindClearW + 24.0f * scaleY;
				const float bindClear2X = bind2X + bindButtonW + 6.0f * scaleY;
				// Whatever is left after the header, minus the style and mouse section and the reset row drawn below the list.
				const float resetRowHeight = ImGui::GetFrameHeightWithSpacing() * 2.0f;
				const float styleSectionHeight = ImGui::GetFrameHeightWithSpacing() * 5.0f + ImGui::GetTextLineHeightWithSpacing() * 2.0f;
				float bindListHeight = ImGui::GetContentRegionAvail().y - resetRowHeight - styleSectionHeight;
				if (bindListHeight < 120.0f * scaleY) {
					bindListHeight = 120.0f * scaleY;
				}

				auto drawBind = [&](CrimsonInput::BindPair& activeBind, CrimsonInput::BindPair& queuedBind, int index, int group) {
					for (int slot = 0; slot < 2; slot++) {
						ImGui::PushID(slot);
						const uint32 bind = BindSlot(activeBind, slot);
						char users[128] = {};
						const bool shared = FindBindUsers(*activeProfile, bind, group, index, users, sizeof(users));
						if (shared) {
							ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
						}
						ImGui::SameLine((slot == 0) ? bindRowLabelX : bind2X);
						if (GUI_Button(BindName(bind), ImVec2(bindButtonW, 0))) {
							s_bindCapture.open = true;
							s_bindCapture.index = index;
							s_bindCapture.slot = slot;
							s_bindCapture.group = group;
							s_bindCapture.preview = bind;
							s_bindCapture.armed = false;
							s_bindCapture.wheelRemainder = 0;
							s_bindCapture.warning[0] = '\0';
							s_bindCapture.characterSlot = s_mkCharacterSlot;
							s_bindCapture.profileIndex = editIndex;
							memset(s_bindCapture.buttonWasDown, 0, sizeof(s_bindCapture.buttonWasDown));
							memset(s_bindCapture.executes, 0, sizeof(s_bindCapture.executes));
						}
						if (shared) {
							ImGui::PopStyleColor();
							if (ImGui::IsItemHovered()) {
								ImGui::SetTooltip("Also bound to: %s", users);
							}
						}
						ImGui::SameLine((slot == 0) ? bindClearX : bindClear2X);
						if (GUI_Button("X", ImVec2(bindClearW, 0))) {
							BindSlot(activeBind, slot) = 0;
							BindSlot(queuedBind, slot) = 0;
							// Off needs a bind, so an unbound style can't stay off.
							if (group == BIND_GROUP_STYLE && activeBind.slotA == 0 && activeBind.slotB == 0
								&& MkStyleSwitchMode(activeCrimsonInput, index) == 2) {
								MkStyleSwitchMode(activeCrimsonInput, index) = 0;
								MkStyleSwitchMode(queuedCrimsonInput, index) = 0;
								GUI::save = true;
							}
						}
						ImGui::PopID();
					}
				};

				ImGui::BeginChild("##binds_scroll", ImVec2(0, bindListHeight), false, interactive ? 0 : ImGuiWindowFlags_NoInputs); {
					for (int i = 0; i < NUM_KEYBINDS; i++) {
						ImGui::PushID(i);
						ImGui::Text("%s", s_keybindActionNames[i]);
						drawBind(activeBinds[i], queuedBinds[i], i, BIND_GROUP_KEYS);
						ImGui::PopID();
					}
					ImGui::Text("");
					ImGui::Text("DIRECT WEAPON SELECTION");
					ImGui::Separator();
					for (int i = 0; i < NUM_DIRECT_WEAPON_BINDS; i++) {
						ImGui::PushID(1000 + i);
						ImGui::Text("%s", s_directWeaponActionNames[i]);
						drawBind(dwActiveBinds[i], dwQueuedBinds[i], i, BIND_GROUP_DIRECT_WEAPON);
						ImGui::PopID();
					}
					ImGui::Text("");
					ImGui::Text("MENU / INTERACTION");
					ImGui::Separator();
					for (int i = 0; i < NUM_MENU_BINDS; i++) {
						ImGui::PushID(2000 + i);
						ImGui::Text("%s", s_menuActionNames[i]);
						drawBind(menuActiveBinds[i], menuQueuedBinds[i], i, BIND_GROUP_MENU);
						ImGui::PopID();
					}
					ImGui::Text("");
					ImGui::Text("STYLE BINDS");
					ImGui::Separator();
					for (int i = 0; i < NUM_STYLE_BINDS; i++) {
						ImGui::PushID(3000 + i);
						ImGui::Text("%s", s_styleActionNames[i]);
						drawBind(styleActiveBinds[i], styleQueuedBinds[i], i, BIND_GROUP_STYLE);
						ImGui::PopID();
					}
					ImGui::PushID(3003);
					ImGui::Text("%s", s_doppelSwitchActionName);
					drawBind(activeProfile->doppelSwitchBind, queuedProfile->doppelSwitchBind, 0, BIND_GROUP_DOPPEL_SWITCH);
					ImGui::PopID();
					GUI_Checkbox2("Use Doppel Switch Button for Hotswap Action",
						activeCrimsonInput.switchButtonCharSwitch[0],
						queuedCrimsonInput.switchButtonCharSwitch[0]);
				}
				ImGui::EndChild();

				ImGui::Separator();

				if (ImGui::BeginTable("##mk_bottom", 2, ImGuiTableFlags_SizingStretchSame)) {
					ImGui::TableNextRow();

					ImGui::TableNextColumn();
					PlayerPanelTitle("STYLE SWITCHING CONTROL");

					{
						static const char* s_mkStyleModeNames[] = { "Double Tap", "Cycling", "Off" };
						static const char* s_mkStyleLabels[NUM_STYLE_BINDS] = { "Quicksilver Switch", "Doppelganger Switch", "Darkslayer Switch" };
						ImGui::PushItemWidth(210.0f * scaleY);
						for (int i = 0; i < NUM_STYLE_BINDS; i++) {
							const bool noStyleBind = activeProfile->styleBinds[i].slotA == 0 && activeProfile->styleBinds[i].slotB == 0;
							uint8& mode = MkStyleSwitchMode(activeCrimsonInput, i);
							const int shown = mode < 3 ? mode : 0;
							if (UI::BeginCombo(s_mkStyleLabels[i], s_mkStyleModeNames[shown], ImVec2{ 0.0f, 0.0f }, 0.6f)) {
								for (int entry = 0; entry < 3; entry++) {
									const bool offEntry = (entry == 2);
									// Off is only selectable while the style has a direct bind.
									if (ImGui::Selectable(s_mkStyleModeNames[entry], entry == shown,
										(offEntry && noStyleBind) ? ImGuiSelectableFlags_Disabled : 0)) {
										mode = static_cast<uint8>(entry);
										MkStyleSwitchMode(queuedCrimsonInput, i) = mode;
										GUI::save = true;
									}
									if (offEntry && noStyleBind && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
										ImGui::SetTooltip("Off needs a direct style bind.");
									}
								}
								ImGui::EndCombo();
							}
						}
						ImGui::PopItemWidth();
					}

					ImGui::TableNextColumn();
					PlayerPanelTitle("MOUSE CONTROLS");

					GUI_Checkbox2("Enable Mouse Controls", activeCrimsonInput.mouseSupport, queuedCrimsonInput.mouseSupport);

					GUI_PushDisable(!activeCrimsonInput.mouseSupport);
					GUI_Checkbox2("Invert X##mkMouse", activeCrimsonInput.mouseInvertX, queuedCrimsonInput.mouseInvertX);
					ImGui::SameLine();
					GUI_Checkbox2("Invert Y##mkMouse", activeCrimsonInput.mouseInvertY, queuedCrimsonInput.mouseInvertY);
					ImGui::SameLine();
					GUI_Checkbox2("Auto-Center Vertically##mkMouse", activeCrimsonInput.mouseAutoCenterVertical, queuedCrimsonInput.mouseAutoCenterVertical);
					if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
						ImGui::SetTooltip("Eases the mouse camera's vertical tilt back to the default after a second without input.");
					}

					ImGui::PushItemWidth(150.0f * scaleY);
					GUI_Slider2<uint8>("Sensitivity##mkMouse", activeCrimsonInput.mouseSensitivityLevel, queuedCrimsonInput.mouseSensitivityLevel, 0, 10);
					if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
						ImGui::SetTooltip("Mouse look speed.");
					}
					GUI_Slider2Float("Acceleration##mkMouse", activeCrimsonInput.mouseAcceleration, queuedCrimsonInput.mouseAcceleration,
						CrimsonMouseCamera::MIN_ACCELERATION, CrimsonMouseCamera::MAX_ACCELERATION, 0.05f, "%.2f");
					if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
						ImGui::SetTooltip("Slow mouse movements turn less and fast movements turn more. 1 is linear.");
					}
					GUI_Slider2Float("Smoothing##mkMouse", activeCrimsonInput.mouseSmoothingMs, queuedCrimsonInput.mouseSmoothingMs,
						0.0f, CrimsonMouseCamera::MAX_SMOOTHING_MS, 1.0f, "%.0f ms");
					if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
						ImGui::SetTooltip("Eases the mouse turn over time, 0 turns it off.");
					}
					ImGui::PopItemWidth();
					GUI_PopDisable(!activeCrimsonInput.mouseSupport);

					ImGui::EndTable();
				}

				ImGui::Separator();

				if (GUI_Button("Reset All to Crimson Defaults")) {
					const std::string name = activeProfile->name;
					*activeProfile = CrimsonInput::MakeDefaultProfile();
					*queuedProfile = *activeProfile;
					activeProfile->name = name;
					queuedProfile->name = name;
				}
				ImGui::SameLine();
				if (GUI_Button("Reset All to HDC Launcher Configs")) {
					for (int i = 0; i < NUM_KEYBINDS; i++) {
						activeBinds[i].slotA = g_hdcKeybinds[i];
						queuedBinds[i].slotA = g_hdcKeybinds[i];
						activeBinds[i].slotB = 0;
						queuedBinds[i].slotB = 0;
					}
				}
				CommitInputProfile(s_mkCharacterSlot, editIndex, activeEdit);
			}
		}
	}
	ImGui::End();
	ImGui::PopStyleVar(4);
	ImGui::PopStyleColor();

	// Bind capture popup (shown above the main window when capturing a bind)
	if (interactive && s_bindCapture.open && s_bindCapture.index >= 0) {
		const float popupScale = scaleF;
		float popupWidth  = 500.0f * popupScale;
		float popupHeight = 280.0f * popupScale;

		ImGui::SetNextWindowSize(ImVec2(popupWidth, popupHeight));
		ImGui::SetNextWindowPos(ImVec2((g_uiSize.x - popupWidth) * 0.5f, (g_uiSize.y - popupHeight) * 0.5f));

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,  ImVec2(20.0f * popupScale, 20.0f * popupScale));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 20.0f * popupScale);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(0, 0));
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.1f, 0.1f, 0.1f, 0.92f));

		bool popupOpen = s_bindCapture.open;
		if (ImGui::Begin("BindRebind", &popupOpen, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) {
			ImGui::SetWindowFontScale(popupScale);

			auto bindFontSize = UI::g_UIContext.DefaultFontSize;
			ImGui::PushFont(UI::g_ImGuiFont_RussoOne[bindFontSize * 1.2f]);
			const char* rebindName = BindActionName(s_bindCapture.group, s_bindCapture.index);
			ImGui::Text("Rebinding: %s (Bind %d)", rebindName, s_bindCapture.slot + 1);
			ImGui::SameLine();
			if (GUI_CloseX()) {
				s_bindCapture.open = false;
				s_bindCapture.index = -1;
				s_bindCapture.group = BIND_GROUP_KEYS;
			}
			ImGui::PopFont();

			ImGui::Text("");
			ImGui::Text("");

			ImGui::PushFont(UI::g_ImGuiFont_RussoOne[bindFontSize * 1.3f]);
			CenterText(BindName(s_bindCapture.preview));
			ImGui::PopFont();

			if (s_bindCapture.warning[0] != '\0') {
				ImGui::Text("");
				ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "%s", s_bindCapture.warning);
			}

			ImGui::Text("");
			ImGui::Text("");

			if (!s_bindCapture.armed) {
				CenterText("Release the mouse buttons to start.");
			} else {
				CenterText("Press a key, mouse button or wheel, then ENTER to confirm or ESCAPE to cancel.");
			}

			// ESC can't be captured since it cancels, so the menu binds that want it get a button.
			const bool wantsEsc = s_bindCapture.group == BIND_GROUP_MENU
				&& (s_bindCapture.index == CrimsonInput::MENU_BIND_BACK || s_bindCapture.index == CrimsonInput::MENU_BIND_PAUSE);
			if (wantsEsc) {
				ImGui::Text("");
				if (GUI_Button("Set ESC")) {
					CommitBindCapture(DI8::KEY::ESCAPE);
				}
			}
		}
		ImGui::End();
		ImGui::PopStyleColor();
		ImGui::PopStyleVar(4);

		if (!popupOpen) {
			s_bindCapture.open = false;
			s_bindCapture.index = -1;
			s_bindCapture.group = BIND_GROUP_KEYS;
		}
	}

	// Gamepad capture popup (shown above the main window when capturing a button)
	if (interactive && s_gpCapture.open && s_gpCapture.actionIndex >= 0 && s_gpCapture.playerIndex >= 0) {
		const float popupScale = scaleF;
		float popupWidth  = 420.0f * popupScale;
		float popupHeight = 200.0f * popupScale;

		ImGui::SetNextWindowSize(ImVec2(popupWidth, popupHeight));
		ImGui::SetNextWindowPos(ImVec2((g_uiSize.x - popupWidth) * 0.5f, (g_uiSize.y - popupHeight) * 0.5f));

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,  ImVec2(20.0f * popupScale, 20.0f * popupScale));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 20.0f * popupScale);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(0, 0));
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.1f, 0.1f, 0.1f, 0.92f));

		bool popupOpen = s_gpCapture.open;
		char gpPopupTitle[32];
		snprintf(gpPopupTitle, sizeof(gpPopupTitle), "GPRebind##%d", s_gpCapture.playerIndex);
		if (ImGui::Begin(gpPopupTitle, &popupOpen, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize)) {
			ImGui::SetWindowFontScale(popupScale);

			auto gpFontSize = UI::g_UIContext.DefaultFontSize;
			ImGui::PushFont(UI::g_ImGuiFont_RussoOne[gpFontSize * 1.2f]);
			const char* actionName = (s_gpCapture.actionIndex >= 0 && s_gpCapture.actionIndex < NUM_BINDS_WITHOUT_START)
				? s_gamepadActionNames[s_gpCapture.actionIndex] : "???";
			ImGui::Text("Rebinding: %s (Slot %c) for %dP %s", actionName,
				s_gpCapture.slotIndex == 0 ? 'A' : 'B', s_gpCapture.playerIndex + 1,
				s_gpCapture.characterSlot == 1 ? "VERGIL" : "DANTE");
			ImGui::SameLine();
			if (GUI_CloseX()) {
				s_gpCapture.open = false;
				s_gpCapture.actionIndex = -1;
			}
			ImGui::PopFont();

			ImGui::Text("");
			ImGui::Text("");

			const char* previewName = GAMEPAD::ButtonName(s_gpCapture.previewButton);
			ImGui::PushFont(UI::g_ImGuiFont_RussoOne[gpFontSize * 1.3f]);
			CenterText(previewName);
			ImGui::PopFont();

			ImGui::Text("");
			ImGui::Text("");

			if (s_gpCapture.waitingForRelease) {
				CenterText("Release all buttons, then press any button to capture...");
			} else {
				CenterText("Press any button to capture.  Hold B for 1s to cancel.");
			}
		}
		ImGui::End();
		ImGui::PopStyleColor();
		ImGui::PopStyleVar(4);

		if (!popupOpen) {
			s_gpCapture.open          = false;
			s_gpCapture.actionIndex   = -1;
			s_gpCapture.playerIndex   = -1;
		}
	}

	ImGui::PopStyleVar(1);

	if (shouldClose) {
		if (IsControlUIOpen()) {
			CUIDControl_Close();
		}
		g_showControllerRemap = false;
		g_showKeyboardConfig  = false;
	}
}

void ToggleCursor() {
    if (g_showMain || g_showShop || IsControlUIOpen()) {
        Windows_ToggleCursor(true);
    } else {
        Windows_ToggleCursor(!activeConfig.hideMouseCursor);
    }
}

void UpdateGamepadConfigCapture() {
	if (!s_gpCapture.open || s_gpCapture.actionIndex < 0 || s_gpCapture.playerIndex < 0) {
		return;
	}

	static uint32_t s_prevButtons = 0;
	static uint32_t s_prevTouchpad = 0;

	const int pi = s_gpCapture.playerIndex;
	const int physSlot = (int)activeCrimsonInput.xinputSlots[pi];

	// Poll gamepad state: try SDL first (handles SDL controllers and XInput via SDL),
	// then fall back to raw XInput for pure XInput controllers.
	XINPUT_STATE xiState = {};
	bool xiValid = false;

	// SDL covers both SDL-native controllers and XInput controllers visible via SDL.
	if (physSlot >= 0 && physSlot < 4) {
		if (CrimsonSDL::PopulateXInputStateFromSdlSlot(physSlot, &xiState)) {
			xiValid = true;
		}
	} else if (physSlot >= 4) {
		// Sentinel SDL slot: look up in sdlGamepadsExtra
		size_t extrasIdx = (size_t)(physSlot - 4);
		if (extrasIdx < CrimsonSDL::sdlGamepadsExtra.size()) {
			SDL_Gamepad* pad = CrimsonSDL::sdlGamepadsExtra[extrasIdx];
			if (pad && CrimsonSDL::PopulateXInputStateFromSDL(pad, &xiState)) {
				xiValid = true;
			}
		}
	}
	// Fall back to raw XInput for slots 0-3 not covered by SDL.
	if (!xiValid && physSlot >= 0 && physSlot < 4) {
		if (XI::new_XInputGetState && XI::new_XInputGetState((DWORD)physSlot, &xiState) == ERROR_SUCCESS) {
			xiValid = true;
		}
	}

	// SDL gamepad for touchpad
	SDL_Gamepad* sdlPad = NULL;
	if (physSlot >= 0 && physSlot < 4) {
		sdlPad = CrimsonSDL::GetControllerByPhysicalSlot(physSlot);
	} else if (physSlot >= 4) {
		size_t extrasIdx = (size_t)(physSlot - 4);
		if (extrasIdx < CrimsonSDL::sdlGamepadsExtra.size()) {
			sdlPad = CrimsonSDL::sdlGamepadsExtra[extrasIdx];
		}
	}

	// Convert standard XInput wButtons to the game's internal GAMEPAD format.
	// Triggers are analog (0-255) rather than digital wButtons bits, so fold them
	// into the button mask here 
	static constexpr BYTE kTriggerCaptureThreshold = 30; // XInput default trigger deadzone
	uint32_t curButtons = xiValid ? GAMEPAD::FromXInput(xiState.Gamepad.wButtons) : 0;
	if (xiValid) {
		if (xiState.Gamepad.bLeftTrigger >= kTriggerCaptureThreshold)
			curButtons |= GAMEPAD::LEFT_TRIGGER;
		if (xiState.Gamepad.bRightTrigger >= kTriggerCaptureThreshold)
			curButtons |= GAMEPAD::RIGHT_TRIGGER;
	}
	uint32_t curTouchpad = 0;
	if (sdlPad) {
		curTouchpad = CrimsonSDL::GetTouchpadZone(sdlPad);
	}

	// ── Confirm helper: apply the captured binding and close the popup ──
	auto ApplyBinding = [&](uint32_t capturedButton) {
		CommitControllerBind(s_gpCapture.playerIndex, s_gpCapture.characterSlot,
			s_gpCapture.actionIndex, s_gpCapture.slotIndex, capturedButton);
		s_gpCapture.open = false;
		s_gpCapture.actionIndex = -1;
		s_gpCapture.bHoldTracking = false;
	};

	// ── B-hold cancel tracking ──
	// B is capturable, but uses hold-to-cancel: release before 1s = capture,
	// hold for 1s = cancel.
	bool bDownNow = (curButtons & GAMEPAD::B) != 0;
	bool bWasDown = (s_prevButtons & GAMEPAD::B) != 0;
	if (bDownNow && !bWasDown) {
		// B just pressed — start hold timer
		s_gpCapture.bHoldTracking = true;
		s_gpCapture.bHoldStart    = std::chrono::steady_clock::now();
	} else if (!bDownNow && bWasDown && s_gpCapture.bHoldTracking) {
		// B just released — capture it if still within the tracking window
		s_gpCapture.bHoldTracking = false;
		if (!s_gpCapture.waitingForRelease) {
			auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::steady_clock::now() - s_gpCapture.bHoldStart).count();
			if (elapsed < 1000) {
				ApplyBinding(GAMEPAD::B);
				s_prevButtons  = curButtons;
				s_prevTouchpad = curTouchpad;
				return;
			}
		}
	}

	if (s_gpCapture.bHoldTracking && !s_gpCapture.waitingForRelease) {
		auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now() - s_gpCapture.bHoldStart).count();
		if (elapsed >= 1000) {
			// Cancel: B held for 1 second
			s_gpCapture.open = false;
			s_gpCapture.actionIndex = -1;
			s_gpCapture.bHoldTracking = false;
			s_prevButtons  = curButtons;
			s_prevTouchpad = curTouchpad;
			return;
		}
	}

	// ── Waiting-for-release phase ──
	if (s_gpCapture.waitingForRelease) {
		if (curButtons == 0 && curTouchpad == 0) {
			s_gpCapture.waitingForRelease = false;
			s_prevButtons  = 0;
			s_prevTouchpad = 0;
		} else {
			s_prevButtons  = curButtons;
			s_prevTouchpad = curTouchpad;
		}
		return;
	}

	// Detect touchpad press (rising edge) → capture immediately 
	if (curTouchpad != 0 && s_prevTouchpad == 0) {
		ApplyBinding(curTouchpad);
		s_prevButtons  = curButtons;
		s_prevTouchpad = curTouchpad;
		return;
	}

	// ── Detect XInput button press (rising edges) → capture immediately ──
	// B is handled by the hold-to-cancel tracker above; all other buttons
	// (including START) are captured on the first rising edge.
	uint32_t newButtons = curButtons & ~s_prevButtons;
	uint32_t captureButtons = newButtons & ~(uint32_t)GAMEPAD::B;
	if (captureButtons != 0) {
		ApplyBinding(captureButtons);
	}

	s_prevButtons  = curButtons;
	s_prevTouchpad = curTouchpad;
}

// Remapping Xinput Slots is applied inside this hook at the XInputGetState level, so dmc3_XInputWrapper's
// internal per-player state is populated with the correct physical controller data before
// the game ever reads from it.
static DWORD PollXInputState(DWORD dwUserIndex, XINPUT_STATE* pState, bool legacyMappings) {
	if (!pState) return ERROR_INVALID_PARAMETER;

	const DWORD physSlot = (dwUserIndex < (DWORD)PLAYER_COUNT)
		? (DWORD)activeCrimsonInput.xinputSlots[dwUserIndex]
		: dwUserIndex;

	DWORD result;
	if (CrimsonSDL::PopulateXInputStateFromSdlSlot((int)physSlot, pState)) {
		result = ERROR_SUCCESS;
	} else {
		// With no pad on a slot, the real XInputGetState re-enumerates its device interfaces
		// (a cfgmgr32 DeviceIoControl) on every poll, and the overlay polls us many times per
		// frame. Remember a miss for a moment instead of paying that syscall each time.
		static DWORD s_lastFailTick[PLAYER_COUNT] = {};
		constexpr DWORD kFailRecheckMs = 500;

		const bool recentFail = physSlot < PLAYER_COUNT && s_lastFailTick[physSlot] != 0 &&
			(GetTickCount() - s_lastFailTick[physSlot]) < kFailRecheckMs;

		if (recentFail) {
			ZeroMemory(pState, sizeof(*pState));
			result = ERROR_DEVICE_NOT_CONNECTED;
		} else {
			result = s_XInputGetStateHook->GetTrampoline<decltype(&XInputGetState)>()(physSlot, pState);
			if (result == ERROR_SUCCESS || result == ERROR_DEVICE_NOT_CONNECTED) {
				CrimsonVibration::ObserveXInputConnection(physSlot, result == ERROR_SUCCESS);
			}
			if (physSlot < PLAYER_COUNT) {
				s_lastFailTick[physSlot] = (result == ERROR_SUCCESS) ? 0 : GetTickCount();
			}
		}
	}

	// Touchpad injection: when touchpad is pressed and any character slot has a
	// matching binding, inject the other slot's standard button into wButtons.
	if (result == ERROR_SUCCESS && dwUserIndex < (DWORD)PLAYER_COUNT) {
		if (legacyMappings) {
			SDL_Gamepad* sdlPad = NULL;
			if (physSlot >= 0 && physSlot < 4) {
				sdlPad = CrimsonSDL::GetControllerByPhysicalSlot((int)physSlot);
			} else if (physSlot >= 4) {
				size_t extrasIdx = (size_t)(physSlot - 4);
				if (extrasIdx < CrimsonSDL::sdlGamepadsExtra.size())
					sdlPad = CrimsonSDL::sdlGamepadsExtra[extrasIdx];
			}

			if (sdlPad) {
				uint32_t touchZone = CrimsonSDL::GetTouchpadZone(sdlPad);

				if (touchZone != 0) {
					int pi = (int)dwUserIndex;
					// Check character slot
					const auto cs = GetCharacterBindSlotFromPlayerIndex(pi);
					const CrimsonInput::BindPair* binds = (*activeConfigInputs[pi][cs]);

					// BindTable for temporary corrections when touchpad-only actions
					// need a non-zero entry to match against injected defaults.
					for (int a = 0; a < 17; a++) {
						// Skip custom actions handled by Crimson directly (e.g. Doppel Switch Button, Backwards Switch).
						// These read touchpad zones from activeConfigInputs in their own code
						// and don't need XInput injection into the game's BindTable.
						if (a >= 16) continue;

						uint32_t injectBtn = 0;
						if (GAMEPAD::TouchpadZoneMatches(binds[a].slotA, touchZone)) {
							if (binds[a].slotB > 0 && binds[a].slotB <= 0xFFFF)
								injectBtn = binds[a].slotB;
							else
								injectBtn = GetBinding((uint8)a); // BindTable pre-resolved by sub_1401EB170
						} else if (GAMEPAD::TouchpadZoneMatches(binds[a].slotB, touchZone)) {
							if (binds[a].slotA > 0 && binds[a].slotA <= 0xFFFF)
								injectBtn = binds[a].slotA;
							else
								injectBtn = GetBinding((uint8)a); // BindTable pre-resolved by sub_1401EB170
						}

						if (injectBtn != 0) {
							uint16_t xiBit = GAMEPAD::ToXInput(injectBtn);
							if (xiBit)
								pState->Gamepad.wButtons |= xiBit;
						}
					}

				}
			}
		}

		// 1P pad activity keeps the mouse as the last used device, see CrimsonMouse.
		if (dwUserIndex == 0) {
			CrimsonMouse::NotePadState(pState->Gamepad);
		}

		// Bidirectional START remapping 
		// The game's pause menu reads raw gamepad state (System B), bypassing
		// the BindTable (System A). We bridge both directions:
		//   1. Non-START button → START action: inject 0x0010 into wButtons.
		//   2. Physical START → other action: strip 0x0010 from wButtons and
		//      re-inject the other action's button bits so System A still fires.
		if (legacyMappings) {
			int pi = (int)dwUserIndex;
			const auto cs = GetCharacterBindSlotFromPlayerIndex(pi);
			const CrimsonInput::BindPair* binds = (*activeConfigInputs[pi][cs]);

			// START action (index 15) — what the user configured for "pause"
			uint32_t startA = (binds[15].slotA <= 0xFFFF) ? binds[15].slotA : 0;
			uint32_t startB = (binds[15].slotB <= 0xFFFF) ? binds[15].slotB : 0;
			uint32_t startBinding = startA | startB;

			bool physicalStartDown = (pState->Gamepad.wButtons & 0x0010) != 0;

			// All standard GAMEPAD bits that have XInput equivalents (excl. combos/touchpad).
			static constexpr uint32_t kAllGpBits[] = {
				GAMEPAD::LEFT_TRIGGER, GAMEPAD::RIGHT_TRIGGER,
				GAMEPAD::LEFT_SHOULDER, GAMEPAD::RIGHT_SHOULDER,
				GAMEPAD::Y, GAMEPAD::B, GAMEPAD::A, GAMEPAD::X,
				GAMEPAD::BACK, GAMEPAD::LEFT_STICK_CLICK, GAMEPAD::RIGHT_STICK_CLICK,
				GAMEPAD::START,
				GAMEPAD::UP, GAMEPAD::RIGHT, GAMEPAD::DOWN, GAMEPAD::LEFT,
			};

			if (physicalStartDown) {
				// Physical START button pressed on the controller 
				if ((startBinding & GAMEPAD::START) == 0) {
					// START action no longer includes physical START — suppress pause.
					pState->Gamepad.wButtons &= ~((WORD)0x0010);

					// Re-inject alternate buttons for any other action whose binding
					// includes GAMEPAD::START, so the BindTable (System A) still fires.
					for (int a = 0; a < NUM_GAMEPADBINDS; a++) {
						if (a == 15) continue; // skip START action itself

						uint32_t bA = (binds[a].slotA <= 0xFFFF) ? binds[a].slotA : 0;
						uint32_t bB = (binds[a].slotB <= 0xFFFF) ? binds[a].slotB : 0;
						uint32_t actionBinding = bA | bB;

						if ((actionBinding & GAMEPAD::START) == 0) continue;

						// Extract non-START bits from this action's binding and
						// convert each to its XInput equivalent.
						uint32_t altBits = actionBinding & ~GAMEPAD::START;
						if (altBits != 0) {
							for (uint32_t bit : kAllGpBits) {
								if (altBits & bit) {
									uint16_t xiBit = GAMEPAD::ToXInput(bit);
									if (xiBit)
										pState->Gamepad.wButtons |= xiBit;
								}
							}
						} else {
							// Action is bound ONLY to START — fall back to the default
							// button (coordinated with BindTable correction in
							// sub_1401EB170 which already replaced START with the default).
							uint16_t xiBit = GAMEPAD::ToXInput(s_defaultBinds[a].slotA);
							if (xiBit)
								pState->Gamepad.wButtons |= xiBit;
						}
					}
				}
				// else: START action still includes physical START — let it pass natively.
			} else {
				// Physical START NOT pressed 
				// If a non-START button is bound to START action, inject 0x0010
				// when that button is pressed.
				if (startBinding != 0 && startBinding != GAMEPAD::START) {
					uint32_t gpButtons = GAMEPAD::FromXInput(pState->Gamepad.wButtons);

					bool boundPressed = false;
					if (startA != 0 && (gpButtons & startA)) boundPressed = true;
					if (startB != 0 && (gpButtons & startB)) boundPressed = true;

					if (boundPressed) {
						pState->Gamepad.wButtons |= 0x0010;
					}
				}
			}
		}
	}

	return result;
}

static DWORD WINAPI Hooked_XInputGetState(DWORD dwUserIndex, XINPUT_STATE* pState) {
    return PollXInputState(dwUserIndex, pState, true);
}

static DWORD __fastcall Hooked_dmc3_XInputWrapper(DWORD dwUserIndex, XINPUT_STATE* pState) {
    if (IsControlUIOpen()) {
        SetMemory(pState, 0, sizeof(XINPUT_STATE));
        return ERROR_SUCCESS;
    }
    // No remapping needed here: XInputGetState is hooked and applies xinputSlots remapping
    // before the game's internal per-player state is populated.
    return s_XInputWrapperHook->GetTrampoline<decltype(&Hooked_dmc3_XInputWrapper)>()(dwUserIndex, pState);
}

void InitBindings() {

    s_ButtonToActionHook = std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x1EB170, &sub_1401EB170);
    bool res = s_ButtonToActionHook->Toggle();
    assert(res);

    s_CUIDControlConsHook = std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x2817C0, &CUIDControl__CUIDControl_sub_1402817C0);
    res = s_CUIDControlConsHook->Toggle();
    assert(res);

    s_CUIDControlDestHook = std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x281840, &CUIDControl_Destructor_sub_140281840);
    res = s_CUIDControlDestHook->Toggle();
    assert(res);

    s_XInputWrapperHook = std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x3453F6, &Hooked_dmc3_XInputWrapper);
    res = s_XInputWrapperHook->Toggle();
    assert(res);

    s_XInputGetStateHook = std::make_unique<Utility::Detour_t>((uintptr_t)&XInputGetState, &Hooked_XInputGetState);
    res = s_XInputGetStateHook->Toggle();
    assert(res);

#if 0
    BindTable* mainBinds = (BindTable*)(appBaseAddr + 0xD6CE80 + 0xA);
    if (activeConfig.Actor.playerCount > 1) {
        CopyMemory(mainBinds, &s_defaultBinds, sizeof(BindTable));
    }
#endif
}

bool SwapXInputButtonsCoop(uint8 plindex, XINPUT_STATE* state, bool legacyMappings) {
    if (IsControlUIOpen()) {
        SetMemory(state, 0, sizeof(XINPUT_STATE));
        return false;
    }
    if (legacyMappings) {
        // Pass the raw player index — the hooked XInputGetState applies xinputSlots remapping.
        // Do NOT pre-remap here; doing so would double-remap through the hook.
        if (XInputGetState(plindex, state) != ERROR_SUCCESS) {
            SetMemory(state, 0, sizeof(XINPUT_STATE));
            return false;
        }
        return true;
    }
    // Raw branch bypasses the legacy touchpad/START aliases, mapping logical to physical once.
    if (PollXInputState(plindex, state, false) != ERROR_SUCCESS) {
        SetMemory(state, 0, sizeof(XINPUT_STATE));
        return false;
    }
    return true;
}

void StoreHDCKeybinds() {
    static bool runOnce = false;
    if (!runOnce) {
        Log("=== Storing HDC Keybinds from dmc3.exe+5611A0 ===");

        for (int i = 0; i < NUM_KEYBINDS; i++) {
            byte8* currentAddr = appBaseAddr + 0x5611A0 + (i * 4);  // Recalculate each time
            g_hdcKeybinds[i] = *(uint32_t*)currentAddr;             // Store uint32 content

            Log("  keybind[%2d] = addr %p = 0x%08X (int: %d)",
                i,
                currentAddr,               // Address being read
                g_hdcKeybinds[i],          // Full DWORD stored
                g_hdcKeybinds[i]);  // Int
        }
    }
	runOnce = true;
}

static bool s_keyboardProfileApplied = false;

// Pushes the selected keyboard profile into the game's scancode table. The direct weapon binds are
// read from that same profile by their own controller.
void ApplySelectedKeyboardProfile() {
	byte8* baseAddr = appBaseAddr + 0x5611A0;
	protectionHelper.Push(baseAddr, NUM_KEYBINDS * 4);

	const CrimsonInput::BindPair* binds = ActiveKeyboardBinds(activeCrimsonInput);
	for (int i = 0; i < NUM_KEYBINDS; i++) {
		*(uint32_t*)(baseAddr + (i * 4)) = CrimsonInput::PrimaryKey(binds[i]);
	}

	protectionHelper.Pop();
}

// The actor changes on character switch, the profile on a dropdown pick. Both need the game's
// scancode table rewritten, so one comparison per frame covers them.
void SyncRuntimeInputProfile() {
	// OverrideHDCKeybinds runs once the launcher binds have been stored, don't write the table
	// before that or StoreHDCKeybinds would capture our binds instead.
	if (!s_keyboardProfileApplied) {
		return;
	}

	static int s_lastCharacterSlot = -1;
	static int s_lastProfile = -1;

	const uint8 characterSlot = GetRuntimeCharacterSlot();
	const int selected = SelectedProfileIndex(activeCrimsonInput, characterSlot);
	if (characterSlot == s_lastCharacterSlot && selected == s_lastProfile) {
		return;
	}

	s_lastCharacterSlot = characterSlot;
	s_lastProfile = selected;
	ApplySelectedKeyboardProfile();
}

void OverrideHDCKeybinds() {
	static bool runOnce = false;
	if (!runOnce) {
		Log("=== Overriding HDC Keybinds with CrimsonConfig values ===");
		ApplySelectedKeyboardProfile();
		s_keyboardProfileApplied = true;
	}
    runOnce = true;
}

void UpdateBindCapture(byte8* state) {
	if (!s_bindCapture.open || s_bindCapture.index < 0) {
		return;
	}

	// Wait for the click that opened the popup to be released, so held keys need a fresh press.
	if (!s_bindCapture.armed) {
		bool anyDown = false;
		for (int i = 0; i < 5; i++) {
			anyDown = anyDown || mouse.state.rgbButtons[i] != 0;
		}
		s_bindCapture.wheelRemainder = 0;
		if (!anyDown) {
			s_bindCapture.armed = true;
			memset(s_bindCapture.executes, 0, sizeof(s_bindCapture.executes));
		}
		return;
	}

	auto& exec = s_bindCapture.executes;

	auto updateWarning = [&]() {
		s_bindCapture.warning[0] = '\0';
		const auto* profile = FindProfile(activeCrimsonInput, s_bindCapture.characterSlot, s_bindCapture.profileIndex);
		if (!profile) {
			return;
		}
		char users[128] = {};
		if (FindBindUsers(*profile, s_bindCapture.preview, s_bindCapture.group, s_bindCapture.index, users, sizeof(users))) {
			snprintf(s_bindCapture.warning, sizeof(s_bindCapture.warning), "Also bound to: %s", users);
		}
	};

	// Escape = cancel
	if (state[DI8::KEY::ESCAPE] & 0x80) {
		if (exec[DI8::KEY::ESCAPE]) {
			exec[DI8::KEY::ESCAPE] = false;
			s_bindCapture.open = false;
			s_bindCapture.index = -1;
			s_bindCapture.group = BIND_GROUP_KEYS;
			s_bindCapture.warning[0] = '\0';
			return;
		}
	} else {
		exec[DI8::KEY::ESCAPE] = true;
	}

	// Enter = confirm, a bind shared with another action only warns.
	if (state[DI8::KEY::ENTER] & 0x80) {
		if (exec[DI8::KEY::ENTER] && s_bindCapture.preview != 0) {
			exec[DI8::KEY::ENTER] = false;
			CommitBindCapture(s_bindCapture.preview);
		}
	} else {
		exec[DI8::KEY::ENTER] = true;
	}

	// Any other key edge becomes the preview.
	for (int i = 1; i < 256; i++) {
		if (i == DI8::KEY::ESCAPE || i == DI8::KEY::ENTER) {
			continue;
		}
		if (state[i] & 0x80) {
			if (exec[i]) {
				exec[i] = false;
				s_bindCapture.preview = static_cast<uint32>(i);
				updateWarning();
			}
		} else {
			exec[i] = true;
		}
	}

	// Mouse button press edges, then wheel notches.
	for (int i = 0; i < 5; i++) {
		const bool down = mouse.state.rgbButtons[i] != 0;
		if (down && !s_bindCapture.buttonWasDown[i]) {
			s_bindCapture.preview = CrimsonInput::MOUSE_BIND + i;
			updateWarning();
		}
		s_bindCapture.buttonWasDown[i] = down;
	}

	s_bindCapture.wheelRemainder += mouse.state.lZ;
	while (s_bindCapture.wheelRemainder >= WHEEL_DELTA) {
		s_bindCapture.wheelRemainder -= WHEEL_DELTA;
		s_bindCapture.preview = CrimsonInput::MOUSE_BIND + CrimsonMouse::WHEEL_UP;
		updateWarning();
	}
	while (s_bindCapture.wheelRemainder <= -WHEEL_DELTA) {
		s_bindCapture.wheelRemainder += WHEEL_DELTA;
		s_bindCapture.preview = CrimsonInput::MOUSE_BIND + CrimsonMouse::WHEEL_DOWN;
		updateWarning();
	}
}

bool IsBindDown(uint32 bind) {
	if (CrimsonInput::IsKeyBind(bind)) {
		return (keyboard.state.keys[bind] & 0x80) != 0;
	}
	if (CrimsonInput::IsMouseBind(bind)) {
		return CrimsonMouse::IsHeld(static_cast<int>(bind - CrimsonInput::MOUSE_BIND));
	}
	return false;
}

