#pragma once

#include <string>
#include <vector>
#include "CrimsonConfigGameplay.hpp"

namespace CrimsonGameModeCodes {

constexpr uint8 FORMAT_VERSION = 1;
constexpr uint8 FORMAT_VERSION_NAMED = 2;
constexpr uint32 KEY_MASK = 0x3FFFFF;

namespace SETTINGTYPE {
enum : uint8 {
	BOOL,
	UINT8,
	UINT32,
	FLOAT,
};
}

namespace SIZECLASS {
enum : uint8 {
	ONE_BYTE = 0,
	TWO_BYTE = 1,
	FOUR_BYTE = 2,
};
}

struct SettingLeaf {
	const char* path;
	uint8 type;
	void* ptr;
	uint32 key;
	uint8 sizeClass;
};

struct DecodeResult {
	bool ok = false;
	bool checksumFailed = false;
	bool unknownVersion = false;
	bool invalidFormat = false;
	uint8 version = 0;
	uint8 baseMode = 0;
	bool actorEnable = false;
	uint32 changedCount = 0;
	uint32 unknownCount = 0;
	uint32 outOfRangeCount = 0;
	CrimsonConfigGameplay config;
	std::string canonicalCode;
	std::string customName;
};

void SelfTest();

std::string Encode(const CrimsonConfigGameplay& config);
std::string Encode(const CrimsonConfigGameplay& config, bool actorEnable);
std::string EncodeForBaseMode(const CrimsonConfigGameplay& config, uint8 baseMode, bool actorEnable);
std::string EncodeForSharing(const CrimsonConfigGameplay& config, const std::string& customName);
DecodeResult Decode(const std::string& text);
bool Canonicalize(const std::string& text, std::string& outCode, DecodeResult* outResult = nullptr);
const char* GetBaseModeName(uint8 baseMode);

}
