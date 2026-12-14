#pragma once

#include <d3d11.h>

#include "imgui.h"

struct PlayerActorData;

namespace CrimsonMultiplayerBars {

// Loads the bar sprites and the weapon icons, from CrimsonHUD::InitTextures.
void InitTextures(ID3D11Device* pd3dDevice);

void DrawPlayerIcon(ImDrawList* drawList, ImVec2 center, float diameter, int playerIndex, float alpha);

ImVec2 MeasureGroup(int playerIndex, float screenScale, int distanceClamped, ImVec2& anchorOffset);

void DrawWorldSpaceBar(ImDrawList* drawList, const PlayerActorData& actorData, ImVec2 screenPos, float screenScale,
	int distanceClamped, float cameraPlayerDistance);

void DrawTuningWindow(bool* open);
	
float GetWorldSpaceWheelHeight();

}
