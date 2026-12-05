#pragma once

#include <stdint.h>
#include "Core/Core.hpp"
#include "Core/Macros.h"
#include "Exp.hpp"
#include "Vars.hpp"
#include "CrimsonConfigGameplay.hpp"

#include "Core/DebugSwitch.hpp"
#include "MusicSwitcherLoudness.hpp"
#pragma optimize("", off) // Disable all optimizations
#pragma pack(push, 8)

#define NUM_GAMEPADBINDS 18
#define NUM_KEYBINDS 24
#define NUM_DIRECT_WEAPON_BINDS 10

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

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("showPlayerTags", &MultiplayerHUD::showPlayerTags)
			);
		}
	} MultiplayerHUD;

	struct MultiplayerBarsWorldSpace {
		bool show = true;
		uint8 show1PBar = HUDELEMENTSHOWSTATE::ONLY_IN_MP;
        bool showOutOfViewIcons = true;
		bool showPlayerNames = true;

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("show", &MultiplayerBarsWorldSpace::show),
				std::make_pair("show1PBar", &MultiplayerBarsWorldSpace::show1PBar),
                std::make_pair("showOutOfViewIcons", &MultiplayerBarsWorldSpace::showOutOfViewIcons),
				std::make_pair("showPlayerNames", &MultiplayerBarsWorldSpace::showPlayerNames)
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

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("transparencyMode", &GUI::transparencyMode),
				std::make_pair("opacity", &GUI::opacity),
				std::make_pair("pauseWhenOpened", &GUI::pauseWhenOpened),
				std::make_pair("sounds", &GUI::sounds),
				std::make_pair("cheatsPopup", &GUI::cheatsPopup),
				std::make_pair("disableGamepadShortcut", &GUI::disableGamepadShortcut)
			);
		}
	} GUI;

	struct WeaponWheel {
		bool analogSwitching = true;
		bool disableCameraRotation = true;
		std::string theme = "Crimson";
		uint8 scale = HUDELEMENTSCALESTATE::SMALL;
		uint8 alwaysShow = HUDELEMENTSHOWSTATE::ONLY_IN_MP;
		bool force1PMultiplayerPosScale = false;
		bool hide = false;
		uint8 worldSpaceWheels = HUDELEMENTSHOWSTATE::ONLY_IN_MP;
		uint8 worldSpaceAlwaysShow = HUDELEMENTSHOWSTATE::OFF;
		uint8 splitscreenWheels = SPLITSCREENWHEELS::NORMAL;

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("analogSwitching", &WeaponWheel::analogSwitching),
				std::make_pair("disableCameraRotation", &WeaponWheel::disableCameraRotation),
				std::make_pair("theme", &WeaponWheel::theme),
				std::make_pair("scale", &WeaponWheel::scale),
				std::make_pair("alwaysShow", &WeaponWheel::alwaysShow),
				std::make_pair("force1PMultiplayerPosScale", &WeaponWheel::force1PMultiplayerPosScale),
				std::make_pair("hide", &WeaponWheel::hide),
				std::make_pair("worldSpaceWheels", &WeaponWheel::worldSpaceWheels),
				std::make_pair("worldSpaceAlwaysShow", &WeaponWheel::worldSpaceAlwaysShow),
				std::make_pair("splitscreenWheels", &WeaponWheel::splitscreenWheels)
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
		bool stylishPtsCounter = true;
		uint8 missionTimerDisplay = MISSIONTIMERDISPLAY::ONLY_IN_BP;
		bool lockOn = true;
		bool lockOnStunDisplacement = true;
		bool stunDisplacementNumericHud = false;
		bool lockOnColorsCharacter = true;
		std::string selectedStyleRanks = "Crimson";
		std::string selectedStyleRanksAccolades = "1 - DMC3Default";

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("positionings", &CrimsonHudAddons::positionings),
				std::make_pair("stylesDisplay", &CrimsonHudAddons::stylesDisplay),
				std::make_pair("displayStyleNames", &CrimsonHudAddons::displayStyleNames),
				std::make_pair("styleNamesSet", &CrimsonHudAddons::styleNamesSet),
                std::make_pair("redOrbCounter", &CrimsonHudAddons::redOrbCounter),
                std::make_pair("styleRanksMeter", &CrimsonHudAddons::styleRanksMeter),
				std::make_pair("missionTimerDisplay", &CrimsonHudAddons::missionTimerDisplay),
				std::make_pair("stylishPtsCounter", &CrimsonHudAddons::stylishPtsCounter),
                std::make_pair("lockOn", &CrimsonHudAddons::lockOn),
				std::make_pair("lockOnStunDisplacement", &CrimsonHudAddons::lockOnStunDisplacement),
				std::make_pair("stunDisplacementNumericHud", &CrimsonHudAddons::stunDisplacementNumericHud),
				std::make_pair("lockOnColorsCharacter", &CrimsonHudAddons::lockOnColorsCharacter),
				std::make_pair("selectedStyleRanks", &CrimsonHudAddons::selectedStyleRanks),
				std::make_pair("selectedStyleRanksAccolades", &CrimsonHudAddons::selectedStyleRanksAccolades)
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
		uint8 hudScale = HUDSCALE::SMALLER; // single player only
		uint8 hudAnchoring = HUDANCHORING::CENTERED_16_9; // ultrawide only

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("hideStyleMeter", &HudOptions::hideStyleMeter),
				std::make_pair("hideMainHUD", &HudOptions::hideMainHUD),
				std::make_pair("hideLockOn", &HudOptions::hideLockOn),
				std::make_pair("hideBossHUD", &HudOptions::hideBossHUD),
				std::make_pair("forceVisibleHUD", &HudOptions::forceVisibleHUD),
				std::make_pair("disableStyleRankHudFadeout", &HudOptions::disableStyleRankHudFadeout),
				std::make_pair("selectedHUD", &HudOptions::selectedHUD),
				std::make_pair("hudScale", &HudOptions::hudScale),
				std::make_pair("hudAnchoring", &HudOptions::hudAnchoring)
			);
		}
	} HudOptions;

	struct VisualStyle {
		uint8 preset = VISUALSTYLEPRESETS::MODERN;
		bool tieVisualStyleToGameMode = false;

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("preset", &VisualStyle::preset),
				std::make_pair("tieVisualStyleToGameMode", &VisualStyle::tieVisualStyleToGameMode)
			);
		}
	} VisualStyle;

	struct Camera {
		float fovMultiplier = 1.2f;
		float cutsceneFovMultiplier = 1.0f;
		uint8 sensitivity = 2;
		uint8 followUpSpd = 0;
		uint8 followUpSpdSplitscreen = 2;
		uint8 distance = 2;
		uint8 lockOnDistance = 2;
		uint8 verticalTilt = 0;
		bool lockedOff = true;
		bool invertX = true;
		uint8 autoAdjust = 0;
		uint8 rightStickCameraCentering = RIGHTSTICKCENTERCAM::ON;
		uint8 cameraShake = CAMERASHAKE::ONLY_IN_SINGLE_PLAYER_CAM;
		bool disableBossCamera = false;
		uint8 multiplayerCameraMode = MULTIPLAYERCAMERA::SPLITSCREEN;
		bool singlePlayerSharedCamera = true;
		bool panoramicCam = true;
		bool thirdPersonCamera = true;
		bool wallPullIn = true;

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("fovMultiplier", &Camera::fovMultiplier),
				std::make_pair("cutsceneFovMultiplier", &Camera::cutsceneFovMultiplier),
				std::make_pair("sensitivity", &Camera::sensitivity),
                std::make_pair("followUpSpd", &Camera::followUpSpd),
                std::make_pair("followUpSpdSplitscreen", &Camera::followUpSpdSplitscreen),
                std::make_pair("distance", &Camera::distance),
                std::make_pair("lockOnDistance", &Camera::lockOnDistance),
                std::make_pair("verticalTilt", &Camera::verticalTilt),
                std::make_pair("lockedOff", &Camera::lockedOff),
                std::make_pair("invertX", &Camera::invertX),
                std::make_pair("autoAdjust", &Camera::autoAdjust),
                std::make_pair("rightStickCameraCentering", &Camera::rightStickCameraCentering),
				std::make_pair("cameraShake", &Camera::cameraShake),
                std::make_pair("disableBossCamera", &Camera::disableBossCamera),
				std::make_pair("multiplayerCameraMode", &Camera::multiplayerCameraMode),
				std::make_pair("singlePlayerSharedCamera", &Camera::singlePlayerSharedCamera),
				std::make_pair("panoramicCam", &Camera::panoramicCam),
                std::make_pair("thirdPersonCamera", &Camera::thirdPersonCamera),
                std::make_pair("wallPullIn", &Camera::wallPullIn)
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
				{ 149, 65, 255, 255 }, //darkslayer 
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
				{ 81, 24, 161, 255 }, //darkslayer 
				{ 0, 25, 30, 255 } // vergil
			};
			bool customSwooshColors = true;

			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("enable", &StyleSwitchFX::Flux::enable),
					std::make_pair("type", &StyleSwitchFX::Flux::type),
                    std::make_pair("fluxColor", &StyleSwitchFX::Flux::fluxColor),
					std::make_pair("fluxSwooshColor", &StyleSwitchFX::Flux::fluxSwooshColor),
					std::make_pair("customSwooshColors", &StyleSwitchFX::Flux::customSwooshColors)
				);
			}

		} Flux;

		struct Text {
			bool textEnabled = false;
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

			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("textEnabled", &StyleSwitchFX::Text::textEnabled),
					std::make_pair("maxAlpha", &StyleSwitchFX::Text::maxAlpha),
					std::make_pair("size", &StyleSwitchFX::Text::size),
                    std::make_pair("color", &StyleSwitchFX::Text::color)
				);
			}

		} Text;

		struct Overlay {
			bool enable = true;
			float intensity = 0.8f;      // peak blend toward the style colour, 0..1
			float attackSeconds = 0.06f;
			float releaseSeconds = 0.4f; // fade out duration in seconds

			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("enable", &StyleSwitchFX::Overlay::enable),
					std::make_pair("intensity", &StyleSwitchFX::Overlay::intensity),
					std::make_pair("attackSeconds", &StyleSwitchFX::Overlay::attackSeconds),
					std::make_pair("releaseSeconds", &StyleSwitchFX::Overlay::releaseSeconds)
				);
			}

		} Overlay;

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("Flux", &StyleSwitchFX::Flux),
				std::make_pair("Text", &StyleSwitchFX::Text),
				std::make_pair("Overlay", &StyleSwitchFX::Overlay)
				);
		}

	} StyleSwitchFX;

	struct Color {
		uint8 airHike[5][4] = {
			{128, 0, 16, 200},
			{128, 0, 16, 200},
			{128, 0, 16, 200},
			{128, 0, 16, 200},
			{128, 0, 16, 200},
		};

		struct Trickster {
			uint8 skyStar[4] = { 128, 0, 16, 200 };

			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("skyStar", &Color::Trickster::skyStar)
				);
			}
		} Trickster;

		struct Royalguard {
			uint8 ultimate[4] = { 128, 0, 16, 200 };

			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("ultimate", &Color::Royalguard::ultimate)
				);
			}
		} Royalguard;

		struct Doppelganger {
			uint8 clone[4] = { 92, 11, 11, 48 };
			uint8 vergilClone[4] = { 11, 56, 92, 48 };

			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("clone", &Color::Doppelganger::clone),
					std::make_pair("vergilClone", &Color::Doppelganger::vergilClone)
				);
			}
		} Doppelganger;

		struct Aura {
			uint8 dante[5][4] = {
				{128, 0, 16, 200},
				{128, 0, 16, 200},
				{128, 0, 16, 200},
				{128, 0, 16, 200},
				{128, 0, 16, 200},
			};
			uint8 sparda[4] = { 128, 0, 0, 200 };
			uint8 vergil[3][4] = {
				{32, 64, 128, 200},
				{32, 64, 128, 200},
				{32, 64, 128, 200},
			};
			uint8 neroAngelo[4] = { 64, 0, 255, 200 };

			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("dante", &Color::Aura::dante),
					std::make_pair("sparda", &Color::Aura::sparda),
					std::make_pair("vergil", &Color::Aura::vergil),
					std::make_pair("neroAngelo", &Color::Aura::neroAngelo)
				);
			}
		} Aura;

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("airHike", &Color::airHike),
				std::make_pair("Trickster", &Color::Trickster),
				std::make_pair("Royalguard", &Color::Royalguard),
				std::make_pair("Doppelganger", &Color::Doppelganger),
				std::make_pair("Aura", &Color::Aura)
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
		bool dtActivationVibration = true;
		bool originalJDCReference = false;

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("delayedComboVFX", &VFX::delayedComboVFX),
				std::make_pair("delayedComboColor", &VFX::delayedComboColor),
				std::make_pair("royalBlockVFX", &VFX::royalBlockVFX),
				std::make_pair("royalBlockColor", &VFX::royalBlockColor),
				std::make_pair("dtExplosionVFX", &VFX::dtExplosionVFX),
				std::make_pair("dtExplosionColorDante", &VFX::dtExplosionColorDante),
				std::make_pair("dtExplosionColorVergil", &VFX::dtExplosionColorVergil),
				std::make_pair("dtActivationVibration", &VFX::dtActivationVibration),
				std::make_pair("originalJDCReference", &VFX::originalJDCReference)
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

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("disableD3DBuffers", &Memlimit::disableD3DBuffers),
				std::make_pair("disableHeapSizes", &Memlimit::disableHeapSizes),
				std::make_pair("disableBlockSizes", &Memlimit::disableBlockSizes),
				std::make_pair("disableRenderPools", &Memlimit::disableRenderPools),
				std::make_pair("legacyFileMemory", &Memlimit::legacyFileMemory)
			);
		}
	} Memlimit;

	struct SFX {
		uint8 changeGunNew = 1;
		uint8 changeDevilArmNew = 1;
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

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("changeGunNew", &SFX::changeGunNew),
                std::make_pair("changeDevilArmNew", &SFX::changeDevilArmNew),
                std::make_pair("changeWeaponEffectVolume", &SFX::changeWeaponEffectVolume),
				std::make_pair("styleChangeNew", &SFX::styleChangeNew),
                std::make_pair("styleChangeVolume", &SFX::styleChangeVolume),
				std::make_pair("styleChangeSnapVolume", &SFX::styleChangeSnapVolume),
                std::make_pair("styleChangeVoiceOverVolume", &SFX::styleChangeVoiceOverVolume),
                std::make_pair("sprintEffectVolume", &SFX::sprintEffectVolume),
                std::make_pair("dTInL1Volume", &SFX::dTInL1Volume),
                std::make_pair("dTInL2Volume", &SFX::dTInL2Volume),
                std::make_pair("dTOutVolume", &SFX::dTOutVolume),
                std::make_pair("dTReadyVolume", &SFX::dTReadyVolume),
                std::make_pair("doppelInVolume", &SFX::doppelInVolume),
                std::make_pair("doppelOutVolume", &SFX::doppelOutVolume),
                std::make_pair("quickInVolume", &SFX::quickInVolume),
				std::make_pair("quickOutVolume", &SFX::quickOutVolume),
                std::make_pair("announcerVolume", &SFX::announcerVolume),
                std::make_pair("styleRankAnnouncerCooldownSec", &SFX::styleRankAnnouncerCooldownSec),
				std::make_pair("onlyResetAnnouncerWhenHit", &SFX::onlyResetAnnouncerWhenHit),
				std::make_pair("delayedComboIndicatorVolume", &SFX::delayedComboIndicatorVolume),
				std::make_pair("delayedComboEffectType", &SFX::delayedComboEffectType),
				std::make_pair("royalBlockVolume", &SFX::royalBlockVolume),
				std::make_pair("normalBlockVolume", &SFX::normalBlockVolume),
				std::make_pair("dTEStartLoopVolume", &SFX::dTEStartLoopVolume),
				std::make_pair("dTEFinishVolume", &SFX::dTEFinishVolume),
				std::make_pair("dTEReleaseVolume", &SFX::dTEReleaseVolume)
			);
		}
	} SFX;

	struct Visual {
		bool clothPhysicsEnhancement = true;
		bool moreTauntsAnimations = true;
		uint8 danteAmulet = 0; // DANTE_AMULET

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("clothPhysicsEnhancement", &Visual::clothPhysicsEnhancement),
				std::make_pair("moreTauntsAnimations", &Visual::moreTauntsAnimations),
				std::make_pair("danteAmulet", &Visual::danteAmulet)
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

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("channelVolumes", &Sound::channelVolumes),
				std::make_pair("overrideMissionStartSong", &Sound::overrideMissionStartSong),
				std::make_pair("crimsonModeChangesMusic", &Sound::crimsonModeChangesMusic)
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

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("enabled", &MusicSwitcher::enabled),
				std::make_pair("battlePlaylist", &MusicSwitcher::battlePlaylist),
				std::make_pair("danteBattlePlaylist", &MusicSwitcher::danteBattlePlaylist),
				std::make_pair("vergilBattlePlaylist", &MusicSwitcher::vergilBattlePlaylist),
				std::make_pair("perCharacterPools", &MusicSwitcher::perCharacterPools),
				std::make_pair("switchPlaylistOnCharacterSwap",
					&MusicSwitcher::switchPlaylistOnCharacterSwap),
				std::make_pair("includeVanillaSongs", &MusicSwitcher::includeVanillaSongs),
				std::make_pair("randomStartDefault", &MusicSwitcher::randomStartDefault),
				std::make_pair("defaultStartMinPercent", &MusicSwitcher::defaultStartMinPercent),
				std::make_pair("defaultStartMaxPercent", &MusicSwitcher::defaultStartMaxPercent),
				std::make_pair("keepPlayingInBloodyPalace", &MusicSwitcher::keepPlayingInBloodyPalace),
				std::make_pair("normalizeTargetLufs", &MusicSwitcher::normalizeTargetLufs),
				std::make_pair("nowPlayingBanner", &MusicSwitcher::nowPlayingBanner),
				std::make_pair("bannerSeconds", &MusicSwitcher::bannerSeconds),
				std::make_pair("bannerShowArtwork", &MusicSwitcher::bannerShowArtwork)
			);
		}
	} MusicSwitcher;

	struct PlayerProperties {
		uint8 playerColor[PLAYER_COUNT][4] = {
			// r   g  b  a  
			{ 222, 23, 49, 255 }, // 1P 
			{ 67, 23, 222, 255 }, // 2P  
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

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("playerColor", &PlayerProperties::playerColor),
				std::make_pair("playerName", &PlayerProperties::playerName)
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
		bool disableCutsceneLetterbox = true;

		bool ultrawideFix = true;
		bool cullingFix = true;

		// Button prompt files live under Crimson\assets\buttons
		std::string buttonPrompts = "Xbox";

		struct BlendingEffects {			bool ghosting = false;
			bool colorFilter = true;
			bool bloom = true;
			bool fogMist = true;
			bool warp = true;
			bool disableAll = false;

			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("ghosting", &BlendingEffects::ghosting),
					std::make_pair("colorFilter", &BlendingEffects::colorFilter),
					std::make_pair("bloom", &BlendingEffects::bloom),
					std::make_pair("fogMist", &BlendingEffects::fogMist),
					std::make_pair("warp", &BlendingEffects::warp),
					std::make_pair("disableAll", &BlendingEffects::disableAll)
				);
			}
		} BlendingEffects;

		float windowSizeX = 9999.0f;
		float windowSizeY = 9999.0f;
		float windowPosX = 9999.0f;
		float windowPosY = 9999.0f;

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("windowMode", &System::windowMode),
				std::make_pair("legacyFullscreen", &System::legacyFullscreen),
				std::make_pair("monitorIndex", &System::monitorIndex),
				std::make_pair("resolutionWidth", &System::resolutionWidth),
				std::make_pair("resolutionHeight", &System::resolutionHeight),
				std::make_pair("internalResolutionPercent", &System::internalResolutionPercent),
				std::make_pair("gpu", &System::gpu),
				std::make_pair("fpsCap", &System::fpsCap),
				std::make_pair("fpsUnlocked", &System::fpsUnlocked),
				std::make_pair("nvidiaReflex", &System::nvidiaReflex),
				std::make_pair("nvidiaReflexBoost", &System::nvidiaReflexBoost),
				std::make_pair("disableMenuFadeouts", &System::disableMenuFadeouts),
				std::make_pair("menuAnimationSpeed", &System::menuAnimationSpeed),
				std::make_pair("antiAliasing", &System::antiAliasing),
				std::make_pair("disableCutsceneLetterbox", &System::disableCutsceneLetterbox),
				std::make_pair("ultrawideFix", &System::ultrawideFix),
				std::make_pair("cullingFix", &System::cullingFix),
				std::make_pair("buttonPrompts", &System::buttonPrompts),
				std::make_pair("BlendingEffects", &System::BlendingEffects),
				std::make_pair("windowSizeX",&System::windowSizeX),
				std::make_pair("windowSizeY", &System::windowSizeY),
				std::make_pair("windowPosX", &System::windowPosX),
				std::make_pair("windowPosY", &System::windowPosY)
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

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("lastMaxMeleeWeaponCount", &CachedSettings::lastMaxMeleeWeaponCount),
				std::make_pair("lastMaxRangedWeaponCount", &CachedSettings::lastMaxRangedWeaponCount),
				std::make_pair("lastMaxMeleeWeaponCountVergil", &CachedSettings::lastMaxMeleeWeaponCountVergil),
				std::make_pair("lastEquippedMeleeWeapons", &CachedSettings::lastEquippedMeleeWeapons),
				std::make_pair("lastEquippedRangedWeapons", &CachedSettings::lastEquippedRangedWeapons),
				std::make_pair("lastEquippedMeleeWeaponsVergil", &CachedSettings::lastEquippedMeleeWeaponsVergil)
			);
		}
	} CachedSettings;

	struct Onboarding {
		uint8 welcomeStage = 0; // 0=text welcome, 1=game mode, 2=visual style, 3=camera, 4=done

		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("welcomeStage", &Onboarding::welcomeStage)
			);
		}
	} Onboarding;

	static constexpr auto Metadata() {
		return std::make_tuple(
			std::make_pair("MultiplayerHUD", &CrimsonConfig::MultiplayerHUD),
			std::make_pair("MultiplayerBarsWorldSpace", &CrimsonConfig::MultiplayerBarsWorldSpace),
			std::make_pair("GUI", &CrimsonConfig::GUI),
			std::make_pair("WeaponWheel", &CrimsonConfig::WeaponWheel),
            std::make_pair("CrimsonHudAddons", &CrimsonConfig::CrimsonHudAddons),
			std::make_pair("HudOptions", &CrimsonConfig::HudOptions),
			std::make_pair("VisualStyle", &CrimsonConfig::VisualStyle),
            std::make_pair("Camera", &CrimsonConfig::Camera),
            std::make_pair("StyleSwitchFX", &CrimsonConfig::StyleSwitchFX),
			std::make_pair("Color", &CrimsonConfig::Color),
			std::make_pair("VFX", &CrimsonConfig::VFX),
			std::make_pair("Memlimit", &CrimsonConfig::Memlimit),
            std::make_pair("SFX", &CrimsonConfig::SFX),
			std::make_pair("Visual", &CrimsonConfig::Visual),
			std::make_pair("Sound", &CrimsonConfig::Sound),
			std::make_pair("MusicSwitcher", &CrimsonConfig::MusicSwitcher),
			std::make_pair("PlayerProperties", &CrimsonConfig::PlayerProperties),
			std::make_pair("System", &CrimsonConfig::System),
			std::make_pair("CachedSettings", &CrimsonConfig::CachedSettings),
			std::make_pair("Onboarding", &CrimsonConfig::Onboarding)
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