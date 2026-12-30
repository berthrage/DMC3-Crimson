#include "../ThirdParty/glm/glm.hpp"
#include <algorithm>
#include <cmath>
#include <stdio.h>
#include "Utility/Detour.hpp"
#include <intrin.h>
#include <string>
#include <unordered_map>
#include "CrimsonUtil.hpp"
#include "DMC3Input.hpp"
#include "Global.hpp"

#include "Core/Macros.h"
#include "Config.hpp"
#include <iostream>
#include "CrimsonPatches.hpp"
#include "CrimsonLDK.hpp"
#include "Actor.hpp"
#include "CrimsonHighFPSFixes.hpp"
#include "CrimsonMenuAnimation.hpp"
#include "CrimsonButtonPrompts.hpp"

namespace CrimsonHighFPSFixes {

extern "C" {
	// FixSecretMissionTimerFPS
// 	std::uint64_t g_FixSecretMissionTimerFPS_ReturnAddr;
// 	void FixSecretMissionTimerFPSDetour();
// 	std::uint64_t g_FixSecretMissionTimerFPS_ReturnAddr2;
// 	void FixSecretMissionTimerFPSDetour2();

	// FixBlendingEffects -- Fixes the Speed which some Blending Effects play out.
	std::uint64_t g_FixBlendingEffects_Mist_ReturnAddr1;
	std::uint64_t g_FixBlendingEffects_Mist_ReturnAddr2;
	std::uint64_t g_FixBlendingEffects_Mist_ReturnAddr3;
	std::uint64_t g_MistBlendingEffect_SpdAddr1;
	std::uint64_t g_MistBlendingEffect_SpdAddr2;
	void FixBlendingEffect_Mist_Detour1();
	void FixBlendingEffect_Mist_Detour2();
	void FixBlendingEffect_Mist_Detour3();

	std::uint64_t g_FixBlendingEffects_Warp_ReturnAddr1;
	std::uint64_t g_FixBlendingEffects_Warp_ReturnAddr2;
	void FixBlendingEffect_Warp_Detour1();
	void FixBlendingEffect_Warp_Detour2();


	// FixClothPhysics -- Fixes Cloth Physics stiffening up at higher fps.
	void FixClothPhysicsDetour1();
	void FixClothPhysicsDetour2();
	void FixClothPhysicsDetour3();
	void FixClothPhysicsDetour4();
	void FixClothPhysicsDetour5();
	void FixClothPhysicsDetour6();
	void FixClothPhysicsDetour7();
	void FixClothPhysicsDetour8();
	void FixClothPhysicsDetour9();
	void FixClothPhysicsDetour10();
	void FixClothPhysicsDetour11();
	void FixClothPhysicsDetour12();
	void FixClothPhysicsDetour13();
	void FixClothPhysicsDetour14();
	void FixClothPhysicsDetour15();
	
	std::uint64_t g_FixClothPhysics_ReturnAddr1;
	std::uint64_t g_FixClothPhysics_ReturnAddr2;
	std::uint64_t g_FixClothPhysics_ReturnAddr3;
	std::uint64_t g_FixClothPhysics_ReturnAddr4;
	std::uint64_t g_FixClothPhysics_ReturnAddr5;
	std::uint64_t g_FixClothPhysics_ReturnAddr6;
	std::uint64_t g_FixClothPhysics_ReturnAddr7;
	std::uint64_t g_FixClothPhysics_ReturnAddr8;
	std::uint64_t g_FixClothPhysics_ReturnAddr9;
	std::uint64_t g_FixClothPhysics_ReturnAddr10;
	std::uint64_t g_FixClothPhysics_ReturnAddr11;
	std::uint64_t g_FixClothPhysics_ReturnAddr12;
	std::uint64_t g_FixClothPhysics_ReturnAddr13;
	std::uint64_t g_FixClothPhysics_ReturnAddr14;
	std::uint64_t g_FixClothPhysics_ReturnAddr15;

	std::uint64_t g_FixClothPhysics_Detour11_FloatConstAddr;
	std::uint64_t g_FixClothPhysics_RigidnessDanteCoatCall;

	// Flag read by Detour11 to conditionally skip velocity computation
	uint32_t g_ClothPhysicsEnhancementEnabled = 1;

	// FixBossCam
	void FixBossCamLookAtDetour(); // Fixes BossCam FollowUp Speed.
	std::uint64_t g_FixBossCamLookAt_ReturnAddr;

	void FixBossCamRefocusDetour1(); 
	std::uint64_t g_FixBossCamRefocus_ReturnAddr1;
	void VergilBossCamRiseDetour();
	std::uint64_t g_VergilBossCamRise_ReturnAddr;
	void VergilBossCamLowerDetour();
	std::uint64_t g_VergilBossCamLower_ReturnAddr;
	void BossCamFOVCountdownDetour();
	std::uint64_t g_BossCamFOVCountdown_ReturnAddr;
	void BossCamFOV60WidenDetour();
	void BossCamFOV60NarrowDetour();
	void BossCamFOV70WidenDetour();
	void BossCamFOV70NarrowDetour();
	void BossCamFOV80WidenDetour();
	void BossCamFOV80NarrowDetour();
	std::uint64_t g_BossCamFOVRamp_ReturnAddrs[6];

	void BossCamFOVDetour();
	std::uint64_t g_BossCamFOV_ReturnAddr;
	std::uint64_t g_BossCamFOV_ConstAddr;
	std::uint64_t g_BossCamFOV_DivisorAddr;

	void BossCamCustomPositioningDetour();
	std::uint64_t g_BossCamCustomPositioning_ReturnAddr;
	bool* g_isMPCamActiveAddr = nullptr;

	// FixLockOnCamRelease -- Fixes the camera staying on the lock-on framing after releasing lock-on.
	void FixLockOnCamReleaseDetour1();
	void FixLockOnCamReleaseDetour2();
	void FixLockOnCamReleaseDetour3();
	std::uint64_t g_FixLockOnCamRelease_ReturnAddr1;
	std::uint64_t g_FixLockOnCamRelease_ReturnAddr2;
	std::uint64_t g_FixLockOnCamRelease_ReturnAddr3;

	// CameraFollowUpSteps -- runs the orbit easing once per splitscreen view, see CameraFollowUpFixes.
	void CameraFollowUpEyeDetour();
	void CameraFollowUpLookAtDetour();
	std::uint64_t g_CameraFollowUpEye_ReturnAddr;
	std::uint64_t g_CameraFollowUpLookAt_ReturnAddr;

	// CameraRecenterStep -- keeps the camera reset swing the same length at any frame rate.
	void CameraRecenterStepDetour();
	std::uint64_t g_CameraRecenterStep_ReturnAddr;

	// FixStaggerGravityInertia -- Fixes Y inertia behaving weirdly when you get Staggered.
	void FixStaggerGravityDetour();
	std::uint64_t g_FixStaggerGravity_ReturnAddr;

	// FixCStageSetGateSpawn -- Fixes Mirror Gates taking way too long to fade in.
	void FixCStageSetGateSpawnDetour1();
	void FixCStageSetGateSpawnDetour2();
	void FixCStageSetGateSpawnDetour3();
	void FixCStageSetGateSpawnDetour4();
	std::uint64_t g_FixCStageSetGateSpawn_ReturnAddr1;
	std::uint64_t g_FixCStageSetGateSpawn_ReturnAddr2;
	std::uint64_t g_FixCStageSetGateSpawn_ReturnAddr3;
	std::uint64_t g_FixCStageSetGateSpawn_ReturnAddr4;

	// FixEnemyAttackCooldowns
	std::uint64_t g_FixEnemyAttackCooldowns_ReturnAddr1;
	std::uint64_t g_FixEnemyAttackCooldowns_ReturnAddr2;
	void FixEnemyAttackCooldownsDetour1();
	void FixEnemyAttackCooldownsDetour2();

	// FixEnemyBrainTimers -- Enemy AI gauges and waits that tick once per frame (DT gauge, zone gauge, action wait).
	std::uint64_t g_FixEnemyZoneGauge_ReturnAddr;
	std::uint64_t g_FixEnemyDTGauge_ReturnAddr;
	std::uint64_t g_FixEnemyActionWait_ReturnAddr;
	std::uint64_t g_FixEnemyActionSlide_ReturnAddr;
	std::uint64_t g_EnemySpeedChannelAddr;
	void FixEnemyZoneGaugeDetour();
	void FixEnemyDTGaugeDetour();
	void FixEnemyActionWaitDetour();
	void FixEnemyActionSlideDetour();

	// FixBloodgoyleStormFormTime
	std::uint64_t g_FixBloodgoyleStormFormTime_ReturnAddr;
	void FixBloodgoyleStormFormTimeDetour();

	// FixCStaffRollCredits
	std::uint64_t g_CStaffRollCreditsFix_ReturnAddr1;
	std::uint64_t g_CStaffRollCreditsFix_ReturnAddr2;
	void CStaffRollCreditsFixDetour1();
	void CStaffRollCreditsFixDetour2();

	// FixCStageSetSeal
	std::uint64_t g_FixCStageSetSeal_ReturnAddr1;
	std::uint64_t g_FixCStageSetSeal_ReturnAddr2;
	std::uint64_t g_FixCStageSetSeal_ReturnAddr3;
	void FixCStageSetSealDetour1();
	void FixCStageSetSealDetour2();
	void FixCStageSetSealDetour3();
	std::uint64_t g_FixCStageSetSeal_ReturnAddr4;
	void FixCStageSetSealDetour4();
	void* g_FixCStageSetSeal_FadeStepCall;

	// FixSummonedSwordsInitialTravel
	std::uint64_t g_FixSummonedSwordsInitialTravel_ReturnAddr;
	std::uint64_t g_FixSummonedSwordsInitialTravel_ReturnAddr2;
	std::uint64_t g_FixSummonedSwordsInitialTravel_ReturnAddr3;
	void FixSummonedSwordsInitialTravelDetour();
	void FixSummonedSwordsInitialTravelDetour2();
	void FixSummonedSwordsInitialTravelDetour3();

	// FixSecretMissionTimerFPS
	std::uint64_t g_FixSecretMissionTimerFPS_ReturnAddr;
	void FixSecretMissionTimerFPSDetour();
	std::uint64_t g_FixSecretMissionTimerFPS_ReturnAddr2;
	void FixSecretMissionTimerFPSDetour2();

	// FixWpNunchakuCerberusCollisions
	std::uint64_t g_FixWpNunchakuCerberusCollisions_ReturnAddr;
	void FixWpNunchakuCerberusCollisionsDetour();

	// FixGunShotCollisionTicks
	std::uint64_t g_FixShotgunShlCollision_ReturnAddr1;
	std::uint64_t g_FixShotgunShlCollision_ReturnAddr2;
	std::uint64_t g_FixGunShlCollision_ReturnAddr1;
	std::uint64_t g_FixGunShlCollision_ReturnAddr2;
	void FixShotgunShlCollisionDetour1();
	void FixShotgunShlCollisionDetour2();
	void FixGunShlCollisionDetour1();
	void FixGunShlCollisionDetour2();

	// FixHomingProjectiles
	std::uint64_t g_FixKalinaHystericAccel_ReturnAddr;
	std::uint64_t g_FixSteerTurnScale_ReturnAddr;
	void FixKalinaHystericAccelDetour();
	void FixSteerTurnScaleDetour();

	// FixSpiralRicochetRetrigger
	std::uint64_t g_FixSpiralRicochetRetrigger_ReturnAddr;
	void FixSpiralRicochetRetriggerDetour();

	// FixBlisteringSwordsSpread
	std::uint64_t g_FixBlisteringSwordsSpread_ReturnAddr1;
	std::uint64_t g_FixBlisteringSwordsSpread_ReturnAddr2;
	void FixBlisteringSwordsSpreadDetour1();
	void FixBlisteringSwordsSpreadDetour2();

	// FixRoundTripHighFPS
	std::uint64_t g_FixRoundTripHitDelay_ReturnAddr1;
	std::uint64_t g_FixRoundTripHitDelay_ReturnAddr2;
	std::uint64_t g_FixRoundTripVertical_ReturnAddr1;
	std::uint64_t g_FixRoundTripVertical_ReturnAddr2;
	void FixRoundTripHitDelayDetour1();
	void FixRoundTripHitDelayDetour2();
	void FixRoundTripVerticalDetour1();
	void FixRoundTripVerticalDetour2();

	// FixCStageSetHang2Physics -- Chained metal balls: per tick damping, resting pull, gravity and hit impulse.
	std::uint64_t g_FixCStageSetHang2_Damping_ReturnAddr;
	std::uint64_t g_FixCStageSetHang2_Settle_ReturnAddr;
	std::uint64_t g_FixCStageSetHang2_Gravity_ReturnAddr;
	std::uint64_t g_FixCStageSetHang2_Lerp_ReturnAddr1;
	std::uint64_t g_FixCStageSetHang2_Lerp_ReturnAddr2;
	std::uint64_t g_FixCStageSetHang2_Hit_ReturnAddr1;
	std::uint64_t g_FixCStageSetHang2_Hit_ReturnAddr2;
	void* g_FixCStageSetHang2_FactorCall;
	void FixCStageSetHang2DampingDetour();
	void FixCStageSetHang2SettleDetour();
	void FixCStageSetHang2GravityDetour();
	void FixCStageSetHang2LerpDetour1();
	void FixCStageSetHang2LerpDetour2();
	void FixCStageSetHang2HitDetour1();
	void FixCStageSetHang2HitDetour2();

	// FixCStageSetHang1Physics -- Breakable chained balls, same per tick constants as CStageSetHang2.
	std::uint64_t g_FixCStageSetHang1_Damping_ReturnAddr;
	std::uint64_t g_FixCStageSetHang1_Settle_ReturnAddr;
	std::uint64_t g_FixCStageSetHang1_Gravity_ReturnAddr;
	std::uint64_t g_FixCStageSetHang1_Lerp_ReturnAddr1;
	std::uint64_t g_FixCStageSetHang1_Lerp_ReturnAddr2;
	std::uint64_t g_FixCStageSetHang1_Hit_ReturnAddr;
	std::uint64_t g_FixCStageSetHang1_Rise_ReturnAddr;
	void* g_FixCStageSetHang1_FactorCall;
	void FixCStageSetHang1DampingDetour();
	void FixCStageSetHang1SettleDetour();
	void FixCStageSetHang1GravityDetour();
	void FixCStageSetHang1LerpDetour1();
	void FixCStageSetHang1LerpDetour2();
	void FixCStageSetHang1HitDetour();
	void FixCStageSetHang1RiseDetour();

	// FixEffectsFPS -- Keeps the Moves VFX (PlayVFX / PlayVFX2 effects) from fading out at higher fps.
	std::uint64_t g_FixEffectUVScroll_ReturnAddr;
	void* g_FixEffectUVScroll_StepCall;
	void FixEffectUVScrollDetour();
	std::uint64_t g_FixGeneratorSpawnTimer_ReturnAddr;
	void FixGeneratorSpawnTimerDetour();
}

void BlendingEffectsSpeedFixes(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// From UpdateBlendEffect_Mist_sub_14031AE10:
	// dmc3.exe + 31AF16 - F3 0F 10 0D 8A CD 1E 00 - movss xmm1, [dmc3.exe + 507CA8] { (0.00) }
	static std::unique_ptr<Utility::Detour_t> FixMistHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x31AF16, &FixBlendingEffect_Mist_Detour1, 8);
	g_FixBlendingEffects_Mist_ReturnAddr1 = FixMistHook1->GetReturnAddress();
	g_MistBlendingEffect_SpdAddr1 = (uintptr_t)appBaseAddr + 0x507CA8;
	FixMistHook1->Toggle(enable);

	// dmc3.exe+31AF0E - F3 0F 59 05 96 CD 1E 00   - mulss xmm0,[dmc3.exe+507CAC] { (0.00) }
	static std::unique_ptr<Utility::Detour_t> FixMistHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x31AF0E, &FixBlendingEffect_Mist_Detour2, 8);
	g_FixBlendingEffects_Mist_ReturnAddr2 = FixMistHook2->GetReturnAddress();
	g_MistBlendingEffect_SpdAddr2 = (uintptr_t)appBaseAddr + 0x507CAC;
	FixMistHook2->Toggle(enable);

	// dmc3.exe+31AF1E - F3 0F 59 35 86 CD 1E 00   - mulss xmm6,[dmc3.exe+507CAC] { (0.00) }
	static std::unique_ptr<Utility::Detour_t> FixMistHook3 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x31AF1E, &FixBlendingEffect_Mist_Detour3, 8);
	g_FixBlendingEffects_Mist_ReturnAddr3 = FixMistHook3->GetReturnAddress();
	FixMistHook3->Toggle(enable);

	// From UpdateBlendEffect_Warp_sub_14031A830:
	// dmc3.exe+31A85A - 8B 46 20              - mov eax,[rsi+20]
	// dmc3.exe+31A85D - 8B D3                 - mov edx,ebx
	static std::unique_ptr<Utility::Detour_t> FixWarpHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x31A85A, &FixBlendingEffect_Warp_Detour1, 5);
	g_FixBlendingEffects_Warp_ReturnAddr1 = FixWarpHook1->GetReturnAddress();
	FixWarpHook1->Toggle(enable);

	// From UpdateBlendEffect_Warp_sub_14031A830:
	// dmc3.exe+31A862 - 8B 46 24              - mov eax,[rsi+24]
	// dmc3.exe+31A865 - 01 46 74              - add [rsi+74],eax
	static std::unique_ptr<Utility::Detour_t> FixWarpHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x31A862, &FixBlendingEffect_Warp_Detour2, 6);
	g_FixBlendingEffects_Warp_ReturnAddr2 = FixWarpHook2->GetReturnAddress();
	FixWarpHook2->Toggle(enable);

	run = enable;
}

// Model effects scroll their textures by whole units (4096 per tile): (int)(units * speed) in
// CEffect_TickAnim_sub_1402E4970, then scaled by the same speed again inside the CDraw call. Both
// round toward zero, so the scroll slows down quadratically and stops outright at high fps.
// The fraction is carried per effect and the speed is only applied once.
static void EffectUVScrollStep(byte8* effect, uint32 mesh, uint32 group) {
	static std::unordered_map<byte8*, std::pair<float, float>> s_remainders;

	if (s_remainders.size() > 512) {
		s_remainders.clear();
	}

	auto data = *reinterpret_cast<byte8**>(effect + 0xF0);
	auto speed = *reinterpret_cast<float*>(effect + 0x14);
	auto& remainder = s_remainders[effect];

	remainder.first += (float)data[0x1EE] * speed;
	remainder.second += (float)data[0x1EF] * speed;
	int scrollU = (int)remainder.first;
	int scrollV = (int)remainder.second;
	remainder.first -= (float)scrollU;
	remainder.second -= (float)scrollV;

	// CDraw internal +0x240 holds the effect speed the add-UV call multiplies by.
	auto drawSpeed = reinterpret_cast<float*>(effect + 0x3C0);
	auto savedSpeed = *drawSpeed;
	*drawSpeed = 1.0f;

	using AddUVOffset_t = void(__fastcall*)(void* draw, uint32 mesh, uint32 group, int scrollU, int scrollV);
	auto draw = effect + 0x100;
	reinterpret_cast<AddUVOffset_t*>(*reinterpret_cast<byte8**>(draw))[0xA8 / sizeof(void*)](draw, mesh, group, scrollU, scrollV);

	*drawSpeed = savedSpeed;
}

void EffectsSpeedFixes(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	g_FixEffectUVScroll_StepCall = &EffectUVScrollStep;

	// From CEffect_TickAnim_sub_1402E4970:
	// dmc3.exe+2E4B2E - F3 0F 59 47 14       - mulss xmm0,[rdi+14]
	// dmc3.exe+2E4B4A - 41 FF 93 A8 000000   - call qword ptr [r11+000000A8] { CDraw add UV offset }
	static std::unique_ptr<Utility::Detour_t> FixEffectUVScrollHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2E4B2E, &FixEffectUVScrollDetour, 35);
	g_FixEffectUVScroll_ReturnAddr = FixEffectUVScrollHook->GetReturnAddress();
	FixEffectUVScrollHook->Toggle(enable);

	// From CGenerator_Tick_sub_1402EBDC0:
	// dmc3.exe+2EC1DC - F3 0F 11 87 0C 01 00 00 - movss [rdi+0000010C],xmm0 { spawn timer reset }
	static std::unique_ptr<Utility::Detour_t> FixGeneratorSpawnTimerHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2EC1DC, &FixGeneratorSpawnTimerDetour, 8);
	g_FixGeneratorSpawnTimer_ReturnAddr = FixGeneratorSpawnTimerHook->GetReturnAddress();
	FixGeneratorSpawnTimerHook->Toggle(enable);

	// From SpriteAnimStep_sub_1403228F0:
	// dmc3.exe+322943 - F3 0F 5C 01 - subss xmm0,[rcx] { next frame length = duration - overshoot, should be + (overshoot is <= 0) }
	static byte8* spriteAnimAddr = appBaseAddr + 0x322943;
	static bool spriteAnimSaved = false;
	if (!spriteAnimSaved) {
		backupHelper.Save(spriteAnimAddr, 4);
		spriteAnimSaved = true;
	}
	if (enable) {
		Write<byte8>(spriteAnimAddr + 2, 0x58); // subss -> addss
	} else {
		backupHelper.Restore(spriteAnimAddr);
	}

	run = enable;
}

void ClothPhysicsFixes(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// All detours from ClothPhysicsUpdate_sub_1402C9450:

	// dmc3.exe+2C9CDB - F3 45 0F 59 C1         - mulss xmm8,xmm9 -- try7 - 4
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C9CDB, &FixClothPhysicsDetour1, 5);
	g_FixClothPhysics_ReturnAddr1 = ClothPhysicsHook1->GetReturnAddress();
	ClothPhysicsHook1->Toggle(enable);

	// dmc3.exe+2C9572 - F3 0F 59 96 58 02 00 00   - mulss xmm2,[rsi+00000258] { wind simulation } -- try7 - 8
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C9572, &FixClothPhysicsDetour2, 8);
	g_FixClothPhysics_ReturnAddr2 = ClothPhysicsHook2->GetReturnAddress();
	ClothPhysicsHook2->Toggle(enable);

	// dmc3.exe+2C96FA - F3 0F 5C C3              - subss xmm0,xmm3 { very important, cloth deformation update } -- try7 - 14
	// dmc3.exe+2C96FE - 4C 89 A4 24 50 02 00 00  - mov [rsp+00000250],r12
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook3 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C96FA, &FixClothPhysicsDetour3, 12);
	g_FixClothPhysics_ReturnAddr3 = ClothPhysicsHook3->GetReturnAddress();
	ClothPhysicsHook3->Toggle(enable);

	// dmc3.exe+2C9985 - F3 41 0F10 8E A4000000  - movss xmm1,[r14+000000A4] -- try7 - 19
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook4 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C98A2, &FixClothPhysicsDetour4, 8);
	g_FixClothPhysics_ReturnAddr4 = ClothPhysicsHook4->GetReturnAddress();
	ClothPhysicsHook4->Toggle(enable);

	// dmc3.exe+2C9993 - F3 41 0F 10 86 A8 00 00 00  - movss xmm0,[r14+000000A8] -- try7 - 20
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook5 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C9993, &FixClothPhysicsDetour5, 9);
	g_FixClothPhysics_ReturnAddr5 = ClothPhysicsHook5->GetReturnAddress();
	ClothPhysicsHook5->Toggle(enable);

	// dmc3.exe+2C99D2 - F3 0F 10 4D 80         - movss xmm1,[rbp-80] { another wind simulation block 2 } -- try7 - 23
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook6 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C99D2, &FixClothPhysicsDetour6, 5);
	g_FixClothPhysics_ReturnAddr6 = ClothPhysicsHook6->GetReturnAddress();
	ClothPhysicsHook6->Toggle(enable);

	// dmc3.exe+2C99DB - F3 0F 10 45 88         - movss xmm0,[rbp-78] -- try7 - 24
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook7 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C99DB, &FixClothPhysicsDetour7, 5);
	g_FixClothPhysics_ReturnAddr7 = ClothPhysicsHook7->GetReturnAddress();
	ClothPhysicsHook7->Toggle(enable);

	// dmc3.exe+2C99E4 - F3 0F 10 55 84         - movss xmm2,[rbp-7C] -- try7 - 25
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook8 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C99E4, &FixClothPhysicsDetour8, 5);
	g_FixClothPhysics_ReturnAddr8 = ClothPhysicsHook8->GetReturnAddress();
	ClothPhysicsHook8->Toggle(enable);

	// dmc3.exe+2C99F1 - F3 0F 11 4D 00         - movss [rbp+00],xmm1 -- try7 - 26
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook9 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C99F1, &FixClothPhysicsDetour9, 5);
	g_FixClothPhysics_ReturnAddr9 = ClothPhysicsHook9->GetReturnAddress();
	ClothPhysicsHook9->Toggle(enable);

	// dmc3.exe+2C9A09 - F3 0F 11 4D F0         - movss [rbp-10],xmm1 -- try7 - 28
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook10 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C9A09, &FixClothPhysicsDetour10, 5);
	g_FixClothPhysics_ReturnAddr10 = ClothPhysicsHook10->GetReturnAddress();
	ClothPhysicsHook10->Toggle(enable);

	// dmc3.exe+2C9A52 - F3 44 0F 59 0D E5 C4 1F 00  - mulss xmm9,[dmc3.exe+4C5F40] { (10.00) } -- try7 - 32
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook11 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C9A52, &FixClothPhysicsDetour11, 9);
	g_FixClothPhysics_ReturnAddr11 = ClothPhysicsHook11->GetReturnAddress();
	g_FixClothPhysics_Detour11_FloatConstAddr = (uintptr_t)appBaseAddr + 0x4C5F40;
	ClothPhysicsHook11->Toggle(enable);

	run = enable;
}

void ClothPhysicsEnhancementFixes(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// dmc3.exe+2C9ADA - F3 41 0F 58 F2         - addss xmm6,xmm10 { Cloth relaxation 1 } -- try7 - 35
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook12 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2C9ADA, &FixClothPhysicsDetour12, 5);
	g_FixClothPhysics_ReturnAddr12 = ClothPhysicsHook12->GetReturnAddress();
	ClothPhysicsHook12->Toggle(enable);

	// dmc3.exe+2C9AE5 - F3 41 0F 58 FB         - addss xmm7,xmm11 { cloth relaxation 2 } -- try7 - 36
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook13 =
		std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x2C9AE5, &FixClothPhysicsDetour13, 5);
	g_FixClothPhysics_ReturnAddr13 = ClothPhysicsHook13->GetReturnAddress();
	ClothPhysicsHook13->Toggle(false);

	// dmc3.exe+2C9AF9 - F3 45 0F 58 C4         - addss xmm8,xmm12 { cloth relaxation 3 } -- try7 - 37
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook14 =
		std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x2C9AF9, &FixClothPhysicsDetour14, 5);
	g_FixClothPhysics_ReturnAddr14 = ClothPhysicsHook14->GetReturnAddress();
	ClothPhysicsHook14->Toggle(enable);

	// From UpdateCPlDanteCoat_sub_140212070:
	// dmc3.exe+2120BF - E8 FC 7C 0B 00           - call dmc3.RigidnessCPlPlayerCoat_sub_1402C9DC0
	static std::unique_ptr<Utility::Detour_t> ClothPhysicsHook15 =
		std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x2120BF, &FixClothPhysicsDetour15, 5);
	g_FixClothPhysics_ReturnAddr15 = ClothPhysicsHook15->GetReturnAddress();
	g_FixClothPhysics_RigidnessDanteCoatCall = (uintptr_t)appBaseAddr + 0x2C9DC0;
	ClothPhysicsHook15->Toggle(enable);

	run = enable;
}

void ClothPhysicsFixesController() {
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	if (g_scene == SCENE::CUTSCENE && sessionData.mission == 1) { // We disable it at the cutscene at mission 1 to prevent coat clipping through Dante's head.
		ClothPhysicsFixes(false);
		g_ClothPhysicsEnhancementEnabled = 0;
		ClothPhysicsEnhancementFixes(false);
		return;
	}

	// Always enable base cloth physics FPS fixes (detours 1-11) when above the 60 FPS range
	if (g_FrameRate >= 65) {
		ClothPhysicsFixes(true);
	}
	else {
		ClothPhysicsFixes(false); // We disable it below the range because it makes cloth physics stiffen at lower frame rates.
	}

	const bool clothEnhancementEnabled = activeCrimsonConfig.Visual.clothPhysicsEnhancement;

	// Set the flag for Detour11's velocity computation
	g_ClothPhysicsEnhancementEnabled = clothEnhancementEnabled ? 1 : 0;

	// Toggle per-particle relaxation detours (12-14) based on config setting
	ClothPhysicsEnhancementFixes(clothEnhancementEnabled);
}

void LookAtBossCamFixes(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CCameraBossLookAtTarget_sub_1402C8B80:
	// dmc3.exe+E7DDE - 48 89 44 24 40        - mov [rsp+40],rax
	static std::unique_ptr<Utility::Detour_t> BossCamLookAtHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0xE7DDE, &FixBossCamLookAtDetour, 5);
	g_FixBossCamLookAt_ReturnAddr = BossCamLookAtHook->GetReturnAddress();
	BossCamLookAtHook->Toggle(enable);
	run = enable;
}

// SelectCameraMode_sub_140056950 keeps the player camera on the lock-on framing (mode 2) for a few frames
// after lock-on is released. Those frames and the movement they need are per camera update, scaled by g_cameraUpdateTimeMultiplier.
void LockOnCamReleaseFixes(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// dmc3.exe+56A7F - 0F 2F 05 CE F5 46 00 - comiss xmm0,[dmc3.exe+4C6054] { (3.00) }
	static std::unique_ptr<Utility::Detour_t> moveThresholdHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x56A7F, &FixLockOnCamReleaseDetour1, 7);
	g_FixLockOnCamRelease_ReturnAddr1 = moveThresholdHook->GetReturnAddress();
	moveThresholdHook->Toggle(enable);

	// dmc3.exe+569D2 - 66 C7 83 EC 01 00 00 0A 00 - mov word ptr [rbx+000001EC],000A
	static std::unique_ptr<Utility::Detour_t> releaseFramesHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x569D2, &FixLockOnCamReleaseDetour2, 9);
	g_FixLockOnCamRelease_ReturnAddr2 = releaseFramesHook->GetReturnAddress();
	releaseFramesHook->Toggle(enable);

	// dmc3.exe+56ABD - C7 83 E4 01 00 00 00 00 70 41 - mov [rbx+000001E4],41700000 { (15.00) }
	// dmc3.exe+56AC7 - C7 83 E8 01 00 00 00 00 70 41 - mov [rbx+000001E8],41700000 { (15.00) }
	static std::unique_ptr<Utility::Detour_t> easingCapHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x56ABD, &FixLockOnCamReleaseDetour3, 20);
	g_FixLockOnCamRelease_ReturnAddr3 = easingCapHook->GetReturnAddress();
	easingCapHook->Toggle(enable);

	run = enable;
}

// Orbit easing in UpdateCameraOrbit_sub_140057520, stepped g_cameraUpdateSteps times per camera update
void CameraFollowUpFixes(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// dmc3.exe+57625 - F3 0F 10 97 E4 01 00 00 - movss xmm2,[rdi+000001E4]
	// dmc3.exe+5762D - 41 0F 2F D0 - comiss xmm2,xmm8
	// dmc3.exe+57631 - F3 0F 59 C8 - mulss xmm1,xmm0
	// dmc3.exe+57635 - F3 0F 59 C1 - mulss xmm0,xmm1
	static std::unique_ptr<Utility::Detour_t> eyeStepHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x57625, &CameraFollowUpEyeDetour, 20);
	g_CameraFollowUpEye_ReturnAddr = eyeStepHook->GetReturnAddress();
	eyeStepHook->Toggle(enable);

	// dmc3.exe+576A1 - F3 0F 10 8F E8 01 00 00 - movss xmm1,[rdi+000001E8]
	// dmc3.exe+576A9 - 41 0F 2F C8 - comiss xmm1,xmm8
	// dmc3.exe+576AD - F3 0F 59 F0 - mulss xmm6,xmm0
	// dmc3.exe+576B1 - F3 0F 59 C6 - mulss xmm0,xmm6
	static std::unique_ptr<Utility::Detour_t> lookAtStepHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x576A1, &CameraFollowUpLookAtDetour, 20);
	g_CameraFollowUpLookAt_ReturnAddr = lookAtStepHook->GetReturnAddress();
	lookAtStepHook->Toggle(enable);

	run = enable;
}

// The camera reset in UpdateCameraOrbit_sub_140057520 turns a sixth of the way per update, so it got quicker with the frame rate
void CameraRecenterSpeedFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// dmc3.exe+578F9 - F3 0F 11 87 D4 01 00 00 - movss [rdi+000001D4],xmm0
	static std::unique_ptr<Utility::Detour_t> recenterStepHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x578F9, &CameraRecenterStepDetour, 8);
	g_CameraRecenterStep_ReturnAddr = recenterStepHook->GetReturnAddress();
	recenterStepHook->Toggle(enable);

	run = enable;
}

void BossCamFixes(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}
	LookAtBossCamFixes(enable);

	// From CCameraBossVergilFightMovement_sub_140054490:
	// dmc3.exe + 544CD - F3 0F 5C 05 97 90 30 00 - subss xmm0, [dmc3.exe + 35D56C] { (1.00) }
	static std::unique_ptr<Utility::Detour_t> BossCamRefocusHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x544CD, &FixBossCamRefocusDetour1, 8);
	g_FixBossCamRefocus_ReturnAddr1 = BossCamRefocusHook1->GetReturnAddress();
	BossCamRefocusHook1->Toggle(enable);

	// dmc3.exe+54510 - F3 0F 58 05 28 1A 47 00 - addss xmm0,[dmc3.exe+4C5F40]
	static auto vergilBossCamRiseHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x54510, &VergilBossCamRiseDetour, 8);
	g_VergilBossCamRise_ReturnAddr = vergilBossCamRiseHook->GetReturnAddress();
	vergilBossCamRiseHook->Toggle(enable);

	// dmc3.exe+5456C - F3 0F 5C 05 CC 19 47 00 - subss xmm0,[dmc3.exe+4C5F40]
	static auto vergilBossCamLowerHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5456C, &VergilBossCamLowerDetour, 8);
	g_VergilBossCamLower_ReturnAddr = vergilBossCamLowerHook->GetReturnAddress();
	vergilBossCamLowerHook->Toggle(enable);

	// dmc3.exe+5222F - F3 0F 5C 05 35 B3 30 00 - subss xmm0,[dmc3.exe+35D56C]
	static auto bossCamFOVCountdownHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5222F, &BossCamFOVCountdownDetour, 8);
	g_BossCamFOVCountdown_ReturnAddr = bossCamFOVCountdownHook->GetReturnAddress();
	bossCamFOVCountdownHook->Toggle(enable);

	// dmc3.exe+52204 - F3 0F 59 05 9C 3E 47 00 - mulss xmm0,[dmc3.exe+4C60A8]
	// dmc3.exe+5226D - F3 0F 59 0D 2F 3E 47 00 - mulss xmm1,[dmc3.exe+4C60A4]
	// dmc3.exe+53A1E - F3 0F 59 05 0E 27 47 00 - mulss xmm0,[dmc3.exe+4C6134]
	// dmc3.exe+539ED - F3 0F 59 0D 3B 27 47 00 - mulss xmm1,[dmc3.exe+4C6130]
	// dmc3.exe+544E5 - F3 0F 59 05 BB 1B 47 00 - mulss xmm0,[dmc3.exe+4C60A8]
	// dmc3.exe+5453D - F3 0F 59 0D 5F 1B 47 00 - mulss xmm1,[dmc3.exe+4C60A4]
	static const std::unique_ptr<Detour_t> bossCamFOVRampHooks[] = {
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x52204, &BossCamFOV60WidenDetour, 8),
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5226D, &BossCamFOV60NarrowDetour, 8),
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x53A1E, &BossCamFOV70WidenDetour, 8),
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x539ED, &BossCamFOV70NarrowDetour, 8),
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x544E5, &BossCamFOV80WidenDetour, 8),
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x5453D, &BossCamFOV80NarrowDetour, 8),
	};
	for (size_t index = 0; index < std::size(bossCamFOVRampHooks); ++index) {
		g_BossCamFOVRamp_ReturnAddrs[index] = bossCamFOVRampHooks[index]->GetReturnAddress();
		bossCamFOVRampHooks[index]->Toggle(enable);
	}

	// From sub_140050D70:
	// dmc3.exe+50D9F - F3 0F 59 05 79 0B 32 00   - mulss xmm0,[dmc3.exe + 371920] { fov Control }
	static std::unique_ptr<Utility::Detour_t> BossCamFOVHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x50D9F, &BossCamFOVDetour, 8);
	g_BossCamFOV_ReturnAddr = BossCamFOVHook->GetReturnAddress();
	g_BossCamFOV_ConstAddr = (uintptr_t)appBaseAddr + 0x371920;
	// dmc3.exe+50D85 - divss xmm0,[dmc3.exe+371928] (fov degrees -> turns)
	g_BossCamFOV_DivisorAddr = (uintptr_t)appBaseAddr + 0x371928;
	g_ActiveFOVMultSettingAddr = &activeCrimsonConfig.Camera.fovMultiplier;
	BossCamFOVHook->Toggle(enable);

	// From sub_140051A70:
	// dmc3.exe+51ADD - 0F 29 87 90 01 00 00      - movaps [rdi+00000190],xmm0 { DetermineBossCamPos }
	// g_CustomCameraPos_NewPosAddr
	static std::unique_ptr<Utility::Detour_t> BossCamCustomPositioningHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x51ADD, &BossCamCustomPositioningDetour, 7);
	g_BossCamCustomPositioning_ReturnAddr = BossCamCustomPositioningHook->GetReturnAddress();
	BossCamCustomPositioningHook->Toggle(enable);
	g_isMPCamActiveAddr = &g_isMPCamActive;

	run = enable;
}

void StaggerGravityInertiaFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}
	// From CPlayerStaggeGravity_sub_1401FBE20:
	// dmc3.exe+1FBEB9 - F3 0F 10 87 A4 00 00 00   - movss xmm0,[rdi+000000A4] // rdi == player, +0xA4 == verticalInertiaMultiplier
	static std::unique_ptr<Utility::Detour_t> StaggerGravityHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1FBEB9, &FixStaggerGravityDetour, 8);
	g_FixStaggerGravity_ReturnAddr = StaggerGravityHook->GetReturnAddress();
	StaggerGravityHook->Toggle(enable);

	run = enable;
}

void CStageSetGateSpawnFix(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}
	// From SpawnCStageSetGate_sub_1402561B0
	// These are all different occurrences of the Gate Portal Fading in:
	
	// dmc3.exe+2564B8 - F3 0F 10 4F 14         - movss xmm1,[rdi+14]
	static std::unique_ptr<Utility::Detour_t> CStageSetGateSpawnHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2564B8, &FixCStageSetGateSpawnDetour1, 5);
	g_FixCStageSetGateSpawn_ReturnAddr1 = CStageSetGateSpawnHook1->GetReturnAddress();
	CStageSetGateSpawnHook1->Toggle(enable);

	// dmc3.exe+256298 - F3 0F10 47 14         - movss xmm0,[rdi+14]
	static std::unique_ptr<Utility::Detour_t> CStageSetGateSpawnHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x256298, &FixCStageSetGateSpawnDetour2, 5);
	g_FixCStageSetGateSpawn_ReturnAddr2 = CStageSetGateSpawnHook2->GetReturnAddress();
	CStageSetGateSpawnHook2->Toggle(enable);

	// dmc3.exe+25636D - F3 0F10 47 14         - movss xmm0,[rdi+14]
	static std::unique_ptr<Detour_t> CStageSetGateSpawnHook3 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25636D, &FixCStageSetGateSpawnDetour3, 5);
	g_FixCStageSetGateSpawn_ReturnAddr3 = CStageSetGateSpawnHook3->GetReturnAddress();
	CStageSetGateSpawnHook3->Toggle(enable);

	// dmc3.exe+2563B1 - F3 0F10 4F 14         - movss xmm1,[rdi+14]
	static std::unique_ptr<Utility::Detour_t> CStageSetGateSpawnHook4 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2563B1, &FixCStageSetGateSpawnDetour4, 5);
	g_FixCStageSetGateSpawn_ReturnAddr4 = CStageSetGateSpawnHook4->GetReturnAddress();
	CStageSetGateSpawnHook4->Toggle(enable);

	run = enable;
}

void FixEnemyAttackCooldowns(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From EnemySlottingControl_sub_1401C9A30:
	// dmc3.exe+1C9A56 - F3 0F 10 05 42 93 B2 00 - movss xmm0,[dmc3.exe+CF2DA0] { Enemy Slotting Cooldown }
	static std::unique_ptr<Utility::Detour_t> fixEnemyAttackCooldownsHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1C9A56, &FixEnemyAttackCooldownsDetour1, 8);
	g_FixEnemyAttackCooldowns_ReturnAddr1 = fixEnemyAttackCooldownsHook1->GetReturnAddress();
	// g_FixEnemyAttackCooldownsCheckCall1 = &SomeCppFunction;  // Uncomment if calling C++ functions
	fixEnemyAttackCooldownsHook1->Toggle(enable);

	// From CEm013UpdateEnigmaAttackBehavior_sub_1400D8CB0:
	// dmc3.exe+D90C6 - F3 41 0F 5C C0         - subss xmm0,xmm8 { Enigma Time Between Charges for BlueandRedAttacks }
	static std::unique_ptr<Utility::Detour_t> fixEnemyAttackCooldownsHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0xD90C6, &FixEnemyAttackCooldownsDetour2, 5);
	g_FixEnemyAttackCooldowns_ReturnAddr2 = fixEnemyAttackCooldownsHook2->GetReturnAddress();
	fixEnemyAttackCooldownsHook2->Toggle(enable);

	run = enable;
}

// The enemy speed channel (dmc3.exe+CF2DA0) never carries the frame rate scale, so the CCom gauges that
// add it every tick fill faster at high fps: enemies enter DT sooner and the zone gauge that triggers
// their jumps / blinks fires more often. The CComAction wait and slide are plain per tick steps.
void FixEnemyBrainTimers(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	g_EnemySpeedChannelAddr = (uintptr_t)&reinterpret_cast<float*>(appBaseAddr + 0xCF2D90)[SPEED::ENEMY_ACTOR];

	// dmc3.exe+60DA8 - F3 0F 10 05 F0 1F C9 00 - movss xmm0,[dmc3.exe+CF2DA0]
	static std::unique_ptr<Utility::Detour_t> fixEnemyZoneGaugeHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x60DA8, &FixEnemyZoneGaugeDetour, 8);
	g_FixEnemyZoneGauge_ReturnAddr = fixEnemyZoneGaugeHook->GetReturnAddress();
	fixEnemyZoneGaugeHook->Toggle(enable);

	// dmc3.exe+61006 - F3 0F 10 0D 92 1D C9 00 - movss xmm1,[dmc3.exe+CF2DA0]
	static std::unique_ptr<Utility::Detour_t> fixEnemyDTGaugeHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x61006, &FixEnemyDTGaugeDetour, 8);
	g_FixEnemyDTGauge_ReturnAddr = fixEnemyDTGaugeHook->GetReturnAddress();
	fixEnemyDTGaugeHook->Toggle(enable);

	// dmc3.exe+61BB7 - F3 0F 5C 0D AD B9 2F 00 - subss xmm1,[dmc3.exe+35D56C]
	static std::unique_ptr<Utility::Detour_t> fixEnemyActionWaitHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x61BB7, &FixEnemyActionWaitDetour, 8);
	g_FixEnemyActionWait_ReturnAddr = fixEnemyActionWaitHook->GetReturnAddress();
	fixEnemyActionWaitHook->Toggle(enable);

	// dmc3.exe+61B41 - 0F 28 43 50 - movaps xmm0,[rbx+50]
	// dmc3.exe+61B45 - 0F 58 43 40 - addps xmm0,[rbx+40]
	static std::unique_ptr<Utility::Detour_t> fixEnemyActionSlideHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x61B41, &FixEnemyActionSlideDetour, 8);
	g_FixEnemyActionSlide_ReturnAddr = fixEnemyActionSlideHook->GetReturnAddress();
	fixEnemyActionSlideHook->Toggle(enable);

	run = enable;
}

void FixBloodgoyleStormFormTime(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CEm014BloodgoyleUpdate_sub_1400E2D70:
	// dmc3.exe+E2E2C - F3 0F 5C 84 C7 68 B5 56 00 - subss xmm0,[rdi+rax*8+0056B568] { Calculate time to turn back to blood from stone }
	static std::unique_ptr<Utility::Detour_t> fixBloodgoyleStormFormTimeHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0xE2E2C, &FixBloodgoyleStormFormTimeDetour, 9);
	g_FixBloodgoyleStormFormTime_ReturnAddr = fixBloodgoyleStormFormTimeHook->GetReturnAddress();
	fixBloodgoyleStormFormTimeHook->Toggle(enable);

	run = enable;
}



void FixCStaffRollCredits(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CStaffRollUpdate_sub_1402454A0:
	// dmc3.exe+2454D3 - F3 0F 58 0D 91 80 11 00 - addss xmm1,[dmc3.exe+35D56C] { (1.00) -- CStaffRollSpeed }
	static std::unique_ptr<Utility::Detour_t> cStaffRollCreditsFixHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2454D3, &CStaffRollCreditsFixDetour1, 8);
	g_CStaffRollCreditsFix_ReturnAddr1 = cStaffRollCreditsFixHook1->GetReturnAddress();
	// g_CStaffRollCreditsFixCheckCall1 = &SomeCppFunction;  // Uncomment if calling C++ functions
	cStaffRollCreditsFixHook1->Toggle(enable);

	// From ManageCEventMission_sub_1401A6510:
	// dmc3.exe+1A6CFF - F3 0F 5C 0D 65 68 1B 00 - subss xmm1,[dmc3.exe+35D56C] { (1.00) -- Mission20CreditsEndMissionTime }
	static std::unique_ptr<Utility::Detour_t> cStaffRollCreditsFixHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1A6CFF, &CStaffRollCreditsFixDetour2, 8);
	g_CStaffRollCreditsFix_ReturnAddr2 = cStaffRollCreditsFixHook2->GetReturnAddress();
	cStaffRollCreditsFixHook2->Toggle(enable);

	run = enable;
}

// The seal's alpha is a byte stepped by (int)(frameSpeed * 2), which truncates to 0 above 120fps.
// Carries the fractional part per seal so the fade keeps its original duration.
static int CStageSetSealFadeStep(float step, void* seal) {
	static std::unordered_map<void*, float> s_remainders;

	float& remainder = s_remainders[seal];
	remainder += step;
	int whole = (int)remainder;
	remainder -= (float)whole;
	return whole;
}

void FixCStageSetSeal(bool enable) {
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	g_FixCStageSetSeal_FadeStepCall = &CStageSetSealFadeStep;

	// From CStageSetSealHandAndAnim_sub_14026E910:
	// dmc3.exe+26E984 - F3 44 0F 2C C0 - cvttss2si r8d,xmm0 { fade out step truncation (bad) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetSealHook4 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x26E984, &FixCStageSetSealDetour4, 5);
	g_FixCStageSetSeal_ReturnAddr4 = fixCStageSetSealHook4->GetReturnAddress();
	fixCStageSetSealHook4->Toggle(enable);

	// dmc3.exe+26E9BD - F3 44 0F 2C C0 - cvttss2si r8d,xmm0 { fade in step truncation (bad) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetSealHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x26E9BD, &FixCStageSetSealDetour1, 5);
	g_FixCStageSetSeal_ReturnAddr1 = fixCStageSetSealHook1->GetReturnAddress();
	fixCStageSetSealHook1->Toggle(enable);

	// dmc3.exe+26EB09 - F3 0F 10 73 14 - movss xmm6,[rbx+14] { setting speed for scrolling anim }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetSealHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x26EB09, &FixCStageSetSealDetour2, 5);
	g_FixCStageSetSeal_ReturnAddr2 = fixCStageSetSealHook2->GetReturnAddress();
	fixCStageSetSealHook2->Toggle(enable);

	// dmc3.exe+26EB46 - F3 44 0F 2C C8 - cvttss2si r9d,xmm0 { scrolling speed truncation (bad) }
	// dmc3.exe+26EB4B - F3 44 0F 2C C1 - cvttss2si r8d,xmm1
	static std::unique_ptr<Utility::Detour_t> fixCStageSetSealHook3 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x26EB46, &FixCStageSetSealDetour3, 10);
	g_FixCStageSetSeal_ReturnAddr3 = fixCStageSetSealHook3->GetReturnAddress();
	fixCStageSetSealHook3->Toggle(enable);

	run = enable;
}


void FixCPl021Shl01SummonedSwordsInitialTravel(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CPl021Shl01ForwardStepTowardTargetYaw_sub_1401DA020:
	// dmc3.exe+1DA078 - F3 0F 11 4C 24 68 - movss [rsp+68],xmm1 { store initial summoned sword easing step distance }
	static std::unique_ptr<Utility::Detour_t> fixCPl021Shl01SummonedSwordsInitialTravelHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DA078, &FixSummonedSwordsInitialTravelDetour, 6);
	g_FixSummonedSwordsInitialTravel_ReturnAddr = fixCPl021Shl01SummonedSwordsInitialTravelHook->GetReturnAddress();
	fixCPl021Shl01SummonedSwordsInitialTravelHook->Toggle(enable);

	// dmc3.exe+1DB8C2 - F3 0F 11 83 D4 0D 00 00 - movss [rbx+00000DD4],xmm0 { easing accumulation }

	static std::unique_ptr<Utility::Detour_t> fixCPl021Shl01SummonedSwordsInitialTravelHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DB8C2, &FixSummonedSwordsInitialTravelDetour2, 8);
	g_FixSummonedSwordsInitialTravel_ReturnAddr2 = fixCPl021Shl01SummonedSwordsInitialTravelHook2->GetReturnAddress();
	fixCPl021Shl01SummonedSwordsInitialTravelHook2->Toggle(enable);

	// dmc3.exe+1DA133 - 0F 28 4C 24 20 - movaps xmm1,[rsp+20] { easing displacement vector }
	static std::unique_ptr<Utility::Detour_t> fixCPl021Shl01SummonedSwordsInitialTravelHook3 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DA133, &FixSummonedSwordsInitialTravelDetour3, 5);
	g_FixSummonedSwordsInitialTravel_ReturnAddr3 = fixCPl021Shl01SummonedSwordsInitialTravelHook3->GetReturnAddress();
	fixCPl021Shl01SummonedSwordsInitialTravelHook3->Toggle(enable);

	run = enable;
}

void FixSecretMissionTimerFPS(bool enable) {
	// This will untie the Secret Mission timer from FPS settings (ie no longer spawning with half the time when playing at 120 fps).
	using namespace Utility;
	static bool run = false;
	if (run == enable) {
		return;
	}

	// FixSecretMissionTimerFPS
	// From CUIDCockpit00_SetSecretMissionTimer_sub_14027C0A0:
	// dmc3.exe+27C0DD - F3 0F 11 81 48 69 00 00 - movss [rcx+00006948],xmm0 { Setting secret mission timer } // RCX is HUDPtr
	static std::unique_ptr<Utility::Detour_t> FixSecretMissionTimerFPSHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x27C0DD, &FixSecretMissionTimerFPSDetour, 8);
	g_FixSecretMissionTimerFPS_ReturnAddr = FixSecretMissionTimerFPSHook->GetReturnAddress();
	FixSecretMissionTimerFPSHook->Toggle(false); // Uneeded we were just trying to fix Serp's mistake.

	// From CUIDCockpit00_ControlSecretMissionTimer_sub_14027EEC0:
	// dmc3.exe+27EF97 - 44 0F BE 15 5E 0C A1 00 - movsx r10d,byte ptr [dmc3.exe+C8FBFD] { (60) } // holds locked 60 fps value
	static std::unique_ptr<Utility::Detour_t> FixSecretMissionTimerFPSHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x27EF97, &FixSecretMissionTimerFPSDetour2, 8);
	g_FixSecretMissionTimerFPS_ReturnAddr2 = FixSecretMissionTimerFPSHook2->GetReturnAddress();
	FixSecretMissionTimerFPSHook2->Toggle(enable); // Might not be needed but we do it anyway

	run = enable;
}

void FixWpNunchakuCerberusCollisions(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// From WpNunchakuCollision_sub_14022F4C0:
	// dmc3.exe+22FAFB - F3 0F 10 15 69 DA 12 00 - movss xmm2,[dmc3.exe+35D56C] { (1,00) }
	static std::unique_ptr<Utility::Detour_t> fixWpNunchakuCerberusCollisionsHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x22FAFB, &FixWpNunchakuCerberusCollisionsDetour, 8);
	g_FixWpNunchakuCerberusCollisions_ReturnAddr = fixWpNunchakuCerberusCollisionsHook->GetReturnAddress();
	fixWpNunchakuCerberusCollisionsHook->Toggle(enable);

	run = enable;
}

// Gun shots keep re-spawning their hitbox while a 1.0 timer drains by speed, so at higher fps
// they get extra collision passes and land inconsistent hits/knockback. Drain one pass per tick.
void FixGunShotCollisionTicks(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CPl000Shl01ShotgunUpdate_sub_1401CA7D0:
	// dmc3.exe+1CA80D - F3 0F 10 53 14 - movss xmm2,[rbx+14]
	static std::unique_ptr<Utility::Detour_t> shotgunHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1CA80D, &FixShotgunShlCollisionDetour1, 5);
	g_FixShotgunShlCollision_ReturnAddr1 = shotgunHook1->GetReturnAddress();
	shotgunHook1->Toggle(enable);

	// dmc3.exe+1CAD23 - F3 0F 5C 43 14 - subss xmm0,[rbx+14]
	static std::unique_ptr<Utility::Detour_t> shotgunHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1CAD23, &FixShotgunShlCollisionDetour2, 5);
	g_FixShotgunShlCollision_ReturnAddr2 = shotgunHook2->GetReturnAddress();
	shotgunHook2->Toggle(enable);

	// From CPl000Shl00GunShotUpdate_sub_1401C9D00:
	// dmc3.exe+1C9D48 - F3 0F 10 57 14 - movss xmm2,[rdi+14]
	static std::unique_ptr<Utility::Detour_t> gunShotHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1C9D48, &FixGunShlCollisionDetour1, 5);
	g_FixGunShlCollision_ReturnAddr1 = gunShotHook1->GetReturnAddress();
	gunShotHook1->Toggle(enable);

	// dmc3.exe+1CA04A - F3 0F 5C 47 14 - subss xmm0,[rdi+14]
	static std::unique_ptr<Utility::Detour_t> gunShotHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1CA04A, &FixGunShlCollisionDetour2, 5);
	g_FixGunShlCollision_ReturnAddr2 = gunShotHook2->GetReturnAddress();
	gunShotHook2->Toggle(enable);

	run = enable;
}

// Kalina Ann Hysteric rockets: the acceleration is added per tick, and SteerMove scales each
// timer-gated turn by speed again, which halves homing at 120fps. Affects all homing projectiles.
void FixHomingProjectiles(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// From KalinaHystericRocketFlight_sub_140172EC0:
	// dmc3.exe+172F9D - F3 0F 10 0D 17 85 40 00 - movss xmm1,[dmc3.exe+57B4BC] { (1,00) }
	static std::unique_ptr<Utility::Detour_t> kalinaAccelHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x172F9D, &FixKalinaHystericAccelDetour, 8);
	g_FixKalinaHystericAccel_ReturnAddr = kalinaAccelHook->GetReturnAddress();
	kalinaAccelHook->Toggle(enable);

	// From SteerMove_sub_140244870:
	// dmc3.exe+2448C2 - 8B 81 80 01 00 00 - mov eax,[rcx+00000180]
	// dmc3.exe+2448C8 - 0F 28 D3          - movaps xmm2,xmm3
	// dmc3.exe+2448CB - 89 81 84 01 00 00 - mov [rcx+00000184],eax
	static std::unique_ptr<Utility::Detour_t> steerTurnHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x2448C2, &FixSteerTurnScaleDetour, 15);
	g_FixSteerTurnScale_ReturnAddr = steerTurnHook->GetReturnAddress();
	steerTurnHook->Toggle(enable);

	run = enable;
}

// Spiral Trick Shot bounces don't move the shot on the bounce tick, so at higher fps it can still
// overlap the wall next tick and bounce again (another x1.1 speed). Guard for one 60fps tick.
void FixSpiralRicochetRetrigger(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CPl000Shl04SpiralRicochet_sub_1401CE7E0:
	// dmc3.exe+1CE8F1 - F3 0F 5C 46 14          - subss xmm0,[rsi+14]
	// dmc3.exe+1CE8F6 - F3 0F 11 86 AC 01 00 00 - movss [rsi+000001AC],xmm0
	static std::unique_ptr<Utility::Detour_t> spiralHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1CE8F1, &FixSpiralRicochetRetriggerDetour, 13);
	g_FixSpiralRicochetRetrigger_ReturnAddr = spiralHook->GetReturnAddress();
	spiralHook->Toggle(enable);

	run = enable;
}

// Blistering Swords spread out with a per tick velocity/decel that ignores speed, so the
// formation opens too fast at higher fps.
void FixBlisteringSwordsSpread(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// From CPl021Shl01SummonedSword_BlisteringSwords_sub_1401DB1E0:
	// dmc3.exe+1DB421 - F3 0F 5C 86 60 01 00 00 - subss xmm0,[rsi+00000160]
	static std::unique_ptr<Utility::Detour_t> spreadHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DB421, &FixBlisteringSwordsSpreadDetour1, 8);
	g_FixBlisteringSwordsSpread_ReturnAddr1 = spreadHook1->GetReturnAddress();
	spreadHook1->Toggle(enable);

	// dmc3.exe+1DB440 - F3 0F 10 96 D4 0D 00 00 - movss xmm2,[rsi+00000DD4]
	static std::unique_ptr<Utility::Detour_t> spreadHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1DB440, &FixBlisteringSwordsSpreadDetour2, 8);
	g_FixBlisteringSwordsSpread_ReturnAddr2 = spreadHook2->GetReturnAddress();
	spreadHook2->Toggle(enable);

	run = enable;
}

// Round Trip's hit delay reload throws away the overshoot, so it hits more often at higher fps, and
// it chases the target height by a flat 2.5 per tick. Carry the overshoot and scale the step by speed.
void FixRoundTripHighFPS(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	// From RoundTripUpdate_sub_1401D85D0:
	// dmc3.exe+1D8692 - 89 87 14 0E 00 00 - mov [rdi+00000E14],eax { hit delay reload }
	static std::unique_ptr<Utility::Detour_t> roundTripHitDelayHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D8692, &FixRoundTripHitDelayDetour1, 6);
	g_FixRoundTripHitDelay_ReturnAddr1 = roundTripHitDelayHook1->GetReturnAddress();
	roundTripHitDelayHook1->Toggle(enable);

	// From RoundTripRetuningUpdate_sub_1401D9100:
	// dmc3.exe+1D92BC - 89 87 14 0E 00 00 - mov [rdi+00000E14],eax { hit delay reload }
	static std::unique_ptr<Utility::Detour_t> roundTripHitDelayHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D92BC, &FixRoundTripHitDelayDetour2, 6);
	g_FixRoundTripHitDelay_ReturnAddr2 = roundTripHitDelayHook2->GetReturnAddress();
	roundTripHitDelayHook2->Toggle(enable);

	// From RoundTripUpdate_sub_1401D85D0:
	// dmc3.exe+1D87C4 - F3 0F 5C 05 D0 15 2F 00 - subss xmm0,[dmc3.exe+4C9D9C] { (2.50) height chase step }
	static std::unique_ptr<Utility::Detour_t> roundTripVerticalHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D87C4, &FixRoundTripVerticalDetour1, 8);
	g_FixRoundTripVertical_ReturnAddr1 = roundTripVerticalHook1->GetReturnAddress();
	roundTripVerticalHook1->Toggle(enable);

	// dmc3.exe+1D87CE - F3 0F 58 05 C6 15 2F 00 - addss xmm0,[dmc3.exe+4C9D9C] { (2.50) }
	static std::unique_ptr<Utility::Detour_t> roundTripVerticalHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x1D87CE, &FixRoundTripVerticalDetour2, 8);
	g_FixRoundTripVertical_ReturnAddr2 = roundTripVerticalHook2->GetReturnAddress();
	roundTripVerticalHook2->Toggle(enable);

	run = enable;
}

// The chained balls apply their damping, resting pull, gravity and hit impulse once per tick without
// the ball speed, so at higher fps they swing stiffer and hits land weaker. Decay factors become
// base^speed and the per tick steps are scaled by speed, which leaves 60fps untouched.
static float CStageSetHang2TimeScaledFactor(float base, float speed) {
	return std::pow(base, speed);
}

void FixCStageSetHang2Physics(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	g_FixCStageSetHang2_FactorCall = &CStageSetHang2TimeScaledFactor;

	// From CStageSetHang2_StepPhysics_sub_14025B2E0:
	// dmc3.exe+25B5D9 - F3 0F 10 15 1B AB 28 00 - movss xmm2,[dmc3.exe+4E60FC] { (0.998) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang2DampingHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25B5D9, &FixCStageSetHang2DampingDetour, 8);
	g_FixCStageSetHang2_Damping_ReturnAddr = fixCStageSetHang2DampingHook->GetReturnAddress();
	fixCStageSetHang2DampingHook->Toggle(enable);

	// From CStageSetHang2_StateSwing_sub_14025D600:
	// dmc3.exe+25D619 - F3 0F 10 25 17 F0 26 00 - movss xmm4,[dmc3.exe+4CC638] { (0.95) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang2SettleHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25D619, &FixCStageSetHang2SettleDetour, 8);
	g_FixCStageSetHang2_Settle_ReturnAddr = fixCStageSetHang2SettleHook->GetReturnAddress();
	fixCStageSetHang2SettleHook->Toggle(enable);

	// dmc3.exe+25D639 - F3 0F 5C 05 2B FF 0F 00 - subss xmm0,[dmc3.exe+35D56C] { (1.00) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang2GravityHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25D639, &FixCStageSetHang2GravityDetour, 8);
	g_FixCStageSetHang2_Gravity_ReturnAddr = fixCStageSetHang2GravityHook->GetReturnAddress();
	fixCStageSetHang2GravityHook->Toggle(enable);

	// dmc3.exe+25D661 - F3 0F 59 15 17 DC 26 00 - mulss xmm2,[dmc3.exe+4CB280] { (0.05) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang2LerpHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25D661, &FixCStageSetHang2LerpDetour1, 8);
	g_FixCStageSetHang2_Lerp_ReturnAddr1 = fixCStageSetHang2LerpHook1->GetReturnAddress();
	fixCStageSetHang2LerpHook1->Toggle(enable);

	// dmc3.exe+25D68D - F3 0F 59 0D EB DB 26 00 - mulss xmm1,[dmc3.exe+4CB280] { (0.05) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang2LerpHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25D68D, &FixCStageSetHang2LerpDetour2, 8);
	g_FixCStageSetHang2_Lerp_ReturnAddr2 = fixCStageSetHang2LerpHook2->GetReturnAddress();
	fixCStageSetHang2LerpHook2->Toggle(enable);

	// From CStageSetHang2_OnHit_sub_14025C1D0:
	// dmc3.exe+25C2DD - F3 0F 10 5E B4 - movss xmm3,[rsi-4C] { ball speed }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang2HitHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25C2DD, &FixCStageSetHang2HitDetour1, 5);
	g_FixCStageSetHang2_Hit_ReturnAddr1 = fixCStageSetHang2HitHook1->GetReturnAddress();
	fixCStageSetHang2HitHook1->Toggle(enable);

	// dmc3.exe+25C34B - F3 0F 10 56 B4 - movss xmm2,[rsi-4C] { ball speed }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang2HitHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25C34B, &FixCStageSetHang2HitDetour2, 5);
	g_FixCStageSetHang2_Hit_ReturnAddr2 = fixCStageSetHang2HitHook2->GetReturnAddress();
	fixCStageSetHang2HitHook2->Toggle(enable);

	run = enable;
}

// Same tick constants as CStageSetHang2, plus the anchor rise of the broken state (+10.0 per tick).
void FixCStageSetHang1Physics(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	g_FixCStageSetHang1_FactorCall = &CStageSetHang2TimeScaledFactor;

	// From CStageSetHang1_StepPhysics_sub_140258AE0:
	// dmc3.exe+258D28 - F3 0F 10 15 CC D3 28 00 - movss xmm2,[dmc3.exe+4E60FC] { (0.998) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang1DampingHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x258D28, &FixCStageSetHang1DampingDetour, 8);
	g_FixCStageSetHang1_Damping_ReturnAddr = fixCStageSetHang1DampingHook->GetReturnAddress();
	fixCStageSetHang1DampingHook->Toggle(enable);

	// From CStageSetHang1_StateSwing_sub_14025ADB0:
	// dmc3.exe+25ADC3 - F3 0F 10 25 6D 18 27 00 - movss xmm4,[dmc3.exe+4CC638] { (0.95) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang1SettleHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25ADC3, &FixCStageSetHang1SettleDetour, 8);
	g_FixCStageSetHang1_Settle_ReturnAddr = fixCStageSetHang1SettleHook->GetReturnAddress();
	fixCStageSetHang1SettleHook->Toggle(enable);

	// dmc3.exe+25ADE3 - F3 0F 5C 05 81 27 10 00 - subss xmm0,[dmc3.exe+35D56C] { (1.00) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang1GravityHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25ADE3, &FixCStageSetHang1GravityDetour, 8);
	g_FixCStageSetHang1_Gravity_ReturnAddr = fixCStageSetHang1GravityHook->GetReturnAddress();
	fixCStageSetHang1GravityHook->Toggle(enable);

	// dmc3.exe+25AE0B - F3 0F 59 15 6D 04 27 00 - mulss xmm2,[dmc3.exe+4CB280] { (0.05) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang1LerpHook1 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25AE0B, &FixCStageSetHang1LerpDetour1, 8);
	g_FixCStageSetHang1_Lerp_ReturnAddr1 = fixCStageSetHang1LerpHook1->GetReturnAddress();
	fixCStageSetHang1LerpHook1->Toggle(enable);

	// dmc3.exe+25AE37 - F3 0F 59 0D 41 04 27 00 - mulss xmm1,[dmc3.exe+4CB280] { (0.05) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang1LerpHook2 =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25AE37, &FixCStageSetHang1LerpDetour2, 8);
	g_FixCStageSetHang1_Lerp_ReturnAddr2 = fixCStageSetHang1LerpHook2->GetReturnAddress();
	fixCStageSetHang1LerpHook2->Toggle(enable);

	// From CStageSetHang1_OnHit_sub_140259930:
	// dmc3.exe+25999F - F3 0F 10 77 B4 - movss xmm6,[rdi-4C] { ball speed }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang1HitHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x25999F, &FixCStageSetHang1HitDetour, 5);
	g_FixCStageSetHang1_Hit_ReturnAddr = fixCStageSetHang1HitHook->GetReturnAddress();
	fixCStageSetHang1HitHook->Toggle(enable);

	// From CStageSetHang1_StateBroken_sub_140259BF0:
	// dmc3.exe+259C16 - F3 0F 58 0D 22 C3 26 00 - addss xmm1,[dmc3.exe+4C5F40] { (10.0) }
	static std::unique_ptr<Utility::Detour_t> fixCStageSetHang1RiseHook =
		std::make_unique<Detour_t>((uintptr_t)appBaseAddr + 0x259C16, &FixCStageSetHang1RiseDetour, 8);
	g_FixCStageSetHang1_Rise_ReturnAddr = fixCStageSetHang1RiseHook->GetReturnAddress();
	fixCStageSetHang1RiseHook->Toggle(enable);

	run = enable;
}

// Vanilla Doppelganger input history (CPlInputHistory, PlayerActorData+0x6410) is a ring indexed in
// ticks: {1, 30, 60} entries back. Ticks run once per rendered frame, so at higher frame rates the
// delay got shorter. The history is mirrored here with timestamps and read back by time instead.
namespace {

constexpr uint32 kInputSnapshotSize = 0x2E;
constexpr uint32 kInputHistoryCapacity = 2048;
constexpr uint32 kInputHistorySlotCount = 8;
constexpr double kVanillaFrameSeconds = 1.0 / 60.0;
constexpr double kInputHistoryMaxTickSeconds = 0.1;

struct InputSnapshotHeader {
	uint16 held;
	uint16 previousHeld;
	uint16 pressed;
	uint16 released;
};

static_assert(sizeof(InputSnapshotHeader) == 8, "Input snapshot header size");

struct InputHistoryEntry {
	double time;
	byte8 data[0x30];
	uint16 rawHeld;
	uint16 rawPressed;
	uint32 rawTouchZone;
	bool rawValid;
};

struct InputHistorySlot {
	byte8* ring;
	byte8* buffer;
	uint64 serial;
	uint32 count;
	double clock;
	int64 lastTick;
	int32 playbackOffset;
	uint64 playbackReadSerial;
	uint64 playbackEmittedSerial;
	byte8 playbackScratch[0x30];
	uint16 playbackRawHeld;
	uint16 playbackRawPressed;
	uint32 playbackRawTouchZone;
	bool playbackRawValid;
	InputHistoryEntry entries[kInputHistoryCapacity];
};

InputHistorySlot g_inputHistorySlots[kInputHistorySlotCount];

bool InputHistoryUsesPadZero(byte8* ring) {
	if (activeConfig.Actor.enable) {
		for (uint8 player = 0; player < PLAYER_COUNT; player++) {
			for (uint8 character = 0; character < CHARACTER_COUNT; character++) {
				auto& main = GetNewActorData(player, character, ENTITY::MAIN);
				if (!main.baseAddr) {
					continue;
				}
				auto& actor = *reinterpret_cast<PlayerActorData*>(main.baseAddr);
				if (actor.inputHistory == ring) {
					return actor.newGamepad == 0;
				}
			}
		}
	}
	auto* vanilla = GetVanillaPlayerActor();
	return vanilla && vanilla->inputHistory == ring;
}

byte8* RingBuffer(byte8* ring) {
	return *reinterpret_cast<byte8**>(ring + 0x28);
}

InputHistorySlot* FindInputHistorySlot(byte8* ring) {
	if (!ring) {
		return nullptr;
	}
	for (auto& slot : g_inputHistorySlots) {
		if (slot.ring == ring) {
			return &slot;
		}
	}
	return nullptr;
}

InputHistoryEntry& EntryAt(InputHistorySlot& slot, uint64 serial) {
	return slot.entries[static_cast<uint32>((serial - 1) % kInputHistoryCapacity)];
}

const InputHistoryEntry& EntryAt(const InputHistorySlot& slot, uint64 serial) {
	return slot.entries[static_cast<uint32>((serial - 1) % kInputHistoryCapacity)];
}

InputSnapshotHeader ReadInputSnapshotHeader(const byte8* data) {
	InputSnapshotHeader header = {};
	memcpy(&header, data, sizeof(header));
	return header;
}

bool IsProtectedInput(const InputHistorySlot& slot, uint64 serial, uint64 oldest) {
	const auto& currentEntry = EntryAt(slot, serial);
	const auto current = ReadInputSnapshotHeader(currentEntry.data);
	if (serial <= oldest) {
		return current.held != 0 || current.pressed != 0 || current.released != 0
			|| (currentEntry.rawValid && (currentEntry.rawHeld != 0 || currentEntry.rawPressed != 0 || currentEntry.rawTouchZone != 0));
	}
	const auto& priorEntry = EntryAt(slot, serial - 1);
	const auto prior = ReadInputSnapshotHeader(priorEntry.data);
	return current.held != prior.held
		|| (current.pressed & ~prior.pressed) != 0
		|| (current.released & ~prior.released) != 0
		|| currentEntry.rawValid != priorEntry.rawValid
		|| currentEntry.rawHeld != priorEntry.rawHeld
		|| currentEntry.rawPressed != priorEntry.rawPressed
		|| currentEntry.rawTouchZone != priorEntry.rawTouchZone;
}

void ResetInputHistoryPlayback(InputHistorySlot& slot) {
	slot.playbackOffset = 0;
	slot.playbackReadSerial = 0;
	slot.playbackEmittedSerial = 0;
	slot.playbackRawHeld = 0;
	slot.playbackRawPressed = 0;
	slot.playbackRawTouchZone = 0;
	slot.playbackRawValid = false;
	memset(slot.playbackScratch, 0, sizeof(slot.playbackScratch));
}

void ResetInputHistorySlot(InputHistorySlot& slot) {
	slot.serial = 0;
	slot.count = 0;
	slot.lastTick = 0;
	slot.buffer = RingBuffer(slot.ring);
	ResetInputHistoryPlayback(slot);
}

InputHistorySlot& AcquireInputHistorySlot(byte8* ring) {
	if (auto slot = FindInputHistorySlot(ring)) {
		return *slot;
	}
	InputHistorySlot* target = &g_inputHistorySlots[0];
	for (auto& slot : g_inputHistorySlots) {
		if (!slot.ring) {
			target = &slot;
			break;
		}
		if (slot.lastTick < target->lastTick) {
			target = &slot;
		}
	}
	target->ring = ring;
	target->clock = 0.0;
	ResetInputHistorySlot(*target);
	return *target;
}

} // namespace

// Replaces the calls to CPlInputHistory_Push_sub_1402EDFE0 in PreCPlController_sub_1401F83A0
// (dmc3.exe+1F8905, +1F8D8E).
uint64 DoppelgangerInputHistoryPush(byte8* ring, byte8* input) {
	using Push_t = uint64(__fastcall*)(byte8*, byte8*);
	auto result = reinterpret_cast<Push_t>(appBaseAddr + 0x2EDFE0)(ring, input);

	if (!ring || !input || !*(ring + 0x3C) || !RingBuffer(ring)) {
		return result;
	}

	auto& slot = AcquireInputHistorySlot(ring);
	if (slot.buffer != RingBuffer(ring)) {
		ResetInputHistorySlot(slot);
	}

	LARGE_INTEGER freq = {};
	LARGE_INTEGER now = {};
	QueryPerformanceFrequency(&freq);
	QueryPerformanceCounter(&now);

	// The clock only advances while the game ticks: a pause or a long hitch counts as one vanilla frame.
	double dt = kVanillaFrameSeconds;
	if (slot.lastTick && freq.QuadPart) {
		dt = static_cast<double>(now.QuadPart - slot.lastTick) / static_cast<double>(freq.QuadPart);
		if (dt <= 0.0 || dt > kInputHistoryMaxTickSeconds) {
			dt = kVanillaFrameSeconds;
		}
	}
	slot.lastTick = now.QuadPart;
	slot.clock += dt;

	slot.serial++;
	auto& entry = EntryAt(slot, slot.serial);
	entry.time = slot.clock;
	memcpy(entry.data, input, kInputSnapshotSize);
	entry.rawHeld = 0;
	entry.rawPressed = 0;
	entry.rawTouchZone = 0;
	entry.rawValid = UseIndependentPlayerOneInput() && InputHistoryUsesPadZero(ring)
		&& GetIndependentPlayerOneRawButtons(entry.rawHeld, entry.rawPressed, &entry.rawTouchZone);
	if (slot.count < kInputHistoryCapacity) {
		slot.count++;
	}

	return result;
}

// Replaces the calls to CPlInputHistory_GetDelayed_sub_1402EE040 (dmc3.exe+1F8922, +1F8DAB). The
// offset is -frames at 60 fps; playback tracks the due sample and keeps button transitions.
byte8* DoppelgangerInputHistoryGetDelayed(byte8* ring, int32 offset) {
	using GetDelayed_t = byte8*(__fastcall*)(byte8*, int32);
	auto original = reinterpret_cast<GetDelayed_t>(appBaseAddr + 0x2EE040);

	auto slot = ring ? FindInputHistorySlot(ring) : nullptr;
	if (!slot || slot->count == 0 || offset >= 0) {
		return original(ring, offset);
	}
	if (slot->buffer != RingBuffer(ring)) {
		ResetInputHistorySlot(*slot);
		return original(ring, offset);
	}

	if (slot->playbackOffset == offset && slot->playbackReadSerial == slot->serial) {
		return slot->playbackScratch;
	}

	const uint64 oldest = slot->serial - slot->count + 1;
	const double target = slot->clock - static_cast<double>(-offset) * kVanillaFrameSeconds;
	uint64 preferred = 0;
	for (uint64 serial = slot->serial; serial >= oldest; serial--) {
		if (EntryAt(*slot, serial).time <= target) {
			preferred = serial;
			if (serial < slot->serial && (EntryAt(*slot, serial + 1).time - target) < (target - EntryAt(*slot, serial).time)) {
				preferred = serial + 1;
			}
			break;
		}
		if (serial == oldest) {
			break;
		}
	}

	if (!preferred) {
		if (slot->count < kInputHistoryCapacity) {
			if (slot->playbackOffset != offset) {
				slot->playbackEmittedSerial = 0;
			}
			slot->playbackOffset = offset;
			slot->playbackReadSerial = slot->serial;
			slot->playbackRawHeld = 0;
			slot->playbackRawPressed = 0;
			slot->playbackRawTouchZone = 0;
			slot->playbackRawValid = false;
			memset(slot->playbackScratch, 0, sizeof(slot->playbackScratch));
			return slot->playbackScratch;
		}
		preferred = oldest;
	}

	const bool offsetChanged = slot->playbackOffset != offset;
	const bool laterPush = slot->playbackReadSerial != slot->serial;
	const uint64 previousEmitted = slot->playbackEmittedSerial;
	uint64 chosen = preferred;
	if (!offsetChanged) {
		const uint64 start = std::max(previousEmitted + 1, oldest);
		for (uint64 serial = start; serial < preferred; serial++) {
			if (IsProtectedInput(*slot, serial, oldest)) {
				chosen = serial;
				break;
			}
		}
		if (chosen < previousEmitted) {
			chosen = previousEmitted;
		}
	}

	const InputHistoryEntry& chosenEntry = EntryAt(*slot, chosen);
	memset(slot->playbackScratch, 0, sizeof(slot->playbackScratch));
	memcpy(slot->playbackScratch, chosenEntry.data, kInputSnapshotSize);
	slot->playbackRawHeld = chosenEntry.rawHeld;
	slot->playbackRawPressed = chosenEntry.rawPressed;
	slot->playbackRawTouchZone = chosenEntry.rawTouchZone;
	slot->playbackRawValid = chosenEntry.rawValid;
	if (laterPush && chosen == previousEmitted) {
		InputSnapshotHeader header = {};
		memcpy(&header, slot->playbackScratch, sizeof(header));
		header.previousHeld = header.held;
		header.pressed = 0;
		header.released = 0;
		memcpy(slot->playbackScratch, &header, sizeof(header));
	}

	slot->playbackOffset = offset;
	slot->playbackReadSerial = slot->serial;
	slot->playbackEmittedSerial = chosen;
	return slot->playbackScratch;
}

bool GetDelayedRawButtons(byte8* ring, uint16& held, uint16& pressed, uint32* touchZone) {
	auto slot = ring ? FindInputHistorySlot(ring) : nullptr;
	if (!slot || !slot->playbackRawValid) {
		return false;
	}
	held = slot->playbackRawHeld;
	pressed = slot->playbackRawPressed;
	if (touchZone) {
		*touchZone = slot->playbackRawTouchZone;
	}
	return true;
}

// Replaces the memset in the ring clear of CPlStyleActionController_sub_1401E8F80 (dmc3.exe+1E92B5).
void* DoppelgangerInputHistoryClearBuffer(void* buffer, int value, size_t size) {
	auto result = memset(buffer, value, size);
	for (auto& slot : g_inputHistorySlots) {
		if (slot.ring && slot.buffer == buffer) {
			ResetInputHistorySlot(slot);
		}
	}
	return result;
}

void DoppelgangerInputHistoryReset(byte8* ring) {
	if (auto slot = FindInputHistorySlot(ring)) {
		ResetInputHistorySlot(*slot);
	}
}

void FixDoppelgangerInputDelay(bool enable) {
	static bool run = false;
	if (run == enable) {
		return;
	}

	/*
	dmc3.exe+1F8905 - call dmc3.exe+2EDFE0 { Push }
	dmc3.exe+1F8D8E - call dmc3.exe+2EDFE0 { Push }
	dmc3.exe+1F8922 - call dmc3.exe+2EE040 { GetDelayed }
	dmc3.exe+1F8DAB - call dmc3.exe+2EE040 { GetDelayed }
	dmc3.exe+1E92B5 - call memset { ring clear on activation }
	*/
	constexpr uint32 size = 5;
	static byte8* pushAddrs[2]       = {appBaseAddr + 0x1F8905, appBaseAddr + 0x1F8D8E};
	static byte8* getDelayedAddrs[2] = {appBaseAddr + 0x1F8922, appBaseAddr + 0x1F8DAB};
	static byte8* clearAddr          = appBaseAddr + 0x1E92B5;
	static Function pushFunc         = {};
	static Function getDelayedFunc   = {};
	static Function clearFunc        = {};

	if (!run) {
		for (auto addr : pushAddrs) {
			backupHelper.Save(addr, size);
		}
		for (auto addr : getDelayedAddrs) {
			backupHelper.Save(addr, size);
		}
		backupHelper.Save(clearAddr, size);
		pushFunc       = old_CreateFunction(DoppelgangerInputHistoryPush, 0, true, false);
		getDelayedFunc = old_CreateFunction(DoppelgangerInputHistoryGetDelayed, 0, true, false);
		clearFunc      = old_CreateFunction(DoppelgangerInputHistoryClearBuffer, 0, true, false);
	}

	if (enable) {
		for (auto addr : pushAddrs) {
			WriteCall(addr, pushFunc.addr, (size - 5));
		}
		for (auto addr : getDelayedAddrs) {
			WriteCall(addr, getDelayedFunc.addr, (size - 5));
		}
		WriteCall(clearAddr, clearFunc.addr, (size - 5));
	} else {
		for (auto addr : pushAddrs) {
			backupHelper.Restore(addr);
		}
		for (auto addr : getDelayedAddrs) {
			backupHelper.Restore(addr);
		}
		backupHelper.Restore(clearAddr);
	}

	run = enable;
}

// UpdateTeleportEvent_sub_14023C100 (EVENT::TELEPORT) counts its sub-state frames and ramps the
// transition effects (TeleportTransitionTick*) once per call, so the room transition plays faster
// the higher the frame rate. It is stepped at 60 Hz in real time instead.
namespace {

constexpr uint32 kTeleportEventOffset = 0x23C100;
constexpr uint32 kTeleportMaxCatchUpTicks = 4;
constexpr double kTeleportMaxFrameSeconds = 0.1;

using TeleportEventFn = uint64(__fastcall*)(byte8*);
std::unique_ptr<Utility::Detour_t> s_teleportEventHook;
int64 s_teleportLastFrame = 0;
double s_teleportTickDebt = 0.0;

uint64 __fastcall TeleportEventHook(byte8* scene) {
	const auto original = s_teleportEventHook->GetTrampoline<TeleportEventFn>();
	auto& eventData = *reinterpret_cast<EventData*>(scene);

	LARGE_INTEGER freq = {};
	LARGE_INTEGER now = {};
	QueryPerformanceFrequency(&freq);
	QueryPerformanceCounter(&now);

	// Sub-state 0 is the first call of the event and kicks the animation off, so it always runs.
	if (*(scene + 0x24) == 0 || !s_teleportLastFrame || !freq.QuadPart) {
		s_teleportLastFrame = now.QuadPart;
		s_teleportTickDebt = 0.0;
		return original(scene);
	}

	double dt = static_cast<double>(now.QuadPart - s_teleportLastFrame) / static_cast<double>(freq.QuadPart);
	s_teleportLastFrame = now.QuadPart;
	if (dt <= 0.0 || dt > kTeleportMaxFrameSeconds) {
		dt = kVanillaFrameSeconds;
	}

	s_teleportTickDebt += dt;

	uint64 result = 0;
	for (uint32 i = 0; i < kTeleportMaxCatchUpTicks && s_teleportTickDebt >= kVanillaFrameSeconds; i++) {
		s_teleportTickDebt -= kVanillaFrameSeconds;
		result = original(scene);

		// The last tick hands over to another event, which must not be ticked as a teleport.
		if (eventData.event != EVENT::TELEPORT) {
			s_teleportTickDebt = 0.0;
			break;
		}
	}
	s_teleportTickDebt = (std::min)(s_teleportTickDebt, kVanillaFrameSeconds);

	return result;
}

} // namespace

void FixTeleportTransitionSpeed(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	if (!s_teleportEventHook) {
		s_teleportEventHook = std::make_unique<Detour_t>(
			(uintptr_t)appBaseAddr + kTeleportEventOffset, &TeleportEventHook, 0, "UpdateTeleportEvent_sub_14023C100");
	}
	s_teleportEventHook->Toggle(enable);

	run = enable;
}

// Gigapede's crawl steps, idle roar and body wiggle SEs run off per tick counters, so they
// spam at high fps. The step function is stepped at 60 Hz and the other two are thinned out
// by the frame rate scale.
namespace {

constexpr uint32 kCrawlStepsOffset = 0xFFC10;
constexpr uint32 kEnemyPlaySeOffset = 0x2C6D90;
constexpr uint32 kGigapedeSeSites[] = { 0xFC691, 0x1009F2 };
constexpr float kGigapedeDebtEpsilon = 0.999f;

using CrawlStepsFn = void(__fastcall*)(byte8*, int);
using EnemyPlaySeFn = void(__fastcall*)(uint32, uintptr_t, int32, int32, int32);
std::unique_ptr<Utility::Detour_t> s_crawlStepsHook;
std::unique_ptr<Utility::Detour_t> s_enemyPlaySeHook;
float s_crawlStepDebt = 0.0f;
float s_enemyPlaySeDebt[countof(kGigapedeSeSites)] = {};

// dmc3.exe+FFC10 CEm023PlayCrawlSteps_sub_1400FFC10(actor, tier).
void __fastcall CrawlStepsHook(byte8* actor, int tier) {
	const auto original = s_crawlStepsHook->GetTrampoline<CrawlStepsFn>();
	const float m = g_FrameRateTimeMultiplier;

	if (m <= 0.0f) {
		original(actor, tier);
		return;
	}

	const auto displacement = reinterpret_cast<const float*>(actor + 0xC60);
	const float length = std::sqrt(displacement[0] * displacement[0] + displacement[1] * displacement[1] + displacement[2] * displacement[2]) / m;
	tier = length <= 30.0f ? (length > 20.0f ? 1 : 0) : 2;

	s_crawlStepDebt += m;
	for (uint32 i = 0; i < 4 && s_crawlStepDebt >= kGigapedeDebtEpsilon; i++) {
		s_crawlStepDebt -= 1.0f;
		original(actor, tier);
	}
	s_crawlStepDebt = (std::min)(s_crawlStepDebt, 1.0f);
}

// dmc3.exe+2C6D90 EnemyPlaySe_sub_1402C6D90(packedId, pos, type, a4, a5).
void __fastcall EnemyPlaySeHook(uint32 packedId, uintptr_t posPtr, int32 type, int32 a4, int32 a5) {
	const auto original = s_enemyPlaySeHook->GetTrampoline<EnemyPlaySeFn>();
	const auto returnAddress = (uintptr_t)_ReturnAddress();
	const auto base = (uintptr_t)appBaseAddr;
	int site = -1;

	if (returnAddress >= base) {
		const auto offset = static_cast<uint32>(returnAddress - base);
		for (int i = 0; i < (int)countof(kGigapedeSeSites); ++i) {
			if (kGigapedeSeSites[i] == offset) {
				site = i;
				break;
			}
		}
	}

	if (site >= 0) {
		const float m = g_FrameRateTimeMultiplier;
		if (m > 0.0f) {
			s_enemyPlaySeDebt[site] += m;
			if (s_enemyPlaySeDebt[site] < kGigapedeDebtEpsilon) {
				return;
			}
			s_enemyPlaySeDebt[site] -= 1.0f;
			s_enemyPlaySeDebt[site] = (std::min)(s_enemyPlaySeDebt[site], 1.0f);
		}
	}

	original(packedId, posPtr, type, a4, a5);
}

} // namespace

void FixGigapedeSounds(bool enable) {
	using namespace Utility;

	static bool run = false;
	if (run == enable) {
		return;
	}

	if (!s_enemyPlaySeHook) {
		s_enemyPlaySeHook = std::make_unique<Detour_t>(
			(uintptr_t)appBaseAddr + kEnemyPlaySeOffset, &EnemyPlaySeHook, 0, "EnemyPlaySe_sub_1402C6D90");
	}
	s_enemyPlaySeHook->Toggle(enable);

	if (!s_crawlStepsHook) {
		s_crawlStepsHook = std::make_unique<Detour_t>(
			(uintptr_t)appBaseAddr + kCrawlStepsOffset, &CrawlStepsHook, 0, "CEm023PlayCrawlSteps_sub_1400FFC10");
	}
	s_crawlStepsHook->Toggle(enable);

	run = enable;
}

void MenuAnimationFixes(bool enable) {
	static bool run = false;

	// The menu animation hooks install once and stay in, there is no setting to turn them off.
	if (!enable || run) {
		return;
	}

	CrimsonMenuAnimation::InitHooks();
	CrimsonButtonPrompts::InitHooks();

	run = true;
}

void ToggleAllFixes(bool enable) {
	BlendingEffectsSpeedFixes(enable);
	EffectsSpeedFixes(enable);
	BossCamFixes(enable);
	LockOnCamReleaseFixes(enable);
	CameraFollowUpFixes(enable);
	CameraRecenterSpeedFix(enable);
	StaggerGravityInertiaFix(enable);
	CStageSetGateSpawnFix(enable);
	FixEnemyAttackCooldowns(enable);
	FixEnemyBrainTimers(enable);
	FixBloodgoyleStormFormTime(enable);
	FixCStaffRollCredits(enable);
	FixCStageSetSeal(enable);
	FixCPl021Shl01SummonedSwordsInitialTravel(enable);
	FixSecretMissionTimerFPS(enable);
	FixWpNunchakuCerberusCollisions(enable);
	FixGunShotCollisionTicks(enable);
	FixHomingProjectiles(enable);
	FixSpiralRicochetRetrigger(enable);
	FixBlisteringSwordsSpread(enable);
	FixRoundTripHighFPS(enable);
	FixCStageSetHang1Physics(enable);
	FixCStageSetHang2Physics(enable);
	FixDoppelgangerInputDelay(enable);
	FixTeleportTransitionSpeed(enable);
	FixGigapedeSounds(enable);
	MenuAnimationFixes(enable);
}



}