#pragma once

#include <cstdint>

namespace CrimsonVibration {

class ScopedActor {
public:
    explicit ScopedActor(std::uintptr_t actor);
    ~ScopedActor();
    ScopedActor(const ScopedActor&) = delete;
    ScopedActor& operator=(const ScopedActor&) = delete;

private:
    std::uintptr_t m_previous;
};

bool IsActive();
void SetActive(bool active);
bool SubmitNative(int pad, int low, int high, int frames, std::uintptr_t caller,
    std::uintptr_t savedRbx, std::uintptr_t savedRdi);
void SubmitEffect(int player, std::uint16_t low, std::uint16_t high, int milliseconds);
void ObserveXInputConnection(unsigned slot, bool connected);
void OnSdlDisconnected(std::uint32_t instanceId);
void OnActorsCleared();
void OnFocusChanged(bool focused);
void Shutdown();
void Tick();

}
