#include "CrimsonVibration.hpp"
#include "CrimsonVibrationState.hpp"

#include "Actor.hpp"
#include "Config.hpp"
#include "CrimsonInput.hpp"
#include "CrimsonSDL.hpp"
#include "Global.hpp"

#include <Windows.h>
#include <Xinput.h>
#include <atomic>
#include <mutex>

namespace CrimsonVibration {
namespace {

constexpr unsigned XInputSlots = XUSER_MAX_COUNT;
static std::atomic_bool s_active = false;
static std::array<std::atomic_uint32_t, XInputSlots> s_xinput{};
static std::mutex s_mutex;
static Mixer<PLAYER_COUNT> s_mixer;
static thread_local std::uintptr_t s_actor = 0;
static bool s_focused = true;
static bool s_shutdown = false;
static bool s_inGameplay = false;
static bool s_trace = false;
static std::array<std::uintptr_t, 256> s_traced{};
static std::size_t s_nextTrace = 0;
static Clock::time_point s_nextError{};

void LogFailure(const char* reason, std::uintptr_t id, unsigned error = 0) {
    const auto now = Clock::now();
    if (now < s_nextError) return;
    s_nextError = now + std::chrono::seconds(1);
    Log("Vibration: %s (id 0x%llx, result %u)", reason, static_cast<unsigned long long>(id), error);
}

bool InGameplay() {
    auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
    // Videos leave a small non-pointer in pool[5], like the mission 8 opening.
    if (!pool || reinterpret_cast<std::uintptr_t>(pool) < 0x10000 ||
        !pool[5] || reinterpret_cast<std::uintptr_t>(pool[5]) < 0x10000) return false;
    return reinterpret_cast<CSceneGameMain*>(pool[5])->event == EVENT::MAIN;
}

int ResolvePlayer(std::uintptr_t actor) {
    if (!actor) return -1;
    auto* candidate = reinterpret_cast<PlayerActorData*>(actor);
    if (activeConfig.Actor.enable) {
        // The first two slots are the vanilla actors, not the Crimson player registry.
        for (std::uint64_t i = 2; i < g_playerActorBaseAddrs.count; ++i) {
            if (reinterpret_cast<std::uintptr_t>(g_playerActorBaseAddrs[i]) != actor) continue;
            return candidate->newPlayerIndex < PLAYER_COUNT ? candidate->newPlayerIndex : -1;
        }
    }
    const auto* vanilla = GetVanillaPlayerActor();
    return vanilla && (candidate == vanilla ||
        actor == reinterpret_cast<std::uintptr_t>(vanilla->cloneActorBaseAddr)) ? 0 : -1;
}

Endpoint ResolveEndpoint(int player) {
    if (const auto id = CrimsonSDL::GetRumbleDeviceForPlayer(player)) return {Backend::Sdl, id};
    const auto slot = activeCrimsonInput.xinputSlots[player];
    if (slot < XInputSlots) {
        const auto state = s_xinput[slot].load(std::memory_order_relaxed);
        if (state & 1) return {Backend::XInput, slot, state};
    }
    return {};
}

bool Send(Endpoint endpoint, Motors motors, Milliseconds remaining) {
    if (endpoint.backend == Backend::Sdl) {
        if (CrimsonSDL::RumbleDevice(endpoint.id, motors.low, motors.high,
                static_cast<std::uint32_t>(remaining.count()))) return true;
        LogFailure("SDL rumble failed", endpoint.id);
        // SDL pulses have their own timeout even if an explicit stop fails.
        return true;
    }

    if (s_xinput[endpoint.id].load(std::memory_order_relaxed) != endpoint.generation) return true;
    XINPUT_VIBRATION vibration{motors.low, motors.high};
    const auto result = XInputSetState(endpoint.id, &vibration);
    if (result == ERROR_SUCCESS) return true;
    if (result == ERROR_DEVICE_NOT_CONNECTED) {
        ObserveXInputConnection(endpoint.id, false);
        return true;
    }
    LogFailure("XInput rumble failed", endpoint.id, result);
    return false;
}

void ClearGameplay() {
    s_mixer.Clear(Lane::Actor);
    s_mixer.Clear(Lane::Effect);
}

bool SyncScene() {
    const bool gameplay = InGameplay();
    if (gameplay != s_inGameplay) {
        ClearGameplay();
        s_mixer.Clear(Lane::ScenePad0);
        s_mixer.Clear(Lane::ScenePad1);
        s_inGameplay = gameplay;
    }
    return gameplay;
}

void CancelAll() {
    s_mixer.Clear();
    s_mixer.Flush(Clock::now(), Send);
}

void Trace(std::uintptr_t caller, int player, int pad, int low, int high, int frames, bool gameplay) {
    if (!s_trace) return;
    const auto key = (caller << 8) | ((static_cast<unsigned>(pad) & 7) << 5) |
        ((player + 1) << 2) | (gameplay ? 2 : 0) | (low || high ? 1 : 0);
    if (std::find(s_traced.begin(), s_traced.end(), key) != s_traced.end()) return;
    s_traced[s_nextTrace++ % s_traced.size()] = key;
    Log("Vibration: return +%llx player %d pad %d motors %d/%d frames %d MAIN %d thread %lu",
        static_cast<unsigned long long>(caller), player, pad, low, high, frames, gameplay, GetCurrentThreadId());
}

}

ScopedActor::ScopedActor(std::uintptr_t actor) : m_previous(s_actor) { s_actor = actor; }
ScopedActor::~ScopedActor() { s_actor = m_previous; }

bool IsActive() { return s_active.load(); }

void SetActive(bool active) {
    std::scoped_lock lock(s_mutex);
    if (!active) CancelAll();
    if (active) s_trace = GetEnvironmentVariableA("CRIMSON_TRACE_VIBRATION", nullptr, 0) != 0;
    s_active.store(active);
}

bool SubmitNative(int pad, int low, int high, int frames, std::uintptr_t caller,
    std::uintptr_t savedRbx, std::uintptr_t savedRdi) {
    if (!IsActive()) return false;
    std::scoped_lock lock(s_mutex);
    if (!IsActive()) return false;
    if (!s_focused || s_shutdown) return true;

    const auto rva = caller - reinterpret_cast<std::uintptr_t>(appBaseAddr);
    // The common wrapper saved the gun callers' actor registers before overwriting them.
    const bool actorRequest = rva == 0x1FD045 || rva == 0x1FD22B || rva == 0x2174EE || rva == 0x2181FF;
    const auto actor = rva == 0x2174EE ? savedRdi : rva == 0x2181FF ? savedRbx : s_actor;
    const int player = actorRequest ? ResolvePlayer(actor) : -1;
    const auto now = Clock::now();
    const bool gameplay = SyncScene();
    const Motors motors{static_cast<std::uint16_t>(static_cast<std::uint8_t>(low) ? 0xFFFF : 0),
        static_cast<std::uint16_t>(static_cast<std::uint8_t>(high) ? 0xFFFF : 0)};
    Trace(rva, player, pad, low, high, frames, gameplay);

    // CleanupGameplayScene_sub_140238990 stops both stock pads before releasing the scene.
    if (!motors && (rva == 0x2389BB || rva == 0x2389D8)) {
        CancelAll();
        return true;
    }
    if (actorRequest && player < 0) {
        LogFailure("unknown player actor", rva);
        return true;
    }
    if (motors && frames < 0) {
        LogFailure("negative native timer", rva);
        return true;
    }
    if (!actorRequest && (pad < 0 || pad > 1)) {
        LogFailure("unsupported native scene pad", rva, static_cast<unsigned>(pad));
        return true;
    }

    const Lane lane = actorRequest ? Lane::Actor : pad == 0 ? Lane::ScenePad0 : Lane::ScenePad1;
    if (!motors) {
        if (actorRequest) s_mixer.ClearPlayer(player, lane);
        else s_mixer.Clear(lane);
        return true;
    }

    const int first = actorRequest ? player : 0;
    const int last = actorRequest || gameplay ? first + 1 : PLAYER_COUNT;
    for (int target = first; target < last; ++target) {
        const auto intensity = activeCrimsonInput.vibrationIntensity[target];
        if (!std::isfinite(intensity)) {
            LogFailure("invalid player rumble intensity", target);
            continue;
        }
        const auto duration = NativeDuration(frames, intensity);
        if (duration.count() > 0) {
            s_mixer.Set(target, lane, ResolveEndpoint(target), motors, now, duration);
        }
    }
    return true;
}

void SubmitEffect(int player, std::uint16_t low, std::uint16_t high, int milliseconds) {
    std::scoped_lock lock(s_mutex);
    if (!IsActive() || !s_focused || s_shutdown) return;
    if (player < 0 || player >= PLAYER_COUNT || milliseconds < 0) {
        LogFailure("invalid effect request", static_cast<unsigned>(player));
        return;
    }
    if (!CrimsonSDL::IsGameVibrationEnabled()) return;
    SyncScene();
    s_mixer.Set(player, Lane::Effect, ResolveEndpoint(player), {low, high},
        Clock::now(), Milliseconds(milliseconds));
}

void ObserveXInputConnection(unsigned slot, bool connected) {
    if (slot >= XInputSlots) return;
    auto& connection = s_xinput[slot];
    auto current = connection.load(std::memory_order_relaxed);
    while (static_cast<bool>(current & 1) != connected &&
        !connection.compare_exchange_weak(current, current + 1, std::memory_order_relaxed)) {}
}

void OnSdlDisconnected(std::uint32_t instanceId) {
    if (!IsActive()) return;
    std::scoped_lock lock(s_mutex);
    s_mixer.Disconnect({Backend::Sdl, instanceId}, Send);
}

void OnActorsCleared() {
    if (!IsActive()) return;
    std::scoped_lock lock(s_mutex);
    ClearGameplay();
}

void OnFocusChanged(bool focused) {
    std::scoped_lock lock(s_mutex);
    s_focused = focused;
    if (!focused && IsActive()) CancelAll();
}

void Shutdown() {
    std::scoped_lock lock(s_mutex);
    s_shutdown = true;
    if (IsActive()) CancelAll();
}

void Tick() {
    if (!IsActive()) return;
    std::scoped_lock lock(s_mutex);
    if (!s_focused || s_shutdown || !CrimsonSDL::IsGameVibrationEnabled()) {
        CancelAll();
        return;
    }

    SyncScene();
    Mixer<PLAYER_COUNT>::Routes routes;
    for (int player = 0; player < PLAYER_COUNT; ++player) {
        routes[player] = ResolveEndpoint(player);
        const auto intensity = activeCrimsonInput.vibrationIntensity[player];
        if (!std::isfinite(intensity) || intensity < 4.0f) {
            s_mixer.ClearPlayer(player, Lane::Actor);
            s_mixer.ClearPlayer(player, Lane::ScenePad0);
            s_mixer.ClearPlayer(player, Lane::ScenePad1);
        }
    }
    s_mixer.RetainRoutes(routes);
    s_mixer.Flush(Clock::now(), Send);
}

}
