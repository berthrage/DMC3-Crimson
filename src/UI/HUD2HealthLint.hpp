#pragma once

#include <algorithm>
#include <cstddef>

namespace HUD2HealthLint {

struct Rect {
	int left, top, right, bottom;
};

inline constexpr Rect IdleRects[] = { {24, 2400, 128, 2486}, {145, 2400, 197, 2486} };
inline constexpr Rect SlantedIdleRects[] = { {440, 2400, 599, 2486}, {616, 2400, 726, 2486} };
inline int idleVariant = 0;

struct RGB {
	float red, green, blue;
};

inline constexpr RGB PlayerGreen{ 20 / 255.0f, 199 / 255.0f, 133 / 255.0f };
inline constexpr RGB PlayerTint{ 20 / 199.0f, 1.0f, 133 / 199.0f };
inline constexpr RGB BossTint{ 1.0f, 145 / 179.0f, 0.0f };
inline constexpr RGB PlayerFill{ 0x43 / 255.0f, 0xfe / 255.0f, 0x65 / 255.0f };

inline RGB RelativeTint(RGB fill) {
	return {
		std::clamp(fill.red + PlayerGreen.red - PlayerFill.red, 0.0f, 1.0f),
		std::clamp(fill.green + PlayerGreen.green - PlayerFill.green, 0.0f, 1.0f),
		std::clamp(fill.blue + PlayerGreen.blue - PlayerFill.blue, 0.0f, 1.0f),
	};
}

struct Fade {
	float previous = -1.0f;
	float hold = 0.0f;
	float mix = 0.0f;

	void Update(float health, float deltaTime, bool track = true) {
		if (!track || health <= 0.0f) {
			*this = {};
			return;
		}
		const float dt = std::clamp(deltaTime, 0.0f, 0.1f);
		if (previous >= 0.0f && health > previous) hold = 0.12f;
		else if (health < previous) hold = 0.0f;
		else hold = (std::max)(0.0f, hold - dt);
		previous = health;
		mix = std::clamp(mix + (hold > 0.0f ? dt : -dt) / 0.10f, 0.0f, 1.0f);
	}
};

template <typename Batch>
void ApplyPlayerOverlay(Batch& batch, std::size_t longIdx, std::size_t idleIdx, float mix, float fraction, float canvasWidth, bool straight) {
	const Rect rect = straight ? IdleRects[idleVariant] : SlantedIdleRects[idleVariant];
	const float visibility = fraction > 0.0f ? batch.GetOpacity(longIdx) : 0.0f;
	batch.SetSpriteCrop(idleIdx, {rect.left / 4096.0f, rect.top / 4096.0f, rect.right / 4096.0f, rect.bottom / 4096.0f},
		{1.0f - (rect.right - rect.left) / canvasWidth, 0.0f, 1.0f, 1.0f});
	batch.SetTransform(idleIdx, batch.GetTranslation(longIdx), batch.GetRotation(longIdx), batch.GetScale(longIdx));
	const auto mask = batch.GetSpriteMaskInfo(longIdx, 0);
	batch.UpdateSpriteMask(idleIdx, 0, mask);
	batch.TintTo(idleIdx, {1.0f, 1.0f, 1.0f, 1.0f});
	batch.SetWhiteTip(idleIdx, 0.0f);
	batch.SetOpacity(idleIdx, visibility * (1.0f - mix));
	batch.SetOpacity(longIdx, visibility * mix);
}

}