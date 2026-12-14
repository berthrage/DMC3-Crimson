#pragma once

#include <initializer_list>
#include "Core/DataTypes.hpp"
#include "Vars.hpp"

namespace ExpConfig {
struct ExpData {
    uint32 styleLevels[STYLE::MAX];
    float styleExpPoints[STYLE::MAX];
    bool unlocks[64];
    bool hasPairedWithActorSystem;
    ExpData& operator=(ExpData& expData) {
        CopyMemory(this, &expData, sizeof(*this));

        return *this;
    }

    ExpData& operator=(const std::initializer_list<int>&) {
        Log("Reset");

        SetMemory(this, 0, sizeof(*this));

        return *this;
    }
};

struct ExpertiseHelper {
	new_size_t index;
	byte32 flags;
};

extern ExpertiseHelper expertiseHelpersDante[];
extern ExpertiseHelper expertiseHelpersVergil[];

extern ExpData missionExpDataDante;
extern ExpData sessionExpDataDante;
extern ExpData savedExpDataDante[SAVE_COUNT];

extern ExpData missionExpDataVergil;
extern ExpData sessionExpDataVergil;
extern ExpData savedExpDataVergil[SAVE_COUNT];

extern PlayerProfileData missionProfileData[PLAYER_COUNT];
extern PlayerProfileData sessionProfileData[PLAYER_COUNT];
extern PlayerProfileData profiles[SAVE_COUNT+1][PLAYER_COUNT];

extern bool g_newGamePending;

void SaveExp();
void LoadExp();
void InitExp();

void ApplyCampaignProfile(PlayerProfileData& profile, uint32 character, bool force = false);
void ApplyCampaignProfileAll(uint32 character, bool force = false);
void SaveArcadeProfile();

void RefundMoveExpertise(uint8 charId, int unlock);
void SavePlayerActorExp();

void UpdatePlayerActorExp(byte8* actorBaseAddr);

void UpdatePlayerActorExps();

void TransferUnlocksToActorSystem();
void TransferUnlocksToVanilla();

void MaintainUnlockAndExpertiseParity();

void MarkAsPairedWithActorSystem();

namespace Exp {
void InitSession();
void SceneMain();
void SceneMissionStart();
void SceneMissionResult();
void IncStyleExpPoints(byte8* actorBaseAddr);
} // namespace Exp
} // namespace ExpConfig
