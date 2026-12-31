// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include "CrimsonEnemyAITarget.hpp"
#include "CrimsonStageInteraction.hpp"
#include "CrimsonBlendingEffects.hpp"
#include "CrimsonCostume.hpp"
#include "CrimsonMenuInput.hpp"
#include "CrimsonMouseMenu.hpp"
#include "Core/Core.hpp"
#include "Core/Input.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonFastcallDetours.hpp"
#include "DMC3Input.hpp"
#include "CrimsonSDL.hpp"
#include "File.hpp"
#include "FMOD.hpp"
#include "Graphics.hpp"
#include "Hooks.hpp"
#include "Internal.hpp"
#include "Memory.hpp"
#include "Model.hpp"
#include "CrimsonPatches.hpp"
#include "CrimsonGameplay.hpp"
#include "Actor.hpp"
#include "ActorBase.hpp"
#include "ActorRelocations.hpp"
#include "Arcade.hpp"
#include "BossRush.hpp"
#include "Config.hpp"
#include "Event.hpp"
#include "CrimsonProgression.hpp"
#include "CrimsonWeaponPickups.hpp"
#include "Global.hpp"
#include "Camera.hpp"
#include "CrimsonGUI.hpp"
#include "HUD.hpp"
#include "Scene.hpp"
#include "Sound.hpp"
#include "SoundRelocations.hpp"
#include "Speed.hpp"
#include "Training.hpp"
#include "Window.hpp"
#include "Vars.hpp"

#include "Core/Macros.h"

#include "Core/DebugSwitch.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonPacRoutes.hpp"
#include "CrimsonLegacyCleanup.hpp"
#include "CrimsonGameModeCodes.hpp"
#include "CrimsonGameModes.hpp"
#include "UI/WeaponWheel.hpp"
#include "CrimsonHighFPSFixes.hpp"
#include "CrimsonMusicSwitcher.hpp"
#include "CrashHandlerLoader.hpp"
#include "CrimsonExePatcher.hpp"
#include "CrimsonVersion.hpp"
#include "CrimsonUltrawide.hpp"
#include "CrimsonButtonPrompts.hpp"
#include "CrimsonTitleScreen.hpp"
#include <algorithm>




uint32 DllMain(HINSTANCE instance, uint32 reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
#ifndef NDEBUG
		AllocConsole();
		freopen("CONIN$", "r", stdin);
		freopen("CONOUT$", "w", stdout);
		freopen("CONOUT$", "w", stderr);
#endif

        InitLog("logs", "Crimson.txt");

        Log("Session started.");
        Log("Crimson %s", CrimsonVersion::Text());

        switch (CrimsonExePatcher::Run()) {
        case CrimsonExePatcher::Result::Relaunching:
            return 1;
        case CrimsonExePatcher::Result::Unsupported:
            return 0;
        default:
            break;
        }

        InstallCrashHandlerFromDll(".\\logs\\CrimsonCrash.dmp");

        CrimsonUltrawide::DisableStandaloneFix();

        if (!Core_Memory_Init()) {
            Log("Core_Memory_Init failed.");

            return 0;
        }

        if (!memoryData.InitData(64 * 1024 * 1024)) {
            Log("memoryData.InitData failed.");

            return 0;
        }

        SetMemory(memoryData.dataAddr, 0xCC, memoryData.dataSize);

        if (!protectionHelper.Init(4096)) {
            Log("protectionHelper.Init failed.");

            return 0;
        }


        if (!backupHelper.Init((8 * 1024 * 1024), (1 * 1024 * 1024))) {
            Log("backupHelper.Init failed.");

            return 0;
        }


        InitConfig();
        LoadConfig();
        LoadConfigGameplay();
        CrimsonGameModes::LoadGameModes();
        CrimsonGameModeCodes::SelfTest();
        LoadConfigInput();

        ExpConfig::InitExp();
        ExpConfig::LoadExp();

        CrimsonFiles::CopyHUDFilePactoGameFolder();

        CrimsonButtonPrompts::Scan();

        // The old value only maps to PlayStation 4 when that folder is installed
        if (activeCrimsonConfig.System.buttonPrompts == "PlayStation" &&
            std::find(CrimsonButtonPrompts::names.begin(), CrimsonButtonPrompts::names.end(), "PlayStation 4") != CrimsonButtonPrompts::names.end()) {
            activeCrimsonConfig.System.buttonPrompts = "PlayStation 4";
            queuedCrimsonConfig.System.buttonPrompts = "PlayStation 4";
        }
        if (activeCrimsonConfig.System.buttonPrompts != "Auto" &&
            !CrimsonButtonPrompts::names.empty() &&
            std::find(CrimsonButtonPrompts::names.begin(), CrimsonButtonPrompts::names.end(), activeCrimsonConfig.System.buttonPrompts) ==
                CrimsonButtonPrompts::names.end()) {
            Log("Button prompts: %s isn't installed, falling back to %s", activeCrimsonConfig.System.buttonPrompts.c_str(),
                CrimsonButtonPrompts::names.front().c_str());
            activeCrimsonConfig.System.buttonPrompts = CrimsonButtonPrompts::names.front();
            queuedCrimsonConfig.System.buttonPrompts = activeCrimsonConfig.System.buttonPrompts;
        }
        if (activeCrimsonConfig.System.buttonPrompts == "Auto") {
            CrimsonButtonPrompts::Apply(CrimsonButtonPrompts::AutoPackName());
        } else {
            CrimsonButtonPrompts::Apply(activeCrimsonConfig.System.buttonPrompts);
        }

        CrimsonTitleScreen::CopyFiles();

        if (!CrimsonTitleScreen::Apply(activeCrimsonConfig.GUI.titleScreen)) {
            Log("Title screen: %s isn't installed, falling back to Crimson", activeCrimsonConfig.GUI.titleScreen.c_str());
            activeCrimsonConfig.GUI.titleScreen = "Crimson";
            queuedCrimsonConfig.GUI.titleScreen = activeCrimsonConfig.GUI.titleScreen;
            CrimsonTitleScreen::Apply(activeCrimsonConfig.GUI.titleScreen);
        }

        if (!Memory_Init()) {
            Log("Memory_Init failed.");

            return 0;
        }

        Memory_ToggleExtendVectors(true);

        Internal_Init();

        // Old Crimson's loose GData copies block the routes snapshot, clear them first
        CrimsonLegacyCleanup::Run();

        CrimsonPacRoutes::Init();

        if (!File_Init()) {
            Log("File_Init failed.");

            return 0;
        }

        CrimsonPacRoutes::InstallProviderHook();

        // Load the selected HUD dynamically before HUD_Init
        CrimsonFiles::ApplySelectedHUD(activeCrimsonConfig.HudOptions.selectedHUD);

        if (!FMOD_Init()) {
            Log("FMOD_Init failed.");

            return 0;
        }

        if (!Sound_Init()) {
            Log("Sound_Init failed.");

            return 0;
        }

        CrimsonMusicSwitcher::Init();


        /*
        Tldr: We often run toggle functions twice with false first to ensure that
        backupHelper gets the correct data.

        Toggle and ToggleRelocations share some addresses.

        If ToggleRelocations runs first Toggle will now push the modified data
        instead of the default one to backupHelper.

        This becomes problematic when the data is later restored.

        ToggleRelocations correctly writes the default data, but Toggle will write
        the modified data and this will likely cause a crash later.

        To avoid this we run the toggle functions twice. The first time with false.

        This way, ToggleRelocations writes the default data and Toggle will also
        push the default data to backupHelper.
        */

        

        Actor::Toggle(false);
        Actor::Toggle(activeConfig.Actor.enable);


        ToggleBossLadyFixes(false);
        ToggleBossLadyFixes(activeConfig.enableBossLadyFixes);

        ToggleBossVergilFixes(false);
        ToggleBossVergilFixes(activeConfig.enableBossVergilFixes);


        ToggleDergil(false);
        ToggleDergil(activeConfig.dergil);


        Camera::Toggle(false);
        Camera::Toggle(true);

        Camera::ToggleInvertX(false);
        Camera::ToggleInvertX(activeCrimsonConfig.Camera.invertX);

        Camera::ToggleDisableBossCamera(false);
        Camera::ToggleDisableBossCamera(activeCrimsonConfig.Camera.disableBossCamera);

        ToggleNoDevilForm(false);
        ToggleNoDevilForm(activeConfig.noDevilForm);


        ToggleDeplete(false);
        ToggleDeplete(true);

        ToggleOrbReach(false);
        ToggleOrbReach(true);

        ToggleDamage(false);
        ToggleDamage(true);

        UpdateCrazyComboLevelMultiplier();
        CrimsonHighFPSFixes::ToggleAllFixes(true);

        ToggleAirHikeCoreAbility(activeCrimsonGameplay.Gameplay.Dante.airHikeCoreAbility);
        CrimsonPatches::ToggleRoyalguardForceJustFrameRelease(activeCrimsonGameplay.Cheats.Dante.forceRoyalRelease);
        CrimsonPatches::DisableAirSlashKnockback(activeCrimsonGameplay.Gameplay.Dante.disableAirSlashKnockback);
        CrimsonPatches::ToggleDisableSoulEaterInvis(activeCrimsonGameplay.Cheats.Training.disableSoulEaterInvis);
        ToggleRebellionInfiniteSwordPierce(activeCrimsonGameplay.Cheats.Dante.infiniteSwordPierce);
        ToggleYamatoForceEdgeInfiniteRoundTrip(activeCrimsonGameplay.Cheats.Vergil.infiniteRoundTrip);
        ToggleEbonyIvoryFoursomeTime(activeCrimsonGameplay.Gameplay.Dante.foursomeTime);
        ToggleEbonyIvoryInfiniteRainStorm(activeCrimsonGameplay.Gameplay.Dante.infiniteRainstorm);
        ToggleArtemisSwapNormalShotAndMultiLock(activeCrimsonGameplay.Gameplay.Dante.swapArtemisMultiLockNormalShot);
        CrimsonDetours::ToggleArtemisInstantFullCharge(activeCrimsonGameplay.Gameplay.Dante.artemisRework);
        CrimsonPatches::ReduceArtemisProjectileDamage(activeCrimsonGameplay.Gameplay.Dante.artemisRework);
        CrimsonDetours::ToggleArtemisFixCloseRange(activeCrimsonGameplay.Gameplay.Dante.artemisFixCloseRange);
        CrimsonDetours::ToggleDanteTrickAlterations(true);
        ToggleChronoSwords(activeCrimsonGameplay.Cheats.Vergil.chronoSwords);
        UI::g_UIContext.SelectedGameMode = (UI::UIContext::GameModes)activeCrimsonGameplay.GameMode.preset;
        CrimsonGameModes::SetGameModeMasked(activeCrimsonGameplay.GameMode.preset);
        CrimsonGameplay::AdjustDMC4MobilitySettings();
        CrimsonGameModes::RefreshCurrentCode();

        Arcade::Toggle(false);
        Arcade::Toggle(activeConfig.Arcade.enable);

		if (!activeCrimsonGameplay.Cheats.General.enemySpawnerTool) {
			activeConfig.enemyAutoSpawn = false;
			queuedConfig.enemyAutoSpawn = false;
		}

        // @Merge
        Event_Toggle(false);
        Event_Toggle(true);

        Event_Init();


        ToggleSkipIntro(activeConfig.skipIntro);
        ToggleSkipCutscenes(activeConfig.skipCutscenes);


        HUD_Init();

        ToggleHideMainHUD(false);
        ToggleHideMainHUD(activeCrimsonConfig.HudOptions.hideMainHUD);

        CrimsonPatches::ToggleHideLockOn(false);
        CrimsonPatches::ToggleHideLockOn(activeCrimsonConfig.HudOptions.hideLockOn);
        CrimsonDetours::ToggleHideStyleRankHUD(activeCrimsonConfig.HudOptions.hideStyleMeter);
        CrimsonDetours::ToggleDTMustStyleArmor(true);
        CrimsonDetours::ToggleAllDetours(true);

        ToggleHideBossHUD(false);
        ToggleHideBossHUD(activeCrimsonConfig.HudOptions.hideBossHUD);

        ToggleForceVisibleHUD(false);
        ToggleForceVisibleHUD(activeCrimsonConfig.HudOptions.forceVisibleHUD);

        Scene::Toggle(false);
        Scene::Toggle(true);

        Speed::Toggle(false);
        Speed::Toggle(true);


        ToggleInfiniteHitPoints(activeCrimsonGameplay.Cheats.Training.infiniteHP);
        ToggleInfiniteMagicPoints(activeCrimsonGameplay.Cheats.Training.infiniteDT);
        CrimsonPatches::DisableRegularEnemyAttacks(activeCrimsonGameplay.Cheats.Training.disableRegularEnemyAttacks);
        ToggleDisableTimer(activeCrimsonGameplay.Cheats.Training.disableTimers);
        ToggleInfiniteBullets(activeCrimsonGameplay.Cheats.Training.infiniteBossLadyBullets);
        

        // Why are we calling these with false first???? - Answer: See Line 119

        ToggleForceWindowFocus(false);
        ToggleForceWindowFocus(activeConfig.forceWindowFocus);

        ToggleDisablePlayerActorIdleTimer(false);
        ToggleDisablePlayerActorIdleTimer(activeConfig.disablePlayerActorIdleTimer);

        ToggleRebellionInfiniteShredder(false);
        ToggleRebellionInfiniteShredder(activeCrimsonGameplay.Cheats.Dante.infiniteShredder);

        XI::new_Init("xinput9_1_0.dll");

        Hooks::Init();

        CrimsonDetours::InitDetours();
        CrimsonFastcallDetours::InitDetours();
        if (activeConfig.Actor.enable) {
            CrimsonDetours::ToggleHoldToCrazyCombo(activeCrimsonGameplay.Gameplay.General.holdToCrazyCombo);
        }
        else {
            CrimsonDetours::ToggleHoldToCrazyCombo(false);
        }

        CrimsonPatches::HoldToAutoFire(activeCrimsonGameplay.Gameplay.General.holdToShoot);
        // Only Crimson HUD 1.0 wants the repositioned elements.
        activeCrimsonConfig.CrimsonHudAddons.positionings = CrimsonFiles::HudUsesPositionings(activeCrimsonConfig.HudOptions.selectedHUD);
        queuedCrimsonConfig.CrimsonHudAddons.positionings = activeCrimsonConfig.CrimsonHudAddons.positionings;
        CrimsonDetours::ToggleClassicHUDPositionings(!activeCrimsonConfig.CrimsonHudAddons.positionings);
        CrimsonDetours::ToggleStyleRankHudNoFadeout(activeCrimsonConfig.HudOptions.disableStyleRankHudFadeout);
        CrimsonDetours::ToggleDMC4LockOnDirection(activeCrimsonGameplay.Gameplay.General.dmc4LockOnDirection);
        CrimsonDetours::ToggleTurnRateFix(true);
        CrimsonPatches::ToggleIncreasedEnemyJuggleTime(activeCrimsonGameplay.Cheats.Training.increasedEnemyJuggleTime);
        //CrimsonPatches::SetEnemyDTMode(activeCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode);
        CrimsonDetours::ToggleConfirmSetAction(true);
        CrimsonDetours::ToggleCerberusCrashFix(true);
        CrimsonDetours::ToggleVergilM3CrashFix(true);
        CrimsonDetours::ToggleMission5CrashFix(true);
        CrimsonDetours::ToggleVideoAudioDeviceFix(true);
        CrimsonDetours::ToggleMovieExtensionFix(true);
        CrimsonPatches::ToggleM6CrashFix(true);
        CrimsonPatches::ToggleTempFixHighFPSEnigmaShls(true);
        CrimsonDetours::ToggleArkhamPt2GrabCrashFix(true);
        CrimsonDetours::ToggleArkhamPt2DoppelCrashFix(true);
        CrimsonDetours::ToggleCerbDamageFix(true);
        CrimsonDetours::ToggleStyleLevellingCCSFix(true);
		CrimsonEnemyAITarget::EnemyAIMultiplayerTargettingDetours(true);
		ExpConfig::ToggleKillExpCreditDetours(true);
		CrimsonWeaponPickups::ToggleDetours(true);
		CrimsonStageInteraction::InitHooks();
		CrimsonBlendingEffects::InitHooks();
		CrimsonCostume::InitHooks();
		CrimsonMenuInput::InitHooks();
		CrimsonMouseMenu::InitHooks();
        
        CrimsonDetours::ToggleGreenOrbsMPRegen(true);

        // Load Weapon Wheel's Sprites Up Front
        WW::LoadSpriteDescs();

        // Remove FMODGetCodecDescription Label
        SetMemory((appBaseAddr + 0x5505B5), 0, 23, MemoryFlags_VirtualProtectDestination);

    }

    return 1;
}
