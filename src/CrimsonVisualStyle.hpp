#pragma once

#include <stdint.h>
#include <string>
#include <tuple>
#include <utility>
#include "CrimsonConfig.hpp"
#include "CrimsonGameModes.hpp"  // for CompareStructs, CompareValue

namespace CrimsonVisualStyle {

// VisualStyleTracking holds only the fields we compare for preset matching.
// It's not persisted: it's a comparison helper populated from CrimsonConfig.
struct VisualStyleTracking {
	bool positionings = false;
	bool redOrbCounter = true;
	uint8 stylesDisplay = STYLESDISPLAY::WITH_BROKEN_GLASS;
	uint8 styleNamesSet = STYLENAMESSET::CRIMSON;
	bool displayStyleNames = true;
	bool styleRanksMeter = true;
	bool stylishPtsCounter = true;
	bool lockOn = true;
	bool doppelgangerFlux = true;
	std::string selectedHUD = "Crimson HUD 2.0";
	std::string titleScreen = "Crimson";

	// Templated so the metadata tuple only gets built in TUs that actually use it
	template <typename Self = VisualStyleTracking>
	static constexpr auto Metadata() {
		return std::make_tuple(
			std::make_pair("positionings", &Self::positionings),
			std::make_pair("redOrbCounter", &Self::redOrbCounter),
			std::make_pair("stylesDisplay", &Self::stylesDisplay),
			std::make_pair("styleNamesSet", &Self::styleNamesSet),
			std::make_pair("displayStyleNames", &Self::displayStyleNames),
			std::make_pair("styleRanksMeter", &Self::styleRanksMeter),
			std::make_pair("stylishPtsCounter", &Self::stylishPtsCounter),
			std::make_pair("lockOn", &Self::lockOn),
			std::make_pair("doppelgangerFlux", &Self::doppelgangerFlux),
			std::make_pair("selectedHUD", &Self::selectedHUD),
			std::make_pair("titleScreen", &Self::titleScreen)
		);
	}
};

// Fills a VisualStyleTracking from the real CrimsonConfig
void PopulateTracking(VisualStyleTracking& t, const CrimsonConfig& c);

// Exact comparison of two tracking structs via CompareStructs
bool ConfigsMatchVisualStyle(const VisualStyleTracking& a, const VisualStyleTracking& b);

// Detects which preset (if any) the active config matches and updates VisualStyle.preset
void TrackVisualStyle();

// Applies a preset by copying tracked fields into active/queued CrimsonConfig
void SetVisualStylePreset(uint8 mode);

// Called after applying a preset to update runtime toggle state
void UpdateHUDPostPreset();

} 
