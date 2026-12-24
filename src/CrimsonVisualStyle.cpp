#include "CrimsonVisualStyle.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonPatches.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonTitleScreen.hpp"
#include "CrimsonHUD.hpp"
#include "HUD.hpp"
#include "Core/Macros.h"
#include "Global.hpp"

namespace CrimsonVisualStyle {


// Preset definitions 

static const VisualStyleTracking CLASSIC_TRACKING = []() {
	VisualStyleTracking t;
	t.positionings       = false;
	t.redOrbCounter      = true;
	t.stylesDisplay      = STYLESDISPLAY::OFF;
	t.styleNamesSet		 = STYLENAMESSET::DMC3_SWITCH;
	t.displayStyleNames  = false;
	t.styleRanksMeter    = false;
	t.stylishPtsCounter  = false;
	t.lockOn             = false;
	t.doppelgangerFlux   = false;
	t.selectedHUD        = "Classic HUD";
	t.titleScreen        = "Classic";
	return t;
}();

static const VisualStyleTracking HYBRID_TRACKING = []() {
	VisualStyleTracking t;
	t.positionings       = false;
	t.redOrbCounter      = true;
	t.stylesDisplay      = STYLESDISPLAY::OFF;
	t.styleNamesSet	     = STYLENAMESSET::DMC3_SWITCH;
	t.displayStyleNames  = true;
	t.styleRanksMeter    = true;
	t.stylishPtsCounter  = true;
	t.lockOn             = true;
	t.selectedHUD        = "Classic HUD";
	t.titleScreen        = "Classic";
	return t;
}();

static const VisualStyleTracking MODERN_TRACKING = []() {
	VisualStyleTracking t;
	// All defaults already match Modern
	return t;
}();


// PopulateTracking – copy from real CrimsonConfig into tracking struct

void PopulateTracking(VisualStyleTracking& t, const CrimsonConfig& c) {
	t.positionings      = c.CrimsonHudAddons.positionings;
	t.redOrbCounter     = c.CrimsonHudAddons.redOrbCounter;
	t.stylesDisplay     = c.CrimsonHudAddons.stylesDisplay;
	t.styleNamesSet     = c.CrimsonHudAddons.styleNamesSet;
	t.displayStyleNames = c.CrimsonHudAddons.displayStyleNames;
	t.styleRanksMeter   = c.CrimsonHudAddons.styleRanksMeter;
	t.stylishPtsCounter = c.CrimsonHudAddons.stylishPtsCounter;
	t.lockOn            = c.CrimsonHudAddons.lockOn;
	t.doppelgangerFlux  = c.VisualStyle.doppelgangerFlux;
	t.selectedHUD       = c.HudOptions.selectedHUD;
	t.titleScreen       = c.GUI.titleScreen;
}


// ConfigsMatchVisualStyle – exact match via CompareStructs

bool ConfigsMatchVisualStyle(const VisualStyleTracking& a, const VisualStyleTracking& b) {
	return CrimsonGameModes::CompareMembers(a, b);
}


static constexpr uint8 CrimsonConfig::SFX::* CLASSIC_MUTED_VOLUMES[] = {
	&CrimsonConfig::SFX::announcerVolume,
	&CrimsonConfig::SFX::styleChangeVoiceOverVolume,
	&CrimsonConfig::SFX::dTInL1Volume,
	&CrimsonConfig::SFX::dTInL2Volume,
	&CrimsonConfig::SFX::dTOutVolume,
	&CrimsonConfig::SFX::dTReadyVolume,
	&CrimsonConfig::SFX::doppelInVolume,
	&CrimsonConfig::SFX::doppelOutVolume,
	&CrimsonConfig::SFX::quickInVolume,
	&CrimsonConfig::SFX::quickOutVolume,
	&CrimsonConfig::SFX::dTEStartLoopVolume,
	&CrimsonConfig::SFX::dTEFinishVolume,
	&CrimsonConfig::SFX::dTEReleaseVolume,
};

static_assert(std::size(CLASSIC_MUTED_VOLUMES) == 13, "must match CachedSettings.preClassicVolumes");

// Classic extras that don't live in the tracking struct
static void ApplyClassicExtras(CrimsonConfig& cfg) {
	cfg.StyleSwitchFX.Flux.type = STYLESWITCHVFXTYPE::NSWITCH;
	cfg.StyleSwitchFX.Text.textEnabled = false;
	cfg.VFX.delayedComboVFX = false;
	cfg.VFX.royalBlockVFX = false;
	cfg.VFX.dtExplosionVFX = false;
	cfg.VFX.dtActivationVibration = false;
	for (size_t i = 0; i < std::size(CLASSIC_MUTED_VOLUMES); ++i) {
		auto& v = cfg.SFX.*CLASSIC_MUTED_VOLUMES[i];
		if (v > 0) cfg.CachedSettings.preClassicVolumes[i] = v;
		v = 0;
	}
	cfg.SFX.styleChangeNew = 1;
	cfg.SFX.changeGunNew = 0;
	cfg.SFX.changeDevilArmNew = 0;
	cfg.Visual.moreTauntsAnimations = false;
	cfg.Visual.danteAmulet = DANTE_AMULET::OFF;
	cfg.Sound.crimsonModeChangesMusic = false;
	cfg.CrimsonHudAddons.lockOnStunDisplacement = false;
	cfg.HudOptions.disableStyleRankHudFadeout = false;
}

static bool HasClassicExtras(const CrimsonConfig& cfg) {
	if (cfg.StyleSwitchFX.Flux.type != STYLESWITCHVFXTYPE::NSWITCH
		|| cfg.StyleSwitchFX.Text.textEnabled != false
		|| cfg.VFX.delayedComboVFX != false
		|| cfg.VFX.royalBlockVFX != false
		|| cfg.VFX.dtExplosionVFX != false
		|| cfg.VFX.dtActivationVibration != false
		|| cfg.SFX.styleChangeNew != 1
		|| cfg.SFX.changeGunNew != 0
		|| cfg.SFX.changeDevilArmNew != 0
		|| cfg.Visual.moreTauntsAnimations != false
		|| cfg.Visual.danteAmulet != DANTE_AMULET::OFF
		|| cfg.Sound.crimsonModeChangesMusic != false
		|| cfg.CrimsonHudAddons.lockOnStunDisplacement != false
		|| cfg.HudOptions.disableStyleRankHudFadeout != false) {
		return false;
	}
	for (size_t i = 0; i < std::size(CLASSIC_MUTED_VOLUMES); ++i) {
		if (cfg.SFX.*CLASSIC_MUTED_VOLUMES[i] != 0) return false;
	}
	return true;
}

static void ApplyCrimsonExtras(CrimsonConfig& cfg, uint8 fluxType) {
	cfg.StyleSwitchFX.Flux.type = fluxType;
	cfg.VFX.delayedComboVFX = true;
	cfg.VFX.royalBlockVFX = true;
	cfg.VFX.dtExplosionVFX = true;
	cfg.VFX.dtActivationVibration = true;
	cfg.SFX.styleChangeNew = 1;
	cfg.SFX.changeGunNew = 1;
	cfg.SFX.changeDevilArmNew = 1;
	for (size_t i = 0; i < std::size(CLASSIC_MUTED_VOLUMES); ++i) {
		auto& v = cfg.SFX.*CLASSIC_MUTED_VOLUMES[i];
		if (v == 0) {
			v = cfg.CachedSettings.preClassicVolumes[i];
			if (v == 0) v = defaultCrimsonConfig.SFX.*CLASSIC_MUTED_VOLUMES[i];
		}
	}
	cfg.Visual.moreTauntsAnimations = true;
	if (cfg.Visual.danteAmulet == DANTE_AMULET::OFF) cfg.Visual.danteAmulet = DANTE_AMULET::ON;
	cfg.Sound.crimsonModeChangesMusic = true;
	cfg.CrimsonHudAddons.lockOnStunDisplacement = true;
	cfg.HudOptions.disableStyleRankHudFadeout = true;
}

static bool HasCrimsonExtras(const CrimsonConfig& cfg, uint8 fluxType) {
	if (cfg.StyleSwitchFX.Flux.type != fluxType
		|| !cfg.VFX.delayedComboVFX
		|| !cfg.VFX.royalBlockVFX
		|| !cfg.VFX.dtExplosionVFX
		|| !cfg.VFX.dtActivationVibration
		|| cfg.SFX.styleChangeNew != 1
		|| cfg.SFX.changeGunNew != 1
		|| cfg.SFX.changeDevilArmNew != 1
		|| !cfg.Visual.moreTauntsAnimations
		|| cfg.Visual.danteAmulet == DANTE_AMULET::OFF
		|| !cfg.Sound.crimsonModeChangesMusic
		|| !cfg.CrimsonHudAddons.lockOnStunDisplacement
		|| !cfg.HudOptions.disableStyleRankHudFadeout) {
		return false;
	}
	for (size_t i = 0; i < std::size(CLASSIC_MUTED_VOLUMES); ++i) {
		if (cfg.SFX.*CLASSIC_MUTED_VOLUMES[i] == 0) return false;
	}
	return true;
}

// TrackVisualStyle – detect which preset matches the current active config

void TrackVisualStyle() {
	const auto& cfg = activeCrimsonConfig;

	// Populate tracking from active config
	VisualStyleTracking current;
	PopulateTracking(current, cfg);

	// Compare against all three presets
	bool matchesClassic = ConfigsMatchVisualStyle(current, CLASSIC_TRACKING)
		&& HasClassicExtras(cfg)
		&& !cfg.CrimsonHudAddons.bossHPBar;
	bool matchesHybrid  = ConfigsMatchVisualStyle(current, HYBRID_TRACKING)
		&& !cfg.CrimsonHudAddons.bossHPBar
		&& HasCrimsonExtras(cfg, STYLESWITCHVFXTYPE::NSWITCH);
	bool matchesModern  = ConfigsMatchVisualStyle(current, MODERN_TRACKING)
		&& cfg.CrimsonHudAddons.bossHPBar
		&& HasCrimsonExtras(cfg, STYLESWITCHVFXTYPE::CRIMSON);

	uint8 matchedPreset = VISUALSTYLEPRESETS::CUSTOM;
	if (matchesClassic) {
		matchedPreset = VISUALSTYLEPRESETS::CLASSIC;
	} else if (matchesHybrid) {
		matchedPreset = VISUALSTYLEPRESETS::HYBRID;
	} else if (matchesModern) {
		matchedPreset = VISUALSTYLEPRESETS::MODERN;
	}

	// Update if changed
	if (matchedPreset != activeCrimsonConfig.VisualStyle.preset) {
		activeCrimsonConfig.VisualStyle.preset = matchedPreset;
		queuedCrimsonConfig.VisualStyle.preset = matchedPreset;
	}
}

// SetVisualStylePreset – apply a preset to active + queued configs

void SetVisualStylePreset(uint8 mode) {
	const VisualStyleTracking* chosen = nullptr;

	switch (mode) {
	case VISUALSTYLEPRESETS::CLASSIC:
		chosen = &CLASSIC_TRACKING;
		break;
	case VISUALSTYLEPRESETS::HYBRID:
		chosen = &HYBRID_TRACKING;
		break;
	case VISUALSTYLEPRESETS::MODERN:
	default:
		chosen = &MODERN_TRACKING;
		break;
	}

	if (!chosen) return;

	const bool titleApplied = CrimsonTitleScreen::Apply(chosen->titleScreen);

	// Copy tracked fields into active + queued — CrimsonHudAddons
	auto applyTo = [&](CrimsonConfig& cfg) {
		cfg.CrimsonHudAddons.redOrbCounter      = chosen->redOrbCounter;
		cfg.CrimsonHudAddons.stylesDisplay      = chosen->stylesDisplay;
		cfg.CrimsonHudAddons.displayStyleNames  = chosen->displayStyleNames;
		cfg.CrimsonHudAddons.styleNamesSet      = chosen->styleNamesSet;
		cfg.CrimsonHudAddons.styleRanksMeter    = chosen->styleRanksMeter;
		cfg.CrimsonHudAddons.stylishPtsCounter  = chosen->stylishPtsCounter;
		cfg.CrimsonHudAddons.lockOn             = chosen->lockOn;
		cfg.VisualStyle.doppelgangerFlux         = chosen->doppelgangerFlux;
		// HudOptions
		cfg.HudOptions.selectedHUD              = chosen->selectedHUD;
		if (titleApplied) {
			cfg.GUI.titleScreen                 = chosen->titleScreen;
		}
		if (chosen == &CLASSIC_TRACKING || chosen == &HYBRID_TRACKING) {
			cfg.CrimsonHudAddons.bossHPBar = false;
		}
		if (chosen == &CLASSIC_TRACKING) {
			ApplyClassicExtras(cfg);
		} else if (chosen == &HYBRID_TRACKING) {
			ApplyCrimsonExtras(cfg, STYLESWITCHVFXTYPE::NSWITCH);
		} else {
			ApplyCrimsonExtras(cfg, STYLESWITCHVFXTYPE::CRIMSON);
			cfg.CrimsonHudAddons.bossHPBar = true;
			cfg.StyleSwitchFX.Text.textEnabled = true;
		}
		// Only Crimson HUD 1.0 wants the repositioned elements.
		cfg.CrimsonHudAddons.positionings       = CrimsonFiles::HudUsesPositionings(cfg.HudOptions.selectedHUD);
		// VisualStyle meta
		cfg.VisualStyle.preset                  = cfg.GUI.titleScreen == chosen->titleScreen
			? mode
			: VISUALSTYLEPRESETS::CUSTOM;
	};

	applyTo(activeCrimsonConfig);
	applyTo(queuedCrimsonConfig);

	UpdateHUDPostPreset();
}

// UpdateHUDPostPreset – apply runtime side effects after preset change

void UpdateHUDPostPreset() {
	auto& cfg = activeCrimsonConfig;

	CrimsonDetours::ToggleClassicHUDPositionings(!cfg.CrimsonHudAddons.positionings);
	CrimsonDetours::ToggleHideStyleRankHUD(
		cfg.HudOptions.hideStyleMeter || !cfg.CrimsonHudAddons.styleRanksMeter);
	CrimsonPatches::ToggleHideLockOn(cfg.HudOptions.hideLockOn);
	ToggleHideMainHUD(cfg.HudOptions.hideMainHUD);
	ToggleHideBossHUD(cfg.HudOptions.hideBossHUD);
	ToggleForceVisibleHUD(cfg.HudOptions.forceVisibleHUD);
	CrimsonDetours::ToggleStyleRankHudNoFadeout(cfg.HudOptions.disableStyleRankHudFadeout);
	if (D3D11::device) {
		CrimsonHUD::InitStyleNameTextures(D3D11::device);
	}

	// Refresh HUD files if selectedHUD changed
	CrimsonFiles::CopyHUDFilePactoGameFolder();
	CrimsonFiles::ApplySelectedHUD(activeCrimsonConfig.HudOptions.selectedHUD);
	HUD_ReloadIcons();
}

} 
