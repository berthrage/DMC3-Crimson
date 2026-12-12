#include "CrimsonMouseCamera.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>

#include "Core/Core.hpp"
#include "CrimsonInput.hpp"
#include "CrimsonMouse.hpp"
#include "DMC3Input.hpp"
#include "Global.hpp"
#include "Vars.hpp"

namespace CrimsonMouseCamera {

namespace {

// sCameraCtrlPtr, the camera control the current room is running.
constexpr uintptr_t CAMERA_CTRL_PTR_RVA = 0xC8FBD0;

// Player pool, [3] is the main actor of 1P.
constexpr uintptr_t PLAYER_POOL_RVA = 0xC90E28;

constexpr float SENSITIVITY[] = { 0.0007f, 0.0014f, 0.0028f, 0.0056f };
constexpr int SENSITIVITY_LEVELS = 4;

// tan(tilt) sizes the eye height in ComputeCameraPosition_sub_140057190, keep it off the pole.
constexpr float MAX_TILT = 1.2f;
constexpr int64_t RECENTER_DELAY_NS = 1000000000LL;
constexpr int64_t MAX_ORBIT_GAP_NS = 500000000LL;
constexpr float RECENTER_RATE = 3.0f;

std::atomic<bool> s_captured{ false };
std::atomic<bool> s_errorLogged{ false };

std::atomic<int> s_pendingX{ 0 };
std::atomic<int> s_pendingY{ 0 };
std::atomic<int64_t> s_lastMouseActivity{ 0 };
std::atomic<bool> s_validOrbit{ false };

CameraData* s_orbitCamera = nullptr;
float s_orbitTilt = 0.0f;
float s_pitch = 0.0f; // carried between orbits, the tilt the game wrote stays the base
float s_orbitSpeed = 0.0f;
bool s_pitchMoved = false;
bool s_forcedOrbit = false;
int64_t s_lastOrbitTime = 0;
int64_t s_idleSince = 0;

int64_t Now() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(
		std::chrono::steady_clock::now().time_since_epoch()).count();
}

void MarkMouseActivity() {
	const int64_t now = Now();
	int64_t previous = s_lastMouseActivity.load(std::memory_order_relaxed);
	while (previous < now && !s_lastMouseActivity.compare_exchange_weak(previous, now, std::memory_order_relaxed)) {
	}
}

float Sensitivity() {
	int level = GetRuntimeProfile(activeCrimsonInput).mouseSensitivity;
	if (level >= SENSITIVITY_LEVELS) {
		level = SENSITIVITY_LEVELS - 1;
	}
	return SENSITIVITY[level];
}

void ClearPending() {
	s_pendingX.store(0, std::memory_order_relaxed);
	s_pendingY.store(0, std::memory_order_relaxed);
}

int TakePendingX() {
	return s_pendingX.exchange(0, std::memory_order_acq_rel);
}

int TakePendingY() {
	return s_pendingY.exchange(0, std::memory_order_acq_rel);
}

void LogOnce(const char* what) {
	if (s_errorLogged.exchange(true, std::memory_order_relaxed)) {
		return;
	}
	Log("%s failed. %lu", what, GetLastError());
}

bool ClipToClient() {
	if (!appWindow) {
		return false;
	}

	RECT client = {};
	if (!GetClientRect(appWindow, &client)) {
		LogOnce("GetClientRect");
		return false;
	}
	if (client.right <= client.left || client.bottom <= client.top) {
		return false;
	}

	POINT topLeft = { client.left, client.top };
	POINT bottomRight = { client.right, client.bottom };
	if (!ClientToScreen(appWindow, &topLeft) || !ClientToScreen(appWindow, &bottomRight)) {
		LogOnce("ClientToScreen");
		return false;
	}

	const RECT clip = { topLeft.x, topLeft.y, bottomRight.x, bottomRight.y };
	if (!ClipCursor(&clip)) {
		LogOnce("ClipCursor");
		return false;
	}
	return true;
}

void ReleaseCapture(bool focusLost = false) {
	if (!s_captured.exchange(false, std::memory_order_relaxed)) {
		return;
	}
	if (!ClipCursor(nullptr)) {
		LogOnce("ClipCursor");
	}
	if (focusLost) {
		Windows_ToggleCursor(true);
	} else {
		ToggleCursor();
	}
}

void CaptureCursor() {
	if (!ClipToClient()) {
		return;
	}
	s_errorLogged.store(false, std::memory_order_relaxed);
	s_captured.store(true, std::memory_order_relaxed);
	Windows_ToggleCursor(false);
}

bool HasFixedCamera() {
	auto cameraCtrl = *reinterpret_cast<byte8***>(appBaseAddr + CAMERA_CTRL_PTR_RVA);
	if (!cameraCtrl) {
		return true; // nothing to read, leave the camera alone
	}
	auto& metadata = *reinterpret_cast<CameraControlMetadata*>(cameraCtrl);
	return metadata.fixedCameraAddr != 0;
}

} // namespace

void Update() {
	if (!CrimsonMouse::GameplayAllowed()) {
		s_validOrbit.store(false, std::memory_order_relaxed);
		MarkMouseActivity();
		ReleaseCapture();
		ClearPending();
		return;
	}

	if (!s_captured.load(std::memory_order_relaxed)) {
		s_validOrbit.store(false, std::memory_order_relaxed);
		MarkMouseActivity();
		ClearPending();
		CaptureCursor();
		return;
	}

	// The window can move or resize behind a borderless toggle, a clip that no longer holds means release.
	if (!ClipToClient()) {
		s_validOrbit.store(false, std::memory_order_relaxed);
		MarkMouseActivity();
		ReleaseCapture();
		return;
	}

	if (HasFixedCamera()) {
		s_validOrbit.store(false, std::memory_order_relaxed);
		MarkMouseActivity();
		ClearPending();
		return;
	}

	if (g_disableCameraRotation || g_weaponWheelCameraLock[0] || g_inGUIPause) {
		MarkMouseActivity();
	} else if (s_validOrbit.load(std::memory_order_relaxed) && (mouse.state.lX != 0 || mouse.state.lY != 0)) {
		MarkMouseActivity();
	}
	s_pendingX.fetch_add(static_cast<int>(mouse.state.lX), std::memory_order_relaxed);
	s_pendingY.fetch_add(static_cast<int>(mouse.state.lY), std::memory_order_relaxed);
}

void OnFocusLost() {
	s_validOrbit.store(false, std::memory_order_relaxed);
	MarkMouseActivity();
	ReleaseCapture(true);
	ClearPending();
}

bool BeginOrbit(CameraData& camera, int player) {
	if (player != 0) {
		return false;
	}

	if (!CrimsonMouse::GameplayAllowed()
		|| g_disableCameraRotation
		|| g_weaponWheelCameraLock[0]
		|| camera.holdUntilTargetMoves
		|| HasFixedCamera()) {
		s_validOrbit.store(false, std::memory_order_relaxed);
		s_lastOrbitTime = 0;
		s_orbitCamera = nullptr;
		ClearPending();
		return false;
	}

	if (s_orbitCamera && s_orbitCamera != &camera) {
		// The last orbit never closed, put its tilt back before this camera takes over.
		s_orbitCamera->tilt = s_orbitTilt;
	}
	if (s_orbitCamera != &camera) {
		s_orbitCamera = &camera;
		s_orbitTilt = camera.tilt;
	}

	const int dy = TakePendingY();
	s_pitchMoved = dy != 0;
	s_forcedOrbit = false;
	if (dy != 0) {
		float pitch = dy * Sensitivity();
		if (GetRuntimeProfile(activeCrimsonInput).mouseInvertY) {
			pitch = -pitch;
		}
		s_pitch += pitch;
	}

	if (GetRuntimeProfile(activeCrimsonInput).mouseAutoCenterVertical
		&& s_captured.load(std::memory_order_relaxed) && !g_inGUIPause) {
		const int64_t now = Now();
		const int64_t activity = s_lastMouseActivity.load(std::memory_order_relaxed);
		if (s_lastOrbitTime == 0 || now - s_lastOrbitTime > MAX_ORBIT_GAP_NS) {
			s_idleSince = now;
		} else {
			s_idleSince = (std::max)(s_idleSince, activity);
			const int64_t start = (std::max)(s_lastOrbitTime, s_idleSince + RECENTER_DELAY_NS);
			if (now > start && s_pitch != 0.0f) {
				const float dt = static_cast<float>(now - start) * 1.0e-9f;
				const float oldPitch = s_pitch;
				s_pitch *= std::exp(-RECENTER_RATE * dt);
				if (std::abs(s_pitch) < 0.00001f) {
					s_pitch = 0.0f;
				}
				s_pitchMoved = s_pitchMoved || s_pitch != oldPitch;
			}
		}
		s_lastOrbitTime = now;
		s_validOrbit.store(true, std::memory_order_relaxed);
	} else {
		s_lastOrbitTime = 0;
		s_validOrbit.store(false, std::memory_order_relaxed);
	}

	// The pitch rides on the tilt the game picked, so the tilt gets bounded and the offset takes what's left.
	if (s_pitch != 0.0f || s_pitchMoved) {
		const float tilt = (std::max)(-MAX_TILT, (std::min)(MAX_TILT, s_orbitTilt + s_pitch));
		s_pitch = tilt - s_orbitTilt;
		camera.tilt = tilt;
	}
	return true;
}

void EndOrbit(CameraData& camera, bool active) {
	if (!active || s_orbitCamera != &camera) {
		return;
	}

	if (s_forcedOrbit) {
		camera.orbitDirection = 0;
		camera.orbitSpeed = s_orbitSpeed;
		s_forcedOrbit = false;
	}
	camera.tilt = s_orbitTilt;
	s_orbitCamera = nullptr;
}

void ApplyYaw(CameraData& camera) {
	if (s_orbitCamera != &camera) {
		return;
	}

	const int dx = TakePendingX();
	if (dx != 0) {
		float yaw = dx * Sensitivity();
		if (!GetRuntimeProfile(activeCrimsonInput).mouseInvertX) {
			yaw = -yaw;
		}

		const float sinYaw = std::sin(yaw);
		const float cosYaw = std::cos(yaw);
		const float x = camera.camcoords1b.x - camera.camcoords1.x;
		const float z = camera.camcoords1b.z - camera.camcoords1.z;
		camera.camcoords1b.x = camera.camcoords1.x + x * cosYaw + z * sinYaw;
		camera.camcoords1b.z = camera.camcoords1.z + z * cosYaw - x * sinYaw;

		// HoldCameraDirection_sub_1401EAFE0 keeps the old yaw after a camera switch until the stick swings away, WASD never does, so drop it on 1P and the clone
		auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + PLAYER_POOL_RVA);
		if (pool_10222 && pool_10222[3]) {
			auto& actorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);
			actorData.cameraDirectionHold = 0.0f;
			if ((actorData.character == CHARACTER::DANTE || actorData.character == CHARACTER::VERGIL) && actorData.cloneActorBaseAddr) {
				reinterpret_cast<PlayerActorData*>(actorData.cloneActorBaseAddr)->cameraDirectionHold = 0.0f;
			}
		}
	}

	// Manual auto-adjust only writes the eye while an orbit is active.
	if ((dx != 0 || s_pitchMoved) && camera.orbitDirection == 0 && camera.recenterDirection == 0) {
		s_orbitSpeed = camera.orbitSpeed;
		camera.orbitSpeed = 0.0f;
		camera.orbitDirection = 1;
		s_forcedOrbit = true;
	}
}

} // namespace CrimsonMouseCamera