#include "CrimsonBlendingEffects.hpp"

#include <cmath>
#include <memory>

#include "Core/Core.hpp"
#include "Utility/Detour.hpp"
#include "Vars.hpp"
#include "CrimsonConfig.hpp"

extern "C" bool g_MistPass_Disable;

// Ghosting is one pass fed by the game's ghost target, so splitting it rewrites the pass args:
// the trail keeps the feedback, the tint becomes a one-shot gain on the current frame.

namespace CrimsonBlendingEffects {

namespace {

constexpr uintptr_t ANTI_FLICKER_PASS_OFFSET    = 0x3D210;
constexpr uintptr_t BLEND_INSTANCES_OFFSET      = 0xCD9B80;
constexpr uintptr_t EFX_POST_EFFECT_MASK_OFFSET = 0x560BA0; // EfxPostEffectMask_140560BA0, bit 0x1 gates DepthOfFieldPass_sub_14003DDE0
constexpr uintptr_t RENDER_OFFSET               = 0xC0B410;

using AntiFlickerPassFn = __int64(__fastcall*)(float x0, float x1, float y0, float y1, uint32 color);

std::unique_ptr<Utility::Detour_t> s_antiFlickerPassHook;
bool s_gameplay = false;

struct Snapshot {
	bool gameplay;
	bool ghosting;
	bool colorFilter;
	bool bloom;
	bool warp;

	bool operator==(const Snapshot& other) const {
		return gameplay == other.gameplay && ghosting == other.ghosting && colorFilter == other.colorFilter &&
			       bloom == other.bloom && warp == other.warp;
	}
};

Snapshot s_lastSnapshot{};
bool s_hasSnapshot = false;

void ForceRebuild() {
	auto instances = reinterpret_cast<BlendEffectInstance*>(appBaseAddr + BLEND_INSTANCES_OFFSET);
	for (int i = 0; i < 16; ++i) {
		auto& instance = instances[i];
		if (instance.type == 0 || (instance.flags & 5) || instance.drawResource == nullptr) {
			continue;
		}
		instance.bufferDirtyMask = 3;
	}
}

uint32 TintChannel(uint32 byte, float F) {
	const float k = static_cast<float>(byte) / 127.5f;
	float gain;
	if (F >= 0.999f) {
		gain = k;
	}
	else {
		const float denom = 1.0f - F * k;
		gain = denom <= 0.001f ? 2.0f : (1.0f - F) / denom;
	}
	const long value = lroundf(gain * 127.5f);
	return static_cast<uint32>(value < 0 ? 0 : (value > 255 ? 255 : value));
}

__int64 __fastcall AntiFlickerPassHook(float x0, float x1, float y0, float y1, uint32 color) {
	const auto original = s_antiFlickerPassHook->GetTrampoline<AntiFlickerPassFn>();
	const auto& settings = activeCrimsonConfig.System.BlendingEffects;
	if (!s_gameplay || !GhostingOn() || (settings.ghosting && settings.ghostingTint)) {
		return original(x0, x1, y0, y1, color);
	}

	if (settings.ghosting) {
		// trail only: neutral tint, keep alpha and rect
		color = (color & 0xFF000000) | 0x808080;
		return original(x0, x1, y0, y1, color);
	}

	// tint only: feedback settles at G = (1-F)/(1-F*k), so apply that gain to the current frame instead
	const uint32 A = (color >> 24) & 0xFF;
	const float F = static_cast<float>((A * 255) >> 7) / 255.0f;
	const uint32 r = TintChannel(color & 0xFF, F);
	const uint32 g = TintChannel((color >> 8) & 0xFF, F);
	const uint32 b = TintChannel((color >> 16) & 0xFF, F);
	const uint32 newColor = r | (g << 8) | (b << 16) | (0x80u << 24);

	auto render = reinterpret_cast<uint8*>(appBaseAddr + RENDER_OFFSET);
	auto& ghostTexture = *reinterpret_cast<void**>(render + 0x13A8); // previous frame the pass samples
	auto sceneTexture = *reinterpret_cast<void**>(render + 0x48);    // renderTargets[0].texture, current frame

	// alpha 0x80 makes the pass blend ONE/ZERO, a plain replace
	void* saved = ghostTexture;
	ghostTexture = sceneTexture;
	const __int64 result = original(0.0f, 0.0f, 0.0f, 0.0f, newColor);
	ghostTexture = saved;
	return result;
}

} // namespace

void InitHooks() {
	s_antiFlickerPassHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + ANTI_FLICKER_PASS_OFFSET, &AntiFlickerPassHook, 0, "AntiFlickerPass_sub_14003D210");
	s_antiFlickerPassHook->Toggle(true);
}

bool GhostingOn() {
	const auto& settings = activeCrimsonConfig.System.BlendingEffects;
	return settings.ghosting || settings.ghostingTint;
}

void Apply(bool gameplay) {
	const auto& settings = activeCrimsonConfig.System.BlendingEffects;
	g_MistPass_Disable = gameplay && !settings.fogMist;

	// The builders run once per room and the cached commands get resubmitted, so patch changes need a rebuild.
	const Snapshot current{gameplay, GhostingOn(), settings.colorFilter, settings.bloom, settings.warp};
	if (!s_hasSnapshot || !(current == s_lastSnapshot)) {
		s_lastSnapshot = current;
		s_hasSnapshot = true;
		ForceRebuild();
	}

	auto& mask = *reinterpret_cast<uint32*>(appBaseAddr + EFX_POST_EFFECT_MASK_OFFSET);
	if (gameplay && !settings.depthOfField) {
		mask &= ~0x1u;
	}
	else {
		mask |= 0x1u;
	}

	s_gameplay = gameplay;
}

} // namespace CrimsonBlendingEffects
