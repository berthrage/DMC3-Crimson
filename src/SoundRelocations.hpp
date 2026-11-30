#pragma once

// Set right before a motion sound event plays (UpdateGlobalHelperIndices runs at every dispatch site) when
// that actor's weapon sounds are replaced from CrimsonSDL. The PlaySFXWithPos detours consume it.
extern bool g_muteNextMotionWeaponSfx;

namespace Sound {
void ToggleRelocations(bool enable);
}