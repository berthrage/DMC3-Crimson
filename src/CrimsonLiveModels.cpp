#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>

#include "CrimsonLiveModels.hpp"
#include "Core/Core.hpp"
#include "CrimsonConfig.hpp"
#include "CrimsonPacRoutes.hpp"
#include "CrimsonReversedCalls.hpp"
#include "File.hpp"
#include "Global.hpp"
#include "Vars.hpp"

namespace CrimsonLiveModels {

namespace {

constexpr size_t kDrawRegistry = 0x20;
constexpr size_t kDrawMotionArchive = 0x28;
constexpr size_t kDrawHeapArena = 0x38; // draw+0x30 heap handle, arena at +8
constexpr size_t kDrawInternal = 0x80;
constexpr size_t kDrawJointCount = 0x16A;
constexpr size_t kDrawWorldTransform = 0x230;
constexpr size_t kDrawCMotion = 0x500;
constexpr size_t kInternalFlags = 0xE0;
constexpr size_t kInternalTableOffsets[3] = { 0x08, 0x10, 0x18 };
constexpr uint32 kShadowEnabledBit = 0x20000;
constexpr size_t kMotionCount = 0x20;
constexpr size_t kMotionPool = 0x28;
constexpr size_t kMotionSkeleton = 0xE8;
constexpr size_t kJointBoneData = 0x80;
constexpr size_t kJointMatrix = 0x110;
constexpr size_t kJointBoneStride = 0xA0;
constexpr size_t kMatrixSize = sizeof(Matrix44Ptr::matrix1);
static_assert(kMatrixSize == 0x40);
constexpr size_t kShadowLoaded = 0xB0;
constexpr uint32 kMaxJointCount = 256;
constexpr size_t kDrawListCount = 20;
constexpr uintptr_t kDrawListTableOffset = 0xD55280;
constexpr size_t kDrawListStride = 0x40;
constexpr size_t kDrawListPending = 0x2C;
constexpr uintptr_t kResourceSlotTable = 0xC99D30;
constexpr uint32 kResourceSlotCount = 366;

struct CachePair {
	uint16 cacheIndex;
	FileManager::Metadata copies[2]; // 0 stock, 1 cutscene-like
};

struct ModelRec {
	byte8* model = nullptr;
	byte8* tex = nullptr;
	uint32 field10 = 0;
	uint64 seq = 0;
};

struct ShadowRec {
	uintptr_t internal = 0;
	byte8* file = nullptr;
	uint64 seq = 0;
};

struct ClothRec {
	uintptr_t pool = 0;
	byte8* file = nullptr;
	uint32 index = 0;
	bool hasLinks = false;
	uintptr_t a2 = 0;
	uintptr_t a3 = 0;
	uintptr_t a4 = 0;
	uint32 a5 = 0;
	uint64 seq = 0;
};

std::vector<CachePair> s_pairs;
uintptr_t s_minAddr = ~static_cast<uintptr_t>(0);
uintptr_t s_maxAddr = 0;
bool s_applied = false;
bool s_deferLogged = false;
std::mutex s_mutex;
std::unordered_map<uintptr_t, ModelRec> s_models;
std::unordered_map<uintptr_t, ShadowRec> s_shadows;
std::unordered_map<uintptr_t, ClothRec> s_cloth;
uint64 s_seq = 0;
thread_local bool t_inReplay = false; // replay calls the hooks, keep them from rewriting records mid-rollback

struct ReplayGuard {
	bool previous;
	ReplayGuard() : previous(t_inReplay) { t_inReplay = true; }
	~ReplayGuard() { t_inReplay = previous; }
};

bool FindCopy(byte8* p, size_t& pair, int& copy) {
	if (!p || s_pairs.empty()) {
		return false;
	}
	const uintptr_t addr = reinterpret_cast<uintptr_t>(p);
	if (addr < s_minAddr || addr >= s_maxAddr) {
		return false;
	}
	for (size_t i = 0; i < s_pairs.size(); ++i) {
		for (int c = 0; c < 2; ++c) {
			const uintptr_t start = reinterpret_cast<uintptr_t>(s_pairs[i].copies[c].addr);
			if (addr >= start && addr < start + s_pairs[i].copies[c].size) {
				pair = i;
				copy = c;
				return true;
			}
		}
	}
	return false;
}

enum class MapStatus {
	Unmapped,
	Same,
	Mapped,
	Failed,
};

struct MapOutcome {
	MapStatus status = MapStatus::Unmapped;
	byte8* ptr = nullptr;
	size_t pairIndex = 0;
	int sourceCopy = 0;
	uint32 subfile = 0;
};

MapOutcome MapToCopy(byte8* p, int targetCopy) {
	MapOutcome out;
	out.ptr = p;
	if (!p) {
		return out;
	}
	size_t pairIndex = 0;
	int copy = 0;
	if (!FindCopy(p, pairIndex, copy)) {
		return out;
	}
	if (copy == targetCopy) {
		out.status = MapStatus::Same;
		return out;
	}
	const FileManager::Metadata& source = s_pairs[pairIndex].copies[copy];
	const FileManager::Metadata& target = s_pairs[pairIndex].copies[targetCopy];
	if (!IsArchive(source.addr) || !IsArchive(target.addr)) {
		out.status = MapStatus::Failed;
		return out;
	}
	const auto& sourceArchive = *reinterpret_cast<ArchiveMetadata*>(source.addr);
	const auto& targetArchive = *reinterpret_cast<ArchiveMetadata*>(target.addr);
	for (uint32 i = 0; i < sourceArchive.fileCount; ++i) {
		if (source.addr + sourceArchive.fileOffs[i] != p) {
			continue;
		}
		if (i >= targetArchive.fileCount) {
			out.status = MapStatus::Failed;
			return out;
		}
		out.ptr = target.addr + targetArchive.fileOffs[i];
		out.status = MapStatus::Mapped;
		out.pairIndex = pairIndex;
		out.sourceCopy = copy;
		out.subfile = i;
		return out;
	}
	out.status = MapStatus::Failed;
	return out;
}

bool SubfileBytes(const FileManager::Metadata& meta, uint32 index, const byte8*& data, size_t& size) {
	if (!meta.addr || !meta.size || !IsArchive(meta.addr)) {
		return false;
	}
	const auto& archive = *reinterpret_cast<ArchiveMetadata*>(meta.addr);
	if (index >= archive.fileCount) {
		return false;
	}
	const uint64 start = archive.fileOffs[index];
	if (start >= meta.size) {
		return false;
	}
	uint64 end = meta.size;
	for (uint32 i = 0; i < archive.fileCount; ++i) {
		const uint64 off = archive.fileOffs[i];
		if (off > start && off < end) {
			end = off;
		}
	}
	if (end <= start) {
		return false;
	}
	data = meta.addr + start;
	size = static_cast<size_t>(end - start);
	return true;
}

bool SameSubfileBytes(const MapOutcome& map, int targetCopy) {
	if (map.status != MapStatus::Mapped) {
		return false;
	}
	const auto& pair = s_pairs[map.pairIndex];
	const byte8* source = nullptr;
	size_t sourceSize = 0;
	const byte8* target = nullptr;
	size_t targetSize = 0;
	if (!SubfileBytes(pair.copies[map.sourceCopy], map.subfile, source, sourceSize)) {
		return false;
	}
	if (!SubfileBytes(pair.copies[targetCopy], map.subfile, target, targetSize)) {
		return false;
	}
	return sourceSize == targetSize && std::memcmp(source, target, sourceSize) == 0;
}

struct SavedModelState {
	uint16 jointCount = 0;
	uintptr_t internalBase = 0;
	uintptr_t bonesAddress = 0;
	std::array<byte8, 64> world{};
	std::vector<byte8> boneMatrices;
	bool motionAttached = false;
	uintptr_t pool = 0;
	uintptr_t motionArchive = 0;
	std::array<std::vector<uint8>, 3> motionTables;
	uint8 visible = 0;
	uint8 physics = 0;
	bool shadowEnabled = false;
};

bool CaptureModelState(byte8* draw, SavedModelState& saved, const char** why) {
	ModelData* modelData = reinterpret_cast<ModelData*>(draw);
	saved.visible = modelData->visible ? 1 : 0;
	saved.physics = modelData->physics ? 1 : 0;
	saved.jointCount = *reinterpret_cast<uint16*>(draw + kDrawJointCount);
	if (saved.jointCount > kMaxJointCount) {
		*why = "joint count over 256";
		return false;
	}
	const uintptr_t internal = reinterpret_cast<uintptr_t>(draw + kDrawInternal);
	saved.internalBase = *reinterpret_cast<uintptr_t*>(internal);
	saved.bonesAddress = reinterpret_cast<uintptr_t>(modelData->bonesMatrixesPtr);
	if (saved.jointCount > 0 && saved.bonesAddress == 0) {
		*why = "no bone matrices";
		return false;
	}
	std::memcpy(saved.world.data(), draw + kDrawWorldTransform, saved.world.size());
	if (saved.jointCount > 0) {
		saved.boneMatrices.resize(static_cast<size_t>(saved.jointCount) * kMatrixSize);
		std::memcpy(saved.boneMatrices.data(), reinterpret_cast<const void*>(saved.bonesAddress), saved.boneMatrices.size());
	}
	const uintptr_t cmotion = reinterpret_cast<uintptr_t>(draw + kDrawCMotion);
	saved.pool = *reinterpret_cast<uintptr_t*>(cmotion + kMotionPool);
	saved.motionAttached = saved.jointCount > 0 && saved.pool != 0 &&
		*reinterpret_cast<uintptr_t*>(cmotion + kMotionSkeleton) == internal &&
		*reinterpret_cast<uint32*>(cmotion + kMotionCount) == static_cast<uint32>(saved.jointCount);
	saved.motionArchive = *reinterpret_cast<uintptr_t*>(draw + kDrawMotionArchive);
	if (saved.motionAttached) {
		for (int i = 0; i < 3; ++i) {
			const uintptr_t ptr = *reinterpret_cast<uintptr_t*>(internal + kInternalTableOffsets[i]);
			if (!ptr) {
				*why = "no motion table";
				return false;
			}
			saved.motionTables[i].resize(saved.jointCount);
			std::memcpy(saved.motionTables[i].data(), reinterpret_cast<const void*>(ptr), saved.jointCount);
		}
	}
	saved.shadowEnabled = (*reinterpret_cast<uint32*>(internal + kInternalFlags) & kShadowEnabledBit) != 0;
	return true;
}

bool ValidateLoadedModel(byte8* draw, const SavedModelState& saved, const char** why) {
	const uint16 count = *reinterpret_cast<uint16*>(draw + kDrawJointCount);
	if (count != saved.jointCount) {
		*why = "joint count changed";
		return false;
	}
	ModelData* modelData = reinterpret_cast<ModelData*>(draw);
	if (count > 0 && modelData->bonesMatrixesPtr == nullptr) {
		*why = "no bone matrices";
		return false;
	}
	if (saved.motionAttached) {
		const uintptr_t internal = reinterpret_cast<uintptr_t>(draw + kDrawInternal);
		for (int i = 0; i < 3; ++i) {
			const uintptr_t ptr = *reinterpret_cast<uintptr_t*>(internal + kInternalTableOffsets[i]);
			if (!ptr || std::memcmp(reinterpret_cast<const void*>(ptr), saved.motionTables[i].data(), count) != 0) {
				*why = "motion tables changed";
				return false;
			}
		}
	}
	return true;
}

void RestorePoseAndBindings(byte8* draw, const SavedModelState& saved, const std::vector<CollisionDataActor*>& collisionDatas) {
	ModelData* modelData = reinterpret_cast<ModelData*>(draw);
	std::memcpy(draw + kDrawWorldTransform, saved.world.data(), saved.world.size());
	byte8* newBones = reinterpret_cast<byte8*>(modelData->bonesMatrixesPtr);
	if (saved.jointCount > 0 && newBones) {
		std::memcpy(newBones, saved.boneMatrices.data(), saved.boneMatrices.size());
		// Stage collision probes cache joint matrices directly, move them to the new allocation.
		const uintptr_t newBonesAddress = reinterpret_cast<uintptr_t>(newBones);
		if (saved.bonesAddress && saved.bonesAddress != newBonesAddress) {
			const uintptr_t bonesSize = static_cast<uintptr_t>(kMatrixSize) * saved.jointCount;
			for (auto* collisionData : collisionDatas) {
				if (!collisionData) {
					continue;
				}
				for (uint8 i = 0; i < 16; ++i) {
					auto* metadata = collisionData->slotMetadata[i];
					if (!metadata || !metadata->sourceMatrixAddr) {
						continue;
					}
					const uintptr_t delta = reinterpret_cast<uintptr_t>(metadata->sourceMatrixAddr) - saved.bonesAddress;
					if (delta >= bonesSize || delta % kMatrixSize != 0) {
						continue;
					}
					metadata->sourceMatrixAddr = newBones + delta;
				}
			}
		}
	}
	if (!saved.motionAttached) {
		return;
	}
	const uintptr_t internal = reinterpret_cast<uintptr_t>(draw + kDrawInternal);
	const uintptr_t cmotion = reinterpret_cast<uintptr_t>(draw + kDrawCMotion);
	*reinterpret_cast<uintptr_t*>(draw + kDrawMotionArchive) = saved.motionArchive;
	*reinterpret_cast<uintptr_t*>(cmotion + 0x08) = *reinterpret_cast<uintptr_t*>(internal + 0x10);
	*reinterpret_cast<uintptr_t*>(cmotion + 0x10) = *reinterpret_cast<uintptr_t*>(internal + 0x08);
	*reinterpret_cast<uintptr_t*>(cmotion + 0x18) = *reinterpret_cast<uintptr_t*>(internal + 0x18);
	const uintptr_t newInternalBase = *reinterpret_cast<uintptr_t*>(internal);
	const uintptr_t newBonesAddress = reinterpret_cast<uintptr_t>(newBones);
	const auto* pool = reinterpret_cast<const uintptr_t*>(saved.pool);
	for (uint32 i = 0; i < saved.jointCount; ++i) {
		const uintptr_t joint = pool[i];
		if (!joint) {
			continue;
		}
		auto* boneData = reinterpret_cast<uintptr_t*>(joint + kJointBoneData);
		if (*boneData == saved.internalBase + static_cast<uintptr_t>(kJointBoneStride) * i) {
			*boneData = newInternalBase + static_cast<uintptr_t>(kJointBoneStride) * i;
		}
		auto* matrix = reinterpret_cast<uintptr_t*>(joint + kJointMatrix);
		if (*matrix == saved.bonesAddress + static_cast<uintptr_t>(kMatrixSize) * i) {
			*matrix = newBonesAddress + static_cast<uintptr_t>(kMatrixSize) * i;
		}
	}
}

void UpdateModelRecord(uintptr_t cdraw, byte8* model, byte8* tex, uint32 field10) {
	std::lock_guard<std::mutex> lock(s_mutex);
	auto it = s_models.find(cdraw);
	if (it == s_models.end()) {
		return;
	}
	it->second.model = model;
	it->second.tex = tex;
	it->second.field10 = field10;
}

void UpdateShadowRecord(uintptr_t shadow, uintptr_t internal, byte8* file) {
	std::lock_guard<std::mutex> lock(s_mutex);
	auto it = s_shadows.find(shadow);
	if (it == s_shadows.end()) {
		return;
	}
	it->second.internal = internal;
	it->second.file = file;
}

bool DrawListsPending() {
	const byte8* table = appBaseAddr + kDrawListTableOffset;
	for (size_t i = 0; i < kDrawListCount; ++i) {
		if (*reinterpret_cast<const uint32*>(table + i * kDrawListStride + kDrawListPending) != 0) {
			return true;
		}
	}
	return false;
}

bool NeedsFreeBlock(byte8* draw, bool loaded) {
	return loaded ||
		*reinterpret_cast<uintptr_t*>(draw + kDrawHeapArena) != 0 ||
		*reinterpret_cast<uintptr_t*>(draw + kDrawRegistry) != 0;
}

struct ShadowPlan {
	uintptr_t shadow = 0;
	ShadowRec rec{};
	byte8* targetFile = nullptr;
	bool wasLoaded = false;
};

struct ModelPlan {
	uintptr_t cdraw = 0;
	ModelRec rec{};
	byte8* newModel = nullptr;
	byte8* newTex = nullptr;
	bool mapFailed = false;
	std::vector<ShadowPlan> shadows;
};

struct ClothPlan {
	uintptr_t chain = 0;
	ClothRec rec{};
	byte8* targetFile = nullptr;
	bool mapFailed = false;
};

} // namespace

void RegisterCachePair(uint16 cacheIndex, const FileManager::Metadata& stock, const FileManager::Metadata& alt) {
	CachePair pair{};
	pair.cacheIndex = cacheIndex;
	pair.copies[0] = stock;
	pair.copies[1] = alt;
	s_pairs.push_back(pair);
	for (const auto& copy : pair.copies) {
		if (!copy.addr || !copy.size) {
			continue;
		}
		const uintptr_t start = reinterpret_cast<uintptr_t>(copy.addr);
		const uintptr_t end = start + copy.size;
		if (start < s_minAddr) {
			s_minAddr = start;
		}
		if (end > s_maxAddr) {
			s_maxAddr = end;
		}
	}
}

void ApplyStartupState(bool cutsceneOn) {
	const int copy = cutsceneOn ? 1 : 0;
	for (const auto& pair : s_pairs) {
		File_staticFiles[pair.cacheIndex] = pair.copies[copy];
	}
	s_applied = cutsceneOn;
}

void OnLoadModel(uintptr_t cdraw, byte8* model, byte8* tex, uint32 field10, bool success) {
	if (t_inReplay) {
		return;
	}
	size_t pair = 0;
	int copy = 0;
	const bool inCopy = (model && FindCopy(model, pair, copy)) || (tex && FindCopy(tex, pair, copy));
	std::lock_guard<std::mutex> lock(s_mutex);
	if (!success || !inCopy) {
		s_models.erase(cdraw);
		return;
	}
	ModelRec& rec = s_models[cdraw];
	rec.model = model;
	rec.tex = tex;
	rec.field10 = field10;
	rec.seq = ++s_seq;
}

void OnShadowRegister(uintptr_t shadow, uintptr_t internal, byte8* file, bool success) {
	if (t_inReplay) {
		return;
	}
	size_t pair = 0;
	int copy = 0;
	const bool inCopy = file && FindCopy(file, pair, copy);
	std::lock_guard<std::mutex> lock(s_mutex);
	if (!success || !inCopy) {
		s_shadows.erase(shadow);
		return;
	}
	ShadowRec& rec = s_shadows[shadow];
	rec.internal = internal;
	rec.file = file;
	rec.seq = ++s_seq;
}

void OnClothLoadChain(uintptr_t chain, uintptr_t pool, byte8* file, uint32 index) {
	size_t pair = 0;
	int copy = 0;
	const bool inCopy = file && FindCopy(file, pair, copy);
	std::lock_guard<std::mutex> lock(s_mutex);
	if (!inCopy) {
		s_cloth.erase(chain);
		return;
	}
	ClothRec& rec = s_cloth[chain];
	rec = {};
	rec.pool = pool;
	rec.file = file;
	rec.index = index;
	rec.seq = ++s_seq;
}

void OnClothSetBodyLinks(uintptr_t chain, uintptr_t a2, uintptr_t a3, uintptr_t a4, uint32 a5) {
	std::lock_guard<std::mutex> lock(s_mutex);
	auto it = s_cloth.find(chain);
	if (it == s_cloth.end()) {
		return;
	}
	it->second.a2 = a2;
	it->second.a3 = a3;
	it->second.a4 = a4;
	it->second.a5 = a5;
	it->second.hasLinks = true;
}

void OnActorsCleared() {
	std::lock_guard<std::mutex> lock(s_mutex);
	s_models.clear();
	s_shadows.clear();
	s_cloth.clear();
}

void Tick() {
	if (!appBaseAddr) {
		return;
	}
	const bool desired = activeCrimsonConfig.PacRoutes.cutsceneModels;
	if (desired == s_applied) {
		s_deferLogged = false;
		return;
	}
	// Pending draw lists still hold commands built against the old heap block.
	if (!s_pairs.empty() && DrawListsPending()) {
		bool hasRecords = false;
		{
			std::lock_guard<std::mutex> lock(s_mutex);
			hasRecords = !s_models.empty() || !s_cloth.empty();
		}
		if (hasRecords) {
			if (!s_deferLogged) {
				s_deferLogged = true;
				Log("Live models: deferring %s until draw lists finish", desired ? "on" : "off");
			}
			return;
		}
	}
	const int newCopy = desired ? 1 : 0;
	const int oldCopy = s_applied ? 1 : 0;

	std::vector<std::pair<uintptr_t, ModelRec>> models;
	std::vector<std::pair<uintptr_t, ShadowRec>> shadows;
	std::vector<std::pair<uintptr_t, ClothRec>> cloth;
	{
		std::lock_guard<std::mutex> lock(s_mutex);
		models.reserve(s_models.size());
		for (const auto& entry : s_models) {
			models.emplace_back(entry.first, entry.second);
		}
		shadows.reserve(s_shadows.size());
		for (const auto& entry : s_shadows) {
			shadows.emplace_back(entry.first, entry.second);
		}
		cloth.reserve(s_cloth.size());
		for (const auto& entry : s_cloth) {
			cloth.emplace_back(entry.first, entry.second);
		}
	}
	const auto bySeq = [](const auto& a, const auto& b) {
		return a.second.seq < b.second.seq;
	};
	std::sort(models.begin(), models.end(), bySeq);
	std::sort(shadows.begin(), shadows.end(), bySeq);
	std::sort(cloth.begin(), cloth.end(), bySeq);

	struct Range {
		uintptr_t begin;
		uintptr_t end;
	};
	std::vector<Range> ranges;
	std::vector<CollisionDataActor*> collisionDatas;
	for (uint64 actorIndex = 0; actorIndex < g_playerActorBaseAddrs.count; ++actorIndex) {
		byte8* base = g_playerActorBaseAddrs[actorIndex];
		if (!base) {
			continue;
		}
		const uintptr_t start = reinterpret_cast<uintptr_t>(base);
		ranges.push_back({ start, start + sizeof(PlayerActorData) });
		auto& actorData = *reinterpret_cast<PlayerActorData*>(base);
		collisionDatas.push_back(&actorData.collisionData);
		for (uint8 i = 0; i < 10; ++i) {
			const uintptr_t weapon = reinterpret_cast<uintptr_t>(actorData.newWeaponDataAddr[i]);
			if (weapon) {
				ranges.push_back({ weapon, weapon + 0x2400 });
			}
		}
		for (uint8 i = 0; i < 5; ++i) {
			const uintptr_t weapon = reinterpret_cast<uintptr_t>(actorData.weaponDataAddr[i]);
			if (weapon) {
				ranges.push_back({ weapon, weapon + 0x2400 });
			}
		}
	}
	const auto owned = [&](uintptr_t addr) {
		for (const auto& range : ranges) {
			if (addr >= range.begin && addr < range.end) {
				return true;
			}
		}
		return false;
	};

	const uintptr_t cdrawVtable = reinterpret_cast<uintptr_t>(appBaseAddr) + 0x4C9010;
	const uintptr_t cdrawVtable2 = reinterpret_cast<uintptr_t>(appBaseAddr) + 0x4E34A0;
	const uintptr_t shadowVtable = reinterpret_cast<uintptr_t>(appBaseAddr) + 0x4C97C0;

	uint32 skipped = 0;
	std::vector<ModelPlan> modelPlans;
	std::vector<ClothPlan> clothPlans;
	modelPlans.reserve(models.size());

	for (const auto& entry : models) {
		const uintptr_t cdraw = entry.first;
		const ModelRec& rec = entry.second;
		if (!owned(cdraw)) {
			++skipped;
			continue;
		}
		const uintptr_t vtable = *reinterpret_cast<uintptr_t*>(cdraw);
		if (vtable != cdrawVtable && vtable != cdrawVtable2) {
			++skipped;
			continue;
		}
		byte8* draw = reinterpret_cast<byte8*>(cdraw);
		ModelData* modelData = reinterpret_cast<ModelData*>(draw);
		if (*reinterpret_cast<uintptr_t*>(draw + kDrawHeapArena) == 0 || !modelData->visible) {
			++skipped;
			continue;
		}

		ModelPlan plan{};
		plan.cdraw = cdraw;
		plan.rec = rec;
		bool mapFailed = false;
		const MapOutcome modelMap = MapToCopy(rec.model, newCopy);
		if (modelMap.status == MapStatus::Failed) {
			mapFailed = true;
		}
		plan.newModel = modelMap.ptr;
		const MapOutcome texMap = MapToCopy(rec.tex, newCopy);
		if (texMap.status == MapStatus::Failed) {
			mapFailed = true;
		}
		plan.newTex = texMap.ptr;
		bool changes = plan.newModel != rec.model || plan.newTex != rec.tex;

		for (const auto& shadowEntry : shadows) {
			const uintptr_t shadow = shadowEntry.first;
			const ShadowRec& srec = shadowEntry.second;
			if (srec.internal != cdraw + kDrawInternal) {
				continue;
			}
			if (!owned(shadow) || *reinterpret_cast<uintptr_t*>(shadow) != shadowVtable) {
				continue;
			}
			ShadowPlan sp{};
			sp.shadow = shadow;
			sp.rec = srec;
			const MapOutcome fileMap = MapToCopy(srec.file, newCopy);
			if (fileMap.status == MapStatus::Failed) {
				mapFailed = true;
			}
			sp.targetFile = fileMap.ptr;
			if (sp.targetFile != srec.file) {
				changes = true;
			}
			plan.shadows.push_back(sp);
		}

		plan.mapFailed = mapFailed;
		if (!changes && !mapFailed) {
			++skipped;
			continue;
		}
		modelPlans.push_back(std::move(plan));
	}

	for (const auto& entry : cloth) {
		const uintptr_t chain = entry.first;
		const ClothRec& rec = entry.second;
		if (!owned(chain)) {
			++skipped;
			continue;
		}
		ClothPlan plan{};
		plan.chain = chain;
		plan.rec = rec;
		const MapOutcome fileMap = MapToCopy(rec.file, newCopy);
		plan.targetFile = fileMap.ptr;
		if (fileMap.status == MapStatus::Failed) {
			plan.mapFailed = true;
			clothPlans.push_back(std::move(plan));
			continue;
		}
		if (plan.targetFile == rec.file) {
			++skipped;
			continue;
		}
		if (SameSubfileBytes(fileMap, newCopy)) {
			++skipped;
			continue;
		}
		clothPlans.push_back(std::move(plan));
	}

	for (const auto& pair : s_pairs) {
		File_staticFiles[pair.cacheIndex] = pair.copies[newCopy];
	}
	FileData* slots = reinterpret_cast<FileData*>(appBaseAddr + kResourceSlotTable);
	for (uint32 i = 0; i < kResourceSlotCount; ++i) {
		for (const auto& pair : s_pairs) {
			if (pair.copies[oldCopy].addr && slots[i].file == pair.copies[oldCopy].addr) {
				slots[i].file = pair.copies[newCopy].addr;
				break;
			}
		}
	}

	CrimsonPacRoutes::SetCutsceneLive(desired);

	uint32 reloadedModels = 0;
	uint32 reloadedShadows = 0;
	uint32 failedShadows = 0;
	uint32 rolledBackModels = 0;
	uint32 failedModels = 0;
	uint32 reloadedCloth = 0;
	uint32 failedCloth = 0;
	bool anyDrawFailed = false;

	for (auto& plan : modelPlans) {
		if (plan.mapFailed) {
			Log("Live models: target map failed for %.16llX", static_cast<unsigned long long>(plan.cdraw));
			++failedModels;
			anyDrawFailed = true;
			continue;
		}
		byte8* draw = reinterpret_cast<byte8*>(plan.cdraw);
		ModelData* modelData = reinterpret_cast<ModelData*>(draw);
		const uintptr_t internal = plan.cdraw + kDrawInternal;
		SavedModelState saved{};
		const char* why = nullptr;
		if (!CaptureModelState(draw, saved, &why)) {
			Log("Live models: skip %.16llX (%s)", static_cast<unsigned long long>(plan.cdraw), why ? why : "bad state");
			++skipped;
			continue;
		}
		for (auto& sp : plan.shadows) {
			sp.wasLoaded = *reinterpret_cast<uint8*>(sp.shadow + kShadowLoaded) != 0;
			if (sp.wasLoaded) {
				CrimsonReversedCalls::CDrawShadow_Free_sub_14008BC50(sp.shadow);
			}
		}

		CrimsonReversedCalls::CDraw_FreeBlock_sub_1400897B0(plan.cdraw);
		*reinterpret_cast<uint32*>(draw + 0x10) = plan.rec.field10;
		bool loadOk = false;
		{
			ReplayGuard guard;
			loadOk = CrimsonReversedCalls::CDraw_LoadModel_sub_140089960(plan.cdraw, plan.newModel, plan.newTex);
		}
		const char* identityWhy = nullptr;
		const bool identityOk = loadOk && ValidateLoadedModel(draw, saved, &identityWhy);
		if (identityOk) {
			RestorePoseAndBindings(draw, saved, collisionDatas);
			for (auto& sp : plan.shadows) {
				if (!sp.wasLoaded) {
					continue;
				}
				bool shadowOk = false;
				{
					ReplayGuard guard;
					shadowOk = CrimsonReversedCalls::CDrawShadow_Register_sub_14008BC60(sp.shadow, internal, sp.targetFile);
				}
				if (shadowOk) {
					++reloadedShadows;
					UpdateShadowRecord(sp.shadow, internal, sp.targetFile);
				} else {
					++failedShadows;
					Log("Live models: shadow register failed for %.16llX", static_cast<unsigned long long>(sp.shadow));
				}
			}
			if (saved.shadowEnabled) {
				CrimsonReversedCalls::CDrawInternal_EnableShadow_sub_140305D80(internal);
			}
			modelData->visible = saved.visible != 0;
			modelData->physics = saved.physics != 0;
			UpdateModelRecord(plan.cdraw, plan.newModel, plan.newTex, plan.rec.field10);
			++reloadedModels;
			continue;
		}

		Log("Live models: %s for %.16llX, rolling back",
			loadOk ? (identityWhy ? identityWhy : "incompatible load") : "load failed",
			static_cast<unsigned long long>(plan.cdraw));
		anyDrawFailed = true;
		if (NeedsFreeBlock(draw, loadOk)) {
			CrimsonReversedCalls::CDraw_FreeBlock_sub_1400897B0(plan.cdraw);
		}
		*reinterpret_cast<uint32*>(draw + 0x10) = plan.rec.field10;
		bool rollbackLoadOk = false;
		{
			ReplayGuard guard;
			rollbackLoadOk = CrimsonReversedCalls::CDraw_LoadModel_sub_140089960(plan.cdraw, plan.rec.model, plan.rec.tex);
		}
		const char* rollbackWhy = nullptr;
		const bool rollbackIdentityOk = rollbackLoadOk && ValidateLoadedModel(draw, saved, &rollbackWhy);
		if (rollbackIdentityOk) {
			RestorePoseAndBindings(draw, saved, collisionDatas);
			for (auto& sp : plan.shadows) {
				if (!sp.wasLoaded) {
					continue;
				}
				bool shadowOk = false;
				{
					ReplayGuard guard;
					shadowOk = CrimsonReversedCalls::CDrawShadow_Register_sub_14008BC60(sp.shadow, internal, sp.rec.file);
				}
				if (shadowOk) {
					++reloadedShadows;
					UpdateShadowRecord(sp.shadow, internal, sp.rec.file);
				} else {
					++failedShadows;
					Log("Live models: rollback shadow register failed for %.16llX", static_cast<unsigned long long>(sp.shadow));
				}
			}
			if (saved.shadowEnabled) {
				CrimsonReversedCalls::CDrawInternal_EnableShadow_sub_140305D80(internal);
			}
			modelData->visible = saved.visible != 0;
			modelData->physics = saved.physics != 0;
			++rolledBackModels;
			Log("Live models: rolled back %.16llX", static_cast<unsigned long long>(plan.cdraw));
		} else {
			if (NeedsFreeBlock(draw, rollbackLoadOk)) {
				CrimsonReversedCalls::CDraw_FreeBlock_sub_1400897B0(plan.cdraw);
			}
			++failedModels;
			Log("Live models: rollback failed for %.16llX (%s)",
				static_cast<unsigned long long>(plan.cdraw),
				rollbackWhy ? rollbackWhy : (rollbackLoadOk ? "incompatible load" : "load failed"));
		}
	}

	if (!anyDrawFailed) {
		for (auto& plan : clothPlans) {
			if (plan.mapFailed) {
				Log("Live models: target map failed for cloth %.16llX", static_cast<unsigned long long>(plan.chain));
				++failedCloth;
				continue;
			}
			CrimsonReversedCalls::ClothLoadChain_sub_1402CA1D0(plan.chain, plan.rec.pool, plan.targetFile, plan.rec.index);
			++reloadedCloth;
			if (plan.rec.hasLinks) {
				CrimsonReversedCalls::ClothSetBodyLinks_sub_1402CA2F0(plan.chain, plan.rec.a2, plan.rec.a3, plan.rec.a4, plan.rec.a5);
			}
		}
	} else if (!clothPlans.empty()) {
		Log("Live models: %u cloth chain(s) skipped after a failed draw", static_cast<uint32>(clothPlans.size()));
	}

	s_applied = desired;
	s_deferLogged = false;
	Log("Live models: %s, %u model(s), %u shadow(s), %u cloth chain(s) reloaded, %u skipped, %u rolled back, %u failed",
		desired ? "on" : "off", reloadedModels, reloadedShadows, reloadedCloth, skipped, rolledBackModels,
		failedModels + failedShadows + failedCloth);
}

bool IsApplied() {
	return s_applied;
}

} // namespace CrimsonLiveModels
