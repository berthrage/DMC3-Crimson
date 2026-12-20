#pragma once

#include "Core/DataTypes.hpp"

struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;

namespace CrimsonCollisionDebug {

constexpr uint32 kMaxPreviewSpheres = 16;

struct PreviewSphere {
    float x;
    float y;
    float z;
    float radius;
};

// From the collision update detour at dmc3.exe+5BB68, managerBase is the list base.
void CaptureCollisionLists(void* managerBase, uint32 attackPassEnabled);

// World-space copies from the Aerial Cleave tuner, no game pointers kept.
void SubmitAerialCleavePreviews(const PreviewSphere* spheres, uint32 count);
void ClearAerialCleavePreviews();

void BeginPresent(ID3D11DeviceContext* context, ID3D11RenderTargetView* presentRtv,
    uint32 width, uint32 height);
void DrawLegend();
void DrawPresentOverlay(ID3D11DeviceContext* context);

}
