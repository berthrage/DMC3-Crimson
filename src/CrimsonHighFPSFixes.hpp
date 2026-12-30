#include "../ThirdParty/glm/glm.hpp"
#pragma once
#include <cstdint>
#include "Vars.hpp"

namespace CrimsonHighFPSFixes {

	void ClothPhysicsFixesController();
	void ClothPhysicsEnhancementFixes(bool enable);
	void LookAtBossCamFixes(bool enable);
	void ToggleAllFixes(bool enable);
	void FixBloodgoyleStormFormTime(bool enable);
	void FixCPl021Shl01SummonedSwordsInitialTravel(bool enable);
	void FixWpNunchakuCerberusCollisions(bool enable);
	void FixGunShotCollisionTicks(bool enable);
	void FixHomingProjectiles(bool enable);
	void FixSpiralRicochetRetrigger(bool enable);
	void FixBlisteringSwordsSpread(bool enable);
	void FixRoundTripHighFPS(bool enable);
	void FixDoppelgangerInputDelay(bool enable);
	void FixCStageSetHang1Physics(bool enable);
	void FixCStageSetHang2Physics(bool enable);
	void FixGigapedeSounds(bool enable);
	uint64_t DoppelgangerInputHistoryPush(byte8* ring, byte8* input);
	byte8* DoppelgangerInputHistoryGetDelayed(byte8* ring, int32 offset);
	bool GetDelayedRawButtons(byte8* ring, uint16& held, uint16& pressed, uint32* touchZone = nullptr);
	void DoppelgangerInputHistoryReset(byte8* ring);
}