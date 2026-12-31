#pragma once

#include <stdint.h>
#include "Core/Core.hpp"
#include "Core/Macros.h"
#include "CrimsonProgression.hpp"
#include "Vars.hpp"
#include "CrimsonConfigGameplay.hpp"

#include "Core/DebugSwitch.hpp"
#include "MusicSwitcherLoudness.hpp"
#pragma optimize("", off) // Disable all optimizations
#pragma pack(push, 8)

#define NUM_GAMEPADBINDS 18
#define NUM_KEYBINDS 24
#define NUM_DIRECT_WEAPON_BINDS 10
#define NUM_MENU_BINDS 6
#define NUM_STYLE_BINDS 3

// What the game actually does. Derived from System::windowMode and System::legacyFullscreen.
namespace DISPLAYMODE {
enum {
	EXCLUSIVE_FULLSCREEN,
	BORDERLESS_FULLSCREEN,
	WINDOWED,
	COUNT,
};
}

namespace WINDOWMODE {
enum {
	FULLSCREEN,
	WINDOWED,
	COUNT,
};
}

namespace HUDELEMENTSCALESTATE {
enum {
	SMALL,
	BIG
};
}

namespace HUDSCALE {
enum {
	DEFAULT,
	SMALLER,
};
}

namespace HUDANCHORING {
enum {
	CENTERED_16_9,
	SCREEN_CORNERS,
};
}

namespace HUDELEMENTSHOWSTATE {
enum {
	OFF,
	ONLY_IN_MP,
	ALWAYS,
};
}

namespace SPLITSCREENWHEELS {
enum {
	NORMAL, // shows on a weapon switch / while switching, then fades out
	PERSISTENT,
	OFF,
};
}

namespace STYLESDISPLAY {
enum {
	OFF,
	WITH_BROKEN_GLASS,
	NO_BROKEN_GLASS,
};
}

namespace STYLENAMESSET {
enum {
	CRIMSON,
	DMC3_SWITCH,
};
}

namespace MISSIONTIMERDISPLAY {
enum {
	OFF,
	ONLY_IN_BP,
	ALWAYS,
};
}

namespace RIGHTSTICKCENTERCAM {
enum {
	OFF,
	TO_NEAREST_SIDE,
	ON
};
}

namespace ORBITMODE {
enum {
	LOCKED_OFF,
	FULL_ORBIT,
	OFF
};
}

namespace CAMERASHAKE {
	enum {
		OFF,
		ONLY_IN_SINGLE_PLAYER_CAM,
		ALWAYS_ON
	};
}

namespace DELAYEDCOMBOSFX {
enum {
	TYPE_A,
	TYPE_B
};
}

namespace STYLESWITCHVFXTYPE {
	enum {
	CRIMSON,
	NSWITCH
};
}

namespace VISUALSTYLEPRESETS {
enum {
	CLASSIC,
	HYBRID,
	MODERN,
	CUSTOM,
	};
}

struct CrimsonConfig {
	struct MultiplayerHUD {
		uint8 showPlayerTags = HUDELEMENTSHOWSTATE::ONLY_IN_MP;

		// Templated so the metadata tuple only gets built in TUs that actually use it
		template <typename Self = MultiplayerHUD>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("showPlayerTags", &Self::showPlayerTags)
			);
		}
	} MultiplayerHUD;

	struct MultiplayerBarsWorldSpace {
		bool show = true;
		uint8 show1PBar = HUDELEMENTSHOWSTATE::ONLY_IN_MP;
        bool showOutOfViewIcons = true;
		bool showPlayerNames = true;
		bool hpDistanceColorShift = true;

		template <typename Self = MultiplayerBarsWorldSpace>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("show", &Self::show),
				std::make_pair("show1PBar", &Self::show1PBar),
                std::make_pair("showOutOfViewIcons", &Self::showOutOfViewIcons),
				std::make_pair("showPlayerNames", &Self::showPlayerNames),
				std::make_pair("hpDistanceColorShift", &Self::hpDistanceColorShift)
			);
		}
	} MultiplayerBarsWorldSpace;

	struct GUI {
		uint8 transparencyMode = 2;
		float opacity = 0.9f;
		bool pauseWhenOpened = true;
		bool sounds = true;
		bool cheatsPopup = true;
		bool disableGamepadShortcut = false;
		std::string titleScreen = "Crimson";

		template <typename Self = GUI>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("transparencyMode", &Self::transparencyMode),
				std::make_pair("opacity", &Self::opacity),
				std::make_pair("pauseWhenOpened", &Self::pauseWhenOpened),
				std::make_pair("sounds", &Self::sounds),
				std::make_pair("cheatsPopup", &Self::cheatsPopup),
				std::make_pair("disableGamepadShortcut", &Self::disableGamepadShortcut),
				std::make_pair("titleScreen", &Self::titleScreen)
			);
		}
	} GUI;

	struct WeaponWheel {
		std::string theme = "Crimson HUD 2.0";
		bool linear = true;
		uint8 scale = HUDELEMENTSCALESTATE::SMALL;
		uint8 alwaysShow = HUDELEMENTSHOWSTATE::ONLY_IN_MP;
		bool force1PMultiplayerPosScale = false;
		bool hide = false;
		uint8 worldSpaceWheels = HUDELEMENTSHOWSTATE::OFF;
		uint8 worldSpaceAlwaysShow = HUDELEMENTSHOWSTATE::OFF;
		uint8 splitscreenWheels = SPLITSCREENWHEELS::NORMAL;

		template <typename Self = WeaponWheel>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("theme", &Self::theme),
				std::make_pair("linear", &Self::linear),
				std::make_pair("scale", &Self::scale),
				std::make_pair("alwaysShow", &Self::alwaysShow),
				std::make_pair("force1PMultiplayerPosScale", &Self::force1PMultiplayerPosScale),
				std::make_pair("hide", &Self::hide),
				std::make_pair("worldSpaceWheels", &Self::worldSpaceWheels),
				std::make_pair("worldSpaceAlwaysShow", &Self::worldSpaceAlwaysShow),
				std::make_pair("splitscreenWheels", &Self::splitscreenWheels)
			);
		}

	} WeaponWheel;

	struct CrimsonHudAddons {
		bool positionings = false;
		uint8 stylesDisplay = STYLESDISPLAY::WITH_BROKEN_GLASS;
		bool displayStyleNames = true;
		uint8 styleNamesSet = STYLENAMESSET::CRIMSON;
		bool redOrbCounter = true;
		bool styleRanksMeter = true;
		bool bossHPBar = true;
		bool bossBarPerSplitView = true;
		bool stylishPtsCounter = true;
		uint8 missionTimerDisplay = MISSIONTIMERDISPLAY::ONLY_IN_BP;
		bool lockOn = true;
		bool lockOnStunDisplacement = true;
		bool stunDisplacementNumericHud = false;
		bool stunDisplacementNumericHudStatic = false;
		float stunDisplacementNumericHudX = 5.0f;
		float stunDisplacementNumericHudY = 22.0f;
		bool lockOnColorsCharacter = true;
		uint8 lockOnDanteColor[4] = { 115, 70, 44, 255 };
		uint8 lockOnVergilColor[4] = { 80, 63, 138, 255 };
		bool lockOnMultiplayerCharacterColor[PLAYER_COUNT] = {};
		std::string selectedStyleRanks = "Crimson";
		std::string selectedStyleRanksAccolades = "1 - DMC3Default";
		bool compassSmokeMatchesStyleColor = true;

		template <typename Self = CrimsonHudAddons>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("positionings", &Self::positionings),
				std::make_pair("stylesDisplay", &Self::stylesDisplay),
				std::make_pair("displayStyleNames", &Self::displayStyleNames),
				std::make_pair("styleNamesSet", &Self::styleNamesSet),
                std::make_pair("redOrbCounter", &Self::redOrbCounter),
                std::make_pair("styleRanksMeter", &Self::styleRanksMeter),
                std::make_pair("bossHPBar", &Self::bossHPBar),
                std::make_pair("bossBarPerSplitView", &Self::bossBarPerSplitView),
				std::make_pair("missionTimerDisplay", &Self::missionTimerDisplay),
				std::make_pair("stylishPtsCounter", &Self::stylishPtsCounter),
                std::make_pair("lockOn", &Self::lockOn),
				std::make_pair("lockOnStunDisplacement", &Self::lockOnStunDisplacement),
				std::make_pair("stunDisplacementNumericHud", &Self::stunDisplacementNumericHud),
				std::make_pair("stunDisplacementNumericHudStatic", &Self::stunDisplacementNumericHudStatic),
				std::make_pair("stunDisplacementNumericHudX", &Self::stunDisplacementNumericHudX),
				std::make_pair("stunDisplacementNumericHudY", &Self::stunDisplacementNumericHudY),
				std::make_pair("lockOnColorsCharacter", &Self::lockOnColorsCharacter),
				std::make_pair("lockOnDanteColor", &Self::lockOnDanteColor),
				std::make_pair("lockOnVergilColor", &Self::lockOnVergilColor),
				std::make_pair("lockOnMultiplayerCharacterColor", &Self::lockOnMultiplayerCharacterColor),
				std::make_pair("selectedStyleRanks", &Self::selectedStyleRanks),
				std::make_pair("selectedStyleRanksAccolades", &Self::selectedStyleRanksAccolades),
				std::make_pair("compassSmokeMatchesStyleColor", &Self::compassSmokeMatchesStyleColor)
			);
		}
	} CrimsonHudAddons;

	struct HudOptions {
		bool hideStyleMeter = false;
		bool hideMainHUD = false;
		bool hideLockOn = false;
		bool hideBossHUD = false;
		bool forceVisibleHUD = false;
		bool disableStyleRankHudFadeout = true;
		std::string selectedHUD = "Crimson HUD 2.0";
		bool crimsonHud2MigrationComplete = true;
		uint8 hudScale = HUDSCALE::SMALLER; // single player only
		uint8 hudAnchoring = HUDANCHORING::CENTERED_16_9; // ultrawide only

		template <typename Self = HudOptions>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("hideStyleMeter", &Self::hideStyleMeter),
				std::make_pair("hideMainHUD", &Self::hideMainHUD),
				std::make_pair("hideLockOn", &Self::hideLockOn),
				std::make_pair("hideBossHUD", &Self::hideBossHUD),
				std::make_pair("forceVisibleHUD", &Self::forceVisibleHUD),
				std::make_pair("disableStyleRankHudFadeout", &Self::disableStyleRankHudFadeout),
				std::make_pair("selectedHUD", &Self::selectedHUD),
				std::make_pair("crimsonHud2MigrationComplete", &Self::crimsonHud2MigrationComplete),
				std::make_pair("hudScale", &Self::hudScale),
				std::make_pair("hudAnchoring", &Self::hudAnchoring)
			);
		}
	} HudOptions;

	struct VisualStyle {
		uint8 preset = VISUALSTYLEPRESETS::MODERN;
		bool tieVisualStyleToGameMode = false;
		bool doppelgangerFlux = true;

		template <typename Self = VisualStyle>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("preset", &Self::preset),
				std::make_pair("tieVisualStyleToGameMode", &Self::tieVisualStyleToGameMode),
				std::make_pair("doppelgangerFlux", &Self::doppelgangerFlux)
			);
		}
	} VisualStyle;

	struct PacRoutes {
		bool stageFixes = true;
		bool ps2Textures = true;
		bool cutsceneModels = true;
		bool grammarAlignmentFix = true;
		bool revampedMenus = true;

		template <typename Self = PacRoutes>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("stageFixes", &Self::stageFixes),
				std::make_pair("ps2Textures", &Self::ps2Textures),
				std::make_pair("cutsceneModels", &Self::cutsceneModels),
				std::make_pair("grammarAlignmentFix", &Self::grammarAlignmentFix),
				std::make_pair("revampedMenus", &Self::revampedMenus)
			);
		}
	} PacRoutes;

	struct Camera {
		float fovMultiplier = 1.2f;
		float cutsceneFovMultiplier = 1.0f;
		uint8 sensitivityLevel = 5;
		uint8 followUpSpd = 0;
		uint8 distance = 2;
		uint8 lockOnDistance = 2;
		uint8 verticalTilt = 0;
		uint8 orbitMode = ORBITMODE::FULL_ORBIT;
		bool invertX = true;
		bool invertY = false;
		bool autoCenterVertical = true;
		float acceleration = 2.0f;
		float smoothingMs = 15.0f;
		uint8 autoAdjust = 0;
		uint8 rightStickCameraCentering = RIGHTSTICKCENTERCAM::ON;
		uint8 cameraShake = CAMERASHAKE::ONLY_IN_SINGLE_PLAYER_CAM;
		bool disableBossCamera = false;
		uint8 multiplayerCameraMode = MULTIPLAYERCAMERA::SPLITSCREEN;
		bool singlePlayerSharedCamera = true;
		bool panoramicCam = false;
		bool thirdPersonCamera = true;
		bool wallPullIn = true;

		template <typename Self = Camera>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("fovMultiplier", &Self::fovMultiplier),
				std::make_pair("cutsceneFovMultiplier", &Self::cutsceneFovMultiplier),
				std::make_pair("sensitivityLevel", &Self::sensitivityLevel),
                std::make_pair("followUpSpd", &Self::followUpSpd),
                std::make_pair("distance", &Self::distance),
                std::make_pair("lockOnDistance", &Self::lockOnDistance),
                std::make_pair("verticalTilt", &Self::verticalTilt),
                std::make_pair("orbitMode", &Self::orbitMode),
                std::make_pair("invertX", &Self::invertX),
                std::make_pair("invertY", &Self::invertY),
                std::make_pair("autoCenterVertical", &Self::autoCenterVertical),
                std::make_pair("acceleration", &Self::acceleration),
                std::make_pair("smoothingMs", &Self::smoothingMs),
                std::make_pair("autoAdjust", &Self::autoAdjust),
                std::make_pair("rightStickCameraCentering", &Self::rightStickCameraCentering),
				std::make_pair("cameraShake", &Self::cameraShake),
                std::make_pair("disableBossCamera", &Self::disableBossCamera),
				std::make_pair("multiplayerCameraMode", &Self::multiplayerCameraMode),
				std::make_pair("singlePlayerSharedCamera", &Self::singlePlayerSharedCamera),
				std::make_pair("panoramicCam", &Self::panoramicCam),
                std::make_pair("thirdPersonCamera", &Self::thirdPersonCamera),
                std::make_pair("wallPullIn", &Self::wallPullIn)
			);
		}
	} Camera;

	struct StyleSwitchFX {

		struct Flux {
			bool enable = true;
			uint8 type = STYLESWITCHVFXTYPE::CRIMSON;

			uint8 fluxColor[8][4] = {
				// r   g  b  a 
				{ 250, 237, 54, 255 }, //trick  
				{ 252, 45, 45, 255 }, //sword  
				{ 72, 49, 255, 255 }, //gun    
				{ 47, 255, 72, 255 }, //royal  
				{ 255, 55, 221, 255 }, //quick  
				{ 255, 146, 65, 255 }, //doppel 
				{ 65, 151, 237, 255 }, //darkslayer 
				{ 0, 25, 30, 255 } // vergil
			};

			uint8 fluxSwooshColor[8][4] = {
				// r   g  b  a 
				{ 240, 255, 0, 255 }, //trick  
				{ 255, 0, 0, 255 }, //sword  
				{ 28, 0, 255, 255 }, //gun    
				{ 0, 255, 35, 255 }, //royal  
				{ 255, 0, 215, 255 }, //quick  
				{ 255, 109, 0, 255 }, //doppel 
				{ 65, 151, 237, 255 }, //darkslayer 
				{ 0, 25, 30, 255 } // vergil
			};
			bool customSwooshColors = true;

			template <typename Self = Flux>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("enable", &Self::enable),
					std::make_pair("type", &Self::type),
                    std::make_pair("fluxColor", &Self::fluxColor),
					std::make_pair("fluxSwooshColor", &Self::fluxSwooshColor),
					std::make_pair("customSwooshColors", &Self::customSwooshColors)
				);
			}

		} Flux;

		struct Text {
			bool textEnabled = true;
			bool interruptPreviousText = false;
			bool followCharacterRotation = true;
			float maxAlpha = 0.9f;
			float size = 1.0f;

			uint8 color[9][4] = {
				// r   g  b  a  // though alpha is used in maxAlpha instead
				{ 255, 255, 176, 255 }, //trick  
				{ 248, 153, 153, 255 }, //sword  
				{ 168, 186, 246, 255 }, //gun    
				{ 190, 252, 200, 200 }, //royal  
				{ 237, 195, 252, 255 }, //quick  
				{ 252, 226, 203, 255 }, //doppel 
				{ 255, 255, 255, 255 }, //dt     
				{ 255, 255, 255, 255 }, //dte    
				{ 255, 255, 255, 255 }, //ready  
			};

			template <typename Self = Text>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("textEnabled", &Self::textEnabled),
					std::make_pair("interruptPreviousText", &Self::interruptPreviousText),
					std::make_pair("followCharacterRotation", &Self::followCharacterRotation),
					std::make_pair("maxAlpha", &Self::maxAlpha),
					std::make_pair("size", &Self::size),
                    std::make_pair("color", &Self::color)
				);
			}

		} Text;

		struct Overlay {
			bool enable = true;
			float intensity = 0.8f;      // peak blend toward the style colour, 0..1
			float attackSeconds = 0.06f;
			float releaseSeconds = 0.4f; // fade out duration in seconds

			template <typename Self = Overlay>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("enable", &Self::enable),
					std::make_pair("intensity", &Self::intensity),
					std::make_pair("attackSeconds", &Self::attackSeconds),
					std::make_pair("releaseSeconds", &Self::releaseSeconds)
				);
			}

		} Overlay;

		template <typename Self = StyleSwitchFX>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("Flux", &Self::Flux),
				std::make_pair("Text", &Self::Text),
				std::make_pair("Overlay", &Self::Overlay)
				);
		}

	} StyleSwitchFX;

	struct Color {
		uint8 airHike[5][4] = {
			{128, 0, 0, 200},
			{96, 128, 144, 200},
			{160, 64, 16, 200},
			{112, 64, 160, 200},
			{128, 128, 128, 200},
		};

		struct Trickster {
			uint8 skyStar[4] = { 255, 0, 0, 200 };

			template <typename Self = Trickster>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("skyStar", &Self::skyStar)
				);
			}
		} Trickster;

		struct Royalguard {
			uint8 ultimate[4] = { 143, 112, 48, 200 };

			template <typename Self = Royalguard>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("ultimate", &Self::ultimate)
				);
			}
		} Royalguard;

		struct Doppelganger {
			uint8 clone[4] = { 16, 16, 16, 48 };
			uint8 vergilClone[4] = { 7, 100, 180, 126 };

			template <typename Self = Doppelganger>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("clone", &Self::clone),
					std::make_pair("vergilClone", &Self::vergilClone)
				);
			}
		} Doppelganger;

		struct Aura {
			uint8 dante[5][4] = {
				{128, 0, 0, 200},
				{96, 128, 144, 200},
				{160, 64, 16, 200},
				{112, 64, 160, 200},
				{128, 128, 128, 200},
			};
			uint8 sparda[4] = { 128, 0, 0, 200 };
			uint8 vergil[3][4] = {
				{32, 64, 128, 200},
				{32, 64, 128, 200},
				{32, 64, 128, 200},
			};
			uint8 neroAngelo[4] = { 64, 0, 255, 200 };

			template <typename Self = Aura>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("dante", &Self::dante),
					std::make_pair("sparda", &Self::sparda),
					std::make_pair("vergil", &Self::vergil),
					std::make_pair("neroAngelo", &Self::neroAngelo)
				);
			}
		} Aura;

		template <typename Self = Color>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("airHike", &Self::airHike),
				std::make_pair("Trickster", &Self::Trickster),
				std::make_pair("Royalguard", &Self::Royalguard),
				std::make_pair("Doppelganger", &Self::Doppelganger),
				std::make_pair("Aura", &Self::Aura)
			);
		}
	} Color;

	struct VFX {
		bool delayedComboVFX = true;
		uint8 delayedComboColor[4] = { 48, 0, 10, 255 };
		bool royalBlockVFX = true;
		uint8 royalBlockColor[4] = { 226, 4, 50, 255 };
		bool dtExplosionVFX = true;
		uint8 dtExplosionColorDante[4] = { 48, 0, 10, 255 };
		uint8 dtExplosionColorVergil[4] = { 2, 16, 43, 255 };
		uint8 doppelgangerFluxColors[3][4] = {
			{ 0xF7, 0x20, 0x20, 0x33 },
			{ 0xFC, 0xFF, 0x00, 0x33 },
			{ 0x00, 0x00, 0xFF, 0x33 },
		};
		bool dtActivationVibration = true;
		bool originalJDCReference = false;

		template <typename Self = VFX>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("delayedComboVFX", &Self::delayedComboVFX),
				std::make_pair("delayedComboColor", &Self::delayedComboColor),
				std::make_pair("royalBlockVFX", &Self::royalBlockVFX),
				std::make_pair("royalBlockColor", &Self::royalBlockColor),
				std::make_pair("dtExplosionVFX", &Self::dtExplosionVFX),
				std::make_pair("dtExplosionColorDante", &Self::dtExplosionColorDante),
				std::make_pair("dtExplosionColorVergil", &Self::dtExplosionColorVergil),
				std::make_pair("doppelgangerFluxColors", &Self::doppelgangerFluxColors),
				std::make_pair("dtActivationVibration", &Self::dtActivationVibration),
				std::make_pair("originalJDCReference", &Self::originalJDCReference)
			);
		}
	} VFX;

	// Startup-only switches for the memory limit increase patches (Memory.cpp, File.cpp). All false = patches on.
	// They are only honoured in Debug builds; Release builds ignore the values.
	struct Memlimit {
#ifndef NDEBUG
		static constexpr bool available = true;
#else
		static constexpr bool available = false;
#endif
		bool disableD3DBuffers = false;
		bool disableHeapSizes = false;
		bool disableBlockSizes = false;
		bool disableRenderPools = false;
		bool legacyFileMemory = false;

		template <typename Self = Memlimit>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("disableD3DBuffers", &Self::disableD3DBuffers),
				std::make_pair("disableHeapSizes", &Self::disableHeapSizes),
				std::make_pair("disableBlockSizes", &Self::disableBlockSizes),
				std::make_pair("disableRenderPools", &Self::disableRenderPools),
				std::make_pair("legacyFileMemory", &Self::legacyFileMemory)
			);
		}
	} Memlimit;

	struct SFX {
		uint8 changeGunSound = 0;
		uint8 changeDevilArmSound = 0;
		uint8 changeWeaponEffectVolume = 100;
		uint8 styleChangeNew = 1;
		uint8 styleChangeVolume = 100;
		uint8 styleChangeSnapVolume = 100;
		uint8 styleChangeVoiceOverVolume = 100;
		uint8 sprintEffectVolume = 100;
		uint8 dTInL1Volume = 100;
		uint8 dTInL2Volume = 100;
		uint8 dTOutVolume = 100;
		uint8 dTReadyVolume = 100;
		uint8 doppelInVolume = 100;
		uint8 doppelOutVolume = 100;
		uint8 quickInVolume = 100;
		uint8 quickOutVolume = 100;
		uint8 announcerVolume = 100;
		uint32 styleRankAnnouncerCooldownSec = 30;
		bool onlyResetAnnouncerWhenHit = true;
		uint8 delayedComboEffectType = 0;
		uint8 delayedComboIndicatorVolume = 100;
		uint8 royalBlockVolume = 100;
		uint8 normalBlockVolume = 100;
		uint8 dTEStartLoopVolume = 100;
		uint8 dTEFinishVolume = 100;
		uint8 dTEReleaseVolume = 100;

		template <typename Self = SFX>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("changeGunSound", &Self::changeGunSound),
                std::make_pair("changeDevilArmSound", &Self::changeDevilArmSound),
                std::make_pair("changeWeaponEffectVolume", &Self::changeWeaponEffectVolume),
				std::make_pair("styleChangeNew", &Self::styleChangeNew),
                std::make_pair("styleChangeVolume", &Self::styleChangeVolume),
				std::make_pair("styleChangeSnapVolume", &Self::styleChangeSnapVolume),
                std::make_pair("styleChangeVoiceOverVolume", &Self::styleChangeVoiceOverVolume),
                std::make_pair("sprintEffectVolume", &Self::sprintEffectVolume),
                std::make_pair("dTInL1Volume", &Self::dTInL1Volume),
                std::make_pair("dTInL2Volume", &Self::dTInL2Volume),
                std::make_pair("dTOutVolume", &Self::dTOutVolume),
                std::make_pair("dTReadyVolume", &Self::dTReadyVolume),
                std::make_pair("doppelInVolume", &Self::doppelInVolume),
                std::make_pair("doppelOutVolume", &Self::doppelOutVolume),
                std::make_pair("quickInVolume", &Self::quickInVolume),
				std::make_pair("quickOutVolume", &Self::quickOutVolume),
                std::make_pair("announcerVolume", &Self::announcerVolume),
                std::make_pair("styleRankAnnouncerCooldownSec", &Self::styleRankAnnouncerCooldownSec),
				std::make_pair("onlyResetAnnouncerWhenHit", &Self::onlyResetAnnouncerWhenHit),
				std::make_pair("delayedComboIndicatorVolume", &Self::delayedComboIndicatorVolume),
				std::make_pair("delayedComboEffectType", &Self::delayedComboEffectType),
				std::make_pair("royalBlockVolume", &Self::royalBlockVolume),
				std::make_pair("normalBlockVolume", &Self::normalBlockVolume),
				std::make_pair("dTEStartLoopVolume", &Self::dTEStartLoopVolume),
				std::make_pair("dTEFinishVolume", &Self::dTEFinishVolume),
				std::make_pair("dTEReleaseVolume", &Self::dTEReleaseVolume)
			);
		}
	} SFX;

	struct Visual {
		bool clothPhysicsEnhancement = true;
		bool moreTauntsAnimations = true;
		uint8 danteAmulet = DANTE_AMULET::ON;

		template <typename Self = Visual>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("clothPhysicsEnhancement", &Self::clothPhysicsEnhancement),
				std::make_pair("moreTauntsAnimations", &Self::moreTauntsAnimations),
				std::make_pair("danteAmulet", &Self::danteAmulet)
			);
		}
	} Visual;

	struct Sound {
		uint8 channelVolumes[CHANNEL::MAX] = {
			100,
			100,
			100,
			100,
			100,
			100,
			100,
			100,
			100,
			100,
			100,
		};
		bool overrideMissionStartSong = false;
		bool crimsonModeChangesMusic = true;

		template <typename Self = Sound>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("channelVolumes", &Self::channelVolumes),
				std::make_pair("overrideMissionStartSong", &Self::overrideMissionStartSong),
				std::make_pair("crimsonModeChangesMusic", &Self::crimsonModeChangesMusic)
			);
		}
	} Sound;

	struct MusicSwitcher {
		bool enabled = false;
		// Empty selects nothing; the feature stays inert until a playlist with songs is picked.
		std::string battlePlaylist;
		std::string danteBattlePlaylist;
		std::string vergilBattlePlaylist;
		bool perCharacterPools = false;
		// Experiment: a mid-fight character swap also moves the song to the new
		// character's pool instead of keeping the one the fight started with.
		bool switchPlaylistOnCharacterSwap = false;
		// Also lists the game's own music in data\dmc3\afs\sound, so vanilla tracks
		// can be mixed into playlists.
		bool includeVanillaSongs = false;
		bool randomStartDefault = true;
		// Start window every newly added song gets; the playlist rows still edit
		// each song on their own.
		uint8 defaultStartMinPercent = 20;
		uint8 defaultStartMaxPercent = 80;
		bool keepPlayingInBloodyPalace = false;
		// Level every song is measured onto. Lower means quieter; see
		// MusicSwitcherLoudness for how the default was arrived at.
		float normalizeTargetLufs = MusicSwitcherLoudness::kDefaultTargetLufs;
		bool nowPlayingBanner = true;
		float bannerSeconds = 4.0f;
		bool bannerShowArtwork = true;

		template <typename Self = MusicSwitcher>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("enabled", &Self::enabled),
				std::make_pair("battlePlaylist", &Self::battlePlaylist),
				std::make_pair("danteBattlePlaylist", &Self::danteBattlePlaylist),
				std::make_pair("vergilBattlePlaylist", &Self::vergilBattlePlaylist),
				std::make_pair("perCharacterPools", &Self::perCharacterPools),
				std::make_pair("switchPlaylistOnCharacterSwap",
					&Self::switchPlaylistOnCharacterSwap),
				std::make_pair("includeVanillaSongs", &Self::includeVanillaSongs),
				std::make_pair("randomStartDefault", &Self::randomStartDefault),
				std::make_pair("defaultStartMinPercent", &Self::defaultStartMinPercent),
				std::make_pair("defaultStartMaxPercent", &Self::defaultStartMaxPercent),
				std::make_pair("keepPlayingInBloodyPalace", &Self::keepPlayingInBloodyPalace),
				std::make_pair("normalizeTargetLufs", &Self::normalizeTargetLufs),
				std::make_pair("nowPlayingBanner", &Self::nowPlayingBanner),
				std::make_pair("bannerSeconds", &Self::bannerSeconds),
				std::make_pair("bannerShowArtwork", &Self::bannerShowArtwork)
			);
		}
	} MusicSwitcher;

	struct PlayerProperties {
		uint8 playerColor[PLAYER_COUNT][4] = {
			// r   g  b  a  
			{ 222, 23, 49, 255 }, // 1P 
			{ 117, 23, 222, 255 }, // 2P  
			{ 255, 230, 0, 255 }, // 3P    
			{ 0, 192, 70, 255 }, // 4P
		};

		std::string playerName[PLAYER_COUNT] = {
			// r   g  b  a  
			"Player 1", // 1P 
			"Player 2", // 2P  
			"Player 3", // 3P    
			"Player 4", // 4P
		};

		template <typename Self = PlayerProperties>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("playerColor", &Self::playerColor),
				std::make_pair("playerName", &Self::playerName)
			);
		}
	} PlayerProperties;

	struct System {
		// Fullscreen and Windowed use a DXGI flip model swap chain, Legacy Fullscreen keeps the game's own exclusive fullscreen.
		int32 windowMode = WINDOWMODE::FULLSCREEN;
		bool legacyFullscreen = false;

		int32 Mode() const {
			if (windowMode == WINDOWMODE::WINDOWED) {
				return DISPLAYMODE::WINDOWED;
			}

			return legacyFullscreen ? DISPLAYMODE::EXCLUSIVE_FULLSCREEN : DISPLAYMODE::BORDERLESS_FULLSCREEN;
		}
		// Index into the detected monitors, 0 = primary.
		int32 monitorIndex = 0;
		// Resolution of Windowed and Legacy Fullscreen, Fullscreen uses the monitor's. Unset (0) starts at the game's own resolution.
		int32 resolutionWidth = 0;
		int32 resolutionHeight = 0;
		// Render resolution as a percentage of the resolution above. Not used by Exclusive Fullscreen.
		int32 internalResolutionPercent = 100;

		std::string gpu = "";

		float fpsCap = 120.0f;
		bool fpsUnlocked = false;

		bool nvidiaReflex = false;
		bool nvidiaReflexBoost = false;

		bool disableMenuFadeouts = false;

		// Most Menu animations speed should now be consistent at all FPS targets, this controls the playback speed.
		float menuAnimationSpeed = 100.0f;

		// The game's edge based anti-aliasing pass (the launcher's Antialiasing option).
		bool antiAliasing = false;

		// Removes the black bars the game draws during cutscenes.
		bool disableCutsceneLetterbox = false;

		bool ultrawideFix = true;
		bool cullingFix = true;

		// Button prompt files live under Crimson\assets\buttons
		std::string buttonPrompts = "Xbox";

		struct BlendingEffects {
			bool ghosting = false;
			bool ghostingTint = true;
			bool colorFilter = true;
			bool bloom = true;
			bool fogMist = true;
			bool warp = true;
			bool depthOfField = true;
			bool disableAll = false;

			template <typename Self = BlendingEffects>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("ghosting", &Self::ghosting),
					std::make_pair("ghostingTint", &Self::ghostingTint),
					std::make_pair("colorFilter", &Self::colorFilter),
					std::make_pair("bloom", &Self::bloom),
					std::make_pair("fogMist", &Self::fogMist),
					std::make_pair("warp", &Self::warp),
					std::make_pair("depthOfField", &Self::depthOfField),
					std::make_pair("disableAll", &Self::disableAll)
				);
			}
		} BlendingEffects;

		float windowSizeX = 9999.0f;
		float windowSizeY = 9999.0f;
		float windowPosX = 9999.0f;
		float windowPosY = 9999.0f;

		template <typename Self = System>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("windowMode", &Self::windowMode),
				std::make_pair("legacyFullscreen", &Self::legacyFullscreen),
				std::make_pair("monitorIndex", &Self::monitorIndex),
				std::make_pair("resolutionWidth", &Self::resolutionWidth),
				std::make_pair("resolutionHeight", &Self::resolutionHeight),
				std::make_pair("internalResolutionPercent", &Self::internalResolutionPercent),
				std::make_pair("gpu", &Self::gpu),
				std::make_pair("fpsCap", &Self::fpsCap),
				std::make_pair("fpsUnlocked", &Self::fpsUnlocked),
				std::make_pair("nvidiaReflex", &Self::nvidiaReflex),
				std::make_pair("nvidiaReflexBoost", &Self::nvidiaReflexBoost),
				std::make_pair("disableMenuFadeouts", &Self::disableMenuFadeouts),
				std::make_pair("menuAnimationSpeed", &Self::menuAnimationSpeed),
				std::make_pair("antiAliasing", &Self::antiAliasing),
				std::make_pair("disableCutsceneLetterbox", &Self::disableCutsceneLetterbox),
				std::make_pair("ultrawideFix", &Self::ultrawideFix),
				std::make_pair("cullingFix", &Self::cullingFix),
				std::make_pair("buttonPrompts", &Self::buttonPrompts),
				std::make_pair("BlendingEffects", &Self::BlendingEffects),
				std::make_pair("windowSizeX",&Self::windowSizeX),
				std::make_pair("windowSizeY", &Self::windowSizeY),
				std::make_pair("windowPosX", &Self::windowPosX),
				std::make_pair("windowPosY", &Self::windowPosY)
			);
		}
	} System;

	struct CachedSettings {
		uint8 lastMaxMeleeWeaponCount[PLAYER_COUNT][CHARACTER_COUNT] = {
			{ 5, 5, 5}, // 1P
			{ 5, 5, 5}, // 2P
			{ 5, 5, 5}, // 3P
			{ 5, 5, 5}, // 4P
		};

		uint8 lastMaxRangedWeaponCount[PLAYER_COUNT][CHARACTER_COUNT] = {
			{ 5, 5, 5}, // 1P
			{ 5, 5, 5}, // 2P
			{ 5, 5, 5}, // 3P
			{ 5, 5, 5}, // 4P
		};

		uint8 lastMaxMeleeWeaponCountVergil[PLAYER_COUNT][CHARACTER_COUNT] = {
			{ 3, 3, 3}, // 1P
			{ 3, 3, 3}, // 2P
			{ 3, 3, 3}, // 3P
			{ 3, 3, 3}, // 4P
		};

		uint8 lastEquippedMeleeWeapons[PLAYER_COUNT][CHARACTER_COUNT][MELEE_WEAPON_COUNT_DANTE] = {
			{ // 1P
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE }, // Character 0
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE }, // Character 1
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE }  // Character 2
			},
			{ // 2P
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE },
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE },
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE }
			},
			{ // 3P
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE },
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE },
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE }
			},
			{ // 4P
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE },
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE },
				{ WEAPON::REBELLION, WEAPON::CERBERUS, WEAPON::AGNI_RUDRA, WEAPON::NEVAN, WEAPON::BEOWULF_DANTE }
			}
		};

		uint8 lastEquippedRangedWeapons[PLAYER_COUNT][CHARACTER_COUNT][RANGED_WEAPON_COUNT_DANTE] = {
			{ // 1P
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN }, // Character 0
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN }, // Character 1
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN }  // Character 2
			},
			{ // 2P
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN },
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN },
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN }
			},
			{ // 3P
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN },
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN },
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN }
			},
			{ // 4P
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN },
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN },
				{ WEAPON::EBONY_IVORY, WEAPON::SHOTGUN, WEAPON::ARTEMIS, WEAPON::SPIRAL, WEAPON::KALINA_ANN }
			}
		};

		uint8 lastEquippedMeleeWeaponsVergil[PLAYER_COUNT][CHARACTER_COUNT][MELEE_WEAPON_COUNT_VERGIL] = {
			{ // 1P
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE}, // Character 0
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE}, // Character 1
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE}  // Character 2
			},
			{ // 2P
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE},
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE},
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE}
			},
			{ // 3P
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE},
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE},
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE}
			},
			{ // 4P
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE},
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE},
				{ WEAPON::YAMATO_VERGIL, WEAPON::BEOWULF_VERGIL, WEAPON::YAMATO_FORCE_EDGE}
			}
		};

		// Volumes Classic Visual Style muted, put back by Hybrid/Modern
		uint8 preClassicVolumes[13] = { 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100, 100 };

		template <typename Self = CachedSettings>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("lastMaxMeleeWeaponCount", &Self::lastMaxMeleeWeaponCount),
				std::make_pair("lastMaxRangedWeaponCount", &Self::lastMaxRangedWeaponCount),
				std::make_pair("lastMaxMeleeWeaponCountVergil", &Self::lastMaxMeleeWeaponCountVergil),
				std::make_pair("lastEquippedMeleeWeapons", &Self::lastEquippedMeleeWeapons),
				std::make_pair("lastEquippedRangedWeapons", &Self::lastEquippedRangedWeapons),
				std::make_pair("lastEquippedMeleeWeaponsVergil", &Self::lastEquippedMeleeWeaponsVergil),
				std::make_pair("preClassicVolumes", &Self::preClassicVolumes)
			);
		}
	} CachedSettings;

	struct Onboarding {
		uint8 welcomeStage = 0; // 0=text welcome, 1=game mode, 2=visual style, 3=camera, 4=done
		bool gameClearQuestionComplete = false;
		bool reportedGameClear = false;
		bool darkslayerUnlockNoticeSeen = false;

		template <typename Self = Onboarding>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("welcomeStage", &Self::welcomeStage),
				std::make_pair("answeredGameClear", &Self::gameClearQuestionComplete),
				std::make_pair("reportedGameClear", &Self::reportedGameClear),
				std::make_pair("darkslayerUnlockNoticeSeen", &Self::darkslayerUnlockNoticeSeen)
			);
		}
	} Onboarding;

	template <typename Self = CrimsonConfig>
	static constexpr auto Metadata() {
		return std::make_tuple(
			std::make_pair("MultiplayerHUD", &Self::MultiplayerHUD),
			std::make_pair("MultiplayerBarsWorldSpace", &Self::MultiplayerBarsWorldSpace),
			std::make_pair("GUI", &Self::GUI),
			std::make_pair("WeaponWheel", &Self::WeaponWheel),
            std::make_pair("CrimsonHudAddons", &Self::CrimsonHudAddons),
			std::make_pair("HudOptions", &Self::HudOptions),
			std::make_pair("VisualStyle", &Self::VisualStyle),
			std::make_pair("PacRoutes", &Self::PacRoutes),
            std::make_pair("Camera", &Self::Camera),
            std::make_pair("StyleSwitchFX", &Self::StyleSwitchFX),
			std::make_pair("Color", &Self::Color),
			std::make_pair("VFX", &Self::VFX),
			std::make_pair("Memlimit", &Self::Memlimit),
            std::make_pair("SFX", &Self::SFX),
			std::make_pair("Visual", &Self::Visual),
			std::make_pair("Sound", &Self::Sound),
			std::make_pair("MusicSwitcher", &Self::MusicSwitcher),
			std::make_pair("PlayerProperties", &Self::PlayerProperties),
			std::make_pair("System", &Self::System),
			std::make_pair("CachedSettings", &Self::CachedSettings),
			std::make_pair("Onboarding", &Self::Onboarding)
		);
	}
};

// Same as in old ddmk, but with new config variables. We declare three config variables, each
// serving a different purpose:
// 
// -- defaultCrimsonConfig will retain our default values for all configurations.
// -- queuedCrimsonConfig will retain config information as shown in the GUI.
// -- activeCrimsonConfig will be our main and most current config variable to be read in functions.
// GUI functions in CrimsonGUI typically change queued and active configs in conjunction with one another.
// 
// Legacy ddmk Configs are present in Config.hpp
// - Mia

extern CrimsonConfig defaultCrimsonConfig;
extern CrimsonConfig queuedCrimsonConfig;
extern CrimsonConfig activeCrimsonConfig;
#pragma pack(pop)
#pragma optimize("", on) // Re-enable optimizations