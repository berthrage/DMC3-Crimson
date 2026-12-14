#include <filesystem>
#include <string>
#include <vector>

#include "Core/Core.hpp"
#include "Vars.hpp"
#include "CrimsonTitleScreen.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonReversedCalls.hpp"

namespace fs = std::filesystem;

namespace CrimsonTitleScreen {

// The title is menu resource 0x384, its pac path sits in a table with one entry per language. Every
// entry gets pointed at a copy of ours in the loose folder, the game opens those by basename only.

std::vector<std::string> names = {"Crimson", "Classic"};

constexpr uintptr_t TITLE_RESOURCE_TABLE = 0xC99D30;
constexpr uintptr_t TITLE_FILE_ENTRIES   = 0x5BD450;
constexpr uint32 TITLE_RESOURCE_ID       = 0x384;
constexpr uint32 LANGUAGE_COUNT          = 8;
constexpr uint32 LANGUAGE_STRIDE         = 0x10;
constexpr uint32 PATH_OFFSET             = 8;

// CUIDTitle offsets
constexpr uint32 TITLE_SETUP_STATE = 0x8;
constexpr uint32 TITLE_LEAVING     = 0x4561;

constexpr const char* CRIMSON_FILE = "crimsonTitle_id900.pac";
constexpr const char* CLASSIC_FILE = "classicTitle_id900.pac";
constexpr const char* CRIMSON_PATH = "id\\id900\\crimsonTitle_id900.pac";
constexpr const char* CLASSIC_PATH = "id\\id900\\classicTitle_id900.pac";

enum class State {
	Idle,
	WaitDestroy,
	Loading,
};

static const char* s_originals[LANGUAGE_COUNT];
static bool s_savedOriginals = false;
static std::string s_applied;
static std::string s_titleVariant;
static std::string s_requestedVariant;
static State s_state = State::Idle;
static uint32 s_wait = 0;

static const char** EntryPath(uint32 language) {
	return reinterpret_cast<const char**>(appBaseAddr + TITLE_FILE_ENTRIES + language * LANGUAGE_STRIDE + PATH_OFFSET);
}

static void SaveOriginals() {
	if (s_savedOriginals) {
		return;
	}
	for (uint32 i = 0; i < LANGUAGE_COUNT; i++) {
		s_originals[i] = *EntryPath(i);
	}
	s_savedOriginals = true;
}

static void RestoreOriginals() {
	for (uint32 i = 0; i < LANGUAGE_COUNT; i++) {
		*EntryPath(i) = s_originals[i];
	}
	s_applied.clear();
}

static void CopyFile(const fs::path& source, const fs::path& destination) {
	std::error_code error;
	if (!fs::is_regular_file(source, error)) {
		return;
	}

	try {
		fs::copy_file(source, destination, fs::copy_options::overwrite_existing);
	} catch (const fs::filesystem_error& e) {
		Log("Title screen: couldn't copy %s. %s", source.filename().string().c_str(), e.what());
	}
}

void CopyFiles() {
	auto root = fs::path(Paths::titlescreens);
	auto folder = fs::path(Paths::gameMods);

	CopyFile(root / "crimson" / "id900.pac", folder / CRIMSON_FILE);
	CopyFile(root / "classic" / "id900.pac", folder / CLASSIC_FILE);
}

bool Apply(const std::string& name) {
	SaveOriginals();

	const char* path = nullptr;
	const char* file = nullptr;
	if (name == "Crimson") {
		path = CRIMSON_PATH;
		file = CRIMSON_FILE;
	} else if (name == "Classic") {
		path = CLASSIC_PATH;
		file = CLASSIC_FILE;
	} else {
		Log("Title screen: unknown selection %s", name.c_str());
		RestoreOriginals();
		return false;
	}

	auto copied = fs::path(Paths::gameMods) / file;
	std::error_code error;
	if (!fs::is_regular_file(copied, error)) {
		Log("Title screen: %s isn't in %s", file, Paths::gameMods);
		RestoreOriginals();
		return false;
	}

	for (uint32 i = 0; i < LANGUAGE_COUNT; i++) {
		*EntryPath(i) = path;
	}
	s_applied = name;
	return true;
}

bool OnTitleStep(void* titleStep) {
	if (!titleStep) {
		return false;
	}
	auto& step = *reinterpret_cast<CSceneStartMenuTitleStep*>(titleStep);
	auto table = reinterpret_cast<uintptr_t>(appBaseAddr + TITLE_RESOURCE_TABLE);

	// Steps 0 and 1 build the request, it carries whichever path was set by then
	if (step.step <= 1) {
		s_titleVariant = s_applied;
	}

	if (s_state == State::WaitDestroy) {
		// Destroy is deferred, wait a few frames before freeing the pac, same as the game does on the way out
		if (--s_wait) {
			return true;
		}
		CrimsonReversedCalls::ReleaseResourceRequest_sub_1401B9530(table, step.request);
		step.request = CrimsonReversedCalls::RequestMenuResource_sub_1401B8EA0(table, TITLE_RESOURCE_ID, 0, 8);
		s_requestedVariant = s_applied;
		s_state = State::Loading;
		return true;
	}

	if (s_state == State::Loading) {
		if (!step.request) {
			step.request = CrimsonReversedCalls::RequestMenuResource_sub_1401B8EA0(table, TITLE_RESOURCE_ID, 0, 8);
			s_requestedVariant = s_applied;
		}
		if (!step.request || !CrimsonReversedCalls::IsResourceTableLoaded_sub_1401B84B0(table)) {
			return true;
		}
		auto title = CrimsonReversedCalls::CreateCUIDTitle_sub_1402BB720(step.request);
		if (!title) {
			return true;
		}
		step.title = title;
		s_titleVariant = s_requestedVariant;
		s_state = State::Idle;
		return false;
	}

	if (step.step == 2 && step.title && step.title[TITLE_SETUP_STATE] == 1 &&
		!step.title[TITLE_LEAVING] && s_titleVariant != s_applied) {
		CrimsonReversedCalls::Destroy_sub_1403261E0(step.title);
		step.title = nullptr;
		s_wait = 3;
		s_state = State::WaitDestroy;
		return true;
	}

	return false;
}

}
