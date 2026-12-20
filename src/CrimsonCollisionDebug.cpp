#include "CrimsonCollisionDebug.hpp"

#include <cmath>
#include <cstring>
#include <mutex>

#include "CrimsonConfigGameplay.hpp"
#include "DebugDrawDX11.hpp"
#include "Global.hpp"
#include "Vars.hpp"

namespace {

constexpr uint32 kMaxRecords = 100;
constexpr uint32 kPoolEntries = 100;
constexpr uint32 kGeometryPayloadSize = 0x80;
constexpr uint32 kPayloadOffset = 0x130;
constexpr uint32 kModePoint = 0;
constexpr uint32 kModeSegment = 1;
constexpr uint32 kModeSphere = 2;
constexpr uint32 kModeObb = 3;
constexpr uint32 kModeCapsule = 4;
constexpr uint32 kModeTriangle = 5;
constexpr uint32 kModeCylinder = 6;
constexpr uint8 kRoleAttack = 1;
constexpr uint8 kRoleHurt = 2;

struct CollisionDebugRecord {
    uint32 mode;
    uint8 roles;
    uint8 padding[3];
    uint8 payload[kGeometryPayloadSize];
};

struct Snapshot {
    CollisionDebugRecord records[kMaxRecords];
    uint32 recordCount;
    uint32 truncated;
    uint32 unsupportedShapes;
    uint32 invalidShapes;
    uint32 uninitializedEntries;
};

struct PreviewStore {
    CrimsonCollisionDebug::PreviewSphere spheres[CrimsonCollisionDebug::kMaxPreviewSpheres];
    uint32 count;
};

struct FramePlan {
    bool overlayActive = false;
    bool attackRole = false;
    bool hurtRole = false;
    bool hasGeometry = false;
    bool previewRendered = false;
    bool drawGeometry = false;
    bool lineOverflow = false;
    uint32 width = 0;
    uint32 height = 0;
    Snapshot snapshot{};
    CrimsonCollisionDebug::PreviewSphere previews[CrimsonCollisionDebug::kMaxPreviewSpheres]{};
    uint32 previewCount = 0;
};

struct WireStyle {
    float color[3];
    float dashLength;
    float gapLength;
};

constexpr WireStyle kAttackStyle = { { 1.0f, 0.55f, 0.08f }, 0.0f, 0.0f };
constexpr WireStyle kHurtStyle = { { 0.10f, 0.85f, 1.0f }, 14.0f, 9.0f };
constexpr WireStyle kPreviewStyle = { { 1.0f, 0.25f, 0.75f }, 5.0f, 6.0f };

constexpr uint32 kFrameLineBudget = 30000;
constexpr uint32 kMaxDashesPerSegment = 64;

struct DrawBudget {
    uint32 lines = 0;
    bool overflow = false;
};

std::mutex s_mutex;
Snapshot s_snapshot{};
PreviewStore s_previews{};
FramePlan s_frame{};
bool s_pendingLineOverflow = false;

float ReadFloat(const uint8* bytes, uint32 offset) {
    float value = 0.0f;
    std::memcpy(&value, bytes + offset, sizeof(value));
    return value;
}

bool ReadVec3(const uint8* bytes, uint32 offset, float out[3]) {
    std::memcpy(out, bytes + offset, sizeof(float) * 3);
    return std::isfinite(out[0]) && std::isfinite(out[1]) && std::isfinite(out[2]);
}

bool ValidateGeometry(uint32 mode, const uint8* payload) {
    switch (mode) {
    case kModePoint: {
        float p[3];
        return ReadVec3(payload, 0, p);
    }
    case kModeSegment: {
        float a[3];
        float b[3];
        return ReadVec3(payload, 0, a) && ReadVec3(payload, 16, b);
    }
    case kModeSphere: {
        float c[3];
        float radius = ReadFloat(payload, 16);
        return ReadVec3(payload, 0, c) && std::isfinite(radius) && radius > 0.0f;
    }
    case kModeObb: {
        for (uint32 i = 0; i < 8; ++i) {
            float corner[3];
            if (!ReadVec3(payload, i * 16, corner)) {
                return false;
            }
        }
        return true;
    }
    case kModeCapsule: {
        float a[3];
        float b[3];
        float radius = ReadFloat(payload, 0x20);
        return ReadVec3(payload, 0, a) && ReadVec3(payload, 16, b) && std::isfinite(radius) && radius > 0.0f;
    }
    case kModeTriangle: {
        float a[3];
        float b[3];
        float c[3];
        return ReadVec3(payload, 0, a) && ReadVec3(payload, 16, b) && ReadVec3(payload, 32, c);
    }
    case kModeCylinder: {
        float base[3];
        float height = ReadFloat(payload, 16);
        float radius = ReadFloat(payload, 20);
        return ReadVec3(payload, 0, base) && std::isfinite(height) && height > 0.0f &&
            std::isfinite(radius) && radius > 0.0f;
    }
    default:
        return false;
    }
}

void ClearSnapshot() {
    std::lock_guard<std::mutex> lock(s_mutex);
    s_snapshot = Snapshot{};
}

void CaptureFromManager(void* managerBase, uint32 attackPassEnabled) {
    Snapshot snap{};
    if (managerBase && attackPassEnabled) {
        auto* lists = reinterpret_cast<CollisionDataMetadata**>(managerBase);
        struct SeenEntry {
            const CollisionDataMetadata* source;
            int32 recordIndex;
        };
        SeenEntry seen[kPoolEntries] = {};
        uint32 seenCount = 0;

        auto visitList = [&](int listIndex, uint8 roleMask) {
            CollisionDataMetadata* node = lists[listIndex];
            uint32 steps = 0;
            while (node) {
                if (steps >= kPoolEntries) {
                    snap.truncated = 1;
                    break;
                }
                ++steps;
                const bool rolePasses = (roleMask == kRoleAttack)
                    ? ((node->targetMask & 0xFC0u) != 0)
                    : ((node->targetMask & 0x3Fu) != 0);
                if (node->state != 2 || !rolePasses) {
                    node = (roleMask == kRoleAttack) ? node->nextAttack : node->nextHurt;
                    continue;
                }
                if (!node->initialized) {
                    ++snap.uninitializedEntries;
                    node = (roleMask == kRoleAttack) ? node->nextAttack : node->nextHurt;
                    continue;
                }

                int32 seenIndex = -1;
                for (uint32 i = 0; i < seenCount; ++i) {
                    if (seen[i].source == node) {
                        seenIndex = static_cast<int32>(i);
                        break;
                    }
                }
                if (seenIndex >= 0) {
                    if (seen[seenIndex].recordIndex >= 0) {
                        snap.records[seen[seenIndex].recordIndex].roles |= roleMask;
                    }
                } else if (seenCount >= kPoolEntries) {
                    snap.truncated = 1;
                    break;
                } else {
                    SeenEntry& entry = seen[seenCount++];
                    entry.source = node;
                    entry.recordIndex = -1;

                    const uint32 mode = node->mode;
                    uint8 payload[kGeometryPayloadSize];
                    std::memcpy(payload, reinterpret_cast<const uint8*>(node) + kPayloadOffset, kGeometryPayloadSize);
                    if (mode > kModeCylinder) {
                        ++snap.unsupportedShapes;
                    } else if (!ValidateGeometry(mode, payload)) {
                        ++snap.invalidShapes;
                    } else if (snap.recordCount >= kMaxRecords) {
                        snap.truncated = 1;
                    } else {
                        CollisionDebugRecord& record = snap.records[snap.recordCount];
                        record = {};
                        record.mode = mode;
                        record.roles = roleMask;
                        std::memcpy(record.payload, payload, kGeometryPayloadSize);
                        entry.recordIndex = static_cast<int32>(snap.recordCount);
                        ++snap.recordCount;
                    }
                }
                node = (roleMask == kRoleAttack) ? node->nextAttack : node->nextHurt;
            }
        };

        for (int group = 0; group < 6; ++group) {
            visitList(group * 3, kRoleAttack);
            visitList(group * 3 + 1, kRoleHurt);
        }
    }
    std::lock_guard<std::mutex> lock(s_mutex);
    s_snapshot = snap;
}

void Cross(const float a[3], const float b[3], float out[3]) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

void Normalize(float v[3]) {
    const float length = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (length > 1e-6f) {
        v[0] /= length;
        v[1] /= length;
        v[2] /= length;
    }
}

bool Interpolate(const float a[3], const float b[3], double t, double length, float out[3]) {
    const double u = t / length;
    const double x = static_cast<double>(a[0]) + (static_cast<double>(b[0]) - static_cast<double>(a[0])) * u;
    const double y = static_cast<double>(a[1]) + (static_cast<double>(b[1]) - static_cast<double>(a[1])) * u;
    const double z = static_cast<double>(a[2]) + (static_cast<double>(b[2]) - static_cast<double>(a[2])) * u;
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        return false;
    }
    out[0] = static_cast<float>(x);
    out[1] = static_cast<float>(y);
    out[2] = static_cast<float>(z);
    return std::isfinite(out[0]) && std::isfinite(out[1]) && std::isfinite(out[2]);
}

void EmitLine(dd::ContextHandle context, const float a[3], const float b[3], const float color[3],
    DrawBudget& budget) {
    if (budget.lines >= kFrameLineBudget) {
        budget.overflow = true;
        return;
    }
    dd::line(context, a, b, color, 0, false);
    ++budget.lines;
}

void EmitSegment(dd::ContextHandle context, const float a[3], const float b[3], const WireStyle& style,
    DrawBudget& budget) {
    if (style.gapLength <= 0.0f || style.dashLength <= 0.0f) {
        EmitLine(context, a, b, style.color, budget);
        return;
    }
    const double dx = static_cast<double>(b[0]) - static_cast<double>(a[0]);
    const double dy = static_cast<double>(b[1]) - static_cast<double>(a[1]);
    const double dz = static_cast<double>(b[2]) - static_cast<double>(a[2]);
    const double length = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (!std::isfinite(length) || length <= 1e-4) {
        return;
    }
    const double dash = static_cast<double>(style.dashLength);
    const double gap = static_cast<double>(style.gapLength);
    if (length <= dash) {
        // Short edges stay under the dash length so adjacent/jagged segments at the threshold still show gaps.
        const double t1 = length * 0.6;
        float p1[3] = {};
        if (!Interpolate(a, b, t1, length, p1)) {
            return;
        }
        EmitLine(context, a, p1, style.color, budget);
        return;
    }
    const double step = dash + gap;
    double dashCount = std::ceil(length / step);
    if (!std::isfinite(dashCount) || dashCount > static_cast<double>(kMaxDashesPerSegment)) {
        dashCount = static_cast<double>(kMaxDashesPerSegment);
        budget.overflow = true;
    }
    if (dashCount < 1.0) {
        dashCount = 1.0;
    }
    const uint32 count = static_cast<uint32>(dashCount);
    for (uint32 i = 0; i < count; ++i) {
        const double t = static_cast<double>(i) * step;
        if (t >= length) {
            break;
        }
        double t1 = t + dash;
        if (t1 > length) {
            t1 = length;
        }
        float p0[3] = {};
        float p1[3] = {};
        if (!Interpolate(a, b, t, length, p0) || !Interpolate(a, b, t1, length, p1)) {
            continue;
        }
        EmitLine(context, p0, p1, style.color, budget);
        if (budget.lines >= kFrameLineBudget) {
            budget.overflow = true;
            break;
        }
    }
}

void EmitPolyline(dd::ContextHandle context, const float (*points)[3], int count, bool closed,
    const WireStyle& style, DrawBudget& budget) {
    if (count < 2) {
        return;
    }
    for (int i = 1; i < count; ++i) {
        EmitSegment(context, points[i - 1], points[i], style, budget);
    }
    if (closed) {
        EmitSegment(context, points[count - 1], points[0], style, budget);
    }
}

void EmitCircle(dd::ContextHandle context, const float center[3], const float axisU[3], const float axisV[3],
    float radius, int segments, const WireStyle& style, DrawBudget& budget) {
    if (segments < 3 || !std::isfinite(radius) || radius <= 0.0f) {
        return;
    }
    float points[32][3] = {};
    const int count = segments > 32 ? 32 : segments;
    for (int i = 0; i < count; ++i) {
        const float angle = 6.28318530717958647692f * static_cast<float>(i) / static_cast<float>(count);
        const float c = std::cos(angle) * radius;
        const float s = std::sin(angle) * radius;
        points[i][0] = center[0] + axisU[0] * c + axisV[0] * s;
        points[i][1] = center[1] + axisU[1] * c + axisV[1] * s;
        points[i][2] = center[2] + axisU[2] * c + axisV[2] * s;
    }
    EmitPolyline(context, points, count, true, style, budget);
}

void EmitSphere(dd::ContextHandle context, const float center[3], float radius, const WireStyle& style,
    DrawBudget& budget) {
    static const float axisX[3] = { 1.0f, 0.0f, 0.0f };
    static const float axisY[3] = { 0.0f, 1.0f, 0.0f };
    static const float axisZ[3] = { 0.0f, 0.0f, 1.0f };
    EmitCircle(context, center, axisX, axisY, radius, 24, style, budget);
    EmitCircle(context, center, axisX, axisZ, radius, 24, style, budget);
    EmitCircle(context, center, axisY, axisZ, radius, 24, style, budget);
}

void EmitCross(dd::ContextHandle context, const float center[3], float halfSize, const WireStyle& style,
    DrawBudget& budget) {
    const float ax[3] = { center[0] - halfSize, center[1], center[2] };
    const float bx[3] = { center[0] + halfSize, center[1], center[2] };
    const float ay[3] = { center[0], center[1] - halfSize, center[2] };
    const float by[3] = { center[0], center[1] + halfSize, center[2] };
    const float az[3] = { center[0], center[1], center[2] - halfSize };
    const float bz[3] = { center[0], center[1], center[2] + halfSize };
    EmitSegment(context, ax, bx, style, budget);
    EmitSegment(context, ay, by, style, budget);
    EmitSegment(context, az, bz, style, budget);
}

void EmitCapArc(dd::ContextHandle context, const float center[3], const float sideVec[3], const float axisDir[3],
    float axisSign, float radius, const WireStyle& style, DrawBudget& budget) {
    constexpr int kSegments = 8;
    float points[kSegments + 1][3] = {};
    for (int i = 0; i <= kSegments; ++i) {
        const float angle = 3.14159265358979323846f * static_cast<float>(i) / static_cast<float>(kSegments);
        const float c = std::cos(angle) * radius;
        const float s = std::sin(angle) * radius * axisSign;
        points[i][0] = center[0] + sideVec[0] * c + axisDir[0] * s;
        points[i][1] = center[1] + sideVec[1] * c + axisDir[1] * s;
        points[i][2] = center[2] + sideVec[2] * c + axisDir[2] * s;
    }
    EmitPolyline(context, points, kSegments + 1, false, style, budget);
}

void EmitCapsule(dd::ContextHandle context, const float a[3], const float b[3], float radius,
    const WireStyle& style, DrawBudget& budget) {
    const float dx = b[0] - a[0];
    const float dy = b[1] - a[1];
    const float dz = b[2] - a[2];
    const float length = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (!std::isfinite(length) || !std::isfinite(radius) || radius <= 0.0f) {
        return;
    }
    if (length <= 1e-4f) {
        EmitSphere(context, a, radius, style, budget);
        return;
    }
    const float axis[3] = { dx / length, dy / length, dz / length };
    float helper[3] = { 1.0f, 0.0f, 0.0f };
    if (std::fabs(axis[0]) >= 0.9f) {
        helper[0] = 0.0f;
        helper[1] = 1.0f;
        helper[2] = 0.0f;
    }
    float u[3] = {};
    Cross(axis, helper, u);
    Normalize(u);
    float v[3] = {};
    Cross(axis, u, v);

    EmitCircle(context, a, u, v, radius, 20, style, budget);
    EmitCircle(context, b, u, v, radius, 20, style, budget);
    for (int axisIndex = 0; axisIndex < 2; ++axisIndex) {
        const float* side = axisIndex == 0 ? u : v;
        for (int sign = -1; sign <= 1; sign += 2) {
            const float sa[3] = {
                a[0] + side[0] * radius * static_cast<float>(sign),
                a[1] + side[1] * radius * static_cast<float>(sign),
                a[2] + side[2] * radius * static_cast<float>(sign)
            };
            const float sb[3] = {
                b[0] + side[0] * radius * static_cast<float>(sign),
                b[1] + side[1] * radius * static_cast<float>(sign),
                b[2] + side[2] * radius * static_cast<float>(sign)
            };
            EmitSegment(context, sa, sb, style, budget);
        }
    }
    for (int plane = 0; plane < 2; ++plane) {
        const float* side = plane == 0 ? u : v;
        EmitCapArc(context, a, side, axis, -1.0f, radius, style, budget);
        EmitCapArc(context, b, side, axis, 1.0f, radius, style, budget);
    }
}

void EmitObb(dd::ContextHandle context, const uint8* payload, const WireStyle& style,
    DrawBudget& budget) {
    static const int signs[8][3] = {
        { 1, 1, 1 }, { 1, 1, -1 }, { -1, 1, 1 }, { -1, 1, -1 },
        { 1, -1, -1 }, { 1, -1, 1 }, { -1, -1, -1 }, { -1, -1, 1 }
    };
    float corners[8][3] = {};
    for (uint32 i = 0; i < 8; ++i) {
        if (!ReadVec3(payload, i * 16, corners[i])) {
            return;
        }
    }
    for (int i = 0; i < 8; ++i) {
        for (int j = i + 1; j < 8; ++j) {
            const int differing =
                (signs[i][0] != signs[j][0] ? 1 : 0) +
                (signs[i][1] != signs[j][1] ? 1 : 0) +
                (signs[i][2] != signs[j][2] ? 1 : 0);
            if (differing == 1) {
                EmitSegment(context, corners[i], corners[j], style, budget);
            }
        }
    }
}

void EmitTriangle(dd::ContextHandle context, const float a[3], const float b[3], const float c[3],
    const WireStyle& style, DrawBudget& budget) {
    EmitSegment(context, a, b, style, budget);
    EmitSegment(context, b, c, style, budget);
    EmitSegment(context, c, a, style, budget);
}

void EmitCylinder(dd::ContextHandle context, const uint8* payload, const WireStyle& style,
    DrawBudget& budget) {
    static const float axisX[3] = { 1.0f, 0.0f, 0.0f };
    static const float axisZ[3] = { 0.0f, 0.0f, 1.0f };
    float base[3] = {};
    if (!ReadVec3(payload, 0, base)) {
        return;
    }
    const float height = ReadFloat(payload, 16);
    const float radius = ReadFloat(payload, 20);
    if (!std::isfinite(height) || !std::isfinite(radius) || height <= 0.0f || radius <= 0.0f) {
        return;
    }
    const float top[3] = { base[0], base[1] + height, base[2] };
    EmitCircle(context, base, axisX, axisZ, radius, 24, style, budget);
    EmitCircle(context, top, axisX, axisZ, radius, 24, style, budget);
    for (int sign = -1; sign <= 1; sign += 2) {
        const float s = static_cast<float>(sign) * radius;
        const float a[3] = { base[0] + s, base[1], base[2] };
        const float b[3] = { top[0] + s, top[1], top[2] };
        const float c[3] = { base[0], base[1], base[2] + s };
        const float d[3] = { top[0], top[1], top[2] + s };
        EmitSegment(context, a, b, style, budget);
        EmitSegment(context, c, d, style, budget);
    }
}

void DrawRecordGeometry(dd::ContextHandle context, uint32 mode, const uint8* payload,
    const WireStyle& style, DrawBudget& budget) {
    switch (mode) {
    case kModePoint: {
        float p[3];
        if (ReadVec3(payload, 0, p)) {
            EmitCross(context, p, 10.0f, style, budget);
        }
        break;
    }
    case kModeSegment: {
        float a[3];
        float b[3];
        if (ReadVec3(payload, 0, a) && ReadVec3(payload, 16, b)) {
            EmitSegment(context, a, b, style, budget);
        }
        break;
    }
    case kModeSphere: {
        float c[3];
        const float radius = ReadFloat(payload, 16);
        if (ReadVec3(payload, 0, c) && std::isfinite(radius) && radius > 0.0f) {
            EmitSphere(context, c, radius, style, budget);
        }
        break;
    }
    case kModeObb:
        EmitObb(context, payload, style, budget);
        break;
    case kModeCapsule: {
        float a[3];
        float b[3];
        const float radius = ReadFloat(payload, 0x20);
        if (ReadVec3(payload, 0, a) && ReadVec3(payload, 16, b) && std::isfinite(radius) && radius > 0.0f) {
            EmitCapsule(context, a, b, radius, style, budget);
        }
        break;
    }
    case kModeTriangle: {
        float a[3];
        float b[3];
        float c[3];
        if (ReadVec3(payload, 0, a) && ReadVec3(payload, 16, b) && ReadVec3(payload, 32, c)) {
            EmitTriangle(context, a, b, c, style, budget);
        }
        break;
    }
    case kModeCylinder:
        EmitCylinder(context, payload, style, budget);
        break;
    default:
        break;
    }
}

}

namespace CrimsonCollisionDebug {

void CaptureCollisionLists(void* managerBase, uint32 attackPassEnabled) {
    if (!attackPassEnabled) {
        ClearSnapshot();
        return;
    }
    if (!managerBase ||
        !activeCrimsonGameplay.Debug.debugTools ||
        !activeCrimsonGameplay.Debug.showHitboxes ||
        !InGame()) {
        ClearSnapshot();
        return;
    }
    CaptureFromManager(managerBase, attackPassEnabled);
}

void SubmitAerialCleavePreviews(const PreviewSphere* spheres, uint32 count) {
    PreviewStore next{};
    const uint32 copyCount = spheres ? (count > kMaxPreviewSpheres ? kMaxPreviewSpheres : count) : 0;
    if (spheres) {
        for (uint32 i = 0; i < copyCount; ++i) {
            next.spheres[i] = spheres[i];
        }
    }
    next.count = copyCount;
    std::lock_guard<std::mutex> lock(s_mutex);
    s_previews = next;
}

void ClearAerialCleavePreviews() {
    std::lock_guard<std::mutex> lock(s_mutex);
    s_previews.count = 0;
}

void BeginPresent(ID3D11DeviceContext* context, ID3D11RenderTargetView* presentRtv,
    uint32 width, uint32 height) {
    s_frame = FramePlan{};
    s_frame.lineOverflow = s_pendingLineOverflow;
    s_pendingLineOverflow = false;

    const bool inGame = InGame();
    const bool master = activeCrimsonGameplay.Debug.debugTools && activeCrimsonGameplay.Debug.showHitboxes;
    if (!inGame || !master) {
        std::lock_guard<std::mutex> lock(s_mutex);
        s_snapshot = Snapshot{};
        s_previews = PreviewStore{};
        return;
    }

    s_frame.overlayActive = true;
    s_frame.attackRole = activeCrimsonGameplay.Debug.showAttackHitboxes;
    s_frame.hurtRole = activeCrimsonGameplay.Debug.showHurtHitboxes;
    s_frame.width = width;
    s_frame.height = height;

    {
        std::lock_guard<std::mutex> lock(s_mutex);
        s_frame.snapshot = s_snapshot;
        s_frame.previewCount = s_previews.count > kMaxPreviewSpheres ? kMaxPreviewSpheres : s_previews.count;
        for (uint32 i = 0; i < s_frame.previewCount; ++i) {
            s_frame.previews[i] = s_previews.spheres[i];
        }
        s_previews.count = 0;
    }

    uint32 keptPreviews = 0;
    for (uint32 i = 0; i < s_frame.previewCount; ++i) {
        const PreviewSphere preview = s_frame.previews[i];
        if (!std::isfinite(preview.x) || !std::isfinite(preview.y) || !std::isfinite(preview.z) ||
            !std::isfinite(preview.radius) || preview.radius <= 0.0f) {
            continue;
        }
        bool duplicate = false;
        for (uint32 r = 0; r < s_frame.snapshot.recordCount && !duplicate; ++r) {
            const CollisionDebugRecord& record = s_frame.snapshot.records[r];
            if ((record.roles & kRoleAttack) == 0 || record.mode != kModeSphere) {
                continue;
            }
            float center[3];
            const float radius = ReadFloat(record.payload, 16);
            if (ReadVec3(record.payload, 0, center) && std::isfinite(radius) && radius > 0.0f) {
                const float dx = center[0] - preview.x;
                const float dy = center[1] - preview.y;
                const float dz = center[2] - preview.z;
                if (std::fabs(radius - preview.radius) <= 0.05f && dx * dx + dy * dy + dz * dz <= 0.05f * 0.05f) {
                    duplicate = true;
                }
            }
        }
        if (!duplicate) {
            s_frame.previews[keptPreviews++] = preview;
        }
    }
    s_frame.previewCount = keptPreviews;

    const uint8 enabledRoles = (s_frame.attackRole ? kRoleAttack : 0) | (s_frame.hurtRole ? kRoleHurt : 0);
    bool hasEvaluated = false;
    for (uint32 i = 0; i < s_frame.snapshot.recordCount; ++i) {
        if ((s_frame.snapshot.records[i].roles & enabledRoles) != 0) {
            hasEvaluated = true;
            break;
        }
    }
    const bool hasPreview = s_frame.attackRole && s_frame.previewCount > 0;
    const bool hasGeometry = hasEvaluated || hasPreview;
    s_frame.hasGeometry = hasGeometry;
    s_frame.drawGeometry = context && presentRtv && width > 0 && height > 0 && hasGeometry;
    s_frame.previewRendered = hasPreview && s_frame.drawGeometry;
}

void DrawLegend() {
    auto swatch = [](const ImVec4& color, bool dashed) {
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        const ImVec2 start = ImGui::GetCursorScreenPos();
        const float y = start.y + ImGui::GetTextLineHeight() * 0.5f;
        const float x0 = start.x + 2.0f;
        const float x1 = x0 + 26.0f;
        const ImU32 col = ImGui::ColorConvertFloat4ToU32(color);
        if (!dashed) {
            drawList->AddLine(ImVec2(x0, y), ImVec2(x1, y), col, 2.0f);
        } else {
            for (float x = x0; x < x1; x += 9.0f) {
                const float end = (x + 5.0f < x1) ? (x + 5.0f) : x1;
                drawList->AddLine(ImVec2(x, y), ImVec2(end, y), col, 2.0f);
            }
        }
        ImGui::Dummy(ImVec2(32.0f, ImGui::GetTextLineHeight()));
        ImGui::SameLine();
    };

    const ImVec4 attackColor(1.0f, 0.55f, 0.08f, 1.0f);
    const ImVec4 hurtColor(0.10f, 0.85f, 1.0f, 1.0f);
    const ImVec4 previewColor(1.0f, 0.25f, 0.75f, 1.0f);
    const ImVec4 warnColor(1.0f, 0.78f, 0.25f, 1.0f);

    ImGui::PushTextWrapPos(0.0f);
    swatch(attackColor, false);
    ImGui::TextUnformatted(activeCrimsonGameplay.Debug.showAttackHitboxes ? "Attack - solid orange" : "Attack - solid orange (filtered)");
    swatch(hurtColor, true);
    ImGui::TextUnformatted(activeCrimsonGameplay.Debug.showHurtHitboxes ? "Hurt - dashed cyan" : "Hurt - dashed cyan (filtered)");

    if (s_frame.overlayActive) {
        if (s_frame.previewRendered) {
            swatch(previewColor, true);
            ImGui::TextUnformatted("Preview - Aerial Cleave");
        }
        if (s_frame.lineOverflow) {
            ImGui::TextColored(warnColor, "Line output truncated (budget %u).", kFrameLineBudget);
        }
        if (s_frame.snapshot.truncated) {
            ImGui::TextColored(warnColor, "Snapshot truncated at 100 entries.");
        }
        if (s_frame.snapshot.unsupportedShapes) {
            ImGui::TextColored(warnColor, "Unsupported shape modes skipped: %u (no fallback).",
                static_cast<unsigned>(s_frame.snapshot.unsupportedShapes));
        }
        if (s_frame.snapshot.invalidShapes) {
            ImGui::TextColored(warnColor, "Invalid shape geometry skipped: %u (no fallback).",
                static_cast<unsigned>(s_frame.snapshot.invalidShapes));
        }
        if (s_frame.snapshot.uninitializedEntries) {
            ImGui::TextColored(warnColor, "Uninitialized collision entries skipped: %u.",
                static_cast<unsigned>(s_frame.snapshot.uninitializedEntries));
        }
        if (!s_frame.hasGeometry) {
            ImGui::TextDisabled("No attack/hurt volumes captured.");
        }
    }
    ImGui::PopTextWrapPos();
}

void DrawPresentOverlay(ID3D11DeviceContext* context) {
    if (!context || !s_frame.overlayActive || !s_frame.drawGeometry) {
        return;
    }

    dd::ContextHandle ddContext = collision_dd_ctx();
    if (!ddContext) {
        return;
    }

    DrawBudget budget{};
    const uint8 enabledRoles = (s_frame.attackRole ? kRoleAttack : 0) | (s_frame.hurtRole ? kRoleHurt : 0);
    for (uint32 i = 0; i < s_frame.snapshot.recordCount; ++i) {
        const CollisionDebugRecord& record = s_frame.snapshot.records[i];
        const uint8 roles = record.roles & enabledRoles;
        if (!roles) {
            continue;
        }
        if ((roles & kRoleAttack) != 0) {
            DrawRecordGeometry(ddContext, record.mode, record.payload, kAttackStyle, budget);
        }
        if ((roles & kRoleHurt) != 0) {
            DrawRecordGeometry(ddContext, record.mode, record.payload, kHurtStyle, budget);
        }
    }
    if (s_frame.attackRole) {
        for (uint32 i = 0; i < s_frame.previewCount; ++i) {
            const PreviewSphere& preview = s_frame.previews[i];
            const float center[3] = { preview.x, preview.y, preview.z };
            EmitSphere(ddContext, center, preview.radius, kPreviewStyle, budget);
        }
    }

    UINT savedVpCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    D3D11_VIEWPORT savedViewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    context->RSGetViewports(&savedVpCount, savedViewports);

    D3D11_VIEWPORT viewport = {};
    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;
    viewport.Width = static_cast<float>(s_frame.width);
    viewport.Height = static_cast<float>(s_frame.height);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    context->RSSetViewports(1, &viewport);

    collision_debug_draw_flush();

    if (savedVpCount > 0) {
        context->RSSetViewports(savedVpCount, savedViewports);
    }
    s_pendingLineOverflow = budget.overflow;
}

}
