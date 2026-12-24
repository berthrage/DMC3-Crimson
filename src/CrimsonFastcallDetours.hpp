#pragma once
#include <cstdint>

class DamageData;
struct vec4;

namespace CrimsonFastcallDetours {
	void ModdedTauntDetour();
	void ModdedPlaySFXWithPosByTypeDetour();
	void ModdedPlaySFXWithPosDetour();
	void DarkslayerDetours();
	void DispatchVergilHitDamage(uintptr_t receiver, DamageData* dmgData, uintptr_t actorAddr60, vec4* hitPos);
	void InitDetours();

}

//void LdkDrawImGuiWidget();
