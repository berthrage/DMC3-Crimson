#include <algorithm>
#include <cassert>
#include <cctype>
#include <cmath>
#include <cstring>
#include <deque>
#include <limits>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>

#include "CrimsonGameModeCodes.hpp"
#include "CrimsonGameModes.hpp"
#include "Config.hpp"
#include "Core/Core.hpp"
#include "Core/DebugSwitch.hpp"

namespace CrimsonGameModeCodes {
namespace {

constexpr char BASE32_ALPHABET[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";

uint32 Fnv1a32(const char* text) {
	uint32 hash = 2166136261u;

	for (const unsigned char* c = reinterpret_cast<const unsigned char*>(text); *c; ++c) {
		hash ^= *c;
		hash *= 16777619u;
	}

	return hash;
}

uint8 Crc8(const uint8* data, size_t size) {
	uint8 crc = 0;

	for (size_t i = 0; i < size; ++i) {
		crc ^= data[i];

		for (int bit = 0; bit < 8; ++bit) {
			crc = (crc & 0x80) ? static_cast<uint8>((crc << 1) ^ 0x07) : static_cast<uint8>(crc << 1);
		}
	}

	return crc;
}

bool IsValidCustomName(const std::string& name) {
	if (name.empty() || name.size() > CrimsonGameModes::MAX_CUSTOM_NAME_LENGTH) {
		return false;
	}

	for (unsigned char c : name) {
		if (c < 0x20 || c == 0x7F) {
			return false;
		}
	}

	return true;
}

void AppendU32LE(std::vector<uint8>& bytes, uint32 value) {
	bytes.push_back(static_cast<uint8>(value & 0xFF));
	bytes.push_back(static_cast<uint8>((value >> 8) & 0xFF));
	bytes.push_back(static_cast<uint8>((value >> 16) & 0xFF));
	bytes.push_back(static_cast<uint8>((value >> 24) & 0xFF));
}

uint32 ReadU32LE(const uint8* data) {
	return static_cast<uint32>(data[0])
		| (static_cast<uint32>(data[1]) << 8)
		| (static_cast<uint32>(data[2]) << 16)
		| (static_cast<uint32>(data[3]) << 24);
}

std::string Base32Encode(const std::vector<uint8>& data) {
	std::string out;
	uint32 buffer = 0;
	int bits = 0;

	for (uint8 byte : data) {
		buffer = (buffer << 8) | byte;
		bits += 8;

		while (bits >= 5) {
			bits -= 5;
			out.push_back(BASE32_ALPHABET[(buffer >> bits) & 0x1F]);
		}

		if (bits > 0) {
			buffer &= (1u << bits) - 1;
		} else {
			buffer = 0;
		}
	}

	if (bits > 0) {
		out.push_back(BASE32_ALPHABET[(buffer << (5 - bits)) & 0x1F]);
	}

	return out;
}

int DecodeBase32Char(char c) {
	unsigned char ch = static_cast<unsigned char>(c);

	if (ch >= '0' && ch <= '9') {
		return ch - '0';
	}

	ch = static_cast<unsigned char>(std::toupper(ch));

	if (ch == 'O') return 0;
	if (ch == 'I' || ch == 'L') return 1;
	if (ch < 'A' || ch > 'Z') return -1;
	if (ch == 'U') return -1;

	int value = 10;
	for (const char* p = BASE32_ALPHABET + 10; *p; ++p) {
		if (static_cast<unsigned char>(*p) == ch) {
			return value;
		}
		++value;
	}

	return -1;
}

bool DecodeTextToBytes(const std::string& text, std::vector<uint8>& out) {
	size_t start = 0;
	size_t end = text.size();

	while (start < end && std::isspace(static_cast<unsigned char>(text[start]))) {
		++start;
	}
	while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
		--end;
	}

	if (start >= end) {
		return false;
	}

	std::string trimmed = text.substr(start, end - start);

	if (trimmed.size() >= 4) {
		char p0 = static_cast<char>(std::toupper(static_cast<unsigned char>(trimmed[0])));
		char p1 = static_cast<char>(std::toupper(static_cast<unsigned char>(trimmed[1])));
		char p2 = static_cast<char>(std::toupper(static_cast<unsigned char>(trimmed[2])));
		const bool knownPrefix = trimmed[3] == '-'
			&& ((p0 == 'V' && p1 == 'A' && p2 == 'N')
				|| (p0 == 'S' && p1 == 'S' && p2 == 'W')
				|| (p0 == 'C' && p1 == 'R' && p2 == 'M'));

		if (knownPrefix) {
			trimmed.erase(0, 4);
		}
	}

	std::string body;
	body.reserve(trimmed.size());

	for (char c : trimmed) {
		if (c == '-' || std::isspace(static_cast<unsigned char>(c))) {
			continue;
		}
		body.push_back(c);
	}

	if (body.empty()) {
		return false;
	}

	uint32 buffer = 0;
	int bits = 0;

	for (char c : body) {
		int value = DecodeBase32Char(c);
		if (value < 0) {
			return false;
		}

		buffer = (buffer << 5) | static_cast<uint32>(value);
		bits += 5;

		if (bits >= 8) {
			bits -= 8;
			out.push_back(static_cast<uint8>((buffer >> bits) & 0xFF));
		}

		if (bits > 0) {
			buffer &= (1u << bits) - 1;
		} else {
			buffer = 0;
		}
	}

	if (bits > 4) {
		return false;
	}
	if (bits > 0 && (buffer & ((1u << bits) - 1)) != 0) {
		return false;
	}

	return true;
}

std::string FormatCode(const std::vector<uint8>& bytes, uint8 baseMode) {
	std::string body = Base32Encode(bytes);
	const char* prefix = baseMode == 0 ? "VAN-" : baseMode == 1 ? "SSW-" : "CRM-";
	std::string out = prefix;

	for (size_t i = 0; i < body.size(); ++i) {
		if (i > 0 && i % 4 == 0) {
			out.push_back('-');
		}
		out.push_back(body[i]);
	}

	return out;
}

struct WalkedSettings {
	std::vector<SettingLeaf> leaves;
	std::deque<std::string> paths;
};

template <typename T>
constexpr bool IsLeafType() {
	using ValueT = std::remove_cv_t<T>;
	return std::is_same_v<ValueT, bool>
		|| std::is_same_v<ValueT, uint8>
		|| std::is_same_v<ValueT, uint32>
		|| std::is_same_v<ValueT, float>;
}

template <typename T>
void AddLeaf(WalkedSettings& out, const std::string& path, T& value) {
	using ValueT = std::remove_cv_t<T>;
	uint8 type = SETTINGTYPE::BOOL;
	uint8 sizeClass = SIZECLASS::ONE_BYTE;

	if constexpr (std::is_same_v<ValueT, bool>) {
		type = SETTINGTYPE::BOOL;
		sizeClass = SIZECLASS::ONE_BYTE;
	} else if constexpr (std::is_same_v<ValueT, uint8>) {
		type = SETTINGTYPE::UINT8;
		sizeClass = SIZECLASS::ONE_BYTE;
	} else if constexpr (std::is_same_v<ValueT, uint32>) {
		type = SETTINGTYPE::UINT32;
		sizeClass = SIZECLASS::FOUR_BYTE;
	} else if constexpr (std::is_same_v<ValueT, float>) {
		type = SETTINGTYPE::FLOAT;
		sizeClass = SIZECLASS::FOUR_BYTE;
	}

	out.paths.push_back(path);

	SettingLeaf leaf{};
	leaf.path = out.paths.back().c_str();
	leaf.type = type;
	leaf.ptr = static_cast<void*>(&value);
	leaf.key = Fnv1a32(leaf.path) & KEY_MASK;
	leaf.sizeClass = sizeClass;
	out.leaves.push_back(leaf);
}

template <typename T>
void WalkFields(T& obj, const std::string& prefix, WalkedSettings& out);

template <typename T>
void WalkElement(const std::string& path, T& value, WalkedSettings& out) {
	if constexpr (std::is_array_v<T>) {
		constexpr size_t count = std::extent_v<T>;
		for (size_t i = 0; i < count; ++i) {
			WalkElement(path + "[" + std::to_string(i) + "]", value[i], out);
		}
	} else if constexpr (IsLeafType<T>()) {
		AddLeaf(out, path, value);
	} else {
		WalkFields(value, path, out);
	}
}

template <typename T>
void WalkMember(const char* name, T& value, const std::string& prefix, WalkedSettings& out) {
	WalkElement(prefix + "." + name, value, out);
}

template <typename T>
void WalkFields(T& obj, const std::string& prefix, WalkedSettings& out) {
	std::apply([&](auto&&... members) {
		(WalkMember(members.first, obj.*(members.second), prefix, out), ...);
	}, T::Metadata());
}

WalkedSettings WalkSettings(CrimsonConfigGameplay& config) {
	WalkedSettings out;
	WalkFields(config.Gameplay, "Gameplay", out);
	WalkFields(config.Cheats, "Cheats", out);
	return out;
}

uint32 ReadLeafRaw(const SettingLeaf& leaf) {
	switch (leaf.type) {
	case SETTINGTYPE::BOOL:
		return *static_cast<const bool*>(leaf.ptr) ? 1u : 0u;
	case SETTINGTYPE::UINT8:
		return *static_cast<const uint8*>(leaf.ptr);
	case SETTINGTYPE::UINT32:
		return *static_cast<const uint32*>(leaf.ptr);
	case SETTINGTYPE::FLOAT: {
		float value = *static_cast<const float*>(leaf.ptr);
		uint32 bits = 0;
		std::memcpy(&bits, &value, sizeof(bits));
		return bits;
	}
	default:
		return 0;
	}
}

bool LeavesDiffer(const SettingLeaf& target, const SettingLeaf& base) {
	if (target.type == SETTINGTYPE::FLOAT) {
		float targetValue = *static_cast<const float*>(target.ptr);
		float baseValue = *static_cast<const float*>(base.ptr);
		return !(std::fabs(targetValue - baseValue) <= CrimsonGameModes::FLOAT_EPSILON);
	}

	return ReadLeafRaw(target) != ReadLeafRaw(base);
}

bool LeavesExactEqual(const SettingLeaf& left, const SettingLeaf& right) {
	return left.key == right.key && left.type == right.type && ReadLeafRaw(left) == ReadLeafRaw(right);
}

void ModifyLeafForTest(SettingLeaf& leaf) {
	switch (leaf.type) {
	case SETTINGTYPE::BOOL: {
		bool* value = static_cast<bool*>(leaf.ptr);
		*value = !*value;
		break;
	}
	case SETTINGTYPE::UINT8: {
		uint8* value = static_cast<uint8*>(leaf.ptr);
		*value = (*value == 0) ? 1 : 0;
		break;
	}
	case SETTINGTYPE::UINT32: {
		uint32* value = static_cast<uint32*>(leaf.ptr);
		*value += 1;
		break;
	}
	case SETTINGTYPE::FLOAT: {
		float* value = static_cast<float*>(leaf.ptr);
		*value += 1.0f;
		break;
	}
	}
}

bool IsKnownLeafValueInRange(const SettingLeaf& leaf, uint32 raw) {
	if (leaf.type == SETTINGTYPE::BOOL) {
		return raw <= 1;
	}

	if (leaf.type == SETTINGTYPE::UINT8) {
		if (raw > 0xFF) return false;

		if (std::strcmp(leaf.path, "Gameplay.Vergil.swordFormationsShortcut") == 0) {
			return raw <= 2;
		}
		if (std::strcmp(leaf.path, "Gameplay.ExtraDifficulty.ldkMode") == 0) {
			return raw <= 3;
		}
		if (std::strcmp(leaf.path, "Gameplay.ExtraDifficulty.enemyDTMode") == 0) {
			return raw <= 2;
		}

		return true;
	}

	if (leaf.type == SETTINGTYPE::UINT32) {
		if (std::strcmp(leaf.path, "Gameplay.ExtraDifficulty.mustStyleMode") == 0) {
			return raw < STYLE_RANK::COUNT;
		}
		if (std::strcmp(leaf.path, "Gameplay.ExtraDifficulty.forceDifficultyMode") == 0) {
			return raw == static_cast<uint32>(DIFFICULTY_MODE::FORCE_DIFFICULTY_OFF)
				|| raw <= static_cast<uint32>(DIFFICULTY_MODE::DANTE_MUST_DIE)
				|| raw == static_cast<uint32>(DIFFICULTY_MODE::HEAVEN_OR_HELL);
		}

		return true;
	}

	if (leaf.type == SETTINGTYPE::FLOAT) {
		float value = 0;
		std::memcpy(&value, &raw, sizeof(value));
		return std::isfinite(value);
	}

	return false;
}

bool ApplyLeafValue(SettingLeaf& leaf, uint8 entrySizeClass, uint32 raw) {
	const uint8 expectedSizeClass = (leaf.type == SETTINGTYPE::BOOL || leaf.type == SETTINGTYPE::UINT8)
		? SIZECLASS::ONE_BYTE
		: SIZECLASS::FOUR_BYTE;
	if (entrySizeClass != expectedSizeClass) {
		return false;
	}

	if (!IsKnownLeafValueInRange(leaf, raw)) {
		return false;
	}

	switch (leaf.type) {
	case SETTINGTYPE::BOOL:
		*static_cast<bool*>(leaf.ptr) = raw != 0;
		return true;
	case SETTINGTYPE::UINT8:
		*static_cast<uint8*>(leaf.ptr) = static_cast<uint8>(raw);
		return true;
	case SETTINGTYPE::UINT32:
		*static_cast<uint32*>(leaf.ptr) = raw;
		return true;
	case SETTINGTYPE::FLOAT: {
		float value = 0;
		std::memcpy(&value, &raw, sizeof(value));
		*static_cast<float*>(leaf.ptr) = value;
		return true;
	}
	default:
		return false;
	}
}

struct EncodedEntry {
	uint32 key;
	uint8 sizeClass;
	uint32 raw;
};

std::vector<EncodedEntry> BuildDelta(const WalkedSettings& target, const WalkedSettings& base) {
	std::vector<EncodedEntry> entries;

	const size_t count = (std::min)(target.leaves.size(), base.leaves.size());
	for (size_t i = 0; i < count; ++i) {
		const SettingLeaf& targetLeaf = target.leaves[i];
		const SettingLeaf& baseLeaf = base.leaves[i];

		if (targetLeaf.key != baseLeaf.key) {
			continue;
		}

		if (!LeavesDiffer(targetLeaf, baseLeaf)) {
			continue;
		}

		EncodedEntry entry{};
		entry.key = targetLeaf.key;
		entry.sizeClass = targetLeaf.sizeClass;
		entry.raw = ReadLeafRaw(targetLeaf);
		entries.push_back(entry);
	}

	std::sort(entries.begin(), entries.end(), [](const EncodedEntry& left, const EncodedEntry& right) {
		return left.key < right.key;
	});

	return entries;
}

std::string EncodeInternal(const CrimsonConfigGameplay& config, int forcedBaseMode, bool actorEnable, const std::string& customName) {
	if (forcedBaseMode >= 0 && forcedBaseMode > 2) {
		return {};
	}

	const bool named = !customName.empty();
	if (named && !IsValidCustomName(customName)) {
		return {};
	}

	CrimsonConfigGameplay targetCopy = config;
	WalkedSettings targetWalk = WalkSettings(targetCopy);

	bool haveBest = false;
	std::vector<EncodedEntry> bestEntries;
	uint8 bestMode = 0;

	for (uint8 mode = 0; mode < 3; ++mode) {
		if (forcedBaseMode >= 0 && static_cast<int>(mode) != forcedBaseMode) {
			continue;
		}

		CrimsonConfigGameplay baseCopy = CrimsonGameModes::GetCurrentPreset(mode);
		WalkedSettings baseWalk = WalkSettings(baseCopy);
		std::vector<EncodedEntry> entries = BuildDelta(targetWalk, baseWalk);

		if (!haveBest || entries.size() < bestEntries.size()) {
			haveBest = true;
			bestMode = mode;
			bestEntries = std::move(entries);
		}
	}

	if (!haveBest) {
		return {};
	}

	std::vector<uint8> bytes;
	bytes.reserve(3 + (named ? 1 + customName.size() : 0) + bestEntries.size() * 4 + 1);
	bytes.push_back(named ? FORMAT_VERSION_NAMED : FORMAT_VERSION);
	bytes.push_back(bestMode);
	bytes.push_back(actorEnable ? 1u : 0u);

	if (named) {
		bytes.push_back(static_cast<uint8>(customName.size()));
		for (char c : customName) {
			bytes.push_back(static_cast<uint8>(static_cast<unsigned char>(c)));
		}
	}

	for (const EncodedEntry& entry : bestEntries) {
		uint32 header = (static_cast<uint32>(entry.sizeClass) << 22) | (entry.key & KEY_MASK);
		bytes.push_back(static_cast<uint8>(header & 0xFF));
		bytes.push_back(static_cast<uint8>((header >> 8) & 0xFF));
		bytes.push_back(static_cast<uint8>((header >> 16) & 0xFF));

		if (entry.sizeClass == SIZECLASS::ONE_BYTE) {
			bytes.push_back(static_cast<uint8>(entry.raw & 0xFF));
		} else {
			AppendU32LE(bytes, entry.raw);
		}
	}

	bytes.push_back(Crc8(bytes.data(), bytes.size()));

	return FormatCode(bytes, bestMode);
}

}

void SelfTest() {
	CrimsonConfigGameplay scratch = CrimsonGameModes::GetCurrentPreset(0);
	WalkedSettings walk = WalkSettings(scratch);

	std::unordered_set<uint32> keys;
	for (const SettingLeaf& leaf : walk.leaves) {
		if (!keys.insert(leaf.key).second) {
			Log("CrimsonGameModeCodes: duplicate key 0x%08X (%s)", static_cast<unsigned int>(leaf.key), leaf.path);
			assert(false);
		}
	}

	if constexpr (debug) {
		for (uint8 mode = 0; mode < 3; ++mode) {
			CrimsonConfigGameplay preset = CrimsonGameModes::GetCurrentPreset(mode);
			std::string stockCode = Encode(preset, false);
			assert(stockCode.size() == 12);

			DecodeResult stockDecoded = Decode(stockCode);
			assert(stockDecoded.ok);
			assert(stockDecoded.version == FORMAT_VERSION);
			assert(stockDecoded.customName.empty());
			assert(!stockDecoded.actorEnable);
			assert(stockDecoded.changedCount == 0);
			assert(stockDecoded.unknownCount == 0);
			assert(stockDecoded.outOfRangeCount == 0);

			const std::string untitledCode = EncodeForSharing(preset, "");
			assert(untitledCode == Encode(preset, queuedConfig.Actor.enable));
			DecodeResult untitledDecoded = Decode(untitledCode);
			assert(untitledDecoded.ok);
			assert(untitledDecoded.version == FORMAT_VERSION);
			assert(untitledDecoded.customName.empty());

			{
				WalkedSettings presetWalk = WalkSettings(preset);
				WalkedSettings decodedWalk = WalkSettings(stockDecoded.config);
				assert(presetWalk.leaves.size() == decodedWalk.leaves.size());

				for (size_t i = 0; i < presetWalk.leaves.size() && i < decodedWalk.leaves.size(); ++i) {
					assert(LeavesExactEqual(presetWalk.leaves[i], decodedWalk.leaves[i]));
				}
			}

			for (uint8 startingMode = 0; startingMode < 4; ++startingMode) {
				CrimsonConfigGameplay copy = preset;
				copy.GameMode.preset = startingMode;
				assert(Encode(copy, false) == stockCode);
			}

			WalkedSettings presetWalk = WalkSettings(preset);
			for (size_t i = 0; i < presetWalk.leaves.size(); ++i) {
				CrimsonConfigGameplay modified = preset;
				WalkedSettings modifiedWalk = WalkSettings(modified);
				ModifyLeafForTest(modifiedWalk.leaves[i]);

				std::string code = Encode(modified, false);
				DecodeResult decoded = Decode(code);
				assert(decoded.ok);
				assert(decoded.unknownCount == 0);
				assert(decoded.outOfRangeCount == 0);

				WalkedSettings decodedWalk = WalkSettings(decoded.config);
				assert(modifiedWalk.leaves.size() == decodedWalk.leaves.size());

				for (size_t j = 0; j < modifiedWalk.leaves.size() && j < decodedWalk.leaves.size(); ++j) {
					assert(LeavesExactEqual(modifiedWalk.leaves[j], decodedWalk.leaves[j]));
				}

				if (i == 0) {
					for (uint8 startingMode = 0; startingMode < 4; ++startingMode) {
						CrimsonConfigGameplay copy = modified;
						copy.GameMode.preset = startingMode;
						assert(Encode(copy, false) == code);
					}
				}
			}
		}

		{
			CrimsonConfigGameplay modified = CrimsonGameModes::GetCurrentPreset(2);
			WalkedSettings modifiedWalk = WalkSettings(modified);
			ModifyLeafForTest(modifiedWalk.leaves[0]);

			const std::string customName = "Dante's Caf\xC3\xA9!";
			assert(customName.size() <= CrimsonGameModes::MAX_CUSTOM_NAME_LENGTH);

			const std::string sharedCode = EncodeForSharing(modified, customName);
			assert(!sharedCode.empty());

			DecodeResult sharedDecoded = Decode(sharedCode);
			assert(sharedDecoded.ok);
			assert(sharedDecoded.version == FORMAT_VERSION_NAMED);
			assert(sharedDecoded.customName == customName);
			assert(sharedDecoded.changedCount > 0);
			assert(sharedDecoded.unknownCount == 0);
			assert(sharedDecoded.outOfRangeCount == 0);
			assert(sharedDecoded.actorEnable == queuedConfig.Actor.enable);
			assert(sharedDecoded.canonicalCode == Encode(modified, queuedConfig.Actor.enable));

			WalkedSettings sharedWalk = WalkSettings(sharedDecoded.config);
			assert(modifiedWalk.leaves.size() == sharedWalk.leaves.size());
			for (size_t i = 0; i < modifiedWalk.leaves.size() && i < sharedWalk.leaves.size(); ++i) {
				assert(LeavesExactEqual(modifiedWalk.leaves[i], sharedWalk.leaves[i]));
			}

			DecodeResult canonicalDecoded = Decode(sharedDecoded.canonicalCode);
			assert(canonicalDecoded.ok);
			assert(canonicalDecoded.version == FORMAT_VERSION);
			assert(canonicalDecoded.customName.empty());

			assert(EncodeForSharing(modified, "1234567890123456").empty());
			assert(EncodeForSharing(modified, std::string("Bad\0Name", 8)).empty());
			assert(EncodeForSharing(modified, std::string("Bad\x7F" "Name")).empty());
		}

		{
			auto makeMalformedV2 = [](uint8 titleLength, const std::string& titleBytes) {
				std::vector<uint8> bytes;
				bytes.push_back(FORMAT_VERSION_NAMED);
				bytes.push_back(0);
				bytes.push_back(0);
				bytes.push_back(titleLength);
				for (char c : titleBytes) {
					bytes.push_back(static_cast<uint8>(static_cast<unsigned char>(c)));
				}
				bytes.push_back(Crc8(bytes.data(), bytes.size()));
				return FormatCode(bytes, 0);
			};
			auto expectInvalidTitle = [&](const std::string& code) {
				DecodeResult decoded = Decode(code);
				assert(!decoded.ok);
				assert(decoded.invalidFormat);
				assert(!decoded.checksumFailed);
				assert(decoded.customName.empty());
			};

			expectInvalidTitle(makeMalformedV2(0, ""));
			expectInvalidTitle(makeMalformedV2(
				static_cast<uint8>(CrimsonGameModes::MAX_CUSTOM_NAME_LENGTH + 1),
				std::string(CrimsonGameModes::MAX_CUSTOM_NAME_LENGTH + 1, 'A')));
			expectInvalidTitle(makeMalformedV2(3, "AB"));
			expectInvalidTitle(makeMalformedV2(3, std::string("A\x7F" "B")));
		}
	}
}

std::string Encode(const CrimsonConfigGameplay& config) {
	return Encode(config, queuedConfig.Actor.enable);
}

std::string Encode(const CrimsonConfigGameplay& config, bool actorEnable) {
	return EncodeInternal(config, -1, actorEnable, {});
}

std::string EncodeForBaseMode(const CrimsonConfigGameplay& config, uint8 baseMode, bool actorEnable) {
	if (baseMode > 2) {
		return {};
	}

	return EncodeInternal(config, static_cast<int>(baseMode), actorEnable, {});
}

std::string EncodeForSharing(const CrimsonConfigGameplay& config, const std::string& customName) {
	return EncodeInternal(config, -1, queuedConfig.Actor.enable, customName);
}

DecodeResult Decode(const std::string& text) {
	DecodeResult result;

	std::vector<uint8> bytes;
	if (!DecodeTextToBytes(text, bytes) || bytes.size() < 4) {
		result.invalidFormat = true;
		return result;
	}

	result.version = bytes[0];
	result.baseMode = bytes[1];
	result.actorEnable = (bytes[2] & 0x01) != 0;

	const uint8 expectedCrc = bytes.back();
	const uint8 actualCrc = Crc8(bytes.data(), bytes.size() - 1);
	if (actualCrc != expectedCrc) {
		result.checksumFailed = true;
	}
	if (result.version != FORMAT_VERSION && result.version != FORMAT_VERSION_NAMED) {
		result.unknownVersion = true;
	}
	if (result.baseMode > 2) {
		result.invalidFormat = true;
	}

	const size_t end = bytes.size() - 1;
	size_t pos = 3;
	std::string customName;

	if (result.version == FORMAT_VERSION_NAMED) {
		if (pos >= end) {
			result.invalidFormat = true;
		} else {
			const size_t titleLength = bytes[pos++];
			if (titleLength == 0
				|| titleLength > CrimsonGameModes::MAX_CUSTOM_NAME_LENGTH
				|| end - pos < titleLength) {
				result.invalidFormat = true;
			} else {
				customName.assign(reinterpret_cast<const char*>(bytes.data() + pos), titleLength);
				if (!IsValidCustomName(customName)) {
					result.invalidFormat = true;
				}
				pos += titleLength;
			}
		}
	}

	if (result.checksumFailed || result.unknownVersion || result.invalidFormat) {
		return result;
	}

	CrimsonConfigGameplay config = CrimsonGameModes::GetCurrentPreset(result.baseMode);
	config.GameMode.preset = result.baseMode;

	WalkedSettings walk = WalkSettings(config);
	std::unordered_map<uint32, size_t> keyToIndex;
	keyToIndex.reserve(walk.leaves.size());

	for (size_t i = 0; i < walk.leaves.size(); ++i) {
		keyToIndex.emplace(walk.leaves[i].key, i);
	}

	uint32 appliedCount = 0;
	uint32 unknownCount = 0;
	uint32 outOfRangeCount = 0;

	while (pos < end) {
		if (end - pos < 3) {
			result.invalidFormat = true;
			return result;
		}

		const uint32 header = static_cast<uint32>(bytes[pos])
			| (static_cast<uint32>(bytes[pos + 1]) << 8)
			| (static_cast<uint32>(bytes[pos + 2]) << 16);
		pos += 3;

		const uint32 key = header & KEY_MASK;
		const uint8 sizeClass = static_cast<uint8>((header >> 22) & 0x03);

		if (sizeClass == SIZECLASS::TWO_BYTE || sizeClass == 3) {
			result.invalidFormat = true;
			return result;
		}

		const size_t payloadSize = (sizeClass == SIZECLASS::ONE_BYTE) ? 1 : 4;
		if (end - pos < payloadSize) {
			result.invalidFormat = true;
			return result;
		}

		uint32 raw = 0;
		if (sizeClass == SIZECLASS::ONE_BYTE) {
			raw = bytes[pos];
		} else {
			raw = ReadU32LE(&bytes[pos]);
		}
		pos += payloadSize;

		auto it = keyToIndex.find(key);
		if (it == keyToIndex.end()) {
			++unknownCount;
			continue;
		}

		SettingLeaf& leaf = walk.leaves[it->second];
		if (!ApplyLeafValue(leaf, sizeClass, raw)) {
			++outOfRangeCount;
			continue;
		}

		++appliedCount;
	}

	result.ok = true;
	result.changedCount = appliedCount;
	result.unknownCount = unknownCount;
	result.outOfRangeCount = outOfRangeCount;
	result.config = config;
	result.canonicalCode = Encode(config, result.actorEnable);
	result.customName = customName;
	return result;
}

bool Canonicalize(const std::string& text, std::string& outCode, DecodeResult* outResult) {
	DecodeResult result = Decode(text);

	if (outResult) {
		*outResult = result;
	}

	if (!result.ok) {
		return false;
	}

	outCode = result.canonicalCode;
	return !outCode.empty();
}

const char* GetBaseModeName(uint8 baseMode) {
	switch (baseMode) {
	case 0:
		return "VANILLA MODE";
	case 1:
		return "STYLE SWITCHER MODE";
	case 2:
		return "CRIMSON MODE";
	default:
		return "UNKNOWN";
	}
}

}
