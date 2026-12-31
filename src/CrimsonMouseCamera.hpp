#pragma once

#include "Core/DataTypes.hpp"

struct CameraData;

namespace CrimsonMouseCamera {

// Shared by the camera settings, their config clamps and the sliders.
constexpr float MIN_ACCELERATION = 1.0f;
constexpr float MAX_ACCELERATION = 2.0f;
constexpr float MAX_SMOOTHING_MS = 100.0f;

// Mouse only. 0 Low, 5 High, 9 the old Highest, 10 a bit past it.
float SensitivityCurve(uint8 level, float low, float high, float highest);

// Radians per 60 Hz tick on the pad.
float PadTurnPerTick(uint8 level);

void Update();

void OnFocusLost();

// Brackets the 1P orbit around UpdateCameraOrbit_sub_140057520, its result goes to EndOrbit.
bool BeginOrbit(CameraData& camera, int player);

void EndOrbit(CameraData& camera, bool active);

// Non-consuming check for any camera input (mouse or right stick) on this player.
bool HasOrbitInput(int player);

void PitchEye(vec4& eye, const vec4& lookat, float delta);

// Inside UpdateCameraOrbit_sub_140057520, once the mode has filled camcoords1 / camcoords1b.
void ApplyYaw(CameraData& camera);

} // namespace CrimsonMouseCamera