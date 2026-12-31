set(MASM_SRC
    masm/ResetAirStingerOnLanding.asm
    masm/CommonMacros.inc
    masm/SampleMod.asm
    masm/ButtonPromptTexture.asm
    masm/GuardGravity.asm
    masm/AddToMirageGauge.asm
    masm/MistPass.asm
    masm/ActorHitOverlay.asm
    masm/AirRisingDragonDetours.asm
    masm/CameraHittingWall.asm
    masm/CameraSensitivity.asm
    masm/CutsceneCameraFOV.asm
    masm/ConfirmSetAction.asm
    masm/CreateEffect.asm
    masm/HoldToCrazyComboAsm.asm
    masm/DisableStaggerRoyalguard.asm
    masm/InterceptCollisions.asm
    masm/JudgementCutDetours.asm
    masm/DarkslayerDimensionSlash.asm
    masm/DarkslayerRaveEffects.asm
    masm/CollisionDebugCapture.asm
    masm/TurnRateFix.asm
    masm/GuardBreakToNormalBlock.asm
    masm/FixCStageSetHang1.asm
    masm/FixCStageSetHang2.asm
    masm/FixBlendingEffects.asm
    masm/FixEffectsFPS.asm
    masm/FixBossCam.asm
    masm/FixLockOnCamRelease.asm
    masm/CameraFollowUpSteps.asm
    masm/RoomEntryCameraUpdate.asm
    masm/FixClothPhysics.asm
    masm/FixCrashArkhamPt2Doppel.asm
    masm/FixCrashArkhamPt2Grab.asm
    masm/FixCrashCerberus.asm
    masm/CerbDamageFix.asm
    masm/FixCrashM5.asm
    masm/FixCrashVergilM3.asm
    masm/FixVideoAudioDevice.asm
    masm/FixMovieExtension.asm
    masm/Ultrawide.asm
    masm/FixCStageSetGateSpawn.asm
    masm/FixSecretMissionTimerFPS.asm
    masm/FixStaggerGravity.asm
    masm/HideStyleRankHUD.asm
    masm/HudHPSeparation.asm
    masm/HudStyleBarPosAsm.asm
    masm/PortalsHideAndMute.asm
    masm/PlaytimeOnTick.asm
    masm/ReduceInputLatency.asm
    masm/DisableDriveHoldAsm.asm
    masm/CustomCameraPositioning.asm
    masm/FreeformSoftLockHelper.asm
    masm/GreenOrbsMPRegen.asm
    masm/DMC4LockOnDirection.asm
    masm/DTMustStyleArmor.asm
    masm/EnemyAITarget.asm
    masm/ShotgunShlSpawnAnglePointBlank.asm
    masm/SetAirTauntAsm.asm
    masm/SkyLaunchAirTaunt.asm
    masm/StyleLevellingCCSFix.asm
    masm/RerouteRedOrbsCounterAlpha.asm
    masm/ToggleTakeDamage.asm
    masm/TrickAlterationsDante.asm
    masm/VergilTricksAsm.asm
    masm/StyleRankHudNoFadeout.asm
    masm/ArtemisInstantFullCharge.asm
    masm/CheckScreenBreak.asm
    masm/CheckMissionResultScreen.asm
    masm/CheckMissionResultBPScreen.asm
    masm/NoAirLunarPhaseLift.asm
    masm/FixEnemyAttackCooldowns.asm
    masm/FixEnemyBrainTimers.asm
    masm/FixBloodgoyleStormFormTime.asm
    masm/FixCStaffRollCredits.asm
    masm/MenuAnimationStep.asm
    masm/CreditsAlphaStep.asm
    masm/ClassicWeaponHudAlpha.asm
    masm/FrameCounterStep.asm
    masm/FixCStageSetSeal.asm
    masm/CheckTotalResultsScreen.asm
    masm/FixSummonedSwordsInitialTravel.asm
    masm/ChargeMechanicsCPlayer.asm
    masm/SyncShotgunChargeFlash.asm
    masm/CItemOrbPickupAllPlayers.asm
    masm/FasterSummonedSwords.asm
    masm/SummonedSwordsFormationShortcuts.asm
    masm/StormSwordsDownedEnemyFix.asm
    masm/FixMPXinputVibration.asm
    masm/AdjustAirWhirlwindLaunchHeight.asm
    masm/FixWpNunchakuCerberusCollisions.asm
    masm/FixGunShotCollisionTicks.asm
    masm/FixHomingProjectiles.asm
    masm/FixSpiralRicochetRetrigger.asm
    masm/FixBlisteringSwordsSpread.asm
    masm/FixRoundTripHighFPS.asm
    masm/KillWeaponMotionState.asm
    masm/KillWeaponMotionEffect.asm
    masm/ShootingStar.asm
    masm/AerialTweaks.asm
    masm/AirTauntRoseSwingDetours.asm
    masm/FixNevanShlPlayerSpawn.asm
    masm/ScreenShakeDetours.asm
    masm/SplitScreenShakeUpdate.asm
    masm/VergilHitDamage.asm
    masm/AdjudicatorWeaponMatch.asm
    masm/BossHUD2Capture.asm
    masm/MaxNevanShlDistance.asm
    masm/FixShadowDepthCopyQuad.asm
    masm/MenuTextRect.asm
    masm/MenuTextSegmentBegin.asm
    masm/MultiplayerGameOver.asm
    masm/MultiplayerLift.asm
    masm/MouseButtons.asm
    masm/MouseCameraYaw.asm
    masm/CameraRecenter.asm
    masm/SkipCutscenes.asm
    masm/ScaleDoppelgangerFluxAlpha.asm
    masm/ConsecutiveDirectionalMoves.asm
    masm/CharacterSwitchEffects.asm
)

set (ASM_LIBS)
set (ASM_FLAGS)

set(CXX_LIBS
    d3d11.lib
    dxgi.lib
    d3dcompiler.lib
    dinput8.lib
    #xinput.lib
    Xinput9_1_0.lib
    dxguid.lib

    ImGui
    libzip
    zlib
    Detours

    EffekseerRendererDX11
    Effekseer

    debug ${CMAKE_SOURCE_DIR}/ThirdParty/curl/lib/x64-debug/libcurl_a_debug.lib optimized ${CMAKE_SOURCE_DIR}/ThirdParty/curl/lib/x64-release/libcurl_a.lib
    debug ${CMAKE_SOURCE_DIR}/ThirdParty/openssl/lib/x64-debug/libcrypto_static.lib optimized ${CMAKE_SOURCE_DIR}/ThirdParty/openssl/lib/x64-release/libcrypto_static.lib
    debug ${CMAKE_SOURCE_DIR}/ThirdParty/openssl/lib/x64-debug/libssl_static.lib optimized ${CMAKE_SOURCE_DIR}/ThirdParty/openssl/lib/x64-release/libssl_static.lib
)

set(CXX_FLAGS
    /nologo
    /c
    #/std:c++latest
    #/modulesearch
    /permissive-
    #/experimental:module
    /Zc:forScope
    /Zc:inline
    /Zc:preprocessor
    /Zc:wchar_t
    /Zc:char8_t
    /utf-8
    /Zc:externC-
    /W3
    /wd4005 # macro redefinition
    /wd4996 # was declared deprecated
    /wd5105 # macro expansion producing 'defined' has undefined behavior
    #/wd5202 # a global module fragment can only contain preprocessor directives
    /wd4244 # float to int conversion
    #/O2
    /Oi
    /Gy
    /EHsc
    /GS-
    /GR-
)

project(Crimson LANGUAGES CXX C ASM_MASM)

# Generate PatreonData.hpp from patrons.json at build time (not configure time)
# so that editing patrons.json and rebuilding picks up changes automatically.
set(PATREONDATA_HPP "${CMAKE_CURRENT_BINARY_DIR}/PatreonData.hpp")
add_custom_command(
    OUTPUT  "${PATREONDATA_HPP}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/patrons.json"
    COMMAND ${CMAKE_COMMAND}
        "-DSRC_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DOUTPUT_FILE=${PATREONDATA_HPP}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/embed_patrons.cmake"
    COMMENT "Generating PatreonData.hpp from patrons.json"
)

file(GLOB FONTS_HDR 
                    Fonts/Benguiat.hpp
                    Fonts/Messenger.hpp
                    Fonts/RobotoMedium.hpp
                    Fonts/RussoOneRegular.hpp
		    Fonts/RedOrbRusso.hpp
		    Fonts/RedOrbRussoBackdrop.hpp
)

file(GLOB GLOBAL_SRC 
    Global/ConfigFunctions.h
    Global/GlobalBase.cpp
    Global/GlobalBase.hpp
    Global/GUIBase.cpp
    Global/GUIBase.hpp
    Global/HooksBase.cpp
    Global/HooksBase.hpp
    Global/SwapChainWrapper.cpp
    Global/SwapChainWrapper.hpp
)

file(GLOB MAIN_SRC
    Actor.cpp
    Actor.hpp
    ActorBase.cpp
    ActorBase.hpp
    ActorRelocations.cpp
    ActorRelocations.hpp
    Arcade.cpp
    Arcade.hpp
    BossRush.cpp
    BossRush.hpp
    Camera.cpp
    Camera.hpp
    Config.cpp
    Config.hpp
    Crimson.cpp 
    CrashHandlerLoader.cpp
    CrashHandlerLoader.hpp
    CrimsonConfig.cpp
    CrimsonConfig.hpp
    CrimsonConfigGameplay.cpp
    CrimsonConfigGameplay.hpp
    CrimsonConfigGameplayMask.hpp
    CrimsonConfigHandling.h
    CrimsonInput.cpp
    CrimsonInput.hpp
    CrimsonBetterArkham2.cpp
    CrimsonBetterArkham2.hpp
    CrimsonClock.cpp
    CrimsonClock.hpp
    CrimsonResolution.cpp
    CrimsonResolution.hpp
    CrimsonCameraController.cpp
    CrimsonCameraController.hpp
    CrimsonSharedCam.cpp
    CrimsonSharedCam.hpp
    CrimsonDetours.cpp
    CrimsonDetours.hpp
    CrimsonEnemyAITarget.cpp
    CrimsonEnemyAITarget.hpp
    CrimsonExeBuilds.hpp
    CrimsonVersion.hpp
    CrimsonExePatcher.cpp
    CrimsonExePatcher.hpp
    CrimsonFastcallDetours.cpp
    CrimsonFastcallDetours.hpp
    CrimsonAnimation.cpp
    CrimsonAnimation.hpp
    CrimsonCDraw.cpp
    CrimsonCDraw.hpp
    CrimsonMotionGraft.cpp
    CrimsonMotionGraft.hpp
    CrimsonDarkslayer.cpp
    CrimsonDarkslayer.hpp
    CrimsonShootingStar.cpp
    CrimsonShootingStar.hpp
    CrimsonAerialTweaks.cpp
    CrimsonAerialTweaks.hpp
    CrimsonNevanAirPlay.cpp
    CrimsonNevanAirPlay.hpp
    CrimsonButtonPrompts.cpp
    CrimsonButtonPrompts.hpp
    CrimsonTitleScreen.cpp
    CrimsonTitleScreen.hpp
    CrimsonYamato.cpp
    CrimsonYamato.hpp
    CrimsonFileHandling.cpp
    CrimsonFileHandling.hpp	
    CrimsonPacRoutes.cpp
    CrimsonPacRoutes.hpp
    CrimsonLiveModels.cpp
    CrimsonLiveModels.hpp
    CrimsonLegacyGDataTable.hpp
    CrimsonLegacyCleanup.cpp
    CrimsonLegacyCleanup.hpp
    CrimsonFX.cpp
    CrimsonFX.hpp
    CrimsonGameModeCodes.cpp
    CrimsonGameModeCodes.hpp
    CrimsonGameModes.cpp
    CrimsonGameModes.hpp
    CrimsonGameplay.cpp
    CrimsonGameplay.hpp
    CrimsonGUI.cpp
    CrimsonGUI.hpp
    CrimsonLicense.hpp
    CrimsonOnboarding.cpp
    CrimsonOnboarding.hpp
    Patreon.hpp
    embed_patrons.cmake
    patrons.json
    parse_patreon.py
    CrimsonHighFPSFixes.cpp
    CrimsonHighFPSFixes.hpp
    CrimsonHUD.cpp
    CrimsonHUD.hpp
    CrimsonLDK.cpp
    CrimsonLDK.hpp
    CrimsonMusicSwitcher.cpp
    CrimsonMusicSwitcher.hpp
    MusicSwitcherTags.cpp
    MusicSwitcherTags.hpp
    MusicSwitcherPlaylist.cpp
    MusicSwitcherPlaylist.hpp
    MusicSwitcherLoudness.cpp
    MusicSwitcherLoudness.hpp
    MusicSwitcherSelect.hpp
    CrimsonUtil.cpp
    CrimsonUtil.hpp
    CrimsonVisualStyle.cpp
    CrimsonVisualStyle.hpp
    CrimsonOnTick.cpp
    CrimsonOnTick.hpp
    CrimsonPatches.cpp
    CrimsonPatches.hpp
    CrimsonRevive.cpp
    CrimsonRevive.hpp
    CrimsonReviveCollision.cpp
    CrimsonReviveCollision.hpp
    CrimsonCollisionDebug.cpp
    CrimsonCollisionDebug.hpp
    CrimsonReversedCalls.cpp
    CrimsonReversedCalls.hpp
    CrimsonSDL.cpp
    CrimsonSDL.hpp
    CrimsonSha256.cpp
    CrimsonSha256.hpp
    CrimsonVibration.cpp
    CrimsonVibration.hpp
    CrimsonVibrationState.hpp
    CrimsonTimers.cpp	
    CrimsonTimers.hpp	
    DebugDrawDX11.cpp
    DebugDrawDX11.hpp
    DMC3Input.cpp
    DMC3Input.hpp
    Event.cpp
    Event.hpp
    CrimsonProgression.cpp
    CrimsonProgression.hpp
    CrimsonWeaponPickups.cpp
    CrimsonWeaponPickups.hpp
    File.cpp
    File.hpp
    FMOD.cpp
    FMOD.hpp
    Global.cpp
    Global.hpp
    Graphics.cpp
    Graphics.hpp
    Hooks.cpp
    Hooks.hpp
    HUD.cpp
    HUD.hpp
    ImGuiExtra.cpp
    ImGuiExtra.hpp
    Internal.cpp
    Internal.hpp
    Memory.cpp
    Memory.hpp
    Model.cpp
    Model.hpp
    Scene.cpp
    Scene.hpp
    SDL.cpp
    SDL.hpp
    Sound.cpp
    Sound.hpp
    SoundRelocations.cpp
    SoundRelocations.hpp
    Speed.cpp Speed.hpp Training.cpp
    Training.hpp
    Vars.cpp
    Vars.hpp
    WebAPICalls.cpp
    WebAPICalls.hpp
    Window.cpp
    Window.hpp
    CrimsonEfk.hpp
    CrimsonEfk.cpp
    CrimsonEfkPreload.cpp
    CrimsonEfkPreload.hpp
    CrimsonSplitscreen.cpp
    CrimsonSplitscreen.hpp
    CrimsonMenuInput.cpp
    CrimsonMenuInput.hpp
    CrimsonMouseMenu.cpp
    CrimsonMouseMenu.hpp
    CrimsonMouse.cpp
    CrimsonMouse.hpp
    CrimsonMouseCamera.cpp
    CrimsonMouseCamera.hpp
    CrimsonMultiplayerBars.cpp
    CrimsonMultiplayerBars.hpp
    CrimsonMenuAnimation.cpp
    CrimsonMenuAnimation.hpp
    CrimsonStageInteraction.cpp
    CrimsonStageInteraction.hpp
    CrimsonBlendingEffects.cpp
    CrimsonBlendingEffects.hpp
    CrimsonCostume.cpp
    CrimsonCostume.hpp
    DMC3VideoAudio.cpp
    DMC3VideoAudio.hpp
    CrimsonUltrawide.cpp
    CrimsonUltrawide.hpp
    NvApiReflex.cpp
    NvApiReflex.hpp
)

file(GLOB CORE_SRC 
    Core/DebugSwitch.hpp
    Core/Core.cpp
    Core/Core.hpp
    Core/Core_ImGui.cpp
    Core/Core_ImGui.hpp
    Core/DataTypes.hpp
    Core/GUI.cpp
    Core/GUI.hpp
    Core/Input.cpp
    Core/Input.hpp
    Core/JSON.h
    Core/Macros.h
    Core/RapidJSON.h
)

set(UTILITY_SRC
    Utility/Address.cpp
    Utility/Address.hpp
    Utility/Detour.cpp
    Utility/Detour.hpp
)

set(UI_SRC 
    UI/BatchedSprites.cpp
    UI/BatchedSprites.hpp
    UI/DanteHUD2.cpp
    UI/DanteHUD2.hpp
    UI/DanteHUD2HardcodedData.hpp
    UI/VergilHUD2.cpp
    UI/VergilHUD2.hpp
    UI/VergilHUD2HardcodedData.hpp
    UI/DTExplosionHUD2.cpp
    UI/DTExplosionHUD2.hpp
    UI/EffekseerLayer.cpp
    UI/EffekseerLayer.hpp
    UI/EmbeddedImages.cpp
    UI/EmbeddedImages.hpp
    UI/GenericAnimation.cpp
    UI/GenericAnimation.hpp
    UI/GraphicsBase.cpp
    UI/GraphicsBase.hpp
    UI/LockOnRingEffect.cpp
    UI/LockOnRingEffect.hpp
    UI/Sprite.cpp
    UI/Sprite.hpp
    UI/Texture2DArrayD3D11.cpp
    UI/Texture2DArrayD3D11.hpp
    UI/Texture2DD3D11.cpp
    UI/Texture2DD3D11.hpp
    UI/WeaponWheel.cpp
    UI/WeaponWheel.hpp
)

source_group("Global" FILES ${GLOBAL_SRC})
source_group("Crimson" FILES ${MAIN_SRC} "${PATREONDATA_HPP}")
source_group("Core" FILES ${CORE_SRC})
source_group("Utility" FILES ${UTILITY_SRC})
source_group("ASM" FILES ${MASM_SRC})
source_group("Fonts" FILES ${FONTS_HDR})
source_group("UI" FILES ${UI_SRC})

# Crimson is loaded at runtime and doesn't produce an import lib.
add_library(${PROJECT_NAME} MODULE
            ${MAIN_SRC}
            ${UTILITY_SRC}
            ${MASM_SRC}
            ${FONTS_HDR}
            ${UI_SRC}

            ${GLOBAL_SRC}
            ${CORE_SRC}
            "${PATREONDATA_HPP}"
)

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(${PROJECT_NAME} PUBLIC ${CXX_LIBS}) # Dependencies
target_compile_options(${PROJECT_NAME} PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:${CXX_FLAGS}>
    $<$<COMPILE_LANGUAGE:ASM>:${ASM_FLAGS}>
)
target_link_options(${PROJECT_NAME} PRIVATE "$<$<CONFIG:Debug>:/DEBUG:FASTLINK;/INCREMENTAL>")

# Precompiled header — the single biggest compile-time win.
# Collects Windows SDK, D3D, ImGui, SDL, RapidJSON, and other heavy
# system/third-party headers so they are parsed once instead of ~75 times.
target_precompile_headers(${PROJECT_NAME} PRIVATE pch.hpp)

set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME Crimson
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
)

project(dinput8_injector)

set(DI_SOURCE
    dinput8.cpp
)

set(DI_CORE_SOURCE
    Core/DebugSwitch.hpp
    Core/Core.cpp
    Core/Core.hpp
    Core/DataTypes.hpp
)

set(DI_CORE_HEADER
    Core/Macros.h
)

source_group("Core" FILES ${DI_CORE_SOURCE} ${DI_CORE_HEADER})
source_group("Source" FILES ${DI_SOURCE})

add_library(${PROJECT_NAME} SHARED
            ${DI_SOURCE}
            ${DI_CORE_SOURCE}
            ${DI_CORE_HEADER}
)

target_compile_options(${PROJECT_NAME} PRIVATE
    ${CXX_FLAGS}
)

target_precompile_headers(${PROJECT_NAME} PRIVATE dinput8_pch.hpp)

target_link_libraries(${PROJECT_NAME} PUBLIC ${CXX_LIBS}) # Dependencies

set_target_properties(${PROJECT_NAME} PROPERTIES 
OUTPUT_NAME dinput8_injector)

project(CrashHandler)

set(CH_SOURCE
    CrashHandler.cpp
    CrashHandler.hpp
    CrashHandlerDll.cpp
)

set(CH_CORE_SOURCE
    Core/DebugSwitch.hpp
    Core/Core.cpp
    Core/Core.hpp
    Core/DataTypes.hpp
)

set(CH_CORE_HEADER
    Core/Macros.h
)

source_group("Core" FILES ${CH_CORE_SOURCE} ${CH_CORE_HEADER})
source_group("Source" FILES ${CH_SOURCE})

add_library(${PROJECT_NAME} SHARED
            ${CH_SOURCE}
            ${CH_CORE_SOURCE}
            ${CH_CORE_HEADER}
)

target_compile_options(${PROJECT_NAME} PRIVATE
    ${CXX_FLAGS}
)

target_precompile_headers(${PROJECT_NAME} PRIVATE crashhandler_pch.hpp)

target_link_libraries(${PROJECT_NAME} PUBLIC ${CXX_LIBS}) # Dependencies

set_target_properties(${PROJECT_NAME} PROPERTIES 
OUTPUT_NAME CrashHandler)

project(CrimsonExeSwap)

add_executable(${PROJECT_NAME} WIN32
            CrimsonExeSwap.cpp
            CrimsonSha256.cpp
            CrimsonSha256.hpp
)

target_compile_options(${PROJECT_NAME} PRIVATE
    ${CXX_FLAGS}
)

target_link_libraries(${PROJECT_NAME} PRIVATE user32)

set_target_properties(${PROJECT_NAME} PROPERTIES 
OUTPUT_NAME CrimsonExeSwap)

