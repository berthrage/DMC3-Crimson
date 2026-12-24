#pragma once

#include <stdint.h>
#include <string>
#include <vector>
#include "Core/Core.hpp"
#include "Core/Macros.h"
#include "CrimsonProgression.hpp"
#include "Vars.hpp"
#include "CrimsonConfig.hpp"

#include "Core/DebugSwitch.hpp"
#pragma optimize("", off) // Disable all optimizations
#pragma pack(push, 8)

// This struct is serialized to CrimsonInput.json, separate from CrimsonConfig.json.
// It contains gamepad and keyboard bindings that were previously part of
// CrimsonConfig::System::ButtonConfig and CrimsonConfig::System::KeyboardConfig.
struct CrimsonInput {

	// A single bindable input with two slots (primary A, secondary B).
	// Values > 0xFFFF represent touchpad zones (SDL-only).
	struct BindPair {
		uint32 slotA = 0;
		uint32 slotB = 0;

		// Templated so the metadata tuple only gets built in TUs that actually use it
		template <typename Self = BindPair>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("slotA", &Self::slotA),
				std::make_pair("slotB", &Self::slotB)
			);
		}
	};

	// A keyboard/mouse bind is either a DI8 scancode (1..255) or MOUSE_BIND + CrimsonMouse order.
	static constexpr uint32 MOUSE_BIND = 0x100;
	static constexpr uint32 MOUSE_BIND_COUNT = 7;

	static constexpr bool IsKeyBind(uint32 bind) {
		return bind > 0 && bind < 256;
	}

	static constexpr bool IsMouseBind(uint32 bind) {
		return bind >= MOUSE_BIND && bind < MOUSE_BIND + MOUSE_BIND_COUNT;
	}

	// The key the game's own scancode table already handles, the extra slots are read by Crimson.
	static constexpr uint32 PrimaryKey(const BindPair& bind) {
		return IsKeyBind(bind.slotA) ? bind.slotA : (IsKeyBind(bind.slotB) ? bind.slotB : 0);
	}

	// Menu and interaction actions, M&K only.
	enum MENU_BIND {
		MENU_BIND_CONFIRM,
		MENU_BIND_BACK,
		MENU_BIND_PAUSE,
		MENU_BIND_TAB_L1,
		MENU_BIND_TAB_R1,
		MENU_BIND_INFO,
	};

	// Direct style actions, M&K only.
	enum STYLE_BIND {
		STYLE_BIND_QUICKSILVER,
		STYLE_BIND_DOPPELGANGER,
		STYLE_BIND_DARKSLAYER,
	};

	struct ButtonConfig {
		// Each bind has two slots (primary A, secondary B). Touchpad zone values > 0xFFFF.
		// Taunt (index 14) defaults to slot B = TOUCHPAD_LEFT on all characters.
		BindPair dante1P[NUM_GAMEPADBINDS] = {
			{GAMEPAD::UP, 0},    {GAMEPAD::DOWN, 0},  {GAMEPAD::RIGHT, 0}, {GAMEPAD::LEFT, 0},
			{GAMEPAD::Y, 0},     {GAMEPAD::A, 0},     {GAMEPAD::B, 0},     {GAMEPAD::X, 0},
			{GAMEPAD::LEFT_SHOULDER, 0},   {GAMEPAD::LEFT_TRIGGER, 0},     {GAMEPAD::LEFT_STICK_CLICK, 0},  {GAMEPAD::RIGHT_SHOULDER, 0},
			{GAMEPAD::RIGHT_TRIGGER, 0},    {GAMEPAD::RIGHT_STICK_CLICK, 0}, {GAMEPAD::BACK, GAMEPAD::TOUCHPAD_LEFT}, {GAMEPAD::START, 0},
			{GAMEPAD::RIGHT_STICK_CLICK, 0},  // DOPPEL_SWITCH_BUTTON
			{GAMEPAD::BACK, GAMEPAD::TOUCHPAD_RIGHT}  // BACKWARDS_SWITCH
		};

		BindPair vergil1P[NUM_GAMEPADBINDS] = {
			{GAMEPAD::UP, 0},    {GAMEPAD::DOWN, 0},  {GAMEPAD::RIGHT, 0}, {GAMEPAD::LEFT, 0},
			{GAMEPAD::Y, 0},     {GAMEPAD::A, 0},     {GAMEPAD::B, 0},     {GAMEPAD::X, 0},
			{GAMEPAD::LEFT_SHOULDER, 0},   {GAMEPAD::LEFT_TRIGGER, 0},     {GAMEPAD::LEFT_STICK_CLICK, 0},  {GAMEPAD::RIGHT_SHOULDER, 0},
			{GAMEPAD::RIGHT_TRIGGER, 0},    {GAMEPAD::RIGHT_STICK_CLICK, 0}, {GAMEPAD::BACK, GAMEPAD::TOUCHPAD_LEFT}, {GAMEPAD::START, 0},
			{GAMEPAD::RIGHT_STICK_CLICK, 0},  // DOPPEL_SWITCH_BUTTON
			{GAMEPAD::BACK, GAMEPAD::TOUCHPAD_RIGHT}  // BACKWARDS_SWITCH
		};

		BindPair dante2P[NUM_GAMEPADBINDS] = {
			{GAMEPAD::UP, 0},    {GAMEPAD::DOWN, 0},  {GAMEPAD::RIGHT, 0}, {GAMEPAD::LEFT, 0},
			{GAMEPAD::Y, 0},     {GAMEPAD::A, 0},     {GAMEPAD::B, 0},     {GAMEPAD::X, 0},
			{GAMEPAD::LEFT_SHOULDER, 0},   {GAMEPAD::LEFT_TRIGGER, 0},     {GAMEPAD::LEFT_STICK_CLICK, 0},  {GAMEPAD::RIGHT_SHOULDER, 0},
			{GAMEPAD::RIGHT_TRIGGER, 0},    {GAMEPAD::RIGHT_STICK_CLICK, 0}, {GAMEPAD::BACK, GAMEPAD::TOUCHPAD_LEFT}, {GAMEPAD::START, 0},
			{GAMEPAD::RIGHT_STICK_CLICK, 0},  // DOPPEL_SWITCH_BUTTON
			{GAMEPAD::BACK, GAMEPAD::TOUCHPAD_RIGHT}  // BACKWARDS_SWITCH
		};

		BindPair vergil2P[NUM_GAMEPADBINDS] = {
			{GAMEPAD::UP, 0},    {GAMEPAD::DOWN, 0},  {GAMEPAD::RIGHT, 0}, {GAMEPAD::LEFT, 0},
			{GAMEPAD::Y, 0},     {GAMEPAD::A, 0},     {GAMEPAD::B, 0},     {GAMEPAD::X, 0},
			{GAMEPAD::LEFT_SHOULDER, 0},   {GAMEPAD::LEFT_TRIGGER, 0},     {GAMEPAD::LEFT_STICK_CLICK, 0},  {GAMEPAD::RIGHT_SHOULDER, 0},
			{GAMEPAD::RIGHT_TRIGGER, 0},    {GAMEPAD::RIGHT_STICK_CLICK, 0}, {GAMEPAD::BACK, GAMEPAD::TOUCHPAD_LEFT}, {GAMEPAD::START, 0},
			{GAMEPAD::RIGHT_STICK_CLICK, 0},  // DOPPEL_SWITCH_BUTTON
			{GAMEPAD::BACK, GAMEPAD::TOUCHPAD_RIGHT}  // BACKWARDS_SWITCH
		};

		BindPair dante3P[NUM_GAMEPADBINDS] = {
			{GAMEPAD::UP, 0},    {GAMEPAD::DOWN, 0},  {GAMEPAD::RIGHT, 0}, {GAMEPAD::LEFT, 0},
			{GAMEPAD::Y, 0},     {GAMEPAD::A, 0},     {GAMEPAD::B, 0},     {GAMEPAD::X, 0},
			{GAMEPAD::LEFT_SHOULDER, 0},   {GAMEPAD::LEFT_TRIGGER, 0},     {GAMEPAD::LEFT_STICK_CLICK, 0},  {GAMEPAD::RIGHT_SHOULDER, 0},
			{GAMEPAD::RIGHT_TRIGGER, 0},    {GAMEPAD::RIGHT_STICK_CLICK, 0}, {GAMEPAD::BACK, GAMEPAD::TOUCHPAD_LEFT}, {GAMEPAD::START, 0},
			{GAMEPAD::RIGHT_STICK_CLICK, 0},  // DOPPEL_SWITCH_BUTTON
			{GAMEPAD::BACK, GAMEPAD::TOUCHPAD_RIGHT}  // BACKWARDS_SWITCH
		};

		BindPair vergil3P[NUM_GAMEPADBINDS] = {
			{GAMEPAD::UP, 0},    {GAMEPAD::DOWN, 0},  {GAMEPAD::RIGHT, 0}, {GAMEPAD::LEFT, 0},
			{GAMEPAD::Y, 0},     {GAMEPAD::A, 0},     {GAMEPAD::B, 0},     {GAMEPAD::X, 0},
			{GAMEPAD::LEFT_SHOULDER, 0},   {GAMEPAD::LEFT_TRIGGER, 0},     {GAMEPAD::LEFT_STICK_CLICK, 0},  {GAMEPAD::RIGHT_SHOULDER, 0},
			{GAMEPAD::RIGHT_TRIGGER, 0},    {GAMEPAD::RIGHT_STICK_CLICK, 0}, {GAMEPAD::BACK, GAMEPAD::TOUCHPAD_LEFT}, {GAMEPAD::START, 0},
			{GAMEPAD::RIGHT_STICK_CLICK, 0},  // DOPPEL_SWITCH_BUTTON
			{GAMEPAD::BACK, GAMEPAD::TOUCHPAD_RIGHT}  // BACKWARDS_SWITCH
		};

		BindPair dante4P[NUM_GAMEPADBINDS] = {
			{GAMEPAD::UP, 0},    {GAMEPAD::DOWN, 0},  {GAMEPAD::RIGHT, 0}, {GAMEPAD::LEFT, 0},
			{GAMEPAD::Y, 0},     {GAMEPAD::A, 0},     {GAMEPAD::B, 0},     {GAMEPAD::X, 0},
			{GAMEPAD::LEFT_SHOULDER, 0},   {GAMEPAD::LEFT_TRIGGER, 0},     {GAMEPAD::LEFT_STICK_CLICK, 0},  {GAMEPAD::RIGHT_SHOULDER, 0},
			{GAMEPAD::RIGHT_TRIGGER, 0},    {GAMEPAD::RIGHT_STICK_CLICK, 0}, {GAMEPAD::BACK, GAMEPAD::TOUCHPAD_LEFT}, {GAMEPAD::START, 0},
			{GAMEPAD::RIGHT_STICK_CLICK, 0},  // DOPPEL_SWITCH_BUTTON
			{GAMEPAD::BACK, GAMEPAD::TOUCHPAD_RIGHT}  // BACKWARDS_SWITCH
		};

		BindPair vergil4P[NUM_GAMEPADBINDS] = {
			{GAMEPAD::UP, 0},    {GAMEPAD::DOWN, 0},  {GAMEPAD::RIGHT, 0}, {GAMEPAD::LEFT, 0},
			{GAMEPAD::Y, 0},     {GAMEPAD::A, 0},     {GAMEPAD::B, 0},     {GAMEPAD::X, 0},
			{GAMEPAD::LEFT_SHOULDER, 0},   {GAMEPAD::LEFT_TRIGGER, 0},     {GAMEPAD::LEFT_STICK_CLICK, 0},  {GAMEPAD::RIGHT_SHOULDER, 0},
			{GAMEPAD::RIGHT_TRIGGER, 0},    {GAMEPAD::RIGHT_STICK_CLICK, 0}, {GAMEPAD::BACK, GAMEPAD::TOUCHPAD_LEFT}, {GAMEPAD::START, 0},
			{GAMEPAD::RIGHT_STICK_CLICK, 0},  // DOPPEL_SWITCH_BUTTON
			{GAMEPAD::BACK, GAMEPAD::TOUCHPAD_RIGHT}  // BACKWARDS_SWITCH
		};

		template <typename Self = ButtonConfig>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("dante1P", &Self::dante1P),
				std::make_pair("vergil1P", &Self::vergil1P),
				std::make_pair("dante2P", &Self::dante2P),
				std::make_pair("vergil2P", &Self::vergil2P),
				std::make_pair("dante3P", &Self::dante3P),
				std::make_pair("vergil3P", &Self::vergil3P),
				std::make_pair("dante4P", &Self::dante4P),
				std::make_pair("vergil4P", &Self::vergil4P)
			);
		}
	} ButtonConfig;

	struct KeyboardConfig {
		uint32 keybinds[NUM_KEYBINDS] = {
			DI8::KEY::LEFT_SHIFT, // keyboard_0(HDCdefault: 54) - SELECT / TAUNT - dmc3.exe+5611A0
			DI8::KEY::U, // keyboard_1(HDCdefault: 49) - LB / DEVIL TRIGGER - dmc3.exe+5611A4
			DI8::KEY::T, // keyboard_2(HDCdefault: 46) - LS / CHANGE TARGET - dmc3.exe + 5611A8
			DI8::KEY::ONE, // keyboard_3(HDCdefault: 2) - DPAD UP - dmc3.exe + 5611AC
			DI8::KEY::TWO, // keyboard_4(HDCdefault: 3) - DPAD RIGHT - dmc3.exe + 5611B0
			DI8::KEY::FOUR, // keyboard_5(HDCdefault: 5) - DPAD DOWN - dmc3.exe + 5611B4
			DI8::KEY::THREE, // keyboard_6(HDCdefault: 4) - DPAD LEFT - dmc3.exe + 5611B8
			DI8::KEY::M, // keyboard_7(HDCdefault: 50) - START - dmc3.exe + 5611BC
			DI8::KEY::SPACE, // keyboard_8(HDCdefault: 57) - RB / LOCK ON - dmc3.exe + 5611C0
			DI8::KEY::R, // keyboard_9(HDCdefault: 33) - RS / DEFAULT CAMERA - dmc3.exe + 5611C4
			DI8::KEY::I, // keyboard_10(HDCdefault: 23) - Y / MELEE ATK - dmc3.exe + 5611C8
			DI8::KEY::L, // keyboard_11(HDCdefault: 38) - B / STYLE - dmc3.exe + 5611CC
			DI8::KEY::K, // keyboard_12(HDCdefault: 37) - A / JUMP - dmc3.exe + 5611D0
			DI8::KEY::J, // keyboard_13(HDCdefault: 36) - X / SHOOT - dmc3.exe + 5611D4
			DI8::KEY::W, // keyboard_14(HDCdefault: 17) - LEFT ANALOG UP - dmc3.exe + 5611D8
			DI8::KEY::D, // keyboard_15(HDCdefault: 32) - LEFT ANALOG RIGHT - dmc3.exe + 5611DC
			DI8::KEY::S, // keyboard_16(0HDCdefault: 31) - LEFT ANALOG DOWN - dmc3.exe + 5611E0
			DI8::KEY::A, // keyboard_17(HDCdefault: 30) - LEFT ANALOG LEFT - dmc3.exe + 5611E4
			DI8::KEY::UP, // keyboard_18(HDCdefault: 72) - RIGHT ANALOG UP - dmc3.exe+5611E8
			DI8::KEY::RIGHT, // keyboard_19(HDCdefault: 77) - RIGHT ANALOG RIGHT - dmc3.exe+5611EC
			DI8::KEY::DOWN, // keyboard_20(HDCdefault: 80) - RIGHT ANALOG DOWN - dmc3.exe+5611F0
			DI8::KEY::LEFT, // keyboard_21(HDCdefault: 75) - RIGHT ANALOG LEFT - dmc3.exe+5611F4
			DI8::KEY::Q, // keyboard_22(HDCdefault: 16) - LT / CHANGE GUN - dmc3.exe + 5611F8
			DI8::KEY::E, // keyboard_23(HDCdefault: 18) - RT / CHANGE DEVIL ARM - dmc3.exe + 5611FC
		};

		uint32 directWeaponKeybinds[NUM_DIRECT_WEAPON_BINDS] = {
			DI8::KEY::F, // MELEE SLOT 1
			DI8::KEY::V, // MELEE SLOT 2
			DI8::KEY::C, // MELEE SLOT 3
			DI8::KEY::X, // MELEE SLOT 4
			DI8::KEY::Z, // MELEE SLOT 5
			DI8::KEY::G, // GUN SLOT 1
			DI8::KEY::H, // GUN SLOT 2
			DI8::KEY::Y, // GUN SLOT 3
			DI8::KEY::B, // GUN SLOT 4
			DI8::KEY::N, // GUN SLOT 5
		};

		template <typename Self = KeyboardConfig>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("keybinds", &Self::keybinds),
				std::make_pair("directWeaponKeybinds", &Self::directWeaponKeybinds)
			);
		}

	} KeyboardConfig;

	// A named keyboard and mouse bind set.
	struct InputProfile {
		std::string name;
		bool mousePreset = false;

		BindPair binds[NUM_KEYBINDS] = {};
		BindPair directWeaponBinds[NUM_DIRECT_WEAPON_BINDS] = {};
		// Defaults live here so profiles saved before these existed still load with them.
		BindPair menuBinds[NUM_MENU_BINDS] = {
			{DI8::KEY::E, MOUSE_BIND + 0},
			{DI8::KEY::ESCAPE, MOUSE_BIND + 1},
			{DI8::KEY::ESCAPE, 0},
			{DI8::KEY::ONE, MOUSE_BIND + 3},
			{DI8::KEY::THREE, MOUSE_BIND + 4},
			{DI8::KEY::F, 0}
		};
		BindPair styleBinds[NUM_STYLE_BINDS] = {};
		BindPair doppelSwitchBind = {};

		template <typename Self = InputProfile>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("name", &Self::name),
				std::make_pair("mousePreset", &Self::mousePreset),
				std::make_pair("binds", &Self::binds),
				std::make_pair("directWeaponBinds", &Self::directWeaponBinds),
				std::make_pair("menuBinds", &Self::menuBinds),
				std::make_pair("styleBinds", &Self::styleBinds),
				std::make_pair("doppelSwitchBind", &Self::doppelSwitchBind)
			);
		}
	};

	struct CharacterProfiles {
		std::vector<InputProfile> profiles;
		uint32 selected = 0;

		template <typename Self = CharacterProfiles>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("profiles", &Self::profiles),
				std::make_pair("selected", &Self::selected)
			);
		}
	};

	static InputProfile MakeDefaultProfile() {
		InputProfile profile;
		profile.name = "Default, Hybrid";
		const BindPair binds[NUM_KEYBINDS] = {
			{DI8::KEY::LEFT_SHIFT, DI8::KEY::TAB}, {DI8::KEY::U, MOUSE_BIND + 4}, {DI8::KEY::T, MOUSE_BIND + 2},
			{DI8::KEY::ONE, 0}, {DI8::KEY::TWO, 0}, {DI8::KEY::FOUR, 0}, {DI8::KEY::THREE, 0},
			{DI8::KEY::M, 0}, {DI8::KEY::LEFT_CONTROL, 0}, {DI8::KEY::R, 0},
			{DI8::KEY::I, MOUSE_BIND + 0}, {DI8::KEY::L, MOUSE_BIND + 1},
			{DI8::KEY::K, DI8::KEY::SPACE}, {DI8::KEY::J, MOUSE_BIND + 3},
			{DI8::KEY::W, 0}, {DI8::KEY::D, 0}, {DI8::KEY::S, 0}, {DI8::KEY::A, 0},
			{DI8::KEY::UP, 0}, {DI8::KEY::RIGHT, 0}, {DI8::KEY::DOWN, 0}, {DI8::KEY::LEFT, 0},
			{DI8::KEY::Q, 0}, {DI8::KEY::E, 0}
		};
		const BindPair weapons[NUM_DIRECT_WEAPON_BINDS] = {
			{DI8::KEY::F, 0}, {DI8::KEY::V, 0}, {DI8::KEY::C, 0}, {DI8::KEY::X, 0}, {DI8::KEY::Z, 0},
			{DI8::KEY::G, 0}, {DI8::KEY::H, 0}, {DI8::KEY::Y, 0}, {DI8::KEY::B, 0}, {DI8::KEY::N, 0}
		};
		for (int i = 0; i < NUM_KEYBINDS; ++i) profile.binds[i] = binds[i];
		for (int i = 0; i < NUM_DIRECT_WEAPON_BINDS; ++i) profile.directWeaponBinds[i] = weapons[i];
		return profile;
	}

	static bool SameProfileSettings(const InputProfile& a, const InputProfile& b) {
		if (a.mousePreset != b.mousePreset) return false;
		for (int i = 0; i < NUM_KEYBINDS; ++i)
			if (a.binds[i].slotA != b.binds[i].slotA || a.binds[i].slotB != b.binds[i].slotB) return false;
		for (int i = 0; i < NUM_DIRECT_WEAPON_BINDS; ++i)
			if (a.directWeaponBinds[i].slotA != b.directWeaponBinds[i].slotA || a.directWeaponBinds[i].slotB != b.directWeaponBinds[i].slotB) return false;
		for (int i = 0; i < NUM_MENU_BINDS; ++i)
			if (a.menuBinds[i].slotA != b.menuBinds[i].slotA || a.menuBinds[i].slotB != b.menuBinds[i].slotB) return false;
		for (int i = 0; i < NUM_STYLE_BINDS; ++i)
			if (a.styleBinds[i].slotA != b.styleBinds[i].slotA || a.styleBinds[i].slotB != b.styleBinds[i].slotB) return false;
		if (a.doppelSwitchBind.slotA != b.doppelSwitchBind.slotA || a.doppelSwitchBind.slotB != b.doppelSwitchBind.slotB) return false;
		return true;
	}

	// A named gamepad bind set, all 18 actions including the Doppel and Backwards switches.
	struct ControllerProfile {
		std::string name;
		BindPair binds[NUM_GAMEPADBINDS] = {};

		template <typename Self = ControllerProfile>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("name", &Self::name),
				std::make_pair("binds", &Self::binds)
			);
		}
	};

	static ControllerProfile MakeDefaultControllerProfile() {
		ControllerProfile profile;
		profile.name = "Default";
		const BindPair binds[NUM_GAMEPADBINDS] = {
			{GAMEPAD::UP, 0}, {GAMEPAD::DOWN, 0}, {GAMEPAD::RIGHT, 0}, {GAMEPAD::LEFT, 0},
			{GAMEPAD::Y, 0}, {GAMEPAD::A, 0}, {GAMEPAD::B, 0}, {GAMEPAD::X, 0},
			{GAMEPAD::LEFT_SHOULDER, 0}, {GAMEPAD::LEFT_TRIGGER, 0},
			{GAMEPAD::LEFT_STICK_CLICK, 0}, {GAMEPAD::RIGHT_SHOULDER, 0},
			{GAMEPAD::RIGHT_TRIGGER, 0}, {GAMEPAD::RIGHT_STICK_CLICK, 0},
			{GAMEPAD::BACK, GAMEPAD::TOUCHPAD_LEFT}, {GAMEPAD::START, 0},
			{GAMEPAD::RIGHT_STICK_CLICK, 0}, {GAMEPAD::BACK, GAMEPAD::TOUCHPAD_RIGHT}
		};
		for (int i = 0; i < NUM_GAMEPADBINDS; ++i) profile.binds[i] = binds[i];
		return profile;
	}

	static bool SameControllerBinds(const ControllerProfile& a, const ControllerProfile& b) {
		for (int i = 0; i < NUM_GAMEPADBINDS; ++i)
			if (a.binds[i].slotA != b.binds[i].slotA || a.binds[i].slotB != b.binds[i].slotB) return false;
		return true;
	}

	std::vector<InputProfile> inputProfiles = { MakeDefaultProfile() };
	uint32 danteInputProfile = 0;
	uint32 vergilInputProfile = 0;

	std::vector<ControllerProfile> controllerProfiles = { MakeDefaultControllerProfile() };
	uint32 danteControllerProfile[PLAYER_COUNT] = {};
	uint32 vergilControllerProfile[PLAYER_COUNT] = {};

	// ButtonConfig stays the runtime storage, profiles just get copied into it.
	BindPair* GamepadBinds(int player, int character) {
		switch (player) {
			case 0: return character == 1 ? ButtonConfig.vergil1P : ButtonConfig.dante1P;
			case 1: return character == 1 ? ButtonConfig.vergil2P : ButtonConfig.dante2P;
			case 2: return character == 1 ? ButtonConfig.vergil3P : ButtonConfig.dante3P;
			default: return character == 1 ? ButtonConfig.vergil4P : ButtonConfig.dante4P;
		}
	}

	uint32& ControllerProfileIndex(int player, int character) {
		int index = player < 0 ? 0 : (player >= PLAYER_COUNT ? PLAYER_COUNT - 1 : player);
		return character == 1 ? vergilControllerProfile[index] : danteControllerProfile[index];
	}

	void ApplyControllerProfiles() {
		if (controllerProfiles.empty()) controllerProfiles.push_back(MakeDefaultControllerProfile());
		for (int player = 0; player < PLAYER_COUNT; ++player) {
			for (int character = 0; character < 2; ++character) {
				uint32& index = ControllerProfileIndex(player, character);
				if (index >= controllerProfiles.size()) index = 0;
				BindPair* binds = GamepadBinds(player, character);
				for (int j = 0; j < NUM_GAMEPADBINDS; ++j) binds[j] = controllerProfiles[index].binds[j];
			}
		}
	}

	uint8 xinputSlots[PLAYER_COUNT] = { 0, 1, 2, 3 };

	bool switchButtonCharSwitch[PLAYER_COUNT] = {};

	float vibrationIntensity[PLAYER_COUNT] = { 100.0f, 100.0f, 100.0f, 100.0f };

	bool weaponWheelAnalogSwitching[PLAYER_COUNT] = { true, true, true, true };

	bool weaponWheelDisableCameraRotation[PLAYER_COUNT] = { true, true, true, true };

	uint8 weaponWheelStick[PLAYER_COUNT] = { RIGHT_STICK, RIGHT_STICK, RIGHT_STICK, RIGHT_STICK };

	// Index 0 is unused, 1P's camera settings stay in CrimsonConfig.Camera.
	uint8 cameraSensitivityLevel[PLAYER_COUNT] = { 5, 5, 5, 5 };
	bool cameraInvertX[PLAYER_COUNT] = { true, true, true, true };
	bool cameraInvertY[PLAYER_COUNT] = {};
	uint8 cameraOrbitMode[PLAYER_COUNT] = { ORBITMODE::FULL_ORBIT, ORBITMODE::FULL_ORBIT, ORBITMODE::FULL_ORBIT, ORBITMODE::FULL_ORBIT };
	bool cameraAutoCenterVertical[PLAYER_COUNT] = { true, true, true, true };
	float cameraAcceleration[PLAYER_COUNT] = { 2, 2, 2, 2 };
	float cameraSmoothingMs[PLAYER_COUNT] = { 15, 15, 15, 15 };

	// Rebound is ms to drop style inputs after an accepted one. Modes are 0 double tap, 1 cycling.
	uint16 styleSwitchRebound[PLAYER_COUNT] = {};
	uint8 doppelgangerSwitchMode[PLAYER_COUNT] = {};
	uint8 quicksilverSwitchMode[PLAYER_COUNT] = {};
	uint8 darkslayerSwitchMode[PLAYER_COUNT] = {};

	// M&K versions for 1P, used while keyboard/mouse was the last device. 2 is Off, only valid while that style has a direct bind.
	uint8 mkQuicksilverSwitchMode = 0;
	uint8 mkDoppelgangerSwitchMode = 0;
	uint8 mkDarkslayerSwitchMode = 0;

	// Mouse camera, shared by every keyboard profile.
	bool mouseSupport = true;
	uint8 mouseSensitivityLevel = 2;
	bool mouseInvertX = false;
	bool mouseInvertY = false;
	bool mouseAutoCenterVertical = true;
	float mouseAcceleration = 1.0f;
	float mouseSmoothingMs = 15.0f;

	template <typename Self = CrimsonInput>
	static constexpr auto Metadata() {
		return std::make_tuple(
			std::make_pair("ButtonConfig", &Self::ButtonConfig),
			std::make_pair("KeyboardConfig", &Self::KeyboardConfig),
			std::make_pair("inputProfiles", &Self::inputProfiles),
			std::make_pair("danteInputProfile", &Self::danteInputProfile),
			std::make_pair("vergilInputProfile", &Self::vergilInputProfile),
			std::make_pair("controllerProfiles", &Self::controllerProfiles),
			std::make_pair("danteControllerProfile", &Self::danteControllerProfile),
			std::make_pair("vergilControllerProfile", &Self::vergilControllerProfile),
			std::make_pair("xinputSlots", &Self::xinputSlots),
			std::make_pair("switchButtonCharSwitch", &Self::switchButtonCharSwitch),
			std::make_pair("vibrationIntensity", &Self::vibrationIntensity),
			std::make_pair("weaponWheelAnalogSwitching", &Self::weaponWheelAnalogSwitching),
			std::make_pair("weaponWheelDisableCameraRotation", &Self::weaponWheelDisableCameraRotation),
			std::make_pair("weaponWheelStick", &Self::weaponWheelStick),
			std::make_pair("cameraSensitivityLevel", &Self::cameraSensitivityLevel),
			std::make_pair("cameraInvertX", &Self::cameraInvertX),
			std::make_pair("cameraInvertY", &Self::cameraInvertY),
			std::make_pair("cameraOrbitMode", &Self::cameraOrbitMode),
			std::make_pair("cameraAutoCenterVertical", &Self::cameraAutoCenterVertical),
			std::make_pair("cameraAcceleration", &Self::cameraAcceleration),
			std::make_pair("cameraSmoothingMs", &Self::cameraSmoothingMs),
			std::make_pair("styleSwitchRebound", &Self::styleSwitchRebound),
			std::make_pair("doppelgangerSwitchMode", &Self::doppelgangerSwitchMode),
			std::make_pair("quicksilverSwitchMode", &Self::quicksilverSwitchMode),
			std::make_pair("darkslayerSwitchMode", &Self::darkslayerSwitchMode),
			std::make_pair("mkQuicksilverSwitchMode", &Self::mkQuicksilverSwitchMode),
			std::make_pair("mkDoppelgangerSwitchMode", &Self::mkDoppelgangerSwitchMode),
			std::make_pair("mkDarkslayerSwitchMode", &Self::mkDarkslayerSwitchMode),
			std::make_pair("mouseSupport", &Self::mouseSupport),
			std::make_pair("mouseSensitivityLevel", &Self::mouseSensitivityLevel),
			std::make_pair("mouseInvertX", &Self::mouseInvertX),
			std::make_pair("mouseInvertY", &Self::mouseInvertY),
			std::make_pair("mouseAutoCenterVertical", &Self::mouseAutoCenterVertical),
			std::make_pair("mouseAcceleration", &Self::mouseAcceleration),
			std::make_pair("mouseSmoothingMs", &Self::mouseSmoothingMs)
		);
	}
};

// Same pattern as CrimsonConfig: three config variables serving different purposes:
//
// -- defaultCrimsonInput will retain our default values for all input configurations.
// -- queuedCrimsonInput will retain config information as shown in the GUI.
// -- activeCrimsonInput will be our main and most current config variable to be read in functions.
extern CrimsonInput defaultCrimsonInput;
extern CrimsonInput queuedCrimsonInput;
extern CrimsonInput activeCrimsonInput;

#pragma pack(pop)
#pragma optimize("", on) // Re-enable optimizations
