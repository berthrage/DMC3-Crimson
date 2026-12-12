#include "CrimsonMouse.hpp"

#include "CrimsonInput.hpp"
#include "CrimsonMouseMenu.hpp"
#include "DMC3Input.hpp"
#include "Global.hpp"
#include "Vars.hpp"

namespace CrimsonMouse {

namespace {

// PadDeviceRecords_1405D9070, four 0x2C records. Only slot 0 takes mouse input.
constexpr uintptr_t PAD_DEVICE_RECORDS = 0x5D9070;

// XinputSomeUpdate_sub_140041BC0's mapping for the extra slots. mask == 0 is a stick byte, value is 0x00 negative / 0xFF positive.
struct PadKeyEffect {
	byte8 offset;
	byte8 mask;
	byte8 value;
};

constexpr PadKeyEffect PAD_KEY_EFFECTS[NUM_KEYBINDS] = {
	{ 0x0A, 0x01, 0x00 }, // TAUNT
	{ 0x0B, 0x04, 0x00 }, // DEVIL TRIGGER
	{ 0x0A, 0x02, 0x00 }, // CHANGE TARGET
	{ 0x0A, 0x10, 0x00 }, // DPAD UP
	{ 0x0A, 0x20, 0x00 }, // DPAD RIGHT
	{ 0x0A, 0x40, 0x00 }, // DPAD DOWN
	{ 0x0A, 0x80, 0x00 }, // DPAD LEFT
	{ 0x0A, 0x08, 0x00 }, // START
	{ 0x0B, 0x08, 0x00 }, // LOCK ON
	{ 0x0A, 0x04, 0x00 }, // DEFAULT CAMERA
	{ 0x0B, 0x10, 0x00 }, // MELEE
	{ 0x0B, 0x20, 0x00 }, // STYLE
	{ 0x0B, 0x40, 0x00 }, // JUMP
	{ 0x0B, 0x80, 0x00 }, // SHOOT
	{ 0x0F, 0x00, 0x00 }, // LEFT ANALOG UP
	{ 0x0E, 0x00, 0xFF }, // LEFT ANALOG RIGHT
	{ 0x0F, 0x00, 0xFF }, // LEFT ANALOG DOWN
	{ 0x0E, 0x00, 0x00 }, // LEFT ANALOG LEFT
	{ 0x0D, 0x00, 0x00 }, // RIGHT ANALOG UP
	{ 0x0C, 0x00, 0xFF }, // RIGHT ANALOG RIGHT
	{ 0x0D, 0x00, 0xFF }, // RIGHT ANALOG DOWN
	{ 0x0C, 0x00, 0x00 }, // RIGHT ANALOG LEFT
	{ 0x0B, 0x01, 0x00 }, // CHANGE GUN
	{ 0x0B, 0x02, 0x00 }, // CHANGE DEVIL ARM
};

constexpr byte8 STICK_OFFSETS[4] = { 0x0E, 0x0F, 0x0C, 0x0D };

int StickSlot(byte8 offset) {
	return (offset == 0x0E) ? 0 : (offset == 0x0F) ? 1 : (offset == 0x0C) ? 2 : 3;
}


bool s_held[ACTION_COUNT] = {};
bool s_suppressed[5] = {};
bool s_armed = false;
int s_wheelRemainder = 0;
int s_wheelPending = 0;
int s_wheelRelease = 0;

void ReleaseAll() {
	for (int i = 0; i < ACTION_COUNT; i++) {
		s_held[i] = false;
	}
	for (int i = 0; i < 5; i++) {
		s_suppressed[i] = false;
	}
	s_armed = false;
	s_wheelRemainder = 0;
	s_wheelPending = 0;
	s_wheelRelease = 0;
}

} // namespace

bool GameplayAllowed() {
	return InGame()
		&& !InCutscene()
		&& !g_inGameCutscene
		&& GetForegroundWindow() == appWindow
		&& !CrimsonMouseMenu::ImGuiMouseOpen()
		&& GetRuntimeProfile(activeCrimsonInput).mouseSupport;
}

void Update() {
	if (!GameplayAllowed()) {
		ReleaseAll();
		return;
	}

	// A button already down when the gate opens waits for a release, so a menu click or refocus can't fire into gameplay.
	const bool entered = !s_armed;
	s_armed = true;

	for (int i = 0; i < 5; i++) {
		const bool down = mouse.state.rgbButtons[i] != 0;
		if (!down) {
			s_suppressed[i] = false;
		} else if (entered) {
			s_suppressed[i] = true;
		}
		s_held[i] = down && !s_suppressed[i];
	}

	s_held[WHEEL_UP] = false;
	s_held[WHEEL_DOWN] = false;

	if (!entered) {
		s_wheelRemainder += mouse.state.lZ;
	}
	const int notches = s_wheelRemainder / WHEEL_DELTA;
	if (notches != 0) {
		s_wheelRemainder -= notches * WHEEL_DELTA;
		s_wheelPending += notches;
	}

	// One notch per frame with the frame in between released, or the game never sees a fresh edge.
	if (s_wheelRelease > 0) {
		--s_wheelRelease;
	} else if (s_wheelPending != 0) {
		const bool up = s_wheelPending > 0;
		s_wheelPending += (up) ? -1 : 1;
		s_held[(up) ? WHEEL_UP : WHEEL_DOWN] = true;
		s_wheelRelease = 1;
	}
}

bool IsHeld(int button) {
	return button >= 0 && button < ACTION_COUNT && GameplayAllowed() && s_held[button];
}

void InjectPadRecord(byte8* record) {
	if (record != appBaseAddr + PAD_DEVICE_RECORDS) {
		return;
	}

	const bool mouseAllowed = GameplayAllowed();
	const auto& profile = GetRuntimeProfile(activeCrimsonInput);
	const auto& keys = keyboard.state.keys;

	uint16 buttonMask = 0;
	int stickValue[4] = { -1, -1, -1, -1 }; // -1 = keep the byte the merge wrote

	for (int i = 0; i < NUM_KEYBINDS; i++) {
		const CrimsonInput::BindPair& bind = profile.binds[i];
		const uint32 primary = CrimsonInput::PrimaryKey(bind);
		bool pressed = false;

		for (int slot = 0; slot < 2; slot++) {
			const uint32 value = (slot == 0) ? bind.slotA : bind.slotB;
			// The game's own table already covers the primary key.
			if (value == 0 || value == primary) {
				continue;
			}
			if (CrimsonInput::IsKeyBind(value)) {
				pressed = pressed || (keys[value] & 0x80) != 0;
			} else if (CrimsonInput::IsMouseBind(value) && mouseAllowed) {
				pressed = pressed || s_held[value - CrimsonInput::MOUSE_BIND];
			}
		}
		if (!pressed) {
			continue;
		}

		const PadKeyEffect& effect = PAD_KEY_EFFECTS[i];
		if (effect.mask != 0) {
			buttonMask |= (effect.offset == 0x0A) ? effect.mask : static_cast<uint16>(effect.mask) << 8;
		} else {
			// Negative wins when both directions are held, same as the game.
			const int stick = StickSlot(effect.offset);
			if (effect.value == 0x00 || stickValue[stick] < 0) {
				stickValue[stick] = effect.value;
			}
		}
	}

	for (int i = 0; i < 4; i++) {
		if (stickValue[i] >= 0) {
			record[STICK_OFFSETS[i]] = static_cast<byte8>(stickValue[i]);
		}
	}

	// Both button bytes are active low.
	record[0x0A] = static_cast<byte8>(record[0x0A] & ~(buttonMask & 0xFF));
	record[0x0B] = static_cast<byte8>(record[0x0B] & ~(buttonMask >> 8));
}

} // namespace CrimsonMouse