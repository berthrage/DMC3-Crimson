#include "CrimsonCDraw.hpp"

#include "CrimsonReversedCalls.hpp"
#include "Vars.hpp"

namespace CrimsonCDraw {

CDrawEffectBlock* GetEffectBlock(byte8* draw) {
    return draw ? reinterpret_cast<CDrawEffectBlock*>(draw + 0x80) : nullptr;
}

// Same liveness check the engine does before touching a CDraw (CPlSetModelEffectMode_sub_1401FCB10).
CDrawEffectBlock* GetLiveEffectBlock(byte8* draw) {
    return CrimsonReversedCalls::CDraw_IsLive(draw) ? GetEffectBlock(draw) : nullptr;
}

bool HasOverlayColor(const CDrawEffectBlock& block, uint32 rgba) {
    if (!(block.flags & OVERLAY_ACTIVE) || block.type != OVERLAY_HELD) {
        return false;
    }
    for (uint32 channel = 0; channel < 4; channel++) {
        if (block.target[channel] != ((rgba >> (8 * channel)) & 0xFF)) {
            return false;
        }
    }
    return true;
}

void ApplyOverlay(CDrawEffectBlock* block, uint32 rgba, float blend) {
    if (!block) {
        return;
    }
    // The clone colour is a live setting, so the target is committed again when it changes.
    if (!HasOverlayColor(*block, rgba)) {
        CrimsonReversedCalls::ModelEffect_SetOverlayColor_sub_1402F6730(block, rgba, 0.0f);
        CrimsonReversedCalls::ModelEffect_CommitOverlay_sub_1402F6DA0(block);
    }
    block->blend = blend;
}

void ClearOverlay(CDrawEffectBlock* block) {
    if (block && (block->flags & OVERLAY_ACTIVE)) {
        CrimsonReversedCalls::ModelEffect_Clear_sub_1402F66C0(block);
    }
}

void SetQuicksilverMatrix(CDrawEffectBlock* block, bool quicksilver) {
    if (!block) {
        return;
    }
    if (quicksilver) {
        CrimsonReversedCalls::CDrawEffectBlock_SetQuicksilverMatrix_sub_140302150(reinterpret_cast<byte8*>(block));
    } else {
        CrimsonReversedCalls::CDrawEffectBlock_ClearColorMatrix_sub_140302370(reinterpret_cast<byte8*>(block));
    }
}

template <typename Func> static void ForEachLiveEffectBlock(PlayerActorData& actorData, Func&& func) {
    for (const auto& array : kActorCDrawArrays) {
        for (uint32 i = 0; i < array.count; i++) {
            auto block = GetLiveEffectBlock(reinterpret_cast<byte8*>(&actorData) + array.offset + sizeof(ModelData) * i);
            if (block) {
                func(*block);
            }
        }
    }
}

void SetActorOverlay(PlayerActorData& actorData, uint32 rgba, float blend) {
    ForEachLiveEffectBlock(actorData, [&](CDrawEffectBlock& block) {
        ApplyOverlay(&block, rgba, blend);
    });
}

void ClearActorOverlay(PlayerActorData& actorData, uint32 rgba) {
    ForEachLiveEffectBlock(actorData, [&](CDrawEffectBlock& block) {
        if (HasOverlayColor(block, rgba)) {
            CrimsonReversedCalls::ModelEffect_Clear_sub_1402F66C0(&block);
        }
    });
}

}
