#pragma once

#include "Core/Core.hpp"
#include "Xinput.h"

namespace CrimsonMouse {

// Order of CrimsonInput::MOUSE_BIND values, DIMOUSESTATE2's rgbButtons then the wheel.
enum {
	LEFT,
	RIGHT,
	MIDDLE,
	BACK,
	FORWARD,
	WHEEL_UP,
	WHEEL_DOWN,
	ACTION_COUNT,
};

bool GameplayAllowed();

// Raw device state, no suppression and no gate.
bool RawBindDown(uint32 bind);

void Update();

bool IsHeld(int button);

bool DoppelSwitchBindDown();

// From Hooked_XInputGetState, pad 0 only.
void NotePadState(const XINPUT_GAMEPAD& pad);

bool KeyboardLastUsed();

// True once after a press of that style's bind, the caller owns the switch.
bool ConsumeStyleBind(int style);

// From the XinputSomeUpdate detour, after the record's button bytes are written.
void InjectPadRecord(byte8* record);

}