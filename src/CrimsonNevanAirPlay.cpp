#include "CrimsonNevanAirPlay.hpp"

#include <algorithm>
#include <cmath>

#include "Config.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonConfigGameplay.hpp"
#include "DMC3Input.hpp"

namespace CrimsonNevanAirPlay {

namespace {

constexpr float kTwoPi = 6.28318530717958647692f;
constexpr float kAngleStep = kTwoPi / 65536.0f;
constexpr float kAngleToStep = 65536.0f / kTwoPi;
constexpr float kSteerRate = 0.15f;
constexpr float kRampRate = 0.2f;
constexpr float kStickDeadzone = static_cast<float>(LEFT_STICK_DEADZONE);
constexpr float kRecoveryTime = 1.1f;

struct SteeringState {
    bool active = false;
    float refPull = 0.0f;
    float ux = 0.0f;
    float uz = 0.0f;
    int16 maxLoops = 1;
    int16 lastLoops = 0;
    float loopTime = 0.0f;
    float loopLenEstimate = 30.0f;
};

struct CancelState {
    bool active = false;
    bool clearedBusy = false;
    byte32 addedPermissions = 0;
};

SteeringState s_steering[PLAYER_COUNT][ENTITY_COUNT] = {};
CancelState s_cancel[PLAYER_COUNT][ENTITY_COUNT] = {};
float s_recoveryTimer[PLAYER_COUNT][ENTITY_COUNT] = {};
bool s_wasInAirPlay[PLAYER_COUNT][ENTITY_COUNT] = {};

void HeadingDirection(uint16 heading, float& x, float& z) {
    const float angle = static_cast<float>(heading) * kAngleStep;
    x = std::sin(angle);
    z = std::cos(angle);
}

uint16 DirectionHeading(float x, float z) {
    float angle = std::atan2(x, z);
    if (angle < 0.0f) {
        angle += kTwoPi;
    }
    return static_cast<uint16>(static_cast<byte32>(angle * kAngleToStep) & 0xFFFFu);
}

} // namespace

void SteeringController(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }

    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    const uint8 playerIndex = actorData.newPlayerIndex;
    const uint8 entityIndex = actorData.newEntityIndex;
    if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) {
        return;
    }

    auto& st = s_steering[playerIndex][entityIndex];
    const bool inAirPlay = actorData.character == CHARACTER::DANTE &&
        actorData.action == ACTION_DANTE::NEVAN_AIR_PLAY;
    const uint8 phase = actorData.recoverState[0];

    if (!inAirPlay || phase != 1) {
        st = {};
        return;
    }

    // Remaining Air Play loops, decremented each time the loop anim ends.
    const int16 loopCounter = *reinterpret_cast<int16*>(&actorData.recoverState[10]);
    if (!st.active) {
        st = {};
        st.active = true;
        st.refPull = actorData.horizontalPull;
        const float startLen = actorData.horizontalPull > 0.0f ? 1.0f : 0.0f;
        float dx, dz;
        HeadingDirection(actorData.inertiaRotation2, dx, dz);
        st.ux = dx * startLen;
        st.uz = dz * startLen;
        st.maxLoops = std::max<int16>(loopCounter, static_cast<int16>(1));
        st.lastLoops = loopCounter;
        st.loopLenEstimate = 30.0f;
    }

    const float dt = actorData.speed;

    st.loopTime += dt;
    if (loopCounter < st.lastLoops) {
        st.loopLenEstimate = std::max(st.loopTime, 1.0f);
        st.loopTime = 0.0f;
        st.lastLoops = loopCounter;
    }

    const float done = static_cast<float>(st.maxLoops - loopCounter);
    const float frac = std::min(st.loopTime / st.loopLenEstimate, 0.999f);
    const float progress = std::clamp((done + frac) / static_cast<float>(st.maxLoops), 0.0f, 1.0f);
    const float authority = 1.0f - progress;

    const float radius = static_cast<float>(GetActorLeftStickRadius(actorData));
    const float mag = (radius < kStickDeadzone)
        ? 0.0f
        : std::clamp((radius - kStickDeadzone) / (127.0f - kStickDeadzone), 0.0f, 1.0f);
    const uint16 stickHeading = static_cast<uint16>(
        static_cast<uint16>(actorData.cameraDirection + actorData.leftStickPosition) - 0x8000);

    st.refPull += dt * kRampRate;

    float tx, tz;
    HeadingDirection(stickHeading, tx, tz);
    tx *= mag;
    tz *= mag;

    const float alpha = 1.0f - std::pow(1.0f - kSteerRate * authority, dt);
    st.ux += (tx - st.ux) * alpha;
    st.uz += (tz - st.uz) * alpha;

    const float len = std::sqrt(st.ux * st.ux + st.uz * st.uz);
    actorData.horizontalPull = len * st.refPull;
    if (len > 0.001f) {
        actorData.inertiaRotation2 = DirectionHeading(st.ux, st.uz);
    }
    actorData.horizontalPullMultiplier = 0.0f;
}

void CancelController(byte8* actorBaseAddr) {
    if (!actorBaseAddr) {
        return;
    }

    auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);
    const uint8 playerIndex = actorData.newPlayerIndex;
    const uint8 entityIndex = actorData.newEntityIndex;
    if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) {
        return;
    }

    auto& st = s_cancel[playerIndex][entityIndex];
    const bool inAirPlay = actorData.character == CHARACTER::DANTE &&
        actorData.action == ACTION_DANTE::NEVAN_AIR_PLAY;

    const float deltaTime = CrimsonClock::DeltaTime() * (crimsonPlayer[playerIndex].speed / g_FrameRateTimeMultiplier);
    float& recoveryTimer = s_recoveryTimer[playerIndex][entityIndex];
    if (s_wasInAirPlay[playerIndex][entityIndex] && !inAirPlay) {
        recoveryTimer = kRecoveryTime;
    } else if (recoveryTimer > 0.0f) {
        recoveryTimer = std::max(recoveryTimer - deltaTime, 0.0f);
    }
    s_wasInAirPlay[playerIndex][entityIndex] = inAirPlay;

    // Jump cancel/landing clears the recovery
    const auto event = actorData.eventData[0].event;
    if (event == ACTOR_EVENT::JUMP_CANCEL || event == ACTOR_EVENT::LANDING || (actorData.state & STATE::ON_FLOOR)) {
        recoveryTimer = 0.0f;
    }

    const uint8 phase = actorData.recoverState[0];

    if (!inAirPlay || phase != 1) {
        if (inAirPlay && phase >= 2 && st.active) {
            if (st.clearedBusy) {
                actorData.state |= STATE::BUSY;
            }
            actorData.permissions &= ~st.addedPermissions;
        }
        st = {};
        return;
    }

    if (actorData.state & STATE::BUSY) {
        actorData.state &= ~static_cast<byte32>(STATE::BUSY);
        st.clearedBusy = true;
    }
    const byte32 wanted = static_cast<byte32>(PERMISSION::INTERACTION_STYLE_ATTACK | PERMISSION::JUMP_ROLL);
    const byte32 missing = wanted & ~actorData.permissions;
    actorData.permissions |= missing;
    st.addedPermissions |= missing;
    st.active = true;
}

bool ShouldBlockMoveRecord(uintptr_t actorAddr, uint8 recordAction) {
    if (!activeCrimsonGameplay.Gameplay.Dante.aerialMovesTweaks || !actorAddr) {
        return false;
    }
    const auto& actorData = *reinterpret_cast<const PlayerActorData*>(actorAddr);
    if (actorData.character != CHARACTER::DANTE ||
        recordAction != ACTION_DANTE::NEVAN_AIR_PLAY) {
        return false;
    }
    const bool inAirPlay = actorData.action == ACTION_DANTE::NEVAN_AIR_PLAY;
    bool recovering = false;
    if (actorData.newPlayerIndex < PLAYER_COUNT && actorData.newEntityIndex < ENTITY_COUNT) {
        recovering = s_recoveryTimer[actorData.newPlayerIndex][actorData.newEntityIndex] > 0.0f;
    }
    if (!inAirPlay && !recovering) {
        return false;
    }
    // No Air Play retrigger during Air Play or its recovery, DT + tilt still goes to Vortex through SetAction
    const bool stickTilted =
        static_cast<float>(GetActorLeftStickRadius(const_cast<PlayerActorData&>(actorData))) >= kStickDeadzone;
    return !(actorData.devil && stickTilted && activeCrimsonGameplay.Gameplay.Dante.altNevanVortex);
}

}
