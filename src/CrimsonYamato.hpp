#pragma once

#include "Core/DataTypes.hpp"
#include "Vars.hpp"

// Yamato's grounded High Time, the Upper Slash entry into it, and the blade pose / sheath FX that go with it.
namespace CrimsonYamato {

void UpdateYamatoHighTime(byte8* actorBaseAddr, bool inYamatoHighTime);
bool GetYamatoHighTimeEffectAlive(PlayerActorData& actorData, uintptr_t pub, uint8 expectedAction, bool& alive);
bool SoftenYamatoHighTimeShake(PlayerActorData& actorData, uint8 preset);
void ApplyYamatoHighTimeBladeTurn(byte8* weaponAddr);

}
