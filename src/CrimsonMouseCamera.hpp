#pragma once

struct CameraData;

namespace CrimsonMouseCamera {

void Update();

void OnFocusLost();

// Brackets the 1P orbit around UpdateCameraOrbit_sub_140057520, its result goes to EndOrbit.
bool BeginOrbit(CameraData& camera, int player);

void EndOrbit(CameraData& camera, bool active);

// Inside UpdateCameraOrbit_sub_140057520, once the mode has filled camcoords1 / camcoords1b.
void ApplyYaw(CameraData& camera);

} // namespace CrimsonMouseCamera