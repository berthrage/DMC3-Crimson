#include "CrimsonMouse.hpp"

#include <atomic>
#include <chrono>
#include <cstdlib>

#include "CrimsonInput.hpp"
#include "CrimsonMouseMenu.hpp"
#include "DMC3Input.hpp"
#include "Global.hpp"
#include "Vars.hpp"

namespace CrimsonMouse {

bool RawBindDown(uint32 bind);

namespace {

// PadDeviceRecords_1405D9070, four 0x2C records. Only slot 0 takes mouse input.
constexpr uintptr_t PAD_DEVICE_RECORDS = 0x5D9070;

// The game's DirectInput keyboard, XinputSomeUpdate_sub_140041BC0 reads its own snapshot from it.
constexpr uintptr_t KEYBOARD_DEVICE = 0xC18B68;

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

// The pad merge reads its own keyboard snapshot, our state from Present is a frame late.
const byte8* ReadKeys(byte8* buf) {
	const auto device = *reinterpret_cast<IDirectInputDevice8A**>(appBaseAddr + KEYBOARD_DEVICE);
	if (device && device->GetDeviceState(sizeof(keyboard.state.keys), buf) == DI_OK) {
		return buf;
	}
	return keyboard.state.keys;
}


bool s_held[ACTION_COUNT] = {};
bool s_suppressed[5] = {};
bool s_armed = false;
int s_wheelRemainder = 0;
int s_wheelPending = 0;
int s_wheelRelease = 0;

std::atomic<bool> s_keyboardLastUsed{ true };
uint32 s_keyWas[256] = {};
bool s_buttonWas[5] = {};
bool s_padSeen = false;
XINPUT_GAMEPAD s_padPrev = {};

bool s_pauseArmed = false;
bool s_pauseHeld = false;

bool s_stylePending[NUM_STYLE_BINDS] = {};
std::chrono::steady_clock::time_point s_stylePendingAt[NUM_STYLE_BINDS] = {};
bool s_styleSlotWas[NUM_STYLE_BINDS][2] = {};

// An unread press goes stale, someone can hold the actor off the style switch for a while.
constexpr std::chrono::milliseconds STYLE_BIND_LIFETIME(150);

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

// Only fresh edges count, movement and held keys say nothing about the device in use.
void TrackLastDevice() {
	bool used = false;

	for (int i = 1; i < 256; i++) {
		const uint32 down = (keyboard.state.keys[i] & 0x80) ? 1u : 0u;
		if (down && !s_keyWas[i]) {
			used = true;
		}
		s_keyWas[i] = down;
	}

	for (int i = 0; i < 5; i++) {
		const bool down = mouse.state.rgbButtons[i] != 0;
		if (down && !s_buttonWas[i]) {
			used = true;
		}
		s_buttonWas[i] = down;
	}

	// Wheel deltas only exist on the frame they happened.
	if (mouse.state.lZ != 0) {
		used = true;
	}

	if (used) {
		s_keyboardLastUsed = true;
	}
}

bool IsMenuSlot(uint32 value, int action) {
	const CrimsonInput::BindPair& bind = GetRuntimeProfile(activeCrimsonInput).menuBinds[action];
	return value != 0 && (value == bind.slotA || value == bind.slotB);
}

// True when this bind shares a key with a menu action that's down, so the menu keeps it.
bool MenuBindOwns(const CrimsonInput::BindPair& bind, const byte8* keys) {
	const auto& menuBinds = GetRuntimeProfile(activeCrimsonInput).menuBinds;
	for (int action = 0; action < NUM_MENU_BINDS; action++) {
		if (action == CrimsonInput::MENU_BIND_PAUSE) {
			continue;
		}
		for (int slot = 0; slot < 2; slot++) {
			const uint32 value = (slot == 0) ? menuBinds[action].slotA : menuBinds[action].slotB;
			if (value == 0 || (value != bind.slotA && value != bind.slotB)) {
				continue;
			}
			if (CrimsonInput::IsKeyBind(value) ? (keys[value] & 0x80) != 0 : RawBindDown(value)) {
				return true;
			}
		}
	}
	return false;
}

// The ESC that closed a window is still down when the gate opens, so arming waits for a clean frame.
void UpdatePause(bool gated) {
	if (!gated) {
		s_pauseArmed = false;
		s_pauseHeld = false;
		return;
	}

	const CrimsonInput::BindPair& bind = GetRuntimeProfile(activeCrimsonInput).menuBinds[CrimsonInput::MENU_BIND_PAUSE];
	bool down = false;
	for (int slot = 0; slot < 2; slot++) {
		const uint32 value = (slot == 0) ? bind.slotA : bind.slotB;
		if (value == 0 || !RawBindDown(value)) {
			continue;
		}
		// Back closes the menu on its own, no pause on top of it.
		if (CrimsonMouseMenu::MenuActive() && IsMenuSlot(value, CrimsonInput::MENU_BIND_BACK)) {
			continue;
		}
		down = true;
	}

	if (!down) {
		s_pauseArmed = true;
		s_pauseHeld = false;
	} else {
		s_pauseHeld = s_pauseArmed;
	}
}

void UpdateStyleBinds(bool focused, bool mouseAllowed) {
	const bool gate = InGame()
		&& !InCutscene()
		&& !g_inGameCutscene
		&& focused
		&& !CrimsonMouseMenu::ImGuiMouseOpen()
		&& !CrimsonMouseMenu::MenuActive();
	const auto& profile = GetRuntimeProfile(activeCrimsonInput);

	for (int style = 0; style < NUM_STYLE_BINDS; style++) {
		if (!gate) {
			s_stylePending[style] = false;
		}

		const CrimsonInput::BindPair& bind = profile.styleBinds[style];
		for (int slot = 0; slot < 2; slot++) {
			const uint32 value = (slot == 0) ? bind.slotA : bind.slotB;
			bool down = false;
			bool fires = false;

			if (CrimsonInput::IsMouseBind(value)) {
				down = mouseAllowed && s_held[value - CrimsonInput::MOUSE_BIND];
				fires = down;
			} else if (CrimsonInput::IsKeyBind(value)) {
				// Read while gated too, a key held through the gate opening is no press.
				down = RawBindDown(value);
				fires = down && gate;
			}

			if (fires && !s_styleSlotWas[style][slot]) {
				s_stylePending[style] = true;
				s_stylePendingAt[style] = std::chrono::steady_clock::now();
			}
			s_styleSlotWas[style][slot] = down;
		}
	}
}

} // namespace

bool GameplayAllowed() {
	return InGame()
		&& !InCutscene()
		&& !g_inGameCutscene
		&& GetForegroundWindow() == appWindow
		&& !CrimsonMouseMenu::ImGuiMouseOpen()
		&& activeCrimsonInput.mouseSupport;
}

bool RawBindDown(uint32 bind) {
	if (CrimsonInput::IsKeyBind(bind)) {
		return (keyboard.state.keys[bind] & 0x80) != 0;
	}
	if (CrimsonInput::IsMouseBind(bind)) {
		const uint32 button = bind - CrimsonInput::MOUSE_BIND;
		return button < 5 && mouse.state.rgbButtons[button] != 0;
	}
	return false;
}

void NotePadState(const XINPUT_GAMEPAD& pad) {
	if (!s_padSeen) {
		s_padSeen = true;
		s_padPrev = pad;
		return;
	}

	auto outward = [](SHORT now, SHORT was) {
		return std::abs(static_cast<int>(now)) >= 16000 && std::abs(static_cast<int>(was)) < 16000;
	};

	const bool buttonEdge  = (pad.wButtons & ~s_padPrev.wButtons) != 0;
	const bool triggerEdge = (s_padPrev.bLeftTrigger < 30 && pad.bLeftTrigger >= 30)
		|| (s_padPrev.bRightTrigger < 30 && pad.bRightTrigger >= 30);
	const bool stickEdge = outward(pad.sThumbLX, s_padPrev.sThumbLX)
		|| outward(pad.sThumbLY, s_padPrev.sThumbLY)
		|| outward(pad.sThumbRX, s_padPrev.sThumbRX)
		|| outward(pad.sThumbRY, s_padPrev.sThumbRY);

	s_padPrev = pad;

	if (buttonEdge || triggerEdge || stickEdge) {
		s_keyboardLastUsed = false;
	}
}

bool KeyboardLastUsed() {
	return s_keyboardLastUsed.load();
}

void Update() {
	TrackLastDevice();

	const bool focused = (GetForegroundWindow() == appWindow);
	// Cutscenes are included so the Pause bind's START can skip them.
	UpdatePause((g_scene == SCENE::GAME || g_scene == SCENE::CUTSCENE) && focused && !CrimsonMouseMenu::ImGuiMouseOpen());

	if (!GameplayAllowed()) {
		ReleaseAll();
		UpdateStyleBinds(focused, false);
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

	UpdateStyleBinds(focused, true);
}

bool IsHeld(int button) {
	return button >= 0 && button < ACTION_COUNT && GameplayAllowed() && s_held[button];
}

bool DoppelSwitchBindDown() {
	if (!GameplayAllowed()) {
		return false;
	}
	const CrimsonInput::BindPair& bind = GetRuntimeProfile(activeCrimsonInput).doppelSwitchBind;
	for (int slot = 0; slot < 2; slot++) {
		const uint32 value = (slot == 0) ? bind.slotA : bind.slotB;
		if (CrimsonInput::IsKeyBind(value)) {
			if (RawBindDown(value)) {
				return true;
			}
		} else if (CrimsonInput::IsMouseBind(value) && IsHeld(static_cast<int>(value - CrimsonInput::MOUSE_BIND))) {
			return true;
		}
	}
	return false;
}

bool ConsumeStyleBind(int style) {
	if (style < 0 || style >= NUM_STYLE_BINDS || !s_stylePending[style]) {
		return false;
	}

	const bool fresh = (std::chrono::steady_clock::now() - s_stylePendingAt[style]) < STYLE_BIND_LIFETIME;
	s_stylePending[style] = false;
	return fresh;
}

void InjectPadRecord(byte8* record) {
	if (record != appBaseAddr + PAD_DEVICE_RECORDS) {
		return;
	}

	const bool mouseAllowed = GameplayAllowed();
	const auto& profile = GetRuntimeProfile(activeCrimsonInput);
	byte8 keyBuf[256];
	const byte8* keys = ReadKeys(keyBuf);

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

	if (CrimsonMouseMenu::MenuActive()) {
		// Menu binds win over the game action while a menu is up.
		for (int i = 0; i < NUM_KEYBINDS; i++) {
			const PadKeyEffect& effect = PAD_KEY_EFFECTS[i];
			if (effect.mask == 0 || !MenuBindOwns(profile.binds[i], keys)) {
				continue;
			}
			const uint16 bit = (effect.offset == 0x0A) ? effect.mask : static_cast<uint16>(effect.mask) << 8;
			buttonMask &= ~bit;
			record[effect.offset] = static_cast<byte8>(record[effect.offset] | effect.mask);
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

	// START, active low, the same bit the pad merge writes. Co-op revive reads it back out of the record.
	if (s_pauseHeld) {
		record[0x0A] = static_cast<byte8>(record[0x0A] & ~0x08);
	}
}

} // namespace CrimsonMouse