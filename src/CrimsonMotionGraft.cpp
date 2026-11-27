#include "CrimsonMotionGraft.hpp"

#include <array>
#include <cstring>

#include "Config.hpp"
#include "Core/Core.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonReversedCalls.hpp"

namespace CrimsonMotionGraft {

namespace {

constexpr uint32 kRecordSlots = 256; // the chunk's record index is a u8

// Maps the record indexes the donor's spawn chunks name onto the target's table, copying the shapes they use
struct CollisionRemap {
    Graft* graft                        = nullptr;
    const CollisionRecord* donorRecords = nullptr;
    uint32 donorRecordCount             = 0;
    const byte8* donorShapes            = nullptr;
    uint32 donorShapeCount              = 0;
    uint32 targetRecordCount            = 0;
    uint32 targetShapeCount             = 0;
    uint32 nextSlot                     = 0;
    std::array<int16, kRecordSlots> mapped;

    explicit CollisionRemap(Graft& target) : graft(&target), nextSlot(target.firstFreeRecord) {
        mapped.fill(-1);
    }

    bool Map(uint8 record, uint8& out) {
        uint32 index = record;
        if (index >= donorRecordCount) {
            return false;
        }
        if (mapped[index] >= 0) {
            out = static_cast<uint8>(mapped[index]);
            return true;
        }
        auto& source       = donorRecords[index];
        uint32 sourceShape = source.shape;
        if (index < targetRecordCount && sourceShape < donorShapeCount) {
            uint32 targetShape = reinterpret_cast<const CollisionRecord*>(graft->targetRecords.data())[index].shape;
            if (std::memcmp(&source, graft->targetRecords.data() + index * sizeof(CollisionRecord),
                    sizeof(CollisionRecord)) == 0 &&
                targetShape < targetShapeCount &&
                std::memcmp(graft->targetShapes.data() + targetShape * CrimsonFiles::Pac::COLLISION_SHAPE_SIZE,
                    donorShapes + sourceShape * CrimsonFiles::Pac::COLLISION_SHAPE_SIZE,
                    CrimsonFiles::Pac::COLLISION_SHAPE_SIZE) == 0) {
                mapped[index] = static_cast<int16>(index);
                out           = record;
                return true;
            }
        }
        if (nextSlot >= kRecordSlots || sourceShape >= donorShapeCount) {
            return false;
        }
        uint32 shape = static_cast<uint32>(graft->collisionShapes.size()) / CrimsonFiles::Pac::COLLISION_SHAPE_SIZE;
        if (shape > 0xFFFF) {
            return false;
        }
        graft->collisionShapes.insert(graft->collisionShapes.end(),
            donorShapes + sourceShape * CrimsonFiles::Pac::COLLISION_SHAPE_SIZE,
            donorShapes + (sourceShape + 1) * CrimsonFiles::Pac::COLLISION_SHAPE_SIZE);
        CollisionRecord copy              = source;
        copy.shape                        = static_cast<uint16>(shape);
        graft->collisionRecords[nextSlot] = copy;
        mapped[index]                     = static_cast<int16>(nextSlot);
        out                               = static_cast<uint8>(nextSlot);
        nextSlot++;
        return true;
    }
};

// Points the copied streams' skeleton chunks (group byte at +4) at the new group and remaps the collision records
// their spawn chunks name.
bool RetargetChunkStreams(byte8* block, uint32 size, uint8 fromGroup, uint8 toGroup, CollisionRemap* remap) {
    std::vector<uint32> streams;
    if (!CrimsonFiles::Pac::GetBlockEntries(block, size, streams)) {
        return false;
    }
    for (size_t stream = 0; stream < streams.size(); stream++) {
        uint32 pos = streams[stream];
        uint32 end = stream + 1 < streams.size() ? streams[stream + 1] : size;
        while (pos < end) {
            uint32 chunkSize = CrimsonFiles::Pac::GetChunkSize(block[pos]);
            if (!chunkSize || pos + chunkSize > size) {
                return false;
            }
            if (block[pos] == 0x01 && block[pos + 4] == fromGroup) {
                block[pos + 4] = toGroup;
            }
            if (remap && block[pos] >= 0x10 && block[pos] <= 0x1F) {
                uint32 count = block[pos] - 0x0F;
                for (uint32 record = 0; record < count; record++) {
                    uint8 mapped = 0;
                    if (!remap->Map(block[pos + 4 + record * 2], mapped)) {
                        return false;
                    }
                    block[pos + 4 + record * 2] = mapped;
                }
            }
            pos += chunkSize;
        }
    }
    return true;
}

// Skeleton entries are a record count and 6-byte records with the motion id (group * 100 + index) at +4.
bool RetargetSkeletonRecords(byte8* block, uint32 size, uint8 fromGroup, uint8 toGroup) {
    std::vector<uint32> entries;
    if (!CrimsonFiles::Pac::GetBlockEntries(block, size, entries)) {
        return false;
    }
    for (uint32 offset : entries) {
        uint32 count = block[offset];
        if (offset + 2 + count * 6 > size) {
            return false;
        }
        for (uint32 record = 0; record < count; record++) {
            auto motionId = block + offset + 2 + record * 6 + 4;
            uint16 id     = CrimsonFiles::Pac::ReadU16(motionId);
            if (id / 100 == fromGroup) {
                CrimsonFiles::Pac::WriteU16(motionId, static_cast<uint16>(toGroup * 100 + id % 100));
            }
        }
    }
    return true;
}

bool AppendGroup(Graft& graft, std::vector<byte8>& dest, const byte8* source, uint32 sourceSize, const byte8* donor,
    uint32 donorSize, bool chunks, CollisionRemap* remap = nullptr) {
    uint32 donorStart = 0;
    uint32 blockSize  = 0;
    uint32 unused     = 0;
    if (!CrimsonFiles::Pac::GetGroupBlock(donor, donorSize, graft.donorGroup, donorStart, blockSize) ||
        !CrimsonFiles::Pac::GetGroupBlock(source, sourceSize, graft.targetGroup, unused, unused)) {
        return false;
    }
    uint32 appendAt = (sourceSize + 1) & ~1u;
    if (appendAt >= CrimsonFiles::Pac::GROUP_TABLE_END) {
        return false;
    }
    dest.assign(appendAt + blockSize, 0);
    std::memcpy(dest.data(), source, sourceSize);
    std::memcpy(dest.data() + appendAt, donor + donorStart, blockSize);
    auto block = dest.data() + appendAt;
    bool ok    = false;
    if (chunks) {
        ok = RetargetChunkStreams(block, blockSize, graft.donorGroup, graft.targetGroup, remap);
    } else {
        ok = RetargetSkeletonRecords(block, blockSize, graft.donorGroup, graft.targetGroup);
    }
    if (!ok) {
        return false;
    }
    CrimsonFiles::Pac::WriteU16(dest.data() + graft.targetGroup * 2, static_cast<uint16>(appendAt));
    return true;
}

bool PrepareCollisionTables(Graft& graft, CollisionRemap& remap) {
    byte8* targetRecordEntry = nullptr;
    byte8* targetShapeEntry  = nullptr;
    byte8* donorRecordEntry  = nullptr;
    byte8* donorShapeEntry   = nullptr;
    uint32 targetRecordSize  = 0;
    uint32 targetShapeSize   = 0;
    uint32 donorRecordSize   = 0;
    uint32 donorShapeSize    = 0;
    if (!CrimsonFiles::Pac::GetEntry(graft.targetPac, CrimsonFiles::Pac::COLLISION_RECORDS_ENTRY, targetRecordEntry, targetRecordSize) ||
        !CrimsonFiles::Pac::GetEntry(graft.targetPac, CrimsonFiles::Pac::COLLISION_SHAPES_ENTRY, targetShapeEntry, targetShapeSize) ||
        !CrimsonFiles::Pac::GetEntry(graft.donorPac, CrimsonFiles::Pac::COLLISION_RECORDS_ENTRY, donorRecordEntry, donorRecordSize) ||
        !CrimsonFiles::Pac::GetEntry(graft.donorPac, CrimsonFiles::Pac::COLLISION_SHAPES_ENTRY, donorShapeEntry, donorShapeSize)) {
        return false;
    }
    if (targetRecordSize % sizeof(CollisionRecord) || donorRecordSize % sizeof(CollisionRecord) ||
        targetShapeSize % CrimsonFiles::Pac::COLLISION_SHAPE_SIZE ||
        donorShapeSize % CrimsonFiles::Pac::COLLISION_SHAPE_SIZE) {
        return false;
    }
    uint32 targetRecordCount = static_cast<uint32>(targetRecordSize / sizeof(CollisionRecord));
    if (targetRecordCount > kRecordSlots) {
        return false;
    }
    graft.targetRecords.assign(targetRecordEntry, targetRecordEntry + targetRecordSize);
    graft.targetShapes.assign(targetShapeEntry, targetShapeEntry + targetShapeSize);
    graft.collisionRecords.assign(kRecordSlots, CollisionRecord());
    std::memcpy(graft.collisionRecords.data(), targetRecordEntry, targetRecordSize);
    graft.collisionShapes.assign(targetShapeEntry, targetShapeEntry + targetShapeSize);

    remap.donorRecords      = reinterpret_cast<const CollisionRecord*>(donorRecordEntry);
    remap.donorRecordCount  = static_cast<uint32>(donorRecordSize / sizeof(CollisionRecord));
    remap.donorShapes       = donorShapeEntry;
    remap.donorShapeCount   = donorShapeSize / CrimsonFiles::Pac::COLLISION_SHAPE_SIZE;
    remap.targetRecordCount = targetRecordCount;
    remap.targetShapeCount  = targetShapeSize / CrimsonFiles::Pac::COLLISION_SHAPE_SIZE;
    return true;
}

bool BuildMotionTables(Graft& graft) {
    CrimsonFiles::Pac::MotionTables target;
    CrimsonFiles::Pac::MotionTables donor;
    if (!CrimsonFiles::Pac::GetMotionTables(graft.targetPac, target) ||
        !CrimsonFiles::Pac::GetMotionTables(graft.donorPac, donor)) {
        return false;
    }
    CollisionRemap remap(graft);
    bool collision = PrepareCollisionTables(graft, remap);
    bool chunks    = AppendGroup(graft, graft.chunkTable, target.chunk, target.chunkSize, donor.chunk, donor.chunkSize,
           true, collision ? &remap : nullptr);
    if (!chunks && collision) {
        // The donor streams named a record or shape with no free slot in the merged tables; the moves still play.
        collision = false;
        chunks    = AppendGroup(graft, graft.chunkTable, target.chunk, target.chunkSize, donor.chunk, donor.chunkSize,
               true, nullptr);
    }
    if (!chunks ||
        !AppendGroup(graft, graft.skeletonTable, target.skeleton, target.skeletonSize, donor.skeleton, donor.skeletonSize,
            false)) {
        graft.chunkTable.clear();
        graft.skeletonTable.clear();
        graft.collisionRecords.clear();
        graft.collisionShapes.clear();
        graft.targetRecords.clear();
        graft.targetShapes.clear();
        graft.collisionReady = false;
        return false;
    }
    // Everything up to the end marker is compared to recognise the target's own tables on a body part.
    graft.groupTableSize         = (CrimsonFiles::Pac::GetGroupCount(target.chunk, target.chunkSize) + 1) * 2;
    graft.skeletonGroupTableSize = (CrimsonFiles::Pac::GetGroupCount(target.skeleton, target.skeletonSize) + 1) * 2;
    graft.collisionReady         = collision;
    if (!collision) {
        Log("%s: could not merge the donor collisions, its moves will use the target's hitboxes.", graft.name);
        graft.collisionRecords.clear();
        graft.collisionShapes.clear();
        graft.targetRecords.clear();
        graft.targetShapes.clear();
    }
    return true;
}

bool IsTargetTable(const byte8* table, const std::vector<byte8>& merged, uint32 groupTableSize, uint32 targetGroup) {
    if (!table || table == merged.data()) {
        return false;
    }
    for (uint32 offset = 0; offset < groupTableSize; offset += 2) {
        if (offset == targetGroup * 2) {
            continue;
        }
        if (CrimsonFiles::Pac::ReadU16(table + offset) != CrimsonFiles::Pac::ReadU16(merged.data() + offset)) {
            return false;
        }
    }
    return true;
}

bool IsTargetCollision(const Graft& graft, const CollisionDataActor& collision) {
    if (!collision.recordTable || !collision.shapeTable) {
        return false;
    }
    return std::memcmp(collision.recordTable, graft.targetRecords.data(), graft.targetRecords.size()) == 0 &&
        std::memcmp(collision.shapeTable, graft.targetShapes.data(), graft.targetShapes.size()) == 0;
}

} // namespace

// Model init points every body part back at the pac's own tables, so this runs before each grafted clip.
void Apply(Graft& graft, PlayerActorData& actorData) {
    if (!graft.built) {
        graft.built = true;
        graft.ready = BuildMotionTables(graft);
        if (!graft.ready) {
            Log("%s: could not build the motion tables, its moves will not play.", graft.name);
        }
    }
    if (!graft.ready) {
        return;
    }
    auto apply = [&graft](BodyPartData& part) {
        if (IsTargetTable(part.chunkArchive, graft.chunkTable, graft.groupTableSize, graft.targetGroup) &&
            IsTargetTable(part.skeletonTable, graft.skeletonTable, graft.skeletonGroupTableSize, graft.targetGroup)) {
            part.chunkArchive  = graft.chunkTable.data();
            part.skeletonTable = graft.skeletonTable.data();
        }
    };
    if (activeConfig.Actor.enable) {
        for (auto& model : actorData.newBodyPartData) {
            for (auto& part : model) {
                apply(part);
            }
        }
    } else {
        for (auto& model : actorData.bodyPartData) {
            for (auto& part : model) {
                apply(part);
            }
        }
    }
    // Collision init points the actor back at the pac's own tables, the target never spawns the merged slots
    // so this can stay.
    auto& collision = actorData.collisionData;
    if (graft.collisionReady && collision.recordTable != graft.collisionRecords.data() &&
        IsTargetCollision(graft, collision)) {
        collision.recordTable = graft.collisionRecords.data();
        collision.shapeTable  = graft.collisionShapes.data();
    }
}

byte8* CopyDamageTable(uint32 character, uint32 group, DamageData* out, uint32 count, float scale) {
    auto characters = CrimsonReversedCalls::CPlMotionGroupTable_14058A2D0();
    auto groups     = characters[character];
    auto table      = groups ? groups[group] : nullptr;
    if (!table) {
        return nullptr;
    }
    std::memcpy(out, table, sizeof(DamageData) * count);
    for (uint32 i = 0; i < count; i++) {
        out[i].dmgValue *= scale;
    }
    return reinterpret_cast<byte8*>(out);
}

MoveRecord StyleRecord(uint8 action, uint8 chainLevel, byte32 flags) {
    MoveRecord record = {};
    record.kind       = MOVE_RECORD::KIND_STYLE;
    record.state      = MOVE_RECORD::ANY_STATE;
    record.action     = action;
    record.chainLevel = chainLevel;
    record.flags      = flags;
    record.weapon     = MOVE_RECORD::ANY_WEAPON;
    record.airState   = MOVE_RECORD::AIR_GROUND;
    record.style      = 0;
    return record;
}

void AppendMoveTable(std::vector<MoveRecord>& dest, const MoveRecord* source, bool (*skip)(const MoveRecord&)) {
    for (auto record = source;; record++) {
        if (skip && skip(*record)) {
            continue;
        }
        dest.push_back(*record);
        if (record->kind == MOVE_RECORD::KIND_END) {
            break;
        }
    }
}

void SetMoveTable(PlayerActorData& actorData, MoveRecord* table, MoveRecord* original, bool active) {
    auto& slot = actorData.actionData[2];
    auto ours  = reinterpret_cast<byte8*>(table);
    auto base  = reinterpret_cast<byte8*>(original);
    if (active) {
        if (slot == base) {
            slot = ours;
        }
    } else if (slot == ours) {
        slot = base;
    }
}

}
