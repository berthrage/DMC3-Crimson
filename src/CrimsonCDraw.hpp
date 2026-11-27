#pragma once
#include "Core/DataTypes.hpp"
#include "Vars.hpp"

namespace CrimsonCDraw {

constexpr uint32 OVERLAY_ACTIVE = 0x10000; // CDrawEffectBlock::flags
constexpr uint8 OVERLAY_HELD    = 0x32;    // type, ModelEffect_Tick_sub_1402F6AA0 skips it so the blend holds

CDrawEffectBlock* GetEffectBlock(byte8* draw);     // draw + 0x80, same as CDraw_GetInternal_sub_140089DE0
CDrawEffectBlock* GetLiveEffectBlock(byte8* draw);

bool HasOverlayColor(const CDrawEffectBlock& block, uint32 rgba);
void ApplyOverlay(CDrawEffectBlock* block, uint32 rgba, float blend);
void ClearOverlay(CDrawEffectBlock* block);
void SetQuicksilverMatrix(CDrawEffectBlock* block, bool quicksilver);
void SetActorOverlay(PlayerActorData& actorData, uint32 rgba, float blend);
void ClearActorOverlay(PlayerActorData& actorData, uint32 rgba);

}
