#include <iostream>
#include <vector>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include "Vars.hpp"
#include "Config.hpp"
#include "CrimsonFileHandling.hpp"
#include "File.hpp"
#include "HUD.hpp"

namespace fs = std::filesystem;

namespace Paths {
	const char* assets = "Crimson\\assets";
	const char* config = "Crimson\\configs";
	const char* sounds = "Crimson\\sound";
	const char* musicSwitcher = "Crimson\\musicswitcher";
	const char* huds = "Crimson\\huds";
	const char* styleRanks = "Crimson\\assets\\styleranks";
	const char* buttons = "Crimson\\assets\\buttons";
	const char* titlescreens = "Crimson\\titlescreens";
	const char* visualStylesPreviews = "Crimson\\assets\\visualstylepreviews";
	const char* cameraPreviews = "Crimson\\assets\\camerapreviews";
	const char* weaponwheel = "Crimson\\weaponwheel";
	const char* internalPacs = "Crimson\\pacs";
	const char* gameMods = "data\\dmc3\\GData.afs";
}

namespace CrimsonFiles {
std::vector<std::string> HUDdirectories;
std::vector<std::string> StyleRanksdirectories;
std::vector<std::string> StyleRanksAccoladesdirectories;

std::vector<std::string> GetDirectories(std::string path) {
	std::vector<std::string> directories;

	if (fs::exists(path) && fs::is_directory(path)) {
		for (const auto& entry : fs::directory_iterator(path)) {
			if (entry.is_directory()) {
				directories.push_back(entry.path().filename().string());
			}
		}
	}
	return directories;
}

std::vector<std::string> GetFiles(const std::string& path) {
	std::vector<std::string> files;
	try {
		if (fs::exists(path) && fs::is_directory(path)) {
			for (const auto& entry : fs::directory_iterator(path)) {
				if (entry.is_regular_file()) {
					files.push_back(entry.path().filename().string());
				}
			}
		}
	} catch (const fs::filesystem_error& e) {
		const char* errorMsg = e.what();
		Log(errorMsg);
	}
	return files;
}

bool IsCrimsonHUD2(const std::string& hudName) {
	return hudName == CRIMSON_HUD2_NAME;
}

bool HudUsesPositionings(const std::string& hudName) {
	return hudName != CLASSIC_HUD_NAME && !IsCrimsonHUD2(hudName);
}

std::string PacHUDName(const std::string& hudName) {
	return IsCrimsonHUD2(hudName) ? std::string("Crimson HUD") : hudName;
}

void GetHUDsDirectories() {
	HUDdirectories = GetDirectories(Paths::huds);

	if (std::find(HUDdirectories.begin(), HUDdirectories.end(), CRIMSON_HUD2_NAME) == HUDdirectories.end()) {
		auto crimsonHUD = std::find(HUDdirectories.begin(), HUDdirectories.end(), "Crimson HUD");
		HUDdirectories.insert(crimsonHUD == HUDdirectories.end() ? HUDdirectories.end() : crimsonHUD + 1, CRIMSON_HUD2_NAME);
	}
}

void GetStyleRanksDirectories() {
	StyleRanksdirectories = GetDirectories(Paths::styleRanks);
}

void GetStyleRanksAccoladesDirectories() {
	std::string styleRanksAccoladesPath = Paths::styleRanks + (std::string)"\\" + activeCrimsonConfig.CrimsonHudAddons.selectedStyleRanks + "\\";
	StyleRanksAccoladesdirectories = GetDirectories(styleRanksAccoladesPath.c_str());
}

bool LoadSinglePAC(const std::string& filePath, byte8*& outPtr) {
	outPtr = nullptr;

	HANDLE file = OpenFile(filePath.c_str(), FileFlags_Read);
	if (file == INVALID_HANDLE_VALUE) {
		Log("LoadSinglePAC: OpenFile failed. %s", filePath.c_str());
		return false;
	}

	uint64 size = GetFileSize(file);
	if (size == 0) {
		CloseFile(file);
		return false;
	}

	byte8* dest = HighAlloc(size);
	if (!dest) {
		Log("LoadSinglePAC: HighAlloc failed.");
		CloseFile(file);
		return false;
	}

	if (!LoadFile(file, size, dest, 0)) {
		Log("LoadSinglePAC: LoadFile failed.");
		Free(dest);
		CloseFile(file);
		return false;
	}

	CloseFile(file);

	AdjustPointers(dest);

	outPtr = dest;
	return true;
}

void FreeDynamicHUD() {
	if (g_dynamicHUD_id100) {
		Free(g_dynamicHUD_id100);
		g_dynamicHUD_id100 = nullptr;
	}
	if (g_dynamicHUD_id100V) {
		Free(g_dynamicHUD_id100V);
		g_dynamicHUD_id100V = nullptr;
	}
}

bool ApplySelectedHUD(const std::string& selectedHUD) {
	// Free any previously loaded dynamic HUD
	FreeDynamicHUD();

	const std::string hudName = PacHUDName(selectedHUD);

	// Crimson HUD and Classic HUD don't use dynamic loading
	if (hudName == "Crimson HUD" || hudName == "Classic HUD") {
		return true;
	}

	std::string basePath = std::string(Paths::huds) + "\\" + hudName + "\\";

	// Load id100.pac (required)
	std::string id100Path = basePath + "id100.pac";
	LoadSinglePAC(id100Path, g_dynamicHUD_id100);

	// Load id100V.pac (optional — may not exist for some HUDs)
	std::string id100VPath = basePath + "id100V.pac";
	LoadSinglePAC(id100VPath, g_dynamicHUD_id100V);

	return (g_dynamicHUD_id100 != nullptr);
}

void CopyHUDFilePactoGameFolder() {
	std::string hudName = PacHUDName(activeCrimsonConfig.HudOptions.selectedHUD);

	struct CopyTask {
		std::string srcDir;
		std::string srcName;
		std::string dstName;
	};

	std::vector<CopyTask> tasks;

	// Always copy both Crimson HUD and Classic HUD files into the game folder
	tasks.push_back({std::string(Paths::huds) + "\\Crimson HUD", "id100.pac",  "newCrimsonHUD1_0_id_100.pac"});
	tasks.push_back({std::string(Paths::huds) + "\\Crimson HUD", "id100V.pac", "newCrimsonHUD1_0_id_100V.pac"});
	tasks.push_back({std::string(Paths::huds) + "\\Classic HUD", "id100.pac",  "id100.pac"});
	tasks.push_back({std::string(Paths::huds) + "\\Classic HUD", "id100V.pac", "id100V.pac"});

	// If a custom HUD is selected, also copy its files alongside the official ones
	if (hudName != "Crimson HUD" && hudName != "Classic HUD") {
		std::string safeName = hudName;
		for (auto& c : safeName) {
			if (c == ' ' || c == '\\' || c == '/' || c == ':' ||
				c == '*' || c == '?' || c == '"' || c == '<' ||
				c == '>' || c == '|') {
				c = '_';
			}
		}
		std::string prefix = "newCustomHUD_" + safeName;
		tasks.push_back({std::string(Paths::huds) + "\\" + hudName, "id100.pac",  prefix + "_id_100.pac"});
		tasks.push_back({std::string(Paths::huds) + "\\" + hudName, "id100V.pac", prefix + "_id_100V.pac"});
	}

	for (const auto& task : tasks) {
		std::vector<std::string> srcFiles = GetFiles(task.srcDir);

		// Case-insensitive filename matching
		auto it = std::find_if(srcFiles.begin(), srcFiles.end(),
			[&](const std::string& file) {
				if (file.size() != task.srcName.size()) return false;
				return std::equal(file.begin(), file.end(), task.srcName.begin(),
					[](char a, char b) {
						return std::tolower(static_cast<unsigned char>(a)) ==
						       std::tolower(static_cast<unsigned char>(b));
					});
			});

		if (it != srcFiles.end()) {
			// Use the actual filename from disk for the source path
			fs::path sourceFile = task.srcDir + "\\" + *it;
			fs::path destinationFile = std::string(Paths::gameMods) + "\\" + task.dstName;

			try {
				fs::copy_file(sourceFile, destinationFile, fs::copy_options::overwrite_existing);

				std::cout << "HUD File copied successfully! " << "(" << task.dstName << ")" << std::endl;
			} catch (const fs::filesystem_error& e) {
				std::cerr << "Filesystem error: " << e.what() << std::endl;
				std::cerr << "Error code: " << e.code() << std::endl;
				std::cerr << "Source: " << e.path1() << std::endl;
				std::cerr << "Destination: " << e.path2() << std::endl;
			} catch (const std::exception& e) {
				std::cerr << "Standard exception: " << e.what() << std::endl;
			} catch (...) {
				std::cerr << "Unknown exception caught!" << std::endl;
			}
		}
	}
}

namespace Pac {
	uint16 ReadU16(const byte8* addr) {
		uint16 value;
		std::memcpy(&value, addr, sizeof(value));
		return value;
	}

	void WriteU16(byte8* addr, uint16 value) {
		std::memcpy(addr, &value, sizeof(value));
	}

	// A pac entry runs from its offset up to the next one, or to the end of the file for the last entry.
	bool GetEntry(uint64 cacheFile, uint32 index, byte8*& data, uint32& size) {
		auto& file = File_staticFiles[cacheFile];
		data       = file[index];
		if (!data) {
			return false;
		}
		auto& archive = *reinterpret_cast<ArchiveMetadata*>(file.addr);
		uint32 start  = archive.fileOffs[index];
		uint32 end    = static_cast<uint32>(file.size);
		for (uint32 other = 0; other < archive.fileCount; other++) {
			if (archive.fileOffs[other] > start && archive.fileOffs[other] < end) {
				end = archive.fileOffs[other];
			}
		}
		if (end <= start) {
			return false;
		}
		size = end - start;
		return true;
	}

	bool GetMotionTables(uint64 cacheFile, MotionTables& tables) {
		byte8* entry     = nullptr;
		uint32 entrySize = 0;
		if (!GetEntry(cacheFile, MOTION_TABLES_ENTRY, entry, entrySize)) {
			return false;
		}
		auto entryEnd       = entry + entrySize;
		auto chunkHeader    = entry + ReadU16(entry);
		auto skeletonHeader = entry + ReadU16(entry + 2);
		tables.chunk        = chunkHeader + ReadU16(chunkHeader);
		tables.skeleton     = skeletonHeader + ReadU16(skeletonHeader);
		if (tables.chunk >= skeletonHeader || tables.skeleton >= entryEnd) {
			return false;
		}
		tables.chunkSize    = static_cast<uint32>(skeletonHeader - tables.chunk);
		tables.skeletonSize = static_cast<uint32>(entryEnd - tables.skeleton);
		return true;
	}

	uint32 GetGroupCount(const byte8* table, uint32 tableSize) {
		uint32 count = 0;
		while ((count + 1) * 2 <= tableSize && ReadU16(table + count * 2) != GROUP_TABLE_END) {
			count++;
		}
		return count;
	}

	// Groups can share a block, so one runs up to the next larger group offset.
	bool GetGroupBlock(const byte8* table, uint32 tableSize, uint32 group, uint32& start, uint32& size) {
		uint32 count = GetGroupCount(table, tableSize);
		if (group >= count) {
			return false;
		}
		start      = ReadU16(table + group * 2);
		uint32 end = tableSize;
		for (uint32 index = 0; index < count; index++) {
			uint32 offset = ReadU16(table + index * 2);
			if (offset > start && offset < end) {
				end = offset;
			}
		}
		if (start >= end) {
			return false;
		}
		size = end - start;
		return true;
	}

	bool GetBlockEntries(const byte8* block, uint32 size, std::vector<uint32>& entries) {
		if (size < 2) {
			return false;
		}
		uint32 count = ReadU16(block) / 2;
		if (count * 2 > size) {
			return false;
		}
		for (uint32 index = 0; index < count; index++) {
			uint32 offset = ReadU16(block + index * 2);
			if (offset == GROUP_TABLE_END) {
				continue;
			}
			if (offset >= size) {
				return false;
			}
			entries.push_back(offset);
		}
		std::sort(entries.begin(), entries.end());
		entries.erase(std::unique(entries.begin(), entries.end()), entries.end());
		return true;
	}

	uint32 GetChunkSize(uint8 opcode) {
		switch (opcode) {
		case 0x00: return 6;
		case 0x01: return 8;
		case 0x02: return 4;
		case 0x03:
		case 0x04: return 6;
		case 0x05:
		case 0x06:
		case 0x07:
		case 0x08: return 2;
		case 0x20: return 4;
		case 0x21: return 2;
		case 0x22: return 6;
		case 0x23: return 2;
		case 0x24: return 4;
		}
		if (opcode >= 0x10 && opcode <= 0x1F) {
			return 4 + 2 * (opcode - 0x0F);
		}
		return 0;
	}
}

}


