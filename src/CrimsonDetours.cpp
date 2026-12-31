// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include <algorithm>
#include <windows.h>
#include <thread>
#include <chrono>
#include "CrimsonEnemyAITarget.hpp"
#include "Core/Core.hpp"
#include <stdio.h>
#include "Utility/Detour.hpp"
#include <intrin.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "CrimsonUtil.hpp"
#include "DMC3Input.hpp"
#include "CrimsonInput.hpp"
#include "Global.hpp"
#include "Global/HooksBase.hpp"

#include "Core/Macros.h"
#include "Config.hpp"
#include <iostream>
#include "CrimsonPatches.hpp"
#include "CrimsonLDK.hpp"
#include "CrimsonCameraController.hpp"
#include "Actor.hpp"
#include "CrimsonOnTick.hpp"
#include "CrimsonEfk.hpp"
#include "CrimsonSplitscreen.hpp"
#include "Graphics.hpp"
#include "HUD.hpp"
#include "CrimsonHUD.hpp"
#include "CrimsonEfkPreload.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonAnimation.hpp"
#include "Internal.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonFastcallDetours.hpp"
#include "CrimsonDarkslayer.hpp"
#include "CrimsonShootingStar.hpp"
#include "CrimsonAerialTweaks.hpp"
#include "CrimsonSDL.hpp"
#include "CrimsonVibration.hpp"
#include <cstring>
#include "CrimsonGameplay.hpp"
#include "CrimsonYamato.hpp"
#include "DMC3VideoAudio.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonButtonPrompts.hpp"
#include "CrimsonMouseMenu.hpp"
#include "CrimsonMouse.hpp"
#include "CrimsonMouseCamera.hpp"
#include "CrimsonStageInteraction.hpp"
#include "CrimsonRevive.hpp"
#include "CrimsonReviveCollision.hpp"
#include "CrimsonCollisionDebug.hpp"
#include "CrimsonFX.hpp"

namespace CrimsonDetours {

bool g_DarkslayerJdcSettingsHooksReady = false;
bool g_DimensionSlashCancelHookReady = false;
bool g_DimensionSlashDamageHookReady = false;
bool g_DimensionSlashImpactHookReady = false;
bool g_JudgementCutVFXHookReady = false;

	extern "C" {
		std::uint64_t g_appBaseAddr;
		std::uint64_t g_ButtonPromptTexture_ReturnAddr;
		std::uint64_t g_ButtonPromptTexture_Fixup;
		void (*g_ButtonPromptTexture_Callback)(GfxTexture*);
		void ButtonPromptTextureDetour();

		// ReduceInputLatency
		std::uint64_t g_ReduceInputLatencyPace_ReturnAddr;
		std::uint64_t g_ReduceInputLatencyPace_Call;
		void ReduceInputLatencyPaceDetour();
		std::uint64_t g_ReduceInputLatencyRender_Ctx;
		std::uint64_t g_ReduceInputLatencyRender_FrameCall;
		std::uint64_t g_ReduceInputLatencyRender_LoopTopAddr;
		void ReduceInputLatencyRenderDetour();

		// SampleMod
		std::uint64_t g_SampleMod_ReturnAddr1;
		//void SampleModDetour1();

		// GuardGravity
		std::uint64_t g_GuardGravity_ReturnAddr;
		void GuardGravityDetour();

		// AddToMirageGauge
		std::uint64_t g_AddToMirageGauge_ReturnAddr;
		void AddToMirageGaugeDetour();
		void* g_AddToMirageGaugeCall;

		// ScaleDoppelgangerFluxAlpha
		std::uint64_t g_ScaleDoppelgangerFluxAlpha_ReturnAddr;
		decltype(&CrimsonFX::ScaleDoppelgangerFluxAlpha) g_ScaleDoppelgangerFluxAlpha_Call;
		void ScaleDoppelgangerFluxAlphaDetour();

		// ResetAirStingerOnLanding
		std::uint64_t g_ResetAirStingerOnLanding_ReturnAddr;
		decltype(&CrimsonGameplay::ResetAirStingerOnLanding) g_ResetAirStingerOnLanding_Call;
		void ResetAirStingerOnLandingDetour();

		// CharacterSwitchEffects
		std::uint64_t g_CharacterSwitchEffects_NevanGlow_ReturnAddr;
		std::uint64_t g_CharacterSwitchEffects_NevanMotion_ReturnAddr;
		std::uint64_t g_CharacterSwitchEffects_NevanMotion_Pose1Addr;
		std::uint64_t g_CharacterSwitchEffects_NevanMotion_InactiveAddr;
		std::uint64_t g_CharacterSwitchEffects_DTFluxVisibility_ReturnAddr;
		std::uint64_t g_CharacterSwitchEffects_DTFluxVisibility_SkipAddr;
		std::uint64_t g_CharacterSwitchEffects_DTInitialMatrix_ReturnAddr;
		decltype(&CrimsonFX::IsInactiveCharacterEffectOwner) g_CharacterSwitchEffects_IsInactiveOwner_Call;
		void CharacterSwitchNevanGlowDetour();
		void CharacterSwitchNevanMotionDetour();
		void CharacterSwitchDTFluxVisibilityDetour();
		void CharacterSwitchDTInitialMatrixDetour();

		// MistPass
		uintptr_t g_MistPass_ReturnAddr;
		uintptr_t g_MistPass_SkipAddr;
		uintptr_t g_MistPass_MaskAddr;
		bool g_MistPass_Disable = false;
		void MistPassDetour();

		// ConsecutiveDirectionalMoves
		uintptr_t g_ConsecutiveDirectionalMoves_ReturnAddr;
		uintptr_t g_ConsecutiveDirectionalMoves_SkipAddr;
		bool g_ConsecutiveDirectionalMoves_Full = false;
		bool g_ConsecutiveDirectionalMoves_Bypassed = false;
		void ConsecutiveDirectionalMovesDetour();

		std::uint64_t g_ActorHitOverlay_ReturnAddrs[4];
		decltype(&ApplyHitModelEffect) g_ActorHitOverlay_Call;
		void ActorHitResetOverlayDetour();
		void ActorHitFadeOverlayDetour();
		void ActorHitSetOverlayDetour();
		void ActorHitFlashOverlayDetour();

		// FixShadowDepthCopyQuad
		std::uint64_t g_FixShadowDepthCopyQuad_ReturnAddr;
		std::uint64_t g_FixShadowDepthCopyQuadAddr;
		void FixShadowDepthCopyQuadDetour();

		// EnableAirTaunt
		std::uint64_t g_EnableAirTaunt_ReturnAddr;
		std::uint64_t g_EnableAirTaunt_ConditionalAddr;
		std::uint64_t g_EnableAirTaunt_ConditionalAddr2;
		std::uint64_t g_EnableAirTaunt_ForceAddr;
		void EnableAirTauntDetour();

		// SetAirTaunt
		std::uint64_t g_SetAirTaunt_ReturnAddr;
		std::uint64_t g_SetAirTaunt_Call;
		void SetAirTauntDetour();
		void* g_SetAirTauntEcstasyCheckCall;
		void* g_SetAirTauntShootingStarCheckCall;
		void* g_EnableAirTauntShootingStarCheckCall;

		// Shooting Star
		std::uint64_t g_ShootingStarRavePerFrame_ReturnAddr;
		std::uint64_t g_ShootingStarRavePerFrame_SkipAddr;
		void* g_ShootingStarRavePerFrameCheckCall;
		std::uint64_t g_ShootingStarRaveVfx_ReturnAddr;
		std::uint64_t g_ShootingStarRaveVfx_Call;
		void* g_ShootingStarRaveVfxCheckCall;
		std::uint64_t g_ShootingStarYamatoCall_Trampoline;
		std::uint64_t g_ShootingStarYamatoCall_ContinueAddr;
		void* g_ShootingStarYamatoCallCheckCall;
		std::uint64_t g_ShootingStarFall_ReturnAddr;
		std::uint64_t g_ShootingStarFall_Call;
		void* g_ShootingStarFallPrepareCall;
		std::uint64_t g_ShootingStarRaveAnim_ReturnAddr;
		std::uint64_t g_ShootingStarRaveAnim_Call;
		void* g_ShootingStarRaveAnimCheckCall;
		std::uint64_t g_ShootingStarStartX_ReturnAddr;
		std::uint64_t g_ShootingStarStartX_Call;
		void* g_ShootingStarStartXCheckCall;
		std::uint64_t g_ShootingStarStartY_ReturnAddr;
		std::uint64_t g_ShootingStarStartY_Call;
		void* g_ShootingStarStartYCheckCall;
		std::uint64_t g_ShootingStarTravel_ReturnAddr;
		void* g_ShootingStarTravelCheckCall;
		std::uint64_t g_ShootingStarCollisionSpawn_ReturnAddr;
		void* g_ShootingStarCollisionSpawnCheckCall;
		std::uint64_t g_ShootingStarInertiaZero_ReturnAddr;
		std::uint64_t g_ShootingStarInertiaZero_SkipAddr;
		void* g_ShootingStarInertiaZeroCheckCall;
		void ShootingStarRavePerFrameDetour();
		void ShootingStarRaveVfxDetour();
		void ShootingStarYamatoCallDetour();

		// Aerial Tweaks
		void AerialTweaksVergilMovesControllerStub();
		void AerialTweaksRisingSunTravelStub();
		void AerialTweaksTriggerGravityStub();
		void AerialTweaksWhirlwindLaunchStub();
		void AerialTweaksRisingDragonLaunchStub();
		void AerialTweaksTryTriggerMoveStub();
		void AerialTweaksAirTrickStub();
		void ShootingStarFallTransitionDetour();
		void ShootingStarRaveAnimDetour();
		void ShootingStarStartXDetour();
		void ShootingStarStartYDetour();
		void ShootingStarTravelDetour();
		void ShootingStarCollisionSpawnDetour();
		void ShootingStarInertiaZeroDetour();

		// Sky Launch Detours (deprecated since 0.6, Dante's air taunt is now Ecstasy)
		// SkyLaunchForceRelease 
		std::uint64_t g_SkyLaunchForceRelease_ReturnAddr;
		void* g_skyLaunchForceReleaseCheckCall;
		void SkyLaunchForceReleaseDetour();

		// SkyLaunchKillRGConsumption
		void* g_skyLaunchCheckCall;
		std::uint64_t g_SkyLaunchKillRGConsumption_ReturnAddr;
		void SkyLaunchKillRGConsumptionDetour();

		// SkyLaunchKillReleaseLevel1
		std::uint64_t g_SkyLaunchKillReleaseLevel1_ReturnAddr;
		void SkyLaunchKillReleaseLevel1Detour();

		// SkyLaunchKillReleaseLevel2
		std::uint64_t g_SkyLaunchKillReleaseLevel2_ReturnAddr;
		void SkyLaunchKillReleaseLevel2Detour();

		// SkyLaunchKillReleaseLevel3
		std::uint64_t g_SkyLaunchKillReleaseLevel3_ReturnAddr;
		void SkyLaunchKillReleaseLevel3Detour();

		// SkyLaunchKillDamage
		std::uint64_t g_SkyLaunchKillDamage_ReturnAddr;
		void SkyLaunchKillDamageDetour();

		// SkyLaunchKillDamageToCerberus
		std::uint64_t g_SkyLaunchKillDamageCerberus_ReturnAddr;
		void SkyLaunchKillDamageCerberusDetour();

		// SkyLaunchKillDamageToShieldNevan
		void* g_skyLaunchCheckCall2;
		std::uint64_t g_SkyLaunchKillDamageShieldNevan_ReturnAddr;
		void SkyLaunchKillDamageShieldNevanDetour();

		// CreateEffect
		std::uint64_t createEffectRBXMov;
		std::uint64_t createEffectCallA;
		std::uint64_t createEffectCallB;
		//void _fastcall CreateEffectDetour(void* pPlayer, int effectBank, int effectId, int effectBoneIdx, uint32_t colo_u_r);

		// FixCrashCerberus
		std::uint64_t g_FixCrashCerberus_ReturnAddr;
		std::uint64_t g_FixCrashCerberus_PlayerStructAddr;
		void FixCrashCerberusDetour();

		// FixCrashVergilM3
		std::uint64_t g_FixCrashVergilM3_ReturnAddr;
		std::uint64_t g_FixCrashVergilM3_JumpAddr;
		void FixCrashVergilM3Detour();

		// FixCrashM5
		std::uint64_t g_FixCrashM5_ReturnAddr;
		std::uint64_t g_FixCrashM5_JmpAddr;
		std::uint64_t g_FixCrashM5_ReturnAddr2;
		std::uint64_t g_FixCrashM5_JmpAddr2;
		void FixCrashM5Detour();
		void FixCrashM5Detour2();

		//Cerb Damage fix
		std::uint64_t g_CerbDamageFix_ReturnAddr;
		std::uint64_t g_CerbDamageFix_JmpAddr;
		void CerbDamageFixDetour();

		// FixCrashArkhamPt2Grab
		std::uint64_t g_FixCrashArkhamPt2Grab_ReturnAddr1;
		void FixCrashArkhamPt2GrabDetour1();
		std::uint64_t g_FixCrashArkhamPt2Grab_ReturnAddr2;
		void FixCrashArkhamPt2GrabDetour2();
		std::uint64_t g_FixCrashArkhamPt2Grab_ReturnAddr3;
		void FixCrashArkhamPt2GrabDetour3();
		std::uint64_t g_FixCrashArkhamPt2Grab_ReturnAddr4;
		void FixCrashArkhamPt2GrabDetour4();
		std::uint64_t g_FixCrashArkhamPt2Grab_ReturnAddr5;
		void FixCrashArkhamPt2GrabDetour5();
		std::uint64_t g_FixCrashArkhamPt2Grab_ReturnAddr6;
		void FixCrashArkhamPt2GrabDetour6();

		// FixCrashArkhamPt2Doppel
		std::uint64_t g_FixCrashArkhamPt2Doppel_ReturnAddr1;
		std::uint64_t g_FixCrashArkhamPt2Doppel_CallAddr1;
		void FixCrashArkhamPt2DoppelDetour1();
		std::uint64_t g_FixCrashArkhamPt2Doppel_ReturnAddr2;
		std::uint64_t g_FixCrashArkhamPt2Doppel_CallAddr2;
		void FixCrashArkhamPt2DoppelDetour2();

		// FixVideoAudioDevice
		std::uint64_t g_FixVideoAudioDevice_ReturnAddr;
		std::uint64_t g_FixVideoAudioDevice_FailAddr;
		std::uint64_t g_FixVideoAudioDevice_ReinitReturnAddr;
		std::uint64_t g_FixVideoAudioDevice_DtorReturnAddr;
		std::uint64_t g_FixVideoAudioDevice_StartReturnAddr;
		void* g_FixVideoAudioDevice_Call;
		void* g_FixVideoAudioDevice_StopCall;
		void* g_FixVideoAudioDevice_StartCall;
		void FixVideoAudioDeviceDetour();
		void FixVideoAudioDeviceReinitDetour();
		void FixVideoAudioDeviceDtorDetour();
		void FixVideoAudioDeviceStartDetour();

		// FixMovieExtension
		std::uint64_t g_FixMovieExtension_ReturnAddr;
		std::uint64_t g_FixMovieExtension_ExtTail;
		void FixMovieExtensionDetour();

		// Ultrawide
		std::uint64_t g_UltrawideCamera_ReturnAddr;
		std::uint64_t g_UltrawideText_ReturnAddr;
		std::uint64_t g_UltrawideMovie_ReturnAddr;
		float g_UltrawideAspect = 1.0f;
		float g_UltrawideInvAspect = 1.0f;
		float g_UltrawideHudY = 1.0f;
		float g_UltrawideCameraBase = 0.0f;
		float g_UltrawideCameraWritten = 0.0f;
		void UltrawideCameraDetour();
		void UltrawideTextDetour();
		void UltrawideMovieDetour();

		// CullingFix
		std::uint64_t g_CullingFix_ReturnAddr;
		float g_CullingFixScale = 1.4f;
		void CullingFixDetour();

		// EnsureAirRisingDragonLaunch
		std::uint64_t g_EnsureAirRisingDragonLaunch_ReturnAddr;
		std::uint64_t g_EnsureAirRisingDragonLaunch_JmpAddr;
		void EnsureAirRisingDragonLaunchDetour();

		// AdjustAirRisingDragonLaunchHeight
		std::uint64_t g_AdjustAirRisingDragonLaunchHeight_ReturnAddr;
		void* g_AdjustAirRisingDragonLaunchHeight_FuncCall;
		void AdjustAirRisingDragonLaunchHeightDetour();

		// AdjustAirWhirlwindLaunchHeight
		std::uint64_t g_AdjustAirWhirlwindLaunchHeight_ReturnAddr;
		void* g_AdjustAirWhirlwindLaunchHeightCheckCall;
		void AdjustAirWhirlwindLaunchHeightDetour();

		// HoldToCrazyCombo
		std::uint64_t g_HoldToCrazyCombo_ReturnAddr;
		void HoldToCrazyComboDetour();
		std::uint64_t g_holdToCrazyComboConditionalAddr;
		void* holdToCrazyComboCall;

		// ConvertGuardBreakIntoNormalBlock: for DT-Infused Royalguard
		std::uint64_t g_GuardBreakToNormalBlock_ReturnAddr;
		void GuardBreakToNormalBlockDetour();
		void* g_GuardBreakToNormalBlockCheckCall;

		// DisableStaggerRoyalguard: for DT-Infused Royalguard
		std::uint64_t g_DisableStagger_ReturnAddr;
		std::uint64_t g_DisableStagger_ConditionalAddr;
		void DisableStaggerRoyalguardDetour();
		void* g_DisableStaggerCheckCall;

		// ToggleTakeDamage: for DT-Infused Royalguard
		std::uint64_t g_ToggleTakeDamage_ReturnAddr;
		void ToggleTakeDamageDetour();
		void* g_ToggleTakeDamageCheckCall;

		// DisableDriveHold
		std::uint64_t g_DisableDriveHold_ReturnAddr;
		void DisableDriveHoldDetour();

		// HideStyleRankHUD
		std::uint64_t g_HideStyleRankHUD_JumpAddr;
		void HideStyleRankHUDDetour();

		// HudHPSeparation
		std::uint64_t g_HudHPSeparation_ReturnAddr;
		void HudHPSeparationDetour();

		// HudStyleBarPos
		std::uint64_t g_HudStyleBarPos_ReturnAddr;
		float g_HudStyleBarPosX;
		float g_HudStyleBarPosY;
		void HudStyleBarPosDetour();

		// CustomCameraPositioning
		std::uint64_t g_CustomCameraPos_ReturnAddr;
		float* g_CustomCameraPos_NewPosAddr = nullptr;
		void CustomCameraPositioningDetour();

		// CustomCameraSensitivity
		std::uint64_t g_CameraSensitivity_ReturnAddr1;
		std::uint64_t g_CameraSensitivity_ReturnAddr2;
		float* g_CameraSensitivity_NewSensAddr = nullptr;
		void CameraSensitivityDetour1();
		void CameraSensitivityDetour2();

		// CamHittingWall
		std::uint64_t g_CamHittingWall_ReturnAddr;
		void CamHittingWallDetour();
		bool* g_CamHittingWall_ConditionalAddr = nullptr;

		// CutsceneCameraFOV
		std::uint64_t g_CutsceneCameraFOV_ReturnAddr;
		float* g_CutsceneCameraFOV_MultiplierAddr = nullptr;
		std::uint64_t g_CutsceneCameraFOV_GameplayReturnAddr;
		std::uint64_t g_CutsceneCameraFOV_PreviewReturnAddr;
		void CutsceneCameraFOVDetour();

		// ConfirmSetAction
		std::uint64_t g_ConfirmSetAction_ReturnAddr;
		std::uint64_t g_ConfirmSetAction_FuncCall;
		void ConfirmSetActionDetour();
		void* g_ConfirmSetActionCheckCall;

		// RerouteRedOrbsCounterAlpha
		std::uint64_t g_RerouteRedOrbsCounterAlpha_ReturnAddr1;
		std::uint64_t g_RerouteRedOrbsCounterAlpha_ReturnAddr2;
		std::uint64_t g_RerouteRedOrbsCounterAlpha_ReturnAddr3;
		std::uint64_t g_RerouteRedOrbsCounterAlpha_ReturnAddr4;
		std::uint64_t g_RerouteRedOrbsCounterAlpha_VariableAddr;
		void RerouteRedOrbsCounterAlphaDetour1();
		void RerouteRedOrbsCounterAlphaDetour2();
		void RerouteRedOrbsCounterAlphaDetour3();
		void RerouteRedOrbsCounterAlphaDetour4();

		// FreeformSoftLockHelper
		std::uint64_t g_FreeformSoftLockHelper_ReturnAddr;
		void FreeformSoftLockHelperDetour();

		// DMC4/5LockOnDirection
		std::uint64_t g_DMC4LockOnDirection_ReturnAddr;
		void DMC4LockOnDirectionDetour();
		void* g_DMC4LockOnDirectionCall;

		// InterceptCollisions
		std::uint64_t g_InterceptCollisions_ReturnAddr;
		void InterceptCollisionsDetour();
		void* g_InterceptCollisionsCall;

		// CollisionDebugCapture
		std::uint64_t g_CollisionDebugCapture_DisabledAddr;
		std::uint64_t g_CollisionDebugCapture_EnabledAddr;
		decltype(&CrimsonCollisionDebug::CaptureCollisionLists) g_CollisionDebugCaptureCall;
		void CollisionDebugCaptureDetour();

		// FasterTurnRate
		std::uint64_t g_TurnRateFix_ReturnAddr;
		void TurnRateFixDetour();

		// FixFPSSpeedIssues
		std::uint64_t g_FixFPSSpeedIssues_ReturnAddr;
		void FixFPSSpeedIssuesDetour();
		void* g_FixFPSSpeedIssuesCall;

		// StyleRankHUDNoFadeout
		std::uint64_t g_StyleRankHudNoFadeout_ReturnAddr;
		void StyleRankHudNoFadeoutDetour();

		// ShootRemapDown
		std::uint64_t g_ShootRemapDown_ReturnAddr;
		void ShootRemapDownDetour();
		std::uint64_t g_ShootRemapHold_ReturnAddr;
		//void ShootRemapHoldDetour();
		std::uint16_t g_ShootRemap_NewMap;

		// VergilNeutralTrick
		std::uint64_t g_VergilNeutralTrick_ReturnAddr;
		//void VergilNeutralTrickDetour();

		// Artemis Instant Full Charge
		void ArtemisShotStartGroundDetour();
		std::uint64_t g_ArtemisShotStartGround_ReturnAddr;
		void ArtemisShotStartAirDetour();
		std::uint64_t g_ArtemisShotStartAir_ReturnAddr;
		void ArtemisAirFireGateDetour();
		std::uint64_t g_ArtemisAirFireGate_ReturnAddr;
		std::uint64_t g_ArtemisAirFireGate_SkipAddr;
		void* g_ArtemisAirFireGate_Call;
		void* g_ArtemisInstantCharge_FillCall;

		// Multiplayer Game Over
		void MultiplayerGameOverCheckDetour();
		std::uint64_t g_MultiplayerGameOverCheck_ReturnAddr;
		std::uint64_t g_MultiplayerGameOverCheck_SkipPauseAddr;
		std::uint64_t g_MultiplayerGameOverCheck_PauseCheckAddr;
		void* g_MultiplayerGameOverCheck_Call;
		void* g_MultiplayerPauseCheck_Call;
		void MultiplayerRoomUpdatesDetour();
		std::uint64_t g_MultiplayerRoomUpdates_ReturnAddr;
		std::uint64_t g_MultiplayerRoomUpdates_SkipAddr;
		void* g_MultiplayerRoomUpdates_Call;

		void MultiplayerLiftFirstDetour();
		void MultiplayerLiftSecondDetour();
		std::uint64_t g_MultiplayerLiftFirst_ReturnAddr;
		std::uint64_t g_MultiplayerLiftFirst_NullAddr;
		std::uint64_t g_MultiplayerLiftSecond_ReturnAddr;
		std::uint64_t g_MultiplayerLiftSecond_NullAddr;
		PlayerActorData* (*g_MultiplayerLift_SelectPlayer)(ActorDataBase*, PlayerActorData*);

		// GreenOrbsMultiplayerRegen
		void GreenOrbsMPRegenDetour();
		std::uint64_t g_GreenOrbsMPRegen_ReturnAddr;
		void* g_GreenOrbsMPRegen_Call;

		// PortalsHide
		void PortalsHideDetour();
		std::uint64_t g_PortalsHide_ReturnAddr;

		// PortalsMute
		void PortalsMuteDetour();
		std::uint64_t g_PortalsMute_ReturnAddr;
		// StyleLevellingCCSFix
		void StyleLevellingCCSFixDetour1();
		std::uint64_t g_StyleLevellingCCSFix_ReturnAddr1;
		void* g_StyleLevellingCCSFix_CheckCall1;
		void StyleLevellingCCSFixDetour2();
		std::uint64_t g_StyleLevellingCCSFix_ReturnAddr2;
		void* g_StyleLevellingCCSFix_CheckCall2;

		// DanteTrickAlterations
		std::uint64_t g_DanteTrickAlter_ReturnAddr1;
		void DanteTrickAlterationsDetour1();
		std::uint64_t g_DanteTrickAlter_ReturnAddr2;
		void DanteTrickAlterationsDetour2();
		std::uint64_t g_DanteTrickAlter_ReturnAddr3;
		void DanteTrickAlterationsDetour3();
		std::uint64_t g_DanteTrickAlter_ReturnAddr4;
		void DanteTrickAlterationsDetour4();

		// ShotgunShlSpawnAnglePointBlank
		std::uint64_t g_ShotgunShlSpawnAnglePointBlank_ReturnAddr1;
		void ShotgunShlSpawnAnglePointBlankDetour();
		std::uint64_t g_ShotgunShlSpawnAnglePointBlank_ReturnAddr2;
		void ShotgunShlSpawnAnglePointBlankDetour2();
		void* g_ShotgunShlSpawnAnglePointBlankCheckCall;
		std::uint64_t g_ShotgunShlSpawnAnglePointBlankLockedOnEnemyJmp;

		// PointBlankShotgunFire
		std::uint64_t g_PointBlankShotgunFire_ReturnAddr;
		void PointBlankShotgunFireDetour();
		std::uint64_t g_PointBlankShotgunFireOgCall;
		std::uint64_t g_PointBlankShotgunFireTailCall_ReturnAddr;
		void PointBlankShotgunFireTailCallDetour();
		void* g_PointBlankShotgunFireDelayCall;
		std::uint64_t g_PointBlankShotgunCancelAnimTailCall;

		// JudgementCutDetours
		std::uint64_t g_JudgementCutSpeed_ReturnAddr;
		void JudgementCutSpeedDetour();
		std::uint64_t g_JudgementCutStartDelayCall;
		std::uint64_t g_JudgementCutSpawnCollisionCall;
		void* g_JudgementCutCheckJustFrameCall;

		std::uint64_t g_JudgementCutVFX_ReturnAddr;
		std::uint64_t g_JudgementCutVFX_ReturnAddr2;
		void JudgementCutVFXDetour();
		std::uint64_t g_JudgementCutRegularVFXCall;
		void* g_JudgementCutVFXDispatchCall;
		uint8 g_JudgementCutReworkEnabled = 0;

		std::uint64_t g_JudgementCutPosition_ReturnAddr;
		void JudgementCutPositionDetour();
		void* g_JudgementCutSetPositionCall;

		std::uint64_t g_JudgementCutUpdate_ReturnAddr;
		void JudgementCutUpdateDetour();
		void* g_JudgementCutUpdateCall;

		std::uint64_t g_JudgementCutDamageData_ReturnAddr;
		void JudgementCutDamageDataDetour();
		void* g_JudgementCutDamageDataCall;

		// Darkslayer Dimension Slash incoming-hit i-frames
		std::uint64_t g_DimensionSlashInvuln_ReturnAddr;
		void DarkslayerInvulnDetour();
		void* g_DimensionSlashInvulnCall;

		// Darkslayer Dimension Slash attack cancel route
		std::uint64_t g_DimensionSlashCancel_ReturnAddr;
		std::uint64_t g_DimensionSlashCancel_NeutralAddr;
		std::uint64_t g_DimensionSlashCancel_SkipAddr;
		std::uint64_t g_DimensionSlashCancel_TryMoveAddr;
		void DarkslayerDimensionSlashCancelDetour();
		void* g_DimensionSlashCancel_RouteCall;

		// Darkslayer aerial Dimension Slash ledge branch
		std::uint64_t g_DimensionSlashLedge_ReturnAddr;
		std::uint64_t g_DimensionSlashLedge_TakenAddr;
		void DarkslayerDimensionSlashLedgeDetour();

		// Darkslayer Dimension Slash JDC settings
		byte8* g_DarkslayerJdcVergilCharSettings = nullptr;
		byte8* g_DarkslayerJdcSpawnSettings = nullptr;
		std::uint64_t g_DarkslayerJdcRadius_ReturnAddr;
		std::uint64_t g_DarkslayerJdcStartupDelay_ReturnAddr;
		std::uint64_t g_DarkslayerJdcActiveDelay_ReturnAddr;
		void DarkslayerJdcRadiusDetour();
		void DarkslayerJdcStartupDelayDetour();
		void DarkslayerJdcActiveDelayDetour();

		// Darkslayer Dimension Slash JDC collision impact
		std::uint64_t g_DimensionSlashImpact_ReturnAddr;
		void DarkslayerDimensionSlashImpactDetour();
		void* g_DimensionSlashImpactCall;

		// Darkslayer Rave native effects
		std::uint64_t g_DarkslayerRaveEffects_ReturnAddr;
		decltype(&CrimsonDarkslayer::InitRaveEffects) g_DarkslayerRaveEffectsCall;
		void DarkslayerRaveEffectsDetour();

		// DTMustStyleArmor
		std::uint64_t g_DTMustStyleArmor_ReturnAddr;
		void DTMustStyleArmorDetour();
		void* g_DTMustStyleArmor_CheckCall1;
		void* g_DTMustStyleArmor_CheckCall2;

		// CheckScreenBreak
		std::uint64_t g_CheckScreenBreak_ReturnAddr;
		void CheckScreenBreakDetour();

		// CheckMissionResultScreen
		std::uint64_t g_CheckMissionResultScreen_ReturnAddr1;
		std::uint64_t g_CheckMissionResultScreen_ReturnAddr2;
		std::uint64_t g_CheckMissionResultScreen_ReturnAddr3;
		std::uint64_t g_CheckMissionResultScreen_ReturnAddr4;
		std::uint64_t g_CheckMissionResultScreen_TargetAddr1;
		std::uint64_t g_CheckMissionResultScreen_TargetAddr2;
		std::uint64_t g_CheckMissionResultScreen_TargetAddr3;
		std::uint64_t g_CheckMissionResultScreen_TargetAddr4;
		void CheckMissionResultScreenDetour1();
		void CheckMissionResultScreenDetour2();
		void CheckMissionResultScreenDetour3();
		void CheckMissionResultScreenDetour4();
		void* g_ApplyMultiplayerStylishPtsAverageCall;

		// CheckMissionResultBPScreen
		std::uint64_t g_CheckMissionResultBPScreen_ReturnAddr1;
		std::uint64_t g_CheckMissionResultBPScreen_ReturnAddr2;
		std::uint64_t g_CheckMissionResultBPScreen_ReturnAddr3;
		std::uint64_t g_CheckMissionResultBPScreen_ReturnAddr4;
		std::uint64_t g_CheckMissionResultBPScreen_TargetAddr1;
		std::uint64_t g_CheckMissionResultBPScreen_TargetAddr2;
		std::uint64_t g_CheckMissionResultBPScreen_TargetAddr3;
		std::uint64_t g_CheckMissionResultBPScreen_TargetAddr4;
		void CheckMissionResultBPScreenDetour1();
		void CheckMissionResultBPScreenDetour2();
		void CheckMissionResultBPScreenDetour3();
		void CheckMissionResultBPScreenDetour4();

		// CheckTotalResultsScreen
		std::uint64_t g_CheckTotalResultsScreen_ReturnAddr;
		void CheckTotalResultsScreenDetour();

		// NoAirLunarPhaseLift
		std::uint64_t g_NoAirLunarPhaseLift_ReturnAddr;
		void NoAirLunarPhaseLiftDetour();
		void* g_NoAirLunarPhaseLiftCheckCall;

		// ChargeMechanicsCPlayer
		std::uint64_t g_ChargeMechanicsCPlayer_ReturnAddr;
		std::uint64_t g_ChargeMechanicsCPlayer_ConstAddr;
		void ChargeMechanicsCPlayerDetour();
		void* g_ChargeMechanicsCPlayerCheckCall;

		// Shotgun charge flash
		std::uint64_t g_SyncShotgunChargeFlash_ReturnAddr;
		std::uint64_t g_SyncShotgunChargeFlash_SkipAddr;
		decltype(&CrimsonGameplay::SyncShotgunChargeFlash) g_SyncShotgunChargeFlashCall;
		void SyncShotgunChargeFlashDetour();

		// CItemOrbPickupAllPlayers
		std::uint64_t g_CItemOrbPickupAllPlayers_ReturnAddr;
		std::uint64_t g_CItemOrbPickupAllPlayers_ReturnAddr2;
		std::uint64_t g_CItemOrbPickupAllPlayers_BoneMatrixCall;
		void CItemOrbPickupAllPlayersDetour();
		void CItemOrbPickupAllPlayersDetour2();
		void* g_CItemOrbPickupAllPlayersCheckCall;

		// FasterSummonedSwords
		std::uint64_t g_FasterSummonedSwords_ReturnAddr;
		void* g_FasterSummonedSwordsShootingStarCheckCall;
		void FasterSummonedSwordsDetour();

		// SummonedSwordsFormationShortcuts
		std::uint64_t g_SummonedSwordsFormationShortcuts_ReturnAddr;
		void SummonedSwordsFormationShortcutsDetour();
		void* g_SummonedSwordsFormationShortcutsCheckCall;

		// StormSwordsDownedEnemyFix
		std::uint64_t g_StormSwordsDownedEnemyFix_ReturnAddr;
		void StormSwordsDownedEnemyFixDetour();

		// FixMPXinputVibration
		std::uint64_t g_FixMPXinputVibration_ReturnAddr;
		void FixMPXinputVibrationDetour();
		std::uint64_t g_FixMPXinputVibration_CallAddr;
		decltype(&CrimsonVibration::SubmitNative) g_SubmitNativeVibration;

		// KillWeaponMotionState
		std::uint64_t g_KillWeaponMotionState_ReturnAddr;
		void KillWeaponMotionStateDetour();
		void* g_KillWeaponMotionStateCheckCall;

		// KillWeaponMotionEffect
		std::uint64_t g_KillWeaponMotionEffect_ReturnAddr;
		void KillWeaponMotionEffectDetour();
		void* g_KillWeaponMotionEffectCheckCall;

		// AirTauntRoseSwingDetours:
		// SwingRoseAirTauntInertiaAndSpawnShl
		std::uint64_t g_SwingRoseAirTauntInertiaAndSpawnShl_ReturnAddr;
		std::uint64_t g_SwingRoseAirTauntInertiaAndSpawnShl_ActiveModelIndexCall;
		std::uint64_t g_SwingRoseAirTauntInertiaAndSpawnShl_ShlSpawnCall;
		void SwingRoseAirTauntInertiaAndSpawnShlDetour();
		void* g_SwingRoseAirTauntInertiaAndSpawnShlCheckCall;
		void* g_SwingRoseAirTauntInertiaAndSpawnShl_SpawnDelayStartCall;
		void* g_SwingRoseAirTauntInertiaAndSpawnShl_StartXCall;
		std::uint64_t g_SwingRoseAirTauntInertiaAndSpawnShl_Call;
		void SpawnNevanShlRose(uintptr_t playerAddr);
		// SwingRoseAirTauntYInertia
		std::uint64_t g_SwingRoseAirTauntYInertia_ReturnAddr;
		void* g_SwingRoseAirTauntYInertia_CheckCall;
		std::uint64_t g_SwingRoseAirTauntYInertia_Call;
		void SwingRoseAirTauntYInertiaDetour();
		// Ecstasy gravity and fall transition
		std::uint64_t g_EcstasyGravity_ReturnAddr;
		std::uint64_t g_EcstasyGravity_Call;
		void* g_EcstasyGravity_UpdateCall;
		void EcstasyGravityDetour();
		std::uint64_t g_EcstasyFall_ReturnAddr;
		std::uint64_t g_EcstasyFall_Call;
		void* g_EcstasyFall_PrepareCall;
		void EcstasyFallTransitionDetour();
		// NevanShlMarkRoseMode
		std::uint64_t g_NevanShlMarkRoseMode_ReturnAddr;
		void* g_NevanShlMarkRoseMode_CheckCall;
		void NevanShlMarkRoseModeDetour();
		// NevanShlSetToTravel
		std::uint64_t g_NevanShlSetToTravel_ReturnAddr;
		void NevanShlSetToTravelDetour();
		// NevanRoseShlBoneOverride
		std::uint64_t g_NevanRoseShlBoneOverride_ReturnAddr;
		std::uint64_t g_NevanRoseShlBoneOverrideY_ReturnAddr;
		void NevanRoseShlBoneOverrideDetour();
		void NevanRoseShlBoneOverrideYDetour();

		// FixNevanShlPlayerSpawn
		std::uint64_t g_FixNevanShlPlayerSpawn_ReturnAddr1;
		std::uint64_t g_FixNevanShlPlayerSpawn_ReturnAddr2;
		void FixNevanShlPlayerSpawnDetour1();
		void FixNevanShlPlayerSpawnDetour2();

		// ScreenShakeDetours
		std::uint64_t g_ScreenShakeDetours_ReturnAddr;
		std::uint64_t g_ScreenShakeDetours_ScreenShakeCallAddr;
		void ScreenShakeDetoursDetour();
		void* g_ScreenShakeDetoursCheckCall;

		// SplitScreenShakeUpdate
		std::uint64_t g_SplitScreenShakeUpdate_ReturnAddr;
		void* g_SplitScreenShakeUpdate_Call;
		void SplitScreenShakeUpdateDetour();

		// VergilHitDamage
		std::uint64_t g_VergilHitDamage_ReturnAddr;
		decltype(&CrimsonFastcallDetours::DispatchVergilHitDamage) g_VergilHitDamage_Call;
		void VergilHitDamageDetour();

		// AdjudicatorWeaponMatch
		std::uint64_t g_AdjudicatorWeaponMatch_ReturnAddr;
		decltype(&CrimsonStageInteraction::AdjudicatorWeaponMatch) g_AdjudicatorWeaponMatch_Call;
		void AdjudicatorWeaponMatchDetour();

		// BossHUD2Capture
		std::uint64_t g_BossHUD2Capture_ReturnAddr;
		void* g_BossHUD2Capture_Call;
		void BossHUD2CaptureDetour();

		// KillNevanRoseShlFX1
		std::uint64_t g_KillNevanRoseShlFX1_ReturnAddr;
		void KillNevanRoseShlFX1Detour();

		// KillNevanRoseShlFX2
		std::uint64_t g_KillNevanRoseShlFX2_ReturnAddr;
		std::uint64_t g_KillNevanRoseShlFX2_SFXCall;
		void KillNevanRoseShlFX2Detour();
		void* g_NevanRoseShl_ScaleTravelVelocityCall;

		// KillNevanRoseShlEnemyTracking
		std::uint64_t g_KillNevanRoseShlEnemyTracking_ReturnAddr;
		std::uint64_t g_KillNevanRoseShlEnemyTracking_JumpAddr;
		void KillNevanRoseShlEnemyTrackingDetour();
		void* g_NevanRoseShl_RoseEfkVFXCall;

		// FireNevanRoseShlVFX
		std::uint64_t g_FireNevanRoseShlVFX_ReturnAddr;
		void FireNevanRoseShlVFXDetour();

		// MaxNevanShlDistance
		std::uint64_t g_MaxNevanShlDistance_ReturnAddr;
		std::uint64_t g_MaxNevanShlDistance_OgDistanceAddr;
		void MaxNevanShlDistanceDetour();
		void* g_MaxNevanShlDistanceCheckCall;
	
		// FireNevanRoseShlDestroyFX
		std::uint64_t g_FireNevanRoseShlDestroyFX_ReturnAddr;
		std::uint64_t g_FireNevanRoseShlDestroyFX_OgCall;
		void FireNevanRoseShlDestroyFXDetour();
		void* g_NevanRoseShl_RoseEfkHitFXCall;
		// NevanRoseShlExpireFX
		std::uint64_t g_NevanRoseShlExpireFX_ReturnAddr;
		void* g_NevanRoseShlExpireFX_HitFXCall;
		void NevanRoseShlExpireFXDetour();

		// MenuTextRect
		std::uint64_t g_MenuTextRect_ReturnAddr;
		std::uint64_t g_MenuTextRect_Call;
		void MenuTextRectDetour();

		// MenuTextSegmentBegin
		std::uint64_t g_MenuTextSegmentBegin_ReturnAddr;
		std::uint64_t g_MenuTextSegmentBegin_Call;
		void MenuTextSegmentBeginDetour();

		// MouseButtons
		std::uint64_t g_MouseButtons_ReturnAddr;
		std::uint64_t g_MouseButtons_Call;
		void MouseButtonsDetour();

		// MouseCameraYaw
		std::uint64_t g_MouseCameraYaw_ReturnAddr;
		std::uint64_t g_MouseCameraYaw_Call;
		void MouseCameraYawDetour();

		// CameraRecenterYaw
		std::uint64_t g_CameraRecenterYaw_ReturnAddr;
		std::uint64_t g_CameraRecenterYaw_Call;
		void CameraRecenterYawDetour();

		// SkipCutscenes
		bool g_SkipCutscenes_Enabled;
		bool g_SkipCutscenes_Active;
		std::uint64_t g_SkipCutscenesFontRelease_ReturnAddr;
		std::uint64_t g_SkipCutscenesFontLoad_ReturnAddr;
		std::uint64_t g_SkipCutscenesPlay_ReturnAddr;
		std::uint64_t g_SkipCutscenesEnd_ReturnAddr;
		void SkipCutscenesFontReleaseDetour();
		void SkipCutscenesFontLoadDetour();
		void SkipCutscenesPlayDetour();
		void SkipCutscenesEndDetour();

		// ClassicWeaponHudAlpha
		std::uint64_t g_ClassicWeaponHudAlpha_ReturnAddr;
		int16 g_ClassicWeaponHudAlphaDelta = -16;
		void ClassicWeaponHudAlphaDetour();
}

bool g_HoldToCrazyComboFuncA(PlayerActorData& actorData, uint16 stepBind) {
    using namespace ACTION_DANTE;

	uint8 playerIndex = (activeConfig.Actor.enable) ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = (activeConfig.Actor.enable) ? actorData.newEntityIndex : (actorData.isClone ? 1 : 0);

    auto tiltDirection = GetRelativeTiltDirection(actorData);

    auto inputException = !(actorData.lockOn && (tiltDirection == TILT_DIRECTION::UP || tiltDirection == TILT_DIRECTION::DOWN));

    auto inputExceptionNevanJamSession = !(tiltDirection == TILT_DIRECTION::LEFT);
	auto& gamepad = GetGamepad(actorData.newGamepad);

    // if the player ptr we fetched is a Clone then we use action/animTimers Clone, if not then use the normal ones instead.
	auto actionTimer =
		(entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;
	auto motionTimer =
		(entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].motionTimer : crimsonPlayer[playerIndex].motionTimerClone;
	auto motionIndex = actorData.motionData[0].index;
	auto& stingerInput = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].stingerInput : crimsonPlayer[playerIndex].stingerInputClone;
	auto& delayedComboFX = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].delayedComboFX : crimsonPlayer[playerIndex].delayedComboFXClone;
	// Non-melee steps (e.g. Wild Stomp's shoot hold) keep the old Stinger buffer window
	bool meleeStep = (stepBind & GetBinding(BINDING::MELEE_ATTACK)) != 0;
	bool stingerNonMeleeBuffer = !meleeStep && std::clamp<float>(actionTimer, 0.22f, 0.3f) == actionTimer && inputException;


    switch (actorData.action) { // from vars, namespace ACTION_DANTE {

    case REBELLION_STINGER_LEVEL_1:
        if (stingerNonMeleeBuffer) {
            return true;
        }
        if (motionIndex == 16 && stingerInput.meleeButtonHold >= 0.1f && !stingerInput.meleeReleasedStinger && inputException) {
            return true;
        }
        break;
    case REBELLION_STINGER_LEVEL_2:
        if (stingerNonMeleeBuffer) {
            return true;
        }
        if (motionIndex == 42 && stingerInput.meleeButtonHold >= 0.17f && !stingerInput.meleeReleasedStinger && inputException) {
            return true;
        }
        break;
	case REBELLION_MILLION_STAB:
		if (std::clamp<float>(actionTimer, 0.22f, 10.0f) == actionTimer && inputException) {
			return true;
		}
		break;
    case REBELLION_COMBO_2_PART_2:
        if (std::clamp<float>(actionTimer, 0.0f, 0.90f) == actionTimer && inputException) {
            return true;
        }
        break;
    case BEOWULF_COMBO_2_PART_3:
        if (std::clamp<float>(motionTimer, 0.5f, 1.0f) == motionTimer && inputException) {
			if (motionIndex != 27) delayedComboFX.transitioningToHyperFist = true;
            return true;
        }
        break;
    case NEVAN_COMBO_1:
        if (inputExceptionNevanJamSession) {
            return true;
        }
        break;
    case CERBERUS_COMBO_2_PART_4:
        if (std::clamp<float>(actionTimer, 0.0f, 1.0f) == actionTimer && inputException) {
            return true;
        }
        break;
    case REBELLION_PROP:
        return true;

    case REBELLION_SHREDDER:
        return true;

    case REBELLION_DANCE_MACABRE_PART_8:
        return true;

    case REBELLION_CRAZY_DANCE:
        return true;

    case POLE_PLAY:
        return true;

	case CERBERUS_FLICKER:
		return true;

    case CERBERUS_WINDMILL:
        return true;

    case CERBERUS_CRYSTAL:
        return true;

    case CERBERUS_MILLION_CARATS:
        return true;

    case AGNI_RUDRA_COMBO_3_PART_3:
        return true;

    case AGNI_RUDRA_MILLION_SLASH:
        return true;

    case AGNI_RUDRA_TWISTER:
        return true;

    case AGNI_RUDRA_TEMPEST:
        return true;

    case NEVAN_FEEDBACK:
        return true;

    case NEVAN_CRAZY_ROLL:
        return true;

    case BEOWULF_REAL_IMPACT:
        return true;

    case BEOWULF_TORNADO:
        return true;

    case BEOWULF_HYPER_FIST:
        return true;

    case SHOTGUN_GUN_STINGER:
        return true;

    case SHOTGUN_POINT_BLANK:
        return true;

    case ARTEMIS_SPHERE:
        return true;

    case ARTEMIS_ACID_RAIN:
        return true;

    case EBONY_IVORY_NORMAL_SHOT:
        return true;

    case EBONY_IVORY_CHARGED_SHOT:
        return true;

    case EBONY_IVORY_WILD_STOMP:
        return true;

    case SPIRAL_SNIPER:
        return true;
    }
    return false;
}

bool DisableStaggerCheck(PlayerActorData& actorData) {
	auto playerIndex = actorData.newPlayerIndex;
    auto& playerData = GetPlayerData(actorData);
    bool ensureIsActiveActor = ((actorData.newCharacterIndex == playerData.activeCharacterIndex) && (actorData.newEntityIndex == ENTITY::MAIN));

	// All of this will feed into DT Infused Royalguard (check CrimsonGameplay)
	if (ensureIsActiveActor) {
        if (actorData.character != CHARACTER::DANTE) {
            return false;
        }

        if (actorData.magicPoints >= 2000) {
			if (actorData.guard && actorData.eventData[0].event != 44) {
				return true;
			}
            else {
                return false;
            }
        }
        else if (actorData.magicPoints < 2000) {
            return false;
        }
        
		
	}
	return false;
}

bool TakeDamageCheck(std::uint64_t addr) {

    auto playerActorAddr = addr - 0x4114;
    auto& actorData = *reinterpret_cast<PlayerActorData*>(playerActorAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto& playerData = GetPlayerData(actorData);
	bool ensureIsActiveActor = ((actorData.newCharacterIndex == playerData.activeCharacterIndex) && (actorData.newEntityIndex == ENTITY::MAIN));

    // All of this will feed into DT Infused Royalguard (check CrimsonGameplay)

    for (int i = 0; i < PLAYER_COUNT; i++) {
        if (playerActorAddr == crimsonPlayer[i].playerPtr) {
			if (actorData.character != CHARACTER::DANTE) {
				return false;
			}
			if (ensureIsActiveActor) {
				if (actorData.guard && actorData.eventData[0].event != ACTOR_EVENT::STAGGER) {
					if (actorData.magicPoints >= 1500) {
                        return true;
					}
					else {
						return false;
					}
				}
				else {
					return false;
				}
				
				
			}
			
        }
    }
    return false;

}

void AddingToPlayersMirageGauge(PlayerActorData& actorData, std::uint64_t amountToAdduint64) {
    if (!activeConfig.Actor.enable) {
        return;
    }
    
    float amountToAdd = *reinterpret_cast<float*>(&amountToAdduint64);
    auto playerIndex = actorData.newPlayerIndex;
    auto& vergilDopp = crimsonPlayer[playerIndex].vergilDoppelganger;

	int newMiragePoints = vergilDopp.miragePoints + amountToAdd * 1.73f;
	if (newMiragePoints > vergilDopp.maxMiragePoints) {
        vergilDopp.miragePoints = vergilDopp.maxMiragePoints;
	}
	else {
        vergilDopp.miragePoints = newMiragePoints;
	}
    return;
}

bool CheckForceRoyalReleaseForSkyLaunch(PlayerActorData& actorData) {
    auto playerIndex = actorData.newPlayerIndex;
    auto gamepad = GetGamepad(actorData.newGamepad);

    if ((actorData.state & STATE::IN_AIR && gamepad.buttons[0] & GetBinding(BINDING::TAUNT))
            || activeCrimsonGameplay.Cheats.Dante.forceRoyalRelease) {
        return true;
    }

    return false;
}

bool DetectIfInSkyLaunch(PlayerActorData& actorData) {
	auto playerIndex = actorData.newPlayerIndex;
	auto gamepad = GetGamepad(actorData.newGamepad);

    if (activeCrimsonGameplay.Cheats.Training.infiniteHP) {
        return true;
    }

    if (actorData.character == CHARACTER::DANTE) {
		if (actorData.state & STATE::IN_AIR && gamepad.buttons[0] & GetBinding(BINDING::TAUNT)) {
			return true;
		}
    }

	return false;
}

bool CheckEcstasyAirTauntEnabled(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto& inAirTauntRose = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].inAirTauntRose : crimsonPlayer[playerIndex].inAirTauntRoseClone;
	auto& actionTimer = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].actionTimer : crimsonPlayer[playerIndex].actionTimerClone;

	if (inAirTauntRose) {
		return false;
	}

	// Decided before the state writes: a refused taunt must not tag the swing already running as Ecstasy.
	bool canAirTaunt = (actorData.eventData[0].event == ACTOR_EVENT::ATTACK && CrimsonGameplay::CanQueueMeleeAttack(actorData)) || 
		actorData.eventData[0].event != ACTOR_EVENT::ATTACK;
	bool enabled = activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::ECSTASY_AIR_TAUNT] &&
		canAirTaunt;
	if (!enabled) {
		return false;
	}

	inAirTauntRose = true;
	auto& roseSpawnFired = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].roseSpawnFired
		: crimsonPlayer[playerIndex].roseSpawnFiredClone;
	roseSpawnFired = false; // a new Ecstasy gets its own rose
	actionTimer = 0.0f;
	CrimsonGameplay::ResetEcstasyCancelInput(actorData);
	CrimsonAnimation::SwapArchive((byte8*)playerAddr, MOTION_GROUP_DANTE::CERBERUS, newAirTauntRose_pl000_00_4,
		{ ACTION_DANTE::CERBERUS_SWING });
	return true;
}

uint16 ActorCameraDirectionToEnemyCameraDirection(PlayerActorData& actorData) {
	if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) return actorData.actorCameraDirection;
	uint8 playerIndex = (activeConfig.Actor.enable) ? actorData.newPlayerIndex : 0;
	uint8 entityIndex = (activeConfig.Actor.enable) ? actorData.newEntityIndex : (actorData.isClone ? 1 : 0);
	auto& rotationTowardsEnemy = (entityIndex == 1) ? crimsonPlayer[playerIndex].rotationCloneTowardsEnemy : crimsonPlayer[playerIndex].rotationTowardsEnemy;

	auto enemyCameraDirection = rotationTowardsEnemy - actorData.cameraDirection;
	return enemyCameraDirection;
}

float CalculateIdealTurnRateSpeed(PlayerActorData& actorData) {
	return actorData.speed * 1.9f;
}

void RegenerateMultiplayerPlayersHP(std::uint64_t hpRegen64) {
	auto hpRegen = *reinterpret_cast<float*>(&hpRegen64);

	for (uint8 playerIndex = 1; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& characterData = GetCharacterData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
		auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);

		if (!newActorData.baseAddr) {
			continue;
		}
		auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);

		if (!actorData.dead) {
			actorData.hitPoints += (hpRegen);
		}
	}
}

void StyleLevel1Fix(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	auto& character = actorData.character;
// 	ExpConfig& expData = (character == CHARACTER::DANTE) 
// 		? ExpConfig::missionExpDataDante
// 		: ExpConfig::missionExpDataVergil;
	HeldStyleExpData& heldStyleExpData = (character == CHARACTER::DANTE)
		? heldStyleExpDataDante
		: heldStyleExpDataVergil;
	//expData.styleLevels[helper.styleid] = helper.stylelevel;
	heldStyleExpData.missionStyleLevels[actorData.style] = 1;
}

void StyleLevel2Fix(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	auto& character = actorData.character;
	// 	ExpConfig& expData = (character == CHARACTER::DANTE) 
	// 		? ExpConfig::missionExpDataDante
	// 		: ExpConfig::missionExpDataVergil;
	HeldStyleExpData& heldStyleExpData = (character == CHARACTER::DANTE)
		? heldStyleExpDataDante
		: heldStyleExpDataVergil;
	//expData.styleLevels[helper.styleid] = helper.stylelevel;
	heldStyleExpData.missionStyleLevels[actorData.style] = 2;
}

bool CheckIfInMustStyle() {
	return activeCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode > STYLE_RANK::NONE;
}

void SetAnnouncerWasHit() {
	for (int rankId = 0; rankId < 7; rankId++) {
		rankAnnouncer[rankId].wasHit = true;
	}
}

bool CheckIfInBackslide(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (actorData.character != CHARACTER::DANTE) return false;
	auto playerIndex = actorData.newPlayerIndex;
	auto& backslide = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[actorData.newPlayerIndex].backslide
		: crimsonPlayer[actorData.newPlayerIndex].backslideClone;

	if (backslide.performing) {
		return true;
	}
	return false;
}

bool CheckIfInJustFrameJDC(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (actorData.character != CHARACTER::VERGIL) return false;
	auto playerIndex = actorData.newPlayerIndex;
	auto& jCut = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[actorData.newPlayerIndex].jCut
		: crimsonPlayer[actorData.newPlayerIndex].jCutClone;
	if (jCut.inJustFrameJDC) {
		return true;
	}
	return false;
}

static std::unordered_set<uintptr_t> s_suppressJustFrameVFXForShl;

uintptr_t PlayJustFrameJDCVFX(uintptr_t shlAddr) {
	auto& shlActorData = *reinterpret_cast<CPl021Shl02Actor*>(shlAddr - 0x60);
  auto shlActorBaseAddr = shlAddr - 0x60;

	if (s_suppressJustFrameVFXForShl.find(shlActorBaseAddr) != s_suppressJustFrameVFXForShl.end()) {
		float fakeVFXMatrix[16] = { 0 };
		std::memcpy(fakeVFXMatrix, shlActorData.matrix, sizeof(float) * 16);
		fakeVFXMatrix[13] -= 10000000.0f;
		shlActorData.CGeneratorPtr = CrimsonReversedCalls::PlayVFX_sub_1402E7CA0(2, 456, (uintptr_t)&fakeVFXMatrix, 0);
		return shlActorData.CGeneratorPtr;
	}

	EffekseerHandle handle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::justFrameJDC_Handle, shlActorData.matrix, NULL);

	// Spawn Default JDC VFX for the JDCs CGenerator not to be NULL
	// Default JDC VFX is group 2 index 456

	float fakeVFXMatrix[16] = { 0 };
	std::memcpy(fakeVFXMatrix, shlActorData.matrix, sizeof(float) * 16);
	if (!activeCrimsonConfig.VFX.originalJDCReference) fakeVFXMatrix[13] -= 10000000.0f;  // Make it go out of bounds
	shlActorData.CGeneratorPtr = CrimsonReversedCalls::PlayVFX_sub_1402E7CA0(2, 456, (uintptr_t)&fakeVFXMatrix, 0);
	if (shlActorData.CGeneratorPtr) {
		auto& cGenerator = *reinterpret_cast<CGenerator*>(shlActorData.CGeneratorPtr);
		cGenerator.color = 0xFF36EDFA;
		cGenerator.speed = 1.5f;
	}

	return shlActorData.CGeneratorPtr;
}

bool DispatchJudgementCutVFX(uintptr_t shlAddr, bool vergilReworkEnabled) {
	auto& shlActorData = *reinterpret_cast<CPl021Shl02Actor*>(shlAddr - 0x60);
	auto& actorData = *reinterpret_cast<PlayerActorData*>(shlActorData.playerActorAddr);
	if (actorData.character == CHARACTER::DANTE) {
		float visualSpeed = 1.0f;
		const bool customVisual = CrimsonDarkslayer::PlayDimensionSlashJDCVFX(shlActorData, visualSpeed);
		CrimsonSDL::ArmDimensionSlashTimeline(reinterpret_cast<uintptr_t>(&shlActorData),
			reinterpret_cast<const float*>(&shlActorData.position), visualSpeed);
		if (!customVisual) {
			return false;
		}
		shlActorData.CGeneratorPtr = 0;
		return true;
	}
	if (actorData.character != CHARACTER::VERGIL || !vergilReworkEnabled ||
		!CheckIfInJustFrameJDC(shlActorData.playerActorAddr)) {
		return false;
	}
	PlayJustFrameJDCVFX(shlAddr);
	return true;
}

struct JdcSourceKey {
	uintptr_t ownerPlayerActorAddr = 0;
	uintptr_t sourceAddr = 0;

	bool operator==(const JdcSourceKey& other) const {
		return ownerPlayerActorAddr == other.ownerPlayerActorAddr && sourceAddr == other.sourceAddr;
	}
};

struct JdcSourceKeyHash {
	std::size_t operator()(const JdcSourceKey& key) const {
		return std::hash<uintptr_t>{}(key.ownerPlayerActorAddr) ^ (std::hash<uintptr_t>{}(key.sourceAddr) << 1);
	}
};

static std::unordered_map<JdcSourceKey, std::chrono::steady_clock::time_point, JdcSourceKeyHash> s_pendingSinceBySource;
static std::unordered_map<JdcSourceKey, uint8, JdcSourceKeyHash> s_spawnedExtraCountBySource;
static std::unordered_map<JdcSourceKey, vec3, JdcSourceKeyHash> s_primaryPosBySource;
static std::unordered_map<JdcSourceKey, vec3, JdcSourceKeyHash> s_fixedExtraPosBySource;
static std::unordered_map<uintptr_t, JdcSourceKey> s_extraAddrToSource;
static std::unordered_map<uintptr_t, uintptr_t> s_trackedJdcTarget;

constexpr float JDC_REWORK_MAX_RANGE = 2200.0f;
constexpr float JDC_REWORK_MAX_HEIGHT = 2200.0f;
constexpr float JDC_FORWARD_OFFSET = 500.0f;
constexpr float JDC_PI = 3.14159265358979323846f;
constexpr float JDC_TWO_PI = JDC_PI * 2.0f;
constexpr float JDC_ROTATION_TO_RADIANS = JDC_TWO_PI / 65536.0f;

static bool ComputeJDCLockOnTarget(PlayerActorData& actorData, vec3& out) {
	if (actorData.lockOnData.targetState != 1) {
		return false;
	}

	float heightOffset = 120.0f;
	if (actorData.state & STATE::IN_AIR) {
		heightOffset = 0.0f; // slightly higher spawn for airborne JDCs to avoid ground collision and look better visually
	}
	auto& charSettings2 = **reinterpret_cast<CharSettings2**>((uintptr_t)&actorData + 0x3DF8);

	// Same lock-on point, cone and range rules as ExecuteJDCMove_sub_14021C8A0, with bigger limits
	const auto& target = actorData.lockOnData.targetPosition;
	const float dx = target.x - actorData.position.x;
	const float dz = target.z - actorData.position.z;
	const float dy = target.y - actorData.position.y;
	const float flatDist = std::sqrt(dx * dx + dz * dz);

	const int16 yawDiff = static_cast<int16>(actorData.rotation - actorData.lockOnData.rotationTowardsTarget);

	if (std::abs(yawDiff) >= charSettings2.jdcConeAngle * 65536.0f / 360.0f * 0.5f || flatDist < 1.0f) {
		return false;
	}

	if (std::fabs(dy) > JDC_REWORK_MAX_HEIGHT) {
		const float pitch = std::atan2(dy - heightOffset, JDC_FORWARD_OFFSET);
		const float flatOffset = JDC_FORWARD_OFFSET * std::cos(pitch);
		out.x = actorData.position.x + (dx / flatDist) * flatOffset;
		out.y = actorData.position.y + heightOffset + JDC_FORWARD_OFFSET * std::sin(pitch);
		out.z = actorData.position.z + (dz / flatDist) * flatOffset;
	}
	else if (flatDist > JDC_REWORK_MAX_RANGE) {
		const float scale = JDC_REWORK_MAX_RANGE / flatDist;
		out.x = actorData.position.x + dx * scale;
		out.y = actorData.position.y + heightOffset + (dy - heightOffset) * scale;
		out.z = actorData.position.z + dz * scale;
	}
	else {
		out.x = target.x;
		out.y = target.y;
		out.z = target.z;
	}

	return true;
}

static bool AimJDCAtLockOn(CPl021Shl02Actor& shlActorData, PlayerActorData& actorData) {
	vec3 target;
	if (!ComputeJDCLockOnTarget(actorData, target)) {
		return false;
	}
	shlActorData.position.x = target.x;
	shlActorData.position.y = target.y;
	shlActorData.position.z = target.z;
	return true;
}

static vec3 ComputeJDCForwardTarget(PlayerActorData& actorData) {
	const float yaw = static_cast<float>(actorData.rotation) * JDC_ROTATION_TO_RADIANS;
	const float forwardX = std::sin(yaw);
	const float forwardZ = std::cos(yaw);
	return {
		actorData.position.x + forwardX * JDC_FORWARD_OFFSET,
		actorData.position.y + 120.0f,
		actorData.position.z + forwardZ * JDC_FORWARD_OFFSET
	};
}

// CEfcPub_Init 0x8D, vanilla places the windup effect where an unlocked JDC lands (jdcDefaultDistance ahead), we shift it by the difference to the rework target
static void RealignJDCWindupEffect(CEfcPub_t* pub) {
	if (!pub || pub->kind != 0x8D || !pub->owner ||
		pub->owner->character != CHARACTER::VERGIL || !activeCrimsonGameplay.Gameplay.Vergil.judgementCutRework) {
		return;
	}
	CValue_t* effect = pub->firstEffect;
	if (!effect || effect->group != 3 || !effect->spawnMatrix) {
		return;
	}
	auto& owner = *pub->owner;
	const uint8 playerIndex = owner.newPlayerIndex;
	if (playerIndex >= PLAYER_COUNT) {
		return;
	}
	auto& jCut = (owner.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].jCut : crimsonPlayer[playerIndex].jCutClone;
	// one per cut, our own call and the archive's windup event can both fire
	if (jCut.windupVFXRealigned) {
		effect->hidden = 1;
		return;
	}

	vec3 target;
	if (!ComputeJDCLockOnTarget(owner, target)) {
		target = ComputeJDCForwardTarget(owner);
	}

	alignas(16) static float s_jdcWindupMatrix[PLAYER_COUNT][2][16];
	float* m = s_jdcWindupMatrix[playerIndex][owner.newEntityIndex == ENTITY::MAIN ? 0 : 1];
	std::memcpy(m, effect->spawnMatrix, sizeof(float) * 16);
	auto& charSettings2 = **reinterpret_cast<CharSettings2**>((uintptr_t)&owner + 0x3DF8);
	const float yaw = static_cast<float>(owner.rotation) * JDC_ROTATION_TO_RADIANS;
	const float vanillaX = owner.position.x + std::sin(yaw) * charSettings2.jdcDefaultDistance;
	const float vanillaY = owner.position.y + 120.0f;
	const float vanillaZ = owner.position.z + std::cos(yaw) * charSettings2.jdcDefaultDistance;
	m[12] += target.x - vanillaX;
	m[13] += target.y - vanillaY;
	m[14] += target.z - vanillaZ;
	effect->spawnMatrix = m;
	jCut.windupVFXRealigned = true;
}

static void InitCEfcPub(CEfcPub_t* pub) {
	CrimsonDarkslayer::InitRaveEffects(pub);
	RealignJDCWindupEffect(pub);
}

void SetJDCPositionAtMatrix(uintptr_t shlAddr) {
	auto& shlActorData = *reinterpret_cast<CPl021Shl02Actor*>(shlAddr - 0x60);
	auto& actorData = *reinterpret_cast<PlayerActorData*>(shlActorData.playerActorAddr);
	auto shlActorBaseAddr = shlAddr - 0x60;
	if (actorData.character == CHARACTER::DANTE) {
		s_trackedJdcTarget.erase(shlActorBaseAddr);
		return;
	}
	const bool isJustFrameJdc = CheckIfInJustFrameJDC(shlActorData.playerActorAddr);

	if (isJustFrameJdc) {
		shlActorData.justFrame = true; // Mark the SHL as a Just Frame JDC for use in Damage logic
		PlayerActorData& actorData = *reinterpret_cast<PlayerActorData*>(shlActorData.playerActorAddr);
		uint8 playerIndex = actorData.newPlayerIndex;
		auto& jCut = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[actorData.newPlayerIndex].jCut : crimsonPlayer[actorData.newPlayerIndex].jCutClone;
		if (jCut.fireSound) {
			CrimsonSDL::PlayJDC(playerIndex, true, 0);
			CrimsonReversedCalls::PlaySFXWithPos_ByType_sub_140339930((uintptr_t)appBaseAddr + 0xD6DC90,
				8, (uintptr_t)&actorData.position, 11);
			jCut.fireSound = false;
		}

		auto extraIt = s_extraAddrToSource.find(shlActorBaseAddr);
		if (extraIt != s_extraAddrToSource.end()) {
			auto fixedPosIt = s_fixedExtraPosBySource.find(extraIt->second);
			if (fixedPosIt != s_fixedExtraPosBySource.end()) {
				shlActorData.position.x = fixedPosIt->second.x;
				shlActorData.position.y = fixedPosIt->second.y;
				shlActorData.position.z = fixedPosIt->second.z;
				shlActorData.matrix[12] = shlActorData.position.x;
				shlActorData.matrix[13] = shlActorData.position.y;
				shlActorData.matrix[14] = shlActorData.position.z;
				return;
			}

			s_extraAddrToSource.erase(extraIt);
		}
	}

	auto SpawnJDCInFrontOfPlayer = [](CPl021Shl02Actor& shlActorData, PlayerActorData& actorData) {
		const vec3 target = ComputeJDCForwardTarget(actorData);
		shlActorData.position.x = target.x;
		shlActorData.position.y = target.y;
		shlActorData.position.z = target.z;
		};

	const bool aimed = AimJDCAtLockOn(shlActorData, actorData);
	if (!aimed) {
		SpawnJDCInFrontOfPlayer(shlActorData, actorData);
	}

	s_trackedJdcTarget.erase(shlActorBaseAddr);
	if (aimed && !isJustFrameJdc) {
		s_trackedJdcTarget[shlActorBaseAddr] = (uintptr_t)actorData.lockOnData.targetBaseAddr60;
	}

	shlActorData.matrix[12] = shlActorData.position.x;
	shlActorData.matrix[13] = shlActorData.position.y;
	shlActorData.matrix[14] = shlActorData.position.z;

	if (isJustFrameJdc) {
		JdcSourceKey sourceKey{ shlActorData.playerActorAddr, shlActorBaseAddr };
		s_primaryPosBySource[sourceKey] = {
			shlActorData.position.x,
			shlActorData.position.y,
			shlActorData.position.z
		};
	}
}


void SpawnExtraJDCs(uintptr_t shlActorAddr) {
	auto& shlActorData = *reinterpret_cast<CPl021Shl02Actor*>(shlActorAddr);
	auto& actorData = *reinterpret_cast<PlayerActorData*>(shlActorData.playerActorAddr);
	JdcSourceKey sourceKey{ shlActorData.playerActorAddr, shlActorAddr };
	constexpr uint8 targetExtraJdcCount = 3; // Total JDCs = 1 base + 2 extras = 3

	if (!shlActorData.aliveStatus) {
		auto extraIt = s_extraAddrToSource.find(shlActorAddr);
		if (extraIt != s_extraAddrToSource.end()) {
         s_suppressJustFrameVFXForShl.erase(shlActorAddr);
			s_extraAddrToSource.erase(extraIt);
			return;
		}

		s_pendingSinceBySource.erase(sourceKey);
		s_spawnedExtraCountBySource.erase(sourceKey);
		s_primaryPosBySource.erase(sourceKey);
		s_fixedExtraPosBySource.erase(sourceKey);

		for (auto it = s_extraAddrToSource.begin(); it != s_extraAddrToSource.end(); ) {
			if (it->second == sourceKey) {
             s_suppressJustFrameVFXForShl.erase(it->first);
				it = s_extraAddrToSource.erase(it);
			}
			else {
				++it;
			}
		}
		return;
	}

	if (!CheckIfInJustFrameJDC(shlActorData.playerActorAddr)) {
		return;
	}

	if (s_extraAddrToSource.find(shlActorAddr) != s_extraAddrToSource.end()) {
		return;
	}

	auto spawnedCountIt = s_spawnedExtraCountBySource.find(sourceKey);
	const uint8 spawnedExtraCount = (spawnedCountIt != s_spawnedExtraCountBySource.end()) ? spawnedCountIt->second : 0;
	if (spawnedExtraCount >= targetExtraJdcCount) {
		return;
	}

	vec3 newPosition = { shlActorData.position.x, shlActorData.position.y, shlActorData.position.z };
	auto primaryPosIt = s_primaryPosBySource.find(sourceKey);
	if (primaryPosIt != s_primaryPosBySource.end()) {
		newPosition = primaryPosIt->second;
	}
	float newMatrix[16] = { 0 };
	std::memcpy(newMatrix, shlActorData.matrix, sizeof(float) * 16);
	newMatrix[12] = newPosition.x;
	newMatrix[13] = newPosition.y;
	newMatrix[14] = newPosition.z;

	const float speedScale = actorData.speed / (std::max)(0.001f, g_FrameRateTimeMultiplier);
	const int scaledDelayMs = (std::max)(1, static_cast<int>(100.0f * speedScale));
	auto extraJdcDelay = std::chrono::milliseconds(scaledDelayMs);

	auto now = std::chrono::steady_clock::now();
	auto pendingIt = s_pendingSinceBySource.find(sourceKey);
	if (pendingIt == s_pendingSinceBySource.end()) {
		s_pendingSinceBySource[sourceKey] = now + extraJdcDelay;
		return;
	}

	if (now < pendingIt->second) {
		return;
	}

	uintptr_t newJDC = CrimsonReversedCalls::SetJDCPosition_sub_1401DC1A0((uintptr_t)&newPosition, (uintptr_t)newMatrix, shlActorData.playerActorAddr, 10);
	if (newJDC) {
		s_spawnedExtraCountBySource[sourceKey] = spawnedExtraCount + 1;
		s_pendingSinceBySource[sourceKey] = now + extraJdcDelay;
		s_extraAddrToSource[newJDC] = sourceKey;
       s_suppressJustFrameVFXForShl.insert(newJDC);
		s_fixedExtraPosBySource[sourceKey] = newPosition;
		auto& newShlActorData = *reinterpret_cast<CPl021Shl02Actor*>(newJDC);
		CrimsonReversedCalls::SpawnJDCShl_sub_1401DC320(newJDC + 0x60);
	}
}

// Per frame from UpdateJDC_sub_1401DC620, regular JDCs keep following the lock-on point until they fire
void UpdateJDCShl(uintptr_t shlActorAddr) {
	auto trackedIt = s_trackedJdcTarget.find(shlActorAddr);
	if (trackedIt != s_trackedJdcTarget.end()) {
		auto& shlActorData = *reinterpret_cast<CPl021Shl02Actor*>(shlActorAddr);
		if (shlActorData.aliveStatus != 1) {
			s_trackedJdcTarget.erase(trackedIt);
		}
		else {
			auto& actorData = *reinterpret_cast<PlayerActorData*>(shlActorData.playerActorAddr);
			if (actorData.lockOnData.targetState == 1
				&& (uintptr_t)actorData.lockOnData.targetBaseAddr60 == trackedIt->second
				&& AimJDCAtLockOn(shlActorData, actorData)) {
				shlActorData.matrix[12] = shlActorData.position.x;
				shlActorData.matrix[13] = shlActorData.position.y;
				shlActorData.matrix[14] = shlActorData.position.z;
			}
		}
	}

	SpawnExtraJDCs(shlActorAddr);
}

static DamageData s_jdcReworkDmgNormal;
static DamageData s_jdcReworkDmgJustFrame;

bool IsJDCReworkDamageData(const DamageData* d) {
	return d == &s_jdcReworkDmgNormal || d == &s_jdcReworkDmgJustFrame;
}

// From the SpawnJDCShl damage pick, swap the JDC DamageData for our reduced copies
void SetJDCReworkDamageData(uintptr_t shlAddr) {
	auto& shlActorData = *reinterpret_cast<CPl021Shl02Actor*>(shlAddr - 0x60);
	auto& actorData = *reinterpret_cast<PlayerActorData*>(shlActorData.playerActorAddr);
	auto& currentDamage = *reinterpret_cast<DamageData**>(&shlActorData.collisionDataStart.currentDamage);
	if (actorData.character == CHARACTER::DANTE) {
		if (currentDamage == (DamageData*)(appBaseAddr + damageDataOffsets.jdcShl)) {
			if (auto* tuned = CrimsonDarkslayer::GetDimensionSlashDamageData(
					reinterpret_cast<uintptr_t>(&shlActorData), *currentDamage)) {
				currentDamage = tuned;
			}
		}
		return;
	}
	if (!g_JudgementCutReworkEnabled
		|| currentDamage != (DamageData*)(appBaseAddr + damageDataOffsets.jdcShl)
		|| !ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_1]) {
		return;
	}

	auto& target = shlActorData.justFrame ? s_jdcReworkDmgJustFrame : s_jdcReworkDmgNormal;
	target = *currentDamage;
	if (shlActorData.justFrame) {
		// We 1/4 the damage because Just Frame JDCs hit four times.
		target.knockbackAnimation = 2;
		target.attackReactionIdx = 4;
		target.displacement = 5.0f;
		target.dmgValue = 45.0f;
		target.angle = 0.0f;
		target.styleMeterIncrease = 80.0f;
		target.knockbackImpact = 10.0f;
	}
	else {
		target.knockbackAnimation = 0;
		target.attackReactionIdx = 6;
		target.displacement = 300.0f;
		target.dmgValue = 120.0f;
		target.angle = 10.0f;
		target.styleMeterIncrease = 260.0f;
		target.knockbackImpact = 20.0f;
	}
	currentDamage = &target;
}

void QueueDelayPointBlankShotgunFire(uintptr_t playerAddr, uint8 fireMode, uint8 unk3) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	auto& backslide = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[actorData.newPlayerIndex].backslide 
		: crimsonPlayer[actorData.newPlayerIndex].backslideClone;
	auto& actionTimer = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[actorData.newPlayerIndex].actionTimer 
		: crimsonPlayer[actorData.newPlayerIndex].actionTimerClone;
	actionTimer = 0.0f; // this is needed for the repeated shots' delay
	backslide.pendingFire = true;

	// Actual delay and subsequent call happens from CrimsonGameplay::DanteShotgunBackslide
}

namespace DriveCol {
	// Track effect handles per collision instance
	enum class DriveFxPhase : uint8_t { Part1, Part2, Part3 };
	struct DriveInstanceState {
		EffekseerHandle handle{};
		DriveFxPhase phase = DriveFxPhase::Part1;

		// Enables custom vertical pathing (Y) for this projectile instance.
		bool hasLockedTargetHeight = false;
		// Enables custom horizontal pathing (XZ) for this projectile instance.
		bool hasLockedDirection = false;
		// Tracks whether we have previous projectile position for step accumulation.
		bool hasLastProjectilePos = false;

		// Spawn/start values used to build deterministic pathing.
		float startY = 0.0f;
		float lockedTargetY = 0.0f;
		float startX = 0.0f;
		float startZ = 0.0f;

		// Last frame projectile world position (for measuring traveled distance this frame).
		float lastProjectileX = 0.0f;
		float lastProjectileZ = 0.0f;

		// Horizontal distance to target sampled at spawn (for normalized slope math).
		float targetDistXZ = 1.0f;
		// Locked horizontal direction sampled at spawn.
		float dirX = 0.0f;
		float dirZ = 0.0f;

		// Monotonic traveled distance along the path; never decreases.
		float furthestTraveledXZ = 0.0f;
		// Constant Y increase per 1 unit of XZ travel (fixed at spawn time).
		float verticalSlopePerXZ = 0.0f;
	};

	struct DriveMetadataState {
		std::unordered_map<uint32, DriveInstanceState> effectsByInstanceId;
	};

	static std::unordered_map<uintptr_t, DriveMetadataState> s_driveEffectsByMetadata;
	static std::unordered_map<uintptr_t, float> s_lastDriveVerticalSlopeByShooter;

	void HandleDriveCollisionLogic(CollisionDataMetadata* collisionMeta, uintptr_t metadataKey) {
		if (!activeCrimsonGameplay.Gameplay.Dante.driveRework) {
			return;
		}
		const bool isDriveCollision =
			reinterpret_cast<uintptr_t>(collisionMeta->dmgDataAddr) == reinterpret_cast<uintptr_t>(appBaseAddr + 0x5CB1E0);

		if (isDriveCollision) {
			auto& collisionData = *reinterpret_cast<CollisionData*>(collisionMeta->collisionDataAddr);
			auto& actorData = *reinterpret_cast<PlayerActorData*>(collisionData.playerBaseAddr);
			auto& drive = (actorData.newEntityIndex == 0) ? crimsonPlayer[actorData.newPlayerIndex].drive : crimsonPlayer[actorData.newPlayerIndex].driveClone;

			auto& metadataState = s_driveEffectsByMetadata[metadataKey];

			// Latch phase at spawn per instanceId inside this metadata stream.
			if (metadataState.effectsByInstanceId.find(collisionMeta->instanceId) == metadataState.effectsByInstanceId.end()) {
				const auto desiredPhase = drive.inPart3
					? DriveFxPhase::Part3
					: (drive.inPart2 ? DriveFxPhase::Part2 : DriveFxPhase::Part1);

				EffekseerHandle handle{};
				if (desiredPhase == DriveFxPhase::Part3) {
                 handle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::driveCol_Part3_Handle, collisionMeta->matrix1, NULL);
				}
				else if (desiredPhase == DriveFxPhase::Part2) {
                 handle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::driveCol_Part2_Handle, collisionMeta->matrix1, NULL);
				}
				else {
                  handle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::driveCol_Part1_Handle, collisionMeta->matrix1, NULL);
				}

				DriveInstanceState instanceState{};
				instanceState.handle = handle;
				instanceState.phase = desiredPhase;
				vec4& matrixPos = *reinterpret_cast<vec4*>(&collisionMeta->matrix1[12]);
				vec4& hitboxPos = *reinterpret_cast<vec4*>(&collisionMeta->hitboxPos);

				auto& projectileData = *reinterpret_cast<ActorDataBase*>(collisionData.baseAddr);
				instanceState.startX = hitboxPos.x;
				instanceState.startZ = hitboxPos.z;
				instanceState.startY = hitboxPos.y + 50.0f;
				instanceState.lastProjectileX = projectileData.position.x;
				instanceState.lastProjectileZ = projectileData.position.z;
				instanceState.hasLastProjectilePos = true;

				// Lock-on logic is evaluated once at projectile spawn.
				// The result is latched into instanceState so trajectory remains stable afterward.
				if (actorData.lockOnData.targetBaseAddr60 != 0) {
					const uintptr_t shooterKey = reinterpret_cast<uintptr_t>(collisionData.playerBaseAddr);
					auto& targetActorData = *reinterpret_cast<ActorDataBase*>(actorData.lockOnData.targetBaseAddr60 - 0x60);
					const float dx = targetActorData.position.x - instanceState.startX;
					const float dz = targetActorData.position.z - instanceState.startZ;
					const float targetDistXZRaw = std::sqrt(dx * dx + dz * dz);
					instanceState.targetDistXZ = (std::max)(0.001f, targetDistXZRaw);

					// Cap vertical targeting by angle so very close lock-on targets don't force extreme upward arcs.
					constexpr float maxVerticalAimAngleDeg = 38.0f;
					constexpr float degToRad = 0.01745329251994329577f;
					const float maxVerticalDelta = std::tan(maxVerticalAimAngleDeg * degToRad) * instanceState.targetDistXZ;
					const float desiredVerticalDelta = (std::max)(0.0f, targetActorData.position.y - instanceState.startY);

					constexpr float minTrackingDistanceXZ = 120.0f;
					const bool targetTooClose = targetDistXZRaw < minTrackingDistanceXZ;
					const bool hitsAngleCap = desiredVerticalDelta > maxVerticalDelta;

					// Decision gate:
					// - Normal case: lock to enemy (custom XZ + custom Y).
					// - Close/capped case: reuse previous valid vertical slope for this shooter,
					//   but keep default forward XZ (no custom direction lock).
					if (!targetTooClose && !hitsAngleCap) {
						instanceState.lockedTargetY = instanceState.startY + desiredVerticalDelta;
						instanceState.verticalSlopePerXZ = (instanceState.lockedTargetY - instanceState.startY) / instanceState.targetDistXZ;
						instanceState.hasLockedTargetHeight = true;
						instanceState.dirX = dx / instanceState.targetDistXZ;
						instanceState.dirZ = dz / instanceState.targetDistXZ;
						instanceState.hasLockedDirection = true;
						s_lastDriveVerticalSlopeByShooter[shooterKey] = instanceState.verticalSlopePerXZ;
					}
					else {
						auto previousSlopeIt = s_lastDriveVerticalSlopeByShooter.find(shooterKey);
						if (previousSlopeIt != s_lastDriveVerticalSlopeByShooter.end()) {
							instanceState.verticalSlopePerXZ = previousSlopeIt->second;
							instanceState.hasLockedTargetHeight = true;
							instanceState.hasLockedDirection = false; // keep default forward XZ travel
						}
					}
				}

				metadataState.effectsByInstanceId[collisionMeta->instanceId] = instanceState;
			}

			auto instanceIt = metadataState.effectsByInstanceId.find(collisionMeta->instanceId);
			const DriveFxPhase latchedPhase = (instanceIt != metadataState.effectsByInstanceId.end())
				? instanceIt->second.phase
				: DriveFxPhase::Part1;

			vec4& matrixPos = *reinterpret_cast<vec4*>(&collisionMeta->matrix1[12]);
			vec4& hitboxPos = *reinterpret_cast<vec4*>(&collisionMeta->hitboxPos);
			// When locked on to an enemy, apply custom trajectory logic to steer towards the target.
			if (instanceIt != metadataState.effectsByInstanceId.end() && instanceIt->second.hasLockedTargetHeight) {
				auto& projectileData = *reinterpret_cast<ActorDataBase*>(collisionData.baseAddr);
				auto& state = instanceIt->second;

				// Accumulate horizontal travel by per-frame XZ step length.
				// This avoids jitter from recomputing from spawn every frame.
				float traveledXZ = state.furthestTraveledXZ;
				if (state.hasLastProjectilePos) {
					const float stepDx = projectileData.position.x - state.lastProjectileX;
					const float stepDz = projectileData.position.z - state.lastProjectileZ;
					traveledXZ += std::sqrt(stepDx * stepDx + stepDz * stepDz);
				}
				state.lastProjectileX = projectileData.position.x;
				state.lastProjectileZ = projectileData.position.z;
				state.hasLastProjectilePos = true;

				// Keep progression monotonic so path never changes mid-flight.
				traveledXZ = (std::max)(state.furthestTraveledXZ, traveledXZ);
				state.furthestTraveledXZ = traveledXZ;

				

				// Custom vertical steering along a fixed slope from spawn.
				const float desiredY = state.startY + state.verticalSlopePerXZ * traveledXZ;
				matrixPos.y = desiredY;
				hitboxPos.y = desiredY;
			}
			else { // When no enemy is locked-on to, just apply a simple vertical offset to keep particles above the ground.
				matrixPos.y += 120.0f;
				hitboxPos.y += 120.0f;
			}

			if (latchedPhase == DriveFxPhase::Part2) {
				vec3 right = { collisionMeta->matrix1[0], collisionMeta->matrix1[1], collisionMeta->matrix1[2] };
				right.y = 0.0f;
				float len = std::sqrt(right.x * right.x + right.z * right.z);
				if (len > 0.0001f) { right.x /= len; right.z /= len; }

				constexpr float leftOffset = -80.0f;
				const float ox = -right.x * leftOffset;
				const float oz = -right.z * leftOffset;

				auto& projectileData = *reinterpret_cast<ActorDataBase*>(collisionData.baseAddr);
				matrixPos.x += ox; matrixPos.z += oz;
				hitboxPos.x += ox; hitboxPos.z += oz;
				//projectileData.position.x += ox; projectileData.position.z += oz;
				//projectileData.position.x += 200.0f;
			}

// 			auto& collisionFile = *reinterpret_cast<uint32*>(collisionMeta->files[0]);
// 			collisionFile = 3; // Allows Drive collision go through walls
			//collisionMeta->mode = 6; // Allows Drive collision go through walls
		}
		else {
			// Only stop effect tied to THIS instance (not globally)
			auto metadataIt = s_driveEffectsByMetadata.find(metadataKey);
			if (metadataIt != s_driveEffectsByMetadata.end()) {
				for (auto& kvp : metadataIt->second.effectsByInstanceId) {
					CrimsonEfk::StopEffect(kvp.second.handle);
				}
				s_driveEffectsByMetadata.erase(metadataIt);
			}
		}
	}
}

namespace NevanRoseShl {
	struct NevanInstanceState {
		EffekseerHandle handle{};
	};

	struct NevanMetadataState {
		std::unordered_map<uint32, NevanInstanceState> effectsByInstanceId;
	};

	static std::unordered_map<uintptr_t, NevanMetadataState> s_nevanEffectsByMetadata;

	void HandleNevanRoseShlCollisionLogic(CollisionDataMetadata* collisionMeta, uintptr_t metadataKey) {
		const bool isNevanShlCollision =
			reinterpret_cast<uintptr_t>(collisionMeta->dmgDataAddr) == reinterpret_cast<uintptr_t>(appBaseAddr + damageDataOffsets.nevanShl);

		if (isNevanShlCollision) {
			CollisionData& collisionData = *reinterpret_cast<CollisionData*>(collisionMeta->collisionDataAddr);
			auto& shlActorData = *reinterpret_cast<CPl000Shl10eActor*>(collisionData.baseAddr);

			if (shlActorData.roseMode) {
				auto& metadataState = s_nevanEffectsByMetadata[metadataKey];

				if (metadataState.effectsByInstanceId.find(collisionMeta->instanceId) == metadataState.effectsByInstanceId.end()) {
					EffekseerHandle handle = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::risingStar_Sword_Handle, collisionMeta->matrix1, NULL);
					metadataState.effectsByInstanceId[collisionMeta->instanceId] = { handle };
				}
			}
		}
	}
}

float InterceptingCollisions(byte8* metadataAddr, float radius) {
	auto collisionMeta = reinterpret_cast<CollisionDataMetadata*>(metadataAddr);

	if (!collisionMeta) {
		return radius;
	}

	const uintptr_t metadataKey = reinterpret_cast<uintptr_t>(metadataAddr);

	// Context: Every move seems to have a specific offset from PlayerAddr for its collision data.
	// We can use this to both id which move the collision pertains to and which player it belongs to / spawned it.
	// You can identify this offset by putting a breakpoint at dmc3.exe + 2CCC98 and looking at RBX, 
	// which points to the collisionMetadata struct. For attack hitboxes, it will usually end at ...0x420 (for Vergil) and 0x760 (for Dante).
	// so just look at the relation between sourceMatrixAddr (+0x20) and the playerAddr to get the hitbox offset for each move.
	// This detour call is placed right before the game writes the radius value for the hitbox, 
	// so we can check for specific moves and modify their hitbox size if we want to.
	// Conversely, we can also use the dmgDatastruct and playerAddr present in the Collision Structs to id them (more reliable). 
	// - Mia

	DriveCol::HandleDriveCollisionLogic(collisionMeta, metadataKey);
	//NevanRoseShl::HandleNevanRoseShlCollisionLogic(collisionMeta, metadataKey);

	// Shrink the rose projectile's (roseMode NevanShl) collision radius.
	if (reinterpret_cast<uintptr_t>(collisionMeta->dmgDataAddr) == reinterpret_cast<uintptr_t>(appBaseAddr + damageDataOffsets.nevanShl)) {
		auto& collisionData = *reinterpret_cast<CollisionData*>(collisionMeta->collisionDataAddr);
		auto& shlActorData = *reinterpret_cast<CPl000Shl10eActor*>(collisionData.baseAddr);
		if (shlActorData.roseMode) {
			radius *= 0.85f;
		}
	}

	// Yamato High Time hitbox increase
	uintptr_t yamatoHighTimeOffset = (uintptr_t)collisionMeta->sourceMatrixAddr - 0x66640;
	uintptr_t yamatoHighTimeOffsetDT = (uintptr_t)collisionMeta->sourceMatrixAddr - 0x7CA40; // +0x16400 from yamatoHighTimeOffset, for DT version of the move, DT has slightly larger radius?
	uintptr_t yamatoHighTimeOffsetClone = (uintptr_t)collisionMeta->sourceMatrixAddr - 0x17A640; // +0x114000 from yamatoHighTimeOffset

	// Checking for all Players and Clones
	for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
		for (uint8 entityIndex = 0; entityIndex < 2; entityIndex++) {
			auto& playerData = GetPlayerData(playerIndex);
			auto& characterData = GetCharacterData(playerIndex, playerData.activeCharacterIndex, entityIndex);
			auto& newActorData = GetNewActorData(playerIndex, playerData.activeCharacterIndex, entityIndex);

			if (!newActorData.baseAddr) {
				continue;
			}
			auto& actorData = *reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
			auto& inYamatoHighTime = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].inYamatoHighTime :
				crimsonPlayer[playerIndex].inYamatoHighTimeClone;

			if ((((yamatoHighTimeOffset == (uintptr_t)newActorData.baseAddr) && crimsonPlayer[playerIndex].inYamatoHighTime) ||
				(yamatoHighTimeOffsetClone == (uintptr_t)newActorData.baseAddr) && crimsonPlayer[playerIndex].inYamatoHighTimeClone) ||
				(yamatoHighTimeOffsetDT == (uintptr_t)newActorData.baseAddr) && crimsonPlayer[playerIndex].inYamatoHighTime) {

				return radius * 3.5f;
			}

		}
	}


	return radius;
}

float AirDragonGravityCalc(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	float trackedInertia = 0.0f;
	if (CrimsonAerialTweaks::GetTrackedLaunchInertia(actorData, CrimsonAerialTweaks::AerialMove::DanteRisingDragon, trackedInertia)) {
		return trackedInertia;
	}
	uint8 playerIndex = actorData.newPlayerIndex;

	auto& airCounts = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].airCounts : crimsonPlayer[playerIndex].airCountsClone;

	return (3.0f - airCounts.airRisingSunLaunch) * 5.0f;
}

float AirWhirlwindGravityCalc(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	float trackedInertia = 0.0f;
	if (CrimsonAerialTweaks::GetTrackedLaunchInertia(actorData, CrimsonAerialTweaks::AerialMove::DanteWhirlwind, trackedInertia)) {
		return trackedInertia;
	}
	uint8 playerIndex = actorData.newPlayerIndex;

	auto& airCounts = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].airCounts : crimsonPlayer[playerIndex].airCountsClone;

	return (3.0f - airCounts.airAgniRudraWhirlwind) * 5.0f;
}

bool CheckIfCanExecuteAction(uintptr_t playerAddr, uint32 event) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	uint8 playerIndex = actorData.newPlayerIndex;
	uint8 entityIndex = actorData.newEntityIndex;
	auto& jCut = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].jCut : crimsonPlayer[playerIndex].jCutClone;
	auto lockOn = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON));
	auto& gamepad = GetGamepad(actorData.newGamepad);
	auto tiltDirection = GetRelativeTiltDirection(actorData);

	// Here we can block certain actions from being performed.

	if (CrimsonGameplay::IsEcstasyLocked(actorData) || CrimsonShootingStar::IsLocked(actorData)) {
		return false;
	}
	
// 	if (jCut.isJustFrameCharged || jCut.isAfterJustFrameCharged || actorData.action == ACTION_VERGIL::YAMATO_JUDGEMENT_CUT_LEVEL_2 || actorData.eventData[0].event == 33) {
// 		return false;
// 	}

// 	if (jCut.performing) {
// 		return false;
// 	}

	return true;
}

bool CheckIfInAirLunarPhase(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (actorData.character != CHARACTER::VERGIL) return false;
	auto playerIndex = actorData.newPlayerIndex;
	auto& inAirLunarPhase = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[actorData.newPlayerIndex].inAirLunarPhase
		: crimsonPlayer[actorData.newPlayerIndex].inAirLunarPhaseClone;
	if (inAirLunarPhase) {
		return true;
	}
	return false;
}

bool CheckIfInAirTauntRose(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (actorData.character == CHARACTER::VERGIL) return CrimsonShootingStar::IsInSwing(actorData);
	if (actorData.character != CHARACTER::DANTE) return false;
	if (!activeConfig.Actor.enable) return false;
	uint8 playerIndex = actorData.newPlayerIndex;
	uint8 entityIndex = actorData.newEntityIndex;
	if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) return false;
	auto& inAirTauntRose = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].inAirTauntRose
		: crimsonPlayer[playerIndex].inAirTauntRoseClone;
	if (inAirTauntRose) {
		return true;
	}
	return false;
}

// Classifier + gameplay startup step; the Y hook always calls this callback.
bool HandleEcstasyYStartup(uintptr_t playerAddr) {
	if (!playerAddr || playerAddr >= 0xFFFFFFFFFF) {
		return false;
	}
	return CrimsonGameplay::EcstasyStartY(playerAddr, CheckIfInAirTauntRose(playerAddr));
}

// True when the original shake is skipped, High Time scales it instead.
bool ScreenShakeCheck(uintptr_t playerAddr, uint8 preset) {
	if (CheckIfInAirTauntRose(playerAddr)) {
		return true;
	}
	if (CrimsonSplitscreen::RouteWeaponScreenShake(*reinterpret_cast<PlayerActorData*>(playerAddr), preset)) {
		return true;
	}
	return CrimsonYamato::SoftenYamatoHighTimeShake(*reinterpret_cast<PlayerActorData*>(playerAddr), preset);
}

bool CheckIfInEcstasySwing(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	return (activeConfig.Actor.enable && CrimsonGameplay::IsInEcstasySwing(actorData)) ||
		CrimsonShootingStar::IsInSwing(actorData);
}

// Called from the swing detour once the Air Taunt Rose state is confirmed.
// The actual spawn is deferred to CrimsonTimers::RoseSpawnTimers.
void StartRoseSpawnDelay(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	if (actorData.character != CHARACTER::DANTE) return;
	auto playerIndex = actorData.newPlayerIndex;
	auto& roseSpawnPending = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].roseSpawnPending
		: crimsonPlayer[playerIndex].roseSpawnPendingClone;
	auto& roseSpawnTimer = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].roseSpawnTimer
		: crimsonPlayer[playerIndex].roseSpawnTimerClone;
	auto& roseSpawnInProgress = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].roseSpawnInProgress
		: crimsonPlayer[playerIndex].roseSpawnInProgressClone;
	auto& roseSpawnFired = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].roseSpawnFired
		: crimsonPlayer[playerIndex].roseSpawnFiredClone;
	// Bail if the delay is already running, a spawn is currently executing, or
	// this Ecstasy already threw its rose (the swing can re-enter while the game
	// spawn call runs, which would otherwise re-arm the delay).
	if (roseSpawnPending || roseSpawnInProgress || roseSpawnFired) {
		return;
	}
	roseSpawnPending = true;
	roseSpawnTimer = 0;
}

// True only while the delayed rose spawn call is executing, so the spawned Shl
// gets marked as a Rose even if the Air Taunt Rose state already ended.
void SpawnDelayedRoseShl(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	auto playerIndex = actorData.newPlayerIndex;
	auto& roseSpawnInProgress = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].roseSpawnInProgress
		: crimsonPlayer[playerIndex].roseSpawnInProgressClone;
	auto& roseSpawnFired = (actorData.newEntityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].roseSpawnFired
		: crimsonPlayer[playerIndex].roseSpawnFiredClone;
	// The mark detour runs inside the spawn call, so the flag is only needed
	// for the duration of SpawnNevanShlRose.
	roseSpawnInProgress = true;
	roseSpawnFired = true;
	SpawnNevanShlRose(playerAddr);
	roseSpawnInProgress = false;
}

// Per-RoseShl Effekseer state. The matrices double as the persistent
// follow-pointer targets for PlayEffectAtMatrix; the handle and stopped set
// track the single infinite-duration projectile effect fired per Shl.
static std::unordered_map<uintptr_t, std::array<float, 16>> s_ecstasyRoseMatrices;
static std::unordered_map<uintptr_t, EffekseerHandle> s_ecstasyRoseHandles;
static std::unordered_set<uintptr_t> s_ecstasyRoseStopped;

// Called from the mark detour for every NevanShl spawn, with the Shl actor
// (the detour site's original instruction writes to a Shl field). Resolve the
// owner player from the Shl's playerActorAddr instead of reading
// PlayerActorData fields from the Shl itself — those offsets are far beyond
// the Shl struct and yielded heap garbage that pointed at a random
// player/entity slot.
bool CheckIfShouldMarkRoseShl(uintptr_t shlActorAddr) {
	if (!activeConfig.Actor.enable) {
		return false;
	}
	auto& shlActor = *reinterpret_cast<CPl000Shl10eActor*>(shlActorAddr);
	auto playerAddr = shlActor.playerActorAddr;
	if (!playerAddr) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	uint8 playerIndex = actorData.newPlayerIndex;
	uint8 entityIndex = actorData.newEntityIndex;
	if (playerIndex >= PLAYER_COUNT || entityIndex >= ENTITY_COUNT) {
		return false;
	}
	auto& roseSpawnInProgress = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].roseSpawnInProgress
		: crimsonPlayer[playerIndex].roseSpawnInProgressClone;
	bool shouldMark = roseSpawnInProgress ||
		(CheckIfInAirTauntRose(playerAddr) && actorData.action == ACTION_DANTE::CERBERUS_SWING);
	if (shouldMark) {
		// Fresh RoseShl: drop any stale per-address projectile state so a
		// recycled actor address can't inherit a stopped handle from a
		// previous rose that already impacted.
		s_ecstasyRoseHandles.erase(shlActorAddr);
		s_ecstasyRoseStopped.erase(shlActorAddr);
		s_ecstasyRoseMatrices.erase(shlActorAddr);
	}
	return shouldMark;
}

void PlayEcstasyRoseVFX(uintptr_t shlActorAddr) {
	auto& shlActor = *reinterpret_cast<CPl000Shl10eActor*>(shlActorAddr);
	if (!shlActor.matrixPtr) {
		return;
	}

	// Each active RoseShl gets its own persistent matrix so the follow-pointer
	// inside PlayEffectAtMatrix stays valid and doesn't clobber other instances.
	auto& matrix = s_ecstasyRoseMatrices[shlActorAddr];

	constexpr float rotationToRadians = 6.28318530717958647692f / 65536.0f;
	float yaw = static_cast<float>(shlActor.rotation) * rotationToRadians;
	float c = std::cos(yaw);
	float s = std::sin(yaw);

	matrix[0] = c;   matrix[4] = 0;  matrix[8] = s;   matrix[12] = shlActor.position.x;
	matrix[1] = 0;   matrix[5] = 1;  matrix[9] = 0;   matrix[13] = shlActor.position.y;
	matrix[2] = -s;  matrix[6] = 0;  matrix[10] = c;  matrix[14] = shlActor.position.z;
	matrix[3] = 0;   matrix[7] = 0;  matrix[11] = 0;  matrix[15] = 1.0f;

	// The projectile effect is infinite-duration now: fire it once and let the
	// follow-pointer registered by PlayEffectAtMatrix keep it glued to the
	// matrix (refreshed above every frame). Never re-fire once it's stopped.
	if (s_ecstasyRoseStopped.count(shlActorAddr) != 0) {
		return;
	}

	auto handleIt = s_ecstasyRoseHandles.find(shlActorAddr);
	if (handleIt == s_ecstasyRoseHandles.end()) {
		handleIt = s_ecstasyRoseHandles.emplace(shlActorAddr, -1).first;
	}

	if (handleIt->second < 0 || !CrimsonEfk::IsPlaying(handleIt->second)) {
		CrimsonEfkPreload::ecstasy_Rose_Handle = CrimsonEfk::ReloadEffect(
			CrimsonEfkPreload::ecstasy_Rose_Handle,
			CrimsonEfkPreload::ecstasy_Rose_Path,
			1.0f);
		handleIt->second = CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::ecstasy_Rose_Handle, matrix.data(), NULL);
	}
}

// Only the rose's attack sphere flags actor hits; the stage probe beside it only sees geometry.
static bool RoseShlHitAnActor(const CPl000Shl10eActor& shlActor) {
	constexpr uint32 collisionHitActor = 0x100;
	return shlActor.attackHitbox != nullptr && (shlActor.attackHitbox->hitFlags & collisionHitActor) != 0;
}

void PlayEcstasyRoseHitFX(uintptr_t shlActorAddr) {
	auto& shlActor = *reinterpret_cast<CPl000Shl10eActor*>(shlActorAddr);
	if (!shlActor.matrixPtr) {
		return;
	}

	// Stop the infinite-duration projectile effect on impact so it doesn't keep
	// following the Shl once the projectile is destroyed.
	auto handleIt = s_ecstasyRoseHandles.find(shlActorAddr);
	if (handleIt != s_ecstasyRoseHandles.end() && handleIt->second >= 0) {
		CrimsonEfk::StopEffect(handleIt->second);
	}
	s_ecstasyRoseHandles.erase(shlActorAddr);
	s_ecstasyRoseStopped.insert(shlActorAddr);

	CrimsonEfkPreload::ecstasy_Hit_Handle = CrimsonEfk::ReloadEffect(CrimsonEfkPreload::ecstasy_Hit_Handle, CrimsonEfkPreload::ecstasy_Hit_Path, 70.0f);

	// Each active RoseShl gets its own persistent matrix so the follow-pointer
	// inside PlayEffectAtMatrix stays valid and doesn't clobber other instances.
	auto& matrix = s_ecstasyRoseMatrices[shlActorAddr];
	constexpr float rotationToRadians = 6.28318530717958647692f / 65536.0f;
	float yaw = static_cast<float>(shlActor.rotation) * rotationToRadians;
	float c = std::cos(yaw);
	float s = std::sin(yaw);
	matrix[0] = c;   matrix[4] = 0;  matrix[8] = s;   matrix[12] = shlActor.position.x;
	matrix[1] = 0;   matrix[5] = 1;  matrix[9] = 0;   matrix[13] = shlActor.position.y;
	matrix[2] = -s;  matrix[6] = 0;  matrix[10] = c;  matrix[14] = shlActor.position.z;
	matrix[3] = 0;   matrix[7] = 0;  matrix[11] = 0;  matrix[15] = 1.0f;
	CrimsonEfk::PlayEffectAtMatrix(CrimsonEfkPreload::ecstasy_Hit_Handle, matrix.data(), NULL);
	CrimsonSDL::PlayEcstasyHit(shlActorAddr, RoseShlHitAnActor(shlActor));
}

uint8 CheckChargeMechanics(uintptr_t playerAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);

	if (CrimsonGameplay::HasFastShotgunCharge(actorData)) {
		return 1;
	}
	else if (actorData.character == CHARACTER::VERGIL) {
		if (actorData.buttons[0] & GetBinding(BINDING::SHOOT) && 
			activeCrimsonGameplay.Gameplay.Vergil.swordFormationsShortcut >=
			SWORDFORMATIONSHORTCUT::ON) {
			return 2;
		}
	}

	return 0;
}

uintptr_t CheckPlayerClosestToOrb(uintptr_t playerAddr, vec4* orbPos) {
	uintptr_t closestAddr = playerAddr;
	float closestDist = FLT_MAX;

	ForEachSpawnedPlayerActor([&](PlayerActorData& playerActor, NewActorData&, uint8 playerIndex, uint8 characterIndex, 
		uint8 entityIndex) {
		float dist = CrimsonReversedCalls::CalcDistanceVec4_sub_14032E5F0(&playerActor.position, orbPos);
		if (dist < closestDist) {
			closestDist = dist;
			closestAddr = (uintptr_t)&playerActor;
		}
	});

	ForEachVanillaPlayerActor([&](PlayerActorData& playerActor, uint8 pIndex, uint8 entityIndex) {
		float dist = CrimsonReversedCalls::CalcDistanceVec4_sub_14032E5F0(&playerActor.position, orbPos);
		if (dist < closestDist) {
			closestDist = dist;
			closestAddr = (uintptr_t)&playerActor;
		}
	});

	return closestAddr;
}

uint8 CheckSummonedSwordFormationShortcutInput(uintptr_t playerAddr, uintptr_t shlAddr) {
	auto& actorData = *reinterpret_cast<PlayerActorData*>(playerAddr);
	uint8 playerIndex = actorData.newPlayerIndex;
	uint8 entityIndex = actorData.newEntityIndex;
	auto& gamepad = GetGamepad(actorData.newGamepad);
	auto tiltDirection = GetRelativeTiltDirection(actorData);
	bool spiralSwordsActive = *reinterpret_cast<bool*>(playerAddr + 0xB598);
	bool spiralSwordsActive2 = *reinterpret_cast<bool*>(shlAddr + 0x9);
	float spiralHoldTimer = *reinterpret_cast<float*>(playerAddr + 0x68F8);
	const float GRACE_PERIOD = 0.2f; // 200 ms grace period after input to allow for formation change
	const float graceDelta = ImGui::GetIO().DeltaTime * (actorData.speed / g_FrameRateTimeMultiplier);
	bool shootDown = (gamepad.buttons[0] & GetBinding(BINDING::SHOOT)) != 0;
	auto& sf = (entityIndex == ENTITY::MAIN) ? crimsonPlayer[playerIndex].swordFormationTracker :
		crimsonPlayer[playerIndex].swordFormationTrackerClone;
	// This function interacts with CrimsonGameplay::VergilTrackSwordFormationBuffer in order to lock directional inputs once you confirm
	// the formation you want. Making it easier to choose between Blistering/Storm/Spiral Swords.
	// case 2: Blistering Swords
	// case 1: Storm Swords
	// case 0: Spiral Swords
	*(BYTE*)(playerAddr + 0xB5E6) = CrimsonReversedCalls::CPlayerSetSwordFormationTargetIndex_sub_140224180(playerAddr);

	if (CrimsonGameplay::BlocksMirageCloneSummonedSwords(actorData)) {
		return 0;
	}

	if (spiralSwordsActive2 && sf.bufferedFormation == 0) {
		if (actorData.lockOn && shootDown && tiltDirection == TILT_DIRECTION::UP) {
			return
				activeCrimsonGameplay.Gameplay.Vergil.swordFormationsShortcut == SWORDFORMATIONSHORTCUT::INVERTED ?
				1 : 2;
		}
		else if (actorData.lockOn && shootDown && tiltDirection == TILT_DIRECTION::DOWN) {
			return
				activeCrimsonGameplay.Gameplay.Vergil.swordFormationsShortcut == SWORDFORMATIONSHORTCUT::INVERTED ?
				2 : 1;
		}
		else {
			return  0;
		}

		if (sf.gracePeriodTimer > 0.05f) {
			// lock the Desired Formation
			sf.formationBuffered = true;
		}
	}

	return sf.bufferedFormation;
}

// DrawCutsceneLetterbox_sub_140329380: returning without calling the original skips both black bars.
static Utility::Detour_t* s_cutsceneLetterboxHook = nullptr;

static void __fastcall CutsceneLetterboxDetour(void* settings) {
	if (activeCrimsonConfig.System.disableCutsceneLetterbox) {
		return;
	}

	using DrawLetterboxFn = void(__fastcall*)(void*);
	uintptr_t trampoline_raw = s_cutsceneLetterboxHook->GetTrampoline();
	reinterpret_cast<DrawLetterboxFn>(trampoline_raw)(settings);
}

static void InitShootingStarDetours() {
	using namespace Utility;

	// From ExecuteYamatoRave1Move_sub_14021BDE0:
	// dmc3.exe+21BF54 - 0F B6 83 C6 39 00 00 - movzx eax, byte ptr [rbx+39C6h]
	static std::unique_ptr<Detour_t> ravePerFrameHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x21BF54, &ShootingStarRavePerFrameDetour, 7);
	g_ShootingStarRavePerFrame_ReturnAddr = ravePerFrameHook->GetReturnAddress();
	g_ShootingStarRavePerFrame_SkipAddr = (uintptr_t)appBaseAddr + 0x21BF7E;
	g_ShootingStarRavePerFrameCheckCall = &CrimsonShootingStar::OnYamatoRavePerFrame;
	if (!ravePerFrameHook->Toggle(true)) {
		Log("Shooting Star: couldn't hook Rave 1 per-frame strip");
	}

	// dmc3.exe+21BF3F - E8 5C 3E FC FF - call CPlFallTransition_sub_1401DFDA0
	static std::unique_ptr<Detour_t> fallTransitionHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x21BF3F, &ShootingStarFallTransitionDetour, 5);
	g_ShootingStarFall_ReturnAddr = fallTransitionHook->GetReturnAddress();
	g_ShootingStarFall_Call = (uintptr_t)appBaseAddr + 0x1DFDA0;
	g_ShootingStarFallPrepareCall = &CrimsonShootingStar::PrepareFallTransition;
	if (!fallTransitionHook->Toggle(true)) {
		Log("Shooting Star: couldn't hook fall transition");
	}

	// dmc3.exe+21BFF1 - call PlayAnimation_sub_1401EFB90
	static std::unique_ptr<Detour_t> raveAnimHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x21BFF1, &ShootingStarRaveAnimDetour, 5);
	g_ShootingStarRaveAnim_ReturnAddr = raveAnimHook->GetReturnAddress();
	g_ShootingStarRaveAnim_Call = (uintptr_t)appBaseAddr + 0x1EFB90;
	g_ShootingStarRaveAnimCheckCall = &CrimsonShootingStar::OnYamatoRaveAnimStart;
	if (!raveAnimHook->Toggle(true)) {
		Log("Shooting Star: couldn't hook Rave 1 animation");
	}

	// dmc3.exe+21C040 - E8 0B 10 FE FF - call ApplyNewXInertiaCPl_sub_1401FD050
	static std::unique_ptr<Detour_t> startXHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x21C040, &ShootingStarStartXDetour, 5);
	g_ShootingStarStartX_ReturnAddr = startXHook->GetReturnAddress();
	g_ShootingStarStartX_Call = (uintptr_t)appBaseAddr + 0x1FD050;
	g_ShootingStarStartXCheckCall = &CrimsonShootingStar::OnYamatoRaveStartX;
	if (!startXHook->Toggle(true)) {
		Log("Shooting Star: couldn't hook X inertia");
	}

	// dmc3.exe+21C062 - E8 A9 10 FE FF - call ApplyNewYInertiaCPl_sub_1401FD110
	static std::unique_ptr<Detour_t> startYHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x21C062, &ShootingStarStartYDetour, 5);
	g_ShootingStarStartY_ReturnAddr = startYHook->GetReturnAddress();
	g_ShootingStarStartY_Call = (uintptr_t)appBaseAddr + 0x1FD110;
	g_ShootingStarStartYCheckCall = &CrimsonShootingStar::OnYamatoRaveStartY;
	if (!startYHook->Toggle(true)) {
		Log("Shooting Star: couldn't hook Y inertia");
	}

	// dmc3.exe+21C0C6 - 48 8B 07 - mov rax, [rdi]
	// dmc3.exe+21C0C9 - 41 B0 01 - mov r8b, 1
	static std::unique_ptr<Detour_t> yamatoCallHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x21C0C6, &ShootingStarYamatoCallDetour, 0);
	g_ShootingStarYamatoCallCheckCall = &CrimsonShootingStar::IsActiveByAddress;
	g_ShootingStarYamatoCall_ContinueAddr = (uintptr_t)appBaseAddr + 0x21C0DB;
	if (!yamatoCallHook->Toggle(true)) {
		Log("Shooting Star: couldn't hook Yamato weapon call");
	} else {
		g_ShootingStarYamatoCall_Trampoline = (uintptr_t)yamatoCallHook->GetTrampoline();
	}

	// dmc3.exe+21C167 - E8 C4 FD E6 FF - call PlayVFX2_sub_14008BF30
	static std::unique_ptr<Detour_t> vfxHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x21C167, &ShootingStarRaveVfxDetour, 5);
	g_ShootingStarRaveVfx_ReturnAddr = vfxHook->GetReturnAddress();
	g_ShootingStarRaveVfx_Call = (uintptr_t)appBaseAddr + 0x8BF30;
	g_ShootingStarRaveVfxCheckCall = &CrimsonShootingStar::IsActiveByAddress;
	if (!vfxHook->Toggle(true)) {
		Log("Shooting Star: couldn't hook Rave 1 VFX");
	}

	// dmc3.exe+1DB6A0 - CPl021Shl01SummonedSwordTravel_sub_1401DB6A0
	static std::unique_ptr<Detour_t> travelHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DB6A0, &ShootingStarTravelDetour, 0);
	g_ShootingStarTravelCheckCall = &CrimsonShootingStar::OnSummonedSwordTravel;
	if (!travelHook->Toggle(true)) {
		Log("Shooting Star: couldn't hook Summoned Sword travel");
	}
	g_ShootingStarTravel_ReturnAddr = travelHook->GetReturnAddress();

	// dmc3.exe+5C630 - CollisionSpawnSlotJoints_sub_14005C630
	static std::unique_ptr<Detour_t> collisionSpawnHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5C630, &ShootingStarCollisionSpawnDetour, 0);
	g_ShootingStarCollisionSpawnCheckCall = &CrimsonShootingStar::ShouldSuppressMotionCollision;
	if (!collisionSpawnHook->Toggle(true)) {
		Log("Shooting Star: couldn't hook Shooting Star collision suppression");
	}
	g_ShootingStarCollisionSpawn_ReturnAddr = collisionSpawnHook->GetReturnAddress();

	// dmc3.exe+21BFB6 - 0F 28 74 24 40 - movaps xmm6, [rsp+40h]
	static std::unique_ptr<Detour_t> inertiaZeroHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x21BFB6, &ShootingStarInertiaZeroDetour, 5);
	g_ShootingStarInertiaZero_ReturnAddr = inertiaZeroHook->GetReturnAddress();
	g_ShootingStarInertiaZero_SkipAddr = (uintptr_t)appBaseAddr + 0x21BEF4;
	g_ShootingStarInertiaZeroCheckCall = &CrimsonShootingStar::IsActiveByAddress;
	g_FasterSummonedSwordsShootingStarCheckCall = &CrimsonShootingStar::IsTrackedShlAddress;
	if (!inertiaZeroHook->Toggle(true)) {
		Log("Shooting Star: couldn't hook horizontal inertia zeroing");
	}
}

static CrimsonDarkslayer::DimensionSlashCancelRoute RouteDimensionSlashCancel(
	PlayerActorData& actorData, const MoveRecord& record) {
	if (CrimsonAerialTweaks::ShouldFireSummonedSwordsDuringAirStinger(actorData, record)) {
		return CrimsonDarkslayer::DimensionSlashCancelRoute::TryMove;
	}
	return CrimsonDarkslayer::GetDimensionSlashCancelRoute(actorData, record);
}

void InitDetours() {
    using namespace Utility;
    g_appBaseAddr = (uintptr_t)appBaseAddr;
    InitShootingStarDetours();

	// dmc3.exe+219C50 - 0F B6 81 A4 3F 00 00 - movzx eax, byte ptr [rcx+3FA4h]
	static std::unique_ptr<Detour_t> aerialVergilMovesHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x219C50, (uintptr_t)&AerialTweaksVergilMovesControllerStub, 0);
	if (!aerialVergilMovesHook->Toggle(true)) {
		Log("Aerial Tweaks: couldn't hook Vergil moves controller");
	} else {
		CrimsonAerialTweaks::SetVergilMovesControllerTrampoline((uintptr_t)aerialVergilMovesHook->GetTrampoline());
	}

	// dmc3.exe+21DD80 - BA 03 00 00 00 - mov edx,3
	// dmc3.exe+21DD85 - 48 8B CB       - mov rcx,rbx
	// dmc3.exe+21DD88 - 48 83 C4 40    - add rsp,40h
	// dmc3.exe+21DD8C - 5B             - pop rbx
	// dmc3.exe+21DD8D - E9 AE D7 FD FF - jmp CPlApplyActionTravel_sub_1401FB540
	static std::unique_ptr<Detour_t> aerialRisingSunTravelHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x21DD80, &AerialTweaksRisingSunTravelStub, 5);
	if (!aerialRisingSunTravelHook->Toggle(true)) {
		Log("Aerial Tweaks: couldn't hook Rising Sun travel");
	}

	// dmc3.exe+1FB300 - 48 89 5C 24 08 - mov [rsp+08],rbx
	static std::unique_ptr<Detour_t> aerialTriggerGravityHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1FB300, (uintptr_t)&AerialTweaksTriggerGravityStub, 0);
	if (!aerialTriggerGravityHook->Toggle(true)) {
		Log("Aerial Tweaks: couldn't hook TriggerCPlayerGravity");
	} else {
		CrimsonAerialTweaks::SetTriggerCPlayerGravityTrampoline((uintptr_t)aerialTriggerGravityHook->GetTrampoline());
	}

	// ExecuteWhirlwindLaunchMove_sub_1401FFFF0
	// dmc3.exe+1FFFF0 - 40 53 - push rbx
	// dmc3.exe+1FFFF2 - 48 83 EC 40 - sub rsp,40h
	static std::unique_ptr<Detour_t> aerialWhirlwindLaunchHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1FFFF0, (uintptr_t)&AerialTweaksWhirlwindLaunchStub, 0);
	if (!aerialWhirlwindLaunchHook->Toggle(true)) {
		Log("Aerial Tweaks: couldn't hook Whirlwind launch entry");
	} else {
		CrimsonAerialTweaks::SetWhirlwindLaunchTrampoline((uintptr_t)aerialWhirlwindLaunchHook->GetTrampoline());
	}

	// ExecuteRisingDragonMove_sub_140202490
	// dmc3.exe+202490 - 40 53 - push rbx
	// dmc3.exe+202492 - 48 83 EC 40 - sub rsp,40h
	static std::unique_ptr<Detour_t> aerialRisingDragonLaunchHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x202490, (uintptr_t)&AerialTweaksRisingDragonLaunchStub, 0);
	if (!aerialRisingDragonLaunchHook->Toggle(true)) {
		Log("Aerial Tweaks: couldn't hook Rising Dragon launch entry");
	} else {
		CrimsonAerialTweaks::SetRisingDragonLaunchTrampoline((uintptr_t)aerialRisingDragonLaunchHook->GetTrampoline());
	}

	// CPlTryTriggerMove_sub_1401E6300
	// dmc3.exe+1E6300 - 48 89 5C 24 08 - mov [rsp+08h],rbx
	static std::unique_ptr<Detour_t> aerialTryTriggerMoveHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E6300, (uintptr_t)&AerialTweaksTryTriggerMoveStub, 0);
	if (!aerialTryTriggerMoveHook->Toggle(true)) {
		Log("Aerial Tweaks: couldn't hook CPlTryTriggerMove candidate");
	} else {
		CrimsonAerialTweaks::SetTryTriggerMoveTrampoline((uintptr_t)aerialTryTriggerMoveHook->GetTrampoline());
	}

	// sub_1401F1EF0
	// dmc3.exe+1F1EF0 - 40 57 - push rdi
	// dmc3.exe+1F1EF2 - 48 81 EC 80 00 00 00 - sub rsp,80h
	static std::unique_ptr<Detour_t> aerialAirTrickHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1F1EF0, (uintptr_t)&AerialTweaksAirTrickStub, 0);
	aerialAirTrickHook->SetPostHookEnableCallback([](Detour_t* detour) {
		CrimsonAerialTweaks::SetAirTrickTrampoline((uintptr_t)detour->GetTrampoline());
	});
	if (!aerialAirTrickHook->Toggle(true)) {
		Log("Aerial Tweaks: couldn't hook Air Trick tick (sub_1401F1EF0)");
	}

	// dmc3.exe+1EC0C6 - E8 45 0A 01 00 - call CPlSetModelEffectMode_sub_1401FCB10 (clear)
	// dmc3.exe+1ED0A4 - E8 67 FA 00 00 - call CPlSetModelEffectMode_sub_1401FCB10 (fade)
	// dmc3.exe+1ED143 - E8 C8 F9 00 00 - call CPlSetModelEffectMode_sub_1401FCB10 (set)
	// dmc3.exe+1EDA90 - E8 7B F0 00 00 - call CPlSetModelEffectMode_sub_1401FCB10 (flash)
	static Detour_t actorHitOverlayHooks[] = {
		{(uintptr_t)appBaseAddr + 0x1EC0C6, &ActorHitResetOverlayDetour, 5},
		{(uintptr_t)appBaseAddr + 0x1ED0A4, &ActorHitFadeOverlayDetour, 5},
		{(uintptr_t)appBaseAddr + 0x1ED143, &ActorHitSetOverlayDetour, 5},
		{(uintptr_t)appBaseAddr + 0x1EDA90, &ActorHitFlashOverlayDetour, 5},
	};
	g_ActorHitOverlay_Call = &ApplyHitModelEffect;
	for (size_t i = 0; i < std::size(actorHitOverlayHooks); ++i) {
		auto& hook = actorHitOverlayHooks[i];
		g_ActorHitOverlay_ReturnAddrs[i] = hook.GetReturnAddress();
		if (!hook.Toggle(true)) {
			Log("Actor tint: couldn't hook hit overlay call %zu", i);
		}
	}

	// dmc3.exe+23D513 - E8 58 7D 0E 00 - call dmc3.UpdateScreenShake_sub_140325270
	static std::unique_ptr<Detour_t> splitScreenShakeUpdateHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x23D513, &SplitScreenShakeUpdateDetour, 5);
	g_SplitScreenShakeUpdate_ReturnAddr = splitScreenShakeUpdateHook->GetReturnAddress();
	g_SplitScreenShakeUpdate_Call = &CrimsonSplitscreen::UpdateScreenShake;
	const bool shakeUpdateReady = splitScreenShakeUpdateHook->Toggle(true);
	CrimsonSplitscreen::SetScreenShakeHookReady(shakeUpdateReady);
	if (!shakeUpdateReady) {
		Log("Splitscreen: couldn't hook screen shake update");
	}

	// CollisionReceiveAttack_sub_14004C9E0
	// dmc3.exe+4CA85 - FF 50 10 - call qword ptr [rax+10h]
	// dmc3.exe+4CA88 - 48 8D 8B D0 00 00 00 - lea rcx,[rbx+0D0h]
	static std::unique_ptr<Detour_t> vergilHitDamageHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x4CA85, &VergilHitDamageDetour, 10);
	g_VergilHitDamage_ReturnAddr = vergilHitDamageHook->GetReturnAddress();
	g_VergilHitDamage_Call = &CrimsonFastcallDetours::DispatchVergilHitDamage;
	if (!vergilHitDamageHook->Toggle(true)) {
		Log("Vergil damage: couldn't hook collision receiver damage");
	}

	// dmc3.exe+24FD73 - E8 A8 FB FF FF - call CStageSetCombo_IsWeaponMatch_sub_14024F920
	static std::unique_ptr<Detour_t> adjudicatorWeaponMatchHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x24FD73, &AdjudicatorWeaponMatchDetour, 5);
	g_AdjudicatorWeaponMatch_ReturnAddr = adjudicatorWeaponMatchHook->GetReturnAddress();
	g_AdjudicatorWeaponMatch_Call = &CrimsonStageInteraction::AdjudicatorWeaponMatch;
	if (!adjudicatorWeaponMatchHook->Toggle(true)) {
		Log("Stage interaction: couldn't hook adjudicator weapon match");
	}

	// dmc3.exe+27FF75 - E8 06 6D 0A 00 - call dmc3.exe+326C80
	static std::unique_ptr<Detour_t> bossHUD2CaptureHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x27FF75, &BossHUD2CaptureDetour, 5);
	g_BossHUD2Capture_ReturnAddr = bossHUD2CaptureHook->GetReturnAddress();
	g_BossHUD2Capture_Call = &CrimsonHUD::CaptureBossHUD2Bridge;
	if (!bossHUD2CaptureHook->Toggle(true)) {
		Log("Crimson HUD 2.0: couldn't hook boss bar visibility");
	}

	// dmc3.exe+336679 - E8 92 FE D0 FF - call dmc3.exe+46510
	static std::unique_ptr<Detour_t> buttonPromptTextureHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x336679, &ButtonPromptTextureDetour, 5);
	g_ButtonPromptTexture_ReturnAddr = buttonPromptTextureHook->GetReturnAddress();
	g_ButtonPromptTexture_Fixup = (uintptr_t)appBaseAddr + 0x46510;
	g_ButtonPromptTexture_Callback = &CrimsonButtonPrompts::ButtonPromptTextureLoad;
	if (!buttonPromptTextureHook->Toggle(true)) {
		Log("Button prompts: couldn't hook texture loading");
	}

	// dmc3.exe+2F0F76 - 4C 8B 7C 24 58 - mov r15,[rsp+58h]
	// dmc3.exe+2F0F7B - 4C 8B 74 24 50 - mov r14,[rsp+50h]
	// FlushMenuTextSegment_sub_1402F0EA0 restores its r14/r15 right after FontPrintf_sub_1402EB1F0,
	// when r14d/r15d still hold the segment start x/y. Only feeds the menu mouse debug overlay.
	static std::unique_ptr<Detour_t> menuTextRectHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2F0F76, &MenuTextRectDetour, 10);
	g_MenuTextRect_ReturnAddr = menuTextRectHook->GetReturnAddress();
	g_MenuTextRect_Call = (uintptr_t)&CrimsonMouseMenu::OnMenuTextSegment;
	if (!menuTextRectHook->Toggle(true)) {
		Log("Menu mouse: couldn't hook FlushMenuTextSegment");
	}

	// dmc3.exe+2F0EA0 - 40 56 - push rsi
	// dmc3.exe+2F0EA2 - 57 - push rdi
	// dmc3.exe+2F0EA3 - 41 54 - push r12
	// dmc3.exe+2F0EA5 - 48 83 EC 20 - sub rsp,20h
	// FlushMenuTextSegment_sub_1402F0EA0 entry, hides the ':label' segment after a button icon so ImGui draws it
	static std::unique_ptr<Detour_t> menuTextSegmentBeginHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2F0EA0, &MenuTextSegmentBeginDetour, 9);
	g_MenuTextSegmentBegin_ReturnAddr = menuTextSegmentBeginHook->GetReturnAddress();
	g_MenuTextSegmentBegin_Call = (uintptr_t)&CrimsonButtonPrompts::OnMenuTextSegmentBegin;
	if (!menuTextSegmentBeginHook->Toggle(true)) {
		Log("Button prompts: couldn't hook FlushMenuTextSegment entry");
	}

	// dmc3_main, stock RenderFrame at loop top, we skip it and pace here instead, right before UpdatePostFrame polls input
	// dmc3.exe+2C5F7E - 48 8D 0D 4B74AA00 - lea rcx,[dmc3.exe+D6D3D0]
	// dmc3.exe+2C5F85 - E8 661E0700 - call dmc3.exe+337DF0
	static std::unique_ptr<Detour_t> paceHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C5F7E, &ReduceInputLatencyPaceDetour, 12);
	g_ReduceInputLatencyPace_ReturnAddr = paceHook->GetReturnAddress();
	g_ReduceInputLatencyPace_Call = (uintptr_t)&FramePacing_PaceBeforeUpdate;

	// dmc3_main loop end, RenderFrame_sub_140337DF0 right after the update so the frame we present has this loop's input
	// dmc3.exe+2C5FE2 - E9 C9FEFFFF - jmp dmc3.exe+2C5EB0
	static std::unique_ptr<Detour_t> renderHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C5FE2, &ReduceInputLatencyRenderDetour, 5);
	g_ReduceInputLatencyRender_Ctx = (uintptr_t)appBaseAddr + 0xD6D3D0;
	g_ReduceInputLatencyRender_FrameCall = (uintptr_t)appBaseAddr + 0x337DF0;
	g_ReduceInputLatencyRender_LoopTopAddr = (uintptr_t)appBaseAddr + 0x2C5EB0;

	paceHook->Toggle(true);
	renderHook->Toggle(true);

	// cEnemySetCtrl__spawnGuy_sub_1401A4680
	//dmc3.exe+1A4680 - 40 57 - push rdi
	CameraCtrlInitDetour();
	CameraSwitchInitDetour();
	CameraWallCheckDetour();
	CameraSweepEyeDetour();
	LdkInitDetour();
	CrimsonEfk::EffekInitRenderHook();
	Graphics::InitVertexRing();

	// FixShadowDepthCopyQuad, points FX_ShadowPrepare_sub_140040A80's depth copy at our pre-flipped tri
	// dmc3.exe+40BBD - 48 8D 05 4C065200 - lea rax,[dmc3.exe+561210]
	static std::unique_ptr<Utility::Detour_t> FixShadowDepthCopyQuadHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x40BBD, &FixShadowDepthCopyQuadDetour, 7);
	g_FixShadowDepthCopyQuad_ReturnAddr = FixShadowDepthCopyQuadHook->GetReturnAddress();
	g_FixShadowDepthCopyQuadAddr = (std::uint64_t)Graphics::shadowDepthCopyQuad;
	FixShadowDepthCopyQuadHook->Toggle(true);

	CrimsonSplitscreen::InitHooks();
	HUD_InitAdjustmentHooks();
	CrimsonOnTick::ToggleOnTickFuncs(true);

	// AddToMirageGauge
	//dmc3.exe + 1E0BB2 - F3 0F58 89 B83E0000 - addss xmm1, [rcx + 00003EB8] 
	//dmc3.exe + 1E0B8E - 80 B9 9B3E0000 01 - cmp byte ptr[rcx + 00003E9B], 01 - original code, 
    // comparing if DT is on or not to add DT, but still holding the value to add at xmm1
	static std::unique_ptr<Utility::Detour_t> AddToMirageGaugeHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E0B8E, &AddToMirageGaugeDetour, 7);
	g_AddToMirageGauge_ReturnAddr = AddToMirageGaugeHook->GetReturnAddress();
	AddToMirageGaugeHook->Toggle(true);
	g_AddToMirageGaugeCall = &AddingToPlayersMirageGauge;

	// dmc3.exe+2E6878 - 4C 8B 07 - mov r8,[rdi]
	// dmc3.exe+2E687B - 48 8B CF - mov rcx,rdi
	// CEffect_DrawModel_sub_1402E6040, ESI is the native alpha reused for the packed tint and SetMeshAlpha.
	static std::unique_ptr<Utility::Detour_t> scaleDoppelgangerFluxAlphaHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2E6878, &ScaleDoppelgangerFluxAlphaDetour, 6);
	g_ScaleDoppelgangerFluxAlpha_ReturnAddr = scaleDoppelgangerFluxAlphaHook->GetReturnAddress();
	g_ScaleDoppelgangerFluxAlpha_Call = &CrimsonFX::ScaleDoppelgangerFluxAlpha;
	if (!scaleDoppelgangerFluxAlphaHook->Toggle(true)) {
		Log("Doppelganger flux: couldn't hook model draw alpha");
	}

	// LandCPlayer_sub_1401E04A0, clears the Air Stinger count on landing
	// dmc3.exe+1E04A0 - 40 53 - push rbx
	// dmc3.exe+1E04A2 - 48 83 EC 40 - sub rsp,40h
	static std::unique_ptr<Utility::Detour_t> resetAirStingerOnLandingHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E04A0, &ResetAirStingerOnLandingDetour, 6);
	g_ResetAirStingerOnLanding_ReturnAddr = resetAirStingerOnLandingHook->GetReturnAddress();
	g_ResetAirStingerOnLanding_Call = &CrimsonGameplay::ResetAirStingerOnLanding;
	if (!resetAirStingerOnLandingHook->Toggle(true)) {
		Log("Air Stinger: couldn't hook landing reset");
	}

	// ProcFogPass_sub_14003FC60, skips only the mist draw so the builder and teleports stay vanilla
	// dmc3.exe+3FCAE - F6 05 EB 0E 52 00 20 - test byte ptr [EfxPostEffectMask_140560BA0], 20h
	// dmc3.exe+3FCB5 - 0F 84 84 04 00 00 - jz dmc3.exe+4013F
	static std::unique_ptr<Utility::Detour_t> MistPassHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x3FCAE, &MistPassDetour, 13);
	g_MistPass_ReturnAddr = MistPassHook->GetReturnAddress();
	g_MistPass_SkipAddr = (uintptr_t)appBaseAddr + 0x4013F;
	g_MistPass_MaskAddr = (uintptr_t)appBaseAddr + 0x560BA0;
	MistPassHook->Toggle(true);

	// CPlTriggerMoves_sub_1401E5B90, same action filter. Full Consecutive Directional Moves lets the current directional record through
	// dmc3.exe+1E5D59 - 0F B6 47 04 - movzx eax,byte ptr [rdi+04]
	// dmc3.exe+1E5D5D - 38 46 08 - cmp [rsi+08],al
	// dmc3.exe+1E5D60 - 0F 84 C8 00 00 00 - je dmc3.exe+1E5E2E
	static std::unique_ptr<Utility::Detour_t> ConsecutiveDirectionalMovesHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E5D59, &ConsecutiveDirectionalMovesDetour, 13);
	g_ConsecutiveDirectionalMoves_ReturnAddr = ConsecutiveDirectionalMovesHook->GetReturnAddress();
	g_ConsecutiveDirectionalMoves_SkipAddr = (uintptr_t)appBaseAddr + 0x1E5E2E;
	ConsecutiveDirectionalMovesHook->Toggle(true);

	// CameraHittingWallDetection
	// dmc3.exe+60301 - 45 8B F7              - mov r14d,r15d
	// dmc3.exe+60304 - 85 C0                 - test eax,eax { Camera Hitting Wall ? }
	static std::unique_ptr<Utility::Detour_t> CamHittingWallHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x60301, &CamHittingWallDetour, 5);
	g_CamHittingWall_ReturnAddr = CamHittingWallHook->GetReturnAddress();
	g_CamHittingWall_ConditionalAddr = &g_cameraHittingWall;
	CamHittingWallHook->Toggle(true);

	// CutsceneCameraFOV
	// dmc3.exe+3250A0 - 40 53             - push rbx
	// dmc3.exe+3250A2 - 48 83 EC 40       - sub rsp,40
	static std::unique_ptr<Utility::Detour_t> cutsceneCameraFOVHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x3250A0, &CutsceneCameraFOVDetour, 6);
	g_CutsceneCameraFOV_ReturnAddr = cutsceneCameraFOVHook->GetReturnAddress();
	g_CutsceneCameraFOV_MultiplierAddr = &activeCrimsonConfig.Camera.cutsceneFovMultiplier;
	g_CutsceneCameraFOV_GameplayReturnAddr = (uintptr_t)appBaseAddr + 0x5614D;
	g_CutsceneCameraFOV_PreviewReturnAddr = (uintptr_t)appBaseAddr + 0x243EC7;
	cutsceneCameraFOVHook->Toggle(true);

	// SkipCutscenes, these make Dante take Vergil's no-cutscene path in CSceneDemo_Update_sub_140238AD0 so the font never gets swapped out
	// dmc3.exe+238B97 - 80 3D C6 66 A5 00 03 - cmp byte ptr [dmc3.exe+C8F264],03 { font reset, latches the skip }
	// dmc3.exe+238B9E - 75 11 - jne dmc3.exe+238BB1
	static std::unique_ptr<Utility::Detour_t> skipCutscenesFontReleaseHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x238B97, &SkipCutscenesFontReleaseDetour, 7);
	g_SkipCutscenesFontRelease_ReturnAddr = skipCutscenesFontReleaseHook->GetReturnAddress();
	skipCutscenesFontReleaseHook->Toggle(true);

	// dmc3.exe+238BD0 - 80 3D 8D 66 A5 00 03 - cmp byte ptr [dmc3.exe+C8F264],03 { cutscene font load }
	static std::unique_ptr<Utility::Detour_t> skipCutscenesFontLoadHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x238BD0, &SkipCutscenesFontLoadDetour, 7);
	g_SkipCutscenesFontLoad_ReturnAddr = skipCutscenesFontLoadHook->GetReturnAddress();
	skipCutscenesFontLoadHook->Toggle(true);

	// dmc3.exe+238CC3 - 80 3D 9A 65 A5 00 03 - cmp byte ptr [dmc3.exe+C8F264],03
	// dmc3.exe+238CCA - 0F 85 92 01 00 00 - jne dmc3.exe+238E62
	static std::unique_ptr<Utility::Detour_t> skipCutscenesPlayHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x238CC3, &SkipCutscenesPlayDetour, 7);
	g_SkipCutscenesPlay_ReturnAddr = skipCutscenesPlayHook->GetReturnAddress();
	skipCutscenesPlayHook->Toggle(true);

	// dmc3.exe+239184 - 38 05 DA 60 A5 00 - cmp [dmc3.exe+C8F264],al
	// dmc3.exe+23918A - 75 18 - jne dmc3.exe+2391A4
	static std::unique_ptr<Utility::Detour_t> skipCutscenesEndHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x239184, &SkipCutscenesEndDetour, 6);
	g_SkipCutscenesEnd_ReturnAddr = skipCutscenesEndHook->GetReturnAddress();
	skipCutscenesEndHook->Toggle(true);

	// CutsceneLetterbox
	// dmc3.exe+329380 - 48 89 5C 24 08       - mov [rsp+08],rbx { the two black bars, called from UpdateSessionInGame_sub_14004F260 }
	// dmc3.exe+329385 - 55                   - push rbp
	static std::unique_ptr<Utility::Detour_t> cutsceneLetterboxHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x329380, (uintptr_t)&CutsceneLetterboxDetour, NULL, "cutscene_letterbox");
	s_cutsceneLetterboxHook = cutsceneLetterboxHook.get();
	cutsceneLetterboxHook->Toggle(true);

    // CreateEffect
    createEffectCallA  = (uintptr_t)appBaseAddr + 0x2E7CA0;
    createEffectCallB  = (uintptr_t)appBaseAddr + 0x1FAA50;
    createEffectRBXMov = (uintptr_t)appBaseAddr + 0xC18AF8;

	// InterceptCollisions
	// dmc3.exe + 2CCC98 - F3 0F 11 8B 40 01 00 00 - movss[rbx + 00000140], xmm1 { Assigning Hitbox Radius }
	static std::unique_ptr<Utility::Detour_t> InterceptCollisionsHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2CCC98, &InterceptCollisionsDetour, 8);
	g_InterceptCollisions_ReturnAddr = InterceptCollisionsHook->GetReturnAddress();
	g_InterceptCollisionsCall = &InterceptingCollisions;
	InterceptCollisionsHook->Toggle(true);

	// CollisionDebugCapture
	// dmc3.exe+5BB68 - 48 8B 48 30 - mov rcx,[rax+30h]
	// dmc3.exe+5BB6C - 80 B9 C6 00 00 00 00 - cmp byte ptr [rcx+0C6h],0
	// dmc3.exe+5BB73 - 75 50 - jne dmc3.exe+5BBC5
	static std::unique_ptr<Utility::Detour_t> CollisionDebugCaptureHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5BB68, &CollisionDebugCaptureDetour, 13);
	g_CollisionDebugCapture_DisabledAddr = (uintptr_t)appBaseAddr + 0x5BBC5;
	g_CollisionDebugCapture_EnabledAddr = (uintptr_t)appBaseAddr + 0x5BB75;
	g_CollisionDebugCaptureCall = &CrimsonCollisionDebug::CaptureCollisionLists;
	if (!CollisionDebugCaptureHook->Toggle(true)) {
		Log("Collision debug: couldn't hook collision update");
	}

	// dmc3.exe+41FEE - 4C 8B AC 24 58 01 00 00 - mov r13,[rsp+158]
	// XinputSomeUpdate_sub_140041BC0, the common exit after the keyboard merge (al = 1 when it ran).
	// The callback only presses into slot 0's record.
	static std::unique_ptr<Utility::Detour_t> mouseButtonsHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x41FEE, &MouseButtonsDetour, 8);
	g_MouseButtons_ReturnAddr = mouseButtonsHook->GetReturnAddress();
	g_MouseButtons_Call = (uintptr_t)&CrimsonMouse::InjectPadRecord;
	if (!mouseButtonsHook->Toggle(true)) {
		Log("Mouse: couldn't hook XinputSomeUpdate");
	}

	// dmc3.exe+577FF - 80 BF D8 01 00 00 00 - cmp byte ptr [rdi+1D8],0
	// UpdateCameraOrbit_sub_140057520, the orbit mode check the original jnz right after it reads.
	// The mouse yaw goes in before the orbit apply block, the stub replays the cmp last.
	static std::unique_ptr<Utility::Detour_t> mouseCameraYawHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x577FF, &MouseCameraYawDetour, 7);
	g_MouseCameraYaw_ReturnAddr = mouseCameraYawHook->GetReturnAddress();
	g_MouseCameraYaw_Call = (uintptr_t)&CrimsonMouseCamera::ApplyYaw;
	if (!mouseCameraYawHook->Toggle(true)) {
		Log("Mouse camera: couldn't hook the camera orbit");
	}

	// dmc3.exe+577E4 - F3 0F 11 87 DC 01 00 00 - movss [rdi+1DC],xmm0
	// UpdateCameraOrbit_sub_140057520, the camera reset stores its behind-the-player yaw here.
	// The callback can send the swing to a side instead.
	static std::unique_ptr<Utility::Detour_t> cameraRecenterYawHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x577E4, &CameraRecenterYawDetour, 8);
	g_CameraRecenterYaw_ReturnAddr = cameraRecenterYawHook->GetReturnAddress();
	g_CameraRecenterYaw_Call = (uintptr_t)&CrimsonCameraController::NearestSideRecenterYaw;
	if (!cameraRecenterYawHook->Toggle(true)) {
		Log("Camera reset: couldn't hook the recenter yaw");
	}

	// Character switch VFX
	// dmc3.exe+22AD73 - 48 8B 83 58 0B 00 00 - mov rax,[rbx+0B58h]
	// dmc3.exe+22AD7A - 48 85 C0             - test rax,rax
	// dmc3.exe+22AD7D - 74 04                - je dmc3.exe+22AD83
	// dmc3.exe+22AD7F - C6 40 70 01          - mov byte ptr [rax+70h],1
	static std::unique_ptr<Utility::Detour_t> characterSwitchNevanGlowHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x22AD73, &CharacterSwitchNevanGlowDetour, 16);
	g_CharacterSwitchEffects_NevanGlow_ReturnAddr = characterSwitchNevanGlowHook->GetReturnAddress();
	g_CharacterSwitchEffects_IsInactiveOwner_Call = &CrimsonFX::IsInactiveCharacterEffectOwner;
	if (!characterSwitchNevanGlowHook->Toggle(true)) {
		Log("Character switch: couldn't hook Nevan glow");
	}

	// dmc3.exe+22AC23 - 0F 84 8B 00 00 00 - je dmc3.exe+22ACB4
	static std::unique_ptr<Utility::Detour_t> characterSwitchNevanMotionHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x22AC23, &CharacterSwitchNevanMotionDetour, 6);
	g_CharacterSwitchEffects_NevanMotion_ReturnAddr = characterSwitchNevanMotionHook->GetReturnAddress();
	g_CharacterSwitchEffects_NevanMotion_Pose1Addr = (uintptr_t)appBaseAddr + 0x22ACB4;
	g_CharacterSwitchEffects_NevanMotion_InactiveAddr = (uintptr_t)appBaseAddr + 0x22AC9C;
	if (!characterSwitchNevanMotionHook->Toggle(true)) {
		Log("Character switch: couldn't hook Nevan motion");
	}

	// dmc3.exe+90C63 - 48 8B 06 - mov rax,[rsi]
	// dmc3.exe+90C66 - 48 85 C0 - test rax,rax
	// dmc3.exe+90C69 - 74 32    - je dmc3.exe+90C9D
	static std::unique_ptr<Utility::Detour_t> characterSwitchDTFluxVisibilityHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x90C63, &CharacterSwitchDTFluxVisibilityDetour, 8);
	g_CharacterSwitchEffects_DTFluxVisibility_ReturnAddr = characterSwitchDTFluxVisibilityHook->GetReturnAddress();
	g_CharacterSwitchEffects_DTFluxVisibility_SkipAddr = (uintptr_t)appBaseAddr + 0x90C9D;
	if (!characterSwitchDTFluxVisibilityHook->Toggle(true)) {
		Log("Character switch: couldn't hook DT flux visibility");
	}

	// dmc3.exe+8E606 - 48 8B 49 18 - mov rcx,[rcx+18h]
	// dmc3.exe+8E60A - 48 8D 73 60 - lea rsi,[rbx+60h]
	static std::unique_ptr<Utility::Detour_t> characterSwitchDTInitialMatrixHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x8E606, &CharacterSwitchDTInitialMatrixDetour, 8);
	g_CharacterSwitchEffects_DTInitialMatrix_ReturnAddr = characterSwitchDTInitialMatrixHook->GetReturnAddress();
	if (!characterSwitchDTInitialMatrixHook->Toggle(true)) {
		Log("Character switch: couldn't hook DT initial matrix");
	}

	// dmc3.exe+1DC480 - 48 8D 8B 80010000 - lea rcx,[rbx+00000180] { after CollisionSelectDamageData_sub_14005C840 }
	static std::unique_ptr<Utility::Detour_t> judgementCutDamageDataHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DC480, &JudgementCutDamageDataDetour, 7);
	g_JudgementCutDamageData_ReturnAddr = judgementCutDamageDataHook->GetReturnAddress();
	g_JudgementCutDamageDataCall = &SetJDCReworkDamageData;
	g_DimensionSlashDamageHookReady = judgementCutDamageDataHook->Toggle(true);
	if (!g_DimensionSlashDamageHookReady) {
		Log("Dimension Slash: couldn't hook damage data, keeping stock JDC damage");
	}

	// dmc3.exe+1EC380 - 48 89 5C 24 18 - mov [rsp+18h],rbx - shared player incoming-hit callback
	static std::unique_ptr<Utility::Detour_t> darkslayerInvulnHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EC380, &DarkslayerInvulnDetour, 5);
	g_DimensionSlashInvuln_ReturnAddr = darkslayerInvulnHook->GetReturnAddress();
	g_DimensionSlashInvulnCall = &CrimsonDarkslayer::ShouldBlockIncomingHit;
	if (!darkslayerInvulnHook->Toggle(true)) {
		Log("Darkslayer: couldn't hook incoming hit, Dimension Slash i-frames disabled");
	}

	// dmc3.exe+1E5D4D - F7 83 64 3E 00 00 00 00 01 00 - test dword ptr [rbx+3E64h], 10000h
	// dmc3.exe+1E5D57 - 74 6B - jz dmc3.exe+1E5DC4
	static_assert(CHARACTER::DANTE == 0, "Dimension Slash cancel detour expects Dante = 0");
	static_assert(CHARACTER::VERGIL == 3, "Dimension Slash cancel detour expects Vergil = 3");
	static_assert(ACTION_DANTE::DARKSLAYER_DIMENSION_SLASH == 0xDC, "Dimension Slash cancel detour expects action 0xDC");
	static_assert(ACTION_DANTE::DARKSLAYER_AIR_DIMENSION_SLASH == 0xDD, "Dimension Slash cancel detour expects action 0xDD");
	static_assert(ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_1 == 0x26, "Dimension Slash cancel detour expects Stinger level 1 = 0x26");
	static_assert(ACTION_VERGIL::YAMATO_FORCE_EDGE_STINGER_LEVEL_2 == 0x27, "Dimension Slash cancel detour expects Stinger level 2 = 0x27");
	static std::unique_ptr<Utility::Detour_t> darkslayerDimensionSlashCancelHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E5D4D, &DarkslayerDimensionSlashCancelDetour, 12);
	g_DimensionSlashCancel_ReturnAddr = darkslayerDimensionSlashCancelHook->GetReturnAddress();
	g_DimensionSlashCancel_NeutralAddr = (uintptr_t)appBaseAddr + 0x1E5DC4;
	g_DimensionSlashCancel_SkipAddr = (uintptr_t)appBaseAddr + 0x1E5E2E;
	g_DimensionSlashCancel_TryMoveAddr = (uintptr_t)appBaseAddr + 0x1E5E18;
	g_DimensionSlashCancel_RouteCall = &RouteDimensionSlashCancel;
	g_DimensionSlashCancelHookReady = darkslayerDimensionSlashCancelHook->Toggle(true);
	if (!g_DimensionSlashCancelHookReady) {
		Log("Darkslayer: couldn't hook Dimension Slash and Air Stinger attack cancels");
	}

	// dmc3.exe+1E2610 - 84 C0 - test al,al
	// dmc3.exe+1E2612 - 0F 85 C5 01 00 00 - jnz dmc3.exe+1E27DD
	static_assert(ACTOR_EVENT::ATTACK == 0x11, "Dimension Slash ledge detour expects ATTACK = 0x11");
	static_assert(STATE::IN_AIR == 2, "Dimension Slash ledge detour expects IN_AIR = 2");
	static std::unique_ptr<Utility::Detour_t> darkslayerDimensionSlashLedgeHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E2610, &DarkslayerDimensionSlashLedgeDetour, 8);
	g_DimensionSlashLedge_ReturnAddr = darkslayerDimensionSlashLedgeHook->GetReturnAddress();
	g_DimensionSlashLedge_TakenAddr = (uintptr_t)appBaseAddr + 0x1E27DD;
	if (!darkslayerDimensionSlashLedgeHook->Toggle(true)) {
		Log("Darkslayer: couldn't hook aerial Dimension Slash ledge branch");
	}

	// Always-on so Dante's Dimension Slash can replace the stock regular JDC VFX
	// dmc3.exe+1DC3B5 - E8 E6 B8 10 00 - call dmc3.PlayVFX_sub_1402E7CA0 { JudgementCut PlayVFX Call }
	static std::unique_ptr<Utility::Detour_t> judgementCutVFXHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DC3B5, &JudgementCutVFXDetour, 5);
	g_JudgementCutVFX_ReturnAddr = judgementCutVFXHook->GetReturnAddress();
	g_JudgementCutVFX_ReturnAddr2 = (uintptr_t)appBaseAddr + 0x1DC3D7;
	g_JudgementCutRegularVFXCall = (uintptr_t)appBaseAddr + 0x2E7CA0;
	g_JudgementCutVFXDispatchCall = &DispatchJudgementCutVFX;
	g_JudgementCutVFXHookReady = judgementCutVFXHook->Toggle(true);
	if (!g_JudgementCutVFXHookReady) {
		Log("Judgement Cut: couldn't hook VFX call");
	}

	g_DarkslayerJdcSettingsHooksReady = false;

	// Darkslayer Dimension Slash JDC Vergil settings
	// dmc3.exe+1DC423 - 48 8B 88 F8 3D 00 00 - mov rcx,[rax+3DF8h] - radius
	static std::unique_ptr<Utility::Detour_t> darkslayerJdcRadiusHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DC423, &DarkslayerJdcRadiusDetour, 7);
	g_DarkslayerJdcRadius_ReturnAddr = darkslayerJdcRadiusHook->GetReturnAddress();
	const bool radiusReady = darkslayerJdcRadiusHook->Toggle(true);
	if (!radiusReady) {
		Log("Darkslayer: couldn't hook Dimension Slash JDC radius");
	}

	// dmc3.exe+1DC4A8 - 48 8B 88 F8 3D 00 00 - mov rcx,[rax+3DF8h] - startup delay
	static std::unique_ptr<Utility::Detour_t> darkslayerJdcStartupDelayHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DC4A8, &DarkslayerJdcStartupDelayDetour, 7);
	g_DarkslayerJdcStartupDelay_ReturnAddr = darkslayerJdcStartupDelayHook->GetReturnAddress();
	const bool startupDelayReady = darkslayerJdcStartupDelayHook->Toggle(true);
	if (!startupDelayReady) {
		Log("Darkslayer: couldn't hook Dimension Slash JDC startup delay");
	}

	// dmc3.exe+1DC181 - 48 8B 88 F8 3D 00 00 - mov rcx,[rax+3DF8h] - active delay
	static std::unique_ptr<Utility::Detour_t> darkslayerJdcActiveDelayHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DC181, &DarkslayerJdcActiveDelayDetour, 7);
	g_DarkslayerJdcActiveDelay_ReturnAddr = darkslayerJdcActiveDelayHook->GetReturnAddress();
	const bool activeDelayReady = darkslayerJdcActiveDelayHook->Toggle(true);
	if (!activeDelayReady) {
		Log("Darkslayer: couldn't hook Dimension Slash JDC active delay");
	}
	g_DarkslayerJdcSettingsHooksReady = radiusReady && startupDelayReady && activeDelayReady;

	// dmc3.exe+1DC5F2 - F3 0F 10 57 14 - movss xmm2,[rdi+14h] - JDC collision while the shell is active
	static std::unique_ptr<Utility::Detour_t> darkslayerDimensionSlashImpactHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DC5F2, &DarkslayerDimensionSlashImpactDetour, 5);
	g_DimensionSlashImpact_ReturnAddr = darkslayerDimensionSlashImpactHook->GetReturnAddress();
	g_DimensionSlashImpactCall = &CrimsonDarkslayer::OnDimensionSlashImpact;
	g_DimensionSlashImpactHookReady = darkslayerDimensionSlashImpactHook->Toggle(true);
	if (!g_DimensionSlashImpactHookReady) {
		Log("Darkslayer: couldn't hook Dimension Slash JDC collision impact");
	}

	// dmc3.exe+92CAC - E8 FF AE FF FF - call CEfcPub_Init_sub_14008DBB0
	static std::unique_ptr<Utility::Detour_t> darkslayerRaveEffectsHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x92CAC, &DarkslayerRaveEffectsDetour, 5);
	g_DarkslayerRaveEffects_ReturnAddr = darkslayerRaveEffectsHook->GetReturnAddress();
	g_DarkslayerRaveEffectsCall = &InitCEfcPub;
	if (!darkslayerRaveEffectsHook->Toggle(true)) {
		Log("Darkslayer: couldn't hook Rave native effects");
	}

	// dmc3.exe+9050F - 0F 83 2E 24 00 00 - jnb dmc3.exe+92943
	// dmc3.exe+90515 - BB 01 00 00 00 - mov ebx,1
	static std::unique_ptr<Utility::Detour_t> syncShotgunChargeFlashHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x9050F, &SyncShotgunChargeFlashDetour, 11);
	g_SyncShotgunChargeFlash_ReturnAddr = syncShotgunChargeFlashHook->GetReturnAddress();
	g_SyncShotgunChargeFlash_SkipAddr = (uintptr_t)appBaseAddr + 0x92943;
	g_SyncShotgunChargeFlashCall = &CrimsonGameplay::SyncShotgunChargeFlash;
	if (!syncShotgunChargeFlashHook->Toggle(true)) {
		Log("Shotgun: couldn't hook charge flash");
	}

    // VergilNeutralTrick // func is already detoured, Crimson.MobilityFunction<27>+B1
    // static std::unique_ptr<Utility::Detour_t> VergilNeutralTrickHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x0,
    // &VergilNeutralTrickDetour, 5); g_VergilNeutralTrick_ReturnAddr = VergilNeutralTrickHook->GetReturnAddress();
    // VergilNeutralTrickHook->Toggle(true);

	// dmc3.exe+280C21 - 66 41 83 04 24 F0 - add word ptr [r12],-16
	if (std::memcmp(appBaseAddr + 0x280C21, "\x66\x41\x83\x04\x24\xF0", 6) == 0) {
		static std::unique_ptr<Utility::Detour_t> classicWeaponHudAlphaHook =
			std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x280C21, &ClassicWeaponHudAlphaDetour, 6);
		g_ClassicWeaponHudAlpha_ReturnAddr = classicWeaponHudAlphaHook->GetReturnAddress();
		if (!classicWeaponHudAlphaHook->Toggle(true)) {
			Log("Menu animation: couldn't hook classic weapon HUD alpha step");
		}
	} else {
		Log("Menu animation: unexpected classic weapon HUD alpha step, leaving stock alpha");
	}
}

// Set when an Artemis shot move starts, consumed by the first fire of the air shot (ArtemisAirFireGate).
static std::unordered_map<uintptr_t, bool> s_artemisFireArmed;

// What the shot move's fill acquired with, so the volley can rebuild the same locks.
struct ArtemisFillInfo {
	bool multiLock = false;
	uint8 acquireFlag = 1;
};
static std::unordered_map<uintptr_t, ArtemisFillInfo> s_artemisFillInfo;

// styleLevel belongs to the active style, so read saved Gunslinger progress when we're in another style.
static uint32 ArtemisGunslingerLevel(const PlayerActorDataBase& actor) {
	if (actor.style == STYLE::GUNSLINGER) {
		return actor.styleLevel;
	}
	if (activeConfig.Actor.enable) {
		return heldStyleExpDataDante.accumulatedStyleLevels[STYLE::GUNSLINGER];
	}
	const auto& sessionData = *reinterpret_cast<const SessionData*>(appBaseAddr + 0xC8F250);
	return sessionData.styleLevels[STYLE::GUNSLINGER];
}

// Acquires locks until the table holds targetLocks. The multi-lock acquire only stacks on an entry that is flagged as locked,
// so when it refuses the plain one spreads to the next target. Returns one character per attempt: 1 acquired, s spread, 0 refused.
static std::string ArtemisAcquireLocks(uint8* lockOn, uint32 targetLocks, bool multiLock, uint8 acquireFlag) {
	using LockOnCountFn = uint32(__fastcall*)(uint8*);
	using LockOnAcquireFn = char(__fastcall*)(uint8*, uint8);
	auto getCount = reinterpret_cast<LockOnCountFn>(appBaseAddr + 0x1BA690);
	auto acquire = reinterpret_cast<LockOnAcquireFn>(appBaseAddr + (multiLock ? 0x1BBA30 : 0x1BB950));
	auto spreadAcquire = reinterpret_cast<LockOnAcquireFn>(appBaseAddr + 0x1BB950);

	std::string results;
	// The lock table has 10 slots.
	for (uint8 attempts = 0; attempts < 10 && getCount(lockOn) < targetLocks; attempts++) {
		char result = acquire(lockOn, acquireFlag);
		char used = '1';
		if (result != 1 && multiLock) {
			result = spreadAcquire(lockOn, acquireFlag);
			used = 's';
		}
		results += (result == 1) ? used : '0';
		if (result != 1) {
			break;
		}
	}
	return results;
}

// Tops the lock-on table up to the most locks a full charge can reach, at the start of the Artemis shot move.
// Count/acquire: LockOnGetTargetCount_sub_1401BA690, LockOnAcquireTarget_sub_1401BB950, LockOnAcquireTargetMulti_sub_1401BBA30
void ArtemisInstantChargeFill(PlayerActorDataDante* actorData) {
	s_artemisFireArmed[reinterpret_cast<uintptr_t>(actorData)] = true;
	using LockOnCountFn = uint32(__fastcall*)(uint8*);

	auto lockOn = reinterpret_cast<uint8*>(actorData) + 0x41C0;
	auto getCount = reinterpret_cast<LockOnCountFn>(appBaseAddr + 0x1BA690);

	// Style multi-lock stacks on a locked target, the normal shot locks one target each. The swap option inverts them.
	bool multiLockAction = (actorData->action == ACTION_DANTE::ARTEMIS_MULTI_LOCK_SHOT) ||
	                       (actorData->action == ACTION_DANTE::ARTEMIS_AIR_MULTI_LOCK_SHOT);
	bool multiLock = multiLockAction != activeCrimsonGameplay.Gameplay.Dante.swapArtemisMultiLockNormalShot;

	// Same "busy" test the shot move uses before its own acquire (pool_10222_PlayerActorPool+0x40).
	uint8 acquireFlag = 1;
	if (auto pool = *reinterpret_cast<uint8**>(appBaseAddr + 0xC90E28)) {
		if (auto state = *reinterpret_cast<uint8**>(pool + 0x40)) {
			auto list = *reinterpret_cast<uint32**>(state + 0x10);
			bool busy = (list && *list) || *reinterpret_cast<uint32*>(state + 0x28) != *reinterpret_cast<uint32*>(state + 0x2C) ||
			            *(state + 0x26) == 1;
			acquireFlag = busy ? 0 : 1;
		}
	}

	// Weapon slots are relocated by the actor system, the game reads them from the new arrays.
	const uint8* weapons = (activeConfig.Actor.enable) ? actorData->newWeapons : actorData->weapons;
	const uint32* weaponLevels = (activeConfig.Actor.enable) ? actorData->newWeaponLevels : actorData->weaponLevels;
	const uint8 weaponSlots = (activeConfig.Actor.enable) ? 10 : 5;

	// Full charge in any style, so the Gunslinger bonus comes from its progress rather than the equipped style.
	uint32 maxLocks = 3;
	const uint32 gunslingerLevel = ArtemisGunslingerLevel(*actorData);
	if (gunslingerLevel == 1) {
		maxLocks = 5;
	} else if (gunslingerLevel >= 2) {
		maxLocks = 8;
	}
	for (uint8 i = 0; i < weaponSlots; i++) {
		if (weapons[i] == WEAPON::ARTEMIS) {
			if (weaponLevels[i] == 1) {
				maxLocks += 1;
			} else if (weaponLevels[i] == 2) {
				maxLocks += 2;
			}
			break;
		}
	}

	const uint32 before = getCount(lockOn);

	// A tap is always a full charge. Restart spam is limited by the shot cancel block and the volley guard instead.
	const float charge = 1.0f;
	const uint32 targetLocks = maxLocks;

	// Other players' lock-on entries carry the ranges seen from player 1, look from this actor instead.
	std::string entries;
	std::string acquireResults;

	// Multiplayer diagnostics: how many entries the actor has registered, how many are in the sorted candidate list
	// and how many of those already carry a lock (the entry lock state is shared between the players).
	auto countList = [](uintptr_t node, uint32& total, uint32& locked) {
		total = 0;
		locked = 0;
		for (uint32 i = 0; i < 512 && node > 0x10000; i++) {
			const uintptr_t entry = *reinterpret_cast<uintptr_t*>(node);
			node = *reinterpret_cast<uintptr_t*>(node + 8);
			if (entry < 0x10000) {
				break;
			}
			total++;
			if (*reinterpret_cast<uint32*>(entry + 0x38) == 1) {
				locked++;
			}
		}
	};
	uint32 rawBefore = 0, rawLockedBefore = 0, sortedBefore = 0, sortedLockedBefore = 0;
	countList(*reinterpret_cast<uintptr_t*>(reinterpret_cast<uint8*>(actorData) + 0x51D0), rawBefore, rawLockedBefore);
	countList(*reinterpret_cast<uintptr_t*>(lockOn + 0x2030), sortedBefore, sortedLockedBefore);

	CrimsonEnemyAITarget::RunInLockOnPerspective(reinterpret_cast<uintptr_t>(actorData), [&]() {
		acquireResults = ArtemisAcquireLocks(lockOn, targetLocks, multiLock, acquireFlag);

		// First few candidate entries after the fill: distance, range flags (+2 required, +4 current), locked, primary, on screen.
		uintptr_t node = *reinterpret_cast<uintptr_t*>(lockOn + 0x2030);
		for (int i = 0; i < 4 && node > 0x10000; i++) {
			const uintptr_t entry = *reinterpret_cast<uintptr_t*>(node);
			node = *reinterpret_cast<uintptr_t*>(node + 8);
			if (entry < 0x10000) {
				break;
			}
			char buf[128];
			snprintf(buf, sizeof(buf), "[d %.0f f2 %02X f4 %02X lk %u pr %u sc %u] ", *reinterpret_cast<float*>(entry + 0x30),
				*reinterpret_cast<uint16*>(entry + 2), *reinterpret_cast<uint16*>(entry + 4), *reinterpret_cast<uint32*>(entry + 0x38),
				*reinterpret_cast<uint32*>(entry + 0x34), *reinterpret_cast<uint8*>(entry + 1));
			entries += buf;
		}
	});

	static uint32 logged = 0;
	s_artemisFillInfo[reinterpret_cast<uintptr_t>(actorData)] = {multiLock, acquireFlag};
	if (logged < 300) {
		logged++;
		Log("ArtemisInstantCharge actor %p player %u style %u action %u multi %u max %u charge %.2f target %u locks %u -> %u candidates %u flag %u %s",
			actorData, actorData->newPlayerIndex, actorData->style, actorData->action, multiLock, maxLocks, charge, targetLocks, before,
			getCount(lockOn), *reinterpret_cast<uint32*>(lockOn + 0x2048), acquireFlag, entries.c_str());
	}

	static uint32 loggedMultiplayer = 0;
	if (activeConfig.Actor.playerCount > 1 && loggedMultiplayer < 300) {
		loggedMultiplayer++;
		uint32 rawAfter = 0, rawLockedAfter = 0, sortedAfter = 0, sortedLockedAfter = 0;
		countList(*reinterpret_cast<uintptr_t*>(reinterpret_cast<uint8*>(actorData) + 0x51D0), rawAfter, rawLockedAfter);
		countList(*reinterpret_cast<uintptr_t*>(lockOn + 0x2030), sortedAfter, sortedLockedAfter);
		uintptr_t poolSlot = 0;
		uint8 poolFlag10 = 0;
		if (auto pool = *reinterpret_cast<uint8**>(appBaseAddr + 0xC90E28)) {
			poolSlot = *reinterpret_cast<uintptr_t*>(pool + 0x18 + 8 * actorData->id);
			poolFlag10 = *(pool + 0x10);
		}
		Log("ArtemisMultiplayer actor %p player %u entity %u id %u poolSlot %p pool10 %u players %u | entries %u/%u locked -> %u/%u | sorted %u/%u locked -> %u/%u | acquire %s",
			actorData, actorData->newPlayerIndex, actorData->newEntityIndex, actorData->id, reinterpret_cast<void*>(poolSlot), poolFlag10,
			activeConfig.Actor.playerCount, rawBefore, rawLockedBefore, rawAfter, rawLockedAfter, sortedBefore, sortedLockedBefore,
			sortedAfter, sortedLockedAfter, acquireResults.c_str());
	}
}

// Trickster's dash/trick (air trick above all) can be followed by an Artemis shot right away, and mashing that pair restarts
// full-charge volleys, which the game never expected. The shot is refused while a Trickster move is the active event;
// the trick itself stays free to use right after a shot.
// CPlTryTriggerMove_sub_1401E6300(actor, record, flag): record+8 is the action the record starts.
static bool s_artemisShotCancelBlockEnabled = false;

bool ShouldBlockArtemisShotCandidate(uintptr_t actorAddr, uintptr_t record) {
	if (!s_artemisShotCancelBlockEnabled || !actorAddr || !record) {
		return false;
	}
	auto& actorData = *reinterpret_cast<PlayerActorData*>(actorAddr);
	const uint8 recordAction = *reinterpret_cast<uint8*>(record + 8);
	const bool artemisShot = recordAction >= ACTION_DANTE::ARTEMIS_NORMAL_SHOT && recordAction <= ACTION_DANTE::ARTEMIS_AIR_MULTI_LOCK_SHOT;
	if (artemisShot && actorData.character == CHARACTER::DANTE) {
		const uint32 event = actorData.eventData[0].event;
		// Sky Star is deliberately not here: a shot right after it is fine.
		const bool inTrickEvent = event == ACTOR_EVENT::TRICKSTER_AIR_TRICK ||
		                          event == ACTOR_EVENT::TRICKSTER_GROUND_TRICK;
		// After shot -> air trick in the air, only one more shot per second (see ArtemisAirLoopGuard).
		const bool airLoopLocked = CrimsonGameplay::IsArtemisAirShotLocked(reinterpret_cast<byte8*>(actorAddr));
		if (inTrickEvent || airLoopLocked) {
			static uint32 logged = 0;
			if (logged < 100) {
				logged++;
				Log("ArtemisShotCancelBlock player %u event %u refused shot %u (air loop lock %u)", actorData.newPlayerIndex, event,
					recordAction, airLoopLocked);
			}
			return true;
		}
	}
	return false;
}

void ObserveArtemisShotCandidateResult(uintptr_t actorAddr, uintptr_t record, char result) {
	if (!s_artemisShotCancelBlockEnabled || result != 1 || !actorAddr || !record) {
		return;
	}

	// Diagnostic for the "enemy glued to the player" report: which move starts, how close the soft target is, what the lock table holds.
	const uint8 recordAction = *reinterpret_cast<uint8*>(record + 8);
	if (recordAction >= ACTION_DANTE::ARTEMIS_NORMAL_SHOT && recordAction <= ACTION_DANTE::ARTEMIS_ACID_RAIN) {
		static uint32 logged = 0;
		if (logged < 200) {
			logged++;
			auto& actorData = *reinterpret_cast<PlayerActorData*>(actorAddr);
			const float* self = reinterpret_cast<const float*>(actorAddr + 0x80);
			const float* soft = reinterpret_cast<const float*>(actorAddr + 0x6300);
			const float dx = soft[0] - self[0], dy = soft[1] - self[1], dz = soft[2] - self[2];
			auto* lockOn = reinterpret_cast<uint8*>(actorAddr) + 0x41C0;
			Log("ArtemisMoveStart player %u record %u action %u event %u soft %u softDist %.0f locks %u candidates %u", actorData.newPlayerIndex,
				recordAction, actorData.action, actorData.eventData[0].event, *reinterpret_cast<uint8*>(actorAddr + 0x6229),
				sqrtf(dx * dx + dy * dy + dz * dz), reinterpret_cast<uint32(__fastcall*)(uint8*)>(appBaseAddr + 0x1BA690)(lockOn),
				*reinterpret_cast<uint32*>(lockOn + 0x2048));
		}
	}
}

// The air shot's fire branch (volley + hover lift) runs again every frame when the game's "already fired" byte keeps getting
// cleared, which spawns volleys continuously and keeps lifting the player. It may only run once per shot start.
// Returns 1 when the branch may run.
uint8 ArtemisAirFireGate(uintptr_t actorAddr) {
	auto& armed = s_artemisFireArmed[actorAddr];
	if (armed) {
		armed = false;
		return 1;
	}

	static uint32 logged = 0;
	if (logged < 100) {
		logged++;
		Log("ArtemisAirFireGate refused repeated fire for actor %p", reinterpret_cast<void*>(actorAddr));
	}
	return 0;
}

// Style Meter repetition limit for the Artemis. Every volley raises a per-player "repetition level" that bleeds off while the
// player isn't shooting; the style gained from a missile hit is scaled down by that level.
struct ArtemisStyleRepetition {
	double level = 0.0;
	std::chrono::steady_clock::time_point lastUpdate{};
};
static std::unordered_map<uintptr_t, ArtemisStyleRepetition> s_artemisStyleRepetition;

constexpr double artemisStyleSecondsPerLevel = 2.5; // Time without shooting that forgives one level.
constexpr double artemisStyleScaleStep = 0.25;      // Style lost per level above the first volley.
constexpr double artemisStyleScaleFloor = 0.15;     // Spamming never drops the gain below this fraction.
constexpr double artemisStyleMaxLevel = 8.0;

static double ArtemisStyleDecayedLevel(ArtemisStyleRepetition& state, std::chrono::steady_clock::time_point now) {
	if (state.lastUpdate.time_since_epoch().count() != 0) {
		const double elapsed = std::chrono::duration<double>(now - state.lastUpdate).count();
		state.level = std::max(0.0, state.level - elapsed / artemisStyleSecondsPerLevel);
	}
	state.lastUpdate = now;
	return state.level;
}

static void ArtemisStyleRegisterVolley(uintptr_t actorAddr) {
	auto& state = s_artemisStyleRepetition[actorAddr];
	ArtemisStyleDecayedLevel(state, std::chrono::steady_clock::now());
	state.level = std::min(state.level + 1.0, artemisStyleMaxLevel);
}

// CPl000Shl06 (Artemis missile) hit callback, vtable slot 0xB8: sub_1401D0930(missile, hitInfo, ...).
// It forwards to the style hit function with the repetition check disabled, so every missile awards full style.
typedef int64_t(__fastcall* ArtemisMissileHitFn)(uintptr_t, uintptr_t, float, float, float, uint8);
static std::unique_ptr<Utility::Detour_t> s_artemisMissileHitHook;
static std::unordered_map<uintptr_t, std::chrono::steady_clock::time_point> s_artemisVolleyTime;

static int64_t __fastcall ArtemisMissileHitStyleHook(uintptr_t missile, uintptr_t hitInfo, float a3, float a4, float a5, uint8 a6) {
	const auto original = s_artemisMissileHitHook->GetTrampoline<ArtemisMissileHitFn>();

	const uintptr_t owner = *reinterpret_cast<uintptr_t*>(missile + 0x4C8);
	if (!owner) {
		return original(missile, hitInfo, a3, a4, a5, a6);
	}

	// Diagnostic for the point-blank report: the missile phase (+9 of the object: 0 waiting, 1 pop-out delay, 2 flight), how long
	// after the volley it hits and how far it is from the shooter.
	{
		static uint32 loggedHits = 0;
		if (loggedHits < 120) {
			loggedHits++;
			const auto since = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - s_artemisVolleyTime[owner]).count();
			const float* missilePos = reinterpret_cast<const float*>(missile + 0x20);
			const float* ownerPos = reinterpret_cast<const float*>(owner + 0x80);
			const float dx = missilePos[0] - ownerPos[0], dy = missilePos[1] - ownerPos[1], dz = missilePos[2] - ownerPos[2];
			Log("ArtemisMissileHit owner %p phase %u msSinceVolley %lld distFromShooter %.0f", reinterpret_cast<void*>(owner),
				*reinterpret_cast<uint8*>(missile - 0x57), static_cast<long long>(since), sqrtf(dx * dx + dy * dy + dz * dz));
		}
	}

	auto& style = *reinterpret_cast<StyleData*>(owner + 0x6510);
	const uint32 rankBefore = style.rank;
	const float meterBefore = style.meter;

	const auto result = original(missile, hitInfo, a3, a4, a5, a6);

	// A rank-up inside this hit is left alone, the meter is no longer comparable.
	if (style.rank != rankBefore || style.meter <= meterBefore) {
		return result;
	}

	auto& state = s_artemisStyleRepetition[owner];
	const double level = ArtemisStyleDecayedLevel(state, std::chrono::steady_clock::now());
	const double scale = std::max(artemisStyleScaleFloor, 1.0 - artemisStyleScaleStep * std::max(0.0, level - 1.0));
	const float gain = style.meter - meterBefore;
	style.meter = meterBefore + gain * static_cast<float>(scale);

	static uint32 logged = 0;
	if (logged < 200) {
		logged++;
		Log("ArtemisStyleHit owner %p rank %u level %.2f scale %.2f gain %.2f -> %.2f meter %.2f", reinterpret_cast<void*>(owner), rankBefore,
			level, scale, gain, gain * scale, style.meter);
	}
	return result;
}

// Last line of defence against the mash barrage: the volley itself can only fire once in a short window per player, whichever
// route re-entered the shot move. Genuine shots are at least ~0.4 s apart.
// ArtemisSpawnShots_sub_1401D04E0(actor, position)
typedef char(__fastcall* ArtemisSpawnShotsFn)(uintptr_t, void*);
static std::unique_ptr<Utility::Detour_t> s_artemisSpawnShotsHook;

// A lock lives in two places: the actor's own table (lockOn+0x205B, 0xFF when free) and the enemy entry it points at (flag at
// entry+0x38, slot index at entry+0x3E+2*slot). Entries are shared between the players, and every player's candidate refresh
// clears them, so by the time the volley spawns the entry side of another player's locks is usually gone while the table
// still counts them. sub_1401BA730 finds no target then and the volley turns into one forward shot.
// How many locks still find a target, the way the volley resolves them.
static uint32 ArtemisCountResolvedLocks(uint8* lockOn) {
	using CountFn = uint32(__fastcall*)(uint8*);
	using ResolveFn = uintptr_t(__fastcall*)(uint8*, uint32, void*);
	const uint32 count = reinterpret_cast<CountFn>(appBaseAddr + 0x1BA690)(lockOn);
	uint32 resolved = 0;
	for (uint32 i = 0; i < count; i++) {
		if (reinterpret_cast<ResolveFn>(appBaseAddr + 0x1BA730)(lockOn, i, nullptr)) {
			resolved++;
		}
	}
	return resolved;
}

// Rebuilds the actor's locks from scratch, right before the volley reads them. LockOnClearTargets_sub_1401BA5E0.
static std::string ArtemisRebuildLocks(uintptr_t actorAddr, uint32 locks) {
	const auto info = s_artemisFillInfo.find(actorAddr);
	if (info == s_artemisFillInfo.end()) {
		return "";
	}
	auto* lockOn = reinterpret_cast<uint8*>(actorAddr) + 0x41C0;
	std::string results;
	CrimsonEnemyAITarget::RunInLockOnPerspective(actorAddr, [&]() {
		reinterpret_cast<void(__fastcall*)(uint8*)>(appBaseAddr + 0x1BA5E0)(lockOn);
		results = ArtemisAcquireLocks(lockOn, locks, info->second.multiLock, info->second.acquireFlag);
	});
	return results;
}

static char __fastcall ArtemisSpawnShotsGuardHook(uintptr_t actorAddr, void* position) {
	const auto original = s_artemisSpawnShotsHook->GetTrampoline<ArtemisSpawnShotsFn>();

	constexpr auto minVolleyGap = std::chrono::milliseconds(250);
	static std::unordered_map<uintptr_t, std::chrono::steady_clock::time_point> lastVolley;
	const auto now = std::chrono::steady_clock::now();
	auto& last = lastVolley[actorAddr];
	const auto gap = std::chrono::duration_cast<std::chrono::milliseconds>(now - last).count();
	const bool refused = (now - last) < minVolleyGap;

	auto* lockOn = reinterpret_cast<uint8*>(actorAddr) + 0x41C0;
	const uint32 locks = reinterpret_cast<uint32(__fastcall*)(uint8*)>(appBaseAddr + 0x1BA690)(lockOn);
	const uint32 resolvedBefore = ArtemisCountResolvedLocks(lockOn);
	std::string rebuilt;
	if (!refused && locks > 0 && resolvedBefore < locks) {
		rebuilt = ArtemisRebuildLocks(actorAddr, locks);
	}
	const uint32 resolvedAfter = ArtemisCountResolvedLocks(lockOn);

	static uint32 logged = 0;
	if (logged < 300) {
		logged++;
		auto& actorData = *reinterpret_cast<PlayerActorData*>(actorAddr);
		Log("ArtemisVolley player %u action %u event %u state %u counter %u locks %u resolved %u -> %u rebuild '%s' gap %lld ms %s", actorData.newPlayerIndex,
			actorData.action, actorData.eventData[0].event, *reinterpret_cast<uint8*>(actorAddr + 0x3E14),
			*reinterpret_cast<uint16*>(actorAddr + 0x3E1A), locks, resolvedBefore, resolvedAfter, rebuilt.c_str(), gap,
			refused ? "REFUSED" : "fired");
	}

	if (refused) {
		return 1;
	}
	last = now;
	s_artemisVolleyTime[actorAddr] = now;
	ArtemisStyleRegisterVolley(actorAddr);
	return original(actorAddr, position);
}

// Point-blank shots (enemy overlapping the muzzle) used to blow up the whole volley on the first frame: the missiles' attack
// collisions are live from the spawn, so every missile still waiting for its turn (phase 0) or popping out (phase 1) hits the
// enemy right away and is destroyed (CPl000Shl06Update_sub_1401CFEA0). While the missile is in those phases its collision slot
// table (collision data +0x88, 16 pointers) is emptied for the duration of the update: SpawnCollision_sub_14005C320 then has
// nothing to register and the destroy-on-hit check has nothing to read. The table is put back right after.
typedef char(__fastcall* ArtemisMissileUpdateFn)(uintptr_t);
static std::unique_ptr<Utility::Detour_t> s_artemisMissileUpdateHook;

static char __fastcall ArtemisMissileUpdateHook(uintptr_t missile) {
	const auto original = s_artemisMissileUpdateHook->GetTrampoline<ArtemisMissileUpdateFn>();
	if (*reinterpret_cast<uint8*>(missile + 9) >= 2) {
		return original(missile);
	}

	auto* slots = reinterpret_cast<uint64*>(missile + 0x1E0 + 0x88);
	uint64 saved[16];
	memcpy(saved, slots, sizeof(saved));
	memset(slots, 0, sizeof(saved));
	const char result = original(missile);
	for (int i = 0; i < 16; i++) {
		if (slots[i] == 0) {
			slots[i] = saved[i];
		}
	}
	return result;
}

void ToggleArtemisFixCloseRange(bool enable) {
	using namespace Utility;
	if (!s_artemisMissileUpdateHook) {
		s_artemisMissileUpdateHook = std::make_unique<Detour_t>(
			(uintptr_t)appBaseAddr + 0x1CFEA0, &ArtemisMissileUpdateHook, 0, "CPl000Shl06Update_sub_1401CFEA0");
	}
	s_artemisMissileUpdateHook->Toggle(enable);
}

void ToggleArtemisInstantFullCharge(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	g_ArtemisInstantCharge_FillCall = &ArtemisInstantChargeFill;

	if (!s_artemisSpawnShotsHook) {
		s_artemisSpawnShotsHook = std::make_unique<Detour_t>(
			(uintptr_t)appBaseAddr + 0x1D04E0, &ArtemisSpawnShotsGuardHook, 0, "ArtemisSpawnShots_sub_1401D04E0");
	}
	s_artemisSpawnShotsHook->Toggle(enable);

	if (!s_artemisMissileHitHook) {
		s_artemisMissileHitHook = std::make_unique<Detour_t>(
			(uintptr_t)appBaseAddr + 0x1D0930, &ArtemisMissileHitStyleHook, 0, "ArtemisMissileHitStyle_sub_1401D0930");
	}
	s_artemisMissileHitHook->Toggle(enable);

	s_artemisShotCancelBlockEnabled = enable;

	// CPlArtemisShotGround_sub_1402068D0, after the move's own single lock acquire
	// dmc3.exe+206AA8 - 48 8D 8B C0410000 - lea rcx,[rbx+000041C0]
	static std::unique_ptr<Utility::Detour_t> ArtemisShotStartGroundHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x206AA8, &ArtemisShotStartGroundDetour, 7);
	g_ArtemisShotStartGround_ReturnAddr = ArtemisShotStartGroundHook->GetReturnAddress();
	ArtemisShotStartGroundHook->Toggle(enable);

	// CPlArtemisShotAir_sub_140206C30, same spot
	// dmc3.exe+206DF1 - 48 8D 8B C0410000 - lea rcx,[rbx+000041C0]
	static std::unique_ptr<Utility::Detour_t> ArtemisShotStartAirHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x206DF1, &ArtemisShotStartAirDetour, 7);
	g_ArtemisShotStartAir_ReturnAddr = ArtemisShotStartAirHook->GetReturnAddress();
	ArtemisShotStartAirHook->Toggle(enable);

	// CPlArtemisShotAir_sub_140206C30, fire branch gate
	// dmc3.exe+206CA4 - 80 BB 2A3E0000 00 - cmp byte ptr [rbx+00003E2A],00
	// dmc3.exe+206CAB - 0F85 65020000     - jne dmc3.exe+206F16
	g_ArtemisAirFireGate_Call = &ArtemisAirFireGate;
	g_ArtemisAirFireGate_SkipAddr = (uintptr_t)appBaseAddr + 0x206F16;
	static std::unique_ptr<Utility::Detour_t> ArtemisAirFireGateHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x206CA4, &ArtemisAirFireGateDetour, 13);
	g_ArtemisAirFireGate_ReturnAddr = ArtemisAirFireGateHook->GetReturnAddress();
	ArtemisAirFireGateHook->Toggle(enable);

	run = enable;
}

void ToggleGuardGravityAlteration(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// GuardGravity
	static std::unique_ptr<Utility::Detour_t> guardGravityHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EE121, &GuardGravityDetour, 7);
	g_GuardGravity_ReturnAddr = guardGravityHook->GetReturnAddress();
	guardGravityHook->Toggle(enable);

	run = enable;
}

void ToggleDisableDriveHold(bool enable) {
	using namespace Utility;
	static bool run = false;

	if (run == enable) {
		return;
	}

	// DisableDriveHold
	static std::unique_ptr<Utility::Detour_t> DisableDriveHoldHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EB6F2, &DisableDriveHoldDetour, 5);
	g_DisableDriveHold_ReturnAddr = DisableDriveHoldHook->GetReturnAddress();
	DisableDriveHoldHook->Toggle(enable);

	run = enable;
}

void ToggleHideStyleRankHUD(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}
	// HideStyleRankHUD
	//dmc3.exe + 2BB194 - 0F 85 18 02 00 00 - jne dmc3.exe + 2BB3B2
	// goes to dmc3.exe+2BB195 - E9 18 02 00 00 - jmp dmc3.exe+2BB3B2
	static std::unique_ptr<Utility::Detour_t> HideStyleRankHUDHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2BB194, &HideStyleRankHUDDetour, 6);
	g_HideStyleRankHUD_JumpAddr = (uintptr_t)appBaseAddr + 0x2BB3B2;
	HideStyleRankHUDHook->Toggle(enable);
	run = enable;
}

void ToggleDTInfusedRoyalguardDetours(bool enable) {
	using namespace Utility;
	static bool run = false;

	if (run == enable) {
		return;
	}

	// DisableStaggerRoyalguard
	static std::unique_ptr<Utility::Detour_t> DisableStaggerRoyalguardHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EC464, &DisableStaggerRoyalguardDetour, 9);
	g_DisableStagger_ReturnAddr = DisableStaggerRoyalguardHook->GetReturnAddress();
	g_DisableStagger_ConditionalAddr = (uintptr_t)appBaseAddr + 0x1EC58B;
	DisableStaggerRoyalguardHook->Toggle(false);
	//dmc3.exe + 1EC464 - E9 22010000 - jmp dmc3.exe + 1EC58B
	//dmc3.exe + 1EC467 - 0F8E 1E010000 - jng dmc3.exe + 1EC58B - original code
	g_DisableStaggerCheckCall = &DisableStaggerCheck;

	// GuardBreakToNormalBlock
	// dmc3.exe+1EC45A - 89 83 08 63 00 00 - mov [rbx+00006308],eax { Determine stagger dmg (on eax) to royal block }
	static std::unique_ptr<Utility::Detour_t> GuardBreakToNormalBlockHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EC45A, &GuardBreakToNormalBlockDetour, 6);
	g_GuardBreakToNormalBlock_ReturnAddr = GuardBreakToNormalBlockHook->GetReturnAddress();
	GuardBreakToNormalBlockHook->Toggle(enable);

	// Toggle Take Damage
	static std::unique_ptr<Utility::Detour_t> takeDamageHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x8851C, &ToggleTakeDamageDetour, 5);
	g_ToggleTakeDamage_ReturnAddr = takeDamageHook->GetReturnAddress();
	takeDamageHook->Toggle(enable);
	g_ToggleTakeDamageCheckCall = &TakeDamageCheck;

	run = enable;
}

//void ToggleShootRemapDown(bool enable) {
//	using namespace Utility;
//	static bool run = false;
//
//	if (run == enable) {
//		return;
//	}
//
//	// ---------- INJECTING HERE ----------
//	//dmc3.exe + 1E6A62: 0F B7 44 45 0A - movzx eax, word ptr[rbp + rax * 2 + 0A]
//	// ---------- DONE INJECTING  ----------
//	//dmc3.exe + 1E6A67 : 66 85 83 E4 74 00 00 - test[rbx + 000074E4], ax
//	//dmc3.exe + 1E6A6E : 75 0A - jne dmc3.exe + 1E6A7A
//	static std::unique_ptr<Utility::Detour_t> ShootRemapDownHook =
//		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E6A62, &ShootRemapDownDetour, 5);
//	g_ShootRemapDown_ReturnAddr = ShootRemapDownHook->GetReturnAddress();
//	ShootRemapDownHook->Toggle(enable);
//
//	run = enable;
//}

void ToggleTurnRateFix(bool enable) {
	// Here we make Turn Rates behave consistently across all FramesPerSecond targets.
	// This also controls the Faster Turn Rate setting. - Berthrage
	using namespace Utility;
	static bool run = false;
	CrimsonPatches::KillTurnRateTruncation(enable);
	if (run == enable) {
		return;
	}

	// Alter Turn Rate, from ControlMovementRotation_sub_1401FC5B0:
	// dmc3.exe+1FC5C7 - 41 0F BF D9 - movsx ebx,r9w { Turn Rate }
	// dmc3.exe+1FC5CB - 41 0F BF 08  - movsx ecx,word ptr [r8]

	static std::unique_ptr<Utility::Detour_t> TurnRateFixHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1FC5C7, &TurnRateFixDetour, 8);
	g_TurnRateFix_ReturnAddr = TurnRateFixHook->GetReturnAddress();
	g_FasterTurnRateSettingAddr = &activeCrimsonGameplay.Gameplay.General.fasterTurnRate;
	TurnRateFixHook->Toggle(enable);

	run = enable;
}

void ToggleFreeformSoftLockHelper(bool enable) {
	using namespace Utility;
	static bool run = false;

	if (run == enable) {
		return;
	}

	// FreeformSoftLockHelper
	// dmc3.exe + 1FA509 - 66 41 03 CB - add cx,r11w { Final step to Set Rotation Towards Enemy }
	// dmc3.exe + 1FA50D - 66 41 89 88 C0 00 00 00 - mov[r8 + 000000C0], cx{ Set Character Rotation when doing directional move }
	static std::unique_ptr<Utility::Detour_t> FreeformSoftLockHelperHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1FA50D, &FreeformSoftLockHelperDetour, 8);
	g_FreeformSoftLockHelper_ReturnAddr = FreeformSoftLockHelperHook->GetReturnAddress();
	FreeformSoftLockHelperHook->Toggle(enable);

	run = enable;
}

void ToggleDMC4LockOnDirection(bool enable) {
	using namespace Utility;
	static bool run = false;

	if (run == enable) {
		return;
	}

	// DMC4/5LockOnDirection
	// relativeTilt = actorCameraDirection - leftStickPosition
	// actorCameraDirection = currentRotation - cameraDirection
	// dmc3.exe + 1EBF42 - 66 89 83 0C 75 00 00 - mov[rbx + 0000750C], ax{ Set actorCameraDirection }
	static std::unique_ptr<Utility::Detour_t> DMC4LockOnDirectionHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EBF42, &DMC4LockOnDirectionDetour, 7);
	g_DMC4LockOnDirection_ReturnAddr = DMC4LockOnDirectionHook->GetReturnAddress();
	DMC4LockOnDirectionHook->Toggle(enable);
	g_DMC4LockOnDirectionCall = &ActorCameraDirectionToEnemyCameraDirection;

	run = enable;
}

void ToggleCustomCameraPositioning(bool enable) {
	using namespace Utility;
	static bool run = false;

	if (run == enable) {
		return;
	}

	// CustomCameraPositioning
	// dmc3.exe+571BC - 0F 28 82 80 00 00 00 - movaps xmm0,[rdx+00000080] { Determine camera's pos by player pos, player in rdx }
	static std::unique_ptr<Utility::Detour_t> CustomCameraPositioningHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x571BC, &CustomCameraPositioningDetour, 7);
	g_CustomCameraPos_ReturnAddr = CustomCameraPositioningHook->GetReturnAddress();
	g_CustomCameraPos_NewPosAddr = g_customCameraPos;
	CustomCameraPositioningHook->Toggle(enable);

    run = enable;
}

void ToggleCustomCameraSensitivity(bool enable) {
	using namespace Utility;
	static bool run = false;
	// This detour isn't used anymore due to causing issues with Low/Default FollowUpSpeed

	if (run == enable) {
		return;
	}

	// CameraSensitivity
	// dmc3.exe + 5772F - C7 87 D4 01 00 00 56 77 56 3D - mov[rdi + 000001D4], 3D567756{ (0) } // not default values, they are 'High' values
	// dmc3.exe + 5775B - C7 87 D4 01 00 00 56 77 56 3D - mov[rdi + 000001D4], 3D567756{ (0) }
	static std::unique_ptr<Utility::Detour_t> CameraSensitivityHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5772F, &CameraSensitivityDetour1, 10);
	static std::unique_ptr<Utility::Detour_t> CameraSensitivityHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5775B, &CameraSensitivityDetour2, 10);
	g_CameraSensitivity_ReturnAddr1 = CameraSensitivityHook1->GetReturnAddress();
	g_CameraSensitivity_ReturnAddr2 = CameraSensitivityHook2->GetReturnAddress();
	g_CameraSensitivity_NewSensAddr = &g_customCameraSensitivity;
	CameraSensitivityHook1->Toggle(enable);
	CameraSensitivityHook2->Toggle(enable);

	run = enable;
}


void ToggleHoldToCrazyCombo(bool enable) {
    using namespace Utility;
    static bool run = false;
	static uint8 previousCComboMashRequirement = defaultCrimsonGameplay.Gameplay.General.crazyComboMashRequirement;

	if (run == enable) {
		return;
	}

	// HoldToCrazyCombo
	static std::unique_ptr<Utility::Detour_t> HoldToCrazyComboHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EB7C5, &HoldToCrazyComboDetour, 12);
	g_HoldToCrazyCombo_ReturnAddr = HoldToCrazyComboHook->GetReturnAddress();
	g_holdToCrazyComboConditionalAddr = (uintptr_t)appBaseAddr + 0x1EB7FE;
	HoldToCrazyComboHook->Toggle(enable);
	holdToCrazyComboCall = &g_HoldToCrazyComboFuncA;

	if (enable) {
		if (activeCrimsonGameplay.Gameplay.General.crazyComboMashRequirement != 3) previousCComboMashRequirement = activeCrimsonGameplay.Gameplay.General.crazyComboMashRequirement;
		activeCrimsonGameplay.Gameplay.General.crazyComboMashRequirement = 3;
		queuedCrimsonGameplay.Gameplay.General.crazyComboMashRequirement = 3;
		UpdateCrazyComboLevelMultiplier();
	} else if (activeCrimsonGameplay.Gameplay.General.crazyComboMashRequirement == 3) {
		// Only restore if it's still our forced 3, a preset may have already set it
		activeCrimsonGameplay.Gameplay.General.crazyComboMashRequirement = previousCComboMashRequirement;
		queuedCrimsonGameplay.Gameplay.General.crazyComboMashRequirement = previousCComboMashRequirement;
		UpdateCrazyComboLevelMultiplier();
	}

    run = enable;
}

// Deprecated since 0.6: Sky Launch was replaced by Ecstasy.
void SkyLaunchDetours(bool enable) {
	using namespace Utility;
	static bool run = false;

	if (run == enable) {
		return;
	}

	// SkyLaunchForceRelease
	// dmc3.exe + 20BCF8 - C6 83 10 3E 00 00 01 - mov byte ptr[rbx + 00003E10], 01 - original code
	static std::unique_ptr<Utility::Detour_t> SkyLaunchForceReleaseHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x20BCF8, &SkyLaunchForceReleaseDetour, 7);
	g_SkyLaunchForceRelease_ReturnAddr = SkyLaunchForceReleaseHook->GetReturnAddress();
	SkyLaunchForceReleaseHook->Toggle(enable);
	g_skyLaunchForceReleaseCheckCall = &CheckForceRoyalReleaseForSkyLaunch;

	// SkyLaunchKillRGConsumption
	// dmc3.exe + 20BD57 - C7 83 84 63 00 00 00 00 00 00 - mov[rbx + 00006384], 00000000
	static std::unique_ptr<Utility::Detour_t> SkyLaunchKillRGConsumptionHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x20BD57, &SkyLaunchKillRGConsumptionDetour, 10);
	g_SkyLaunchKillRGConsumption_ReturnAddr = SkyLaunchKillRGConsumptionHook->GetReturnAddress();
	SkyLaunchKillRGConsumptionHook->Toggle(enable);
	g_skyLaunchCheckCall = &DetectIfInSkyLaunch;

	// SkyLaunchKillReleaseLevel1
	// dmc3.exe+1EEDF7 - 66 C7 81 80 63 00 00 01 01 - mov word ptr [rcx+00006380], 257
	static std::unique_ptr<Utility::Detour_t> SkyLaunchKillReleaseLevel1Hook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EEDF7, &SkyLaunchKillReleaseLevel1Detour, 9);
	g_SkyLaunchKillReleaseLevel1_ReturnAddr = SkyLaunchKillReleaseLevel1Hook->GetReturnAddress();
	SkyLaunchKillReleaseLevel1Hook->Toggle(enable);

	// SkyLaunchKillReleaseLevel2
	// dmc3.exe+1EEE27 - 66 C7 81 80 63 00 00 02 03 - mov word ptr [rcx+00006380], 770
	static std::unique_ptr<Utility::Detour_t> SkyLaunchKillReleaseLevel2Hook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EEE27, &SkyLaunchKillReleaseLevel2Detour, 9);
	g_SkyLaunchKillReleaseLevel2_ReturnAddr = SkyLaunchKillReleaseLevel2Hook->GetReturnAddress();
	SkyLaunchKillReleaseLevel2Hook->Toggle(enable);

	// SkyLaunchKillReleaseLevel3
	// dmc3.exe+1EEE4A - 66 C7 81 80 63 00 00 03 05 - mov word ptr [rcx+00006380], 1283
	static std::unique_ptr<Utility::Detour_t> SkyLaunchKillReleaseLevel3Hook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EEE4A, &SkyLaunchKillReleaseLevel3Detour, 9);
	g_SkyLaunchKillReleaseLevel3_ReturnAddr = SkyLaunchKillReleaseLevel3Hook->GetReturnAddress();
	SkyLaunchKillReleaseLevel3Hook->Toggle(enable);

	// SkyLaunchKillDamage
	// dmc3.exe + 881F1 - F3 44 0F 10 4A 0C - movss xmm9, [rdx + 0C]
	static std::unique_ptr<Utility::Detour_t> SkyLaunchKillDamageHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x881F1, &SkyLaunchKillDamageDetour, 6);
	g_SkyLaunchKillDamage_ReturnAddr = SkyLaunchKillDamageHook->GetReturnAddress();
	SkyLaunchKillDamageHook->Toggle(enable);

	// SkyLaunchKillDamageToCerberus
	// dmc3.exe + 10B7B6 - F3 0F 10 7A 0C - movss xmm7, [rdx + 0C]
	static std::unique_ptr<Utility::Detour_t> SkyLaunchKillDamageCerberusHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x10B7B6, &SkyLaunchKillDamageCerberusDetour, 5);
	g_SkyLaunchKillDamageCerberus_ReturnAddr = SkyLaunchKillDamageCerberusHook->GetReturnAddress();
	SkyLaunchKillDamageCerberusHook->Toggle(enable);

	// SkyLaunchKillDamageToShieldNevan
	// dmc3.exe+133D85 - F3 0F 11 83 24 02 00 00 - movss [rbx+00000224],xmm0
	// dmc3.exe+135097 - F3 0F11 8B 24020000   - movss [rbx+00000224],xmm1 -- also exists for damaging Shieded Nevan, but we won't use it here
	static std::unique_ptr<Utility::Detour_t> SkyLaunchKillDamageShieldNevanHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x133D85, &SkyLaunchKillDamageShieldNevanDetour, 8);
	g_SkyLaunchKillDamageShieldNevan_ReturnAddr = SkyLaunchKillDamageShieldNevanHook->GetReturnAddress();
	SkyLaunchKillDamageShieldNevanHook->Toggle(enable);

    run = enable;

}

void AirTauntDetours(bool enable) {
	using namespace Utility;
	static bool run = false;

	if (run == enable) {
		return;
	}

	// EnableAirTaunt
	static std::unique_ptr<Detour_t> enableAirTauntHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E99EB, &EnableAirTauntDetour, 9);
	g_EnableAirTaunt_ReturnAddr = enableAirTauntHook->GetReturnAddress();
	enableAirTauntHook->Toggle(enable);
	g_EnableAirTaunt_ConditionalAddr = (uintptr_t)appBaseAddr + 0x1E9A53;
	g_EnableAirTaunt_ConditionalAddr2 = (uintptr_t)appBaseAddr + 0x1E9A0F;
	// dmc3.exe+1E9A3E - BA 12000000 - mov edx,12h, skips the taunt press check (rbx = player)
	g_EnableAirTaunt_ForceAddr = (uintptr_t)appBaseAddr + 0x1E9A3E;

	// SetAirTaunt
	static std::unique_ptr<Detour_t> setAirTauntHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E9A46, &SetAirTauntDetour, 5);
	g_SetAirTaunt_ReturnAddr = setAirTauntHook->GetReturnAddress();
	g_SetAirTaunt_Call = (uintptr_t)appBaseAddr + 0x1E09D0;
	setAirTauntHook->Toggle(enable);
	g_SetAirTauntEcstasyCheckCall = &CheckEcstasyAirTauntEnabled;
	g_SetAirTauntShootingStarCheckCall = &CrimsonShootingStar::CheckEnabled;
	g_EnableAirTauntShootingStarCheckCall = &CrimsonShootingStar::AirTauntGate;

	SkyLaunchDetours(enable);

    run = enable;
}

void ToggleEnsureAirRisingDragonLaunch(bool enable) {
	using namespace Utility;
	static bool run = false;

	if (run == enable) {
		return;
	}

	// From ExecuteRisingDragonMove_sub_140202490:
	// dmc3.exe+202588 - 80 BB A7 3F 00 00 00     - cmp byte ptr [rbx+00003FA7],00 { Checking TransitionMove? }
	// dmc3.exe + 20258F - 75 16 - jne dmc3.exe + 2025A7 { Transition from Rising Dragon Launch to Whirlwind }
	// PlayerPtr in RBX
	static std::unique_ptr<Detour_t> EnsureAirRisingDragonLaunchHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x202588, &EnsureAirRisingDragonLaunchDetour, 7);
	g_EnsureAirRisingDragonLaunch_ReturnAddr = EnsureAirRisingDragonLaunchHook->GetReturnAddress();
	g_EnsureAirRisingDragonLaunch_JmpAddr = (uintptr_t)appBaseAddr + 0x202591;
	EnsureAirRisingDragonLaunchHook->Toggle(enable);

	run = enable;
}

void ToggleAdjustAirRisingDragonLaunchHeight(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}
	// From ExecuteRisingDragonMove_sub_140202490:
	// dmc3.exe + 202648 - F3 0F 10 90 7C 02 00 00 - movss xmm2, [rax + 0000027C] { y inertia to be applied }

	static std::unique_ptr<Detour_t> AdjustAirRisingDragonLaunchHeightHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x202648, &AdjustAirRisingDragonLaunchHeightDetour, 8);
	g_AdjustAirRisingDragonLaunchHeight_ReturnAddr = AdjustAirRisingDragonLaunchHeightHook->GetReturnAddress();
	g_AdjustAirRisingDragonLaunchHeight_FuncCall = &AirDragonGravityCalc;

	AdjustAirRisingDragonLaunchHeightHook->Toggle(enable);

	run = enable;
}

void AdjustAirWhirlwindLaunchHeight(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From ExecuteWhirlwindLaunchMove_sub_1401FFFF0:
	// dmc3.exe+2000E5 - F3 0F 10 90 50 03 00 00 - movss xmm2,[rax+00000350] { new y inertia to be applied }
	static std::unique_ptr<Utility::Detour_t> adjustAirWhirlwindLaunchHeightHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2000E5, &AdjustAirWhirlwindLaunchHeightDetour, 8);
	g_AdjustAirWhirlwindLaunchHeight_ReturnAddr = adjustAirWhirlwindLaunchHeightHook->GetReturnAddress();
	g_AdjustAirWhirlwindLaunchHeightCheckCall = &AirWhirlwindGravityCalc;  
	adjustAirWhirlwindLaunchHeightHook->Toggle(enable);

	run = enable;
}

void ToggleConfirmSetAction(bool enable) {
	using namespace Utility;
	static bool run = false;

	if (run == enable) {
		return;
	}

	// dmc3.exe+1E6DAF - E8 4C9AFFFF           - call dmc3.exe+1E0800 -- TriggerEvent call
	// RCX is playerPtr, RDX is event ID (0x11)

	g_ConfirmSetAction_FuncCall = (uintptr_t)appBaseAddr + 0x1E0800;

	static std::unique_ptr<Utility::Detour_t> ConfirmSetActionHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E6DAF, &ConfirmSetActionDetour, 5);
	g_ConfirmSetAction_ReturnAddr = ConfirmSetActionHook->GetReturnAddress();
	ConfirmSetActionHook->Toggle(enable);
	g_ConfirmSetActionCheckCall = &CheckIfCanExecuteAction;
	
	run = enable;

}

void ToggleGreenOrbsMPRegen(bool enable) {
	using namespace Utility;
	static bool run = false;

	if (run == enable) {
		return;
	}

	// GreenOrbsMPRegen
	// Player ptr in RDX
	// dmc3.exe + 1B6E29 - F3 0F 58 82 1C 41 00 00   - addss xmm0,[rdx+0000411C] { Adding to player's hp value (green orb regen)
	// dmc3.exe + 1B6E34 - F3 0F 11 82 1C 41 00 00 - movss[rdx + 0000411C], xmm0{ Regenerated using green orbs }
	static std::unique_ptr<Utility::Detour_t> GreenOrbsMPRegenHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1B6E29, &GreenOrbsMPRegenDetour, 8);
	g_GreenOrbsMPRegen_ReturnAddr = GreenOrbsMPRegenHook->GetReturnAddress();
	g_GreenOrbsMPRegen_Call = &RegenerateMultiplayerPlayersHP;
	GreenOrbsMPRegenHook->Toggle(enable);

	run = enable;
}

void RerouteRedOrbsCounterAlpha(bool enable, volatile uint16_t& alphaVar) {
    using namespace Utility;
    static bool run = false;
    
	if (run == enable) {
		return;
	}
	
    // dmc3.exe + 27E850 - 66 89 86 3C 69 00 00 - mov [rsi + 0000693C], ax { Red Orb Count Alpha Iterating on loop for fade out }
	// dmc3.exe + 27E85C - 66 89 9E 3C 69 00 00 - mov [rsi + 0000693C], bx { Red Orb Count Alpha Setting it to 0 }
	// dmc3.exe + 27E874 - 66 89 86 3C 69 00 00 - mov [rsi + 0000693C], ax { Red Orb Count Alpha Setting max alpha value (127) }
    // dmc3.exe + 27E830 - 0F B7 86 3C 69 00 00 - movzx eax, word ptr[rsi + 0000693C] { Red Orb Alpha Check if Fade Out is needed}

	static std::unique_ptr<Utility::Detour_t> RerouteRedOrbsCounterAlphaHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x27E850, &RerouteRedOrbsCounterAlphaDetour1, 7);
	g_RerouteRedOrbsCounterAlpha_ReturnAddr1 = RerouteRedOrbsCounterAlphaHook1->GetReturnAddress();
    RerouteRedOrbsCounterAlphaHook1->Toggle(enable);

	static std::unique_ptr<Utility::Detour_t> RerouteRedOrbsCounterAlphaHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x27E85C, &RerouteRedOrbsCounterAlphaDetour2, 7);
    g_RerouteRedOrbsCounterAlpha_ReturnAddr2 = RerouteRedOrbsCounterAlphaHook2->GetReturnAddress();
    RerouteRedOrbsCounterAlphaHook2->Toggle(enable);

	static std::unique_ptr<Utility::Detour_t> RerouteRedOrbsCounterAlphaHook3 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x27E874, &RerouteRedOrbsCounterAlphaDetour3, 7);
    g_RerouteRedOrbsCounterAlpha_ReturnAddr3 = RerouteRedOrbsCounterAlphaHook3->GetReturnAddress();
    RerouteRedOrbsCounterAlphaHook3->Toggle(enable);

	static std::unique_ptr<Utility::Detour_t> RerouteRedOrbsCounterAlphaHook4 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x27E830, &RerouteRedOrbsCounterAlphaDetour4, 7);
	g_RerouteRedOrbsCounterAlpha_ReturnAddr4 = RerouteRedOrbsCounterAlphaHook4->GetReturnAddress();
	RerouteRedOrbsCounterAlphaHook4->Toggle(enable);

    g_RerouteRedOrbsCounterAlpha_VariableAddr = (uintptr_t)&alphaVar;

    run = enable;
}


void ToggleClassicHUDPositionings(bool enable) {
	using namespace Utility;

	// HUD 2.0 lays out its own elements.
	if (CrimsonFiles::IsCrimsonHUD2(activeCrimsonConfig.HudOptions.selectedHUD)) {
		enable = true;
	}

	// HudHPSeparation
	static std::unique_ptr<Utility::Detour_t> HudHPSeparationHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x27DD64, &HudHPSeparationDetour, 8);
	g_HudHPSeparation_ReturnAddr = HudHPSeparationHook->GetReturnAddress();
    if (enable) {
        HudHPSeparationHook->Toggle(false);
    }
    else {
        HudHPSeparationHook->Toggle(true);
    }
	

	// HudStyleBarPos
	static std::unique_ptr<Utility::Detour_t> HudStyleBarPosHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2BB357, &HudStyleBarPosDetour, 16);
	g_HudStyleBarPos_ReturnAddr = HudStyleBarPosHook->GetReturnAddress();
	g_HudStyleBarPosX = 575.0f;
	g_HudStyleBarPosY = 115.0f;

	// The style meter keeps the position the game draws it at, the old offset fought the HUD scaling.
	HudStyleBarPosHook->Toggle(false);
}

void ToggleStyleRankHudNoFadeout(bool enable) {
    using namespace Utility;

	// StyleRankHudNoFadeout 
	static std::unique_ptr<Utility::Detour_t> StyleRankHudNoFadeoutHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2BAE5D, &StyleRankHudNoFadeoutDetour, 10);
	g_StyleRankHudNoFadeout_ReturnAddr = StyleRankHudNoFadeoutHook->GetReturnAddress();

    if (enable) {
        StyleRankHudNoFadeoutHook->Toggle(true);
    }
    else {
        StyleRankHudNoFadeoutHook->Toggle(false);
    }
}

void ToggleHideAndMutePortals(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// HidePortals
	// dmc3.exe + 270B85 - 66 89 44 24 28        - mov [rsp+28],ax
	static std::unique_ptr<Utility::Detour_t> HidePortalsHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x270B85, &PortalsHideDetour, 5);
	g_PortalsHide_ReturnAddr = HidePortalsHook->GetReturnAddress();
	HidePortalsHook->Toggle(enable);

	// MutePortals
	// dmc3.exe + 26D07E - 89 03                 - mov [rbx],eax
	// dmc3.exe + 26D080 - 48 8D 5B 04           - lea rbx,[rbx+04]
	static std::unique_ptr<Utility::Detour_t> MutePortalsHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x26D07E, &PortalsMuteDetour, 6);
	g_PortalsMute_ReturnAddr = MutePortalsHook->GetReturnAddress();
	MutePortalsHook->Toggle(enable);

	run = enable;
}

void ToggleFPSSpeedIssues(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// FixFPSIssues
	// dmc3.exe+3261C3 - E8 98 07 00 00           - call dmc3.exe+326960
	// dmc3.exe+3261C8 - F3 0F 59 43 18         - mulss xmm0,[rbx+18] <-- Our detour here
	// dmc3.exe+3261CD - F3 0F 11 43 14         - movss [rbx+14],xmm0 <-- UpdateActorSpeed detours here (Actor.cpp)
// 	static std::unique_ptr<Utility::Detour_t> FixFPSSpeedIssuesHook =
// 		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x3261C8, &FixFPSSpeedIssuesDetour, 5);
// 	g_FixFPSSpeedIssues_ReturnAddr = FixFPSSpeedIssuesHook->GetReturnAddress();
// 	FixFPSSpeedIssuesHook->Toggle(enable);
// 	run = enable;
}

void ToggleDanteTrickAlterations(bool enable) {
	// Used for Dante's Ground Trick (event 48)
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// DanteTrickAlterationsDetour1
	// AirTrickYInertia
	// dmc3.exe+1F218B - F3 0F 5E B7 34 3E 00 00   - divss xmm6,[rdi+00003E34]
	static std::unique_ptr<Utility::Detour_t> DanteTrickAlterationsHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1F218B, &DanteTrickAlterationsDetour1, 8);
	g_DanteTrickAlter_ReturnAddr1 = DanteTrickAlterationsHook->GetReturnAddress();
	DanteTrickAlterationsHook->Toggle(enable);

	// DanteTrickAlterationsDetour2
	// End of Air Trick Y inertia
	// dmc3.exe+1DFF07 - F3 0F 11 9B 94 00 00 00   - movss [rbx+00000094],xmm3
	static std::unique_ptr<Utility::Detour_t> DanteTrickAlterationsHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DFF07, &DanteTrickAlterationsDetour2, 8);
	g_DanteTrickAlter_ReturnAddr2 = DanteTrickAlterationsHook2->GetReturnAddress();
	DanteTrickAlterationsHook2->Toggle(enable);

	// DanteTrickAlterationsDetour3
	// Trick landing anim so you input grounded moves just before you land
	// dmc3.exe+1DFFF9 - BA 09 00 00 00           - mov edx, 9 { 00000009 }
	static std::unique_ptr<Utility::Detour_t> DanteTrickAlterationsHook3 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DFFF9, &DanteTrickAlterationsDetour3, 5);
	g_DanteTrickAlter_ReturnAddr3 = DanteTrickAlterationsHook3->GetReturnAddress();
	DanteTrickAlterationsHook3->Toggle(enable);

	// DanteTrickAlterationsDetour4
	// Increase Air Trick Horizontal Inertia (xmm0) & MaxAirTrickDistance (xmm8)
	// dmc3.exe + 1F2128 - F3 44 0F 10 83 94 02 00 00 - movss xmm8, [rbx + 00000294]
	static std::unique_ptr<Utility::Detour_t> DanteTrickAlterationsHook4 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1F2128, &DanteTrickAlterationsDetour4, 10);
	g_DanteTrickAlter_ReturnAddr4 = DanteTrickAlterationsHook4->GetReturnAddress();
	DanteTrickAlterationsHook4->Toggle(enable);

	run = enable;
}

void ToggleShotgunShlSpawnAnglePointBlank(bool enable) {
	// Used for changing the Spawn Angle for Backslide.
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}
	
	// dmc3.exe + 2180C6 - 75 53 - jne dmc3.exe+21811B { Check if locked on enemy is near} -- needs killing
	// dmc3.exe + 2180C8 - 0F B7 8B C0 00 00 00 - movzx ecx, word ptr[rbx + 000000C0]{ Spawn Angle taking Player Rotation for Normal Shots}
	// dmc3.exe+2180DC - 0F B7 8B C0 00 00 00 - movzx ecx,word ptr [rbx+000000C0] { Spawn Angle taking Player Rotation for Normal Shots 2 }
	static std::unique_ptr<Utility::Detour_t> ShotgunShlSpawnAngleHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2180C6, &ShotgunShlSpawnAnglePointBlankDetour, 9);
	g_ShotgunShlSpawnAnglePointBlank_ReturnAddr1 = ShotgunShlSpawnAngleHook1->GetReturnAddress();
	g_ShotgunShlSpawnAnglePointBlankLockedOnEnemyJmp = (uintptr_t)appBaseAddr + 0x21811B;
	ShotgunShlSpawnAngleHook1->Toggle(enable);

	static std::unique_ptr<Utility::Detour_t> ShotgunShlSpawnAngleHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2180DC, &ShotgunShlSpawnAnglePointBlankDetour2, 7);
	g_ShotgunShlSpawnAnglePointBlank_ReturnAddr2 = ShotgunShlSpawnAngleHook2->GetReturnAddress();
	ShotgunShlSpawnAngleHook2->Toggle(enable);

	g_ShotgunShlSpawnAnglePointBlankCheckCall = &CheckIfInBackslide;
	

	// dmc3.exe+20EDEB - 75 1C                 - jne dmc3.exe+20EE09
	// dmc3.exe+20EDED - 48 8D 8B 10 65 00 00  - lea rcx,[rbx+00006510]
	// dmc3.exe + 20EE11 - E8 DA 91 00 00 - call dmc3.exe + 217FF0{ Point Blank's ShotgunFire }
	// player in RCX, fireMode in RDX, R8 is 0
	static std::unique_ptr<Utility::Detour_t> PointBlankShotgunFireHook =
	std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x20EDEB, &PointBlankShotgunFireDetour, 9);
	g_PointBlankShotgunFire_ReturnAddr = PointBlankShotgunFireHook->GetReturnAddress();
	PointBlankShotgunFireHook->Toggle(enable);

	g_PointBlankShotgunFireDelayCall = &QueueDelayPointBlankShotgunFire;
	g_PointBlankShotgunFireOgCall = (uintptr_t)appBaseAddr + 0x217FF0;

	// dmc3.exe+20ED1A - E9 D1 92 00 00 - jmp dmc3.exe+217FF0 { Tail Func Call for PB's ShotgunFire(repeated shot) }
	static std::unique_ptr<Utility::Detour_t> PointBlankShotgunFireTailHook =
	std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x20ED1A, &PointBlankShotgunFireTailCallDetour, 5);
	g_PointBlankShotgunFireTailCall_ReturnAddr = PointBlankShotgunFireTailHook->GetReturnAddress();
	PointBlankShotgunFireTailHook->Toggle(enable);

	// In case we want to do Charged shots instead
	// dmc3.exe+21828B - 66 03 8B C0 00 00 00 - add cx,[rbx+000000C0] { Spawn Angle taking Player Rotation for Charged Shot } 
	// dmc3.exe+2182BD - 66 44 03 B3 C0 00 00 00 - add r14w,[rbx+000000C0] { Spawn Angle taking Player Rotation for Charged Shot 2 } 

	g_PointBlankShotgunCancelAnimTailCall = (uintptr_t)appBaseAddr + 0x1FC4F0;

	run = enable;
}


void ToggleJudgementCutDetours(bool enable) {
	using namespace Utility;
	g_JudgementCutReworkEnabled = enable ? 1 : 0;
	static bool run = false;
	if (run == enable) {
		return;
	}
	// JudgementCutDetours
	// dmc3.exe+1DC678 - E9 B3 FA FF FF - jmp dmc3.StartupDelayJDC_sub_1401DC130
	// dmc3.exe+1DC66B - E9 70FEFFFF           - jmp dmc3.SpawnJDCCollision_sub_1401DC4E0

	static std::unique_ptr<Utility::Detour_t> JudgementCutSpeedHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DC678, &JudgementCutSpeedDetour, 5);
	g_JudgementCutSpeed_ReturnAddr = JudgementCutSpeedHook->GetReturnAddress();
	g_JudgementCutStartDelayCall = (uintptr_t)appBaseAddr + 0x1DC130;
	g_JudgementCutSpawnCollisionCall = (uintptr_t)appBaseAddr + 0x1DC4E0;
	g_JudgementCutCheckJustFrameCall = &CheckIfInJustFrameJDC;
	JudgementCutSpeedHook->Toggle(false);

	// dmc3.exe+1DC3AB - C7 83 7C 01 00 00 00 00 80 3F - mov [rbx+0000017C],3F800000 { Setting JDC W position at matrix }
	static std::unique_ptr<Utility::Detour_t> JudgementCutPositionHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DC3AB, &JudgementCutPositionDetour, 10);
	g_JudgementCutPosition_ReturnAddr = JudgementCutPositionHook->GetReturnAddress();
	g_JudgementCutSetPositionCall = &SetJDCPositionAtMatrix;
	JudgementCutPositionHook->Toggle(enable);

	// dmc3.exe+1DC62E - 0F B6 53 08 - movzx edx,byte ptr [rbx+08] { Checking aliveStatus for comparisons }
	// dmc3.exe+1DC632 - 85 D2 - test edx,edx
	static std::unique_ptr<Utility::Detour_t> JudgementCutUpdateHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DC62E, &JudgementCutUpdateDetour, 6);
	g_JudgementCutUpdate_ReturnAddr = JudgementCutUpdateHook->GetReturnAddress();
	g_JudgementCutUpdateCall = &UpdateJDCShl;
	JudgementCutUpdateHook->Toggle(enable);

	run = enable;
}

void ToggleCerberusCrashFix(bool enable) {
    using namespace Utility;
    static bool run = false;
    
	// If the function has already run in the current state, return early
	if (run == enable) {
		return;
	}

    //std::cout << (enable ? "Enabling CerberusFix\n" : "Disabling CerberusFix\n");

	// FixCrashCerberus
	// dmc3.exe+11793F - C6 40 05 01 - mov byte ptr [rax+05],01 - original code
	// we add test rax, rax here to ensure rax wont contain an invalid addr leading to a crash
	// when fighting Cerberus with multiple (4) actors
	static std::unique_ptr<Utility::Detour_t> FixCrashCerberusHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x11793F, &FixCrashCerberusDetour, 11);
	g_FixCrashCerberus_ReturnAddr = FixCrashCerberusHook->GetReturnAddress();
    g_FixCrashCerberus_PlayerStructAddr = (uintptr_t)appBaseAddr + 0xC90E28;

    FixCrashCerberusHook->Toggle(enable);
    CrimsonPatches::CerberusCrashFixPart2(enable);
  
	
    run = enable;
}

void ToggleVergilM3CrashFix(bool enable) {
	using namespace Utility;
	static bool run = false;

	// If the function has already run in the current state, return early
	if (run == enable) {
		return;
	}

	// FixCrashVergilM3
	// dmc3.exe+324B45 - 66 44 3B 20 - cmp r12w,[rax]  <-- rax is getting null sometimes, so we do a null check before
	// dmc3.exe+324B49 - 7C 3E  - jl dmc3.exe+324B89
	static std::unique_ptr<Utility::Detour_t> FixCrashVergilM3Hook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x324B45, &FixCrashVergilM3Detour, 6);
	g_FixCrashVergilM3_ReturnAddr = FixCrashVergilM3Hook->GetReturnAddress();
	g_FixCrashVergilM3_JumpAddr = (uintptr_t)appBaseAddr + 0x324B89;

	FixCrashVergilM3Hook->Toggle(enable);

	run = enable;
}

void ToggleMission5CrashFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	// If the function has already run in the current state, return early
	if (run == enable) {
		return;
	}

	// FixCrashM5Detour
	// dmc3.exe+5A422 - 39 42 04              - cmp [rdx+04],eax
	// dmc3.exe+5A425 - 72 0F                 - jb dmc3.exe+5A436
	static std::unique_ptr<Utility::Detour_t> FixMission5CrashHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5A422, &FixCrashM5Detour, 5);
	g_FixCrashM5_ReturnAddr = FixMission5CrashHook->GetReturnAddress();
	g_FixCrashM5_JmpAddr = (uintptr_t)appBaseAddr + 0x5A436; // Jump to the next instruction after the detour
	FixMission5CrashHook->Toggle(enable);
	
	// FixCrashM5Detour2
	// dmc3.exe+5A42B - 8B 04 82              - mov eax,[rdx+rax*4]
	// dmc3.exe+5A42E - 85 C0                 - test eax,eax
	static std::unique_ptr<Utility::Detour_t> FixMission5CrashHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5A42B, &FixCrashM5Detour2, 5);
	g_FixCrashM5_ReturnAddr2 = FixMission5CrashHook2->GetReturnAddress();
	g_FixCrashM5_JmpAddr2 = (uintptr_t)appBaseAddr + 0x5A436; 
	FixMission5CrashHook2->Toggle(enable);

	run = enable;
}

void ToggleVideoAudioDeviceFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// VideoAudioInit_sub_14003C7E0, rdi = PCFullMotionVideo, rbx = &video->xaudio2
	// dmc3.exe+3C8B2 - 48 8B 01          - mov rax,[rcx]
	// dmc3.exe+3C8B5 - 89 6C 24 20       - mov [rsp+20],ebp
	// dmc3.exe+3C8B9 - FF 50 50          - call qword ptr [rax+50] { CreateMasteringVoice, result ignored }
	// dmc3.exe+3C8BC - 48 8B 0B          - mov rcx,[rbx]
	static std::unique_ptr<Utility::Detour_t> FixVideoAudioDeviceHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x3C8B2, &FixVideoAudioDeviceDetour, 10);
	g_FixVideoAudioDevice_ReturnAddr = FixVideoAudioDeviceHook->GetReturnAddress();
	g_FixVideoAudioDevice_FailAddr = (uintptr_t)appBaseAddr + 0x3C978; // the XAudio2Create failure path
	g_FixVideoAudioDevice_Call = &DMC3VideoAudio::CreateMasteringVoice;

	// VideoAudioInit_sub_14003C7E0 reinit, rcx = PCFullMotionVideo
	// dmc3.exe+3C7FA - 48 8B F9 - mov rdi,rcx
	// dmc3.exe+3C7FD - 33 ED - xor ebp,ebp
	static std::unique_ptr<Utility::Detour_t> FixVideoAudioDeviceReinitHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x3C7FA, &FixVideoAudioDeviceReinitDetour, 5);
	g_FixVideoAudioDevice_ReinitReturnAddr = FixVideoAudioDeviceReinitHook->GetReturnAddress();

	// PCFullMotionVideo destructor, rdi = PCFullMotionVideo
	// dmc3.exe+3AF2E - 48 8B 8F A8 02 00 00 - mov rcx,[rdi+2A8]
	static std::unique_ptr<Utility::Detour_t> FixVideoAudioDeviceDtorHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x3AF2E, &FixVideoAudioDeviceDtorDetour, 7);
	g_FixVideoAudioDevice_DtorReturnAddr = FixVideoAudioDeviceDtorHook->GetReturnAddress();

	// VideoAudioInit_sub_14003C7E0 worker start, rdi = PCFullMotionVideo, r8 = LPTHREAD_START_ROUTINE, eax = CreateSourceVoice result
	// dmc3.exe+3C912 - FF 15 98 28 31 00 - call qword ptr [CreateThread]
	static std::unique_ptr<Utility::Detour_t> FixVideoAudioDeviceStartHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x3C912, &FixVideoAudioDeviceStartDetour, 6);
	g_FixVideoAudioDevice_StartReturnAddr = FixVideoAudioDeviceStartHook->GetReturnAddress();

	g_FixVideoAudioDevice_StopCall = &DMC3VideoAudio::StopAudioWorker;
	g_FixVideoAudioDevice_StartCall = &DMC3VideoAudio::StartAudioWorker;

	if (enable) {
		const bool reinitReady = FixVideoAudioDeviceReinitHook->Toggle(true);
		const bool dtorReady = FixVideoAudioDeviceDtorHook->Toggle(true);
		if (reinitReady && dtorReady) {
			if (!FixVideoAudioDeviceStartHook->Toggle(true)) {
				Log("Video audio: couldn't hook worker start");
			}
		} else {
			Log("Video audio: couldn't hook worker teardown, not enabling worker start");
		}
	} else {
		if (FixVideoAudioDeviceStartHook->IsEnabled()) {
			FixVideoAudioDeviceStartHook->Toggle(false);
		}
		FixVideoAudioDeviceReinitHook->Toggle(false);
		FixVideoAudioDeviceDtorHook->Toggle(false);
	}

	FixVideoAudioDeviceHook->Toggle(enable);

	run = enable;
}

void ToggleMovieExtensionFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// Movie name build, the 5 byte ext copy leaves ".webm" unterminated
	// dmc3.exe+32C146 - 89 08                - mov [rax],ecx
	// dmc3.exe+32C148 - 0F B6 0D D5C61D00    - movzx ecx,byte ptr [dmc3.exe+508824]
	// dmc3.exe+32C14F - 88 48 04             - mov [rax+04],cl
	static std::unique_ptr<Utility::Detour_t> FixMovieExtensionHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x32C146, &FixMovieExtensionDetour, 12);
	g_FixMovieExtension_ReturnAddr = FixMovieExtensionHook->GetReturnAddress();
	g_FixMovieExtension_ExtTail = (uintptr_t)appBaseAddr + 0x508824;
	FixMovieExtensionHook->Toggle(enable);

	run = enable;
}

void ToggleUltrawideFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// CameraSetup_sub_140325D90, rax = pRenderFrameState
	// dmc3.exe+325ED5 - F3 44 0F 10 48 64       - movss xmm9,[rax+64]
	static std::unique_ptr<Utility::Detour_t> UltrawideCameraHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x325ED5, &UltrawideCameraDetour, 6);
	g_UltrawideCamera_ReturnAddr = UltrawideCameraHook->GetReturnAddress();
	UltrawideCameraHook->Toggle(enable);

	// Text glyph width, xmm6 = [dmc3.exe+5DE250]
	// dmc3.exe+2B6C7 - F3 0F 59 C4             - mulss xmm0,xmm4
	// dmc3.exe+2B6CB - 0F 5B D2                - cvtdq2ps xmm2,xmm2
	static std::unique_ptr<Utility::Detour_t> UltrawideTextHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2B6C7, &UltrawideTextDetour, 7);
	g_UltrawideText_ReturnAddr = UltrawideTextHook->GetReturnAddress();
	UltrawideTextHook->Toggle(enable);

	// FMV viewport, pillarboxed to 16:9
	// dmc3.exe+3B9AA - F3 48 0F 2A C0          - cvtsi2ss xmm0,rax
	// dmc3.exe+3B9AF - F3 0F 11 4C 24 38       - movss [rsp+38],xmm1
	// dmc3.exe+3B9B5 - F3 0F 11 44 24 3C       - movss [rsp+3C],xmm0
	static std::unique_ptr<Utility::Detour_t> UltrawideMovieHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x3B9AA, &UltrawideMovieDetour, 17);
	g_UltrawideMovie_ReturnAddr = UltrawideMovieHook->GetReturnAddress();
	UltrawideMovieHook->Toggle(enable);

	run = enable;
}

void ToggleCullingFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// sub_140325400 frustum test, the horizontal planes use sin(fov) * 1.4 (dmc3.exe+4D0B6C, shared so it's scaled here instead)
	// dmc3.exe+3254C8 - F3 0F 59 15 9C B6 1A 00 - mulss xmm2,[dmc3.exe+4D0B6C]
	static std::unique_ptr<Utility::Detour_t> CullingFixHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x3254C8, &CullingFixDetour, 8);
	g_CullingFix_ReturnAddr = CullingFixHook->GetReturnAddress();
	CullingFixHook->Toggle(enable);

	run = enable;
}

void ToggleCerbDamageFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	//g_cerbDamageValue = 9999.0f;
	// If the function has already run in the current state, return early
	if (run == enable) {
		return;
	}

	//Cerb damage fix detour
	//dmc3.exe + 10B7DA: 0F 2F F0 - comiss xmm6, xmm0
	//dmc3.exe + 10B7DD : 76 08 - jna dmc3.exe + 10B7E7
	static std::unique_ptr<Utility::Detour_t> CerbDamageFixHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x10B7DA, &CerbDamageFixDetour, 5);
	g_CerbDamageFix_ReturnAddr = CerbDamageFixHook->GetReturnAddress();
	g_CerbDamageFix_JmpAddr = (uintptr_t)appBaseAddr + 0x10B7E7; // Jump to the next instruction after the detour
	CerbDamageFixHook->Toggle(enable);
	run = enable;
}

void ToggleArkhamPt2GrabCrashFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	// If the function has already run in the current state, return early
	if (run == enable) {
		return;
	}

	// Detour1
	// dmc3.exe + 32E5F4 - 0F 10 01 - movups xmm0, [rcx] // actorPos in rcx
	// dmc3.exe + 32E5F7 - 0F 28 D0 - movaps xmm2,xmm0
	static std::unique_ptr<Utility::Detour_t> FixCrashArkhamPt2GrabHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x32E5F4, &FixCrashArkhamPt2GrabDetour1, 6);
	g_FixCrashArkhamPt2Grab_ReturnAddr1 = FixCrashArkhamPt2GrabHook1->GetReturnAddress();
	FixCrashArkhamPt2GrabHook1->Toggle(enable);

	// Detour2
	// dmc3.exe + 2C6813 - 0F 10 01 - movups xmm0,[rcx] { Enigma Rotate to Target }
	// dmc3.exe + 2C6816 - 0F 5C C1               - subps xmm0,xmm1
	static std::unique_ptr<Utility::Detour_t> FixCrashArkhamPt2GrabHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C6813, &FixCrashArkhamPt2GrabDetour2, 6);
	g_FixCrashArkhamPt2Grab_ReturnAddr2 = FixCrashArkhamPt2GrabHook2->GetReturnAddress();
	FixCrashArkhamPt2GrabHook2->Toggle(enable);

	// Detour3
	// dmc3.exe + 16725C - F3 0F 58 83 80 00 00 00   - addss xmm0,[rbx+00000080] { Arkham Leeches Jump Attack 2 Target Position }
	static std::unique_ptr<Utility::Detour_t> FixCrashArkhamPt2GrabHook3 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x16725C, &FixCrashArkhamPt2GrabDetour3, 8);
	g_FixCrashArkhamPt2Grab_ReturnAddr3 = FixCrashArkhamPt2GrabHook3->GetReturnAddress();
	FixCrashArkhamPt2GrabHook3->Toggle(enable);

	// Detour4
	// dmc3.exe + 1672B9 - F3 0F 58 83 88 00 00 00   - addss xmm0,[rbx+00000088]
	static std::unique_ptr<Utility::Detour_t> FixCrashArkhamPt2GrabHook4 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1672B9, &FixCrashArkhamPt2GrabDetour4, 8);
	g_FixCrashArkhamPt2Grab_ReturnAddr4 = FixCrashArkhamPt2GrabHook4->GetReturnAddress();
	FixCrashArkhamPt2GrabHook4->Toggle(enable);

	// Detour5
	// dmc3.exe+1675B3 - 0F 28 82 80 00 00 00      - movaps xmm0,[rdx+00000080] { Arkham Leeches Jump Attack Target Position }
	static std::unique_ptr<Utility::Detour_t> FixCrashArkhamPt2GrabHook5 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1675B3, &FixCrashArkhamPt2GrabDetour5, 7);
	g_FixCrashArkhamPt2Grab_ReturnAddr5 = FixCrashArkhamPt2GrabHook5->GetReturnAddress();
	FixCrashArkhamPt2GrabHook5->Toggle(enable);

	
	// Detour 6
	// From sub_1400510E0 (related to CSceneMgr vftable):
	// dmc3.exe+510FA - 0F 28 81 80 00 00 00      - movaps xmm0,[rcx+00000080] { playerPos }
	static std::unique_ptr<Utility::Detour_t> FixCrashArkhamPt2GrabHook6 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x510FA, &FixCrashArkhamPt2GrabDetour6, 7);
	g_FixCrashArkhamPt2Grab_ReturnAddr6 = FixCrashArkhamPt2GrabHook6->GetReturnAddress();
	FixCrashArkhamPt2GrabHook6->Toggle(enable);

	run = enable;
}

void ToggleArkhamPt2DoppelCrashFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	// If the function has already run in the current state, return early
	if (run == enable) {
		return;
	}

	// Also skips the memset when the handle's block range is junk (seen on Vergil+B870 after a mid-mission preset swap)
	// Detour1
	// dmc3.exe + 337744 - 48 03 08              - add rcx,[rax]
	// dmc3.exe + 337747 - E8 9E F4 00 00           - call dmc3.exe+346BEA { ->->VCRUNTIME140.memset }
	static std::unique_ptr<Utility::Detour_t> FixCrashArkhamPt2DoppelHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x337744, &FixCrashArkhamPt2DoppelDetour1, 8);
	g_FixCrashArkhamPt2Doppel_ReturnAddr1 = FixCrashArkhamPt2DoppelHook1->GetReturnAddress();
	g_FixCrashArkhamPt2Doppel_CallAddr1 = (uintptr_t)appBaseAddr + 0x346BEA; // VCRUNTIME140.memset
	FixCrashArkhamPt2DoppelHook1->Toggle(enable);

	// Detour2
	// dmc3.exe + 337753 - FF 48 20 - dec[rax + 20]
	// dmc3.exe + 337756 - E8 45 1B FF FF           - call dmc3.exe+3292A0
	static std::unique_ptr<Utility::Detour_t> FixCrashArkhamPt2DoppelHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x337753, &FixCrashArkhamPt2DoppelDetour2, 8);
	g_FixCrashArkhamPt2Doppel_ReturnAddr2 = FixCrashArkhamPt2DoppelHook2->GetReturnAddress();
	g_FixCrashArkhamPt2Doppel_CallAddr2 = (uintptr_t)appBaseAddr + 0x3292A0; 
	FixCrashArkhamPt2DoppelHook2->Toggle(true);

	run = enable;
}

void ToggleStyleLevellingCCSFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	// If the function has already run in the current state, return early
	if (run == enable) {
		return;
	}

	// StyleLevellingCCSFixDetour1
	// dmc3.exe+1FA3D9 - C7 83 58630000 01000000 - mov [rbx+00006358],00000001 { Level up StyleLevel to lvl 2 }
	static std::unique_ptr<Utility::Detour_t> StyleLevellingCCSFixHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1FA3D9, &StyleLevellingCCSFixDetour1, 10);
	g_StyleLevellingCCSFix_ReturnAddr1 = StyleLevellingCCSFixHook1->GetReturnAddress();
	g_StyleLevellingCCSFix_CheckCall1 = &StyleLevel1Fix; 
	StyleLevellingCCSFixHook1->Toggle(enable);

	// StyleLevellingCCSFixDetour2
	// dmc3.exe+1FA343 - C7 83 58630000 02000000 - mov [rbx+00006358],00000002 { Level up StyleLevel to lvl 3 }
	static std::unique_ptr<Utility::Detour_t> StyleLevellingCCSFixHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1FA343, &StyleLevellingCCSFixDetour2, 10);
	g_StyleLevellingCCSFix_ReturnAddr2 = StyleLevellingCCSFixHook2->GetReturnAddress();
	g_StyleLevellingCCSFix_CheckCall2 = &StyleLevel2Fix; 
	StyleLevellingCCSFixHook2->Toggle(enable);

	run = enable;
}

void ToggleDTMustStyleArmor(bool enable) {
	using namespace Utility;
	static bool run = false;
	// If the function has already run in the current state, return early
	if (run == enable) {
		return;
	}
	// DTMustStyleArmorDetour
	// dmc3.exe+27A18C - 41 8B 94 80 D4 A1 27 00  - mov edx,[r8+rax*4+0027A1D4]
	static std::unique_ptr<Utility::Detour_t> DTMustStyleArmorHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x27A18C, &DTMustStyleArmorDetour, 8);
	g_DTMustStyleArmor_ReturnAddr = DTMustStyleArmorHook->GetReturnAddress();
	g_DTMustStyleArmor_CheckCall1 = &CheckIfInMustStyle;
	g_DTMustStyleArmor_CheckCall2 = &SetAnnouncerWasHit;
	DTMustStyleArmorHook->Toggle(enable);
	run = enable;
}

void CheckScreenBreak(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CScrnBreakUpdate_sub_1402440B0:
	// dmc3.exe+24419E - F3 0F 11 8E 50 24 00 00 - movss [rsi+00002450],xmm1 { Screen Break }
	static std::unique_ptr<Utility::Detour_t> checkScreenBreakHook =
	std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x24419E, &CheckScreenBreakDetour, 8);
	g_CheckScreenBreak_ReturnAddr = checkScreenBreakHook->GetReturnAddress();

	checkScreenBreakHook->Toggle(enable);

	run = enable;
}


void CheckMissionResultScreen(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CUIDResultUpdate_sub_1402A3170:
	// dmc3.exe+2A2718 - E8 B3 00 00 00 - call dmc3.sub_1402A27D0 { begin mission results screen }
	static std::unique_ptr<Utility::Detour_t> checkMissionResultScreenHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2A2718, &CheckMissionResultScreenDetour1, 5);
	g_CheckMissionResultScreen_ReturnAddr1 = checkMissionResultScreenHook->GetReturnAddress();
	g_CheckMissionResultScreen_TargetAddr1 = (uintptr_t)appBaseAddr + 0x2A27D0;
	g_ApplyMultiplayerStylishPtsAverageCall = (void*)&CrimsonOnTick::ApplyMultiplayerStylishPtsAverage;
	checkMissionResultScreenHook->Toggle(enable);

	// dmc3.exe+2A2768 - E8 B30C0000           - call dmc3.sub_1402A3420 { process mission results screen }
	static std::unique_ptr<Utility::Detour_t> checkMissionResultScreenHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2A2768, &CheckMissionResultScreenDetour2, 5);
	g_CheckMissionResultScreen_ReturnAddr2 = checkMissionResultScreenHook2->GetReturnAddress();
	g_CheckMissionResultScreen_TargetAddr2 = (uintptr_t)appBaseAddr + 0x2A3420;
	checkMissionResultScreenHook2->Toggle(enable);

	// dmc3.exe+2A277C - E8 5F0C0000           - call dmc3.sub_1402A33E0 { process save screen }
	static std::unique_ptr<Utility::Detour_t> checkMissionResultScreenHook3 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2A277C, &CheckMissionResultScreenDetour3, 5);
	g_CheckMissionResultScreen_ReturnAddr3 = checkMissionResultScreenHook3->GetReturnAddress();
	g_CheckMissionResultScreen_TargetAddr3 = (uintptr_t)appBaseAddr + 0x2A33E0;
	checkMissionResultScreenHook3->Toggle(enable);

	// dmc3.exe+2A2772 - E8 E91A0000           - call dmc3.sub_1402A4260 { leaving mission results }
	static std::unique_ptr<Utility::Detour_t> checkMissionResultScreenHook4 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2A2772, &CheckMissionResultScreenDetour4, 5);
	g_CheckMissionResultScreen_ReturnAddr4 = checkMissionResultScreenHook4->GetReturnAddress();
	g_CheckMissionResultScreen_TargetAddr4 = (uintptr_t)appBaseAddr + 0x2A4260;
	checkMissionResultScreenHook4->Toggle(enable);

	run = enable;
}


void CheckMissionResultBPScreen(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CUIDResultBPUpdate_sub_1402A5350:
	// dmc3.exe+2A5378 - E8 93 00 00 00 - call dmc3.sub_1402A5410 { begin results BP }
	static std::unique_ptr<Utility::Detour_t> checkMissionResultBPScreenHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2A5378, &CheckMissionResultBPScreenDetour1, 5);
	g_CheckMissionResultBPScreen_ReturnAddr1 = checkMissionResultBPScreenHook1->GetReturnAddress();
	g_CheckMissionResultBPScreen_TargetAddr1 = (uintptr_t)appBaseAddr + 0x2A5410;
	checkMissionResultBPScreenHook1->Toggle(enable);

	// dmc3.exe+2A53AA - E8 41 06 00 00 - call dmc3.sub_1402A59F0 { process results BP }
	static std::unique_ptr<Utility::Detour_t> checkMissionResultBPScreenHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2A53AA, &CheckMissionResultBPScreenDetour2, 5);
	g_CheckMissionResultBPScreen_ReturnAddr2 = checkMissionResultBPScreenHook2->GetReturnAddress();
	g_CheckMissionResultBPScreen_TargetAddr2 = (uintptr_t)appBaseAddr + 0x2A59F0;
	checkMissionResultBPScreenHook2->Toggle(enable);

	// dmc3.exe+2A53B4 - E8 77 0B 00 00 - call dmc3.sub_1402A5F30 { leaving results BP }
	static std::unique_ptr<Utility::Detour_t> checkMissionResultBPScreenHook3 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2A53B4, &CheckMissionResultBPScreenDetour3, 5);
	g_CheckMissionResultBPScreen_ReturnAddr3 = checkMissionResultBPScreenHook3->GetReturnAddress();
	g_CheckMissionResultBPScreen_TargetAddr3 = (uintptr_t)appBaseAddr + 0x2A5F30;
	checkMissionResultBPScreenHook3->Toggle(enable);

	// dmc3.exe+2A53BE - E8 ED 05 00 00 - call dmc3.sub_1402A59B0 { process save screen BP }
	static std::unique_ptr<Utility::Detour_t> checkMissionResultBPScreenHook4 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2A53BE, &CheckMissionResultBPScreenDetour4, 5);
	g_CheckMissionResultBPScreen_ReturnAddr4 = checkMissionResultBPScreenHook4->GetReturnAddress();
	g_CheckMissionResultBPScreen_TargetAddr4 = (uintptr_t)appBaseAddr + 0x2A59B0;
	checkMissionResultBPScreenHook4->Toggle(enable);

	run = enable;
}

void CheckTotalResultsScreen(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CUIDTotalRankingUpdate_sub_1402BE980:
	// dmc3.exe+2BE989 - 0F B6 49 08 - movzx ecx,byte ptr [rcx+08]
	// dmc3.exe+2BE98D - 85 C9                 - test ecx,ecx
	static std::unique_ptr<Utility::Detour_t> checkTotalResultsScreenHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2BE989, &CheckTotalResultsScreenDetour, 6);
	g_CheckTotalResultsScreen_ReturnAddr = checkTotalResultsScreenHook->GetReturnAddress();
	checkTotalResultsScreenHook->Toggle(enable);

	run = enable;
}

void NoAirLunarPhaseLift(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From ExecuteLunarPhaseMove_sub_14021DE20:
	// dmc3.exe+21E34A - F3 0F 10 98 70 01 00 00 - movss xmm3,[rax+00000170] { movePart 0 yInertiaMult }
	// dmc3.exe+21E352 - F3 0F 10 90 6C 01 00 00 - movss xmm2,[rax+0000016C] { movePart 0 yInertia }
	static std::unique_ptr<Utility::Detour_t> noAirLunarPhaseLiftHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x21E34A, &NoAirLunarPhaseLiftDetour, 16);
	g_NoAirLunarPhaseLift_ReturnAddr = noAirLunarPhaseLiftHook->GetReturnAddress();
	g_NoAirLunarPhaseLiftCheckCall = &CheckIfInAirLunarPhase;  // Uncomment if calling C++ functions
	g_NoAirLunarPhaseLiftSettingAddr = &activeCrimsonGameplay.Gameplay.Vergil.noAirLunarPhaseLift;
	noAirLunarPhaseLiftHook->Toggle(enable);

	run = enable;
}


void ChargeMechanicsCPlayer(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From EvalInputCommandStep_sub_1401EB3D0:
	// dmc3.exe+1EB6F7 - 0F 2F 05 D2 BB 2D 00 - comiss xmm0,[dmc3.exe+4C72D0] { (10000.00) }
	static std::unique_ptr<Utility::Detour_t> chargeMechanicsCPlayerHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1EB6F7, &ChargeMechanicsCPlayerDetour, 7);
	g_ChargeMechanicsCPlayer_ReturnAddr = chargeMechanicsCPlayerHook->GetReturnAddress();
	g_ChargeMechanicsCPlayerCheckCall = &CheckChargeMechanics;  
	g_ChargeMechanicsCPlayer_ConstAddr = (uintptr_t)appBaseAddr + 0x4C72D0; // Address of the 10000.0 float constant used in charge mechanics
	chargeMechanicsCPlayerHook->Toggle(enable);

	run = enable;
}

void CItemOrbPickupAllPlayers(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// Proximity pickup 
	// From CItemOrbBehavior_sub_1401B61C0:
	// dmc3.exe+1B6344 - 80 B9 99 3E 00 00 01 - cmp byte ptr [rcx+00003E99],01 { compare player->isDead }
	static std::unique_ptr<Utility::Detour_t> cItemOrbPickupAllPlayersHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1B6344, &CItemOrbPickupAllPlayersDetour, 7);
	g_CItemOrbPickupAllPlayers_ReturnAddr = cItemOrbPickupAllPlayersHook->GetReturnAddress();
	g_CItemOrbPickupAllPlayersCheckCall = &CheckPlayerClosestToOrb;  
	cItemOrbPickupAllPlayersHook->Toggle(enable);

	// VFX, SFX for orb pickup 
	// From CItemOrbAfterPickup_sub_1401B6910:
	// dmc3.exe+1B6990 - E8 FB 40 04 00 - call dmc3.CPlFetchBoneMatrix_sub_1401FAA90
	// dmc3.exe+1B6B00 - E8 9B 11 13 00 - call dmc3.PlayVFX_sub_1402E7CA0 { orb pickup vfx }
	static std::unique_ptr<Utility::Detour_t> cItemOrbPickupAllPlayersHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1B6990, &CItemOrbPickupAllPlayersDetour2, 5);
	g_CItemOrbPickupAllPlayers_ReturnAddr2 = cItemOrbPickupAllPlayersHook2->GetReturnAddress();
	g_CItemOrbPickupAllPlayers_BoneMatrixCall = (uintptr_t)appBaseAddr + 0x1FAA90;
	cItemOrbPickupAllPlayersHook2->Toggle(enable);

	run = enable;
}

// CUIDGoldOrb_Mode5Update_sub_1402922A0
typedef void(__fastcall* GoldOrbMode5UpdateFn)(void* ui);
static std::unique_ptr<Utility::Detour_t> s_goldOrbPromptHook;

void __fastcall GoldOrbPromptUpdateHook(void* ui) {
	CrimsonGameplay::SkipGoldOrbPrompt(static_cast<byte8*>(ui));
	s_goldOrbPromptHook->GetTrampoline<GoldOrbMode5UpdateFn>()(ui);
}

// UpdateEnemyActors_sub_14005B120
typedef __int64(__fastcall* UpdateEnemyActorsFn)(void* enemyManager);
static std::unique_ptr<Utility::Detour_t> s_updateEnemyActorsHook;

// Bosses like Vergil read P1 straight from the pool and just taunt once P1 is down (sub_14017DBC0),
// so while P1 is dead in multiplayer the enemies get a living player in that slot instead.
__int64 __fastcall UpdateEnemyActorsHook(void* enemyManager) {
	auto original = s_updateEnemyActorsHook->GetTrampoline<UpdateEnemyActorsFn>();
	byte8* standIn = CrimsonGameplay::GetEnemyStandInForDeadP1();
	if (!standIn) {
		return original(enemyManager);
	}
	auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	byte8* previous = pool[3];
	pool[3] = standIn;
	__int64 result = original(enemyManager);
	pool[3] = previous;
	return result;
}

// CEm035BossVergilNeutralDecide_sub_14017DBC0
typedef void(__fastcall* CEm035BossVergilNeutralDecideFn)(__int64 boss);
static std::unique_ptr<Utility::Detour_t> s_cem035BossVergilNeutralDecideHook;

// Vergil reads P1's HP in his own decide, so the slot has to be swapped around this call too
void __fastcall CEm035BossVergilNeutralDecideHook(__int64 boss) {
	auto original = s_cem035BossVergilNeutralDecideHook->GetTrampoline<CEm035BossVergilNeutralDecideFn>();
	byte8* standIn = CrimsonGameplay::GetEnemyStandInForDeadP1();
	if (!standIn) {
		original(boss);
		return;
	}
	auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	byte8* previous = pool[3];
	pool[3] = standIn;
	original(boss);
	pool[3] = previous;
}

// CPlCanEnemyStepOnStage_sub_1401E98C0, the vanilla stage fallback called from dmc3.exe+1E7A5D (stage radius 120).
// The caller queues enemy step event 0x21 when AL == 1, so a miss hands off to CrimsonRevive.
typedef char(__fastcall* CPlCanEnemyStepOnStageFn)(PlayerActorData* actor);
static std::unique_ptr<Utility::Detour_t> s_canEnemyStepOnStageHook;

static char __fastcall CPlCanEnemyStepOnStageHook(PlayerActorData* actor) {
	auto original = s_canEnemyStepOnStageHook->GetTrampoline<CPlCanEnemyStepOnStageFn>();
	const char result = original(actor);
	if (result == 1) {
		return result;
	}
	return CrimsonRevive::TryEnemyStep(*actor) ? 1 : 0;
}

// CollisionAttackProcess_sub_14005A800, called for active attack lists 0, 3, 6, 9, 12 and 15.
// dmc3.exe+5A800 - 48 89 5C 24 18 - mov [rsp+18h],rbx
// dmc3.exe+5A805 - 57 - push rdi
// dmc3.exe+5A806 - 48 83 EC 20 - sub rsp,20h
// dmc3.exe+5A80A - 48 63 DA - movsxd rbx,edx
// dmc3.exe+5A80D - 48 8B F9 - mov rdi,rcx
// dmc3.exe+5A810 - 48 8B 1C D9 - mov rbx,[rcx+rbx*8]
typedef void(__fastcall* CollisionAttackProcessFn)(CollisionDataMetadata** lists, int index);
static std::unique_ptr<Utility::Detour_t> s_collisionAttackProcessHook;

static void __fastcall CollisionAttackProcessHook(CollisionDataMetadata** lists, int index) {
	CrimsonReviveCollision::ProcessAttacks(lists, index);
	auto original = s_collisionAttackProcessHook->GetTrampoline<CollisionAttackProcessFn>();
	original(lists, index);
}

void MultiplayerGameOver(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From GameplayTick_sub_14023D230:
	// dmc3.exe+23D3FD - 48 8B 87 B8 2C 00 00 - mov rax,[rdi+2CB8h]
	// dmc3.exe+23D404 - 80 78 08 01 - cmp byte ptr [rax+8],1
	// dmc3.exe+23D40A - 83 B8 00 3E 00 00 2D - cmp dword ptr [rax+3E00h],2Dh
	// dmc3.exe+23D413 - 80 B8 10 3E 00 00 02 - cmp byte ptr [rax+3E10h],2
	// dmc3.exe+23D428 - 80 B8 99 3E 00 00 01 - cmp byte ptr [rax+3E99h],1
	// dmc3.exe+23D42F - 0F 84 C6 00 00 00 - jz dmc3.exe+23D4FB
	// dmc3.exe+23D435 - 80 79 11 01 - cmp byte ptr [rcx+11h],1
	static std::unique_ptr<Utility::Detour_t> multiplayerGameOverCheckHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x23D3FD, &MultiplayerGameOverCheckDetour, 31);
	g_MultiplayerGameOverCheck_ReturnAddr = multiplayerGameOverCheckHook->GetReturnAddress();
	g_MultiplayerGameOverCheck_SkipPauseAddr = (uintptr_t)appBaseAddr + 0x23D4FB;
	g_MultiplayerGameOverCheck_PauseCheckAddr = (uintptr_t)appBaseAddr + 0x23D435;
	g_MultiplayerGameOverCheck_Call = &CrimsonGameplay::ShouldTriggerGameOver;
	g_MultiplayerPauseCheck_Call = &CrimsonGameplay::ShouldSkipPauseCheck;
	multiplayerGameOverCheckHook->Toggle(enable);

	// From GameplayTick_sub_14023D230:
	// dmc3.exe+23D26D - 48 8B 87 B8 2C 00 00 - mov rax,[rdi+2CB8h]
	// dmc3.exe+23D274 - 80 B8 99 3E 00 00 01 - cmp byte ptr [rax+3E99h],1
	// dmc3.exe+23D27B - 74 25 - jz dmc3.exe+23D2A2
	static std::unique_ptr<Utility::Detour_t> multiplayerRoomUpdatesHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x23D26D, &MultiplayerRoomUpdatesDetour, 16);
	g_MultiplayerRoomUpdates_ReturnAddr = multiplayerRoomUpdatesHook->GetReturnAddress();
	g_MultiplayerRoomUpdates_SkipAddr = (uintptr_t)appBaseAddr + 0x23D2A2;
	g_MultiplayerRoomUpdates_Call = &CrimsonGameplay::ShouldSkipRoomUpdates;
	multiplayerRoomUpdatesHook->Toggle(enable);

	// The vanilla Yes on the gold orb prompt would revive everyone, the START revive is the only way in multiplayer.
	// CUIDGoldOrb_Mode5Update_sub_1402922A0
	if (!s_goldOrbPromptHook) {
		s_goldOrbPromptHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2922A0, &GoldOrbPromptUpdateHook);
	}
	s_goldOrbPromptHook->Toggle(enable);

	// UpdateEnemyActors_sub_14005B120, called from GameplayTick_sub_14023D230
	if (!s_updateEnemyActorsHook) {
		s_updateEnemyActorsHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5B120, &UpdateEnemyActorsHook);
	}
	s_updateEnemyActorsHook->Toggle(enable);

	// CEm035BossVergilNeutralDecide_sub_14017DBC0, Vergil 1/2/3 read P1's HP here before picking the taunt
	if (!s_cem035BossVergilNeutralDecideHook) {
		s_cem035BossVergilNeutralDecideHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x17DBC0, &CEm035BossVergilNeutralDecideHook);
	}
	s_cem035BossVergilNeutralDecideHook->Toggle(enable);

	// CPlCanEnemyStepOnStage_sub_1401E98C0, vanilla stage enemy step fallback
	if (!s_canEnemyStepOnStageHook) {
		s_canEnemyStepOnStageHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1E98C0, &CPlCanEnemyStepOnStageHook);
	}
	s_canEnemyStepOnStageHook->Toggle(enable);

	// CollisionAttackProcess_sub_14005A800, active attack lists
	if (!s_collisionAttackProcessHook) {
		s_collisionAttackProcessHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5A800, &CollisionAttackProcessHook);
	}
	s_collisionAttackProcessHook->Toggle(enable);

	run = enable;
}

void MultiplayerLift(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// CStageSetLift_ElevatorUpdate_sub_140260EC0
	// dmc3.exe+261168 - 48 8B 48 18 - mov rcx,[rax+18]
	// dmc3.exe+26116C - 48 85 C9 - test rcx,rcx
	// dmc3.exe+26116F - 74 17 - jz dmc3.exe+261188
	static std::unique_ptr<Detour_t> firstHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x261168, &MultiplayerLiftFirstDetour, 9);
	g_MultiplayerLiftFirst_ReturnAddr = firstHook->GetReturnAddress();
	g_MultiplayerLiftFirst_NullAddr = (uintptr_t)appBaseAddr + 0x261188;
	g_MultiplayerLift_SelectPlayer = &CrimsonStageInteraction::SelectLiftPlayer;
	firstHook->Toggle(enable);

	// dmc3.exe+2616C7 - 48 8B 48 18 - mov rcx,[rax+18]
	// dmc3.exe+2616CB - 48 85 C9 - test rcx,rcx
	// dmc3.exe+2616CE - 74 17 - jz dmc3.exe+2616E7
	static std::unique_ptr<Detour_t> secondHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2616C7, &MultiplayerLiftSecondDetour, 9);
	g_MultiplayerLiftSecond_ReturnAddr = secondHook->GetReturnAddress();
	g_MultiplayerLiftSecond_NullAddr = (uintptr_t)appBaseAddr + 0x2616E7;
	secondHook->Toggle(enable);

	run = enable;
}

void FasterSummonedSwords(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CPl021Shl01SummonedSwordUpdate_sub_1401DB140:
	// dmc3.exe+1DB14E - 0F B6 53 08 - movzx edx,byte ptr [rbx+08]
	// dmc3.exe+1DB152 - 85 D2                 - test edx,edx
	static std::unique_ptr<Utility::Detour_t> fasterSummonedSwordsHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DB14E, &FasterSummonedSwordsDetour, 6);
	g_FasterSummonedSwords_ReturnAddr = fasterSummonedSwordsHook->GetReturnAddress();

	fasterSummonedSwordsHook->Toggle(enable);

	run = enable;
}


void SummonedSwordsFormationShortcuts(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CPl021Shl01SummonedSword_SpiralSwordsUpdate_sub_1401D9770:
	// dmc3.exe+1D98B5 - 8B 82 D8 B5 00 00 - mov eax,[rdx+0000B5D8] { Checking player queued SwordFormation state }
	static std::unique_ptr<Utility::Detour_t> summonedSwordsFormationShortcutsHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D98B5, &SummonedSwordsFormationShortcutsDetour, 6);
	g_SummonedSwordsFormationShortcuts_ReturnAddr = summonedSwordsFormationShortcutsHook->GetReturnAddress();
	g_SummonedSwordsFormationShortcutsCheckCall = &CheckSummonedSwordFormationShortcutInput;  
	summonedSwordsFormationShortcutsHook->Toggle(enable);

	run = enable;
}

void StormSwordsDownedEnemyFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CPl021Shl01SummonedSword_StormSwords_SetPos_sub_1401D9DD0:
	// dmc3.exe+1D9F2D - F3 0F 58 15 23 72 19 00 - addss xmm2,[dmc3.exe+371158] { 100.0f - Storm Swords radius around enemy }
	static std::unique_ptr<Utility::Detour_t> stormSwordsDownedEnemyFixHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D9F2D, &StormSwordsDownedEnemyFixDetour, 8);
	g_StormSwordsDownedEnemyFix_ReturnAddr = stormSwordsDownedEnemyFixHook->GetReturnAddress();
	stormSwordsDownedEnemyFixHook->Toggle(enable);

	run = enable;
}

static std::unique_ptr<Utility::Detour_t> s_playerStartVibrationHook;
static std::unique_ptr<Utility::Detour_t> s_playerStopVibrationHook;
static std::unique_ptr<Utility::Detour_t> s_nativeVibrationOutputHook;

static uint8 __fastcall PlayerStartVibrationDetour(uintptr_t actor, uint8 preset) {
	CrimsonVibration::ScopedActor source(actor);
	return s_playerStartVibrationHook->GetTrampoline<decltype(&PlayerStartVibrationDetour)>()(actor, preset);
}

static uint8 __fastcall PlayerStopVibrationDetour(uintptr_t actor) {
	CrimsonVibration::ScopedActor source(actor);
	return s_playerStopVibrationHook->GetTrampoline<decltype(&PlayerStopVibrationDetour)>()(actor);
}

static int64 __fastcall NativeVibrationOutputDetour(int64 record, uint8* motors) {
	// A stock timer expiry must not touch a controller owned by Crimson.
	if (CrimsonVibration::IsActive()) return 1;
	return s_nativeVibrationOutputHook->GetTrampoline<decltype(&NativeVibrationOutputDetour)>()(record, motors);
}

void FixMPXinputVibration(bool enable) {
	using namespace Utility;
	static std::unique_ptr<Detour_t> requestHook;
	if (CrimsonVibration::IsActive() == enable) return;

	auto unhook = [](auto& hook) {
		if (hook && hook->IsEnabled() && !hook->Unhook()) {
			Log("Vibration: couldn't remove %s", hook->GetName().c_str());
		}
	};
	auto reset = [&] {
		unhook(requestHook);
		unhook(s_nativeVibrationOutputHook);
		unhook(s_playerStopVibrationHook);
		unhook(s_playerStartVibrationHook);
	};
	if (!enable) {
		CrimsonVibration::SetActive(false);
		reset();
		return;
	}

	auto matches = []<std::size_t N>(uintptr_t rva, const char (&bytes)[N]) {
		return std::memcmp(appBaseAddr + rva, bytes, N - 1) == 0;
	};
	if (!matches(0x1FD000, "\x48\x83\xEC\x38\x80\xB9\x18\x01\x00\x00\x00\x75\x38") ||
		!matches(0x1FD200, "\x48\x83\xEC\x38\x80\xB9\x18\x01\x00\x00\x00\x75\x1E") ||
		!matches(0x2174E9, "\xE8\xA2\xAC\x0F\x00") || !matches(0x2181FA, "\xE8\x91\x9F\x0F\x00") ||
		!matches(0x3121DD, "\xE8\x0E\xA6\x01\x00") ||
		!matches(0x042050, "\x48\x83\xEC\x38\x48\x8B\x05\x55\x30\x59\x00")) {
		Log("Vibration: unexpected game code, leaving stock vibration enabled");
		return;
	}

	// dmc3.exe+1FD000 / +1FD200 - 48 83 EC 38 - sub rsp,38 { actor in rcx }
	s_playerStartVibrationHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1FD000,
		(uintptr_t)&PlayerStartVibrationDetour, 0, "PlayerStartVibration");
	s_playerStopVibrationHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1FD200,
		(uintptr_t)&PlayerStopVibrationDetour, 0, "PlayerStopVibration");
	// dmc3.exe+42050 - 48 83 EC 38 - sub rsp,38
	s_nativeVibrationOutputHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x042050,
		(uintptr_t)&NativeVibrationOutputDetour, 0, "NativeVibrationOutput");
	// dmc3.exe+3121DD - E8 0E A6 01 00 - call XinputSendVibrationSignal_sub_14032C7F0
	requestHook = std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x3121DD,
		&FixMPXinputVibrationDetour, 5, "NativeVibrationRequest");
	g_FixMPXinputVibration_ReturnAddr = requestHook->GetReturnAddress();
	g_FixMPXinputVibration_CallAddr = (uintptr_t)appBaseAddr + 0x32C7F0;
	g_SubmitNativeVibration = &CrimsonVibration::SubmitNative;

	if (s_playerStartVibrationHook->Toggle(true) && s_playerStopVibrationHook->Toggle(true) &&
		s_nativeVibrationOutputHook->Toggle(true) && requestHook->Toggle(true)) {
		CrimsonVibration::SetActive(true);
	} else {
		reset();
		Log("Vibration: couldn't install independent timers, leaving stock vibration enabled");
	}
}

void KillWeaponMotionState(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From ManageWeaponMotionState_sub_1401F01F0:
	// dmc3.exe+1F0277 - 88 8B C3 39 00 00 - mov [rbx+000039C3],cl { Update Weapon Motion State 3 (+0x39C3) Makes Swords go to hand }
	static std::unique_ptr<Utility::Detour_t> killWeaponMotionStateHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1F0277, &KillWeaponMotionStateDetour, 6);
	g_KillWeaponMotionState_ReturnAddr = killWeaponMotionStateHook->GetReturnAddress();
	g_KillWeaponMotionStateCheckCall = &CheckIfInAirTauntRose;  // Uncomment if calling C++ functions
	killWeaponMotionStateHook->Toggle(enable);

	// weaponEffect (top bits of the same motion value) turns on the weapon trails and Cerberus' glow (PlayVFX 2, 0xBF),
	// which the Ecstasy swing shouldn't show.
	// dmc3.exe+1F027D - 88 83 103A0000 - mov [rbx+00003A10],al { weaponEffect }
	static std::unique_ptr<Utility::Detour_t> killWeaponMotionEffectHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1F027D, &KillWeaponMotionEffectDetour, 6);
	g_KillWeaponMotionEffect_ReturnAddr = killWeaponMotionEffectHook->GetReturnAddress();
	g_KillWeaponMotionEffectCheckCall = &CheckIfInEcstasySwing;
	killWeaponMotionEffectHook->Toggle(enable);

	run = enable;
}
	
void AirTauntRoseSwingDetours(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From ExecuteCerberusSwingMove_sub_140206F70:
	// dmc3.exe+2070B6 - F3 0F 10 90 CC 03 00 00 - movss xmm2,[rax+000003CC] { x inertia mult }
	// dmc3.exe+2070BE - F3 0F 10 88 C8 03 00 00 - movss xmm1,[rax+000003C8] { x inertia }
	// dmc3.exe+2070C6 - E8 85 5F FF FF - call ApplyNewXInertiaCPl_sub_1401FD050
	static std::unique_ptr<Utility::Detour_t> swingRoseAirTauntInertiaAndSpawnShlHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2070B6, &SwingRoseAirTauntInertiaAndSpawnShlDetour, 21);
	g_SwingRoseAirTauntInertiaAndSpawnShl_ReturnAddr = swingRoseAirTauntInertiaAndSpawnShlHook->GetReturnAddress();
	g_SwingRoseAirTauntInertiaAndSpawnShlCheckCall = &CheckIfInAirTauntRose;  
	g_SwingRoseAirTauntInertiaAndSpawnShl_ActiveModelIndexCall = (uintptr_t)appBaseAddr + 0x1FAA50; // CPlayer::GetActiveModelIndex
	g_SwingRoseAirTauntInertiaAndSpawnShl_ShlSpawnCall = (uintptr_t)appBaseAddr + 0x2127F0; // CPlNevanShlSpawnType1_sub_1402127F0
	g_SwingRoseAirTauntInertiaAndSpawnShl_SpawnDelayStartCall = &StartRoseSpawnDelay;
	g_SwingRoseAirTauntInertiaAndSpawnShl_Call = (uintptr_t)appBaseAddr + 0x1FD050;
	g_SwingRoseAirTauntInertiaAndSpawnShl_StartXCall = &CrimsonGameplay::EcstasyStartX;
	swingRoseAirTauntInertiaAndSpawnShlHook->Toggle(enable);

	// From ExecuteCerberusSwingMove_sub_140206F70:
	// dmc3.exe+2070DA - F3 0F 10 98 D4 03 00 00 - movss xmm3,[rax+000003D4] { y inertia mult }
	// dmc3.exe+2070E2 - F3 0F 10 90 D0 03 00 00 - movss xmm2,[rax+000003D0] { y inertia }
	// dmc3.exe+2070EA - E8 21 60 FF FF - call ApplyNewYInertiaCPl_sub_1401FD110
	static std::unique_ptr<Utility::Detour_t> swingRoseAirTauntYInertiaHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2070DA, &SwingRoseAirTauntYInertiaDetour, 21);
	g_SwingRoseAirTauntYInertia_ReturnAddr = swingRoseAirTauntYInertiaHook->GetReturnAddress();
	g_SwingRoseAirTauntYInertia_CheckCall = &HandleEcstasyYStartup;
	g_SwingRoseAirTauntYInertia_Call = (uintptr_t)appBaseAddr + 0x1FD110;
	swingRoseAirTauntYInertiaHook->Toggle(enable);

	// From ExecuteCerberusSwingMove_sub_140206F70:
	// dmc3.exe+20702B - E8 D0 42 FF FF - call TriggerCPlayerGravity_sub_1401FB300
	static std::unique_ptr<Utility::Detour_t> ecstasyGravityHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x20702B, &EcstasyGravityDetour, 5);
	g_EcstasyGravity_ReturnAddr = ecstasyGravityHook->GetReturnAddress();
	g_EcstasyGravity_Call = (uintptr_t)appBaseAddr + 0x1FB300;
	g_EcstasyGravity_UpdateCall = &CrimsonGameplay::EcstasyGravityUpdate;
	ecstasyGravityHook->Toggle(enable);

	// From ExecuteCerberusSwingMove_sub_140206F70:
	// dmc3.exe+206FF3 - E8 A8 8D FD FF - call CPlFallTransition_sub_1401DFDA0
	static std::unique_ptr<Utility::Detour_t> ecstasyFallTransitionHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x206FF3, &EcstasyFallTransitionDetour, 5);
	g_EcstasyFall_ReturnAddr = ecstasyFallTransitionHook->GetReturnAddress();
	g_EcstasyFall_Call = (uintptr_t)appBaseAddr + 0x1DFDA0;
	g_EcstasyFall_PrepareCall = &CrimsonGameplay::PrepareEcstasyFallTransition;
	ecstasyFallTransitionHook->Toggle(enable);

	// From CPl000Shl10eNevanShlSetSpawn_sub_1401D6520:
	// dmc3.exe+1D666C - 88 88 3C 04 00 00 - mov [rax+0000043C],cl
	static std::unique_ptr<Utility::Detour_t> nevanShlMarkRoseModeHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D666C, &NevanShlMarkRoseModeDetour, 6);
	g_NevanShlMarkRoseMode_ReturnAddr = nevanShlMarkRoseModeHook->GetReturnAddress();
	g_NevanShlMarkRoseMode_CheckCall = &CheckIfShouldMarkRoseShl;
	nevanShlMarkRoseModeHook->Toggle(enable);

	// From CPl000Shl10eNevanShlSetTrajectory_sub_1401D6E70:
	// dmc3.exe+1D6E80 - 48 89 44 24 30 - mov [rsp+30],rax
	static std::unique_ptr<Utility::Detour_t> nevanShlSetToTravelHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D6E80, &NevanShlSetToTravelDetour, 5);
	g_NevanShlSetToTravel_ReturnAddr = nevanShlSetToTravelHook->GetReturnAddress();
	nevanShlSetToTravelHook->Toggle(enable);

	// From CPl000Shl10eNevanShlSetInitialPos_sub_1401D66A0:
	// dmc3.exe+1D66A0 - 48 89 5C 24 08 - mov [rsp+08],rbx
	static std::unique_ptr<Utility::Detour_t> nevanRoseShlBoneOverrideHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D66A0, &NevanRoseShlBoneOverrideDetour, 5);
	g_NevanRoseShlBoneOverride_ReturnAddr = nevanRoseShlBoneOverrideHook->GetReturnAddress();
	nevanRoseShlBoneOverrideHook->Toggle(enable);

	// From CPl000Shl10eNevanShlSetInitialPos_sub_1401D66A0:
	// dmc3.exe+1D67C5 - F3 0F 11 4E 04 - movss [rsi+04],xmm1 { final spawn Y }
	static std::unique_ptr<Utility::Detour_t> nevanRoseShlBoneOverrideYHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D67C5, &NevanRoseShlBoneOverrideYDetour, 5);
	g_NevanRoseShlBoneOverrideY_ReturnAddr = nevanRoseShlBoneOverrideYHook->GetReturnAddress();
	nevanRoseShlBoneOverrideYHook->Toggle(enable);

	// From CPl000Shl10eNevanShlUpdate_sub_1401D6C00:
	// dmc3.exe+1D6C28 - FF 90 E8 00 00 00 - call qword ptr [rax+000000E8]{ NevanShlTravelFX }
	static std::unique_ptr<Utility::Detour_t> killNevanRoseShlFX1Hook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D6C28, &KillNevanRoseShlFX1Detour, 6);
	g_KillNevanRoseShlFX1_ReturnAddr = killNevanRoseShlFX1Hook->GetReturnAddress();
	killNevanRoseShlFX1Hook->Toggle(enable);

	// From CPl000Shl10eNevanShlTravel_sub_1401D6C40:
	// dmc3.exe+1D6DFC - E8 2F 2B 16 00 - call dmc3.PlaySFXWithPos_ByType_sub_140339930
	static std::unique_ptr<Utility::Detour_t> killNevanRoseShlFX2Hook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D6DFC, &KillNevanRoseShlFX2Detour, 5);
	g_KillNevanRoseShlFX2_ReturnAddr = killNevanRoseShlFX2Hook->GetReturnAddress();
	g_KillNevanRoseShlFX2_SFXCall = (uintptr_t)appBaseAddr + 0x339930;
	g_NevanRoseShl_ScaleTravelVelocityCall = &CrimsonGameplay::ScaleEcstasyRoseTravelVelocity;
	killNevanRoseShlFX2Hook->Toggle(enable);

	// From CPl000Shl10eNevanShlTravel_sub_1401D6C40:
	// dmc3.exe+1D6D74 - 80 BF 39 04 00 00 00 - cmp byte ptr [rdi+00000439],00 { 0 }
	static std::unique_ptr<Utility::Detour_t> killNevanRoseShlEnemyTrackingHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D6D74, &KillNevanRoseShlEnemyTrackingDetour, 7);
	g_KillNevanRoseShlEnemyTracking_ReturnAddr = killNevanRoseShlEnemyTrackingHook->GetReturnAddress();
	g_KillNevanRoseShlEnemyTracking_JumpAddr = (uintptr_t)appBaseAddr + 0x1D6DAB;
	killNevanRoseShlEnemyTrackingHook->Toggle(enable);

	// From CPl000Shl10eNevanShlUpdate_sub_1401D6C00:
	// dmc3.exe+1D6C06 - 0F B6 51 08 - movzx edx,byte ptr [rcx+08]
	// dmc3.exe+1D6C0A - 48 8B D9 - mov rbx,rcx
	static std::unique_ptr<Utility::Detour_t> fireNevanRoseShlVFXHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D6C06, &FireNevanRoseShlVFXDetour, 7);
	g_FireNevanRoseShlVFX_ReturnAddr = fireNevanRoseShlVFXHook->GetReturnAddress();
	g_NevanRoseShl_RoseEfkVFXCall = &PlayEcstasyRoseVFX;
	fireNevanRoseShlVFXHook->Toggle(enable);

	// From CPl000Shl10eNevanShlPreTrajectory_sub_1401D69C0:
	// dmc3.exe+1D6ABE - E8 4D FD FF FF - call dmc3.CPl000Shl10eNevanShlDestroyFX_sub_1401D6810
	static std::unique_ptr<Utility::Detour_t> fireNevanRoseShlDestroyFXHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D6ABE, &FireNevanRoseShlDestroyFXDetour, 5);
	g_FireNevanRoseShlDestroyFX_ReturnAddr = fireNevanRoseShlDestroyFXHook->GetReturnAddress();
	g_FireNevanRoseShlDestroyFX_OgCall = (uintptr_t)appBaseAddr + 0x1D6810;
	g_NevanRoseShl_RoseEfkHitFXCall = &PlayEcstasyRoseHitFX;
	fireNevanRoseShlDestroyFXHook->Toggle(enable);

	// From CPl000Shl10eNevanShlTravelUpdate_sub_1401D6450:
	// dmc3.exe+1D647A - E8 91 03 00 00 - call dmc3.CPl000Shl10eNevanShlDestroyFX_sub_1401D6810
	static std::unique_ptr<Utility::Detour_t> nevanRoseShlExpireFXHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D647A, &NevanRoseShlExpireFXDetour, 5);
	g_NevanRoseShlExpireFX_ReturnAddr = nevanRoseShlExpireFXHook->GetReturnAddress();
	g_NevanRoseShlExpireFX_HitFXCall = &PlayEcstasyRoseHitFX;
	nevanRoseShlExpireFXHook->Toggle(enable);

	run = enable;
}

void MaxNevanShlDistance(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CPl000Shl10eNevanShlPreTrajectory_sub_1401D69C0:
	// dmc3.exe+1D6AB2 - 0F 2F 05 5F F6 2E 00 - comiss xmm0,[dmc3.exe+4C6118] { (600.00) }
	static std::unique_ptr<Utility::Detour_t> maxNevanShlDistanceHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D6AB2, &MaxNevanShlDistanceDetour, 7);
	g_MaxNevanShlDistance_ReturnAddr = maxNevanShlDistanceHook->GetReturnAddress();
	g_MaxNevanShlDistance_OgDistanceAddr = (uintptr_t)appBaseAddr + 0x4C6118;
	g_MaxNevanShlDistanceCheckCall = &CheckIfInAirTauntRose; // TODO: Change this later to check "IncreaseMaxNevanBatsRange" setting
	maxNevanShlDistanceHook->Toggle(enable);

	run = enable;
}


void FixNevanShlPlayerSpawn(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CPl000Shl10eNevanShlSetInitialPos_sub_1401D66A0:
	// dmc3.exe+1D670A - 48 8B 7C C8 18 - mov rdi,[rax+rcx*8+18] { load player 1 actor for initialPos }
	static std::unique_ptr<Utility::Detour_t> fixNevanShlPlayerSpawnHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D670A, &FixNevanShlPlayerSpawnDetour1, 5);
	g_FixNevanShlPlayerSpawn_ReturnAddr1 = fixNevanShlPlayerSpawnHook1->GetReturnAddress();
	fixNevanShlPlayerSpawnHook1->Toggle(enable);

	// From CPl000Shl10eNevanShlTravel_sub_1401D6C40:
	// dmc3.exe+1D6C89 - 48 8B 5C D0 18 - mov rbx,[rax+rdx*8+18] { load player 1 actor for travelPos }
	static std::unique_ptr<Utility::Detour_t> fixNevanShlPlayerSpawnHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D6C89, &FixNevanShlPlayerSpawnDetour2, 5);
	g_FixNevanShlPlayerSpawn_ReturnAddr2 = fixNevanShlPlayerSpawnHook2->GetReturnAddress();
	fixNevanShlPlayerSpawnHook2->Toggle(enable);

	run = enable;
}

void ScreenShakeDetours(bool enable) {
	// We use this detour to prevent screen shake from occurring during specific moves, like Ecstasy (Air Taunt Rose Throw).
	// We can also this to create a fancier ScreenShake in the future.
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From ManageWeaponMotionState_sub_1401F01F0:
	// dmc3.exe+1F02F1 - E8 7A 56 13 00 - call dmc3.WeaponScreenShake_sub_140325970
	static std::unique_ptr<Utility::Detour_t> screenShakeDetoursHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1F02F1, &ScreenShakeDetoursDetour, 5);
	g_ScreenShakeDetours_ReturnAddr = screenShakeDetoursHook->GetReturnAddress();
	g_ScreenShakeDetoursCheckCall = &ScreenShakeCheck; 
	g_ScreenShakeDetours_ScreenShakeCallAddr = (uintptr_t)appBaseAddr + 0x325970; // WeaponScreenShake_sub_140325970
	if (!screenShakeDetoursHook->Toggle(enable) && enable) {
		Log("Splitscreen: couldn't hook weapon screen shake");
	}

	run = enable;
}

void ToggleAllDetours(bool enable) {
	CheckScreenBreak(enable);
	CheckMissionResultScreen(enable);
	CheckMissionResultBPScreen(enable);
	NoAirLunarPhaseLift(enable);
	CheckTotalResultsScreen(enable);
	ChargeMechanicsCPlayer(enable);
	CItemOrbPickupAllPlayers(enable);
	MultiplayerGameOver(enable);
	MultiplayerLift(enable);
	SummonedSwordsFormationShortcuts(activeCrimsonGameplay.Gameplay.Vergil.swordFormationsShortcut >= 
		SWORDFORMATIONSHORTCUT::ON);
	StormSwordsDownedEnemyFix(activeCrimsonGameplay.Gameplay.Vergil.stormSwordsDownedEnemyFix);
	FixMPXinputVibration(enable);
	KillWeaponMotionState(enable);
	AirTauntRoseSwingDetours(enable);
	MaxNevanShlDistance(enable);
	FixNevanShlPlayerSpawn(enable);
	ScreenShakeDetours(enable);
}




}	