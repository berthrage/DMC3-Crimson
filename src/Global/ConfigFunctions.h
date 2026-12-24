#include "Core/RapidJSON.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <tuple>
#include <type_traits>
#include "CrimsonConfigHandling.h"
#include <filereadstream.h>
#include <filewritestream.h>
#include <stringbuffer.h>
#include <../CrimsonConfigGameplay.hpp>
#include <../CrimsonInput.hpp>
#include <../CrimsonMouseCamera.hpp>
#pragma optimize("", off) // Disable all optimizations
static bool s_mainConfigSaveBlocked = false;

#ifdef NO_SAVE
void SaveConfigFunction()
#else
void SaveConfig()
#endif
{
	if (s_mainConfigSaveBlocked) {
		Log("SaveConfig skipped, main config save blocked for this session.");
		return;
	}

#ifndef NO_SAVE
	LogFunction();
#endif

	using namespace rapidjson;
	using namespace JSON;

	ToJSON(queuedConfig);
	SerializeConfig(crimsonConfigRoot, queuedCrimsonConfig, crimsonConfigRoot.GetAllocator());

	StringBuffer stringBuffer;
	PrettyWriter<StringBuffer> prettyWriter(stringBuffer);
	if (!crimsonConfigRoot.Accept(prettyWriter)) {
		Log("SaveConfig: Accept failed.");
		return;
	}

	char tempLocation[sizeof(locationConfig) + sizeof(".tmp")] = {};
	snprintf(tempLocation, sizeof(tempLocation), "%s.tmp", locationConfig);

	if (!SaveFile(tempLocation, stringBuffer.GetString(), stringBuffer.GetSize())) {
		byte32 error = GetLastError();
		Log("SaveConfig: SaveFile failed. %s %X", tempLocation, error);

		if (!DeleteFileA(tempLocation)) {
			byte32 cleanupError = GetLastError();
			Log("SaveConfig: DeleteFileA failed. %s %X", tempLocation, cleanupError);
		}

		SetLastError(error);
		return;
	}

	if (!MoveFileExA(tempLocation, locationConfig, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
		byte32 error = GetLastError();
		Log("SaveConfig: MoveFileExA failed. %s %X", locationConfig, error);

		if (!DeleteFileA(tempLocation)) {
			byte32 cleanupError = GetLastError();
			Log("SaveConfig: DeleteFileA failed. %s %X", tempLocation, cleanupError);
		}

		SetLastError(error);
		return;
	}
}

void SaveConfigGameplay() {
#ifndef NO_SAVE
	LogFunction();
#endif
	using namespace rapidjson;
	using namespace JSON;

	SerializeConfig(crimsonConfigGameplayRoot, queuedCrimsonGameplay, crimsonConfigGameplayRoot.GetAllocator());

	FILE* fp_g = fopen(locationConfigGameplay, "w");
	if (!fp_g) {
		Log("Failed to open Gameplay file for writing.");
		return;
	}

	char writeBuffer_g[65536];
	FileWriteStream os_g(fp_g, writeBuffer_g, sizeof(writeBuffer_g));
	PrettyWriter<FileWriteStream> prettyWriterGameplay(os_g);

	crimsonConfigGameplayRoot.Accept(prettyWriterGameplay);
	fclose(fp_g);
}

static bool s_removeLegacyInputProfiles = true;

void SaveConfigInput() {
#ifndef NO_SAVE
	LogFunction();
#endif
	using namespace rapidjson;
	using namespace JSON;

	SerializeConfig(crimsonInputRoot, queuedCrimsonInput, crimsonInputRoot.GetAllocator());
	if (s_removeLegacyInputProfiles) {
		crimsonInputRoot.RemoveMember("danteInputProfiles");
		crimsonInputRoot.RemoveMember("vergilInputProfiles");
	}

	FILE* fp_i = fopen(locationConfigInput, "w");
	if (!fp_i) {
		Log("Failed to open Input file for writing.");
		return;
	}

	char writeBuffer_i[65536];
	FileWriteStream os_i(fp_i, writeBuffer_i, sizeof(writeBuffer_i));
	PrettyWriter<FileWriteStream> prettyWriterInput(os_i);

	crimsonInputRoot.Accept(prettyWriterInput);
	fclose(fp_i);
}


static void SeedProfilesFromLegacyInput(CrimsonInput& input) {
	auto profile = CrimsonInput::MakeDefaultProfile();
	profile.name = "Imported Keyboard";
	for (int i = 0; i < NUM_KEYBINDS; ++i) profile.binds[i] = { input.KeyboardConfig.keybinds[i], 0 };
	for (int i = 0; i < NUM_DIRECT_WEAPON_BINDS; ++i) profile.directWeaponBinds[i] = { input.KeyboardConfig.directWeaponKeybinds[i], 0 };
	input.inputProfiles.push_back(profile);
	input.danteInputProfile = input.vergilInputProfile = static_cast<uint32>(input.inputProfiles.size() - 1);
}

// Anything outside the scancode range and the mouse button range reads as unbound.
static void SanitizeBind(uint32& bind) {
	const bool valid = bind == 0
		|| CrimsonInput::IsKeyBind(bind)
		|| CrimsonInput::IsMouseBind(bind);
	if (!valid) {
		bind = 0;
	}
}

template <typename ProfileT>
static std::string UniqueInputProfileName(const std::vector<ProfileT>& profiles, const std::string& requested) {
	const std::string base = requested.empty() ? "New Profile" : requested;
	std::string name = base;
	for (unsigned int n = 1;; ++n) {
		bool found = false;
		for (const auto& profile : profiles) if (profile.name == name) { found = true; break; }
		if (!found) return name;
		name = base + " " + std::to_string(n);
	}
}

static std::string NumberedControllerProfileName(const std::vector<CrimsonInput::ControllerProfile>& profiles) {
	unsigned int number = 1;
	for (;;) {
		const std::string name = "New Profile " + std::to_string(number++);
		bool exists = false;
		for (const auto& entry : profiles) if (entry.name == name) { exists = true; break; }
		if (!exists) return name;
	}
}

// Renames a legacy member in place. The new name wins if the file somehow holds both.
static bool RenameJSONMember(rapidjson::Value& object, const char* oldName, const char* newName,
	rapidjson::Document::AllocatorType& allocator) {
	if (!object.IsObject() || !object.HasMember(oldName)) return false;
	auto oldMember = object.FindMember(oldName);
	if (object.HasMember(newName)) {
		object.RemoveMember(oldMember);
		return false;
	}
	oldMember->name.SetString(newName, static_cast<rapidjson::SizeType>(strlen(newName)), allocator);
	return true;
}

// ParseField only takes floats from JSON doubles, so integer entries need converting first.
static void NormalizeCameraNumber(rapidjson::Value& camera, const char* name) {
	if (!camera.IsObject() || !camera.HasMember(name)) return;
	auto& member = camera[name];
	if (!member.IsNumber()) {
		Log("Camera setting %s is not a number, ignoring it", name);
		return;
	}
	member.SetDouble(member.GetDouble());
}

// The old Smoothing keys held the response curve, which is Acceleration now.
static void MigrateCameraAccelerationKeys(rapidjson::Document& root) {
	auto& allocator = root.GetAllocator();
	if (root.HasMember("Camera") && root["Camera"].IsObject()) {
		auto& camera = root["Camera"];
		if (camera.HasMember("smoothing")) {
			if (camera["smoothing"].IsNumber()) {
				RenameJSONMember(camera, "smoothing", "acceleration", allocator);
			} else {
				Log("Camera smoothing is not a number, ignoring it");
			}
		}
	}
}

static void MigrateInputAccelerationKeys(rapidjson::Document& root) {
	auto& allocator = root.GetAllocator();

	if (root.HasMember("cameraSmoothing")) {
		auto& old = root["cameraSmoothing"];
		if (!old.IsArray()) {
			Log("Input cameraSmoothing is not an array, ignoring it");
		} else {
			bool numeric = true;
			for (const auto& entry : old.GetArray()) numeric = numeric && entry.IsNumber();
			if (numeric) {
				RenameJSONMember(root, "cameraSmoothing", "cameraAcceleration", allocator);
			} else {
				Log("Input cameraSmoothing has non-numeric entries, ignoring it");
			}
		}
	}

	auto migrateProfiles = [&allocator](rapidjson::Value& profiles) {
		if (!profiles.IsArray()) return;
		for (auto& profile : profiles.GetArray()) {
			if (!profile.IsObject()) continue;
			if (profile.HasMember("mouseSmoothing")) {
				if (profile["mouseSmoothing"].IsNumber()) {
					RenameJSONMember(profile, "mouseSmoothing", "mouseAcceleration", allocator);
				} else {
					Log("Input profile mouseSmoothing is not a number, ignoring it");
				}
			}
			NormalizeCameraNumber(profile, "mouseAcceleration");
			NormalizeCameraNumber(profile, "mouseSmoothingMs");
		}
	};

	if (root.HasMember("inputProfiles")) migrateProfiles(root["inputProfiles"]);
	for (const char* key : { "danteInputProfiles", "vergilInputProfiles" }) {
		if (!root.HasMember(key) || !root[key].IsObject()) continue;
		auto& group = root[key];
		if (group.HasMember("profiles")) migrateProfiles(group["profiles"]);
	}

	// The player arrays parse floats unchecked, so a hand-edited string would assert in GetFloat.
	auto sanitizeCameraArray = [](rapidjson::Value& object, const char* name, double fallback) {
		if (!object.IsObject() || !object.HasMember(name)) return;
		auto& array = object[name];
		if (!array.IsArray()) return;
		for (auto& entry : array.GetArray()) {
			if (entry.IsNumber()) continue;
			Log("Input %s has a non-numeric entry, using the default", name);
			entry.SetDouble(fallback);
		}
	};
	sanitizeCameraArray(root, "cameraAcceleration", 1.0);
	sanitizeCameraArray(root, "cameraSmoothingMs", 0.0);
}

// Old 0-3 mouse sensitivity, mapped onto the 0-10 level scale.
static uint8 LegacyMouseSensitivityLevel(uint8 level) {
	switch (level) {
	case 0: return 0;
	case 1: return 2;
	case 2: return 5;
	case 3: return 9;
	default: return 5;
	}
}

// Old 0-3 pad sensitivity, Low/Medium/High map straight across and Highest becomes 5.
static uint8 LegacyPadSensitivityLevel(uint8 level) {
	switch (level) {
	case 0: return 0;
	case 1: return 1;
	case 2: return 2;
	case 3: return 5;
	default: return 2;
	}
}

// Keyboard profiles used to carry their own mouse settings, the Dante profile's become the global ones.
static void MigrateGlobalMouseSettings(rapidjson::Value& root, rapidjson::Document::AllocatorType& allocator) {
	if (!root.IsObject() || root.HasMember("mouseSupport")) return;

	const rapidjson::Value* profiles = nullptr;
	uint32 index = 0;
	if (root.HasMember("inputProfiles") && root["inputProfiles"].IsArray()) {
		profiles = &root["inputProfiles"];
		if (root.HasMember("danteInputProfile") && root["danteInputProfile"].IsUint()) {
			index = root["danteInputProfile"].GetUint();
		}
	} else if (root.HasMember("danteInputProfiles") && root["danteInputProfiles"].IsObject()) {
		const auto& group = root["danteInputProfiles"];
		if (group.HasMember("profiles") && group["profiles"].IsArray()) {
			profiles = &group["profiles"];
			if (group.HasMember("selected") && group["selected"].IsUint()) {
				index = group["selected"].GetUint();
			}
		}
	}
	if (!profiles || index >= profiles->Size() || !(*profiles)[index].IsObject()) return;

	const auto& profile = (*profiles)[index];
	auto add = [&](const char* name, rapidjson::Value member) {
		rapidjson::Value key;
		key.SetString(name, allocator);
		root.AddMember(key, member, allocator);
	};

	for (const char* name : { "mouseSupport", "mouseInvertX", "mouseInvertY", "mouseAutoCenterVertical" }) {
		if (!root.HasMember(name) && profile.HasMember(name) && profile[name].IsBool()) {
			add(name, rapidjson::Value(profile[name].GetBool()));
		}
	}
	for (const char* name : { "mouseAcceleration", "mouseSmoothingMs" }) {
		if (!root.HasMember(name) && profile.HasMember(name) && profile[name].IsNumber()) {
			add(name, rapidjson::Value(profile[name].GetDouble()));
		}
	}

	// Old profiles keyed sensitivity as 0-3, the level scale replaced it.
	uint32 sensitivity = 0xFFFFFFFF;
	if (profile.HasMember("mouseSensitivityLevel") && profile["mouseSensitivityLevel"].IsUint()
		&& profile["mouseSensitivityLevel"].GetUint() <= 255) {
		sensitivity = profile["mouseSensitivityLevel"].GetUint();
	} else if (profile.HasMember("mouseSensitivity") && profile["mouseSensitivity"].IsUint()
		&& profile["mouseSensitivity"].GetUint() <= 255) {
		sensitivity = LegacyMouseSensitivityLevel(static_cast<uint8>(profile["mouseSensitivity"].GetUint()));
	}
	if (sensitivity != 0xFFFFFFFF && !root.HasMember("mouseSensitivityLevel")) {
		add("mouseSensitivityLevel", rapidjson::Value(static_cast<unsigned int>(sensitivity)));
	}
}

static void ValidateInputProfiles(CrimsonInput& input) {
	auto old = std::move(input.inputProfiles);
	input.inputProfiles = { CrimsonInput::MakeDefaultProfile() };
	std::vector<uint32> remap(old.size(), 0);
	for (size_t i = 0; i < old.size(); ++i) {
		auto& profile = old[i];
		if (i == 0 && profile.name == input.inputProfiles[0].name
			&& CrimsonInput::SameProfileSettings(profile, input.inputProfiles[0])) continue;
		profile.name = UniqueInputProfileName(input.inputProfiles, profile.name);
		input.inputProfiles.push_back(profile);
		remap[i] = static_cast<uint32>(input.inputProfiles.size() - 1);
	}
	input.danteInputProfile = input.danteInputProfile < remap.size() ? remap[input.danteInputProfile] : 0;
	input.vergilInputProfile = input.vergilInputProfile < remap.size() ? remap[input.vergilInputProfile] : 0;
	for (auto& profile : input.inputProfiles) {
		for (auto& bind : profile.binds) { SanitizeBind(bind.slotA); SanitizeBind(bind.slotB); }
		for (auto& bind : profile.directWeaponBinds) { SanitizeBind(bind.slotA); SanitizeBind(bind.slotB); }
		for (auto& bind : profile.menuBinds) { SanitizeBind(bind.slotA); SanitizeBind(bind.slotB); }
		for (auto& bind : profile.styleBinds) { SanitizeBind(bind.slotA); SanitizeBind(bind.slotB); }
		SanitizeBind(profile.doppelSwitchBind.slotA);
		SanitizeBind(profile.doppelSwitchBind.slotB);
	}
}

// Configs saved before controller profiles hold the binds straight in ButtonConfig.
static void MigrateControllerProfiles(CrimsonInput& input) {
	const auto defaults = CrimsonInput::MakeDefaultControllerProfile();
	for (int player = 0; player < PLAYER_COUNT; ++player) {
		for (int character = 0; character < 2; ++character) {
			CrimsonInput::ControllerProfile profile;
			const CrimsonInput::BindPair* binds = input.GamepadBinds(player, character);
			for (int j = 0; j < NUM_GAMEPADBINDS; ++j) profile.binds[j] = binds[j];

			uint32& selected = input.ControllerProfileIndex(player, character);
			selected = 0;
			if (CrimsonInput::SameControllerBinds(profile, defaults)) continue;

			bool found = false;
			for (size_t i = 0; i < input.controllerProfiles.size(); ++i) {
				if (CrimsonInput::SameControllerBinds(input.controllerProfiles[i], profile)) {
					selected = static_cast<uint32>(i);
					found = true;
					break;
				}
			}
			if (found) continue;

			profile.name = NumberedControllerProfileName(input.controllerProfiles);
			input.controllerProfiles.push_back(profile);
			selected = static_cast<uint32>(input.controllerProfiles.size() - 1);
		}
	}
}

static void ValidateControllerProfiles(CrimsonInput& input) {
	auto old = std::move(input.controllerProfiles);
	input.controllerProfiles = { CrimsonInput::MakeDefaultControllerProfile() };
	std::vector<uint32> remap(old.size(), 0);
	for (size_t i = 0; i < old.size(); ++i) {
		auto& profile = old[i];
		if (i == 0 && profile.name == input.controllerProfiles[0].name
			&& CrimsonInput::SameControllerBinds(profile, input.controllerProfiles[0])) continue;
		profile.name = UniqueInputProfileName(input.controllerProfiles, profile.name);
		input.controllerProfiles.push_back(profile);
		remap[i] = static_cast<uint32>(input.controllerProfiles.size() - 1);
	}
	for (int player = 0; player < PLAYER_COUNT; ++player) {
		for (int character = 0; character < 2; ++character) {
			uint32& selected = input.ControllerProfileIndex(player, character);
			selected = selected < remap.size() ? remap[selected] : 0;
			if (selected >= input.controllerProfiles.size()) selected = 0;
		}
	}
}

// Older drafts hold 16 rows per profile, Doppel and Backwards came from ButtonConfig per player.
// Finish those rows and split a profile whose selections saved different tails.
static void CompleteControllerProfiles(CrimsonInput& input, const rapidjson::Value& root) {
	using namespace rapidjson;
	if (!root.HasMember("controllerProfiles") || !root["controllerProfiles"].IsArray()) return;

	const auto& drafts = root["controllerProfiles"];
	const size_t originalSize = drafts.Size();
	if (originalSize == 0 || originalSize > input.controllerProfiles.size()) return;

	auto isDraft = [&drafts](uint32 index) {
		const auto& item = drafts[index];
		return item.IsObject() && item.HasMember("binds") && item["binds"].IsArray()
			&& item["binds"].Size() == static_cast<SizeType>(BINDING::SWITCH_BUTTON);
	};

	bool anyDraft = false;
	for (uint32 i = 0; i < originalSize && !anyDraft; ++i) {
		anyDraft = isDraft(i);
	}
	if (!anyDraft) return;

	const auto defaults = CrimsonInput::MakeDefaultControllerProfile();
	struct Variant {
		CrimsonInput::BindPair tail[2];
		uint32 index;
	};
	std::vector<std::vector<Variant>> variants(originalSize);
	std::vector<bool> completed(originalSize, false);

	auto tailMatches = [](const CrimsonInput::BindPair* binds, const CrimsonInput::BindPair (&tail)[2]) {
		return binds[BINDING::SWITCH_BUTTON].slotA == tail[0].slotA
			&& binds[BINDING::SWITCH_BUTTON].slotB == tail[0].slotB
			&& binds[BINDING::BACKWARDS_SWITCH].slotA == tail[1].slotA
			&& binds[BINDING::BACKWARDS_SWITCH].slotB == tail[1].slotB;
	};

	auto applyVariant = [&](uint32 source, const CrimsonInput::BindPair (&tail)[2]) -> uint32 {
		for (const auto& variant : variants[source]) {
			if (variant.tail[0].slotA == tail[0].slotA && variant.tail[0].slotB == tail[0].slotB
				&& variant.tail[1].slotA == tail[1].slotA && variant.tail[1].slotB == tail[1].slotB) {
				return variant.index;
			}
		}

		CrimsonInput::ControllerProfile profile = input.controllerProfiles[source];
		profile.binds[BINDING::SWITCH_BUTTON] = tail[0];
		profile.binds[BINDING::BACKWARDS_SWITCH] = tail[1];
		profile.name = (source == 0) ? NumberedControllerProfileName(input.controllerProfiles)
			: UniqueInputProfileName(input.controllerProfiles, profile.name);
		input.controllerProfiles.push_back(profile);
		const uint32 index = static_cast<uint32>(input.controllerProfiles.size() - 1);
		variants[source].push_back({ { tail[0], tail[1] }, index });
		return index;
	};

	// The old Default keeps its name and index, so its tail is the canonical one.
	if (isDraft(0)) {
		input.controllerProfiles[0].binds[BINDING::SWITCH_BUTTON] = defaults.binds[BINDING::SWITCH_BUTTON];
		input.controllerProfiles[0].binds[BINDING::BACKWARDS_SWITCH] = defaults.binds[BINDING::BACKWARDS_SWITCH];
	}

	for (int player = 0; player < PLAYER_COUNT; ++player) {
		for (int character = 0; character < 2; ++character) {
			uint32& selected = input.ControllerProfileIndex(player, character);
			if (selected >= originalSize || !isDraft(selected)) continue;

			const CrimsonInput::BindPair* saved = input.GamepadBinds(player, character);
			const CrimsonInput::BindPair tail[2] = { saved[BINDING::SWITCH_BUTTON], saved[BINDING::BACKWARDS_SWITCH] };

			if (selected == 0) {
				if (!tailMatches(input.controllerProfiles[0].binds, tail)) selected = applyVariant(0, tail);
				continue;
			}

			if (!completed[selected]) {
				input.controllerProfiles[selected].binds[BINDING::SWITCH_BUTTON] = tail[0];
				input.controllerProfiles[selected].binds[BINDING::BACKWARDS_SWITCH] = tail[1];
				completed[selected] = true;
				continue;
			}

			if (!tailMatches(input.controllerProfiles[selected].binds, tail)) selected = applyVariant(selected, tail);
		}
	}

	for (uint32 i = 1; i < originalSize; ++i) {
		if (completed[i] || !isDraft(i)) continue;
		input.controllerProfiles[i].binds[BINDING::SWITCH_BUTTON] = defaults.binds[BINDING::SWITCH_BUTTON];
		input.controllerProfiles[i].binds[BINDING::BACKWARDS_SWITCH] = defaults.binds[BINDING::BACKWARDS_SWITCH];
	}
}

static bool CanMigrateInputProfiles(const rapidjson::Value& root, const char* key) {
	if (!root.HasMember(key)) return true;
	const auto& group = root[key];
	if (!group.IsObject() || !group.HasMember("profiles") || !group["profiles"].IsArray()) return false;
	if (group.HasMember("selected") && !group["selected"].IsUint()) return false;
	for (const auto& item : group["profiles"].GetArray()) {
		if (!item.IsObject() || !item.HasMember("name") || !item["name"].IsString()) return false;
		for (const char* field : { "mousePreset", "mouseSupport", "mouseInvertX", "mouseInvertY", "mouseAutoCenterVertical" })
			if (item.HasMember(field) && !item[field].IsBool()) return false;
		if (item.HasMember("mouseSensitivity") && (!item["mouseSensitivity"].IsUint() || item["mouseSensitivity"].GetUint() > 255)) return false;
		for (const char* field : { "binds", "directWeaponBinds", "menuBinds", "styleBinds" }) {
			if (!item.HasMember(field)) continue;
			if (!item[field].IsArray()) return false;
			const size_t maxSize = (strcmp(field, "binds") == 0) ? NUM_KEYBINDS
				: (strcmp(field, "directWeaponBinds") == 0) ? NUM_DIRECT_WEAPON_BINDS
				: (strcmp(field, "menuBinds") == 0) ? NUM_MENU_BINDS
				: NUM_STYLE_BINDS;
			if (item[field].Size() > maxSize) return false;
			for (const auto& bind : item[field].GetArray()) {
				if (!bind.IsObject()) return false;
				if (bind.HasMember("slotA") && !bind["slotA"].IsUint()) return false;
				if (bind.HasMember("slotB") && !bind["slotB"].IsUint()) return false;
			}
		}
	}
	return true;
}

static void MigrateInputProfiles(CrimsonInput& input, const rapidjson::Value& root) {
	input.inputProfiles = { CrimsonInput::MakeDefaultProfile() };
	struct ImportedProfile {
		std::string name;
		CrimsonInput::InputProfile profile;
		uint32 index;
	};
	std::vector<ImportedProfile> imported;
	auto migrate = [&](const char* key, uint32& selected) {
		selected = 0;
		if (!root.HasMember(key)) return;
		if (!CanMigrateInputProfiles(root, key)) {
			Log("Input profile group %s could not be migrated; its raw data will be retained and its selection defaults to Hybrid", key);
			return;
		}
		CrimsonInput::CharacterProfiles old;
		JSON::ParseConfig(root[key], old);
		for (size_t i = 0; i < old.profiles.size(); ++i) {
			auto profile = old.profiles[i];
			if (profile.name == "Keyboard Only" || profile.name == "Mouse & Keyboard") continue;
			uint32 target = 0;
			if (profile.name != "Experimental" || !CrimsonInput::SameProfileSettings(profile, input.inputProfiles[0])) {
				for (const auto& entry : imported) {
					if (entry.name == profile.name && CrimsonInput::SameProfileSettings(entry.profile, profile)) {
						target = entry.index;
						break;
					}
				}
				if (!target) {
					const auto original = profile;
					profile.name = UniqueInputProfileName(input.inputProfiles, profile.name);
					input.inputProfiles.push_back(profile);
					target = static_cast<uint32>(input.inputProfiles.size() - 1);
					imported.push_back({ original.name, original, target });
				}
			}
			if (i == old.selected) selected = target;
		}
	};
	migrate("danteInputProfiles", input.danteInputProfile);
	migrate("vergilInputProfiles", input.vergilInputProfile);
}

// doppelSwitchBind was added with the swapped defaults, so its absence marks profiles from before the swap.
static void MigrateMenuBindDefaults(CrimsonInput& input, const rapidjson::Value& root) {
	using namespace rapidjson;
	if (!root.HasMember("inputProfiles") || !root["inputProfiles"].IsArray()) return;

	const auto& rawProfiles = root["inputProfiles"];
	const auto defaults = CrimsonInput::MakeDefaultProfile();
	const CrimsonInput::BindPair oldConfirm = { CrimsonInput::MOUSE_BIND + 0, DI8::KEY::E };
	const CrimsonInput::BindPair oldBack = { CrimsonInput::MOUSE_BIND + 1, DI8::KEY::ESCAPE };
	for (SizeType i = 0; i < rawProfiles.Size() && i < static_cast<SizeType>(input.inputProfiles.size()); ++i) {
		const auto& raw = rawProfiles[i];
		if (!raw.IsObject() || raw.HasMember("doppelSwitchBind")) continue;

		auto& menuBinds = input.inputProfiles[i].menuBinds;
		const auto& confirm = menuBinds[CrimsonInput::MENU_BIND_CONFIRM];
		const auto& back = menuBinds[CrimsonInput::MENU_BIND_BACK];
		if (confirm.slotA != oldConfirm.slotA || confirm.slotB != oldConfirm.slotB
			|| back.slotA != oldBack.slotA || back.slotB != oldBack.slotB) continue;

		menuBinds[CrimsonInput::MENU_BIND_CONFIRM] = defaults.menuBinds[CrimsonInput::MENU_BIND_CONFIRM];
		menuBinds[CrimsonInput::MENU_BIND_BACK] = defaults.menuBinds[CrimsonInput::MENU_BIND_BACK];
	}
}

// Configs from before player profiles hold a single "playerData" per player.
// Seed both profile slots from it once, the next save writes "playerProfileData".
static void SeedProfilesFromLegacyPlayerData() {
	using namespace rapidjson;
	using namespace JSON;

	auto& root = crimsonConfigRoot;
	if (!root.HasMember("Actor") || !root["Actor"].IsObject()) {
		return;
	}

	auto& actorRoot = root["Actor"];
	if (!actorRoot.HasMember("playerData") || !actorRoot["playerData"].IsArray()) {
		return;
	}
	if (!actorRoot.HasMember("playerProfileData") || !actorRoot["playerProfileData"].IsArray()) {
		return;
	}

	auto& legacy = actorRoot["playerData"];
	auto& profileArray = actorRoot["playerProfileData"];
	auto& allocator = root.GetAllocator();

	for_all(playerIndex, PLAYER_COUNT) {
		if (playerIndex >= legacy.Size() || !legacy[playerIndex].IsObject()) {
			continue;
		}
		auto& legacyPlayer = legacy[playerIndex];

		for_all(profileIndex, PROFILE_COUNT) {
			auto& target = profileArray[playerIndex]["playerData"][profileIndex];

			for (auto memberIt = legacyPlayer.MemberBegin(); memberIt != legacyPlayer.MemberEnd(); memberIt++) {
				auto name = memberIt->name.GetString();
				if (target.HasMember(name)) {
					target[name].CopyFrom(memberIt->value, allocator);
				}
			}

			// Character switching used to be a global toggle, keep it on for players who had it.
			if (JSON::Get<uint8>(target["characterCount"]) > 1) {
				JSON::Set<uint8>(target["hotswapType"], HOTSWAPTYPE::CHARACTER);
			}
		}

		// Vergil profile leads with Vergil, Dante is its secondary character.
		auto& vergilProfile = profileArray[playerIndex]["playerData"][PROFILE::VERGIL];
		for_all(entityIndex, ENTITY_COUNT) {
			JSON::Set<uint8>(vergilProfile["characterData"][0][entityIndex]["character"], CHARACTER::VERGIL);
			JSON::Set<uint8>(vergilProfile["characterData"][1][entityIndex]["character"], CHARACTER::DANTE);
		}
	}
}

// Rebuilds the main DOM from defaults so later saves and parses always see every member.
static void SeedDefaultMainConfig() {
	using namespace rapidjson;
	using namespace JSON;

	crimsonConfigRoot.SetObject();
	CreateMembers(defaultConfig);
	SerializeConfig(crimsonConfigRoot, defaultCrimsonConfig, crimsonConfigRoot.GetAllocator());
	queuedCrimsonConfig = defaultCrimsonConfig;
	activeCrimsonConfig = queuedCrimsonConfig;
}

#ifdef NO_LOAD
void LoadConfigFunction()
#else
void LoadConfig()
#endif
{
#ifndef NO_LOAD
	LogFunction();
#endif

	using namespace rapidjson;
	using namespace JSON;

	FILE* file = fopen(locationConfig, "rb");
	if (!file) {
		int openError = errno;

		if (openError == ENOENT) {
			Log("LoadConfig: main config missing, creating defaults. %s", locationConfig);
			SeedDefaultMainConfig();
			SaveConfig();
			return;
		}

		Log("LoadConfig: failed to open main config. %s errno %d", locationConfig, openError);
		s_mainConfigSaveBlocked = true;
		SeedDefaultMainConfig();
		return;
	}

	char readBuffer[65536];
	errno = 0;
	FileReadStream readStream(file, readBuffer, sizeof(readBuffer));
	auto& result = crimsonConfigRoot.ParseStream(readStream);
	const bool readFailed = ferror(file) != 0;
	const int readError = errno;
	fclose(file);

	if (readFailed) {
		Log("LoadConfig: failed to read main config. %s errno %d", locationConfig, readError);
		s_mainConfigSaveBlocked = true;
		SeedDefaultMainConfig();
		return;
	}

	const bool parseFailed = result.HasParseError();
	if (parseFailed) {
		auto code = result.GetParseError();
		auto off = result.GetErrorOffset();

		Log("Parse failed. "
#ifdef _WIN64
			"%u %llu",
#else
			"%u %u",
#endif
			code, off);
	} else if (!crimsonConfigRoot.IsObject()) {
		Log("LoadConfig: main config root is not an object. %s", locationConfig);
	}

	if (parseFailed || !crimsonConfigRoot.IsObject()) {
		char invalidLocation[sizeof(locationConfig) + sizeof(".invalid")] = {};
		snprintf(invalidLocation, sizeof(invalidLocation), "%s.invalid", locationConfig);

		if (MoveFileA(locationConfig, invalidLocation)) {
			Log("LoadConfig: invalid main config moved to %s", invalidLocation);
			SeedDefaultMainConfig();
			SaveConfig();
		} else {
			byte32 error = GetLastError();
			Log("LoadConfig: failed to move invalid main config. %s %X", locationConfig, error);
			s_mainConfigSaveBlocked = true;
			SeedDefaultMainConfig();
		}

		return;
	}

	MigrateCameraAccelerationKeys(crimsonConfigRoot);

	// Classic configs predate Doppelganger Flux; keep it off when the key is missing.
	bool classicVisualStyleMissingFlux = false;
	if (crimsonConfigRoot.HasMember("VisualStyle") && crimsonConfigRoot["VisualStyle"].IsObject()) {
		auto& visualStyle = crimsonConfigRoot["VisualStyle"];
		if (!visualStyle.HasMember("doppelgangerFlux") && visualStyle.HasMember("preset")
			&& visualStyle["preset"].IsUint() && visualStyle["preset"].GetUint() == VISUALSTYLEPRESETS::CLASSIC) {
			classicVisualStyleMissingFlux = true;
		}
	}

	// CreateMembers would add the new key, so remember whether the file had it.
	bool hadProfileData = false;
	if (crimsonConfigRoot.HasMember("Actor") && crimsonConfigRoot["Actor"].IsObject()) {
		hadProfileData = crimsonConfigRoot["Actor"].HasMember("playerProfileData");
	}

	// Sensitivity became a 0-10 level, so the old 0-3 value needs mapping.
	bool hadOldCameraSensitivity = false;
	uint8 oldCameraSensitivity = 0;
	if (crimsonConfigRoot.HasMember("Camera") && crimsonConfigRoot["Camera"].IsObject()) {
		auto& camera = crimsonConfigRoot["Camera"];
		if (camera.HasMember("sensitivity") && camera["sensitivity"].IsUint() && camera["sensitivity"].GetUint() <= 255
			&& !camera.HasMember("sensitivityLevel")) {
			hadOldCameraSensitivity = true;
			oldCameraSensitivity = static_cast<uint8>(camera["sensitivity"].GetUint());
		}
	}

	const bool hadHud2MigrationMarker = crimsonConfigRoot.HasMember("HudOptions")
		&& crimsonConfigRoot["HudOptions"].IsObject()
		&& crimsonConfigRoot["HudOptions"].HasMember("crimsonHud2MigrationComplete");

	CreateMembers(defaultConfig);
	//SerializeConfig(root, defaultCrimsonConfig, root.GetAllocator());
	//CreateMembersCrimson(root, defaultCrimsonConfig);

	if (!hadProfileData) {
		SeedProfilesFromLegacyPlayerData();
	}

	// At this point all file members have been applied. Extra or obsolete file members can exist.
	// If members were missing in the file they were created and have their default values.

	// The actual configs are still untouched though.
	// Let's update them!

	if (crimsonConfigRoot.HasMember("Camera") && crimsonConfigRoot["Camera"].IsObject()) {
		auto& camera = crimsonConfigRoot["Camera"];
		NormalizeCameraNumber(camera, "acceleration");
		NormalizeCameraNumber(camera, "smoothingMs");
	}

	ToConfig(queuedConfig);
	ParseConfig(crimsonConfigRoot, queuedCrimsonConfig);

	if (!hadHud2MigrationMarker) {
		if (queuedCrimsonConfig.HudOptions.selectedHUD == "Crimson HUD") {
			queuedCrimsonConfig.HudOptions.selectedHUD = "Crimson HUD 2.0";
		}
		queuedCrimsonConfig.WeaponWheel.theme = "Crimson HUD 2.0";
		if (queuedCrimsonConfig.VisualStyle.preset == VISUALSTYLEPRESETS::MODERN) {
			queuedCrimsonConfig.StyleSwitchFX.Text.textEnabled = true;
		}
	}
	queuedCrimsonConfig.HudOptions.crimsonHud2MigrationComplete = true;

	if (classicVisualStyleMissingFlux) {
		queuedCrimsonConfig.VisualStyle.doppelgangerFlux = false;
	}

	if (hadOldCameraSensitivity) {
		queuedCrimsonConfig.Camera.sensitivityLevel = LegacyPadSensitivityLevel(oldCameraSensitivity);
	}

	queuedCrimsonConfig.Camera.acceleration = (std::max)(CrimsonMouseCamera::MIN_ACCELERATION,
		(std::min)(CrimsonMouseCamera::MAX_ACCELERATION, queuedCrimsonConfig.Camera.acceleration));
	queuedCrimsonConfig.Camera.smoothingMs =
		(std::max)(0.0f, (std::min)(CrimsonMouseCamera::MAX_SMOOTHING_MS, queuedCrimsonConfig.Camera.smoothingMs));

	// Style switch flux colours went from 7 to 8 rows when Darkslayer got slot 6, older files hold Vergil there.
	if (crimsonConfigRoot.HasMember("StyleSwitchFX") && crimsonConfigRoot["StyleSwitchFX"].IsObject() &&
		crimsonConfigRoot["StyleSwitchFX"].HasMember("Flux") && crimsonConfigRoot["StyleSwitchFX"]["Flux"].IsObject()) {
		auto& flux = crimsonConfigRoot["StyleSwitchFX"]["Flux"];
		auto& queuedFlux = queuedCrimsonConfig.StyleSwitchFX.Flux;
		auto& defaultFlux = defaultCrimsonConfig.StyleSwitchFX.Flux;
		auto migrate = [&flux](const char* name, uint8 (&colors)[8][4], const uint8 (&defaults)[8][4]) {
			if (flux.HasMember(name) && flux[name].IsArray() && flux[name].Size() == 7) {
				CopyMemory(colors[7], colors[6], sizeof(colors[7]));
				CopyMemory(colors[6], defaults[6], sizeof(colors[6]));
			}
		};
		migrate("fluxColor", queuedFlux.fluxColor, defaultFlux.fluxColor);
		migrate("fluxSwooshColor", queuedFlux.fluxSwooshColor, defaultFlux.fluxSwooshColor);
	}

	// === BEGIN INPUT BIND MIGRATION ===
	// If CrimsonConfig.json still has ButtonConfig/KeyboardConfig/xinputSlots in System
	// and CrimsonInput.json does not exist yet, migrate the binds before
	// the main config save would wipe them out.
	if (crimsonConfigRoot.HasMember("System") && crimsonConfigRoot["System"].IsObject()) {
		auto& sys = crimsonConfigRoot["System"];
		if (sys.HasMember("ButtonConfig") || sys.HasMember("KeyboardConfig") || sys.HasMember("xinputSlots")) {
			// Check if CrimsonInput.json already exists on disk
			FILE* testInput = fopen(locationConfigInput, "r");
			if (!testInput) {
				Log("Migrating button/keyboard binds from CrimsonConfig.json to CrimsonInput.json");

				crimsonInputRoot.SetObject();
				auto& inputAlloc = crimsonInputRoot.GetAllocator();

				// ButtonConfig format is incompatible (old flat ints vs new BindPair objects).
				// Use defaults, gamepad binds will be reset. Keyboard/xinputSlots are migrated.
				queuedCrimsonInput = defaultCrimsonInput;
				SerializeConfig(crimsonInputRoot, queuedCrimsonInput, inputAlloc);

				if (sys.HasMember("KeyboardConfig")) {
					crimsonInputRoot.RemoveMember("KeyboardConfig");
					rapidjson::Value kbCfg;
					kbCfg.CopyFrom(sys["KeyboardConfig"], inputAlloc);
					crimsonInputRoot.AddMember("KeyboardConfig", kbCfg, inputAlloc);
				}

				if (sys.HasMember("xinputSlots")) {
					crimsonInputRoot.RemoveMember("xinputSlots");
					rapidjson::Value xiSlots;
					xiSlots.CopyFrom(sys["xinputSlots"], inputAlloc);
					crimsonInputRoot.AddMember("xinputSlots", xiSlots, inputAlloc);
				}

				ParseConfig(crimsonInputRoot, queuedCrimsonInput);
				// The old main-config keyboard binds become the Keyboard Only profile.
				SeedProfilesFromLegacyInput(queuedCrimsonInput);
				activeCrimsonInput = queuedCrimsonInput;

				SerializeConfig(crimsonInputRoot, queuedCrimsonInput, inputAlloc);
				SaveConfigInput();

				// Remove old members from main config root so SaveConfig won't rewrite them
				sys.RemoveMember("ButtonConfig");
				sys.RemoveMember("KeyboardConfig");
				sys.RemoveMember("xinputSlots");
			} else {
				fclose(testInput);
			}
		}
	}
	// === END INPUT BIND MIGRATION ===

	CopyMemory(&activeConfig, &queuedConfig, sizeof(activeConfig));
	CopyMemory(&activeCrimsonConfig, &queuedCrimsonConfig, sizeof(activeCrimsonConfig));

	// SaveConfig here in case new members were created.
	// This way we don't have to rely on a later SaveConfig to update the file.
	SaveConfig();
}

void LoadConfigGameplay() {
#ifndef NO_LOAD
	LogFunction();
#endif
	using namespace rapidjson;
	using namespace JSON;

	auto fileGameplay = LoadFile(locationConfigGameplay);
	if (!fileGameplay) {
		Log("LoadFile Gameplay failed.");

		crimsonConfigGameplayRoot.SetObject();
		g_gameplay_allocator = &crimsonConfigGameplayRoot.GetAllocator();

		SerializeConfig(crimsonConfigGameplayRoot, defaultCrimsonGameplay, crimsonConfigGameplayRoot.GetAllocator());
		CopyMemory(&queuedCrimsonGameplay, &defaultCrimsonGameplay, sizeof(queuedCrimsonGameplay));
		CopyMemory(&activeCrimsonGameplay, &queuedCrimsonGameplay, sizeof(activeCrimsonGameplay));

		SaveConfigGameplay();
		return;
	}

	auto nameGameplay = const_cast<const char*>(reinterpret_cast<char*>(fileGameplay));
	auto& resultGameplay = crimsonConfigGameplayRoot.Parse(nameGameplay);

	if (resultGameplay.HasParseError()) {
		auto code = resultGameplay.GetParseError();
		auto off = resultGameplay.GetErrorOffset();

		Log("Parse Gameplay failed. "
#ifdef _WIN64
			"%u %llu",
#else
			"%u %u",
#endif
			code, off);

		return;
	}

	// Configs saved before Adv. Doppelganger existed don't carry the key; Crimson
	// mode makes it obligatory, so they must not fall out of the preset.
	// Checked before ParseConfig, which adds missing members to the root.
	bool hasAdvDoppelganger = false;
	if (crimsonConfigGameplayRoot.IsObject() && crimsonConfigGameplayRoot.HasMember("Gameplay") &&
		crimsonConfigGameplayRoot["Gameplay"].IsObject() && crimsonConfigGameplayRoot["Gameplay"].HasMember("Dante") &&
		crimsonConfigGameplayRoot["Gameplay"]["Dante"].IsObject()) {
		hasAdvDoppelganger = crimsonConfigGameplayRoot["Gameplay"]["Dante"].HasMember("advDoppelganger");
	}

	ParseConfig(crimsonConfigGameplayRoot, queuedCrimsonGameplay);

	if (!hasAdvDoppelganger && queuedCrimsonGameplay.GameMode.preset == GAMEMODEPRESETS::CRIMSON) {
		queuedCrimsonGameplay.Gameplay.Dante.advDoppelganger = true;
	}

	CopyMemory(&activeCrimsonGameplay, &queuedCrimsonGameplay, sizeof(activeCrimsonGameplay));

	SaveConfigGameplay();
}

void LoadConfigInput() {
#ifndef NO_LOAD
	LogFunction();
#endif
	using namespace rapidjson;
	using namespace JSON;

	auto fileInput = LoadFile(locationConfigInput);
	if (!fileInput) {
		Log("LoadFile Input failed.");

		// Double-check: if the file actually exists on disk (fopen sees it
		// but LoadFile didn't — e.g. path mismatch), do NOT overwrite it.
		FILE* diskCheck = fopen(locationConfigInput, "r");
		if (diskCheck) {
			fclose(diskCheck);
			Log("Input file exists on disk but LoadFile failed — skipping default creation to avoid data loss.");
		} else {
			crimsonInputRoot.SetObject();
			g_input_allocator = &crimsonInputRoot.GetAllocator();

			SerializeConfig(crimsonInputRoot, defaultCrimsonInput, crimsonInputRoot.GetAllocator());
			queuedCrimsonInput = defaultCrimsonInput;
			activeCrimsonInput = queuedCrimsonInput;

			SaveConfigInput();
		}
		return;
	}

	auto nameInput = const_cast<const char*>(reinterpret_cast<char*>(fileInput));
	auto& resultInput = crimsonInputRoot.Parse(nameInput);

	if (resultInput.HasParseError()) {
		auto code = resultInput.GetParseError();
		auto off = resultInput.GetErrorOffset();

		Log("Parse Input failed. "
#ifdef _WIN64
			"%u %llu",
#else
			"%u %u",
#endif
			code, off);

		return;
	}
	if (!crimsonInputRoot.IsObject()) {
		Log("Input config root is not an object");
		return;
	}

	MigrateInputAccelerationKeys(crimsonInputRoot);
	MigrateGlobalMouseSettings(crimsonInputRoot, crimsonInputRoot.GetAllocator());

	// Sensitivity became a 0-10 level, capture the old 0-3 values before parsing drops the old keys.
	uint8 oldCameraSensitivity[PLAYER_COUNT];
	for (auto& level : oldCameraSensitivity) {
		level = 0xFF;
	}
	if (!crimsonInputRoot.HasMember("cameraSensitivityLevel")
		&& crimsonInputRoot.HasMember("cameraSensitivity") && crimsonInputRoot["cameraSensitivity"].IsArray()) {
		const auto& oldLevels = crimsonInputRoot["cameraSensitivity"].GetArray();
		for (rapidjson::SizeType i = 0; i < oldLevels.Size() && i < static_cast<rapidjson::SizeType>(PLAYER_COUNT); ++i) {
			if (oldLevels[i].IsUint() && oldLevels[i].GetUint() <= 255) {
				oldCameraSensitivity[i] = static_cast<uint8>(oldLevels[i].GetUint());
			}
		}
	}

	// Check if the file has the old flat-array format (pre-BindPair migration).
	// Old:  "dante1P": [17, 0, 18, 0, ...]
	// New:  "dante1P": [{"slotA":17,"slotB":0}, ...]
	// If elements are not objects, use the default gamepad binds.
	if (crimsonInputRoot.HasMember("ButtonConfig") && crimsonInputRoot["ButtonConfig"].IsObject()) {
		auto& bc = crimsonInputRoot["ButtonConfig"];
		if (bc.HasMember("dante1P") && bc["dante1P"].IsArray() && !bc["dante1P"].Empty() && !bc["dante1P"][0].IsObject()) {
			Log("LoadConfigInput: old flat-array button binds detected, using defaults for gamepad binds");
			rapidjson::Document copy;
			copy.CopyFrom(crimsonInputRoot, copy.GetAllocator());
			copy.RemoveMember("ButtonConfig");
			ParseConfig(copy, queuedCrimsonInput);
		} else {
			ParseConfig(crimsonInputRoot, queuedCrimsonInput);
		}
	} else {
		ParseConfig(crimsonInputRoot, queuedCrimsonInput);
	}

	for (int i = 0; i < PLAYER_COUNT; ++i) {
		if (oldCameraSensitivity[i] != 0xFF) {
			queuedCrimsonInput.cameraSensitivityLevel[i] = LegacyPadSensitivityLevel(oldCameraSensitivity[i]);
		}
	}
	for (int i = 0; i < PLAYER_COUNT; ++i) {
		queuedCrimsonInput.cameraAcceleration[i] = (std::max)(CrimsonMouseCamera::MIN_ACCELERATION,
			(std::min)(CrimsonMouseCamera::MAX_ACCELERATION, queuedCrimsonInput.cameraAcceleration[i]));
		queuedCrimsonInput.cameraSmoothingMs[i] =
			(std::max)(0.0f, (std::min)(CrimsonMouseCamera::MAX_SMOOTHING_MS, queuedCrimsonInput.cameraSmoothingMs[i]));
	}
	if (queuedCrimsonInput.mouseSensitivityLevel > 10) queuedCrimsonInput.mouseSensitivityLevel = 10;
	queuedCrimsonInput.mouseAcceleration = (std::max)(CrimsonMouseCamera::MIN_ACCELERATION,
		(std::min)(CrimsonMouseCamera::MAX_ACCELERATION, queuedCrimsonInput.mouseAcceleration));
	queuedCrimsonInput.mouseSmoothingMs =
		(std::max)(0.0f, (std::min)(CrimsonMouseCamera::MAX_SMOOTHING_MS, queuedCrimsonInput.mouseSmoothingMs));

	s_removeLegacyInputProfiles = CanMigrateInputProfiles(crimsonInputRoot, "danteInputProfiles")
		&& CanMigrateInputProfiles(crimsonInputRoot, "vergilInputProfiles");
	if (!crimsonInputRoot.HasMember("inputProfiles")) {
		if (crimsonInputRoot.HasMember("danteInputProfiles") || crimsonInputRoot.HasMember("vergilInputProfiles")) {
			MigrateInputProfiles(queuedCrimsonInput, crimsonInputRoot);
		} else if (crimsonInputRoot.HasMember("KeyboardConfig")) {
			SeedProfilesFromLegacyInput(queuedCrimsonInput);
		}
	}
	MigrateMenuBindDefaults(queuedCrimsonInput, crimsonInputRoot);
	ValidateInputProfiles(queuedCrimsonInput);
	if (!crimsonInputRoot.HasMember("controllerProfiles")) {
		MigrateControllerProfiles(queuedCrimsonInput);
	}
	CompleteControllerProfiles(queuedCrimsonInput, crimsonInputRoot);
	ValidateControllerProfiles(queuedCrimsonInput);
	queuedCrimsonInput.ApplyControllerProfiles();

	activeCrimsonInput = queuedCrimsonInput;
}

#ifdef NO_INIT
void InitConfigFunction()
#else
void InitConfig()
#endif
{
#ifndef NO_INIT
	LogFunction();
#endif

	using namespace rapidjson;
	using namespace JSON;

	CreateDirectoryA(directoryName, 0);

	snprintf(locationConfig, sizeof(locationConfig), "%s/%s", directoryName, fileName);
	snprintf(locationConfigGameplay, sizeof(locationConfigGameplay), "%s/%s", directoryName, fileNameGameplay);
	snprintf(locationConfigInput, sizeof(locationConfigInput), "%s/%s", directoryName, fileNameInput);

	s_mainConfigSaveBlocked = false;

	crimsonConfigRoot.SetObject();
	crimsonConfigGameplayRoot.SetObject();
	crimsonInputRoot.SetObject();

	g_allocator = &crimsonConfigRoot.GetAllocator();
	g_gameplay_allocator = &crimsonConfigGameplayRoot.GetAllocator();
	g_input_allocator = &crimsonInputRoot.GetAllocator();
}
#pragma optimize("", on) // Re-enable optimizations