#pragma once

namespace CrimsonAchievements {
// Unlocks a Steam achievement by its Steamworks API name (e.g. "DMC3_TROPHY_TREND_SETTER").
// Safe to call when Steam is unavailable: it simply does nothing.
void Unlock(const char* apiName);
}
