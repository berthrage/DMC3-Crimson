#pragma once

struct CameraData;

// Shared camera and panoramic camera in one module. Per tick from the event handler through
// CrimsonOnTick::MultiplayerCameraPositioningController, distance from CrimsonPatches::CameraDistanceController.
namespace CrimsonSharedCam {
void UpdateMultiplayerCameraMode();
void Update();
void Reset();
bool Wanted();
bool Active();
bool NeedsThirdPerson();
// True while this module owns distanceCam, including the ease back to the preset after a mode ends.
bool ApplyDistance(CameraData& cameraData);
// Panoramic only, same distance smoothing as ApplyDistance.
bool ApplyLockOnDistance(CameraData& cameraData);
}
