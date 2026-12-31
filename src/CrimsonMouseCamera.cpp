#include "CrimsonMouseCamera.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>

#include "Core/Core.hpp"
#include "Config.hpp"
#include "CrimsonConfig.hpp"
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

constexpr float PAD_PITCH_RATE_SCALE = 0.6f;
// Counts/s where acceleration leaves the speed alone.
constexpr float MOUSE_ACCELERATION_REF_SPEED = 1000.0f;
constexpr float STICK_DEADZONE = 24.0f;
constexpr float STICK_MAX_RADIUS = 127.0f;
constexpr float TWO_PI = 6.2831853f;

// tan(tilt) sizes the eye height in ComputeCameraPosition_sub_140057190, keep it off the pole.
constexpr float MAX_TILT = 1.2f;
constexpr int64_t RECENTER_DELAY_NS = 1000000000LL;
constexpr int64_t MAX_ORBIT_GAP_NS = 500000000LL;
constexpr float RECENTER_RATE = 3.0f;

std::atomic<bool> s_captured{ false };
std::atomic<bool> s_errorLogged{ false };
std::atomic<bool> s_smoothingReset{ false };

std::atomic<int> s_pendingX{ 0 };
std::atomic<int> s_pendingY{ 0 };
std::atomic<int64_t> s_lastMouseActivity{ 0 };
std::atomic<bool> s_validOrbit{ false };

CameraData* s_orbitCamera = nullptr;
CameraData* s_mouseFilterCamera = nullptr;
CameraData* s_padFilterCamera[PLAYER_COUNT] = {};
float s_orbitTilt = 0.0f;
float s_pitch[PLAYER_COUNT] = {}; // carried between orbits, the tilt the game wrote stays the base
float s_mouseYawResidual = 0.0f;
float s_mousePitchResidual = 0.0f;
float s_padFilterRight[PLAYER_COUNT] = {};
float s_padFilterDown[PLAYER_COUNT] = {};
float s_orbitSpeed = 0.0f;
float s_mouseYaw = 0.0f;
int64_t s_lastMouseSampleTime = 0;
bool s_pitchMoved = false;
bool s_mousePitchOwned = false;
bool s_forcedOrbit = false;
int s_orbitPlayer = 0;
bool s_mouseOrbit = false;
bool s_padOrbit = false;
float s_padPitchPending[PLAYER_COUNT] = {};
int64_t s_lastPadTime[PLAYER_COUNT] = {};
int64_t s_lastPadActivity[PLAYER_COUNT] = {};
int64_t s_padLastOrbitTime[PLAYER_COUNT] = {};
int64_t s_padIdleSince[PLAYER_COUNT] = {};
int64_t s_lastOrbitTime = 0;
int64_t s_idleSince = 0;

// Pulls the pitch back to the game's tilt once the input has been idle for RECENTER_DELAY_NS.
void AutoCenterPitch(int player, int64_t now, int64_t activity, bool owned, int64_t& lastOrbitTime, int64_t& idleSince) {
	if (lastOrbitTime == 0 || now - lastOrbitTime > MAX_ORBIT_GAP_NS) {
		idleSince = now;
	} else {
		idleSince = (std::max)(idleSince, activity);
		const int64_t start = (std::max)(lastOrbitTime, idleSince + RECENTER_DELAY_NS);
		if (owned && now > start && s_pitch[player] != 0.0f) {
			const float dt = static_cast<float>(now - start) * 1.0e-9f;
			const float oldPitch = s_pitch[player];
			s_pitch[player] *= std::exp(-RECENTER_RATE * dt);
			if (std::abs(s_pitch[player]) < 0.00001f) {
				s_pitch[player] = 0.0f;
			}
			s_pitchMoved = s_pitchMoved || s_pitch[player] != oldPitch;
		}
	}
	lastOrbitTime = now;
}

} // namespace

// Tilt only moves the target and the game eases the eye toward it, so swing the eye itself by the same delta.
void PitchEye(vec4& eye, const vec4& lookat, float delta) {
	const float x = eye.x - lookat.x;
	const float y = eye.y - lookat.y;
	const float z = eye.z - lookat.z;
	const float horizontal = std::sqrt(x * x + z * z);
	if (delta == 0.0f || horizontal < 0.001f) {
		return;
	}
	const float distance = std::sqrt(horizontal * horizontal + y * y);
	const float elevation = (std::max)(-MAX_TILT, (std::min)(MAX_TILT, std::atan2(y, horizontal) + delta));
	const float scale = distance * std::cos(elevation) / horizontal;
	eye.x = lookat.x + x * scale;
	eye.y = lookat.y + distance * std::sin(elevation);
	eye.z = lookat.z + z * scale;
}

namespace {

float ClampPitchDelta(float base, float delta) {
	const float from = (std::max)(-MAX_TILT, (std::min)(MAX_TILT, base));
	return (std::max)(-MAX_TILT, (std::min)(MAX_TILT, base + delta)) - from;
}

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

void ResetMouseSmoothing() {
	s_mouseYawResidual = 0.0f;
	s_mousePitchResidual = 0.0f;
}

// Render thread owns the filter state, Update/OnFocusLost only raise this.
void InvalidateSmoothing() {
	s_smoothingReset.store(true, std::memory_order_relaxed);
}

// Exponential release, tau in seconds, the rest waits for the next orbit update.
float ReleaseSmoothedAngle(float& residual, float angle, float dt, float smoothingMs) {
	if (smoothingMs <= 0.0f || dt <= 0.0f) {
		residual = 0.0f;
		return angle;
	}
	residual += angle;
	const float alpha = -std::expm1(-dt / (smoothingMs * 0.001f));
	float released = residual * alpha;
	residual -= released;
	if (std::abs(residual) < 0.00001f) {
		released += residual;
		residual = 0.0f;
	}
	return released;
}

// Exact exponential average over the tick, so a slow split view isn't any faster than a fast one.
float SmoothStickAxis(float& state, float raw, float dt, float tau) {
	const float decay = std::exp(-dt / tau);
	const float alpha = -std::expm1(-dt / tau);
	const float average = raw + (state - raw) * (tau / dt) * alpha;
	state = raw + (state - raw) * decay;
	if (std::abs(state - raw) < 0.0001f) {
		state = raw;
	}
	if (raw == 0.0f && std::abs(state) < 0.0001f) {
		state = 0.0f;
		return 0.0f;
	}
	return average;
}

float Sensitivity() {
	return SensitivityCurve(activeCrimsonInput.mouseSensitivityLevel, 0.0007f, 0.0028f, 0.0056f);
}

float MouseAcceleration() {
	const float acceleration = activeCrimsonInput.mouseAcceleration;
	return (std::max)(MIN_ACCELERATION, (std::min)(MAX_ACCELERATION, acceleration));
}

float MouseSmoothingMs() {
	const float smoothing = activeCrimsonInput.mouseSmoothingMs;
	return (std::max)(0.0f, (std::min)(MAX_SMOOTHING_MS, smoothing));
}

uint8 OrbitMode(int player) {
	return player == 0 ? activeCrimsonConfig.Camera.orbitMode : activeCrimsonInput.cameraOrbitMode[player];
}

uint8 CameraSensitivityLevel(int player) {
	return player == 0 ? activeCrimsonConfig.Camera.sensitivityLevel : activeCrimsonInput.cameraSensitivityLevel[player];
}

bool CameraInvertX(int player) {
	return player == 0 ? activeCrimsonConfig.Camera.invertX : activeCrimsonInput.cameraInvertX[player];
}

bool CameraInvertY(int player) {
	return player == 0 ? activeCrimsonConfig.Camera.invertY : activeCrimsonInput.cameraInvertY[player];
}

bool CameraAutoCenterVertical(int player) {
	return player == 0 ? activeCrimsonConfig.Camera.autoCenterVertical : activeCrimsonInput.cameraAutoCenterVertical[player];
}

float CameraAcceleration(int player) {
	const float acceleration = player == 0 ? activeCrimsonConfig.Camera.acceleration : activeCrimsonInput.cameraAcceleration[player];
	return (std::max)(MIN_ACCELERATION, (std::min)(MAX_ACCELERATION, acceleration));
}

float CameraSmoothingMs(int player) {
	const float smoothing = player == 0 ? activeCrimsonConfig.Camera.smoothingMs : activeCrimsonInput.cameraSmoothingMs[player];
	return (std::max)(0.0f, (std::min)(MAX_SMOOTHING_MS, smoothing));
}

bool SharedCamera() {
	return g_multiplayerCameraMode == MULTIPLAYERCAMERA::SHARED_CAM
		&& activeConfig.Actor.enable && activeConfig.Actor.playerCount >= 2;
}

// Stick angle 0 is straight down, 0x4000 right, 0x8000 up. The shared camera takes the pad pushing hardest.
bool ReadRightStick(float& right, float& down, bool& available) {
	int pad = 0;
	available = true;
	if (SharedCamera()) {
		const int pads = (std::min)(static_cast<int>(activeConfig.Actor.playerCount), static_cast<int>(PLAYER_COUNT));
		int bestRadius = -1;
		for (int i = 0; i < pads; ++i) {
			if (g_weaponWheelCameraLock[i]) {
				continue;
			}
			const int radius = GetGamepad(i).rightStickRadius;
			if (radius > bestRadius) {
				bestRadius = radius;
				pad = i;
			}
		}
		if (bestRadius < 0) {
			available = false;
			return false;
		}
	}

	const ENGINE_GAMEPAD& gamepad = GetGamepad(pad);
	const float radius = static_cast<float>(gamepad.rightStickRadius);
	if (radius <= STICK_DEADZONE) {
		return false;
	}

	const float angle = static_cast<float>(static_cast<uint16>(gamepad.rightStickPosition)) * (TWO_PI / 65536.0f);
	float magnitude = (std::min)(1.0f, (radius - STICK_DEADZONE) / (STICK_MAX_RADIUS - STICK_DEADZONE));
	right = std::sin(angle) * magnitude;
	down = std::cos(angle) * magnitude;
	return true;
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

// Shared with HasOrbitInput so the pre-orbit checks ask the same gates as BeginOrbit.
bool MouseOrbitAvailable(int player) {
	return player == 0
		&& CrimsonMouse::GameplayAllowed()
		&& !HasFixedCamera();
}

bool PadOrbitAvailable(int player) {
	return OrbitMode(player) == ORBITMODE::FULL_ORBIT
		&& !g_inGameCutscene
		&& !g_inGUIPause
		&& !HasFixedCamera();
}

bool CameraRotationLocked() {
	return g_disableCameraRotation || g_weaponWheelCameraLock[0];
}

bool PadOrbitUnlocked(int player) {
	return (SharedCamera() || !g_weaponWheelCameraLock[player])
		&& !(player == 0 && g_disableCameraRotation);
}

} // namespace

float SensitivityCurve(uint8 level, float low, float high, float highest) {
	if (level > 10) {
		level = 10;
	}
	// Past 5 the same step keeps going, 10 lands a quarter step past 9.
	if (level <= 5) {
		return low + (high - low) * (static_cast<float>(level) / 5.0f);
	}
	return high + (highest - high) * (static_cast<float>(level - 5) / 4.0f);
}

float PadTurnPerTick(uint8 level) {
	// Keep the old Low/Medium/High speeds at 0-2.
	if (level <= 2) {
		return 0.0174533f * (static_cast<float>(level) + 1.0f);
	}
	constexpr float high = 0.0523599f;
	constexpr float midpoint = 0.1f;
	const uint8 clampedLevel = (std::min)(level, uint8{ 10 });
	return high + (midpoint - high) * (static_cast<float>(clampedLevel - 2) / 3.0f);
}

void Update() {
	if (!CrimsonMouse::GameplayAllowed()) {
		s_validOrbit.store(false, std::memory_order_relaxed);
		MarkMouseActivity();
		ReleaseCapture();
		ClearPending();
		InvalidateSmoothing();
		return;
	}

	if (!s_captured.load(std::memory_order_relaxed)) {
		s_validOrbit.store(false, std::memory_order_relaxed);
		MarkMouseActivity();
		ClearPending();
		InvalidateSmoothing();
		CaptureCursor();
		return;
	}

	// The window can move or resize behind a borderless toggle, a clip that no longer holds means release.
	if (!ClipToClient()) {
		s_validOrbit.store(false, std::memory_order_relaxed);
		MarkMouseActivity();
		ReleaseCapture();
		InvalidateSmoothing();
		return;
	}

	if (HasFixedCamera()) {
		s_validOrbit.store(false, std::memory_order_relaxed);
		MarkMouseActivity();
		ClearPending();
		InvalidateSmoothing();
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
	InvalidateSmoothing();
}

// Non-consuming, reads the same inputs the orbit does so the room entry hold can tell when to let go.
bool HasOrbitInput(int player) {
	if (player < 0 || player >= PLAYER_COUNT) {
		return false;
	}

	if (MouseOrbitAvailable(player)
		&& !CameraRotationLocked()
		&& !g_inGUIPause
		&& s_captured.load(std::memory_order_relaxed)
		&& (s_pendingX.load(std::memory_order_relaxed) != 0 || s_pendingY.load(std::memory_order_relaxed) != 0)) {
		return true;
	}

	if (PadOrbitAvailable(player) && PadOrbitUnlocked(player)) {
		float right = 0.0f;
		float down = 0.0f;
		bool available = false;
		if (ReadRightStick(right, down, available)) {
			return true;
		}
	}

	// Ordinary orbit, pad 0 only: native horizontal stick bits and the default camera bind.
	if (player == 0
		&& InGame()
		&& !InCutscene()
		&& !g_inGameCutscene
		&& !g_inGUIPause
		&& !CameraRotationLocked()
		&& !HasFixedCamera()) {
		const auto& pad = GetGamepad(0);
		if ((pad.buttons[0] & GetBinding(BINDING::DEFAULT_CAMERA)) != 0
			|| (OrbitMode(0) != ORBITMODE::FULL_ORBIT && (pad.rightStickDirection[0] & 0xA000) != 0)) {
			return true;
		}
	}

	return false;
}

bool BeginOrbit(CameraData& camera, int player) {
	if (player < 0 || player >= PLAYER_COUNT) {
		return false;
	}

	if (player == 0 && s_smoothingReset.exchange(false, std::memory_order_relaxed)) {
		ResetMouseSmoothing();
	}

	const bool mouseOrbitAvailable = MouseOrbitAvailable(player)
		&& !camera.holdUntilTargetMoves;
	s_mouseOrbit = mouseOrbitAvailable && !CameraRotationLocked();
	if (!s_mouseOrbit) {
		s_validOrbit.store(false, std::memory_order_relaxed);
		s_lastOrbitTime = 0;
		s_mouseYaw = 0.0f;
		if (player == 0) {
			s_lastMouseSampleTime = 0;
			s_mouseFilterCamera = nullptr;
			ResetMouseSmoothing();
		}
		ClearPending();
	}

	const bool padOrbitAvailable = PadOrbitAvailable(player)
		&& !camera.holdUntilTargetMoves;
	s_padOrbit = padOrbitAvailable && PadOrbitUnlocked(player);
	if (!s_padOrbit) {
		s_padPitchPending[player] = 0.0f;
		s_padFilterRight[player] = 0.0f;
		s_padFilterDown[player] = 0.0f;
		s_padFilterCamera[player] = nullptr;
		s_lastPadTime[player] = 0;
		s_padLastOrbitTime[player] = 0;
	} else if (s_padFilterCamera[player] != &camera) {
		s_padFilterCamera[player] = &camera;
		s_padFilterRight[player] = 0.0f;
		s_padFilterDown[player] = 0.0f;
	}

	const bool wheelLocked = g_weaponWheelCameraLock[player] || (player == 0 && g_disableCameraRotation);
	if (!s_mouseOrbit && !s_padOrbit && !(wheelLocked && (mouseOrbitAvailable || padOrbitAvailable))) {
		if (s_orbitCamera && s_orbitCamera != &camera) {
			s_orbitCamera->tilt = s_orbitTilt;
		}
		s_orbitCamera = nullptr;
		return false;
	}

	s_orbitPlayer = player;

	if (s_orbitCamera && s_orbitCamera != &camera) {
		// The last orbit never closed, put its tilt back before this camera takes over.
		s_orbitCamera->tilt = s_orbitTilt;
	}
	if (s_orbitCamera != &camera) {
		s_orbitCamera = &camera;
		s_orbitTilt = camera.tilt;
	}

	int dx = 0;
	int dy = 0;
	float gain = 1.0f;
	float mousePitch = 0.0f;
	float smoothingDt = 0.0f;
	if (s_mouseOrbit) {
		if (s_mouseFilterCamera != &camera) {
			s_mouseFilterCamera = &camera;
			ResetMouseSmoothing();
		}
		dx = TakePendingX();
		dy = TakePendingY();
		s_mouseYaw = 0.0f;

		// Both axes share one gain, so it is sized from how fast the mouse moved in counts/s.
		const int64_t sampleTime = Now();
		float dt = 0.0f;
		if (s_lastMouseSampleTime != 0) {
			const int64_t elapsed = sampleTime - s_lastMouseSampleTime;
			const float elapsedSeconds = static_cast<float>(elapsed) * 1.0e-9f;
			// Same clamp as before, a long gap must not change the acceleration curve's gain.
			dt = (std::max)(0.001f, (std::min)(0.1f, elapsedSeconds));
			if (elapsed > MAX_ORBIT_GAP_NS) {
				ResetMouseSmoothing();
			} else if (elapsed > 0) {
				smoothingDt = elapsedSeconds;
			}
		}
		s_lastMouseSampleTime = sampleTime;
		if (dt > 0.0f && (dx != 0 || dy != 0)) {
			const float acceleration = MouseAcceleration();
			if (acceleration > 1.0f) {
				const float speed = std::sqrt(static_cast<float>(dx) * dx + static_cast<float>(dy) * dy) / dt;
				gain = (std::max)(0.1f, (std::min)(4.0f, std::pow(speed / MOUSE_ACCELERATION_REF_SPEED, acceleration - 1.0f)));
			}
		}

		float mouseYaw = 0.0f;
		if (dx != 0) {
			mouseYaw = static_cast<float>(dx) * Sensitivity() * gain;
			if (!activeCrimsonInput.mouseInvertX) {
				mouseYaw = -mouseYaw;
			}
		}
		if (dy != 0) {
			mousePitch = static_cast<float>(dy) * Sensitivity() * gain;
			if (activeCrimsonInput.mouseInvertY) {
				mousePitch = -mousePitch;
			}
		}

		const float smoothingMs = MouseSmoothingMs();
		s_mouseYaw = ReleaseSmoothedAngle(s_mouseYawResidual, mouseYaw, smoothingDt, smoothingMs);
		mousePitch = ReleaseSmoothedAngle(s_mousePitchResidual, mousePitch, smoothingDt, smoothingMs);
	}
	const float padPitch = s_padPitchPending[player];
	s_padPitchPending[player] = 0.0f;
	s_pitchMoved = dy != 0 || padPitch != 0.0f || mousePitch != 0.0f;
	s_forcedOrbit = false;
	if (mousePitch != 0.0f) {
		const float pitch = ClampPitchDelta(s_orbitTilt + s_pitch[0], mousePitch);
		s_pitch[0] += pitch;
		PitchEye(camera.data[0], camera.data[1], pitch);
		s_mousePitchOwned = true;
	}
	s_pitch[player] += padPitch;
	if (player == 0 && padPitch != 0.0f) {
		s_mousePitchOwned = false;
	}

	const int64_t now = Now();
	if (s_mouseOrbit && activeCrimsonInput.mouseAutoCenterVertical
		&& s_captured.load(std::memory_order_relaxed) && !g_inGUIPause) {
		int64_t activity = s_lastMouseActivity.load(std::memory_order_relaxed);
		// The tail counts as activity so recentering doesn't fight a pitch we're still applying.
		if (dy != 0 || mousePitch != 0.0f) {
			activity = (std::max)(activity, now);
		}
		// Stick and mouse share s_pitch[0], so auto-center only gets to pull down the mouse's own pitch
		AutoCenterPitch(0, now, activity, s_mousePitchOwned, s_lastOrbitTime, s_idleSince);
		s_validOrbit.store(true, std::memory_order_relaxed);
	} else {
		s_lastOrbitTime = 0;
		s_validOrbit.store(false, std::memory_order_relaxed);
	}

	// 1P's pitch is the pad's only while the stick moved it last.
	if (s_padOrbit && CameraAutoCenterVertical(player) && !g_inGUIPause) {
		int64_t activity = s_lastPadActivity[player];
		if (padPitch != 0.0f) {
			activity = (std::max)(activity, now);
		}
		AutoCenterPitch(player, now, activity, player != 0 || !s_mousePitchOwned, s_padLastOrbitTime[player], s_padIdleSince[player]);
	} else {
		s_padLastOrbitTime[player] = 0;
	}

	// The pitch rides on the tilt the game picked, so the tilt gets bounded and the offset takes what's left.
	if (s_pitch[player] != 0.0f || s_pitchMoved) {
		const float tilt = (std::max)(-MAX_TILT, (std::min)(MAX_TILT, s_orbitTilt + s_pitch[player]));
		s_pitch[player] = tilt - s_orbitTilt;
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
	s_mouseOrbit = false;
	s_padOrbit = false;
}

void ApplyYaw(CameraData& camera) {
	if (s_orbitCamera != &camera) {
		return;
	}

	float yaw = 0.0f;
	bool pitched = false;
	if (s_mouseOrbit && s_mouseYaw != 0.0f) {
		yaw += s_mouseYaw;
	}
	s_mouseYaw = 0.0f;

	if (s_padOrbit) {
		// The right stick bits queued the game's own orbit by now, clear it so the stick doesn't turn twice.
		if (camera.recenterDirection == 0) {
			camera.orbitDirection = 0;
			camera.orbitSpeed = 0.0f;
		}

		// Time based, a splitscreen view only gets an orbit update every N ticks.
		const int player = s_orbitPlayer;
		const int64_t now = Now();
		float dt = 0.0f;
		if (s_lastPadTime[player] != 0 && now - s_lastPadTime[player] <= MAX_ORBIT_GAP_NS) {
			dt = (std::min)(0.1f, static_cast<float>(now - s_lastPadTime[player]) * 1.0e-9f);
		}
		s_lastPadTime[player] = now;

		float right = 0.0f;
		float down = 0.0f;
		bool stickAvailable = false;
		if (ReadRightStick(right, down, stickAvailable)) {
			// Acceleration eases the start of a stick push, full tilt stays full speed.
			const float m = std::sqrt(right * right + down * down);
			if (m > 0.0f) {
				const float k = std::pow((std::min)(m, 1.0f), CameraAcceleration(player) - 1.0f);
				right *= k;
				down *= k;
			}
			s_lastPadActivity[player] = now;
		}

		// The game's recenter shouldn't get a stale stick tail, current input still goes straight through.
		const bool recentering = camera.recenterDirection != 0;
		const float smoothingMs = CameraSmoothingMs(player);
		if (!stickAvailable) {
			s_padFilterRight[player] = 0.0f;
			s_padFilterDown[player] = 0.0f;
			right = 0.0f;
			down = 0.0f;
		} else if (recentering) {
			s_padFilterRight[player] = 0.0f;
			s_padFilterDown[player] = 0.0f;
		} else if (smoothingMs > 0.0f && dt > 0.0f) {
			const float tau = smoothingMs * 0.001f;
			right = SmoothStickAxis(s_padFilterRight[player], right, dt, tau);
			down = SmoothStickAxis(s_padFilterDown[player], down, dt, tau);
		} else {
			s_padFilterRight[player] = right;
			s_padFilterDown[player] = down;
		}

		if (dt > 0.0f && (right != 0.0f || down != 0.0f)) {
			const float rate = PadTurnPerTick(CameraSensitivityLevel(player)) * 60.0f;
			float padYaw = right * rate * dt;
			if (CameraInvertX(player)) {
				padYaw = -padYaw;
			}
			yaw += padYaw;

			float padPitch = down * rate * PAD_PITCH_RATE_SCALE * dt;
			if (CameraInvertY(player)) {
				padPitch = -padPitch;
			}
			padPitch = ClampPitchDelta(camera.tilt + s_padPitchPending[player], padPitch);
			s_padPitchPending[player] += padPitch;
			PitchEye(camera.camcoords1b, camera.camcoords1, padPitch);
			pitched = padPitch != 0.0f;
		}
	}

	if (yaw != 0.0f) {
		const float sinYaw = std::sin(yaw);
		const float cosYaw = std::cos(yaw);
		const float x = camera.camcoords1b.x - camera.camcoords1.x;
		const float z = camera.camcoords1b.z - camera.camcoords1.z;
		camera.camcoords1b.x = camera.camcoords1.x + x * cosYaw + z * sinYaw;
		camera.camcoords1b.z = camera.camcoords1.z + z * cosYaw - x * sinYaw;

		// HoldCameraDirection_sub_1401EAFE0 keeps the old yaw after a camera switch until the stick swings away, WASD never does, so drop it on the camera's player and the clone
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
	if ((yaw != 0.0f || s_pitchMoved || pitched) && camera.orbitDirection == 0 && camera.recenterDirection == 0) {
		s_orbitSpeed = camera.orbitSpeed;
		camera.orbitSpeed = 0.0f;
		camera.orbitDirection = 1;
		s_forcedOrbit = true;
	}
}

} // namespace CrimsonMouseCamera