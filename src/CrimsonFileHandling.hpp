#include <vector>
#include "Core/DataTypes.hpp"

#ifndef PATHS_H  
#define PATHS_H

namespace Paths {
	extern const char* assets;
	extern const char* config;
	extern const char* sounds;
	extern const char* musicSwitcher;
	extern const char* huds;
	extern const char* styleRanks;
	extern const char* buttons;
	extern const char* titlescreens;
	extern const char* visualStylesPreviews;
	extern const char* cameraPreviews;
	extern const char* weaponwheel;
	extern const char* internalPacs;
	extern const char* gameMods;
}

namespace CrimsonFiles {
	// Crimson HUD 2.0 has no pac folder: it is drawn through ImGui and keeps Crimson HUD 1.0's pacs for everything else.
	constexpr const char* CRIMSON_HUD2_NAME = "Crimson HUD 2.0";
	constexpr const char* CRIMSON_HUD_NAME  = "Crimson HUD";
	constexpr const char* CLASSIC_HUD_NAME  = "Classic HUD";

	extern std::vector<std::string> HUDdirectories;
	extern std::vector<std::string> StyleRanksdirectories;
	extern std::vector<std::string> StyleRanksAccoladesdirectories;

	std::vector<std::string> GetDirectories(std::string path);
	std::vector<std::string> GetFiles(const std::string& path);
	void GetHUDsDirectories();
	void GetStyleRanksDirectories();
	void GetStyleRanksAccoladesDirectories();
	void CopyHUDFilePactoGameFolder();
	void FreeDynamicHUD();
	bool ApplySelectedHUD(const std::string& hudName);
	bool LoadSinglePAC(const std::string& filePath, byte8*& outPtr);
	bool IsCrimsonHUD2(const std::string& hudName);
	// Classic HUD and Crimson HUD 2.0 use the game's own element positions.
	bool HudUsesPositionings(const std::string& hudName);
	std::string PacHUDName(const std::string& hudName);

	// Readers for the motion / collision entries of a cached .pac.
	namespace Pac {
		// Motion entry 5 holds two tables of u16 offsets by group then index, the chunk streams and the
		// skeleton records the streams' bind chunks name.
		constexpr uint32 MOTION_TABLES_ENTRY     = 5;
		constexpr uint32 COLLISION_RECORDS_ENTRY = 6;
		constexpr uint32 COLLISION_SHAPES_ENTRY  = 7;
		constexpr uint32 COLLISION_SHAPE_SIZE    = 0x50;
		constexpr uint32 GROUP_TABLE_END         = 0xFFFF;

		struct MotionTables {
			byte8* chunk         = nullptr;
			uint32 chunkSize     = 0;
			byte8* skeleton      = nullptr;
			uint32 skeletonSize  = 0;
		};

		uint16 ReadU16(const byte8* addr);
		void WriteU16(byte8* addr, uint16 value);
		bool GetEntry(uint64 cacheFile, uint32 index, byte8*& data, uint32& size);
		bool GetMotionTables(uint64 cacheFile, MotionTables& tables);
		uint32 GetGroupCount(const byte8* table, uint32 tableSize);
		bool GetGroupBlock(const byte8* table, uint32 tableSize, uint32 group, uint32& start, uint32& size);
		bool GetBlockEntries(const byte8* block, uint32 size, std::vector<uint32>& entries);
		uint32 GetChunkSize(uint8 opcode);
	}
}

#endif