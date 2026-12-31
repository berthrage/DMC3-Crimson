#pragma once

#include "Core/DataTypes.hpp"
#include "Vars.hpp"

// Nevan Air Play tweaks. The Left Stick can steer Air Play's travel, with control
// fading out as the loops play out, and the travel can be cancelled into other moves.
namespace CrimsonNevanAirPlay {

void SteeringController(byte8* actorBaseAddr);
void CancelController(byte8* actorBaseAddr);
bool ShouldBlockMoveRecord(uintptr_t actorAddr, uint8 recordAction);

}
