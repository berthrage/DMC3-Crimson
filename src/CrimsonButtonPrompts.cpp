#include <algorithm>
#include <cstddef>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <vector>

#include "Core/Core.hpp"
#include "Vars.hpp"
#include "CrimsonButtonPrompts.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonReversedCalls.hpp"
#include "File.hpp"

namespace fs = std::filesystem;

namespace CrimsonButtonPrompts {

// We point the game's font and menu prompt textures at our own DDS buffers, so the files can be
// bigger than the stock 256x256. The font slot on disk is a fixed 0x10400 bytes, we never write
// the font there anymore.

std::vector<std::string> names;
static std::mutex s_textureMutex;
// Never erased, the game keeps raw pointers into these
static std::map<std::string, std::vector<byte8>> s_ddsCache;
static const std::vector<byte8>* s_fontDds = nullptr;
static const std::vector<byte8>* s_menuDds = nullptr;

constexpr uintptr_t FONT_TM2_BUFFER    = 0xCAC9B0;
constexpr uintptr_t RESOURCE_TABLE     = 0xC99D30;
constexpr uintptr_t RESOURCE_FIRST     = 0x581A2A;
constexpr uintptr_t RESOURCE_COUNT     = 0x581A1A;
constexpr uintptr_t GFX_TEXTURE_VTABLE = 0x4C5388;

constexpr uint32 SLOT_STRIDE = 0x48;
constexpr uint32 SLOT_STATE  = 4;
constexpr uint32 SLOT_ENTRY  = 0x18;
constexpr uint32 SLOT_DATA   = 0x20;

// The tm2 holds a gfxTexture object with the DDS right behind it
constexpr uint64 DDS_OFFSET = 0x70;

// Subfile 6 of id440.pac is the prompt texture, its object sits 0x800 into the subfile
constexpr uint32 PAC_SUBFILE       = 6;
constexpr uint64 PAC_OBJECT_OFFSET = 0x800;

constexpr const char* PAC_PATH = "id\\id400\\id440.pac";

constexpr byte8 DDS_MAGIC[4] = {'D', 'D', 'S', ' '};

static bool ReadWholeFile(const fs::path& path, std::vector<byte8>& buffer) {
	std::ifstream file(path, std::ios::binary | std::ios::ate);
	if (!file) {
		Log("Button prompts: couldn't open %s", path.string().c_str());
		return false;
	}

	auto end = static_cast<std::streamoff>(file.tellg());
	if (end <= 0) {
		Log("Button prompts: %s is empty", path.string().c_str());
		return false;
	}

	auto size = static_cast<uint64>(end);
	buffer.resize(size);
	file.seekg(0);
	file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(size));
	if (!file) {
		Log("Button prompts: couldn't read %s", path.string().c_str());
		return false;
	}
	return true;
}

static uint32 ReadU32(const byte8* data) {
	uint32 value;
	std::memcpy(&value, data, sizeof(value));
	return value;
}

static bool ValidDds(const byte8* data, size_t size) {
	if (size < 0x80 || std::memcmp(data, DDS_MAGIC, sizeof(DDS_MAGIC)) != 0 ||
		ReadU32(data + 4) != 124 || ReadU32(data + 76) != 32) {
		return false;
	}

	auto width  = ReadU32(data + 16);
	auto height = ReadU32(data + 12);
	if (width != height || width < 256 || width > 2048 || (width & (width - 1)) != 0) {
		return false;
	}

	uint32 headerSize;
	uint32 blockBytes;
	if (std::memcmp(data + 84, "DXT1", 4) == 0) {
		headerSize = 0x80;
		blockBytes = 8;
	}
	else if (std::memcmp(data + 84, "DXT3", 4) == 0 || std::memcmp(data + 84, "DXT5", 4) == 0) {
		headerSize = 0x80;
		blockBytes = 16;
	}
	else if (std::memcmp(data + 84, "DX10", 4) == 0) {
		if (size < 0x94 || ReadU32(data + 132) != 3 || ReadU32(data + 140) != 1) {
			return false;
		}
		auto format = ReadU32(data + 128);
		if (format == 71) {
			blockBytes = 8;
		}
		else if (format == 74 || format == 77 || format == 98) {
			blockBytes = 16;
		}
		else {
			return false;
		}
		headerSize = 0x94;
	}
	else {
		return false;
	}

	// Mips are fine, only the base level has to fit
	auto blocks = static_cast<size_t>(width / 4) * (height / 4);
	return size >= headerSize + blocks * blockBytes;
}

static const std::vector<byte8>* LoadDds(const fs::path& path, bool isTm2) {
	auto name = path.filename().string();
	auto cached = s_ddsCache.find(path.string());
	if (cached != s_ddsCache.end()) {
		return &cached->second;
	}

	std::vector<byte8> file;
	if (!ReadWholeFile(path, file)) {
		return nullptr;
	}

	size_t offset = 0;
	if (isTm2) {
		// The game keeps its own header, only the DDS behind it matters
		if (file.size() < DDS_OFFSET + 0x80) {
			Log("Button prompts: invalid DDS in %s", name.c_str());
			return nullptr;
		}
		offset = DDS_OFFSET;
	}
	if (!ValidDds(file.data() + offset, file.size() - offset)) {
		Log("Button prompts: invalid %s", name.c_str());
		return nullptr;
	}

	auto& dds = s_ddsCache[path.string()];
	dds.assign(file.begin() + offset, file.end());
	return &dds;
}

static void PointTexture(GfxTexture* texture, const std::vector<byte8>& dds, bool recreate) {
	// vtable stays 0 until the fixup builds the object, the detour calls us after it
	if (!texture || texture->vtable != static_cast<void*>(appBaseAddr + GFX_TEXTURE_VTABLE) ||
		!texture->textureData) {
		return;
	}

	texture->textureData->data = const_cast<byte8*>(dds.data());
	texture->textureData->size = static_cast<uint32>(dds.size());

	if (!recreate || !texture->d3dTexture) {
		return;
	}

	CrimsonReversedCalls::GfxTextureRelease_sub_1400465E0(texture);
	if (!CrimsonReversedCalls::GfxTextureCreate_sub_140046AF0(texture)) {
		Log("Button prompts: couldn't recreate the loaded texture");
	}
}

static void VisitPacTextures(GfxTexture* wanted, const std::vector<byte8>& dds, bool recreate) {
	auto table = appBaseAddr + RESOURCE_TABLE;
	auto first = *reinterpret_cast<uint16*>(appBaseAddr + RESOURCE_FIRST);
	auto count = *reinterpret_cast<uint16*>(appBaseAddr + RESOURCE_COUNT);

	for (uint32 index = first; index < static_cast<uint32>(first + count); index++) {
		auto slot  = table + (index * SLOT_STRIDE);
		auto state = *reinterpret_cast<uint32*>(slot + SLOT_STATE);
		if (!state) {
			continue;
		}

		auto entry = *reinterpret_cast<byte8**>(slot + SLOT_ENTRY);
		if (entry < appBaseAddr || entry >= (appBaseAddr + appSize)) {
			continue;
		}

		auto path = *reinterpret_cast<const char**>(entry + 8);
		if (!path) {
			continue;
		}
		auto pathAddr = reinterpret_cast<byte8*>(const_cast<char*>(path));
		if (pathAddr < appBaseAddr || pathAddr >= (appBaseAddr + appSize)) {
			continue;
		}
		// The other language variants use their own pacs, they keep the shipped prompts
		if (std::strcmp(path, PAC_PATH) != 0) {
			continue;
		}

		auto archive = *reinterpret_cast<byte8**>(slot + SLOT_DATA);
		if (!archive || !IsArchive(archive)) {
			continue;
		}

		auto& metadata = *reinterpret_cast<ArchiveMetadata*>(archive);
		if (metadata.fileCount <= PAC_SUBFILE) {
			continue;
		}

		auto texture = reinterpret_cast<GfxTexture*>(archive + metadata.fileOffs[PAC_SUBFILE] + PAC_OBJECT_OFFSET);
		if (!wanted || wanted == texture) {
			PointTexture(texture, dds, recreate);
		}
	}
}

extern "C" void ButtonPromptTextureLoad(GfxTexture* texture) {
	std::lock_guard<std::mutex> lock(s_textureMutex);
	auto fontTexture = *reinterpret_cast<GfxTexture**>(appBaseAddr + FONT_TM2_BUFFER);
	if (texture == fontTexture) {
		if (s_fontDds) {
			PointTexture(texture, *s_fontDds, false);
		}
	}
	else if (s_menuDds) {
		VisitPacTextures(texture, *s_menuDds, false);
	}
}

// Not under s_textureMutex on purpose, Apply can sit on it for a while
void Scan() {
	std::vector<std::string> found;

	try {
		for (const auto& entry : fs::directory_iterator(Paths::buttons)) {
			if (!entry.is_directory()) {
				continue;
			}
			auto folder = entry.path();
			// Only folders with both the font and the menu prompt are usable
			auto font = fs::is_regular_file(folder / "i001_90.dds") || fs::is_regular_file(folder / "i001_90.tm2");
			auto menu = fs::is_regular_file(folder / "id440_006_000.dds");
			if (font && menu) {
				found.push_back(folder.filename().string());
			}
		}
	} catch (const fs::filesystem_error& e) {
		Log("Button prompts: couldn't scan %s. %s", Paths::buttons, e.what());
		return;
	}

	// Keep the old list when the folder is missing or empty, the combo should never go empty
	if (found.empty()) {
		return;
	}

	std::sort(found.begin(), found.end());
	names = std::move(found);
}

bool Apply(const std::string& name) {
	// "PlayStation" is the old saved value, it maps to the PlayStation 4 folder when installed
	auto selected = name == "PlayStation" &&
		std::find(names.begin(), names.end(), "PlayStation 4") != names.end() ? "PlayStation 4" : name;
	if (std::find(names.begin(), names.end(), selected) == names.end()) {
		Log("Button prompts: unknown selection %s", name.c_str());
		return false;
	}
	auto source = fs::path(Paths::buttons) / selected;

	// The plain dds wins, the tm2 is the old layout
	auto fontPath = source / "i001_90.dds";
	std::error_code error;
	if (!fs::is_regular_file(fontPath, error)) {
		fontPath = source / "i001_90.tm2";
	}

	auto fontDds = LoadDds(fontPath, fontPath.extension() == ".tm2");
	auto menuDds = LoadDds(source / "id440_006_000.dds", false);
	if (!fontDds || !menuDds) {
		return false;
	}

	std::lock_guard<std::mutex> lock(s_textureMutex);
	s_fontDds = fontDds;
	s_menuDds = menuDds;
	PointTexture(*reinterpret_cast<GfxTexture**>(appBaseAddr + FONT_TM2_BUFFER), *s_fontDds, true);
	VisitPacTextures(nullptr, *s_menuDds, true);
	return true;
}

}
