#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "../ThirdParty/libzip/zip.h"
#include "Core/Core.hpp"
#include "Config.hpp"
#include "CrimsonConfig.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonPacRoutes.hpp"
#include "Utility/Detour.hpp"
#include "Vars.hpp"

namespace fs = std::filesystem;

namespace CrimsonPacRoutes {

namespace {

struct CategoryDef {
	const char* name;
	const char* folder;
	int priority;
	bool alwaysOn;
};

// Old installer copy order (later overwrites earlier), with Stage Fixes above PS2 Textures.
const CategoryDef kCategories[CATEGORY_COUNT] = {
	{ "Stage Fixes", "stage-fixes", 50, false },
	{ "PS2 Textures", "ps2-textures", 10, false },
	{ "Cutscene-like In-Game models", "cutscenelike-ingame-models", 30, false },
	{ "Grammar Alignment Fix", "grammar-alignment-fix", 20, false },
	{ "Revamped Menus", "revamped-menus", 40, false },
	{ "Void Rooms", "void-rooms", 60, true },
};

bool IsRequestedEnabled(Category category) {
	switch (category) {
	case STAGE_FIXES: return activeCrimsonConfig.PacRoutes.stageFixes;
	case PS2_TEXTURES: return activeCrimsonConfig.PacRoutes.ps2Textures;
	case CUTSCENE_MODELS: return activeCrimsonConfig.PacRoutes.cutsceneModels;
	case GRAMMAR_ALIGNMENT_FIX: return activeCrimsonConfig.PacRoutes.grammarAlignmentFix;
	case CUSTOM_MENUS: return activeCrimsonConfig.PacRoutes.revampedMenus;
	case VOID_ROOMS:
	default:
		return true;
	}
}

struct Candidate {
	std::string name;
	std::string routePath;
	std::string sourcePath;
	bool looseFile;
};

struct CategoryState {
	bool effective = false;
	bool folderMissing = false;
	int routes = 0;
	int activeRoutes = 0;
	int invalid = 0;
	int duplicates = 0;
	int overridden = 0;
	int overriddenByMask = 0;
	int unclassifiedLooseFiles = 0;
	std::unordered_map<std::string, Candidate> candidates;
};

struct Route {
	std::string path; // relative to the data\dmc3 provider root
	std::string sourcePath;
	Category category;
	bool looseFile; // nonbaseline loose file blocks the route while file mods are on
};

bool IsLooseBlocked(const Route& route) {
	return route.looseFile && activeConfig.enableFileMods;
}

CategoryState s_states[CATEGORY_COUNT];
CategoryState s_statesOn[CATEGORY_COUNT];
CategoryState s_statesOff[CATEGORY_COUNT];
std::atomic<int> s_missingRoutes[CATEGORY_COUNT];
using RouteMap = std::unordered_map<std::string, Route>;
RouteMap s_mapOn;
RouteMap s_mapOff;
RouteMap s_liveMaps[2]; // 0 off, 1 on. Startup map with player keys swapped to the other build
std::atomic<const RouteMap*> s_activeRoutes{ nullptr };
const RouteMap* s_startupRoutes = nullptr;
std::atomic<bool> s_cutsceneLive{ false };
bool s_startupCutscene = false;
int s_enemyCutsceneRoutes = 0;
std::unique_ptr<Utility::Detour_t> s_openProviderFileHook;

using OpenProviderFileFn = void*(__fastcall*)(const char*, int);

std::string Lowercase(std::string text) {
	for (char& c : text) {
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return text;
}

bool IsPlayerName(const char* name) {
	if (!name || !name[0] || !name[1]) {
		return false;
	}
	return std::tolower(static_cast<unsigned char>(name[0])) == 'p'
		&& std::tolower(static_cast<unsigned char>(name[1])) == 'l';
}

bool IsPlayerKey(const std::string& key) {
	return IsPlayerName(key.c_str());
}

bool IsGrammarMessageName(const std::string& name) {
	if (name.size() != 19) {
		return false;
	}
	const std::string lower = Lowercase(name);
	return lower[0] == 'm'
		&& lower[3] == '_'
		&& lower[7] == '_'
		&& lower.compare(8, 11, "msg_eng.txt") == 0;
}

struct FoundFile {
	fs::path path;
	std::string text;
};

bool HasParentComponent(const fs::path& path) {
	for (const auto& part : path) {
		if (part == "..") {
			return true;
		}
	}
	return false;
}

bool IsWithinDirectory(const fs::path& base, const fs::path& file) {
	std::error_code ec;
	const fs::path canonicalBase = fs::weakly_canonical(base, ec);
	if (ec) {
		return false;
	}
	const fs::path canonicalFile = fs::weakly_canonical(file, ec);
	if (ec) {
		return false;
	}
	const fs::path relative = canonicalFile.lexically_relative(canonicalBase);
	if (relative.empty() || relative == ".") {
		return false;
	}
	return !HasParentComponent(relative);
}

bool IsValidPacFile(const fs::path& path) {
	const std::string text = path.string();
	HANDLE file = OpenFile(text.c_str(), FileFlags_Read);
	if (file == INVALID_HANDLE_VALUE) {
		return false;
	}
	byte8 header[4] = {};
	DWORD bytesRead = 0;
	const BOOL read = ReadFile(file, header, sizeof(header), &bytesRead, 0);
	CloseFile(file);
	if (!read || bytesRead < 3) {
		return false;
	}
	const bool pac = header[0] == 'P' && header[1] == 'A' && header[2] == 'C';
	const bool pnst = bytesRead >= 4 && header[0] == 'P' && header[1] == 'N' && header[2] == 'S' && header[3] == 'T';
	return pac || pnst;
}

void Discover() {
	for (int categoryIndex = 0; categoryIndex < CATEGORY_COUNT; ++categoryIndex) {
		const CategoryDef& def = kCategories[categoryIndex];
		CategoryState& state = s_states[categoryIndex];
		state = CategoryState{};

		const fs::path base = fs::path(Paths::internalPacs) / def.folder;
		std::error_code ec;
		if (!fs::is_directory(base, ec)) {
			state.folderMissing = true;
			Log("Pac routes: %s missing, skipping", base.string().c_str());
			continue;
		}

		std::vector<FoundFile> files;
		for (fs::recursive_directory_iterator it(base, fs::directory_options::skip_permission_denied, ec), end;
			!ec && it != end; it.increment(ec)) {
			std::error_code entryEc;
			if (it->is_regular_file(entryEc)) {
				const fs::path path = it->path();
				files.push_back({ path, path.string() });
			}
		}
		if (ec) {
			Log("Pac routes: %s scan failed: %s", base.string().c_str(), ec.message().c_str());
		}

		std::sort(files.begin(), files.end(), [](const FoundFile& a, const FoundFile& b) {
			const int cmp = _stricmp(a.text.c_str(), b.text.c_str());
			return cmp != 0 ? cmp < 0 : a.text < b.text;
		});

		for (const auto& file : files) {
			if (HasParentComponent(file.path.lexically_relative(base)) || !IsWithinDirectory(base, file.path)) {
				Log("Pac routes: traversal path rejected: %s", file.text.c_str());
				++state.invalid;
				continue;
			}

			const std::string name = file.path.filename().string();
			const std::string extension = Lowercase(file.path.extension().string());
			const bool isPac = extension == ".pac";
			const bool isGrammarMessage = categoryIndex == GRAMMAR_ALIGNMENT_FIX && extension == ".txt"
				&& IsGrammarMessageName(name);
			if (!isPac && !isGrammarMessage) {
				continue;
			}

			if (isPac) {
				if (!IsValidPacFile(file.path)) {
					Log("Pac routes: invalid PAC, skipping: %s", file.text.c_str());
					++state.invalid;
					continue;
				}
			} else {
				std::error_code sizeEc;
				const auto size = fs::file_size(file.path, sizeEc);
				if (sizeEc || size == 0) {
					Log("Pac routes: empty message file, skipping: %s", file.text.c_str());
					++state.invalid;
					continue;
				}
			}

			const std::string key = Lowercase(name);
			const std::string routePath = "..\\..\\" + file.text;
			if (routePath.size() >= 1000) {
				Log("Pac routes: %s too long, skipping", file.text.c_str());
				++state.invalid;
				continue;
			}

			const std::string loosePath = std::string(Paths::gameMods) + "\\" + name;
			std::error_code looseEc;
			const bool looseFile = fs::is_regular_file(loosePath, looseEc);

			auto [existing, inserted] = state.candidates.emplace(
				key, Candidate{ name, routePath, file.text, looseFile });
			if (!inserted) {
				Log("Pac routes: duplicate %s in %s, keeping %s, skipping %s", key.c_str(), def.folder,
					existing->second.sourcePath.c_str(), file.text.c_str());
				++state.duplicates;
				continue;
			}
			++state.routes;
		}

		Log("Pac routes: %s: %d route(s), %d invalid, %d duplicate(s)",
			def.folder, state.routes, state.invalid, state.duplicates);
	}
}

constexpr const char* GDATA_ARCHIVE = "data\\dmc3\\dmc3-0.nbz";
constexpr size_t COMPARE_CHUNK_SIZE = 64 * 1024;

struct ZipArchiveHandle {
	zip_t* handle = nullptr;

	~ZipArchiveHandle() {
		if (handle) {
			zip_close(handle);
		}
	}
};

struct ZipFileHandle {
	zip_file_t* handle = nullptr;

	~ZipFileHandle() {
		if (handle) {
			zip_fclose(handle);
		}
	}
};

struct LooseFileHandle {
	HANDLE handle = INVALID_HANDLE_VALUE;

	~LooseFileHandle() {
		if (handle != INVALID_HANDLE_VALUE) {
			CloseFile(handle);
		}
	}
};

enum class ChunkResult {
	Complete,
	Truncated,
	Error,
};

ChunkResult ReadLooseChunk(HANDLE file, byte8* buffer, size_t size) {
	size_t total = 0;
	while (total < size) {
		DWORD read = 0;
		if (!ReadFile(file, buffer + total, static_cast<DWORD>(size - total), &read, nullptr)) {
			return ChunkResult::Error;
		}
		if (read == 0) {
			return ChunkResult::Truncated;
		}
		total += read;
	}
	return ChunkResult::Complete;
}

ChunkResult ReadMemberChunk(zip_file_t* file, byte8* buffer, size_t size) {
	size_t total = 0;
	while (total < size) {
		const zip_int64_t read = zip_fread(file, buffer + total, size - total);
		if (read < 0) {
			return ChunkResult::Error;
		}
		if (read == 0) {
			return ChunkResult::Truncated;
		}
		total += static_cast<size_t>(read);
	}
	return ChunkResult::Complete;
}

// A loose GData.afs file that byte-matches its stock NBZ member is the vanilla baseline, not an override
class LooseBaselineChecker {
public:
	bool IsBaseline(const std::string& name) {
		zip_t* zip = OpenArchive();
		if (!zip) {
			return false;
		}

		const std::string memberPath = std::string("GData.afs/") + name;
		zip_stat_t stats;
		zip_stat_init(&stats);
		if (zip_stat(zip, memberPath.c_str(), ZIP_FL_NOCASE, &stats) != 0) {
			const int error = zip_error_code_zip(zip_get_error(zip));
			if (error != ZIP_ER_NOENT) {
				Log("Pac routes: couldn't stat %s in %s (%d), keeping loose override", memberPath.c_str(), GDATA_ARCHIVE, error);
			}
			return false;
		}
		if (!(stats.valid & ZIP_STAT_SIZE)) {
			Log("Pac routes: %s has no size in %s, keeping loose override", memberPath.c_str(), GDATA_ARCHIVE);
			return false;
		}

		const std::string loosePath = std::string(Paths::gameMods) + "\\" + name;
		std::error_code sizeError;
		const uintmax_t looseSize = fs::file_size(loosePath, sizeError);
		if (sizeError) {
			Log("Pac routes: couldn't get size of %s: %s, keeping loose override", loosePath.c_str(), sizeError.message().c_str());
			return false;
		}
		if (looseSize != stats.size) {
			return false;
		}

		LooseFileHandle loose;
		loose.handle = OpenFile(loosePath.c_str(), FileFlags_Read);
		if (loose.handle == INVALID_HANDLE_VALUE) {
			Log("Pac routes: couldn't open %s, keeping loose override", loosePath.c_str());
			return false;
		}

		ZipFileHandle member;
		member.handle = zip_fopen(zip, memberPath.c_str(), ZIP_FL_NOCASE);
		if (!member.handle) {
			const int error = zip_error_code_zip(zip_get_error(zip));
			if (error != ZIP_ER_NOENT) {
				Log("Pac routes: couldn't open %s in %s (%d), keeping loose override", memberPath.c_str(), GDATA_ARCHIVE, error);
			}
			return false;
		}

		std::vector<byte8> looseChunk(COMPARE_CHUNK_SIZE);
		std::vector<byte8> memberChunk(COMPARE_CHUNK_SIZE);
		uint64 remaining = stats.size;
		while (remaining > 0) {
			const size_t want = static_cast<size_t>(std::min<uint64>(remaining, static_cast<uint64>(COMPARE_CHUNK_SIZE)));
			const ChunkResult looseRead = ReadLooseChunk(loose.handle, looseChunk.data(), want);
			if (looseRead == ChunkResult::Error) {
				Log("Pac routes: couldn't read %s, keeping loose override", loosePath.c_str());
				return false;
			}
			if (looseRead == ChunkResult::Truncated) {
				return false;
			}
			const ChunkResult memberRead = ReadMemberChunk(member.handle, memberChunk.data(), want);
			if (memberRead == ChunkResult::Error) {
				Log("Pac routes: couldn't read %s in %s, keeping loose override", memberPath.c_str(), GDATA_ARCHIVE);
				return false;
			}
			if (memberRead == ChunkResult::Truncated) {
				return false;
			}
			if (std::memcmp(looseChunk.data(), memberChunk.data(), want) != 0) {
				return false;
			}
			remaining -= want;
		}
		return true;
	}

private:
	zip_t* OpenArchive() {
		if (!archiveTried) {
			archiveTried = true;
			int error = 0;
			archive.handle = zip_open(GDATA_ARCHIVE, ZIP_RDONLY, &error);
			if (!archive.handle) {
				Log("Pac routes: couldn't open %s (%d), loose files stay overrides", GDATA_ARCHIVE, error);
			}
		}
		return archive.handle;
	}

	bool archiveTried = false;
	ZipArchiveHandle archive;
};

void BuildRoutes(bool cutsceneOn, RouteMap& out, CategoryState (&states)[CATEGORY_COUNT]) {
	for (int i = 0; i < CATEGORY_COUNT; ++i) {
		CategoryState& state = states[i];
		state = CategoryState{};
		state.effective = kCategories[i].alwaysOn ? true
			: (static_cast<Category>(i) == CUTSCENE_MODELS ? cutsceneOn : IsRequestedEnabled(static_cast<Category>(i)));
		state.folderMissing = s_states[i].folderMissing;
		state.routes = s_states[i].routes;
		state.invalid = s_states[i].invalid;
		state.duplicates = s_states[i].duplicates;
		s_missingRoutes[i].store(0);
	}

	std::vector<int> order(CATEGORY_COUNT);
	for (int i = 0; i < CATEGORY_COUNT; ++i) {
		order[i] = i;
	}
	std::sort(order.begin(), order.end(), [](int a, int b) {
		return kCategories[a].priority > kCategories[b].priority;
	});

	out.clear();
	LooseBaselineChecker baselines;
	for (int categoryIndex : order) {
		CategoryState& state = states[categoryIndex];
		if (!state.effective) {
			continue;
		}
		for (const auto& entry : s_states[categoryIndex].candidates) {
			const std::string& key = entry.first;
			const Candidate& candidate = entry.second;
			const auto existing = out.find(key);
			if (existing != out.end()) {
				++state.overridden;
				const Category winner = existing->second.category;
				state.overriddenByMask |= 1 << static_cast<int>(winner);
				Log("Pac routes: overlap %s, %s (%s) wins over %s (%s)", key.c_str(),
					kCategories[static_cast<int>(winner)].name, existing->second.sourcePath.c_str(),
					kCategories[categoryIndex].name, candidate.sourcePath.c_str());
				continue;
			}
			const bool looseBlocks = candidate.looseFile && !baselines.IsBaseline(candidate.name);
			out.emplace(key, Route{ candidate.routePath, candidate.sourcePath, static_cast<Category>(categoryIndex), looseBlocks });
			if (looseBlocks && activeConfig.enableFileMods) {
				++state.unclassifiedLooseFiles;
				const std::string loosePath = std::string(Paths::gameMods) + "\\" + candidate.name;
				Log("Pac routes: unclassified loose file blocks route for %s at %s", key.c_str(), loosePath.c_str());
			} else {
				++state.activeRoutes;
			}
		}
	}
}

// dmc3.exe+327430 - OpenProviderFile_sub_140327430, GameFileOpen_sub_14002FCA0 calls it per search root
void* __fastcall OpenProviderFileHook(const char* path, int mode) {
	const auto original = s_openProviderFileHook->GetTrampoline<OpenProviderFileFn>();

	if (_strnicmp(path, "GData.afs/", 10) == 0) {
		char key[260];
		size_t len = 0;
		bool valid = true;
		for (const char* c = path + 10; *c; ++c) {
			if (*c == '/' || *c == '\\' || len + 1 >= sizeof(key)) {
				valid = false;
				break;
			}
			key[len++] = static_cast<char>(std::tolower(static_cast<unsigned char>(*c)));
		}

		if (valid) {
			key[len] = '\0';
			const RouteMap* routes = s_activeRoutes.load(std::memory_order_acquire);
			if (routes) {
				if (auto it = routes->find(std::string(key)); it != routes->end()) {
					const Route& route = it->second;
					if (!IsLooseBlocked(route)) {
						if (void* file = original(route.path.c_str(), FILE_MODE::LOCAL)) {
							return file;
						}
						const int categoryIndex = static_cast<int>(route.category);
						++s_missingRoutes[categoryIndex];
						Log("Pac routes: %s route failed to open, falling back: %s",
							kCategories[categoryIndex].name, route.sourcePath.c_str());
					}
				}
			}
		}
	}

	return original(path, mode);
}

} // namespace

CategoryStatus GetStatus(Category category) {
	CategoryStatus status{};
	const int index = static_cast<int>(category);
	if (index < 0 || index >= CATEGORY_COUNT) {
		return status;
	}
	const CategoryDef& def = kCategories[index];
	const bool cutscene = category == CUTSCENE_MODELS;
	const CategoryState& startupState = s_startupCutscene ? s_statesOn[index] : s_statesOff[index];
	const bool liveState = s_cutsceneLive.load(std::memory_order_acquire);
	const CategoryState& state = cutscene ? (liveState ? s_statesOn[index] : s_statesOff[index]) : startupState;
	status.name = def.name;
	status.folder = def.folder;
	status.alwaysOn = def.alwaysOn;
	status.requested = def.alwaysOn ? true : IsRequestedEnabled(category);
	status.effective = cutscene ? liveState : state.effective;
	status.pendingRestart = cutscene
		? (liveState != s_startupCutscene && s_enemyCutsceneRoutes > 0)
		: (status.requested != status.effective);
	status.live = cutscene;
	status.folderMissing = state.folderMissing;
	status.routes = state.routes;
	status.activeRoutes = state.activeRoutes;
	status.invalid = state.invalid;
	status.duplicates = state.duplicates;
	status.overridden = state.overridden;
	status.overriddenByMask = state.overriddenByMask;
	status.unclassifiedLooseFiles = state.unclassifiedLooseFiles;
	status.missingRoutes = s_missingRoutes[index].load();
	return status;
}

void SetCutsceneLive(bool on) {
	s_activeRoutes.store(&s_liveMaps[on ? 1 : 0], std::memory_order_release);
	s_cutsceneLive.store(on, std::memory_order_release);
}

bool IsPlayerCacheName(const char* name) {
	return IsPlayerName(name);
}

std::string GetCachePreloadDirectory(const char* name) {
	if (!name || !*name) {
		return {};
	}
	if (IsPlayerName(name)) {
		return {};
	}
	if (!s_startupRoutes) {
		return {};
	}
	const auto it = s_startupRoutes->find(Lowercase(name));
	if (it == s_startupRoutes->end()) {
		return {};
	}
	const Route& route = it->second;
	if (route.category != CUTSCENE_MODELS || IsLooseBlocked(route)) {
		return {};
	}
	return fs::path(route.sourcePath).parent_path().string();
}

std::string GetLiveCacheAltDirectory(const char* name) {
	if (!name || !*name) {
		return {};
	}
	const auto it = s_mapOn.find(Lowercase(name));
	if (it == s_mapOn.end()) {
		return {};
	}
	const Route& route = it->second;
	if (route.category != CUTSCENE_MODELS || IsLooseBlocked(route)) {
		return {};
	}
	return fs::path(route.sourcePath).parent_path().string();
}

void ReportCacheFallback(const char* name) {
	if (!name || !*name) {
		return;
	}
	const auto it = s_mapOn.find(Lowercase(name));
	if (it == s_mapOn.end() || it->second.category != CUTSCENE_MODELS || IsLooseBlocked(it->second)) {
		return;
	}
	++s_missingRoutes[static_cast<int>(CUTSCENE_MODELS)];
	Log("Pac routes: %s cache route failed, falling back: %s",
		kCategories[static_cast<int>(CUTSCENE_MODELS)].name, it->second.sourcePath.c_str());
}

void Init() {
	Discover();

	const bool startup = IsRequestedEnabled(CUTSCENE_MODELS);
	s_startupCutscene = startup;
	BuildRoutes(true, s_mapOn, s_statesOn);
	BuildRoutes(false, s_mapOff, s_statesOff);

	s_liveMaps[1] = s_mapOn;
	s_liveMaps[0] = s_mapOff;

	s_enemyCutsceneRoutes = 0;
	for (const auto& entry : s_states[CUTSCENE_MODELS].candidates) {
		if (!IsPlayerKey(entry.first)) {
			++s_enemyCutsceneRoutes;
		}
	}

	// Non-player routes keep the startup routing; player keys follow the target map.
	const int startupIndex = startup ? 1 : 0;
	const int otherIndex = startup ? 0 : 1;
	s_liveMaps[otherIndex] = s_liveMaps[startupIndex];
	const RouteMap& otherRoutes = startup ? s_mapOff : s_mapOn;
	for (auto it = s_liveMaps[otherIndex].begin(); it != s_liveMaps[otherIndex].end();) {
		if (!IsPlayerKey(it->first)) {
			++it;
			continue;
		}
		const auto found = otherRoutes.find(it->first);
		if (found == otherRoutes.end()) {
			it = s_liveMaps[otherIndex].erase(it);
		} else {
			it->second = found->second;
			++it;
		}
	}
	for (const auto& entry : otherRoutes) {
		if (IsPlayerKey(entry.first)) {
			s_liveMaps[otherIndex].emplace(entry.first, entry.second);
		}
	}

	s_startupRoutes = &s_liveMaps[startupIndex];
	s_activeRoutes.store(&s_liveMaps[startupIndex], std::memory_order_release);
	s_cutsceneLive.store(startup, std::memory_order_release);

	for (int i = 0; i < CATEGORY_COUNT; ++i) {
		const CategoryState& state = startup ? s_statesOn[i] : s_statesOff[i];
		Log("Pac routes: %s: %s at startup, %d active route(s), %d shadowed, %d unclassified loose block(s), %d invalid, %d duplicate(s)%s",
			kCategories[i].folder, state.effective ? "on" : "off", state.activeRoutes, state.overridden,
			state.unclassifiedLooseFiles, state.invalid, state.duplicates, state.folderMissing ? ", folder missing" : "");
	}
}

void InstallProviderHook() {
	s_openProviderFileHook = std::make_unique<Utility::Detour_t>(
		reinterpret_cast<uintptr_t>(appBaseAddr) + 0x327430, &OpenProviderFileHook);
	if (!s_openProviderFileHook->Toggle(true)) {
		Log("Pac routes: OpenProviderFile_sub_140327430 hook failed");
	}
}

} // namespace CrimsonPacRoutes
