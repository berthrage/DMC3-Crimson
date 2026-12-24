#pragma once

#include <d3d11.h>

#include "imgui.h"

struct PlayerActorData;

namespace CrimsonMultiplayerBars {

// Loads the bar sprites and the weapon icons, from CrimsonHUD::InitTextures.
void InitTextures(ID3D11Device* pd3dDevice);

enum class IdleLintColor { Player, Boss, Tint };

bool DrawIdleLint(ImDrawList* drawList, float fillLeft, float fillRight, float top, float height, float widthScale,
	ImVec4 tint, ImVec4 tip, float opacity, IdleLintColor color);

void DrawPlayerIcon(ImDrawList* drawList, ImVec2 center, float diameter, int playerIndex, float alpha);

ImVec2 MeasureGroup(int playerIndex, float screenScale, int distanceClamped, ImVec2& anchorOffset);

void UpdateWorldSpaceBarHealth(const PlayerActorData& actorData);

void DrawWorldSpaceBar(ImDrawList* drawList, const PlayerActorData& actorData, ImVec2 screenPos, float screenScale,
	int distanceClamped, float cameraPlayerDistance);

void SetClassicStyleLetters(bool classic);
void SetClassicDarkslayerLetter(bool classic);

void DrawTuningWindow(bool* open);
	
float GetWorldSpaceWheelHeight();

}
