#pragma once

#include "Core/DataTypes.hpp"
#include "Vars.hpp"

#pragma region GameplayImprovements

namespace CrimsonPatches {
void PauseGameTime(bool enable);
void DisableHeightRestriction(bool enable);
void HoldToAutoFire(bool enable);
void DanteQuickGrapple(bool enable);
void EndBossFight(bool enable);
void IncreasedJCSpheres(bool enable);
void ImprovedBufferedReversals(bool enable);
void DisableJCRestriction(bool enable);
void BulletStop(bool enable);
void RainstormLift(bool enable);
void DriveProjectileThroughWalls(bool enable);
void ToggleIncreasedEnemyJuggleTime(bool enable);
void DisableAirSlashKnockback(bool enable);
void ToggleKillPointBlankCCEffects(bool enable);
void ToggleKillTornadoCCEffects(bool enable);
void ToggleKillRisingSunEffects(bool enable);

#pragma endregion

#pragma region CameraStuff

void CameraSensController();
void ApplyCameraSensitivity(uint8 level);
void CameraFollowUpSpeedController(CameraData& cameraData, CameraControlMetadata& cameraMetadata);
void CameraDistanceController(CameraControlMetadata& cameraMetadata);
void ApplyPlayerCameraDistancePreset(CameraData& cameraData);
void CameraLockOnDistanceController();
void CameraTiltController(CameraData* cameraData, CameraControlMetadata& cameraMetadata);
void ApplyPlayerCameraTiltPreset(CameraData& cameraData);
void DisableScreenShake(bool enable);
void ForceThirdPersonCamera(bool enable);
void ToggleLockedOffCamera(bool enable, bool invertY = false);
void DisableLockOnCamera(bool enable);

#pragma endregion

#pragma region GraphicsStuff

void DisableGhostingEffect(bool enable);
void DisableColorFilterEffect(bool enable);
void DisableBloomEffect(bool enable);
void DisableFogMistEffect(bool enable);
void DisableWarpingEffect(bool enable);
void DisableAllBlendingEffects(bool enable);
void DisableScreenFadeOuts(bool enable);

#pragma endregion

#pragma region InertiaFixes

void InertiaFixes();

#pragma endregion

#pragma region AirTauntStuff

void ToggleRoyalguardForceJustFrameRelease(bool enable);
void OverrideTauntInAir(bool enable);
void AirTauntToggleController(byte8* actorBaseAddr);

#pragma endregion

#pragma region Fixing

void CerberusCrashFixPart2(bool enable);
void ToggleM6CrashFix(bool enable);
void ToggleTempFixHighFPSEnigmaShls(bool enable);
void MenuScrollTapSpeedFix(bool enable);
void KillTurnRateTruncation(bool enable);

#pragma endregion

# pragma region Enemy

void DisableEnemyTargetting1PPosition(bool enable);
void ToggleDisableSoulEaterInvis(bool enable);
void SetEnemyDTMode(uint8 mode);
void DisableRegularEnemyAttacks(bool enable);

#pragma endregion

# pragma region Level

void DisableDoorsInstancing(bool enable);

#pragma endregion

#pragma region Damage

void StopDamageToCerberus(bool enable);
void ReduceAirTornadoDamage(bool enable);
void ReduceArtemisProjectileDamage(bool enable);

#pragma endregion

#pragma region HudStuff

void SetRebOrbCounterDurationTillFadeOut(bool enable, float duration);
void ToggleHideLockOn(bool enable);

#pragma endregion

}

#pragma endregion