#pragma once

#include <stdint.h>
#include "Core/Core.hpp"
#include "Core/Macros.h"
#include "CrimsonProgression.hpp"
#include "Vars.hpp"

#include "Core/DebugSwitch.hpp"
#pragma optimize("", off) // Disable all optimizations
#pragma pack(push, 8)

namespace GAMEMODEPRESETS {
enum {
	VANILLA,
	STYLE_SWITCHER,
	CRIMSON,
	CUSTOM,

	UNRATED,
	};
}

namespace SWORDFORMATIONSHORTCUT {
	enum {
		OFF,
		ON,
		INVERTED,
	};
}

namespace CONSECUTIVEDIRECTIONALMOVES {
	enum {
		OFF,
		ALTERNATING,
		FULL,
	};
}

struct CrimsonConfigGameplay {
	struct Gameplay {

        struct General {
			bool inertia = true;
			bool extramoves = true;
			bool sprint = true;
			bool freeformSoftLock = true;
			bool bufferlessReversals = true;
			float reversalWindow = 115.0f;
			bool dmc4LockOnDirection = true;
            bool holdToCrazyCombo = true;
			bool holdToShoot = false;
			uint8 crazyComboMashRequirement = 6;
			bool disableHeightRestriction = true;
			bool improvedBufferedReversals = true;
			bool increasedJCSpheres = true;
			bool disableJCRestriction = true;
			bool fasterTurnRate = true;
			static constexpr float VANILLA_WEAPON_SWITCH_DELAY = 12.0f;
			float vanillaWeaponSwitchDelay = 0.0f;
			bool multiplayerDamageScaling = true;
			uint8 consecutiveDirectionalMoves = CONSECUTIVEDIRECTIONALMOVES::FULL;
            

			// Templated so the metadata tuple only gets built in TUs that actually use it
			template <typename Self = General>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("inertia", &Self::inertia),
					std::make_pair("extramoves", &Self::extramoves),
					std::make_pair("sprint", &Self::sprint),
					std::make_pair("freeformSoftLock", &Self::freeformSoftLock),
					std::make_pair("bufferlessReversals", &Self::bufferlessReversals),
					std::make_pair("reversalWindow", &Self::reversalWindow),
					std::make_pair("dmc4LockOnDirection", &Self::dmc4LockOnDirection),
                    std::make_pair("holdToCrazyCombo", &Self::holdToCrazyCombo),
					std::make_pair("holdToShoot", &Self::holdToShoot),
					std::make_pair("crazyComboMashRequirement", &Self::crazyComboMashRequirement),
					std::make_pair("disableHeightRestriction", &Self::disableHeightRestriction),
					std::make_pair("improvedBufferedReversals", &Self::improvedBufferedReversals),
					std::make_pair("increasedJCSpheres", &Self::increasedJCSpheres),
					std::make_pair("disableJCRestriction", &Self::disableJCRestriction),
					std::make_pair("fasterTurnRate", &Self::fasterTurnRate),
					std::make_pair("vanillaWeaponSwitchDelay", &Self::vanillaWeaponSwitchDelay),
					std::make_pair("multiplayerDamageScaling", &Self::multiplayerDamageScaling),
					std::make_pair("consecutiveDirectionalMoves", &Self::consecutiveDirectionalMoves)
				);
			}
        } General;

        struct Dante {
			bool improvedCancels = true;
			bool bulletStop = true;
			bool rainstormLift = true;
			bool infiniteRainstorm = true;	
			bool foursomeTime = true;
			bool aerialMovesTweaks = true;
			bool downertiaD = false;
			bool driveRework = true;
			bool disableAirSlashKnockback = true;
			bool airStinger = true;
			bool airRevolver = true;
			bool airTornado = true;
			bool airRisingDragonLaunch = true;
			bool airAgniRudraWhirlwind = true;
			bool ecstasyAirTaunt = true;
			bool dmc4Mobility = true;
			bool dTInfusedRoyalguard = true;
			bool airHikeCoreAbility = true;
			bool altNevanVortex = true;
			bool artemisRework = true;
			bool artemisFixCloseRange = true;
			bool groundTrick = true;
			bool swapArtemisMultiLockNormalShot = true;
			bool swapDancePierceInputs = true;
			bool swapHammerVocalnoInputs = true;
			bool chargedShotgunLaunches = true;
			bool freeGunCharge = true;
			bool doppelgangerSplitSync = true; // legacy compatibility, unused
			bool advDoppelganger = false;
			bool quickGrapple = true;

			template <typename Self = Dante>
			static constexpr auto Metadata() {
                return std::make_tuple(
				    std::make_pair("improvedCancels", &Self::improvedCancels),
					std::make_pair("bulletStop", &Self::bulletStop),
					std::make_pair("rainstormLift", &Self::rainstormLift),
					std::make_pair("infiniteRainstorm", &Self::infiniteRainstorm),
					std::make_pair("foursomeTime", &Self::foursomeTime),
					std::make_pair("aerialMovesTweaks", &Self::aerialMovesTweaks),
					std::make_pair("downertiaD", &Self::downertiaD),
					std::make_pair("driveRework", &Self::driveRework),
					std::make_pair("disableAirSlashKnockback", &Self::disableAirSlashKnockback),
					std::make_pair("airStinger", &Self::airStinger),
					std::make_pair("airRevolver", &Self::airRevolver),
					std::make_pair("airTornado", &Self::airTornado),
					std::make_pair("airRisingDragonLaunch", &Self::airRisingDragonLaunch),
					std::make_pair("airAgniRudraWhirlwind", &Self::airAgniRudraWhirlwind),
					std::make_pair("ecstasyAirTaunt", &Self::ecstasyAirTaunt),
					std::make_pair("dmc4Mobility", &Self::dmc4Mobility),
					std::make_pair("dTInfusedRoyalguard", &Self::dTInfusedRoyalguard),
					std::make_pair("airHikeCoreAbility", &Self::airHikeCoreAbility),
					std::make_pair("altNevanVortex", &Self::altNevanVortex),
					std::make_pair("artemisRework", &Self::artemisRework),
					std::make_pair("artemisFixCloseRange", &Self::artemisFixCloseRange),
					std::make_pair("groundTrick", &Self::groundTrick),
					std::make_pair("swapArtemisMultiLockNormalShot", &Self::swapArtemisMultiLockNormalShot),
					std::make_pair("swapDancePierceInputs", &Self::swapDancePierceInputs),
					std::make_pair("swapHammerVocalnoInputs", &Self::swapHammerVocalnoInputs),
					std::make_pair("chargedShotgunLaunches", &Self::chargedShotgunLaunches),
					std::make_pair("freeGunCharge", &Self::freeGunCharge),
					std::make_pair("doppelgangerSplitSync", &Self::doppelgangerSplitSync), // legacy compatibility
					std::make_pair("advDoppelganger", &Self::advDoppelganger),
					std::make_pair("quickGrapple", &Self::quickGrapple)
				);
			}
        } Dante;

		struct Vergil {
			bool darkslayerTrickCancels = true;
			bool fasterDTRapidSlash = true;
			bool roundTripTweaks = true;
			bool airStinger = true;
			bool airRisingSun = true;
			bool airLunarPhase = true;
			bool judgementCutRework = false;
			bool yamatoRisingStar = true;
			bool yamatoHighTime = true;
			bool airTauntShootingStar = true;
			bool mirageTrigger = true;
			bool downertia = false;
			bool trickUpNoLockOn = true;
			bool noAirLunarPhaseLift = true;
			uint8 swordFormationsShortcut = SWORDFORMATIONSHORTCUT::ON;
			bool stormSwordsDownedEnemyFix = true;
			bool damageNerf = true;

			template <typename Self = Vergil>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("darkslayerTrickCancels", &Self::darkslayerTrickCancels),
					std::make_pair("fasterDTRapidSlash", &Self::fasterDTRapidSlash),
					std::make_pair("roundTripTweaks", &Self::roundTripTweaks),
					std::make_pair("airStinger", &Self::airStinger),
					std::make_pair("airRisingSun", &Self::airRisingSun),
					std::make_pair("airLunarPhase", &Self::airLunarPhase),
					std::make_pair("judgementCutRework", &Self::judgementCutRework),
					std::make_pair("yamatoRisingStar", &Self::yamatoRisingStar),
					std::make_pair("yamatoHighTime", &Self::yamatoHighTime),
					std::make_pair("airTauntShootingStar", &Self::airTauntShootingStar),
					std::make_pair("mirageTrigger", &Self::mirageTrigger),
					std::make_pair("downertia", &Self::downertia),
					std::make_pair("trickUpNoLockOn", &Self::trickUpNoLockOn),
					std::make_pair("noAirLunarPhaseLift", &Self::noAirLunarPhaseLift),
					std::make_pair("swordFormationsShortcut", &Self::swordFormationsShortcut),
					std::make_pair("stormSwordsDownedEnemyFix", &Self::stormSwordsDownedEnemyFix),
					std::make_pair("damageNerf", &Self::damageNerf)
				);
			}
        } Vergil;

		struct ExtraDifficulty {
			uint8 ldkMode = 0;
			uint32 mustStyleMode = STYLE_RANK::NONE;
			uint8 enemyDTMode = ENEMYDTMODE::DEFAULT;
			bool betterArkham2 = false;
			uint32 forceDifficultyMode = DIFFICULTY_MODE::FORCE_DIFFICULTY_OFF;

			template <typename Self = ExtraDifficulty>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("ldkMode", &Self::ldkMode),
					std::make_pair("mustStyleMode", &Self::mustStyleMode),
					std::make_pair("enemyDTMode", &Self::enemyDTMode),
					std::make_pair("betterArkham2",&Self::betterArkham2),
					std::make_pair("forceDifficultyMode", &Self::forceDifficultyMode)
				);
			}

		} ExtraDifficulty;


		template <typename Self = Gameplay>
		static constexpr auto Metadata() {
			return std::make_tuple(
                std::make_pair("General", &Self::General),
                std::make_pair("Dante", &Self::Dante),
                std::make_pair("Vergil", &Self::Vergil),
				std::make_pair("ExtraDifficulty", &Self::ExtraDifficulty)
				
			);
		}

	} Gameplay;


	struct Cheats {

		struct General {
			bool customMobility = false;
			bool customDamage = false;
			bool customSpeed = false;
			bool miscCheats = false;
			bool legacyDDMKCharacters = false;
			bool teleporterTool = false;
			bool enemySpawnerTool = false;

			template <typename Self = General>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("customMobility", &Self::customMobility),
					std::make_pair("customDamage", &Self::customDamage),
					std::make_pair("customSpeed", &Self::customSpeed),
					std::make_pair("miscCheats", &Self::miscCheats),
					std::make_pair("legacyDDMKCharacters", &Self::legacyDDMKCharacters),
					std::make_pair("teleporterTool", &Self::teleporterTool),
					std::make_pair("enemySpawnerTool", &Self::enemySpawnerTool)
				);
			}
		} General;

		struct Training {
			bool infiniteHP = false;
			bool infiniteDT = false;
			bool disableRegularEnemyAttacks = false;
			bool disableTimers = false;
			bool infiniteBossLadyBullets = false;
			bool disableSoulEaterInvis = false;
			bool increasedEnemyJuggleTime = false;

			template <typename Self = Training>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("infiniteHP", &Self::infiniteHP),
					std::make_pair("infiniteDT", &Self::infiniteDT),
					std::make_pair("disableRegularEnemyAttacks", &Self::disableRegularEnemyAttacks),
					std::make_pair("disableTimers", &Self::disableTimers),
					std::make_pair("infiniteBossLadyBullets", &Self::infiniteBossLadyBullets),
					std::make_pair("disableSoulEaterInvis", &Self::disableSoulEaterInvis),
					std::make_pair("increasedEnemyJuggleTime", &Self::increasedEnemyJuggleTime)
				);
			}
		} Training;

		struct Damage {
			float playerReceivedDmgMult = 1.0f;
			float enemyReceivedDmgMult = 1.0f;
			bool playerReceiveDmgDisable = false;
			bool enemyRecieveDmgDisable = false;
			template <typename Self = Damage>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("playerReceivedDmgMult", &Self::playerReceivedDmgMult),
					std::make_pair("enemyReceivedDmgMult", &Self::enemyReceivedDmgMult),
					std::make_pair("playerReceiveDmgDisable", &Self::playerReceiveDmgDisable),
					std::make_pair("enemyRecieveDmgDisable", &Self::enemyRecieveDmgDisable)
				);
			}
		} Damage;

		struct Speed {
			float defaultGame = 1.0f;
			float turboGame = 1.2f;
			float enemy = 1.0f;
			float human = 1.0f;
			float dTDante[6] = {
				1.1f,
				1.2f,
				1.05f,
				1.1f,
				1.05f,
				1.1f,
			};
			float dTVergil[5] = {
				1.2f,
				1.2f,
				1.2f,
				1.0f,
				1.0f,
			};
			float quicksilverPlayer = 1.05f;
			float quicksilverEnemy = 0.33f;

			template <typename Self = Speed>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("defaultGame", &Self::defaultGame),
					std::make_pair("turboGame", &Self::turboGame),
					std::make_pair("enemy", &Self::enemy),
					std::make_pair("human", &Self::human),
					std::make_pair("dTDante", &Self::dTDante),
					std::make_pair("dTVergil", &Self::dTVergil),
					std::make_pair("quicksilverPlayer", &Self::quicksilverPlayer),
					std::make_pair("quicksilverEnemy", &Self::quicksilverEnemy)
				);
			}
		} Speed;

		struct Mobility {
			uint8 airHikeCount[2] = { 1, 1 };
			uint8 kickJumpCount[2] = { 1, 1 };
			uint8 wallHikeCount[2] = { 1, 1 };
			uint8 dashCount[2] = { 3, 3 };
			uint8 skyStarCount[2] = { 1, 1 };
			uint8 danteAirTrickCount[2] = { 1, 1 };
			uint8 vergilAirTrickCount[2] = { 1, 1 };
			uint8 trickUpCount[2] = { 1, 1 };
			uint8 trickDownCount[2] = { 1, 1 };

			template <typename Self = Mobility>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("airHikeCount", &Self::airHikeCount),
					std::make_pair("kickJumpCount", &Self::kickJumpCount),
					std::make_pair("wallHikeCount", &Self::wallHikeCount),
					std::make_pair("dashCount", &Self::dashCount),
					std::make_pair("skyStarCount", &Self::skyStarCount),
					std::make_pair("danteAirTrickCount", &Self::danteAirTrickCount),
					std::make_pair("vergilAirTrickCount", &Self::vergilAirTrickCount),
					std::make_pair("trickUpCount", &Self::trickUpCount),
					std::make_pair("trickDownCount", &Self::trickDownCount)
				);
			}
		} Mobility;

		struct Misc {
			float quicksilverDepletion = 13.75f;
			float doppelgangerDepletion = 16.5f;
			float dTDepletion = 11.0f;
			float orbReach = 300.0f;
			bool resetMotionState = false;

			template <typename Self = Misc>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("quicksilverDepletion", &Self::quicksilverDepletion),
					std::make_pair("doppelgangerDepletion", &Self::doppelgangerDepletion),
					std::make_pair("dTDepletion", &Self::dTDepletion),
					std::make_pair("orbReach", &Self::orbReach),
					std::make_pair("resetMotionState", &Self::resetMotionState)
				);
			}
		} Misc;

		struct Dante {
			bool forceRoyalRelease = false;
			bool infiniteShredder = false;
			bool infiniteSwordPierce = false;
			bool shotgunAirShotTweaks = false;

			template <typename Self = Dante>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("forceRoyalRelease", &Self::forceRoyalRelease),
					std::make_pair("infiniteShredder", &Self::infiniteShredder),
					std::make_pair("infiniteSwordPierce", &Self::infiniteSwordPierce),
					std::make_pair("shotgunAirShotTweaks", &Self::shotgunAirShotTweaks)
				);
			}
		} Dante;

		struct Vergil {
			bool quicksilverStyle = false;
			bool chronoSwords = false;
			bool infiniteRoundTrip = false;
			bool mirageTriggerSummonedSwords = false;
			uint8 airRisingSunCount[2] = { 1, 1 };
			uint8 judgementCutCount[2] = { 2, 2 };

			template <typename Self = Vergil>
			static constexpr auto Metadata() {
				return std::make_tuple(
					std::make_pair("quicksilverStyle", &Self::quicksilverStyle),
					std::make_pair("chronoSwords", &Self::chronoSwords),
					std::make_pair("infiniteRoundTrip", &Self::infiniteRoundTrip),
					std::make_pair("mirageTriggerSummonedSwords", &Self::mirageTriggerSummonedSwords),
					std::make_pair("airRisingSunCount", &Self::airRisingSunCount),
					std::make_pair("judgementCutCount", &Self::judgementCutCount)
				);
			}
		} Vergil;

		template <typename Self = Cheats>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("General", &Self::General),
				std::make_pair("Training", &Self::Training),
				std::make_pair("Damage", &Self::Damage),
				std::make_pair("Speed", &Self::Speed),
				std::make_pair("Mobility", &Self::Mobility),
				std::make_pair("Misc", &Self::Misc),
				std::make_pair("Dante", &Self::Dante),
				std::make_pair("Vergil", &Self::Vergil)
			);
		}
	} Cheats;

	struct Debug {
		bool debugTools = false;
		bool showHitboxes = false;
		bool showAttackHitboxes = true;
		bool showHurtHitboxes = true;

		template <typename Self = Debug>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("debugTools", &Self::debugTools),
				std::make_pair("showHitboxes", &Self::showHitboxes),
				std::make_pair("showAttackHitboxes", &Self::showAttackHitboxes),
				std::make_pair("showHurtHitboxes", &Self::showHurtHitboxes)
			);
		}
	} Debug;

	struct GameMode {
		uint8 preset = GAMEMODEPRESETS::CRIMSON;

		template <typename Self = GameMode>
		static constexpr auto Metadata() {
			return std::make_tuple(
				std::make_pair("preset", &Self::preset)
			);
		}
	} GameMode;

	template <typename Self = CrimsonConfigGameplay>
	static constexpr auto Metadata() {
		return std::make_tuple(
            std::make_pair("Gameplay", &Self::Gameplay),
			std::make_pair("Cheats", &Self::Cheats),
			std::make_pair("Debug", &Self::Debug),
			std::make_pair("GameMode", &Self::GameMode)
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
// - CrimsonConfigGameplay is a struct that contains all gameplay-related configurations.
// - Mia

extern CrimsonConfigGameplay activeCrimsonGameplay;
extern CrimsonConfigGameplay defaultCrimsonGameplay;
extern CrimsonConfigGameplay queuedCrimsonGameplay;

extern "C" {
	// Exported pointers for MASM access
	extern bool* g_FasterTurnRateSettingAddr;
	extern float* g_ActiveFOVMultSettingAddr;
	extern bool* g_NoAirLunarPhaseLiftSettingAddr;
}



#pragma pack(pop)
#pragma optimize("", on) // Re-enable optimizations