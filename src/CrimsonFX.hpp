#pragma once

#include "Core/DataTypes.hpp"
#include "Vars.hpp"

namespace CrimsonFX {

#pragma region GeneralFX
void DTReadySFX();
// Fills the lock-on ring's screen position and camera distance, and returns the enemy the ring is on (the one the
// vanilla reticle was projected for). Null when the ring kept its previous position this frame.
byte8* ComputeLockOnScreenData(PlayerActorData& actorData, const CameraData& cameraData, uint8 playerIndex);
void CalculateViewProperties(byte8* actorBaseAddr);
void DTExplosionFXController(byte8* actorBaseAddr);
void StyleRankHudFadeoutController();
void UpdateDoppelgangerFlux();
// True when actorBaseAddr is the MAIN actor of a stowed character.
bool IsInactiveCharacterEffectOwner(byte8* actorBaseAddr);
// Called from the CEffect model draw hook; scales the flux layer's native alpha by the swatch alpha.
uint32 ScaleDoppelgangerFluxAlpha(const void* owner, uint32 alpha, uint32 effectIndex);

#pragma endregion

#pragma region DanteSpecificFX

void RoyalBlockFX(byte8* actorBaseAddr);
void DelayedComboFXController(byte8* actorBaseAddr);
void StyleSwitchFluxCrimson(byte8* actorBaseAddr, EffekseerHandle* styleSwitchHandles, EffekseerHandle* swooshHandles, 
	uint8 style, uint32_t color, uint32_t customSwooshColor);
void StyleSwitchFluxNS(byte8* actorBaseAddr, EffekseerHandle* styleSwitchHandles, EffekseerHandle* swooshHandles, uint8 style, uint32_t color);
void MoveStyleSwitchFluxes(byte8* actorBaseAddr, EffekseerHandle* styleSwitchHandles);
void StyleSwitchFlux(byte8* actorBaseAddr);
void UpdateStyleSwitchText(byte8* actorBaseAddr);
void StopStyleSwitchText();
void SetStyleSwitchDrawTextTime(int style, byte8* actorBaseAddr);
void StartStyleSwitchOverlay(PlayerActorData& actorData, int styleColorIndex);
// White flash for the loadout hotswap, allowed on Vergil too.
void StartLoadoutSwitchOverlay(PlayerActorData& actorData);
bool HasActiveStyleSwitchOverlay(const PlayerActorData& actorData);
void UpdateStyleSwitchOverlay(PlayerActorData& actorData);

#pragma endregion

float* IdentityMatrix();
// Row-vector 4x4 matrices, out must not overlap either input.
void MultiplyMatrix(float* out, const float* a, const float* b);
// Keeps out untouched and returns false when the matrix is singular. out may be m.
bool InvertMatrix(float* out, const float* m);

#pragma region Vanilla effects

void PlayVanillaEffect(uint32 id, float* matrix, PlayerActorData& actorData);
// Same guard as PlayVanillaEffect, but returns the pub.
uintptr_t PlayVanillaEffectPub(uint32 id, float* matrix, PlayerActorData& actorData);
// True when any of them advanced.
bool AdvanceVanillaEffectPub(uintptr_t pub, float frames);
void* GetActorEffectMatrix(PlayerActorData& actorData);
// Same lookup as Vergil's moves (dmc3.exe+21B9DD), flat pool[activeModelIndex] and the physics data
// starts with the bone matrix.
float* GetModelPhysicsMatrix(PlayerActorData& actorData);
// Yaw-only copy of the model matrix in one of the actor's two effect slots, as Vergil's air raves use.
float* StartYawEffectMatrix(PlayerActorData& actorData);
void UpdateYawEffectMatrix(PlayerActorData& actorData);

#pragma endregion

#pragma region Effekseer

void StopEfkEffect(EffekseerHandle& handle);

#pragma endregion

}