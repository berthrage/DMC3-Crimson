#pragma once

#include <string>

// Routes the game's GData.afs requests to Crimson\pacs\<category>. Every category
// folder is scanned recursively and indexed by file name, so subfolders are only
// for organizing. A loose data\dmc3\GData.afs file still blocks routes when file mods are on,
// unless it byte-matches its stock dmc3-0.nbz member, which counts as vanilla baseline.
// Cutscene-like player models switch live, everything else (and the cutscene enemy PACs)
// takes effect on the next restart.
namespace CrimsonPacRoutes {

enum Category {
	STAGE_FIXES,
	PS2_TEXTURES,
	CUTSCENE_MODELS,
	GRAMMAR_ALIGNMENT_FIX,
	CUSTOM_MENUS,
	VOID_ROOMS,
	CATEGORY_COUNT,
};

struct CategoryStatus {
	const char* name;
	const char* folder;
	bool alwaysOn;
	bool requested;
	bool effective;
	bool pendingRestart;
	bool live;
	bool folderMissing;
	int routes;
	int activeRoutes;
	int invalid;
	int duplicates;
	int overridden;
	int overriddenByMask;
	int unclassifiedLooseFiles;
	int missingRoutes;
};

CategoryStatus GetStatus(Category category);

void Init();
// Separate from Init so File_Init can preload routed cache files before the provider hook exists.
void InstallProviderHook();

// Cache preload for Cutscene-like In-Game models. Returns the folder holding the routed PAC, or empty if unavailable.
std::string GetCachePreloadDirectory(const char* name);
void ReportCacheFallback(const char* name);

void SetCutsceneLive(bool on);
// Player PAC names (pl*.pac, plwp_*.pac) switch live, enemy ones stay restart-only.
bool IsPlayerCacheName(const char* name);
std::string GetLiveCacheAltDirectory(const char* name);

}
