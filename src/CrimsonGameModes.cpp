#include <thread>
#include <chrono>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "../ThirdParty/glm/glm.hpp"

#include "Core/Core.hpp"
#include "Graphics.hpp"
#include "Actor.hpp"
#include "ActorBase.hpp"
#include "ActorRelocations.hpp"
#include "Config.hpp"
#include "CrimsonProgression.hpp"
#include "Global.hpp"
#include "Vars.hpp"
#include "Speed.hpp"

#include "Core/Macros.h"
#include "Sound.hpp"
#include "CrimsonSDL.hpp"
#include "CrimsonPatches.hpp"
#include "Camera.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonUtil.hpp"
#include "CrimsonTimers.hpp"
#include "CrimsonConfigGameplay.hpp"
#include "CrimsonGameplay.hpp"
#include "Arcade.hpp"
#include "Scene.hpp"
#include "Training.hpp"
#include "HUD.hpp"
#include "CrimsonGameModes.hpp"
#include "CrimsonConfigGameplayMask.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonGameModeCodes.hpp"
#include "Core/RapidJSON.h"

CrimsonConfigGameplayMask activeCrimsonGameplayMask;

namespace CrimsonGameModes {

using CrimsonGameModeCodes::DecodeResult;

namespace {

constexpr uint8 MAIN_MODE_COUNT = 3;

std::string s_memory[MAIN_MODE_COUNT];
std::vector<SavedCustomMode> s_customModes;
std::string s_currentCode;
int s_activeCustomSlot = -1;
bool s_skipMaskedPresetSync = false;

std::string TrimCustomName(const std::string& value) {
	size_t start = 0;
	size_t end = value.size();

	while (start < end && std::isspace(static_cast<unsigned char>(value[start]))) {
		++start;
	}
	while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
		--end;
	}

	std::string trimmed = value.substr(start, end - start);
	if (trimmed.size() > MAX_CUSTOM_NAME_LENGTH) {
		trimmed.resize(MAX_CUSTOM_NAME_LENGTH);
	}
	return trimmed;
}

std::string NormalizeCustomName(const std::string& value) {
	std::string normalized = value;
	for (char& c : normalized) {
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return normalized;
}

bool ValidateCustomName(const std::string& requested, int ignoreSlot, std::string& outName, std::string* error) {
	outName = TrimCustomName(requested);

	if (outName.empty()) {
		if (error) *error = "Name cannot be empty.";
		return false;
	}

	const std::string normalized = NormalizeCustomName(outName);
	for (size_t i = 0; i < s_customModes.size(); ++i) {
		if (static_cast<int>(i) == ignoreSlot) {
			continue;
		}
		if (NormalizeCustomName(s_customModes[i].name) == normalized) {
			if (error) *error = "Name already exists.";
			return false;
		}
	}

	return true;
}

int FindCustomSlotByCode(const std::string& code) {
	if (code.empty()) {
		return -1;
	}

	for (size_t i = 0; i < s_customModes.size(); ++i) {
		if (s_customModes[i].code == code) {
			return static_cast<int>(i);
		}
	}

	return -1;
}

void AdjustDerivedMobilityForConfig(CrimsonConfigGameplay& config) {
	auto& mobility = config.Cheats.Mobility;
	const uint8 derived = config.Gameplay.Dante.dmc4Mobility ? 2 : 1;
	mobility.airHikeCount[1] = derived;
	mobility.wallHikeCount[1] = derived;
	mobility.skyStarCount[1] = derived;
	mobility.danteAirTrickCount[1] = derived;
}

std::string GetGameModesPath() {
	char path[128] = {};
	std::snprintf(path, sizeof(path), "%s/%s", Paths::config, "CrimsonGameModes.json");
	return path;
}

void SetSaveGameModesError(std::string* error) {
	if (error) {
		*error = "Failed to save CrimsonGameModes.json.";
	}
}

bool SaveGameModesFile() {
	rapidjson::Document doc(rapidjson::kObjectType);
	auto& allocator = doc.GetAllocator();

	doc.AddMember(rapidjson::StringRef("version"), 1, allocator);

	rapidjson::Value memory(rapidjson::kObjectType);
	static const char* modeKeys[MAIN_MODE_COUNT] = { "VANILLA", "STYLE_SWITCHER", "CRIMSON" };

	for (uint8 mode = 0; mode < MAIN_MODE_COUNT; ++mode) {
		if (s_memory[mode].empty()) {
			continue;
		}

		memory.AddMember(
			rapidjson::StringRef(modeKeys[mode]),
			rapidjson::Value().SetString(s_memory[mode].c_str(), static_cast<rapidjson::SizeType>(s_memory[mode].size()), allocator),
			allocator
		);
	}

	doc.AddMember(rapidjson::StringRef("memory"), memory, allocator);

	rapidjson::Value customModes(rapidjson::kArrayType);
	for (const SavedCustomMode& saved : s_customModes) {
		rapidjson::Value entry(rapidjson::kObjectType);
		entry.AddMember(
			rapidjson::StringRef("name"),
			rapidjson::Value().SetString(saved.name.c_str(), static_cast<rapidjson::SizeType>(saved.name.size()), allocator),
			allocator
		);
		entry.AddMember(
			rapidjson::StringRef("code"),
			rapidjson::Value().SetString(saved.code.c_str(), static_cast<rapidjson::SizeType>(saved.code.size()), allocator),
			allocator
		);
		customModes.PushBack(entry, allocator);
	}
	doc.AddMember(rapidjson::StringRef("customModes"), customModes, allocator);

	rapidjson::StringBuffer buffer;
	rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
	doc.Accept(writer);

	const std::string path = GetGameModesPath();
	std::ofstream file(path, std::ios::binary | std::ios::trunc);
	if (!file) {
		Log("CrimsonGameModes: failed to save %s", path.c_str());
		return false;
	}

	file.write(buffer.GetString(), static_cast<std::streamsize>(buffer.GetSize()));
	if (!file.good()) {
		Log("CrimsonGameModes: failed to write %s", path.c_str());
		return false;
	}
	return true;
}

}

bool IsMainMode(uint8 mode) {
	return mode == GAMEMODEPRESETS::VANILLA
		|| mode == GAMEMODEPRESETS::STYLE_SWITCHER
		|| mode == GAMEMODEPRESETS::CRIMSON;
}

void RefreshCurrentCode() {
	s_currentCode = CrimsonGameModeCodes::Encode(activeCrimsonGameplay);
}

void RefreshMemory() {
	s_currentCode = CrimsonGameModeCodes::Encode(activeCrimsonGameplay);

	const uint8 mode = activeCrimsonGameplay.GameMode.preset;
	if (!IsMainMode(mode)) {
		return;
	}

	const std::string code = CrimsonGameModeCodes::EncodeForBaseMode(activeCrimsonGameplay, mode, queuedConfig.Actor.enable);
	if (s_memory[mode] != code) {
		s_memory[mode] = code;
		SaveGameModesFile();
	}
}

bool CaptureCurrentMainModeMemory() {
	const uint8 oldMode = activeCrimsonGameplay.GameMode.preset;
	if (!IsMainMode(oldMode)) {
		return false;
	}

	const std::string code = CrimsonGameModeCodes::EncodeForBaseMode(activeCrimsonGameplay, oldMode, queuedConfig.Actor.enable);
	if (!code.empty() && s_memory[oldMode] != code) {
		s_memory[oldMode] = code;
		return true;
	}

	return false;
}

const std::vector<SavedCustomMode>& GetSavedCustomModes() {
	return s_customModes;
}

int GetActiveCustomSlot() {
	if (s_activeCustomSlot < 0 || s_activeCustomSlot >= static_cast<int>(s_customModes.size())) {
		return -1;
	}
	return s_activeCustomSlot;
}

std::string GetCustomModeDisplayName(int slot) {
	if (slot >= 0 && slot < static_cast<int>(s_customModes.size())) {
		return s_customModes[slot].name + " MODE";
	}
	return "CUSTOM MODE";
}

std::string GetActiveCustomDisplayName() {
	return GetCustomModeDisplayName(GetActiveCustomSlot());
}

void LoadGameModes() {
	for (std::string& entry : s_memory) {
		entry.clear();
	}
	s_customModes.clear();
	s_activeCustomSlot = -1;

	std::ifstream file(GetGameModesPath(), std::ios::binary);
	if (!file) {
		s_currentCode = CrimsonGameModeCodes::Encode(activeCrimsonGameplay);
		return;
	}

	std::ostringstream stream;
	stream << file.rdbuf();
	const std::string content = stream.str();

	rapidjson::Document doc;
	doc.Parse(content.c_str());

	if (doc.HasParseError() || !doc.IsObject()) {
		Log("CrimsonGameModes: failed to parse CrimsonGameModes.json");
		s_currentCode = CrimsonGameModeCodes::Encode(activeCrimsonGameplay);
		return;
	}

	if (doc.HasMember("version") && (!doc["version"].IsInt() || doc["version"].GetInt() != 1)) {
		Log("CrimsonGameModes: unsupported file version");
		s_currentCode = CrimsonGameModeCodes::Encode(activeCrimsonGameplay);
		return;
	}

	if (doc.HasMember("memory") && doc["memory"].IsObject()) {
		auto& memory = doc["memory"];
		static const char* modeKeys[MAIN_MODE_COUNT] = { "VANILLA", "STYLE_SWITCHER", "CRIMSON" };

		for (uint8 mode = 0; mode < MAIN_MODE_COUNT; ++mode) {
			const char* key = modeKeys[mode];
			if (!memory.HasMember(key) || !memory[key].IsString()) {
				continue;
			}

			const std::string raw(memory[key].GetString(), memory[key].GetStringLength());
			DecodeResult result = CrimsonGameModeCodes::Decode(raw);
			if (!result.ok) {
				Log("CrimsonGameModes: invalid memory code for %s", key);
				continue;
			}

			CrimsonConfigGameplay canonicalConfig = result.config;
			AdjustDerivedMobilityForConfig(canonicalConfig);
			s_memory[mode] = CrimsonGameModeCodes::EncodeForBaseMode(canonicalConfig, mode, result.actorEnable);
		}
	}

	if (doc.HasMember("customModes") && doc["customModes"].IsArray()) {
		for (auto& item : doc["customModes"].GetArray()) {
			if (s_customModes.size() >= MAX_CUSTOM_MODES) {
				break;
			}
			if (!item.IsObject() || !item.HasMember("name") || !item["name"].IsString()
				|| !item.HasMember("code") || !item["code"].IsString()) {
				continue;
			}

			std::string name = TrimCustomName(std::string(item["name"].GetString(), item["name"].GetStringLength()));
			if (name.empty()) {
				continue;
			}

			const std::string normalized = NormalizeCustomName(name);
			bool duplicate = false;
			for (const SavedCustomMode& existing : s_customModes) {
				if (NormalizeCustomName(existing.name) == normalized) {
					duplicate = true;
					break;
				}
			}
			if (duplicate) {
				continue;
			}

			const std::string raw(item["code"].GetString(), item["code"].GetStringLength());
			DecodeResult result = CrimsonGameModeCodes::Decode(raw);
			if (!result.ok) {
				Log("CrimsonGameModes: invalid custom mode code for %s", name.c_str());
				continue;
			}

			CrimsonConfigGameplay canonicalConfig = result.config;
			AdjustDerivedMobilityForConfig(canonicalConfig);
			const std::string code = CrimsonGameModeCodes::Encode(canonicalConfig, result.actorEnable);
			s_customModes.push_back({ name, code });
		}
	}

	s_currentCode = CrimsonGameModeCodes::Encode(activeCrimsonGameplay);
}

bool SaveCustomModeFromResult(const std::string& name, const CrimsonGameModeCodes::DecodeResult& result, std::string* error) {
	if (!result.ok) {
		if (error) *error = "Invalid mode code.";
		return false;
	}
	if (s_customModes.size() >= MAX_CUSTOM_MODES) {
		if (error) *error = "All 10 custom mode slots are full.";
		return false;
	}

	std::string cleanName;
	if (!ValidateCustomName(name, -1, cleanName, error)) {
		return false;
	}

	CrimsonConfigGameplay canonicalConfig = result.config;
	AdjustDerivedMobilityForConfig(canonicalConfig);
	std::string code = CrimsonGameModeCodes::Encode(canonicalConfig, result.actorEnable);
	if (code.empty()) {
		if (error) *error = "Invalid mode code.";
		return false;
	}

	s_customModes.push_back({ cleanName, code });
	if (!SaveGameModesFile()) {
		s_customModes.pop_back();
		SetSaveGameModesError(error);
		return false;
	}
	return true;
}

bool SaveCurrentAsCustomMode(const std::string& name, std::string* error) {
	if (s_customModes.size() >= MAX_CUSTOM_MODES) {
		if (error) *error = "All 10 custom mode slots are full.";
		return false;
	}

	std::string cleanName;
	if (!ValidateCustomName(name, -1, cleanName, error)) {
		return false;
	}

	CrimsonConfigGameplay canonicalConfig = activeCrimsonGameplay;
	AdjustDerivedMobilityForConfig(canonicalConfig);
	const std::string code = CrimsonGameModeCodes::Encode(canonicalConfig);
	if (code.empty()) {
		if (error) *error = "Invalid mode code.";
		return false;
	}

	const std::string previousCurrentCode = s_currentCode;
	const int previousActiveCustomSlot = s_activeCustomSlot;
	s_customModes.push_back({ cleanName, code });
	s_currentCode = code;
	if (activeCrimsonGameplay.GameMode.preset == GAMEMODEPRESETS::CUSTOM) {
		s_activeCustomSlot = static_cast<int>(s_customModes.size() - 1);
	}
	if (!SaveGameModesFile()) {
		s_customModes.pop_back();
		s_currentCode = previousCurrentCode;
		s_activeCustomSlot = previousActiveCustomSlot;
		SetSaveGameModesError(error);
		return false;
	}
	return true;
}

bool RenameCustomMode(int slot, const std::string& name, std::string* error) {
	if (slot < 0 || slot >= static_cast<int>(s_customModes.size())) {
		if (error) *error = "Invalid custom mode.";
		return false;
	}

	std::string cleanName;
	if (!ValidateCustomName(name, slot, cleanName, error)) {
		return false;
	}

	const std::string previousName = s_customModes[slot].name;
	s_customModes[slot].name = cleanName;
	if (!SaveGameModesFile()) {
		s_customModes[slot].name = previousName;
		SetSaveGameModesError(error);
		return false;
	}
	return true;
}

bool OverwriteCustomMode(int slot, std::string* error) {
	if (slot < 0 || slot >= static_cast<int>(s_customModes.size())) {
		if (error) *error = "Invalid custom mode.";
		return false;
	}

	CrimsonConfigGameplay canonicalConfig = activeCrimsonGameplay;
	AdjustDerivedMobilityForConfig(canonicalConfig);
	const std::string code = CrimsonGameModeCodes::Encode(canonicalConfig);
	if (code.empty()) {
		if (error) *error = "Invalid mode code.";
		return false;
	}

	const std::string previousCode = s_customModes[slot].code;
	const std::string previousCurrentCode = s_currentCode;
	const int previousActiveCustomSlot = s_activeCustomSlot;
	s_customModes[slot].code = code;
	s_currentCode = code;
	if (activeCrimsonGameplay.GameMode.preset == GAMEMODEPRESETS::CUSTOM) {
		s_activeCustomSlot = slot;
	}
	if (!SaveGameModesFile()) {
		s_customModes[slot].code = previousCode;
		s_currentCode = previousCurrentCode;
		s_activeCustomSlot = previousActiveCustomSlot;
		SetSaveGameModesError(error);
		return false;
	}
	return true;
}

bool DeleteCustomMode(int slot, std::string* error) {
	if (slot < 0 || slot >= static_cast<int>(s_customModes.size())) {
		if (error) *error = "Invalid custom mode.";
		return false;
	}

	const SavedCustomMode previousEntry = s_customModes[slot];
	const int previousActiveCustomSlot = s_activeCustomSlot;
	s_customModes.erase(s_customModes.begin() + slot);
	if (s_activeCustomSlot == slot) {
		s_activeCustomSlot = -1;
	} else if (s_activeCustomSlot > slot) {
		--s_activeCustomSlot;
	}

	if (!SaveGameModesFile()) {
		s_customModes.insert(s_customModes.begin() + slot, previousEntry);
		s_activeCustomSlot = previousActiveCustomSlot;
		SetSaveGameModesError(error);
		return false;
	}
	return true;
}

bool ConfigsMatch(const CrimsonConfigGameplay& config1, const CrimsonConfigGameplay& config2) {
	// Compare both Gameplay and Cheats structures fully
	// Note: We're excluding GameMode.preset itself from comparison as it's what we're determining
	bool gameplayMatch = CompareStructs(config1.Gameplay, config2.Gameplay);
	bool cheatsMatch = CompareStructs(config1.Cheats, config2.Cheats);


	return gameplayMatch && cheatsMatch;
}

bool ConfigsMatchMasked(const CrimsonConfigGameplay& config1, const CrimsonConfigGameplay& config2, const CrimsonConfigGameplayMask& mask) {
	return CompareStructsMasked(config1, config2, mask);
}

CrimsonConfigGameplay CreateVanillaPreset() {
	CrimsonConfigGameplay preset{};

	// Values matching expected vanilla behavior
	auto& general = preset.Gameplay.General;
	general.inertia = false;
	general.sprint = false;
	general.multiplayerDamageScaling = false;
	general.extramoves = false;
	general.freeformSoftLock = false;
	general.bufferlessReversals = false;
	general.reversalWindow = false;
	general.dmc4LockOnDirection = false;
	general.holdToCrazyCombo = false;
	general.disableHeightRestriction = false;
	general.improvedBufferedReversals = false;
	general.increasedJCSpheres = false;
	general.disableJCRestriction = false;
	general.fasterTurnRate = false;
	general.vanillaWeaponSwitchDelay = CrimsonConfigGameplay::Gameplay::General::VANILLA_WEAPON_SWITCH_DELAY;
	general.consecutiveDirectionalMoves = CONSECUTIVEDIRECTIONALMOVES::OFF;

	// Dante section
	auto& dante = preset.Gameplay.Dante;
	dante.improvedCancels = false;
	dante.bulletStop = false;
	dante.rainstormLift = false;
	dante.infiniteRainstorm = false;
	dante.foursomeTime = false;
	dante.aerialMovesTweaks = false;
	dante.downertiaD = false;
	dante.driveRework = false;
	dante.disableAirSlashKnockback = false;
	dante.airStinger = false;
	dante.airRevolver = false;
	dante.airTornado = false;
	dante.airRisingDragonLaunch = false;
	dante.airAgniRudraWhirlwind = false;
	dante.dmc4Mobility = false;
	dante.dTInfusedRoyalguard = false;
	dante.airHikeCoreAbility = false;
	dante.altNevanVortex = false;
	dante.artemisRework = false;
	dante.artemisFixCloseRange = false;
	dante.groundTrick = false;
	dante.swapDancePierceInputs = false;
	dante.swapArtemisMultiLockNormalShot = false;
	dante.swapHammerVocalnoInputs = false;
	dante.chargedShotgunLaunches = false;
	dante.freeGunCharge = false;
	dante.doppelgangerSplitSync = false;
	dante.advDoppelganger = false;
	dante.quickGrapple = false;

	// Vergil section
	auto& vergil = preset.Gameplay.Vergil;
	vergil.darkslayerTrickCancels = false;
	vergil.fasterDTRapidSlash = false;
	vergil.roundTripTweaks = false;
	vergil.airStinger = false;
	vergil.mirageTrigger = false;
	vergil.trickUpNoLockOn = false;
	vergil.downertia = false;
	vergil.airRisingSun = false;
	vergil.airLunarPhase = false;
	vergil.judgementCutRework = false;
	vergil.noAirLunarPhaseLift = false;
	vergil.swordFormationsShortcut = false;
	vergil.stormSwordsDownedEnemyFix = false;
	vergil.damageNerf = false;


	// Cheats: disabled
	preset.Cheats = defaultCrimsonGameplay.Cheats;

	// Game mode preset marker
	preset.GameMode.preset = GAMEMODEPRESETS::VANILLA;

	return preset;
}

CrimsonConfigGameplay CreateStyleSwitcherPreset() {
	CrimsonConfigGameplay preset{};

	auto& general = preset.Gameplay.General;
	general.inertia = false;
	general.sprint = true;
	general.extramoves = false;
	general.freeformSoftLock = true;
	general.holdToCrazyCombo = true;
	general.dmc4LockOnDirection = true;
	general.increasedJCSpheres = false;
	general.disableJCRestriction = true;
	general.disableHeightRestriction = true;
	general.fasterTurnRate = true;
	general.consecutiveDirectionalMoves = CONSECUTIVEDIRECTIONALMOVES::ALTERNATING;

	// Dante section
	auto& dante = preset.Gameplay.Dante;
	dante.improvedCancels = true;
	dante.bulletStop = true;
	dante.rainstormLift = false;
	dante.infiniteRainstorm = true;
	dante.foursomeTime = true;
	dante.aerialMovesTweaks = false;
	dante.downertiaD = false;
	dante.driveRework = false;
	dante.disableAirSlashKnockback = false;
	dante.airStinger = false;
	dante.airRevolver = true;
	dante.airTornado = true;
	dante.airRisingDragonLaunch = false;
	dante.airAgniRudraWhirlwind = false;
	dante.ecstasyAirTaunt = false;
	dante.dmc4Mobility = false;
	dante.dTInfusedRoyalguard = false;
	dante.airHikeCoreAbility = true;
	dante.altNevanVortex = true;
	dante.artemisRework = true;
	dante.artemisFixCloseRange = true;
	dante.groundTrick = false;
	//dante.swapDancePierceInputs = false;
	dante.chargedShotgunLaunches = false;
	dante.freeGunCharge = true;
	dante.doppelgangerSplitSync = false;
	dante.advDoppelganger = false;
	dante.quickGrapple = false;

	// Vergil section
	auto& vergil = preset.Gameplay.Vergil;
	vergil.darkslayerTrickCancels = true;
	vergil.fasterDTRapidSlash = false;
	vergil.roundTripTweaks = true;
	vergil.airStinger = true;
	vergil.airRisingSun = true;
	vergil.airLunarPhase = true;
	vergil.judgementCutRework = false;
	vergil.yamatoRisingStar = false;
	vergil.yamatoHighTime = false;
	vergil.airTauntShootingStar = false;
	vergil.mirageTrigger = false;
	vergil.noAirLunarPhaseLift = false;
	vergil.swordFormationsShortcut = false;
	vergil.stormSwordsDownedEnemyFix = false;
	vergil.damageNerf = false;

	// Cheats section
	preset.Cheats.General = defaultCrimsonGameplay.Cheats.General;
	preset.Cheats.Damage = defaultCrimsonGameplay.Cheats.Damage;
	preset.Cheats.Training = defaultCrimsonGameplay.Cheats.Training;
	auto& cheatsVergil = preset.Cheats.Vergil;
	cheatsVergil.airRisingSunCount[0] = defaultCrimsonGameplay.Cheats.Vergil.airRisingSunCount[0];
	cheatsVergil.airRisingSunCount[1] = defaultCrimsonGameplay.Cheats.Vergil.airRisingSunCount[1];
	cheatsVergil.judgementCutCount[0] = defaultCrimsonGameplay.Cheats.Vergil.judgementCutCount[0];
	cheatsVergil.judgementCutCount[1] = defaultCrimsonGameplay.Cheats.Vergil.judgementCutCount[1];
	cheatsVergil.quicksilverStyle = defaultCrimsonGameplay.Cheats.Vergil.quicksilverStyle;
	cheatsVergil.infiniteRoundTrip = defaultCrimsonGameplay.Cheats.Vergil.infiniteRoundTrip;
	preset.Cheats.Misc = defaultCrimsonGameplay.Cheats.Misc;
	preset.Cheats.Speed = defaultCrimsonGameplay.Cheats.Speed;
	preset.Cheats.Dante = defaultCrimsonGameplay.Cheats.Dante;
	preset.Cheats.Mobility = defaultCrimsonGameplay.Cheats.Mobility;

	// Game mode preset marker
	preset.GameMode.preset = GAMEMODEPRESETS::STYLE_SWITCHER;

	return preset;
}

CrimsonConfigGameplay CreateCrimsonPreset() {
	CrimsonConfigGameplay preset{};

	auto& general = preset.Gameplay.General;
	general.inertia = true;
	general.sprint = true;
	general.extramoves = true;
	general.freeformSoftLock = true;
	//general.bufferlessReversals = false
	general.dmc4LockOnDirection = true;
	general.holdToCrazyCombo = true;
	general.crazyComboMashRequirement = 3;
	general.disableHeightRestriction = true;
	general.improvedBufferedReversals = true;
	general.increasedJCSpheres = true;
	general.disableJCRestriction = true;
	general.fasterTurnRate = true;
	general.consecutiveDirectionalMoves = CONSECUTIVEDIRECTIONALMOVES::FULL;

	// Dante section
	auto& dante = preset.Gameplay.Dante;
	dante.improvedCancels = true;
	dante.bulletStop = true;
	dante.rainstormLift = true;
	dante.infiniteRainstorm = true;
	dante.foursomeTime = true;
	dante.aerialMovesTweaks = true;
	dante.downertiaD = false;
	dante.driveRework = true;
	dante.disableAirSlashKnockback = true;
	dante.airStinger = true;
	dante.airRevolver = true;
	dante.airTornado = true;
	dante.airRisingDragonLaunch = true;
	dante.airAgniRudraWhirlwind = true;
	dante.ecstasyAirTaunt = true;
	dante.dmc4Mobility = true;
	dante.dTInfusedRoyalguard = true;
	dante.airHikeCoreAbility = true;
	dante.altNevanVortex = true;
	dante.artemisRework = true;
	dante.artemisFixCloseRange = true;
	dante.groundTrick = true;
	dante.swapDancePierceInputs = true;
	dante.advDoppelganger = true;
	dante.freeGunCharge = true;

	// Vergil section
	auto& vergil = preset.Gameplay.Vergil;
	vergil.darkslayerTrickCancels = true;
	vergil.fasterDTRapidSlash = true;
	vergil.roundTripTweaks = true;
	vergil.airStinger = true;
	vergil.airRisingSun = true;
	vergil.airLunarPhase = true;
	vergil.judgementCutRework = true;
	vergil.yamatoRisingStar = true;
	vergil.yamatoHighTime = true;
	vergil.airTauntShootingStar = true;
	vergil.mirageTrigger = true;
	vergil.noAirLunarPhaseLift = true;
	vergil.swordFormationsShortcut = true;
	vergil.stormSwordsDownedEnemyFix = true;
	vergil.damageNerf = true;

	preset.Cheats.General = defaultCrimsonGameplay.Cheats.General;
	preset.Cheats.Damage = defaultCrimsonGameplay.Cheats.Damage;
	preset.Cheats.Training = defaultCrimsonGameplay.Cheats.Training;
	auto& cheatsVergil = preset.Cheats.Vergil;
	cheatsVergil.airRisingSunCount[0] = defaultCrimsonGameplay.Cheats.Vergil.airRisingSunCount[0];
	cheatsVergil.airRisingSunCount[1] = defaultCrimsonGameplay.Cheats.Vergil.airRisingSunCount[1];
	cheatsVergil.judgementCutCount[0] = defaultCrimsonGameplay.Cheats.Vergil.judgementCutCount[0];
	cheatsVergil.judgementCutCount[1] = defaultCrimsonGameplay.Cheats.Vergil.judgementCutCount[1];
	cheatsVergil.quicksilverStyle = defaultCrimsonGameplay.Cheats.Vergil.quicksilverStyle;
	cheatsVergil.infiniteRoundTrip = defaultCrimsonGameplay.Cheats.Vergil.infiniteRoundTrip;
	preset.Cheats.Misc = defaultCrimsonGameplay.Cheats.Misc;
	preset.Cheats.Speed = defaultCrimsonGameplay.Cheats.Speed;
	preset.Cheats.Dante = defaultCrimsonGameplay.Cheats.Dante;
	auto& mobility = preset.Cheats.Mobility;
	mobility.airHikeCount[0] = 1;  mobility.airHikeCount[1] = 2;
	mobility.kickJumpCount[0] = 1; mobility.kickJumpCount[1] = 1;
	mobility.wallHikeCount[0] = 1; mobility.wallHikeCount[1] = 2;
	mobility.dashCount[0] = 3;     mobility.dashCount[1] = 3;
	mobility.skyStarCount[0] = 1;  mobility.skyStarCount[1] = 2;
	mobility.danteAirTrickCount[0] = 1;  mobility.danteAirTrickCount[1] = 2;
	mobility.vergilAirTrickCount[0] = 1; mobility.vergilAirTrickCount[1] = 1;
	mobility.trickUpCount[0] = 1;  mobility.trickUpCount[1] = 1;
	mobility.trickDownCount[0] = 1; mobility.trickDownCount[1] = 1;
	auto& judgementCutCount = preset.Cheats.Vergil.judgementCutCount;
	judgementCutCount[0] = 2;
	judgementCutCount[1] = 3;

	// Game mode preset marker
	preset.GameMode.preset = GAMEMODEPRESETS::CRIMSON;

	return preset;
}

static const CrimsonConfigGameplay VANILLA_PRESET = CreateVanillaPreset();
static const CrimsonConfigGameplay STYLE_SWITCHER_PRESET = CreateStyleSwitcherPreset();
static const CrimsonConfigGameplay CRIMSON_PRESET = CreateCrimsonPreset();

// Mask for Vanilla preset: all fields checked except these (set to false)
const CrimsonConfigGameplayMask VANILLA_MASK = [] {
	CrimsonConfigGameplayMask mask{};
	// Example: these fields are optional for Vanilla
	mask.Gameplay.General.holdToShoot = false;
	mask.Gameplay.General.multiplayerDamageScaling = false;
	mask.Gameplay.Dante.artemisFixCloseRange = false;

	mask.Gameplay.ExtraDifficulty.ldkMode = false;
	mask.Gameplay.ExtraDifficulty.mustStyleMode = false;
	mask.Gameplay.ExtraDifficulty.enemyDTMode = false;
	mask.Gameplay.ExtraDifficulty.betterArkham2 = false;
	mask.Gameplay.ExtraDifficulty.forceDifficultyMode = false;

	mask.Gameplay.Vergil.trickUpNoLockOn = false;

	mask.Cheats.Training.infiniteHP = false;
	mask.Cheats.Training.infiniteDT = false;
	mask.Cheats.Training.disableRegularEnemyAttacks = false;
	mask.Cheats.Training.disableTimers = false;
	mask.Cheats.Training.infiniteBossLadyBullets = false;
	mask.Cheats.Training.disableSoulEaterInvis = false;
	mask.Cheats.General.customDamage = false;
	mask.Cheats.Damage.playerReceivedDmgMult = false;
	mask.Cheats.Damage.enemyReceivedDmgMult = false;
	mask.Cheats.General.customSpeed = false;
	mask.Cheats.Speed.defaultGame = false;
	mask.Cheats.Speed.turboGame = false;
	mask.Cheats.Speed.enemy = false;
	mask.Cheats.Speed.human = false;
	mask.Cheats.Speed.dTDante = false;
	mask.Cheats.Speed.dTVergil = false;
	mask.Cheats.Speed.quicksilverPlayer = false;
	mask.Cheats.Speed.quicksilverEnemy = false;
	mask.Cheats.General.customMobility = false;
	mask.Cheats.Mobility.airHikeCount = false;
	mask.Cheats.Mobility.kickJumpCount = false;
	mask.Cheats.Mobility.wallHikeCount = false;
	mask.Cheats.Mobility.dashCount = false;
	mask.Cheats.Mobility.skyStarCount = false;
	mask.Cheats.Mobility.danteAirTrickCount = false;
	mask.Cheats.Mobility.vergilAirTrickCount = false;
	mask.Cheats.Mobility.trickUpCount = false;
	mask.Cheats.Mobility.trickDownCount = false;
	mask.Debug.debugTools = false;
	mask.Debug.showHitboxes = false;
	mask.Debug.showAttackHitboxes = false;
	mask.Debug.showHurtHitboxes = false;
	mask.Cheats.General.enemySpawnerTool = false;
	mask.Cheats.General.teleporterTool = false;

	mask.GameMode.preset = false; // Ignore preset field in matching!
	return mask;
	}();

// Mask for Style Switcher preset: all fields checked except these
const CrimsonConfigGameplayMask STYLE_SWITCHER_MASK = [] {
	CrimsonConfigGameplayMask mask{};
	mask.Gameplay.General.holdToCrazyCombo = false;
	mask.Gameplay.General.holdToShoot = false;
	mask.Gameplay.General.crazyComboMashRequirement = false;
	mask.Gameplay.General.bufferlessReversals = false;
	mask.Gameplay.General.reversalWindow = false;
	mask.Gameplay.General.dmc4LockOnDirection = false;
	mask.Gameplay.General.fasterTurnRate = false;
	mask.Gameplay.General.vanillaWeaponSwitchDelay = false;
	mask.Gameplay.General.consecutiveDirectionalMoves = false;
	mask.Gameplay.Dante.swapArtemisMultiLockNormalShot = false;
	mask.Gameplay.Dante.artemisFixCloseRange = false;
	mask.Gameplay.Dante.swapDancePierceInputs = false;
	mask.Gameplay.Dante.swapHammerVocalnoInputs = false;
	mask.Gameplay.Dante.advDoppelganger = false;
	
	mask.Gameplay.Vergil.trickUpNoLockOn = false;
	mask.Gameplay.Vergil.swordFormationsShortcut = false;
	mask.Gameplay.Vergil.stormSwordsDownedEnemyFix = false;

	mask.Gameplay.ExtraDifficulty.ldkMode = false;
	mask.Gameplay.ExtraDifficulty.mustStyleMode = false;
	mask.Gameplay.ExtraDifficulty.enemyDTMode = false;
	mask.Gameplay.ExtraDifficulty.betterArkham2 = false;
	mask.Gameplay.ExtraDifficulty.forceDifficultyMode = false;

	mask.Cheats.Vergil.chronoSwords = false;
	mask.Cheats.Training.infiniteHP = false;
	mask.Cheats.Training.infiniteDT = false;
	mask.Cheats.Training.disableRegularEnemyAttacks = false;
	mask.Cheats.Training.disableTimers = false;
	mask.Cheats.Training.infiniteBossLadyBullets = false;
	mask.Cheats.Training.disableSoulEaterInvis = false;
	mask.Cheats.General.customDamage = false;
	mask.Cheats.Damage.playerReceivedDmgMult = false;
	mask.Cheats.Damage.enemyReceivedDmgMult = false;
	mask.Cheats.General.customSpeed = false;
	mask.Cheats.Speed.defaultGame = false;
	mask.Cheats.Speed.turboGame = false;
	mask.Cheats.Speed.enemy = false;
	mask.Cheats.Speed.human = false;
	mask.Cheats.Speed.dTDante = false;
	mask.Cheats.Speed.dTVergil = false;
	mask.Cheats.Speed.quicksilverPlayer = false;
	mask.Cheats.Speed.quicksilverEnemy = false;
	mask.Cheats.General.customMobility = false;
	mask.Cheats.Mobility.airHikeCount = false;
	mask.Cheats.Mobility.kickJumpCount = false;
	mask.Cheats.Mobility.wallHikeCount = false;
	mask.Cheats.Mobility.dashCount = false;
	mask.Cheats.Mobility.skyStarCount = false;
	mask.Cheats.Mobility.danteAirTrickCount = false;
	mask.Cheats.Mobility.vergilAirTrickCount = false;
	mask.Cheats.Mobility.trickUpCount = false;
	mask.Cheats.Mobility.trickDownCount = false;
	mask.Debug.debugTools = false;
	mask.Debug.showHitboxes = false;
	mask.Debug.showAttackHitboxes = false;
	mask.Debug.showHurtHitboxes = false;
	mask.Cheats.General.enemySpawnerTool = false;
	mask.Cheats.General.teleporterTool = false;

	mask.GameMode.preset = false; // Ignore preset field in matching!
	return mask;
	}();

// Mask for Crimson preset: all fields checked except these
const CrimsonConfigGameplayMask CRIMSON_MASK = [] {
	CrimsonConfigGameplayMask mask{};
	mask.Gameplay.General.holdToShoot = false;
	mask.Gameplay.General.crazyComboMashRequirement = false;
	mask.Gameplay.General.dmc4LockOnDirection = false;
	mask.Gameplay.General.bufferlessReversals = false;
	mask.Gameplay.General.reversalWindow = false;
	mask.Gameplay.General.fasterTurnRate = false;
	mask.Gameplay.General.vanillaWeaponSwitchDelay = false;
	mask.Gameplay.Dante.swapArtemisMultiLockNormalShot = false;
	mask.Gameplay.Dante.swapDancePierceInputs = false;
	mask.Gameplay.Dante.swapHammerVocalnoInputs = false;

	mask.Gameplay.Dante.downertiaD = false; // This should be optional
	mask.Gameplay.Dante.airRevolver = false;
	mask.Gameplay.Dante.airTornado = false;
	mask.Gameplay.Dante.airRisingDragonLaunch = false;
	mask.Gameplay.Dante.airAgniRudraWhirlwind = false;
	mask.Gameplay.Dante.ecstasyAirTaunt = false;
	mask.Gameplay.Dante.airStinger = false;
	mask.Gameplay.Vergil.airLunarPhase = false;
	mask.Gameplay.Vergil.airRisingSun = false;
	mask.Gameplay.Vergil.airStinger = false;
	mask.Gameplay.Vergil.yamatoRisingStar = false;
	mask.Gameplay.Vergil.yamatoHighTime = false;
	mask.Gameplay.Vergil.airTauntShootingStar = false;
	mask.Gameplay.Vergil.downertia = false;
	mask.Gameplay.Vergil.trickUpNoLockOn = false;
	mask.Gameplay.Vergil.swordFormationsShortcut = false;

	mask.Gameplay.ExtraDifficulty.ldkMode = false;
	mask.Gameplay.ExtraDifficulty.mustStyleMode = false;
	mask.Gameplay.ExtraDifficulty.enemyDTMode = false;
	mask.Gameplay.ExtraDifficulty.betterArkham2 = false;
	mask.Gameplay.ExtraDifficulty.forceDifficultyMode = false;

	mask.Cheats.Vergil.quicksilverStyle = false;
	mask.Cheats.Vergil.chronoSwords = false;
	mask.Cheats.Training.infiniteHP = false;
	mask.Cheats.Training.infiniteDT = false;
	mask.Cheats.Training.disableRegularEnemyAttacks = false;
	mask.Cheats.Training.disableTimers = false;
	mask.Cheats.Training.infiniteBossLadyBullets = false;
	mask.Cheats.Training.disableSoulEaterInvis = false;
	mask.Cheats.General.customDamage = false;
	mask.Cheats.Damage.playerReceivedDmgMult = false;
	mask.Cheats.Damage.enemyReceivedDmgMult = false;
	mask.Cheats.General.customSpeed = false;
	mask.Cheats.Speed.defaultGame = false;
	mask.Cheats.Speed.turboGame = false;
	mask.Cheats.Speed.enemy = false;
	mask.Cheats.Speed.human = false;
	mask.Cheats.Speed.dTDante = false;
	mask.Cheats.Speed.dTVergil = false;
	mask.Cheats.Speed.quicksilverPlayer = false;
	mask.Cheats.Speed.quicksilverEnemy = false;
	mask.Cheats.General.customMobility = false;
	mask.Cheats.Mobility.airHikeCount = false;
	mask.Cheats.Mobility.kickJumpCount = false;
	mask.Cheats.Mobility.wallHikeCount = false;
	mask.Cheats.Mobility.dashCount = false;
	mask.Cheats.Mobility.skyStarCount = false;
	mask.Cheats.Mobility.danteAirTrickCount = false;
	mask.Cheats.Mobility.vergilAirTrickCount = false;
	mask.Cheats.Mobility.trickUpCount = false;
	mask.Cheats.Mobility.trickDownCount = false;
	mask.Debug.debugTools = false;
	mask.Debug.showHitboxes = false;
	mask.Debug.showAttackHitboxes = false;
	mask.Debug.showHurtHitboxes = false;
	mask.Cheats.General.enemySpawnerTool = false;
	mask.Cheats.General.teleporterTool = false;

	
	mask.GameMode.preset = false; // Ignore preset field in matching!
	return mask;
	}();

const CrimsonConfigGameplay& GetCurrentPreset(uint8 mode) {
	switch (mode) {
	case GAMEMODEPRESETS::VANILLA:
	{
		static const CrimsonConfigGameplay vanilla = VANILLA_PRESET;
		return vanilla;
	}
	case GAMEMODEPRESETS::STYLE_SWITCHER:
	{
		static const CrimsonConfigGameplay styleSwitcher = STYLE_SWITCHER_PRESET;
		return styleSwitcher;
	}
	case GAMEMODEPRESETS::CRIMSON:
	{
		static const CrimsonConfigGameplay crimson = CRIMSON_PRESET;
		return crimson;
	}
	default:
	{
		static const CrimsonConfigGameplay fallback{};
		return fallback;
	}
	}
}

static const CrimsonConfigGameplayMask& GetMaskForMode(uint8 mode) {
	switch (mode) {
	case GAMEMODEPRESETS::VANILLA:
		return VANILLA_MASK;
	case GAMEMODEPRESETS::STYLE_SWITCHER:
		return STYLE_SWITCHER_MASK;
	case GAMEMODEPRESETS::CRIMSON:
		return CRIMSON_MASK;
	default:
		return VANILLA_MASK;
	}
}

static void ApplyMainPresetFully(uint8 mode) {
	switch (mode) {
	case GAMEMODEPRESETS::VANILLA:
		AssignMembersPreset(activeCrimsonGameplay, VANILLA_PRESET, VANILLA_MASK);
		AssignMembersPreset(queuedCrimsonGameplay, VANILLA_PRESET, VANILLA_MASK);
		activeCrimsonGameplayMask = VANILLA_MASK;
		queuedConfig.Actor.enable = false;
		break;
	case GAMEMODEPRESETS::STYLE_SWITCHER:
		AssignMembersPreset(activeCrimsonGameplay, STYLE_SWITCHER_PRESET, STYLE_SWITCHER_MASK);
		AssignMembersPreset(queuedCrimsonGameplay, STYLE_SWITCHER_PRESET, STYLE_SWITCHER_MASK);
		activeCrimsonGameplayMask = STYLE_SWITCHER_MASK;
		queuedConfig.Actor.enable = true;
		break;
	case GAMEMODEPRESETS::CRIMSON:
		AssignMembersPreset(activeCrimsonGameplay, CRIMSON_PRESET, CRIMSON_MASK);
		AssignMembersPreset(queuedCrimsonGameplay, CRIMSON_PRESET, CRIMSON_MASK);
		activeCrimsonGameplayMask = CRIMSON_MASK;
		queuedConfig.Actor.enable = true;
		break;
	default:
		break;
	}
}

void UpdateCheatsPostPreset() {

	Actor::Toggle(activeConfig.Actor.enable);
	ToggleBossLadyFixes(activeConfig.enableBossLadyFixes);
	ToggleBossVergilFixes(activeConfig.enableBossVergilFixes);
	//ToggleDergil(activeConfig.dergil);
	Camera::ToggleInvertX(activeCrimsonConfig.Camera.invertX);
	Camera::ToggleDisableBossCamera(activeCrimsonConfig.Camera.disableBossCamera);
	//ToggleNoDevilForm(activeConfig.noDevilForm);

	UpdateCrazyComboLevelMultiplier();

	ToggleAirHikeCoreAbility(activeCrimsonGameplay.Gameplay.Dante.airHikeCoreAbility);
	CrimsonPatches::ToggleRoyalguardForceJustFrameRelease(activeCrimsonGameplay.Cheats.Dante.forceRoyalRelease);
	CrimsonPatches::DisableAirSlashKnockback(activeCrimsonGameplay.Gameplay.Dante.disableAirSlashKnockback);
	CrimsonPatches::ToggleDisableSoulEaterInvis(activeCrimsonGameplay.Cheats.Training.disableSoulEaterInvis);
	ToggleRebellionInfiniteSwordPierce(activeCrimsonGameplay.Cheats.Dante.infiniteSwordPierce);
	ToggleYamatoForceEdgeInfiniteRoundTrip(activeCrimsonGameplay.Cheats.Vergil.infiniteRoundTrip);
	ToggleEbonyIvoryFoursomeTime(activeCrimsonGameplay.Gameplay.Dante.foursomeTime);
	ToggleEbonyIvoryInfiniteRainStorm(activeCrimsonGameplay.Gameplay.Dante.infiniteRainstorm);
	ToggleArtemisSwapNormalShotAndMultiLock(activeCrimsonGameplay.Gameplay.Dante.swapArtemisMultiLockNormalShot);
	CrimsonDetours::ToggleArtemisInstantFullCharge(activeCrimsonGameplay.Gameplay.Dante.artemisRework);
	CrimsonPatches::ReduceArtemisProjectileDamage(activeCrimsonGameplay.Gameplay.Dante.artemisRework);
	CrimsonDetours::ToggleArtemisFixCloseRange(activeCrimsonGameplay.Gameplay.Dante.artemisFixCloseRange);
	ToggleChronoSwords(activeCrimsonGameplay.Cheats.Vergil.chronoSwords);
	UI::g_UIContext.SelectedGameMode = (UI::UIContext::GameModes)activeCrimsonGameplay.GameMode.preset;
	if (!s_skipMaskedPresetSync) {
		CrimsonGameModes::SetGameModeMasked(activeCrimsonGameplay.GameMode.preset);
	}
	CrimsonGameplay::AdjustDMC4MobilitySettings();
	//Arcade::Toggle(activeConfig.Arcade.enable);

	if (!activeCrimsonGameplay.Cheats.General.enemySpawnerTool) {
		activeConfig.enemyAutoSpawn = false;
		queuedConfig.enemyAutoSpawn = false;
	}



	//ToggleSkipIntro(activeConfig.skipIntro);
	//ToggleSkipCutscenes(activeConfig.skipCutscenes);

	//ToggleHideMainHUD(activeCrimsonConfig.HudOptions.hideMainHUD);


	CrimsonPatches::ToggleHideLockOn(activeCrimsonConfig.HudOptions.hideLockOn);
	CrimsonDetours::ToggleHideStyleRankHUD(activeCrimsonConfig.HudOptions.hideStyleMeter);

	//ToggleHideBossHUD(false);
	//ToggleHideBossHUD(activeCrimsonConfig.HudOptions.hideBossHUD);

	//ToggleForceVisibleHUD(false);
	//ToggleForceVisibleHUD(activeCrimsonConfig.HudOptions.forceVisibleHUD);

	//Scene::Toggle(false);
	//Scene::Toggle(true);

	//Speed::Toggle(false);
	//Speed::Toggle(true);


	ToggleInfiniteHitPoints(activeCrimsonGameplay.Cheats.Training.infiniteHP);
	ToggleInfiniteMagicPoints(activeCrimsonGameplay.Cheats.Training.infiniteDT);
	CrimsonPatches::DisableRegularEnemyAttacks(activeCrimsonGameplay.Cheats.Training.disableRegularEnemyAttacks);
	ToggleDisableTimer(activeCrimsonGameplay.Cheats.Training.disableTimers);
	ToggleInfiniteBullets(activeCrimsonGameplay.Cheats.Training.infiniteBossLadyBullets);


	// Why are we calling these with false first???? - Answer: See Line 119
	//ToggleForceWindowFocus(activeConfig.forceWindowFocus);

	ToggleDisablePlayerActorIdleTimer(false);
	ToggleDisablePlayerActorIdleTimer(activeConfig.disablePlayerActorIdleTimer);

	ToggleRebellionInfiniteShredder(false);
	ToggleRebellionInfiniteShredder(activeCrimsonGameplay.Cheats.Dante.infiniteShredder);

	if (activeConfig.Actor.enable) {
		CrimsonDetours::ToggleHoldToCrazyCombo(activeCrimsonGameplay.Gameplay.General.holdToCrazyCombo);
	}
	else {
		CrimsonDetours::ToggleHoldToCrazyCombo(false);
	}

	CrimsonPatches::HoldToAutoFire(activeCrimsonGameplay.Gameplay.General.holdToShoot);
	CrimsonDetours::ToggleClassicHUDPositionings(!activeCrimsonConfig.CrimsonHudAddons.positionings);
	CrimsonDetours::ToggleStyleRankHudNoFadeout(activeCrimsonConfig.HudOptions.disableStyleRankHudFadeout);
	CrimsonDetours::ToggleDMC4LockOnDirection(activeCrimsonGameplay.Gameplay.General.dmc4LockOnDirection);

	CrimsonPatches::ToggleIncreasedEnemyJuggleTime(activeCrimsonGameplay.Cheats.Training.increasedEnemyJuggleTime);
	//CrimsonPatches::SetEnemyDTMode(activeCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode);
}

void ResetGameModeOptions(uint8 mode) {
	if (!IsMainMode(mode)) {
		return;
	}

	s_memory[mode].clear();

	if (activeCrimsonGameplay.GameMode.preset == mode) {
		ApplyMainPresetFully(mode);
		activeCrimsonGameplay.GameMode.preset = mode;
		queuedCrimsonGameplay.GameMode.preset = mode;
		UpdateCheatsPostPreset();
		RefreshCurrentCode();
		s_activeCustomSlot = -1;
	}

	SaveGameModesFile();
}

bool ApplyDecodedGameMode(const CrimsonGameModeCodes::DecodeResult& result) {
	if (!result.ok) {
		return false;
	}

	if (CaptureCurrentMainModeMemory()) {
		SaveGameModesFile();
	}

	std::memcpy(&activeCrimsonGameplay, &result.config, sizeof(activeCrimsonGameplay));
	std::memcpy(&queuedCrimsonGameplay, &result.config, sizeof(queuedCrimsonGameplay));
	activeCrimsonGameplay.GameMode.preset = result.baseMode;
	queuedCrimsonGameplay.GameMode.preset = result.baseMode;
	activeCrimsonGameplayMask = GetMaskForMode(result.baseMode);
	queuedConfig.Actor.enable = result.actorEnable;

	const bool previousSkipMaskedPresetSync = s_skipMaskedPresetSync;
	s_skipMaskedPresetSync = true;
	UpdateCheatsPostPreset();
	s_skipMaskedPresetSync = previousSkipMaskedPresetSync;
	CrimsonGameplay::AdjustDMC4MobilitySettings();
	activeCrimsonGameplay.GameMode.preset = result.baseMode;
	queuedCrimsonGameplay.GameMode.preset = result.baseMode;
	RefreshCurrentCode();
	TrackGameMode();
	RefreshCurrentCode();
	UI::g_UIContext.SelectedGameMode = (UI::UIContext::GameModes)activeCrimsonGameplay.GameMode.preset;

	return true;
}

bool ApplyCustomMode(int slot) {
	if (slot < 0 || slot >= static_cast<int>(s_customModes.size())) {
		return false;
	}

	DecodeResult result = CrimsonGameModeCodes::Decode(s_customModes[slot].code);
	if (!result.ok) {
		Log("CrimsonGameModes: failed to decode custom mode %d", slot);
		return false;
	}

	if (CaptureCurrentMainModeMemory()) {
		SaveGameModesFile();
	}

	std::memcpy(&activeCrimsonGameplay, &result.config, sizeof(activeCrimsonGameplay));
	std::memcpy(&queuedCrimsonGameplay, &result.config, sizeof(queuedCrimsonGameplay));
	activeCrimsonGameplay.GameMode.preset = GAMEMODEPRESETS::CUSTOM;
	queuedCrimsonGameplay.GameMode.preset = GAMEMODEPRESETS::CUSTOM;
	queuedConfig.Actor.enable = result.actorEnable;

	UpdateCheatsPostPreset();
	CrimsonGameplay::AdjustDMC4MobilitySettings();
	RefreshCurrentCode();
	s_activeCustomSlot = slot;
	UI::g_UIContext.SelectedGameMode = (UI::UIContext::GameModes)GAMEMODEPRESETS::CUSTOM;

	return true;
}

void CrimsonGameModes::SetGameModePreset(uint8 mode) {
	if (!IsMainMode(mode)) {
		activeCrimsonGameplay.GameMode.preset = mode;
		queuedCrimsonGameplay.GameMode.preset = mode;
		UpdateCheatsPostPreset();
		RefreshCurrentCode();
		s_activeCustomSlot = -1;
		return;
	}

	bool memoryChanged = CaptureCurrentMainModeMemory();

	ApplyMainPresetFully(mode);
	activeCrimsonGameplay.GameMode.preset = mode;
	queuedCrimsonGameplay.GameMode.preset = mode;

	const CrimsonConfigGameplayMask& mask = GetMaskForMode(mode);
	if (!s_memory[mode].empty()) {
		DecodeResult result = CrimsonGameModeCodes::Decode(s_memory[mode]);
		if (result.ok) {
			AssignMembersMaskedInverse(activeCrimsonGameplay, result.config, mask);
			AssignMembersMaskedInverse(queuedCrimsonGameplay, result.config, mask);
			activeCrimsonGameplay.GameMode.preset = mode;
			queuedCrimsonGameplay.GameMode.preset = mode;
		} else {
			Log("CrimsonGameModes: failed to decode stored memory for mode %u", static_cast<unsigned int>(mode));
			s_memory[mode].clear();
			memoryChanged = true;
		}
	}

	UpdateCheatsPostPreset();
	s_activeCustomSlot = -1;
	RefreshCurrentCode();

	if (memoryChanged) {
		SaveGameModesFile();
	}
}

void CrimsonGameModes::SetGameModeMasked(uint8 mode) {
	// This function sets the game mode using masked assignment,
	// meaning it only updates fields that are obligatory,
	// while ignoring the options that aren't obligatory for the mode.
	const bool previousFreeGunCharge = activeCrimsonGameplay.Gameplay.Dante.freeGunCharge;
	const uint8 previousPreset = activeCrimsonGameplay.GameMode.preset;
	switch (mode) {
	case GAMEMODEPRESETS::VANILLA:
		AssignMembersMasked(activeCrimsonGameplay, VANILLA_PRESET, VANILLA_MASK);
		AssignMembersMasked(queuedCrimsonGameplay, VANILLA_PRESET, VANILLA_MASK);
		activeCrimsonGameplayMask = VANILLA_MASK;
		queuedConfig.Actor.enable = false;
		break;
	case GAMEMODEPRESETS::STYLE_SWITCHER:
		AssignMembersMasked(activeCrimsonGameplay, STYLE_SWITCHER_PRESET, STYLE_SWITCHER_MASK);
		AssignMembersMasked(queuedCrimsonGameplay, STYLE_SWITCHER_PRESET, STYLE_SWITCHER_MASK);
		// Vanilla forces Off, so coming from it we fall back to Style Switcher's Alternating default
		if (previousPreset == GAMEMODEPRESETS::VANILLA) {
			activeCrimsonGameplay.Gameplay.General.consecutiveDirectionalMoves = CONSECUTIVEDIRECTIONALMOVES::ALTERNATING;
			queuedCrimsonGameplay.Gameplay.General.consecutiveDirectionalMoves = CONSECUTIVEDIRECTIONALMOVES::ALTERNATING;
		}
		activeCrimsonGameplayMask = STYLE_SWITCHER_MASK;
		queuedConfig.Actor.enable = true;
		break;
	case GAMEMODEPRESETS::CRIMSON:
		AssignMembersMasked(activeCrimsonGameplay, CRIMSON_PRESET, CRIMSON_MASK);
		AssignMembersMasked(queuedCrimsonGameplay, CRIMSON_PRESET, CRIMSON_MASK);
		activeCrimsonGameplayMask = CRIMSON_MASK;
		queuedConfig.Actor.enable = true;
		break;
	default:
		break;
	}
	// Set the preset field explicitly
	activeCrimsonGameplay.GameMode.preset = mode;
	queuedCrimsonGameplay.GameMode.preset = mode;

	// Startup toggles Actor before masked sync, so refresh the gun charge branches here.
	if (activeCrimsonGameplay.Gameplay.Dante.freeGunCharge != previousFreeGunCharge) {
		Actor::ToggleFreeGunCharge(activeConfig.Actor.enable);
	}
}

void CrimsonGameModes::TrackGameMode() {
	// Store the current preset value before any changes
	uint8 currentActivePreset = activeCrimsonGameplay.GameMode.preset;

	// Temporarily set to CUSTOM to prevent false matches on the preset field
	activeCrimsonGameplay.GameMode.preset = GAMEMODEPRESETS::CUSTOM;

	// Use masked matching for each preset
	bool matchesVanilla = ConfigsMatchMasked(activeCrimsonGameplay, VANILLA_PRESET, VANILLA_MASK);
	bool matchesStyleSwitcher = ConfigsMatchMasked(activeCrimsonGameplay, STYLE_SWITCHER_PRESET, STYLE_SWITCHER_MASK) &&
		(activeCrimsonGameplay.Gameplay.General.consecutiveDirectionalMoves == CONSECUTIVEDIRECTIONALMOVES::OFF ||
		 activeCrimsonGameplay.Gameplay.General.consecutiveDirectionalMoves == CONSECUTIVEDIRECTIONALMOVES::ALTERNATING);
	bool matchesCrimson = ConfigsMatchMasked(activeCrimsonGameplay, CRIMSON_PRESET, CRIMSON_MASK);

	// Restore the original preset value
	activeCrimsonGameplay.GameMode.preset = currentActivePreset;

	// Determine which preset it matches, if any
	uint8 matchedPreset = GAMEMODEPRESETS::CUSTOM;
	if (matchesVanilla) {
		matchedPreset = GAMEMODEPRESETS::VANILLA;
	} else if (matchesStyleSwitcher) {
		matchedPreset = GAMEMODEPRESETS::STYLE_SWITCHER;
	} else if (matchesCrimson) {
		matchedPreset = GAMEMODEPRESETS::CRIMSON;
	}

	// If the matched preset differs from the current preset, update it
	if (matchedPreset != currentActivePreset) {
		if (matchedPreset != GAMEMODEPRESETS::CUSTOM) {
			SetGameModeMasked(matchedPreset);
			RefreshCurrentCode();
		} else {
			activeCrimsonGameplay.GameMode.preset = GAMEMODEPRESETS::CUSTOM;
			queuedCrimsonGameplay.GameMode.preset = GAMEMODEPRESETS::CUSTOM;
			RefreshCurrentCode();
		}
	}

	if (matchedPreset == GAMEMODEPRESETS::CUSTOM) {
		const int matchedSlot = FindCustomSlotByCode(s_currentCode);
		if (matchedSlot >= 0) {
			s_activeCustomSlot = matchedSlot;
		} else if (currentActivePreset == GAMEMODEPRESETS::CUSTOM) {
			// Edited settings no longer match the stored code, keep the saved slot being edited
			s_activeCustomSlot = GetActiveCustomSlot();
		} else {
			s_activeCustomSlot = -1;
		}
	} else {
		s_activeCustomSlot = -1;
	}
}

void AdjustCustomPresetForComparison(CrimsonConfigGameplay& preset) {
    if (activeCrimsonGameplay.GameMode.preset == GAMEMODEPRESETS::CUSTOM) {
		auto& mobility = preset.Cheats.Mobility;
		auto& defMob = defaultCrimsonGameplay.Cheats.Mobility;

		if (activeCrimsonGameplay.Gameplay.Dante.dmc4Mobility) {
			mobility.airHikeCount[0] = 1;  mobility.airHikeCount[1] = 2;
			mobility.kickJumpCount[0] = 1; mobility.kickJumpCount[1] = 1;
			mobility.wallHikeCount[0] = 1; mobility.wallHikeCount[1] = 2;
			mobility.dashCount[0] = 3;     mobility.dashCount[1] = 3;
			mobility.skyStarCount[0] = 1;  mobility.skyStarCount[1] = 2;
			mobility.danteAirTrickCount[0] = 1;  mobility.danteAirTrickCount[1] = 2;
			mobility.vergilAirTrickCount[0] = 1; mobility.vergilAirTrickCount[1] = 1;
			mobility.trickUpCount[0] = 1;  mobility.trickUpCount[1] = 1;
			mobility.trickDownCount[0] = 1; mobility.trickDownCount[1] = 1;
		} else {
			mobility.airHikeCount[0] = defMob.airHikeCount[0];  mobility.airHikeCount[1] = defMob.airHikeCount[1];
			mobility.kickJumpCount[0] = defMob.kickJumpCount[0]; mobility.kickJumpCount[1] = defMob.kickJumpCount[1];
			mobility.wallHikeCount[0] = defMob.wallHikeCount[0]; mobility.wallHikeCount[1] = defMob.wallHikeCount[1];
			mobility.dashCount[0] = defMob.dashCount[0];     mobility.dashCount[1] = defMob.dashCount[1];
			mobility.skyStarCount[0] = defMob.skyStarCount[0];  mobility.skyStarCount[1] = defMob.skyStarCount[1];
			mobility.danteAirTrickCount[0] = defMob.danteAirTrickCount[0];  mobility.danteAirTrickCount[1] = defMob.danteAirTrickCount[1];
			mobility.vergilAirTrickCount[0] = defMob.vergilAirTrickCount[0]; mobility.vergilAirTrickCount[1] = defMob.vergilAirTrickCount[1];
			mobility.trickUpCount[0] = defMob.trickUpCount[0];  mobility.trickUpCount[1] = defMob.trickUpCount[1];
			mobility.trickDownCount[0] = defMob.trickDownCount[0]; mobility.trickDownCount[1] = defMob.trickDownCount[1];
		}
    }
}

bool AnyPlayerSwitchesCharacters() {
	for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; playerIndex++) {
		if (GetActivePlayerData(playerIndex).getCharacterCount() > 1) {
			return true;
		}
	}
	return false;
}

void CrimsonGameModes::TrackCheats() {
	auto& activeCheats = activeCrimsonGameplay.Cheats;
	auto& currentPreset = GetCurrentPreset(activeCrimsonGameplay.GameMode.preset);
	auto& currentCheats = gameModeData.currentlyUsedCheats;
	auto& missionUsedCheats = gameModeData.missionUsedCheats;
	auto& initializedMission = gameModeData.isMissionInitializedCheatsUsedMission;

	auto missionDataAddr = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!missionDataAddr) {
		initializedMission = false; // Reset for next mission
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(missionDataAddr);

	auto updateCheatFlag = [&](bool anyChanged, uint8 group) {
		auto it = std::find(currentCheats.begin(), currentCheats.end(), group);
		auto itMission = std::find(missionUsedCheats.begin(), missionUsedCheats.end(), group);
		if (anyChanged) {
			if (it == currentCheats.end()) {
				currentCheats.push_back(group);
				std::sort(currentCheats.begin(), currentCheats.end());
			}
			if (initializedMission && itMission == missionUsedCheats.end()) {
				missionUsedCheats.push_back(group);
				std::sort(missionUsedCheats.begin(), missionUsedCheats.end());
			}
		} else {
			if (it != currentCheats.end()) {
				currentCheats.erase(it);
				std::sort(currentCheats.begin(), currentCheats.end());
			}
		}
		};

	bool ijtChanged = activeCheats.Training.increasedEnemyJuggleTime != currentPreset.Cheats.Training.increasedEnemyJuggleTime;

	// === CHEATS::TRAINING ===
	bool trainingChanged =
		activeCheats.Training.infiniteHP != currentPreset.Cheats.Training.infiniteHP ||
		activeCheats.Training.infiniteDT != currentPreset.Cheats.Training.infiniteDT ||
		activeCheats.Training.disableTimers != currentPreset.Cheats.Training.disableTimers ||
		activeCheats.Training.infiniteBossLadyBullets != currentPreset.Cheats.Training.infiniteBossLadyBullets ||
		activeCheats.Training.disableSoulEaterInvis != currentPreset.Cheats.Training.disableSoulEaterInvis ||
		ijtChanged;

	updateCheatFlag(trainingChanged, CHEATS::TRAINING);

	// === CHEATS::DAMAGE ===
	bool damageChanged =
		activeCheats.General.customDamage != currentPreset.Cheats.General.customDamage ||
		activeCheats.Damage.playerReceivedDmgMult != currentPreset.Cheats.Damage.playerReceivedDmgMult ||
		activeCheats.Damage.enemyReceivedDmgMult != currentPreset.Cheats.Damage.enemyReceivedDmgMult;
	if (activeCrimsonGameplay.Gameplay.General.multiplayerDamageScaling && !activeCheats.General.customDamage) {
		updateCheatFlag(false, CHEATS::DAMAGE);
	}
	else {
		updateCheatFlag(damageChanged, CHEATS::DAMAGE);
	}
	

	// === CHEATS::SPEED ===
	bool speedChanged =
		activeCheats.General.customSpeed != currentPreset.Cheats.General.customSpeed ||
		activeCheats.Speed.defaultGame != currentPreset.Cheats.Speed.defaultGame ||
		activeCheats.Speed.turboGame != currentPreset.Cheats.Speed.turboGame ||
		activeCheats.Speed.enemy != currentPreset.Cheats.Speed.enemy ||
		activeCheats.Speed.human != currentPreset.Cheats.Speed.human ||
		activeCheats.Speed.quicksilverPlayer != currentPreset.Cheats.Speed.quicksilverPlayer ||
		activeCheats.Speed.quicksilverEnemy != currentPreset.Cheats.Speed.quicksilverEnemy ||
		// Arrays: [6] and [5]
		std::memcmp(activeCheats.Speed.dTDante, currentPreset.Cheats.Speed.dTDante, sizeof(float) * 6) != 0 ||
		std::memcmp(activeCheats.Speed.dTVergil, currentPreset.Cheats.Speed.dTVergil, sizeof(float) * 5) != 0;

	updateCheatFlag(speedChanged, CHEATS::SPEED);

	// === CHEATS::MOBILITY ===
	bool mobilityChanged = [&]() {
		CrimsonConfigGameplay adjustedPreset = currentPreset;
		AdjustCustomPresetForComparison(adjustedPreset);

		return activeCheats.General.customMobility != adjustedPreset.Cheats.General.customMobility ||
			   activeCheats.Mobility.airHikeCount[0] != adjustedPreset.Cheats.Mobility.airHikeCount[0] ||
			   activeCheats.Mobility.airHikeCount[1] != adjustedPreset.Cheats.Mobility.airHikeCount[1] ||
			   activeCheats.Mobility.kickJumpCount[0] != adjustedPreset.Cheats.Mobility.kickJumpCount[0] ||
			   activeCheats.Mobility.kickJumpCount[1] != adjustedPreset.Cheats.Mobility.kickJumpCount[1] ||
			   activeCheats.Mobility.wallHikeCount[0] != adjustedPreset.Cheats.Mobility.wallHikeCount[0] ||
			   activeCheats.Mobility.wallHikeCount[1] != adjustedPreset.Cheats.Mobility.wallHikeCount[1] ||
			   activeCheats.Mobility.dashCount[0] != adjustedPreset.Cheats.Mobility.dashCount[0] ||
			   activeCheats.Mobility.dashCount[1] != adjustedPreset.Cheats.Mobility.dashCount[1] ||
			   activeCheats.Mobility.skyStarCount[0] != adjustedPreset.Cheats.Mobility.skyStarCount[0] ||
			   activeCheats.Mobility.skyStarCount[1] != adjustedPreset.Cheats.Mobility.skyStarCount[1] ||
			   activeCheats.Mobility.danteAirTrickCount[0] != adjustedPreset.Cheats.Mobility.danteAirTrickCount[0] ||
			   activeCheats.Mobility.danteAirTrickCount[1] != adjustedPreset.Cheats.Mobility.danteAirTrickCount[1] ||
			   activeCheats.Mobility.vergilAirTrickCount[0] != adjustedPreset.Cheats.Mobility.vergilAirTrickCount[0] ||
			   activeCheats.Mobility.vergilAirTrickCount[1] != adjustedPreset.Cheats.Mobility.vergilAirTrickCount[1] ||
			   activeCheats.Mobility.trickUpCount[0] != adjustedPreset.Cheats.Mobility.trickUpCount[0] ||
			   activeCheats.Mobility.trickUpCount[1] != adjustedPreset.Cheats.Mobility.trickUpCount[1] ||
			   activeCheats.Mobility.trickDownCount[0] != adjustedPreset.Cheats.Mobility.trickDownCount[0] ||
			   activeCheats.Mobility.trickDownCount[1] != adjustedPreset.Cheats.Mobility.trickDownCount[1];
	}();

	updateCheatFlag(mobilityChanged, CHEATS::MOBILITY);

	bool debugChanged =
		activeCrimsonGameplay.Debug.debugTools != currentPreset.Debug.debugTools ||
		activeCrimsonGameplay.Cheats.General.enemySpawnerTool != currentPreset.Cheats.General.enemySpawnerTool ||
		activeCrimsonGameplay.Cheats.General.teleporterTool != currentPreset.Cheats.General.teleporterTool;

	updateCheatFlag(debugChanged, CHEATS::DEBUG);

	bool rmsChanged = activeCrimsonGameplay.Cheats.Misc.resetMotionState != currentPreset.Cheats.Misc.resetMotionState;
	updateCheatFlag(rmsChanged, CHEATS::RMS);
	updateCheatFlag(ijtChanged, CHEATS::IJT);

	if (missionData.frameCount > 0) {
		if (!initializedMission) {
			initializedMission = true;
		}
	} else if (g_scene == SCENE::MISSION_SELECT || g_scene == SCENE::MISSION_START) {
		initializedMission = false;
	}

	if (!initializedMission && missionUsedCheats.size() > 0) {
		missionUsedCheats.clear();
	}

	if (initializedMission && activeConfig.Arcade.enable) {
		gameModeData.arcadeMissionEnabled = true;
	} else if (!initializedMission && !activeConfig.Arcade.enable) {
		gameModeData.arcadeMissionEnabled = false;
	}

	if (initializedMission && activeConfig.BossRush.enable) {
		gameModeData.bossRushMissionEnabled = true;
	} else if (!initializedMission && !activeConfig.BossRush.enable) {
		gameModeData.bossRushMissionEnabled = false;
	}

	if (initializedMission && AnyPlayerSwitchesCharacters()) {
		gameModeData.characterSwitchingEnabled = true;
	} else if (!initializedMission && !AnyPlayerSwitchesCharacters()) {
		gameModeData.characterSwitchingEnabled = false;
	}
}

void CrimsonGameModes::TrackMissionResultGameMode() {
	bool& initializedMission = gameModeData.isMissionInitializedGameModeMResult;

	static bool presetChanged = false;
	static bool ldkChanged = false;
	static bool mustStyleChanged = false;
	static bool enemyDTChanged = false;
	static bool forceDifficultyChanged = false;
	static bool multiplayerChanged = false;

	auto name_10723 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_10723) {
		gameModeData.missionResultGameMode = presetChanged ? GAMEMODEPRESETS::UNRATED : activeCrimsonGameplay.GameMode.preset;
		gameModeData.missionResultCustomSlot = (gameModeData.missionResultGameMode == GAMEMODEPRESETS::CUSTOM) ? s_activeCustomSlot : -1;
		gameModeData.ldkNissionResult = ldkChanged ? LDKMODE::OFF : activeCrimsonGameplay.Gameplay.ExtraDifficulty.ldkMode;
		gameModeData.mustStyleMissionResult = mustStyleChanged ? STYLE_RANK::NONE : activeCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode;
		gameModeData.enemyDTMissionResult = enemyDTChanged ? ENEMYDTMODE::DEFAULT : activeCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode;
		initializedMission = false; // Reset for next mission
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(name_10723);

	static uint8 initialPreset = GAMEMODEPRESETS::UNRATED;
	static uint8 initialLDKPreset = LDKMODE::OFF;
	static uint8 initialEnemyDTPreset = ENEMYDTMODE::DEFAULT;
	static uint32 initialMustStylePreset = STYLE_RANK::NONE;
	static bool enemyDTLockedNoDT = false; 
	static uint32 initialForceDifficulty = DIFFICULTY_MODE::FORCE_DIFFICULTY_OFF;
	static bool initialMultiplayer = activeConfig.Actor.playerCount > 1;

	if (missionData.frameCount > 0 && g_scene != SCENE::MISSION_RESULT) { // Mission is Running
		if (!initializedMission) {
			initialPreset = activeCrimsonGameplay.GameMode.preset;
			initialLDKPreset = activeCrimsonGameplay.Gameplay.ExtraDifficulty.ldkMode;
			initialEnemyDTPreset = activeCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode;
			initialMustStylePreset = activeCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode;
			initialForceDifficulty = activeCrimsonGameplay.Gameplay.ExtraDifficulty.forceDifficultyMode;
			initialMultiplayer = activeConfig.Actor.playerCount > 1;
			initializedMission = true;
			presetChanged = false;
			ldkChanged = false;
			mustStyleChanged = false;
			enemyDTChanged = false;
			enemyDTLockedNoDT = false; // Reset lock at mission start
			forceDifficultyChanged = false;
			multiplayerChanged = false;
		} else if (activeCrimsonGameplay.GameMode.preset != initialPreset) {
			presetChanged = true;
			gameModeData.missionResultGameMode = presetChanged ? GAMEMODEPRESETS::UNRATED : activeCrimsonGameplay.GameMode.preset;
			gameModeData.missionResultCustomSlot = -1;
		}

		if (activeCrimsonGameplay.Gameplay.ExtraDifficulty.ldkMode != initialLDKPreset) {
			ldkChanged = true;
			gameModeData.ldkNissionResult = ldkChanged ? LDKMODE::OFF : activeCrimsonGameplay.Gameplay.ExtraDifficulty.ldkMode;
		}

		if (activeCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode != initialMustStylePreset) {
			mustStyleChanged = true;
			gameModeData.mustStyleMissionResult = mustStyleChanged ? STYLE_RANK::NONE : activeCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode;
		}

		// Enemy DT Mode logic with lock
		if (!enemyDTLockedNoDT && activeCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode == ENEMYDTMODE::NO_ENEMY_DT) {
			enemyDTLockedNoDT = true;
			gameModeData.enemyDTMissionResult = ENEMYDTMODE::NO_ENEMY_DT;
		} else if (!enemyDTLockedNoDT && activeCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode != initialEnemyDTPreset) {
			enemyDTChanged = true;
			gameModeData.enemyDTMissionResult = enemyDTChanged ? ENEMYDTMODE::DEFAULT : activeCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode;
		} else if (enemyDTLockedNoDT) {
			// Keep it locked
			gameModeData.enemyDTMissionResult = ENEMYDTMODE::NO_ENEMY_DT;
		}

		if (activeCrimsonGameplay.Gameplay.ExtraDifficulty.forceDifficultyMode != initialForceDifficulty) {
			forceDifficultyChanged = true;
			if (initialForceDifficulty != DIFFICULTY_MODE::FORCE_DIFFICULTY_OFF || forceDifficultyChanged) {
				gameModeData.forceDifficultyResult = true;
			} 
		}

		bool multiplayerActive = activeConfig.Actor.playerCount > 1;
		if (initialMultiplayer != multiplayerActive) {
			multiplayerChanged = true;
			gameModeData.multiplayerEnabled = false;
		} else {
			gameModeData.multiplayerEnabled = activeConfig.Actor.playerCount > 1;
		}
	} else if (g_scene == SCENE::MISSION_RESULT) { // Mission Result Screen
		gameModeData.missionResultGameMode = presetChanged ? GAMEMODEPRESETS::UNRATED : gameModeData.missionResultGameMode;
		gameModeData.missionResultCustomSlot = (gameModeData.missionResultGameMode == GAMEMODEPRESETS::CUSTOM) ? s_activeCustomSlot : -1;
		gameModeData.ldkNissionResult = ldkChanged ? LDKMODE::OFF : activeCrimsonGameplay.Gameplay.ExtraDifficulty.ldkMode;
		gameModeData.mustStyleMissionResult = mustStyleChanged ? STYLE_RANK::NONE : activeCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode;
		gameModeData.enemyDTMissionResult = enemyDTLockedNoDT ? ENEMYDTMODE::NO_ENEMY_DT :
			(enemyDTChanged ? ENEMYDTMODE::DEFAULT : activeCrimsonGameplay.Gameplay.ExtraDifficulty.enemyDTMode);
		gameModeData.forceDifficultyResult = initialForceDifficulty != DIFFICULTY_MODE::FORCE_DIFFICULTY_OFF || forceDifficultyChanged ? true : false;
		initializedMission = false; // Reset for next mission
		enemyDTLockedNoDT = false;  // Reset lock after mission result
		
	}
}

}