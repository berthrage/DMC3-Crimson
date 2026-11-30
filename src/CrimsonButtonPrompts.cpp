#include <cstddef>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

#include "Core/Core.hpp"
#include "Vars.hpp"
#include "CrimsonButtonPrompts.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonReversedCalls.hpp"
#include "File.hpp"

namespace fs = std::filesystem;

namespace CrimsonButtonPrompts {

// The button glyphs come from two files the game reads out of GData.afs, the font sheet (i001_90.tm2) and the
// tutorial prompts (id440.pac). We keep a folder per variant, copy the chosen one into the game folder and also
// swap the DDS inside whatever the game already has loaded, so picking one in the menu applies right away.

std::vector<std::string> names = {"Xbox", "PlayStation"};

constexpr uintptr_t FONT_TM2_BUFFER    = 0xCAC9B0;
constexpr uintptr_t RESOURCE_TABLE     = 0xC99D30;
constexpr uintptr_t RESOURCE_FIRST     = 0x581A2A;
constexpr uintptr_t RESOURCE_COUNT     = 0x581A1A;
constexpr uintptr_t GFX_TEXTURE_VTABLE = 0x4C5388;

constexpr uint32 SLOT_STRIDE = 0x48;
constexpr uint32 SLOT_STATE  = 4;
constexpr uint32 SLOT_ENTRY  = 0x18;
constexpr uint32 SLOT_DATA   = 0x20;

// Both files hold a gfxTexture object with the DDS right behind it
constexpr uint64 DDS_OFFSET   = 0x70;
constexpr uint32 DDS_SIZE     = 0x10080;
constexpr uint16 TEXTURE_SIZE = 256;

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
	return true;
}

static bool TakeDds(const std::vector<byte8>& file, uint64 offset, std::vector<byte8>& dds) {
	if (offset + DDS_SIZE > file.size()) {
		return false;
	}
	if (std::memcmp(file.data() + offset, DDS_MAGIC, sizeof(DDS_MAGIC)) != 0) {
		return false;
	}

	auto first = file.begin() + static_cast<ptrdiff_t>(offset);
	dds.assign(first, first + static_cast<ptrdiff_t>(DDS_SIZE));
	return true;
}

static bool ReadFontDds(const fs::path& folder, std::vector<byte8>& dds) {
	std::vector<byte8> file;
	if (!ReadWholeFile(folder / "i001_90.tm2", file)) {
		return false;
	}
	if (!TakeDds(file, DDS_OFFSET, dds)) {
		Log("Button prompts: no DDS in i001_90.tm2");
		return false;
	}
	return true;
}

static bool ReadPacDds(const fs::path& folder, std::vector<byte8>& dds) {
	std::vector<byte8> file;
	if (!ReadWholeFile(folder / "id440.pac", file)) {
		return false;
	}

	if (file.size() < offsetof(ArchiveMetadata, fileOffs) + (PAC_SUBFILE + 1) * sizeof(uint32) || !IsArchive(file.data())) {
		Log("Button prompts: id440.pac isn't a pac");
		return false;
	}

	auto& metadata = *reinterpret_cast<ArchiveMetadata*>(file.data());
	if (metadata.fileCount <= PAC_SUBFILE) {
		Log("Button prompts: id440.pac has no subfile %u", PAC_SUBFILE);
		return false;
	}

	auto ddsOffset = static_cast<uint64>(metadata.fileOffs[PAC_SUBFILE]) + PAC_OBJECT_OFFSET + DDS_OFFSET;
	if (!TakeDds(file, ddsOffset, dds)) {
		Log("Button prompts: no DDS in id440.pac");
		return false;
	}
	return true;
}

static void RefreshTexture(GfxTexture* texture, const std::vector<byte8>& dds) {
	if (!texture) {
		return;
	}
	if (texture->width != TEXTURE_SIZE || texture->height != TEXTURE_SIZE) {
		return;
	}

	auto payload = reinterpret_cast<byte8*>(texture) + DDS_OFFSET;
	if (std::memcmp(payload, DDS_MAGIC, sizeof(DDS_MAGIC)) != 0) {
		return;
	}

	std::memcpy(payload, dds.data(), dds.size());

	// vtable is 0 until the game builds the object, it reads the patched bytes then
	if (texture->vtable != static_cast<void*>(appBaseAddr + GFX_TEXTURE_VTABLE) || !texture->d3dTexture) {
		return;
	}

	CrimsonReversedCalls::GfxTextureRelease_sub_1400465E0(texture);
	CrimsonReversedCalls::GfxTextureCreate_sub_140046AF0(texture);
}

static void RefreshPacTextures(const std::vector<byte8>& dds) {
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
		RefreshTexture(texture, dds);
	}
}

void Apply(const std::string& name) {
	auto source      = fs::path(Paths::buttons) / name;
	auto destination = fs::path(Paths::gameMods);

	std::error_code error;
	fs::copy_file(source / "i001_90.tm2", destination / "i001_90.tm2", fs::copy_options::overwrite_existing, error);
	if (error) {
		Log("Button prompts: couldn't copy i001_90.tm2. %s", error.message().c_str());
	}

	fs::copy_file(source / "id440.pac", destination / "id440.pac", fs::copy_options::overwrite_existing, error);
	if (error) {
		Log("Button prompts: couldn't copy id440.pac. %s", error.message().c_str());
	}

	std::vector<byte8> dds;
	if (ReadFontDds(source, dds)) {
		RefreshTexture(*reinterpret_cast<GfxTexture**>(appBaseAddr + FONT_TM2_BUFFER), dds);
	}
	if (ReadPacDds(source, dds)) {
		RefreshPacTextures(dds);
	}
}

}
