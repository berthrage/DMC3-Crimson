#include <random>

#include "CrimsonFastcallDetours.hpp"
#include "Config.hpp"
#include "Internal.hpp"
#include "File.hpp"
#include "Utility/Detour.hpp"
#include "Global.hpp"
#include "../Core/Core.hpp"
#include <memory>
#include <array>
#include "imgui.h"
#include <cassert>
#include "Vars.hpp"
#include "Actor.hpp"
#include "CrimsonConfig.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonGameplay.hpp"
#include "CrimsonAnimation.hpp"
#include "CrimsonDarkslayer.hpp"
#include "CrimsonShootingStar.hpp"
#include "CrimsonAerialTweaks.hpp"
#include "CrimsonYamato.hpp"
#include "CrimsonGUI.hpp"
#include "SoundRelocations.hpp"
#include "CrimsonTitleScreen.hpp"
#include "CrimsonLiveModels.hpp"
#include "UI/Texture2DD3D11.hpp"
using namespace Utility;
namespace CrimsonFastcallDetours{

 static constexpr auto DANTE_TAUNT_OFFSET() { return 0x1FE860; }
 static constexpr auto VERGIL_TAUNT_OFFSET() { return 0x21A220; }
 static constexpr auto NEVAN_SHL_TRAVEL_UPDATE_OFFSET() { return 0x1D6450; }
 static constexpr auto PLAYER_WEAPON_VISIBLE_OFFSET() { return 0x1FD3E0; }
 static constexpr auto PLAYER_WEAPON_MOTION_GROUP_OFFSET() { return 0x1FD5C0; }
 static constexpr auto PLAYER_WEAPON_IS_EQUIPPED_OFFSET() { return 0x1FD610; }
 static constexpr auto DANTE_MOVES_CONTROLLER_OFFSET() { return 0x1FDF10; }
 static constexpr auto YAMATO_WEAPON_UPDATE_OFFSET() { return 0x22DDD0; }
 static constexpr auto TRIGGER_MOVES_OFFSET() { return 0x1E5B90; }
 static constexpr auto EFC_PUB_OWNER_ACTION_OFFSET() { return 0x8DA10; }
 static constexpr auto PLAY_ANIMATION_OFFSET() { return 0x1EFB90; }
 static constexpr auto CDRAW_LOAD_MODEL_OFFSET() { return 0x89960; }
 static constexpr auto CDRAW_SHADOW_REGISTER_OFFSET() { return 0x8BC60; }
 static constexpr auto CLOTH_LOAD_CHAIN_OFFSET() { return 0x2CA1D0; }
 static constexpr auto CLOTH_SET_BODY_LINKS_OFFSET() { return 0x2CA2F0; }
 static std::unique_ptr<Utility::Detour_t> s_DanteTauntHook;
 static std::unique_ptr<Utility::Detour_t> s_VergilTauntHook;
 static std::unique_ptr<Utility::Detour_t> s_NevanShlTravelUpdateHook;
 static std::unique_ptr<Utility::Detour_t> s_PlayerWeaponVisibleHook;
 static std::unique_ptr<Utility::Detour_t> s_PlayerWeaponMotionGroupHook;
 static std::unique_ptr<Utility::Detour_t> s_PlayerWeaponIsEquippedHook;
 static std::unique_ptr<Utility::Detour_t> s_DanteMovesControllerHook;
 static std::unique_ptr<Utility::Detour_t> s_YamatoWeaponUpdateHook;
 static std::unique_ptr<Utility::Detour_t> s_TriggerMovesHook;
 static std::unique_ptr<Utility::Detour_t> s_EfcPubOwnerActionHook;
 static std::unique_ptr<Utility::Detour_t> s_PlayAnimationHook;
 static std::unique_ptr<Utility::Detour_t> s_CDrawLoadModelHook;
 static std::unique_ptr<Utility::Detour_t> s_CDrawShadowRegisterHook;
 static std::unique_ptr<Utility::Detour_t> s_ClothLoadChainHook;
 static std::unique_ptr<Utility::Detour_t> s_ClothSetBodyLinksHook;
 std::random_device randomDevice;
 std::mt19937 rng(randomDevice());

 /// <summary>
 /// Returns a uniformly distributed random integer in [0, range) using Mersenne Twister.
 /// Please let`s not use rand() for this.
 /// </summary>
 unsigned bounded_rand(unsigned range)
 {
     std::uniform_int_distribution<unsigned> dist(0, range - 1);
     return dist(rng);
 }

 // Swaps the taunt animation bank for the taunt that starts this frame, until the taunt event ends. The controller
 // itself picks the animation out of the bank (Dante by style rank, Vergil by weapon), so leaving it in charge keeps the
 // facing snap, the timers and the enemy-in-sight check that gates the style / DT award intact.
 static void SetTauntBank(PlayerActorDataBase& actorData, uint32 group, byte8* bank, uint32 vanillaFile) {
     if (!bank) {
         bank = File_staticFiles[vanillaFile];
     }
     CrimsonAnimation::SwapArchiveForEvent(reinterpret_cast<byte8*>(&actorData), group, bank);
 }

 static void __fastcall CPlDanteTauntController_sub_1401FE860(byte8* actorBaseAddr) {
     typedef void(__fastcall* DanteTauntTrampoline)(byte8*);
     uintptr_t trampoline_raw = s_DanteTauntHook->GetTrampoline();
     DanteTauntTrampoline trampoline = (DanteTauntTrampoline)trampoline_raw;

     if (!actorBaseAddr) {
         return;
     }

     auto& actorData = *reinterpret_cast<PlayerActorData*>(actorBaseAddr);

     if (activeCrimsonConfig.Visual.moreTauntsAnimations && actorData.recoverState[0] == 0) {
         byte8* bank = bounded_rand(2) ? newTauntDanteAnims1_pl000_00_2 : newTauntDanteAnims2_pl000_00_2;
         SetTauntBank(actorData, MOTION_GROUP_DANTE::TAUNTS, bank, pl000_00_2);
     }

     trampoline(actorBaseAddr);
 }


 static void __fastcall CPlNewVergilTauntController_sub_14021A220(byte8* actorBaseAddr) {
     typedef void(__fastcall* VergilTauntTrampoline)(byte8*);
     uintptr_t trampoline_raw = s_VergilTauntHook->GetTrampoline();
     VergilTauntTrampoline trampoline = (VergilTauntTrampoline)trampoline_raw;

     if (!actorBaseAddr) {
         return;
     }

     auto& actorData = *reinterpret_cast<PlayerActorDataVergil*>(actorBaseAddr);

     if (activeCrimsonConfig.Visual.moreTauntsAnimations && actorData.recoverState[0] == 0) {
         // Beowulf and Force Edge have their own taunt sets; Yamato keeps the vanilla one.
         auto meleeWeaponEquipped = actorData.newWeapons[actorData.activeMeleeWeaponIndex];
         byte8* bank = nullptr;
         if (meleeWeaponEquipped == WEAPON::BEOWULF_VERGIL) {
             bank = newTauntVergilAnims2_pl021_00_2;
         } else if (meleeWeaponEquipped != WEAPON::YAMATO_VERGIL) {
             bank = newTauntVergilAnims1_pl021_00_2;
         }
         SetTauntBank(actorData, MOTION_GROUP_VERGIL::TAUNTS, bank, pl021_00_2);
     }

     trampoline(actorBaseAddr);
 }

 void ModdedTauntDetour() {
 	s_DanteTauntHook =
 		std::make_unique<Utility::Detour_t>(
 			(uintptr_t)appBaseAddr + DANTE_TAUNT_OFFSET(),
 			(uintptr_t)&CPlDanteTauntController_sub_1401FE860,
 			NULL, "dante_taunt_detour");
 	bool res = s_DanteTauntHook->Toggle();
 	assert(res);
 }


 void ModdedTauntVergilDetour() {
     s_VergilTauntHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + VERGIL_TAUNT_OFFSET(),
             (uintptr_t)&CPlNewVergilTauntController_sub_14021A220,
             NULL, "vergil_taunt_detour");
     bool res = s_VergilTauntHook->Toggle();
     assert(res);
 }



 static constexpr auto DAMAGE_CALC_OFFSET() { return 0x088190; }
 static constexpr auto COLLISION_DAMAGE_HITSTOP_TO_PLAYER_OFFSET() { return 0x1ED460; }
 static constexpr auto PLAY_SFX_WITH_POS_BY_TYPE_OFFSET() { return 0x339930; }
 static constexpr auto PLAY_SFX_WITH_POS_OFFSET() { return 0x339320; }
 static constexpr auto UPDATE_ACTOR_LIGHT_OFFSET() { return 0x2EE0B0; }
 static std::unique_ptr<Utility::Detour_t> s_DamageCalcHook;
 static std::unique_ptr<Utility::Detour_t> s_CollisionDmgHitstopToPlayerHook;
 static std::unique_ptr<Utility::Detour_t> s_PlaySFXWithPosByTypeHook;
 static std::unique_ptr<Utility::Detour_t> s_PlaySFXWithPosHook;
 static std::unique_ptr<Utility::Detour_t> s_UpdateActorLightHook;

 static constexpr float kMirageDamageScale = 0.20f;
 static constexpr float kVergilDamageNerfScale = 0.80f;

 struct ScaledHitDamage {
	 DamageData* original;
	 DamageData scaled;
	 float scale;
 };

 static thread_local ScaledHitDamage* s_activeScaledHit = nullptr;

 static PlayerActorData* FindDamagePlayer(byte8* actorBaseAddr) {
	 if (!actorBaseAddr) {
		 return nullptr;
	 }
	 auto* player = reinterpret_cast<PlayerActorData*>(actorBaseAddr);
	 bool known = false;
	 if (activeConfig.Actor.enable) {
		 for (uint64 i = 0; i < g_playerActorBaseAddrs.count; ++i) {
			 if (g_playerActorBaseAddrs[i] == actorBaseAddr) {
				 known = true;
				 break;
			 }
		 }
	 } else if (auto* pool = CrimsonReversedCalls::GetActorPool(); pool && pool[3]) {
		 auto* main = reinterpret_cast<PlayerActorData*>(pool[3]);
		 known = player == main || main->cloneActorBaseAddr == actorBaseAddr;
	 }
	 if (!known) {
		 return nullptr;
	 }
	 if (player->newPlayerIndex >= PLAYER_COUNT || player->newEntityIndex >= ENTITY_COUNT) {
		 DebugLog("Damage hook: invalid player identity (%u, %u)", unsigned(player->newPlayerIndex), unsigned(player->newEntityIndex));
		 return nullptr;
	 }
	 return player;
 }

 void DispatchVergilHitDamage(uintptr_t receiver, DamageData* dmgData, uintptr_t actorAddr60, vec4* hitPos) {
	 if (!dmgData || !actorAddr60) {
		 CrimsonReversedCalls::CallCollisionReceiverDamage(receiver, dmgData, actorAddr60, hitPos);
		 return;
	 }
	 auto* actorAddr = reinterpret_cast<byte8*>(actorAddr60 - 0x60);
	 auto* owner = FindDamagePlayer(actorAddr);
	 if (!owner) {
		 owner = FindDamagePlayer(CrimsonReversedCalls::GetKnownProjectileHitStyleOwner(actorAddr));
	 }
	 float scale = 1.0f;
	 if (owner && owner->character == CHARACTER::VERGIL && !(IsArkham2Actor(*owner) && !arkhamFightData.dantePartner)) {
		 const bool mirageClone = activeConfig.Actor.enable && activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger &&
			 owner->newEntityIndex == ENTITY::CLONE && owner->newIsClone;
		 if (mirageClone) {
			 scale = kMirageDamageScale;
		 } else if (activeCrimsonGameplay.Gameplay.Vergil.damageNerf && !CrimsonDetours::IsJDCReworkDamageData(dmgData)) {
			 scale = kVergilDamageNerfScale;
		 }
	 }
	 if (scale != 1.0f) {
		 ScaledHitDamage hit{ dmgData, *dmgData, scale };
		 hit.scaled.dmgValue *= scale;
		 auto* previousHit = s_activeScaledHit;
		 s_activeScaledHit = &hit;
		 CrimsonReversedCalls::CallCollisionReceiverDamage(receiver, &hit.scaled, actorAddr60, hitPos);
		 s_activeScaledHit = previousHit;
		 return;
	 }
	 CrimsonReversedCalls::CallCollisionReceiverDamage(receiver, dmgData, actorAddr60, hitPos);
 }

 static void __fastcall ApplyDamageCalc_sub_140088190(
     uintptr_t CDamageCalcAddr,
     DamageData* incomingDmgData,
     uintptr_t actorAddr60,
     uintptr_t floatArray) {
	 // This function is called when the game applies the damage calculation for an attack hit.
     // This is a powerful detour, which we can use to modify (almost) every damage application in the game.
     // Known exceptions are: Cerberus 
	 typedef void(__fastcall* DamageCalcTrampoline)(uintptr_t, DamageData*, uintptr_t, uintptr_t);
	 uintptr_t trampoline_raw = s_DamageCalcHook->GetTrampoline();
     DamageCalcTrampoline trampoline = (DamageCalcTrampoline)trampoline_raw;

	 auto* scope = s_activeScaledHit;
	 const bool scaledHit = scope && &scope->scaled == incomingDmgData;
	 DamageData* dmgData = scaledHit ? scope->original : incomingDmgData;

	 // The attacker interface can belong to a projectile, not just a player.
	 const auto actorBaseAddr = actorAddr60 ? actorAddr60 - 0x60 : 0;
	 auto* actorAddr = reinterpret_cast<byte8*>(actorBaseAddr);
	 auto* playerActor = FindDamagePlayer(actorAddr);
	 if (playerActor) CrimsonAerialTweaks::OnTornadoHit(*playerActor, CDamageCalcAddr);
	 bool modified = false;
	 DamageData newDmgData = *dmgData; // copy of the original DmgData pointer so we can modify it without affecting the original struct's parameters
	 const bool shootingStarShl = CrimsonShootingStar::IsTrackedShlAddress(actorBaseAddr);
	 if (playerActor && CrimsonDarkslayer::AdjustDamage(*playerActor, dmgData, newDmgData)) {
		 modified = true;
	 }

	 if (activeCrimsonGameplay.Gameplay.Dante.chargedShotgunLaunches) {
		 // CHARGED SHOTGUN SHL
		 if (((uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.shotgunChargedShl))) {
			 newDmgData.knockbackAnimation = 3;
			 newDmgData.displacement = 30.0f;
			 //newDmgData.dmgValue = 7.0f; // default is 7.0f, for reference, normal shotgun's dmg is 5.0f
			 modified = true;
		 }
		 if (((uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.shotgunChargedShl2))) {
			 newDmgData.knockbackAnimation = 3;
			 modified = true;
		 }

		 // GUN STINGER SHL
		 if (((uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.shotgunGunStingerShl))) {
			 newDmgData.knockbackAnimation = 3;
			 newDmgData.displacement = 20.0f;
			 newDmgData.stun = 30.0f;
			 modified = true;
		 }
		 if (((uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.shotgunGunStingerShl2))) {
			 newDmgData.knockbackAnimation = 3;
			 modified = true;
		 }
	 }

	 // BACKSLIDE 
	 if (dmgData == reinterpret_cast<DamageData*>(appBaseAddr + damageDataOffsets.shotgunShl)) {
		 auto* owner = playerActor ? playerActor : FindDamagePlayer(CrimsonReversedCalls::GetKnownProjectileHitStyleOwner(actorAddr));
		 if (owner && owner->character == CHARACTER::DANTE) {
			 const auto& player = crimsonPlayer[owner->newPlayerIndex];
			 const auto& backslide = owner->newEntityIndex == ENTITY::MAIN ? player.backslide : player.backslideClone;
			 if (backslide.performing) {
				 newDmgData.displacement = 27.0f;
				 newDmgData.dmgValue = 20.0f;
				 modified = true;
			 }
		 }
	 }

	 // ECSTASY/ROSE THROW (NEVAN SHL)
	 if (dmgData == (DamageData*)(appBaseAddr + damageDataOffsets.nevanShl)) {
		 auto& shlActorData = *reinterpret_cast<CPl000Shl10eActor*>(actorAddr60 - 0x60);
		 if (shlActorData.roseMode) {
			 newDmgData.knockbackAnimation = 3; // default is 0
			 newDmgData.dmgValue = 1.0f; // default is 50.0f
			 newDmgData.stun = 80.0f; // default is 60.0f
			 newDmgData.displacement = 60.0f; // default is 0.0f
			 modified = true;
		 }
	 }

	 // SKY LAUNCH
	 if (playerActor && (uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.goldRoyalRelease)) {
		 const auto& player = crimsonPlayer[playerActor->newPlayerIndex];
		 const auto& skyLaunch = playerActor->newEntityIndex == ENTITY::MAIN ? player.skyLaunch : player.skyLaunchClone;
		 if (skyLaunch.executing) {
			 newDmgData.hitStopDuration = 7.0f;
			 newDmgData.stun = 80.0f; // default is 600.0f
			 newDmgData.displacement = 60.0f; // default is 60.0f
			 modified = true;
		 }
	 }

	 // DRIVE & OVERDRIVE SHL (REWORK)
	 if (actorAddr && (uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.driveShl) && activeCrimsonGameplay.Gameplay.Dante.driveRework) {
		 auto& shlActorData = *reinterpret_cast<CPl000Shl02Actor*>(actorAddr);
		 auto* owner = FindDamagePlayer(CrimsonReversedCalls::GetKnownProjectileHitStyleOwner(actorAddr));

		 // Cache the damage level on first hit so subsequent hits on the same projectile
		 // reuse the cached value. damageLevel == 0 means uninitialized.
		 // damageLevel mapping:
		 //   1 = Level 1          (timer < 2.0s)  -> projectile 200, physical 70
		 //   2 = Level 2          (timer >= 2.0s)  -> projectile 300, physical 70
		 //   3 = Level 3          (timer >= 5.0s)  -> projectile 700, physical 70
		 //   4 = QuickDrive       (no OverDrive)  -> projectile 200, physical 60
		 //   5 = QuickDrive+OD    (Part 2/3)      -> projectile  80, physical 60
		 if (shlActorData.damageLevel == 0 && owner) {
			 const auto& player = crimsonPlayer[owner->newPlayerIndex];
			 const auto& drive = owner->newEntityIndex == ENTITY::MAIN ? player.drive : player.driveClone;
			 if (drive.quickInPart2 || drive.quickInPart3)
				 shlActorData.damageLevel = 5;
			 else if (drive.inQuickDrive)
				 shlActorData.damageLevel = 4;
			 else if (drive.levelTimer >= 5.0f)
				 shlActorData.damageLevel = 3;
			 else if (drive.levelTimer >= 2.0f)
				 shlActorData.damageLevel = 2;
			 else
				 shlActorData.damageLevel = 1;
		 }

		 if (shlActorData.damageLevel != 0) {
			 switch (shlActorData.damageLevel) {
			 case 5: newDmgData.dmgValue = 112.0f; break;
			 case 4: newDmgData.dmgValue = 200.0f; break;
			 case 3: newDmgData.dmgValue = 700.0f; break;
			 case 2: newDmgData.dmgValue = 300.0f; break;
			 default: newDmgData.dmgValue = 200.0f; break; // Level 1
			 }
			 modified = true;
		 }
	 }

	 // DRIVE PHYSICAL HIT (DRIVE REWORK)
	 if (playerActor && (uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.drivePhysicalHit) && activeCrimsonGameplay.Gameplay.Dante.driveRework) {
		 const auto& player = crimsonPlayer[playerActor->newPlayerIndex];
		 const auto& drivePhys = playerActor->newEntityIndex == ENTITY::MAIN ? player.drive : player.driveClone;

		 newDmgData.dmgValue = drivePhys.inQuickDrive ? 60.0f : 70.0f;
		 modified = true;
	 }

	 if (playerActor) {
		 const auto& player = crimsonPlayer[playerActor->newPlayerIndex];
		 const bool main = playerActor->newEntityIndex == ENTITY::MAIN;
		 const bool inRisingStar = main ? player.inRisingStar : player.inRisingStarClone;
		 const bool inYamatoHighTime = main ? player.inYamatoHighTime : player.inYamatoHighTimeClone;
		 if (inRisingStar &&
			 ((uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.risingSunHit1) ||
			  (uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.risingSunHit2))) {
			 newDmgData.hitStopDuration = 2.0f;
			 modified = true;
		 }
		 if (inYamatoHighTime && (uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.forceEdgeHighTimeHit)) {
			 newDmgData.hitStopDuration = 1.0f;
			 modified = true;
		 }
	 }

	 // STORM SWORDS
	 if (activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::STORM_SWORDS_MODDED]) {
		 if ((uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.summonedSwordStormSwordsShl)) {
			 newDmgData.knockbackAnimation = 3;
			 newDmgData.displacement = 60.0f;
			 // 		newDmgData.angle = 90.0f; -- sends them to the moon (DMC5-like) if you uncomment and set kb animation to 7 :D - Berthrage
			 // 		newDmgData.knockbackImpact = 23.0f;
			 modified = true;
		 }
	 }

	 // FASTER SUMMONED SWORDS
	 if (!shootingStarShl && activeCrimsonGameplay.Gameplay.General.extramoves && ExpConfig::missionExpDataVergil.unlocks[UNLOCK_VERGIL::SUMMON_SWORDS_LEVEL_4]) {
		 if ((uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.summonedSwordShl)) {
			 newDmgData.dmgValue = 25.0f; // Default is 50.0f, we reduce it to compensate for the increased speed and hit frequency.
			 newDmgData.hitStopDuration = 8.0f; // Default is 3.0f, we increase this to compensate for the frequency of the hits.
			 modified = true;
		 }
	 }

	 if (shootingStarShl) {
		 CrimsonShootingStar::ApplyDamage(actorBaseAddr, *dmgData, newDmgData);
		 modified = true;
	 }

	 if (scaledHit) {
		 newDmgData.dmgValue *= scope->scale;
		 modified = true;
	 }

	 trampoline(CDamageCalcAddr, modified ? &newDmgData : dmgData, actorAddr60, floatArray);  // call the original, then fall through
	 return;
 }

 static uintptr_t __fastcall ApplyColDamageHitstopToCPl_sub_1401ED460(
	 uintptr_t actorAddr60,
	 DamageData* dmgData,
	 uintptr_t enemyActorAddr,
	 vec4* coords) {
     // This function applies the Hitstop feedback to the player itself.   
	 typedef uintptr_t(__fastcall* CollisionDmgHitstopToPlayerTrampoline)(uintptr_t, DamageData*, uintptr_t, vec4*);
	 uintptr_t trampoline_raw = s_CollisionDmgHitstopToPlayerHook->GetTrampoline();
	 CollisionDmgHitstopToPlayerTrampoline trampoline = (CollisionDmgHitstopToPlayerTrampoline)trampoline_raw;
     uintptr_t res = NULL;

	 if (!actorAddr60) {
		 return res;
	 }
	 auto* playerActor = FindDamagePlayer(reinterpret_cast<byte8*>(actorAddr60 - 0x60));
	 if (!playerActor) {
		 return trampoline(actorAddr60, dmgData, enemyActorAddr, coords);
	 }
	 auto playerIndex = playerActor->newPlayerIndex;
	 auto entityIndex = playerActor->newEntityIndex;
	 auto& inRisingStar = (entityIndex == 0) ? crimsonPlayer[playerIndex].inRisingStar :
		 crimsonPlayer[playerIndex].inRisingStarClone;
	 auto& inYamatoHighTime = (entityIndex == 0) ? crimsonPlayer[playerIndex].inYamatoHighTime :
		 crimsonPlayer[playerIndex].inYamatoHighTimeClone;
	 
	 DamageData newDmgData = *dmgData; // copy of the original DmgData pointer so we can modify it without affecting the original struct's parameters

	 // RISING STAR
	 if ((uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.risingSunHit1)) {
		 if (inRisingStar) {
			 newDmgData.hitStopDuration = 2.0f;
		 }
	 }
	 if ((uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.risingSunHit2)) {
		 if (inRisingStar) {
			 newDmgData.hitStopDuration = 2.0f;
		 }
	 }

	 // YAMATO HIGH TIME
	 if ((uintptr_t)dmgData == (uintptr_t)(appBaseAddr + damageDataOffsets.forceEdgeHighTimeHit)) {
		 if (inYamatoHighTime) {
			 newDmgData.hitStopDuration = 1.0f;
		 }
	 }
	 

	 res = trampoline(actorAddr60, &newDmgData, enemyActorAddr, coords);  // call the original, then fall through
	 return res;
 }

 void ModdedDamageCalcDetour() {
	 s_DamageCalcHook =
		 std::make_unique<Utility::Detour_t>(
			 (uintptr_t)appBaseAddr + DAMAGE_CALC_OFFSET(),
			 (uintptr_t)&ApplyDamageCalc_sub_140088190,
			 NULL, "damage_calc_detour");
	 bool res = s_DamageCalcHook->Toggle();
	 assert(res);
 }

 void ModdedCollisionDmgHitstopToPlayerDetour() {
	 s_CollisionDmgHitstopToPlayerHook =
		 std::make_unique<Utility::Detour_t>(
			 (uintptr_t)appBaseAddr + COLLISION_DAMAGE_HITSTOP_TO_PLAYER_OFFSET(),
			 (uintptr_t)&ApplyColDamageHitstopToCPl_sub_1401ED460,
			 NULL, "collision_dmg_hitstop_to_player_detour");
	 bool res = s_CollisionDmgHitstopToPlayerHook->Toggle();
	 assert(res);
 }


 static uintptr_t __fastcall PlaySFXWithPosByType_sub_140339930(uintptr_t fileAddr, uint32 index, uintptr_t posPtr, uint32 type) {
     typedef uintptr_t(__fastcall* PlaySFXWithPosByTypeTrampoline)(uintptr_t, uint32, uintptr_t, uint32);
     uintptr_t trampoline_raw = s_PlaySFXWithPosByTypeHook->GetTrampoline();
     PlaySFXWithPosByTypeTrampoline trampoline = (PlaySFXWithPosByTypeTrampoline)trampoline_raw;

	 // Motion event of a Darkslayer move whose slash sounds come from CrimsonSDL. ByType carries the
	 // weapon sound types (11 Yamato, 13 Force Edge...), never the voice. Yamato 2..5 are the sheath
	 // draw / click / slide sounds and keep playing, only the slashes (0, 1, 15) are replaced.
	 bool muteMotionWeaponSfx = g_muteNextMotionWeaponSfx;
	 g_muteNextMotionWeaponSfx = false;
	 bool yamatoSheathSfx = type == 11 && index >= 2 && index <= 5;
	 if (muteMotionWeaponSfx && !yamatoSheathSfx) {
		 return 0;
	 }

	 // NEW RISING STAR / YAMATO HIGH TIME SFX
	 // The stack probe below faults on unrelated callers, so gate it first.
	 bool anyInRisingStar = false;
	 bool anyInYamatoHighTime = false;
	 for (uint8 i = 0; i < PLAYER_COUNT; ++i) {
		 anyInRisingStar |= crimsonPlayer[i].inRisingStar || crimsonPlayer[i].inRisingStarClone;
		 anyInYamatoHighTime |= crimsonPlayer[i].inYamatoHighTime || crimsonPlayer[i].inYamatoHighTimeClone;
	 }
	 bool risingStarSfx = type == 12 && anyInRisingStar;
	 bool yamatoHighTimeSfx = type == 13 && anyInYamatoHighTime;
	 if (!risingStarSfx && !yamatoHighTimeSfx) {
		 return trampoline(fileAddr, index, posPtr, type);
	 }

	 bool drop = false;
	 __try {
		 if (posPtr < 0x190000) {
			 volatile uintptr_t actorBase = (uintptr_t)posPtr + 0x40;
			 auto actorPtrPtr = reinterpret_cast<volatile PlayerActorData**>(actorBase);
			 volatile PlayerActorData* actorPtr = *actorPtrPtr; // may fault -> caught below
			 if (actorPtr) {
				 auto& actorData = *actorPtr;
				 auto& inRisingStar = (actorData.newEntityIndex == 0) ? crimsonPlayer[actorData.newPlayerIndex].inRisingStar :
					 crimsonPlayer[actorData.newPlayerIndex].inRisingStarClone;
				 if (risingStarSfx && inRisingStar && actorData.action == ACTION_VERGIL::BEOWULF_RISING_SUN) {
					 type = 11;
				 }
				 auto& inYamatoHighTime = (actorData.newEntityIndex == 0) ? crimsonPlayer[actorData.newPlayerIndex].inYamatoHighTime :
					 crimsonPlayer[actorData.newPlayerIndex].inYamatoHighTimeClone;
				 // Grounded High Time only, swapping Force Edge sounds for Upper Slash 2's.
				 if (yamatoHighTimeSfx && inYamatoHighTime && actorData.character == CHARACTER::VERGIL &&
					 actorData.action == ACTION_VERGIL::YAMATO_FORCE_EDGE_HIGH_TIME) {
					 type = 11;
					 if (index == 9) {
						 index = 1;
					 }
					 else if (index == 1) {
						 index = 5;
					 }
					 else if (index == 16) {
						 drop = true;
					 }
				 }
			 }
		 }
	 }
	 __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION
			   ? EXCEPTION_EXECUTE_HANDLER
			   : EXCEPTION_CONTINUE_SEARCH) {
		 // Malformed posPtr / actor chain - swallow the fault and continue.
	 }
	 if (drop) {
		 return 0;
	 }
     return trampoline(fileAddr, index, posPtr, type);
 }

 void ModdedPlaySFXWithPosByTypeDetour() {
     s_PlaySFXWithPosByTypeHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + PLAY_SFX_WITH_POS_BY_TYPE_OFFSET(),
             (uintptr_t)&PlaySFXWithPosByType_sub_140339930,
             NULL, "play_sfx_with_pos_by_type_detour");
     bool res = s_PlaySFXWithPosByTypeHook->Toggle();
     assert(res);
 }


 // The motion dispatcher passes three zeroed dwords on the stack after pos, so every slot is forwarded as is.
 static uintptr_t __fastcall PlaySFXWithPos_sub_140339320(uintptr_t fileAddr, uintptr_t channel, uintptr_t index,
     uintptr_t posPtr, uintptr_t arg5, uintptr_t arg6, uintptr_t arg7) {
     typedef uintptr_t(__fastcall* PlaySFXWithPosTrampoline)(uintptr_t, uintptr_t, uintptr_t, uintptr_t,
         uintptr_t, uintptr_t, uintptr_t);
     uintptr_t trampoline_raw = s_PlaySFXWithPosHook->GetTrampoline();
     auto trampoline = (PlaySFXWithPosTrampoline)trampoline_raw;

	 bool muteMotionWeaponSfx = g_muteNextMotionWeaponSfx;
	 g_muteNextMotionWeaponSfx = false;
	 // Weapon channels only, the voice on COMMON and the footsteps keep playing.
	 const uint8 slot = (uint8)channel;
	 if (muteMotionWeaponSfx && slot >= CHANNEL::STYLE_WEAPON && slot <= CHANNEL::WEAPON4) {
		 return 0;
	 }
     return trampoline(fileAddr, channel, index, posPtr, arg5, arg6, arg7);
 }

 void ModdedPlaySFXWithPosDetour() {
     s_PlaySFXWithPosHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + PLAY_SFX_WITH_POS_OFFSET(),
             (uintptr_t)&PlaySFXWithPos_sub_140339320,
             NULL, "play_sfx_with_pos_detour");
     bool res = s_PlaySFXWithPosHook->Toggle();
     assert(res);
 }


 static uintptr_t __fastcall CPl000Shl10eNevanShlTravelUpdate_sub_1401D6450(uintptr_t shlActorAddr) {
     typedef uintptr_t(__fastcall* NevanShlTravelUpdateTrampoline)(uintptr_t);
     uintptr_t trampoline_raw = s_NevanShlTravelUpdateHook->GetTrampoline();
     NevanShlTravelUpdateTrampoline trampoline = (NevanShlTravelUpdateTrampoline)trampoline_raw;

	 // ROSE SHL TRAVEL ARC (GRAVITY)
     auto& shlActorData = *reinterpret_cast<CPl000Shl10eActor*>(shlActorAddr);
	 if (shlActorData.roseMode) {
		// Start with some speed
		 shlActorData.travelTime = 3.7f;
		 // Add gravity
		 shlActorData.travelVelocity.y -= 1.5f * (CrimsonClock::DeltaTime() * (shlActorData.speed / g_FrameRateTimeMultiplier));
	 }

     return trampoline(shlActorAddr);
 }

 void ModdedNevanShlTravelUpdateDetour() {
     s_NevanShlTravelUpdateHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + NEVAN_SHL_TRAVEL_UPDATE_OFFSET(),
             (uintptr_t)&CPl000Shl10eNevanShlTravelUpdate_sub_1401D6450,
             NULL, "nevan_shl_travel_update_detour");
     bool res = s_NevanShlTravelUpdateHook->Toggle();
     assert(res);
 }


 // Ecstasy runs on the Cerberus swing, which makes the game show the Cerberus weapon model for the
 // whole move no matter what is equipped. Every weapon object asks these two questions each frame:
 // whether its model is drawn, and whether the running animation owns its attach pose (+0x118).
 struct PlayerWeaponModelOverride {
     bool swap;        // true when Ecstasy should answer for this weapon
     bool equipped;    // true for the equipped melee weapon, false for Cerberus
 };

 static PlayerWeaponModelOverride GetEcstasyWeaponModelOverride(uintptr_t weaponAddr) {
     PlayerWeaponModelOverride result{ false, false };

     auto* weapon = reinterpret_cast<WeaponData*>(weaponAddr);
     if (!weapon || !weapon->actorBaseAddr) {
         return result;
     }
     auto& actorData = *reinterpret_cast<PlayerActorData*>(weapon->actorBaseAddr);
     if (actorData.character == CHARACTER::VERGIL) {
         if (!CrimsonShootingStar::IsWeaponModelActive(actorData)) {
             return result;
         }
         auto activeIndex = actorData.activeMeleeWeaponIndex;
         if (activeIndex >= MELEE_WEAPON_COUNT_VERGIL) {
             return result;
         }
         auto equippedWeapon = static_cast<uint8>(WEAPON::YAMATO_VERGIL + activeIndex);
         if (weapon->weapon == equippedWeapon) {
             result.swap = true;
             result.equipped = true;
         } else if (weapon->weapon == WEAPON::YAMATO_VERGIL) {
             result.swap = true;
         }
         return result;
     }
     if (!CrimsonGameplay::IsEcstasyWeaponModelActive(actorData)) {
         return result;
     }

     // The Actor System relocates the game's weapon slot array to newWeapons, and the weapon objects
     // read the same one, so the equipped melee weapon has to come from whichever array is live.
     auto* weaponSlots = activeConfig.Actor.enable ? actorData.newWeapons : actorData.weapons;
     auto meleeWeaponIndex = actorData.meleeWeaponIndex;
     if (meleeWeaponIndex >= (activeConfig.Actor.enable ? 10u : 5u)) {
         return result;
     }
     auto equippedMeleeWeapon = weaponSlots[meleeWeaponIndex];
     if (weapon->weapon == equippedMeleeWeapon) {
         result.swap = true;
         result.equipped = true;
     } else if (weapon->weapon == WEAPON::CERBERUS) {
         result.swap = true;
     }
     return result;
 }

 // CPlayerWeapon::IsVisible - decides whether this weapon object is drawn this frame.
 static uint8 __fastcall PlayerWeaponIsVisible_sub_1401FD3E0(uintptr_t weaponAddr, uint8 state) {
     typedef uint8(__fastcall* PlayerWeaponIsVisibleTrampoline)(uintptr_t, uint8);
     uintptr_t trampoline_raw = s_PlayerWeaponVisibleHook->GetTrampoline();
     PlayerWeaponIsVisibleTrampoline trampoline = (PlayerWeaponIsVisibleTrampoline)trampoline_raw;

      bool darkslayerSwap = false;
      bool darkslayerVisible = false;
      if (CrimsonDarkslayer::GetWeaponModelOverride(weaponAddr, darkslayerSwap, darkslayerVisible)) {
          return darkslayerVisible ? 1 : 0;
      }

     auto modelOverride = GetEcstasyWeaponModelOverride(weaponAddr);
     if (modelOverride.swap) {
         return modelOverride.equipped;
     }
     return trampoline(weaponAddr, state);
 }

 // CPlayerWeapon::UsesMotionGroup - true when the running animation drives this weapon's attach pose
 // instead of the default in-hand pose. Ecstasy hands the Cerberus pose to the equipped weapon.
 static bool __fastcall PlayerWeaponUsesMotionGroup_sub_1401FD5C0(uintptr_t weaponAddr) {
     typedef bool(__fastcall* PlayerWeaponUsesMotionGroupTrampoline)(uintptr_t);
     uintptr_t trampoline_raw = s_PlayerWeaponMotionGroupHook->GetTrampoline();
     PlayerWeaponUsesMotionGroupTrampoline trampoline = (PlayerWeaponUsesMotionGroupTrampoline)trampoline_raw;

      bool darkslayerSwap = false;
      bool darkslayerVisible = false;
      if (CrimsonDarkslayer::GetWeaponModelOverride(weaponAddr, darkslayerSwap, darkslayerVisible)) {
          // False gives the weapon the default back attach, which is where it belongs while Yamato is out.
          return false;
      }

     if (GetEcstasyWeaponModelOverride(weaponAddr).equipped) {
         return true;
     }
     if (!trampoline(weaponAddr)) {
         return false;
     }
     CrimsonDarkslayer::RefreshNevanPoseOnUnstow(weaponAddr);
     return true;
 }

 void EcstasyWeaponModelDetour() {
     s_PlayerWeaponVisibleHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + PLAYER_WEAPON_VISIBLE_OFFSET(),
             (uintptr_t)&PlayerWeaponIsVisible_sub_1401FD3E0,
             NULL, "player_weapon_visible_detour");
     bool res = s_PlayerWeaponVisibleHook->Toggle();
     assert(res);

     s_PlayerWeaponMotionGroupHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + PLAYER_WEAPON_MOTION_GROUP_OFFSET(),
             (uintptr_t)&PlayerWeaponUsesMotionGroup_sub_1401FD5C0,
             NULL, "player_weapon_motion_group_detour");
     res = s_PlayerWeaponMotionGroupHook->Toggle();
     assert(res);
 }

 // dmc3.exe+1FDF10 - 40 55 - push rbp
 // The Dante moves controller runs the action switch. Darkslayer actions have no case there, so this
 // answers them instead of letting the default return to neutral.
 static void __fastcall CPlDanteMovesController_sub_1401FDF10(byte8* actorBaseAddr, int64 movePart, int64 a3) {
     typedef void(__fastcall* DanteMovesControllerTrampoline)(byte8*, int64, int64);
     uintptr_t trampoline_raw = s_DanteMovesControllerHook->GetTrampoline();
     DanteMovesControllerTrampoline trampoline = (DanteMovesControllerTrampoline)trampoline_raw;

     if (CrimsonDarkslayer::Dispatch(actorBaseAddr, movePart)) {
         return;
     }
     // Native air move cases, Tornado included, only run on part 1.
     const bool aerialPart = movePart == 1;
     if (aerialPart) {
         CrimsonAerialTweaks::PrepareMovesController(actorBaseAddr);
     }
     trampoline(actorBaseAddr, movePart, a3);
     if (aerialPart) {
         CrimsonAerialTweaks::FinishMovesController(actorBaseAddr);
     }
     CrimsonDarkslayer::AfterMovesController(actorBaseAddr, movePart);
 }

 // dmc3.exe+22DDD0 - 40 55 - push rbp
 // The Yamato weapon update. Darkslayer instances get the Darkslayer prep/finish
 // Vergil's own weapon only gets the High Time blade turn.
 static void __fastcall CPlWpNewVergilSword_Update_sub_14022DDD0(byte8* weaponAddr) {
     typedef void(__fastcall* YamatoWeaponUpdateTrampoline)(byte8*);
     uintptr_t trampoline_raw = s_YamatoWeaponUpdateHook->GetTrampoline();
     YamatoWeaponUpdateTrampoline trampoline = (YamatoWeaponUpdateTrampoline)trampoline_raw;

     if (!CrimsonDarkslayer::IsYamatoWeapon((uintptr_t)weaponAddr)) {
         trampoline(weaponAddr);
         CrimsonYamato::ApplyYamatoHighTimeBladeTurn(weaponAddr);
         return;
     }
     CrimsonDarkslayer::PrepareYamatoUpdate(weaponAddr);
     trampoline(weaponAddr);
     CrimsonDarkslayer::FinishYamatoUpdate(weaponAddr);
 }

 // dmc3.exe+1E5B90 - 40 55 - push rbp
 static uint8 __fastcall CPlTriggerMoves_sub_1401E5B90(byte8* actorBaseAddr) {
     typedef uint8(__fastcall* TriggerMovesTrampoline)(byte8*);
     uintptr_t trampoline_raw = s_TriggerMovesHook->GetTrampoline();
     TriggerMovesTrampoline trampoline = (TriggerMovesTrampoline)trampoline_raw;

     // Masking the action so CPlTriggerMoves doesn't treat us as Rave 1 and chain into Rave 2.
     uint8 masked = CrimsonShootingStar::BeginTriggerMoves(actorBaseAddr);
     auto aerialScope = CrimsonAerialTweaks::BeginTriggerMoves(actorBaseAddr);
     CrimsonAerialTweaks::BeginRepeatInput(actorBaseAddr);
     uint8 result = CrimsonDarkslayer::TriggerMoves(actorBaseAddr, trampoline);
     CrimsonAerialTweaks::EndRepeatInput(actorBaseAddr);
     CrimsonAerialTweaks::EndTriggerMoves(actorBaseAddr, aerialScope);
     CrimsonShootingStar::EndTriggerMoves(actorBaseAddr, masked, result);
     return result;
 }

 // dmc3.exe+8DA10 - 48 89 5C 24 08 - mov [rsp+08],rbx
 // CEfcPub_IsOwnerActionAlive_sub_14008DA10, Vergil's Darkslayer and Yamato High Time effects live while the owner runs the matching action
 static bool __fastcall CEfcPub_IsOwnerActionAlive_sub_14008DA10(byte8* pub, byte8* actorBaseAddr, uint8 expectedAction) {
     typedef bool(__fastcall* EfcPubOwnerActionTrampoline)(byte8*, byte8*, uint8);
     uintptr_t trampoline_raw = s_EfcPubOwnerActionHook->GetTrampoline();
     EfcPubOwnerActionTrampoline trampoline = (EfcPubOwnerActionTrampoline)trampoline_raw;

     bool alive = false;
     if (actorBaseAddr && CrimsonYamato::GetYamatoHighTimeEffectAlive(*reinterpret_cast<PlayerActorData*>(actorBaseAddr), (uintptr_t)pub, expectedAction, alive)) {
         return alive;
     }
     if (actorBaseAddr && CrimsonDarkslayer::GetEffectAlive(*reinterpret_cast<PlayerActorData*>(actorBaseAddr), (uintptr_t)pub, alive)) {
         return alive;
     }

     uint8 vergilAction = 0;
     if (actorBaseAddr &&
         CrimsonDarkslayer::GetVergilEffectAction(*reinterpret_cast<PlayerActorData*>(actorBaseAddr), vergilAction)) {
         return vergilAction == expectedAction;
     }
     return trampoline(pub, actorBaseAddr, expectedAction);
 }

 // dmc3.exe+1FD610 - 40 53 - push rbx
 // Every weapon asks whether it is equipped, and the Yamato instance never sits in a weapon slot, so
 // it gets answered here while it should be drawn.
 static bool __fastcall PlayerWeaponIsEquipped_sub_1401FD610(uintptr_t weaponAddr) {
     typedef bool(__fastcall* PlayerWeaponIsEquippedTrampoline)(uintptr_t);
     uintptr_t trampoline_raw = s_PlayerWeaponIsEquippedHook->GetTrampoline();
     PlayerWeaponIsEquippedTrampoline trampoline = (PlayerWeaponIsEquippedTrampoline)trampoline_raw;

     bool equipped = trampoline(weaponAddr);
     if (CrimsonDarkslayer::ShouldDrawYamato(weaponAddr)) {
         return true;
     }
     return equipped;
 }

 void DarkslayerDetours() {
     s_DanteMovesControllerHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + DANTE_MOVES_CONTROLLER_OFFSET(),
             (uintptr_t)&CPlDanteMovesController_sub_1401FDF10,
             NULL, "darkslayer_dante_moves_detour");
     bool res = s_DanteMovesControllerHook->Toggle();
     assert(res);

     s_YamatoWeaponUpdateHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + YAMATO_WEAPON_UPDATE_OFFSET(),
             (uintptr_t)&CPlWpNewVergilSword_Update_sub_14022DDD0,
             NULL, "darkslayer_yamato_update_detour");
     res = s_YamatoWeaponUpdateHook->Toggle();
     assert(res);

     s_TriggerMovesHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + TRIGGER_MOVES_OFFSET(),
             (uintptr_t)&CPlTriggerMoves_sub_1401E5B90,
             NULL, "darkslayer_trigger_moves_detour");
     res = s_TriggerMovesHook->Toggle();
     assert(res);

     s_PlayerWeaponIsEquippedHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + PLAYER_WEAPON_IS_EQUIPPED_OFFSET(),
             (uintptr_t)&PlayerWeaponIsEquipped_sub_1401FD610,
             NULL, "darkslayer_yamato_equipped_detour");
     res = s_PlayerWeaponIsEquippedHook->Toggle();
     assert(res);

     s_EfcPubOwnerActionHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + EFC_PUB_OWNER_ACTION_OFFSET(),
             (uintptr_t)&CEfcPub_IsOwnerActionAlive_sub_14008DA10,
             NULL, "darkslayer_efc_pub_owner_action_detour");
     res = s_EfcPubOwnerActionHook->Toggle();
     assert(res);
 }

 // dmc3.exe+1EFB90 - 48 89 5C 24 08 - mov [rsp+08],rbx
 static void __fastcall PlayAnimation_sub_1401EFB90(byte8* actorBaseAddr, uint32 group, uint32 index, float initialFrame,
     uint8 loopMode, uint8 blendFlag, uint8 blendFrames) {
     typedef void(__fastcall* PlayAnimationTrampoline)(byte8*, uint32, uint32, float, uint8, uint8, uint8);
     uintptr_t trampoline_raw = s_PlayAnimationHook->GetTrampoline();
     PlayAnimationTrampoline trampoline = (PlayAnimationTrampoline)trampoline_raw;

     CrimsonAnimation::OnPlayAnimation(actorBaseAddr, group, index);
     CrimsonDarkslayer::OnPlayAnimation(actorBaseAddr);
     trampoline(actorBaseAddr, group, index, initialFrame, loopMode, blendFlag, blendFrames);
 }

 void PlayAnimationDetour() {
     s_PlayAnimationHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + PLAY_ANIMATION_OFFSET(),
             (uintptr_t)&PlayAnimation_sub_1401EFB90,
             NULL, "play_animation_detour");
     bool res = s_PlayAnimationHook->Toggle();
     assert(res);
 }

 // CDraw vtbl+0x50, dmc3.exe+89960
 static char __fastcall CDraw_LoadModel_sub_140089960(uintptr_t cdraw, byte8* model, byte8* tex) {
     typedef char(__fastcall* CDrawLoadModelTrampoline)(uintptr_t, byte8*, byte8*);
     uintptr_t trampoline_raw = s_CDrawLoadModelHook->GetTrampoline();
     CDrawLoadModelTrampoline trampoline = (CDrawLoadModelTrampoline)trampoline_raw;

     const uint32 field10 = *reinterpret_cast<uint32*>(cdraw + 0x10);
     char result = trampoline(cdraw, model, tex);
     CrimsonLiveModels::OnLoadModel(cdraw, model, tex, field10, result != 0);
     return result;
 }

 // CDrawShadow vtbl+0x8, dmc3.exe+8BC60
 static char __fastcall CDrawShadow_Register_sub_14008BC60(uintptr_t shadow, uintptr_t internal, byte8* file) {
     typedef char(__fastcall* CDrawShadowRegisterTrampoline)(uintptr_t, uintptr_t, byte8*);
     uintptr_t trampoline_raw = s_CDrawShadowRegisterHook->GetTrampoline();
     CDrawShadowRegisterTrampoline trampoline = (CDrawShadowRegisterTrampoline)trampoline_raw;

     char result = trampoline(shadow, internal, file);
     CrimsonLiveModels::OnShadowRegister(shadow, internal, file, result != 0);
     return result;
 }

 // Cloth chain, dmc3.exe+2CA1D0
 static uint64 __fastcall ClothLoadChain_sub_1402CA1D0(uintptr_t chain, uintptr_t pool, byte8* file, uint32 index) {
     typedef uint64(__fastcall* ClothLoadChainTrampoline)(uintptr_t, uintptr_t, byte8*, uint32);
     uintptr_t trampoline_raw = s_ClothLoadChainHook->GetTrampoline();
     ClothLoadChainTrampoline trampoline = (ClothLoadChainTrampoline)trampoline_raw;

     uint64 result = trampoline(chain, pool, file, index);
     CrimsonLiveModels::OnClothLoadChain(chain, pool, file, index);
     return result;
 }

 // Cloth body links, dmc3.exe+2CA2F0
 static uint64 __fastcall ClothSetBodyLinks_sub_1402CA2F0(uintptr_t chain, uintptr_t a2, uintptr_t a3, uintptr_t a4, uint32 a5) {
     typedef uint64(__fastcall* ClothSetBodyLinksTrampoline)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, uint32);
     uintptr_t trampoline_raw = s_ClothSetBodyLinksHook->GetTrampoline();
     ClothSetBodyLinksTrampoline trampoline = (ClothSetBodyLinksTrampoline)trampoline_raw;

     uint64 result = trampoline(chain, a2, a3, a4, a5);
     CrimsonLiveModels::OnClothSetBodyLinks(chain, a2, a3, a4, a5);
     return result;
 }

 void LiveModelsDetours() {
     s_CDrawLoadModelHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + CDRAW_LOAD_MODEL_OFFSET(),
             (uintptr_t)&CDraw_LoadModel_sub_140089960,
             NULL, "cdraw_load_model_detour");
     bool res = s_CDrawLoadModelHook->Toggle();
     assert(res);

     s_CDrawShadowRegisterHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + CDRAW_SHADOW_REGISTER_OFFSET(),
             (uintptr_t)&CDrawShadow_Register_sub_14008BC60,
             NULL, "cdraw_shadow_register_detour");
     res = s_CDrawShadowRegisterHook->Toggle();
     assert(res);

     s_ClothLoadChainHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + CLOTH_LOAD_CHAIN_OFFSET(),
             (uintptr_t)&ClothLoadChain_sub_1402CA1D0,
             NULL, "cloth_load_chain_detour");
     res = s_ClothLoadChainHook->Toggle();
     assert(res);

     s_ClothSetBodyLinksHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + CLOTH_SET_BODY_LINKS_OFFSET(),
             (uintptr_t)&ClothSetBodyLinks_sub_1402CA2F0,
             NULL, "cloth_set_body_links_detour");
     res = s_ClothSetBodyLinksHook->Toggle();
     assert(res);
 }

 static bool __fastcall UpdateActorLight_sub_1402EE0B0(byte8* light, float delta) {
     typedef bool(__fastcall* UpdateActorLightTrampoline)(byte8*, float);
     uintptr_t trampoline_raw = s_UpdateActorLightHook->GetTrampoline();
     UpdateActorLightTrampoline trampoline = (UpdateActorLightTrampoline)trampoline_raw;

     // Fresh lights have timer 0 and no matrix yet, if the first tick lands with speed 0 (cutscene freeze right after
     // CreateMainActor) the game transforms through a null matrix at dmc3.exe+2EE211 and crashes.
     if (!*reinterpret_cast<byte8**>(light + 0xA0)) {
         return false;
     }
     return trampoline(light, delta);
 }

 void UpdateActorLightDetour() {
     s_UpdateActorLightHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + UPDATE_ACTOR_LIGHT_OFFSET(),
             (uintptr_t)&UpdateActorLight_sub_1402EE0B0,
             NULL, "update_actor_light_detour");
     bool res = s_UpdateActorLightHook->Toggle();
     assert(res);
 }

 static constexpr auto TITLE_STEP_OFFSET() { return 0x2431B0; }
 static std::unique_ptr<Utility::Detour_t> s_TitleStepHook;

 // CSceneStartMenu's title step, runs every frame while we're on CUIDTitle
 static void __fastcall CSceneStartMenu_TitleStep_sub_1402431B0(void* titleStep) {
     typedef void(__fastcall* TitleStepTrampoline)(void*);
     uintptr_t trampoline_raw = s_TitleStepHook->GetTrampoline();
     TitleStepTrampoline trampoline = (TitleStepTrampoline)trampoline_raw;

     if (CrimsonTitleScreen::OnTitleStep(titleStep)) {
         return;
     }
     trampoline(titleStep);
     GUI_OnTitleStep(titleStep);
 }

 void TitleStepDetour() {
     s_TitleStepHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + TITLE_STEP_OFFSET(),
             (uintptr_t)&CSceneStartMenu_TitleStep_sub_1402431B0,
             NULL, "title_step_detour");
     bool res = s_TitleStepHook->Toggle();
     assert(res);
 }

 static constexpr auto GAME_PLATFORM_SHUTDOWN_OFFSET() { return 0x48010; }
 static std::unique_ptr<Utility::Detour_t> s_GamePlatformShutdownHook;

 // dmc3.exe+48010 - 40 53 - push rbx
 // Windows/input/session cleanup ending in SteamAPI_Shutdown, runs before CRT teardown
 static void __fastcall GamePlatformShutdown_sub_140048010() {
     typedef void(__fastcall* GamePlatformShutdownTrampoline)();
     uintptr_t trampoline_raw = s_GamePlatformShutdownHook->GetTrampoline();
     auto trampoline = reinterpret_cast<GamePlatformShutdownTrampoline>(trampoline_raw);

     static bool logged = false;
     if (!logged) {
         logged = true;
         Log("%s reached, releasing overlay textures", FUNC_NAME);
     }
     Texture2DD3D11::ReleaseForShutdown();
     trampoline();
 }

 void GamePlatformShutdownDetour() {
     s_GamePlatformShutdownHook =
         std::make_unique<Utility::Detour_t>(
             (uintptr_t)appBaseAddr + GAME_PLATFORM_SHUTDOWN_OFFSET(),
             reinterpret_cast<uintptr_t>(&GamePlatformShutdown_sub_140048010),
             NULL, "game_platform_shutdown_detour");
     if (!s_GamePlatformShutdownHook->Toggle(true)) {
         Log("GamePlatformShutdown: couldn't hook dmc3.exe+48010");
     }
 }

 void InitDetours() {
     ModdedTauntDetour();
     ModdedTauntVergilDetour();
     ModdedDamageCalcDetour();
	 ModdedCollisionDmgHitstopToPlayerDetour();
     ModdedPlaySFXWithPosByTypeDetour();
     ModdedPlaySFXWithPosDetour();
     ModdedNevanShlTravelUpdateDetour();
     EcstasyWeaponModelDetour();
     DarkslayerDetours();
     PlayAnimationDetour();
     UpdateActorLightDetour();
     TitleStepDetour();
     LiveModelsDetours();
     GamePlatformShutdownDetour();
 }
}

