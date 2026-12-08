#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace CrimsonVibration {

using Clock = std::chrono::steady_clock;
using Milliseconds = std::chrono::milliseconds;

enum class Lane { Actor, Effect, ScenePad0, ScenePad1, Count };
enum class Backend { None, Sdl, XInput };

struct Endpoint {
    Backend backend = Backend::None;
    std::uint32_t id = 0;
    std::uint32_t generation = 0;
    bool operator==(const Endpoint&) const = default;
    explicit operator bool() const { return backend != Backend::None; }
};

struct Motors {
    std::uint16_t low = 0;
    std::uint16_t high = 0;
    explicit operator bool() const { return low || high; }
};

inline Milliseconds NativeDuration(int frames, float intensity) {
    if (frames < 0 || !std::isfinite(intensity) || intensity < 4.0f) return {};
    const int normalized = frames == 0 ? 180 : std::min(frames, 180);
    return Milliseconds(std::max(1L, std::lround(normalized * std::min(intensity, 100.0f) / 6.0)));
}

template <std::size_t Players>
class Mixer {
public:
    using Routes = std::array<Endpoint, Players>;

    void Set(std::size_t player, Lane lane, Endpoint endpoint, Motors motors,
        Clock::time_point now, Milliseconds duration) {
        auto& effect = m_players[player][static_cast<std::size_t>(lane)];
        effect = endpoint && motors && duration.count() > 0
            ? Effect{endpoint, motors, now + duration, ++m_sequence} : Effect{};
    }

    void Clear(Lane lane) {
        for (auto& player : m_players) player[static_cast<std::size_t>(lane)] = {};
    }

    void ClearPlayer(std::size_t player, Lane lane) {
        m_players[player][static_cast<std::size_t>(lane)] = {};
    }

    void Clear() { m_players = {}; }

    void ClearDevice(Endpoint endpoint) {
        for (auto& player : m_players) {
            for (auto& effect : player) if (effect.endpoint == endpoint) effect = {};
        }
    }

    template <typename Send>
    void Disconnect(Endpoint endpoint, Send&& send) {
        ClearDevice(endpoint);
        for (auto& output : m_outputs) {
            if (output.endpoint == endpoint && send(endpoint, Motors{}, Milliseconds{})) output = {};
        }
    }

    void RetainRoutes(const Routes& routes) {
        for (std::size_t player = 0; player < Players; ++player) {
            for (auto& effect : m_players[player]) {
                if (effect.endpoint != routes[player]) effect = {};
            }
        }
    }

    template <typename Send>
    void Flush(Clock::time_point now, Send&& send) {
        std::array<Effect, Players> desired{};
        for (auto& player : m_players) {
            for (auto& effect : player) {
                if (!effect.endpoint) continue;
                if (effect.deadline <= now) {
                    effect = {};
                    continue;
                }
                auto it = std::find_if(desired.begin(), desired.end(), [&](const Effect& next) {
                    return next.endpoint == effect.endpoint || !next.endpoint;
                });
                if (it != desired.end() && it->sequence < effect.sequence) *it = effect;
            }
        }

        for (auto& output : m_outputs) {
            if (!output.endpoint) continue;
            auto it = std::find_if(desired.begin(), desired.end(), [&](const Effect& next) {
                return next.endpoint == output.endpoint;
            });
            if (it == desired.end()) {
                if (now < output.retryAfter) continue;
                if (send(output.endpoint, Motors{}, Milliseconds{})) output = {};
                else output.retryAfter = now + Milliseconds(100);
            } else {
                Update(output, *it, now, send);
                *it = {};
            }
        }

        for (const auto& next : desired) {
            if (!next.endpoint) continue;
            auto it = std::find_if(m_outputs.begin(), m_outputs.end(),
                [](const Effect& output) { return !output.endpoint; });
            if (it != m_outputs.end()) Update(*it, next, now, send);
        }
    }

private:
    struct Effect {
        Endpoint endpoint;
        Motors motors;
        Clock::time_point deadline;
        std::uint64_t sequence = 0;
        Clock::time_point retryAfter{};
    };

    template <typename Send>
    static void Update(Effect& output, const Effect& next, Clock::time_point now, Send& send) {
        if (output.sequence == next.sequence) return;
        send(next.endpoint, next.motors, std::chrono::ceil<Milliseconds>(next.deadline - now));
        output = next;
    }

    std::array<std::array<Effect, static_cast<std::size_t>(Lane::Count)>, Players> m_players{};
    std::array<Effect, Players> m_outputs{};
    std::uint64_t m_sequence = 0;
};

}
