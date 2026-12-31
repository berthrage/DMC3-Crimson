#pragma once

#include "File.hpp"

// Stock and cutscene-like copies of player PACs both stay resident. We record the model, shadow
// and cloth registrations pointing into them and replay them against the other copy when
// the Cutscene-like In-Game models toggle changes.
namespace CrimsonLiveModels {

void RegisterCachePair(uint16 cacheIndex, const FileManager::Metadata& stock, const FileManager::Metadata& alt);
void ApplyStartupState(bool cutsceneOn);
void OnLoadModel(uintptr_t cdraw, byte8* model, byte8* tex, uint32 field10, bool success);
void OnShadowRegister(uintptr_t shadow, uintptr_t internal, byte8* file, bool success);
void OnClothLoadChain(uintptr_t chain, uintptr_t pool, byte8* file, uint32 index);
void OnClothSetBodyLinks(uintptr_t chain, uintptr_t a2, uintptr_t a3, uintptr_t a4, uint32 a5);
void OnActorsCleared();
void Tick();
bool IsApplied();

}
