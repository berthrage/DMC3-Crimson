#pragma once

#include <algorithm>
#include <cmath>

namespace HUD2DamageTrail {

inline constexpr float kDamageBarDelay = 0.74f;
inline constexpr float kDamageBarDrainSpeed = 6.0f;
inline constexpr float kDamageBarMinDrain = 0.1f;
inline constexpr float kActorRestoreGraceDuration = 0.5f;

struct State {
	float vitality = -1.0f;
	float damage = -1.0f;
	float delay = 0.0f;
	float grace = 0.0f;

	bool Update(float fraction, float deltaTime, bool actorChanged) {
		if (actorChanged) {
			delay = 0.0f;
			grace = kActorRestoreGraceDuration;
		}
		if (grace > 0.0f) {
			grace -= deltaTime;
		}
		const bool hit = fraction < vitality && grace <= 0.0f;
		if (hit) {
			delay = 0.0f;
		}
		if (fraction != vitality) {
			if (fraction > vitality) {
				grace = kActorRestoreGraceDuration;
			}
			if (fraction > vitality || grace > 0.0f) {
				delay = 0.0f;
				damage = fraction;
			}
			vitality = fraction;
		}
		if (vitality >= 0.0f) {
			delay += deltaTime;
			if (delay >= kDamageBarDelay && fraction != damage) {
				const float gap = damage - fraction;
				const float drain = (std::max)(gap * (1.0f - std::exp(-kDamageBarDrainSpeed * deltaTime)), kDamageBarMinDrain * deltaTime);
				damage = (gap <= drain) ? fraction : damage - drain;
			}
		}
		return hit;
	}
};

}
