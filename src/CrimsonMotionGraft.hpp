#pragma once
#include <vector>
#include "Core/DataTypes.hpp"
#include "Vars.hpp"

namespace CrimsonMotionGraft {

// Copies donorGroup of donorPac into targetGroup of targetPac's motion and collision tables.
struct Graft {
    uint64 targetPac;
    uint64 donorPac;
    uint8 donorGroup;
    uint8 targetGroup;
    uint32 firstFreeRecord; // first collision record slot the target's own motions never spawn
    const char* name;       // log prefix

    std::vector<byte8> chunkTable;
    std::vector<byte8> skeletonTable;
    uint32 groupTableSize         = 0;
    uint32 skeletonGroupTableSize = 0;
    std::vector<CollisionRecord> collisionRecords;
    std::vector<byte8> collisionShapes;
    std::vector<byte8> targetRecords;
    std::vector<byte8> targetShapes;
    bool built          = false;
    bool ready          = false;
    bool collisionReady = false;
};

// Builds the merged tables on first use, then points the actor's body parts and collision at them.
void Apply(Graft& graft, PlayerActorData& actorData);
// Copies count damage rows of CPlMotionGroupTable_14058A2D0[character][group], scaling dmgValue. nullptr if missing.
byte8* CopyDamageTable(uint32 character, uint32 group, DamageData* out, uint32 count, float scale);
MoveRecord StyleRecord(uint8 action, uint8 chainLevel, byte32 flags);
// Appends source up to and including its KIND_END record, skipping records skip() accepts.
void AppendMoveTable(std::vector<MoveRecord>& dest, const MoveRecord* source, bool (*skip)(const MoveRecord&));
// Swaps actionData[2] between original and table.
void SetMoveTable(PlayerActorData& actorData, MoveRecord* table, MoveRecord* original, bool active);

}
