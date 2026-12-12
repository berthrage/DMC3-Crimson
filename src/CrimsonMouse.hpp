#pragma once

#include "Core/Core.hpp"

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

void Update();

bool IsHeld(int button);

// From the XinputSomeUpdate detour, after the record's button bytes are written.
void InjectPadRecord(byte8* record);

}