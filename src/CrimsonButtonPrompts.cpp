#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <intrin.h>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "Core/Core.hpp"
#include "Vars.hpp"
#include "CrimsonButtonPrompts.hpp"
#include "CrimsonConfig.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonMouse.hpp"
#include "CrimsonMouseMenu.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonSDL.hpp"
#include "DMC3Input.hpp"
#include "File.hpp"
#include "Global.hpp"
#include "ImGui/imgui.h"
#include "ImGuiExtra.hpp"
#include "UI/Texture2DD3D11.hpp"
#include "Utility/Detour.hpp"
#include "stb_image.h"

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
static std::string s_appliedPack;
static std::string s_autoAttemptedPack;
static std::string s_promptsKey;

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
		if (format == 71 || format == 72) {
			blockBytes = 8;
		}
		else if (format == 74 || format == 75 || format == 77 || format == 78 || format == 98 || format == 99) {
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

static void ForEachPacTexture(const std::function<void(GfxTexture*)>& fn, int* matched = nullptr) {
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
		if (matched) {
			(*matched)++;
		}

		auto archive = *reinterpret_cast<byte8**>(slot + SLOT_DATA);
		if (!archive || !IsArchive(archive)) {
			continue;
		}

		auto& metadata = *reinterpret_cast<ArchiveMetadata*>(archive);
		if (metadata.fileCount <= PAC_SUBFILE) {
			continue;
		}

		fn(reinterpret_cast<GfxTexture*>(archive + metadata.fileOffs[PAC_SUBFILE] + PAC_OBJECT_OFFSET));
	}
}

static void VisitPacTextures(GfxTexture* wanted, const std::vector<byte8>& dds, bool recreate) {
	ForEachPacTexture([&](GfxTexture* texture) {
		if (!wanted || wanted == texture) {
			PointTexture(texture, dds, recreate);
		}
	});
}

// SRV -> resource id cache, every loaded pac texture is in here, not just id440
struct SrvTextureInfo {
	void* srv;
	std::string id;
	uint32 width;
	uint32 height;
};

static std::vector<SrvTextureInfo> s_srvTextures;
static uint64 s_srvTexturesFrame = ~0ull;
static uint64 s_panelFrame = 0;

static void QuerySrvSize(void* srv, uint32& width, uint32& height) {
	width = 0;
	height = 0;
	auto view = static_cast<ID3D11ShaderResourceView*>(srv);
	if (!view) {
		return;
	}
	ID3D11Resource* resource = nullptr;
	view->GetResource(&resource);
	if (!resource) {
		return;
	}
	D3D11_RESOURCE_DIMENSION dimension = D3D11_RESOURCE_DIMENSION_UNKNOWN;
	resource->GetType(&dimension);
	if (dimension == D3D11_RESOURCE_DIMENSION_TEXTURE2D) {
		D3D11_TEXTURE2D_DESC desc = {};
		static_cast<ID3D11Texture2D*>(resource)->GetDesc(&desc);
		width = desc.Width;
		height = desc.Height;
	}
	resource->Release();
}

static void RebuildSrvTextures() {
	s_srvTextures.clear();
	auto table = appBaseAddr + RESOURCE_TABLE;
	auto first = *reinterpret_cast<uint16*>(appBaseAddr + RESOURCE_FIRST);
	auto count = *reinterpret_cast<uint16*>(appBaseAddr + RESOURCE_COUNT);
	auto vtable = static_cast<void*>(appBaseAddr + GFX_TEXTURE_VTABLE);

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
		auto archive = *reinterpret_cast<byte8**>(slot + SLOT_DATA);
		if (!archive || !IsArchive(archive)) {
			continue;
		}

		auto& metadata = *reinterpret_cast<ArchiveMetadata*>(archive);
		for (uint32 fileIndex = 0; fileIndex < metadata.fileCount; fileIndex++) {
			auto fileOff = metadata.fileOffs[fileIndex];
			if (!fileOff) {
				continue;
			}
			auto texture = reinterpret_cast<GfxTexture*>(archive + fileOff + PAC_OBJECT_OFFSET);
			if (texture->vtable != vtable || !texture->shaderResourceView) {
				continue;
			}
			SrvTextureInfo info;
			info.srv = texture->shaderResourceView;
			info.id = std::string(path) + "#" + std::to_string(fileIndex);
			QuerySrvSize(info.srv, info.width, info.height);
			s_srvTextures.push_back(std::move(info));
		}
	}
}

static const SrvTextureInfo* FindSrvTexture(void* srv) {
	if (!srv) {
		return nullptr;
	}
	auto find = [&]() -> const SrvTextureInfo* {
		for (const auto& texture : s_srvTextures) {
			if (texture.srv == srv) {
				return &texture;
			}
		}
		return nullptr;
	};
	if (const SrvTextureInfo* found = find()) {
		return found;
	}
	// A bound SRV that isn't a loaded texture stays unknown until the next frame
	if (s_srvTexturesFrame == s_panelFrame) {
		return nullptr;
	}
	s_srvTexturesFrame = s_panelFrame;
	RebuildSrvTextures();
	return find();
}

const char* TextureIdForSrv(void* srv) {
	const SrvTextureInfo* info = FindSrvTexture(srv);
	return info ? info->id.c_str() : nullptr;
}

constexpr int MESH_CAPTURE_CAPACITY = 256;
constexpr int MESH_PROMPT_SRV_CAPACITY = 16;

// Just the deviceContext pointer at +0x10 of sRender
struct MenuRenderState {
	uint8 pad[0x10];
	ID3D11DeviceContext* deviceContext;
};

static MeshCaptureEntry s_meshCaptureBuilding[MESH_CAPTURE_CAPACITY];
static MeshCaptureEntry s_meshCaptureDrawn[MESH_CAPTURE_CAPACITY];
static int s_meshCaptureBuildingCount = 0;
static int s_meshCaptureDrawnCount = 0;
static void* s_meshPromptSrvs[MESH_PROMPT_SRV_CAPACITY];
static void* s_meshPromptSrvsDrawn[MESH_PROMPT_SRV_CAPACITY];
static GfxTexture* s_meshPromptTextures[MESH_PROMPT_SRV_CAPACITY];
static GfxTexture* s_meshPromptTexturesDrawn[MESH_PROMPT_SRV_CAPACITY];
static int s_meshPromptSrvCount = 0;
static int s_meshPromptSrvDrawnCount = 0;
static int s_meshPromptPacSlots = 0;
static int s_meshPromptValidTextures = 0;
static int s_meshPromptPacSlotsDrawn = 0;
static int s_meshPromptValidTexturesDrawn = 0;
static bool s_meshCaptureRefreshed = false;
static bool s_meshCaptureFrozen = false;
static uint64 s_meshCaptureStrides[9];

bool g_captureMenuMeshes = false;

static int CollectMenuPromptSrvs(void** out, int cap) {
	int count = 0;
	s_meshPromptPacSlots = 0;
	s_meshPromptValidTextures = 0;
	auto vtable = static_cast<void*>(appBaseAddr + GFX_TEXTURE_VTABLE);
	ForEachPacTexture([&](GfxTexture* texture) {
		if (texture && texture->vtable == vtable) {
			s_meshPromptValidTextures++;
		}
		if (count >= cap || !texture || texture->vtable != vtable || !texture->shaderResourceView) {
			return;
		}
		s_meshPromptTextures[count] = texture;
		out[count++] = texture->shaderResourceView;
	}, &s_meshPromptPacSlots);
	return count;
}

static void CopyVertexStream(uint8 out[4][16], const void* data, uint64 stride, uint32 vertexCount) {
	std::memset(out, 0, 4 * 16);
	if (!data || !stride) {
		return;
	}
	const int count = vertexCount < 4 ? static_cast<int>(vertexCount) : 4;
	const size_t bytes = stride < 16 ? static_cast<size_t>(stride) : 16;
	const auto source = static_cast<const byte8*>(data);
	for (int i = 0; i < count; i++) {
		std::memcpy(out[i], source + i * stride, bytes);
	}
}

void OnMeshPacketDrawn(int64 packet, const float* rect, int64 model, int meshIndex) {
	if (!g_captureMenuMeshes || s_meshCaptureFrozen) {
		return;
	}

	if (!s_meshCaptureRefreshed) {
		s_meshPromptSrvCount = CollectMenuPromptSrvs(s_meshPromptSrvs, MESH_PROMPT_SRV_CAPACITY);
		for (int slot = 0; slot < 9; slot++) {
			s_meshCaptureStrides[slot] = *reinterpret_cast<const uint64*>(appBaseAddr + 0xC0B410 + 0x1418 + 0x38 * slot);
		}
		s_meshCaptureRefreshed = true;
	}

	ID3D11ShaderResourceView* srvs[4] = {};
	auto render = reinterpret_cast<MenuRenderState*>(appBaseAddr + 0xC0B410);
	if (render->deviceContext) {
		render->deviceContext->PSGetShaderResources(0, 4, srvs);
	}

	int matchSlot = -1;
	for (int slot = 0; slot < 4 && matchSlot < 0; slot++) {
		for (int i = 0; i < s_meshPromptSrvCount; i++) {
			if (srvs[slot] && srvs[slot] == s_meshPromptSrvs[i]) {
				matchSlot = slot;
				break;
			}
		}
	}

	if (s_meshCaptureBuildingCount < MESH_CAPTURE_CAPACITY) {
		MeshCaptureEntry& entry = s_meshCaptureBuilding[s_meshCaptureBuildingCount++];
		entry = {};
		entry.packet = static_cast<uintptr_t>(packet);
		entry.srv0 = srvs[0];
		entry.matchSlot = matchSlot;
		if (srvs[0]) {
			ID3D11Resource* resource = nullptr;
			srvs[0]->GetResource(&resource);
			if (resource) {
				D3D11_RESOURCE_DIMENSION dimension = D3D11_RESOURCE_DIMENSION_UNKNOWN;
				resource->GetType(&dimension);
				if (dimension == D3D11_RESOURCE_DIMENSION_TEXTURE2D) {
					D3D11_TEXTURE2D_DESC desc = {};
					static_cast<ID3D11Texture2D*>(resource)->GetDesc(&desc);
					entry.texWidth = desc.Width;
					entry.texHeight = desc.Height;
					entry.texFormat = static_cast<uint32>(desc.Format);
				}
				resource->Release();
			}
		}
		entry.stride2 = s_meshCaptureStrides[2];
		entry.stride8 = s_meshCaptureStrides[8];
		if (rect) {
			for (int i = 0; i < 4; i++) {
				entry.rect[i] = rect[i];
			}
			entry.hasRect = true;
		}
		entry.renderKey = *reinterpret_cast<const uint32*>(appBaseAddr + 0x553010);
		entry.model = model;
		entry.meshIndex = meshIndex;

		if (packet) {
			const auto drawPacket = reinterpret_cast<const MeshDrawPacket*>(packet);
			entry.vertexCount = drawPacket->vertexCount;
			entry.indexCount = drawPacket->indexCount;
			entry.topology = drawPacket->topology;
			entry.flags = drawPacket->flags;
			CopyVertexStream(entry.stream2, drawPacket->stream2, s_meshCaptureStrides[2], drawPacket->vertexCount);
			CopyVertexStream(entry.stream8, drawPacket->stream8, s_meshCaptureStrides[8], drawPacket->vertexCount);
		}
	}

	for (int i = 0; i < 4; i++) {
		if (srvs[i]) {
			srvs[i]->Release();
		}
	}
}

const MeshCaptureEntry* GetMeshCapture(int& count) {
	count = s_meshCaptureDrawnCount;
	return s_meshCaptureDrawn;
}

const uint64* GetMeshCaptureStrides() {
	return s_meshCaptureStrides;
}

int GetMeshPromptSrvs(void* const*& out) {
	out = s_meshPromptSrvsDrawn;
	return s_meshPromptSrvDrawnCount;
}

int GetMeshPromptTextures(GfxTexture* const*& out) {
	out = s_meshPromptTexturesDrawn;
	return s_meshPromptSrvDrawnCount;
}

void GetMeshPromptDiag(int& pacSlots, int& validTextures) {
	pacSlots = s_meshPromptPacSlotsDrawn;
	validTextures = s_meshPromptValidTexturesDrawn;
}

void SetMeshCaptureFrozen(bool frozen) {
	s_meshCaptureFrozen = frozen;
}

bool GetMeshCaptureFrozen() {
	return s_meshCaptureFrozen;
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
	s_autoAttemptedPack.clear();
	s_promptsKey.clear();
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
	s_appliedPack = selected;
	return true;
}

constexpr uintptr_t CONFIRM_MASK_OFFSET = 0x553038; // dmc3.exe+553038
constexpr uintptr_t BACK_MASK_OFFSET    = 0x55303C; // dmc3.exe+55303C
constexpr uintptr_t INFO_MASK_OFFSET    = 0x55302C; // dmc3.exe+55302C

constexpr int MOUSE_MASK_COUNT = 5;
constexpr float FOOTER_OFFSET_1080P = 60.0f; // 60px at 1080p

struct PromptSheet {
	ImTextureID id = nullptr;
	std::unique_ptr<Texture2DD3D11> png;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> dds;
};

static PromptSheet s_prompts;
static std::unique_ptr<Texture2DD3D11> s_keyTexture;
static bool s_keyTried = false;
static std::unique_ptr<Texture2DD3D11> s_mouseTexture;
static bool s_mouseTried = false;
static std::unique_ptr<Texture2DD3D11> s_mouseMasks[MOUSE_MASK_COUNT];
static bool s_mouseMaskTried[MOUSE_MASK_COUNT] = {};

static std::unique_ptr<Texture2DD3D11> LoadPng(const fs::path& path) {
	if (!D3D11::device) {
		return nullptr;
	}
	std::error_code error;
	if (!fs::is_regular_file(path, error)) {
		const std::string reason = error ? error.message() : "file missing";
		Log("Button prompts: couldn't load %s (%s)", path.string().c_str(), reason.c_str());
		return nullptr;
	}
	auto texture = std::make_unique<Texture2DD3D11>(path.string().c_str(), D3D11::device);
	if (!texture->IsValid()) {
		const char* reason = stbi_failure_reason();
		Log("Button prompts: couldn't load %s. %s (%s)", path.string().c_str(), texture->GetLastError().c_str(), reason ? reason : "unknown");
		return nullptr;
	}
	return texture;
}

static std::unique_ptr<Texture2DD3D11> LoadPromptsSheet(const std::string& pack) {
	const fs::path path = fs::path(Paths::buttons) / pack / "prompts.png";
	auto texture = LoadPng(path);
	if (!texture) {
		return nullptr;
	}
	const int width = texture->GetWidth();
	const int height = texture->GetHeight();
	if (width != height || width < 256 || width > 2048 || (width & (width - 1)) != 0) {
		Log("Button prompts: %s is %dx%d, expected a square power-of-two from 256 to 2048", path.string().c_str(), width, height);
		return nullptr;
	}
	return texture;
}

static Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> CreateDdsSrv(const std::vector<byte8>& dds) {
	const byte8* data = dds.data();
	uint32 headerSize = 0x80;
	uint32 blockBytes = 16;
	DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
	if (std::memcmp(data + 84, "DXT1", 4) == 0) {
		format = DXGI_FORMAT_BC1_UNORM;
		blockBytes = 8;
	}
	else if (std::memcmp(data + 84, "DXT3", 4) == 0) {
		format = DXGI_FORMAT_BC2_UNORM;
	}
	else if (std::memcmp(data + 84, "DXT5", 4) == 0) {
		format = DXGI_FORMAT_BC3_UNORM;
	}
	else if (std::memcmp(data + 84, "DX10", 4) == 0) {
		format = static_cast<DXGI_FORMAT>(ReadU32(data + 128));
		headerSize = 0x94;
		if (format == DXGI_FORMAT_BC1_UNORM || format == DXGI_FORMAT_BC1_UNORM_SRGB) {
			blockBytes = 8;
		}
	}
	else {
		return nullptr;
	}

	const uint32 width = ReadU32(data + 16);
	const uint32 height = ReadU32(data + 12);
	const UINT blocksWide = static_cast<UINT>((width + 3) / 4);
	const UINT rowPitch = (blocksWide ? blocksWide : 1) * blockBytes;

	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = width;
	desc.Height = height;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = format;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_IMMUTABLE;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	D3D11_SUBRESOURCE_DATA initial = {};
	initial.pSysMem = data + headerSize;
	initial.SysMemPitch = rowPitch;

	Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
	HRESULT hr = D3D11::device->CreateTexture2D(&desc, &initial, &texture);
	if (FAILED(hr)) {
		Log("Button prompts: couldn't create the i001_90 texture (0x%08X)", hr);
		return nullptr;
	}

	D3D11_SHADER_RESOURCE_VIEW_DESC viewDesc = {};
	viewDesc.Format = format;
	viewDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	viewDesc.Texture2D.MipLevels = 1;

	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
	hr = D3D11::device->CreateShaderResourceView(texture.Get(), &viewDesc, &srv);
	if (FAILED(hr)) {
		Log("Button prompts: couldn't create the i001_90 view (0x%08X)", hr);
		return nullptr;
	}
	return srv;
}

static Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> LoadPromptsDds(const std::string& pack) {
	const fs::path folder = fs::path(Paths::buttons) / pack;
	auto path = folder / "i001_90.dds";
	std::error_code error;
	const bool isTm2 = !fs::is_regular_file(path, error);
	if (isTm2) {
		path = folder / "i001_90.tm2";
	}
	const auto* dds = LoadDds(path, isTm2);
	if (!dds) {
		return nullptr;
	}
	return CreateDdsSrv(*dds);
}

static bool LoadPrompts(PromptSheet& sheet, const std::string& pack) {
	if (auto png = LoadPromptsSheet(pack)) {
		sheet.id = png->GetTexture();
		sheet.png = std::move(png);
		return true;
	}
	if (auto srv = LoadPromptsDds(pack)) {
		sheet.id = srv.Get();
		sheet.dds = std::move(srv);
		return true;
	}
	return false;
}

static void LoadTextureOnce(std::unique_ptr<Texture2DD3D11>& texture, bool& tried, const fs::path& path) {
	if (tried || !D3D11::device) {
		return;
	}
	tried = true;
	texture = LoadPng(path);
}

static const PromptSheet* PromptsTexture(const std::string& pack, bool autoMode) {
	if (pack.empty()) {
		return nullptr;
	}
	const std::string key = (autoMode ? "auto:" : "manual:") + pack;
	if (s_promptsKey != key) {
		if (!D3D11::device) {
			return nullptr;
		}
		s_promptsKey = key;
		s_prompts = PromptSheet{};
		// Auto falls back to Xbox art when the mapped pack has no usable sheet
		if (!LoadPrompts(s_prompts, pack) && autoMode && pack != "Xbox") {
			LoadPrompts(s_prompts, "Xbox");
		}
	}
	return s_prompts.id ? &s_prompts : nullptr;
}

static Texture2DD3D11* KeyTexture() {
	LoadTextureOnce(s_keyTexture, s_keyTried, fs::path(Paths::buttons) / "Keyboard" / "key.png");
	return s_keyTexture.get();
}

static Texture2DD3D11* MouseTexture() {
	LoadTextureOnce(s_mouseTexture, s_mouseTried, fs::path(Paths::buttons) / "Mouse" / "mouse.png");
	return s_mouseTexture.get();
}

static const char* const MOUSE_MASK_FILES[MOUSE_MASK_COUNT] = {
	"mouse_left.png",
	"mouse_right.png",
	"mouse_middle.png",
	"mouse_back.png",
	"mouse_forward.png",
};

static Texture2DD3D11* MouseMaskTexture(int button) {
	if (button < 0 || button >= MOUSE_MASK_COUNT || !s_mouseTexture) {
		return nullptr;
	}
	if (!s_mouseMaskTried[button]) {
		if (!D3D11::device) {
			return nullptr;
		}
		s_mouseMaskTried[button] = true;
		const fs::path path = fs::path(Paths::buttons) / "Mouse" / MOUSE_MASK_FILES[button];
		auto mask = LoadPng(path);
		if (!mask) {
			return nullptr;
		}
		if (mask->GetWidth() != s_mouseTexture->GetWidth() || mask->GetHeight() != s_mouseTexture->GetHeight()) {
			Log("Button prompts: %s is %dx%d, expected %dx%d to match mouse.png", path.string().c_str(),
				mask->GetWidth(), mask->GetHeight(), s_mouseTexture->GetWidth(), s_mouseTexture->GetHeight());
			return nullptr;
		}
		s_mouseMasks[button] = std::move(mask);
	}
	return s_mouseMasks[button].get();
}

const char* AutoPackName() {
	const char* mapped = "Xbox";
	const int type = CrimsonSDL::ActiveGamepadType();
	if (type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5) {
		mapped = "PlayStation 4";
	}
	else if (type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO || type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT ||
		type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT || type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR) {
		mapped = "Switch";
	}

	auto installed = [](const char* name) {
		return std::find(names.begin(), names.end(), name) != names.end();
	};
	if (installed(mapped)) {
		return mapped;
	}
	if (installed("Xbox")) {
		return "Xbox";
	}
	return names.empty() ? mapped : names.front().c_str();
}

void UpdateAuto() {
	if (activeCrimsonConfig.System.buttonPrompts != "Auto") {
		s_autoAttemptedPack.clear();
		return;
	}
	if (names.empty()) {
		return;
	}
	if (CrimsonMouse::KeyboardLastUsed()) {
		return;
	}
	const char* pack = AutoPackName();
	if (s_autoAttemptedPack == pack) {
		return;
	}
	// Record the target before the applied check, so a failed family is retried after another family shows
	s_autoAttemptedPack = pack;
	if (s_appliedPack != pack) {
		Apply(pack);
	}
}

namespace {

struct DefaultScreenPromptSettings {
	const char* screen;
	bool visible;
	PromptMode mode;
	PromptGroupSettings groups[PROMPT_GROUP_COUNT];
	bool showConfirm;
	bool showBack;
	const char* tabLabel;
	const char* infoLabel;
	float scale;
	float offsetX;
	float offsetY;
};

constexpr DefaultScreenPromptSettings DEFAULT_SCREEN_PROMPT_SETTINGS[] = {
	{ "YESNO", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.115f, 350.000f, 0.000f },
	{ "TITLE", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 628.000f, 0.000f },
	{ "OPTIONS", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "PAUSE", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "PAUSE_CONFIRM", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "MEMCARD_YESNO", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDBright", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDControl", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDCustomGun", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Page", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDCustomGunV", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Page", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDCustomIndex", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDCustomIndexV", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDCustomItem", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Page", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDCustomSkill", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Category", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDCustomWeapon", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Category", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDDemoDigest", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDExtraInfo", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDGallery", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Category", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDGameOptions", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDGoldOrb", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDLanguage", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDMemoryCard", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDMissionStart", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, false, "Tab", "Info", 1.000f, -569.000f, 20.000f },
	{ "CUIDMisSelect", true, PromptMode::Hybrid, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Costume", "Info", 1.115f, 350.000f, 0.000f },
	{ "CUIDOption", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDResult", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDResultBP", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDScreen", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStatusFile", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Page", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStatusFileV", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Page", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStatusFileIpu", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStatusFileSec", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Category", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStatusIndex", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStatusItem", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Page", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStatusMap", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Page", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStatusWeapon", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Category", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStyleLvup", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStyleSelect", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Page", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDStyleSelectV", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Page", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDTotalRanking", true, PromptMode::Ours, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, false, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDTutorial", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Tab", "Info", 1.000f, 0.000f, 0.000f },
	{ "CUIDVergilWeapon", true, PromptMode::Game, { { true, PromptSource::Ours }, { false, PromptSource::Ours }, { false, PromptSource::Ours } }, true, true, "Page", "Info", 1.000f, 0.000f, 0.000f },
};

constexpr int DEFAULT_SCREEN_PROMPT_COUNT = static_cast<int>(sizeof(DEFAULT_SCREEN_PROMPT_SETTINGS) / sizeof(DEFAULT_SCREEN_PROMPT_SETTINGS[0]));

void CopyPromptLabel(char (&label)[32], const char* text) {
	std::snprintf(label, sizeof(label), "%s", text ? text : "");
}

void ApplyDefaultSettings(ScreenPromptSettings& settings, const DefaultScreenPromptSettings& defaults) {
	settings.screen = defaults.screen;
	settings.visible = defaults.visible;
	settings.mode = defaults.mode;
	for (int group = 0; group < PROMPT_GROUP_COUNT; group++) {
		settings.groups[group] = defaults.groups[group];
	}
	settings.showConfirm = defaults.showConfirm;
	settings.showBack = defaults.showBack;
	CopyPromptLabel(settings.tabLabel, defaults.tabLabel);
	CopyPromptLabel(settings.infoLabel, defaults.infoLabel);
	settings.scale = defaults.scale;
	settings.offsetX = defaults.offsetX;
	settings.offsetY = defaults.offsetY;
}

const DefaultScreenPromptSettings* FindDefaultSettings(const char* screen) {
	if (!screen) {
		return nullptr;
	}
	for (const auto& defaults : DEFAULT_SCREEN_PROMPT_SETTINGS) {
		if (std::strcmp(defaults.screen, screen) == 0) {
			return &defaults;
		}
	}
	return nullptr;
}

std::string EscapeCodeString(const char* text) {
	std::string out = "\"";
	for (; text && *text; text++) {
		switch (*text) {
		case '"': out += "\\\""; break;
		case '\\': out += "\\\\"; break;
		case '\n': out += "\\n"; break;
		case '\r': out += "\\r"; break;
		case '\t': out += "\\t"; break;
		default: out.push_back(*text); break;
		}
	}
	out += "\"";
	return out;
}

const char* ModeCode(PromptMode mode) {
	switch (mode) {
	case PromptMode::Ours: return "PromptMode::Ours";
	case PromptMode::Hybrid: return "PromptMode::Hybrid";
	default: return "PromptMode::Game";
	}
}

const char* SourceCode(PromptSource source) {
	return source == PromptSource::Ours ? "PromptSource::Ours" : "PromptSource::Game";
}

} // namespace

std::vector<ScreenPromptSettings>& ScreenPromptSettingsList() {
	static std::vector<ScreenPromptSettings> settings;
	if (settings.empty()) {
		settings.resize(DEFAULT_SCREEN_PROMPT_COUNT);
		for (int i = 0; i < DEFAULT_SCREEN_PROMPT_COUNT; i++) {
			ApplyDefaultSettings(settings[i], DEFAULT_SCREEN_PROMPT_SETTINGS[i]);
		}
	}
	return settings;
}

const ScreenPromptSettings* FindScreenPromptSettings(const char* screen) {
	if (!screen) {
		return nullptr;
	}
	const auto& settings = ScreenPromptSettingsList();
	for (const auto& entry : settings) {
		if (entry.screen == screen) {
			return &entry;
		}
	}
	return nullptr;
}

void ResetScreenPromptSettings(const char* screen) {
	auto& settings = ScreenPromptSettingsList();
	if (!screen) {
		for (int i = 0; i < DEFAULT_SCREEN_PROMPT_COUNT; i++) {
			ApplyDefaultSettings(settings[i], DEFAULT_SCREEN_PROMPT_SETTINGS[i]);
		}
		return;
	}
	for (int i = 0; i < DEFAULT_SCREEN_PROMPT_COUNT; i++) {
		if (settings[i].screen == screen) {
			ApplyDefaultSettings(settings[i], DEFAULT_SCREEN_PROMPT_SETTINGS[i]);
			return;
		}
	}
}

PromptSource EffectiveSource(const ScreenPromptSettings& settings, int group) {
	if (settings.mode == PromptMode::Ours) {
		return PromptSource::Ours;
	}
	if (settings.mode == PromptMode::Hybrid && group >= 0 && group < PROMPT_GROUP_COUNT) {
		return settings.groups[group].source;
	}
	return PromptSource::Game;
}

bool IsDefaultScreenPromptSettings(const ScreenPromptSettings& settings) {
	const DefaultScreenPromptSettings* defaults = FindDefaultSettings(settings.screen.c_str());
	if (!defaults) {
		return false;
	}
	if (settings.visible != defaults->visible || settings.mode != defaults->mode ||
		settings.showConfirm != defaults->showConfirm || settings.showBack != defaults->showBack ||
		settings.scale != defaults->scale || settings.offsetX != defaults->offsetX || settings.offsetY != defaults->offsetY ||
		std::strcmp(settings.tabLabel, defaults->tabLabel) != 0 || std::strcmp(settings.infoLabel, defaults->infoLabel) != 0) {
		return false;
	}
	for (int group = 0; group < PROMPT_GROUP_COUNT; group++) {
		if (settings.groups[group].enabled != defaults->groups[group].enabled ||
			settings.groups[group].source != defaults->groups[group].source) {
			return false;
		}
	}
	return true;
}

std::string ScreenPromptSettingsAsCode() {
	std::string out = "constexpr DefaultScreenPromptSettings DEFAULT_SCREEN_PROMPT_SETTINGS[] = {\n";
	char number[32];
	for (const auto& settings : ScreenPromptSettingsList()) {
		out += "\t{ ";
		out += EscapeCodeString(settings.screen.c_str());
		out += ", ";
		out += settings.visible ? "true" : "false";
		out += ", ";
		out += ModeCode(settings.mode);
		out += ", { ";
		for (int group = 0; group < PROMPT_GROUP_COUNT; group++) {
			if (group > 0) {
				out += ", ";
			}
			out += "{ ";
			out += settings.groups[group].enabled ? "true" : "false";
			out += ", ";
			out += SourceCode(settings.groups[group].source);
			out += " }";
		}
		out += " }, ";
		out += settings.showConfirm ? "true" : "false";
		out += ", ";
		out += settings.showBack ? "true" : "false";
		out += ", ";
		out += EscapeCodeString(settings.tabLabel);
		out += ", ";
		out += EscapeCodeString(settings.infoLabel);
		out += ", ";
		std::snprintf(number, sizeof(number), "%.3ff", settings.scale);
		out += number;
		out += ", ";
		std::snprintf(number, sizeof(number), "%.3ff", settings.offsetX);
		out += number;
		out += ", ";
		std::snprintf(number, sizeof(number), "%.3ff", settings.offsetY);
		out += number;
		out += " },\n";
	}
	out += "};";
	return out;
}

enum class FooterIcon {
	None,
	Sheet,
	Key,
	Mouse,
};

struct FooterItem {
	FooterIcon icon = FooterIcon::None;
	int cell = 0;
	std::string keyLabel;
	int mouseButton = -1;
};

static int CellForMask(uint32 mask) {
	if (!mask || (mask & (mask - 1)) != 0) {
		return -1;
	}
	switch (mask) {
	case GAMEPAD::A: return 0;
	case GAMEPAD::B: return 1;
	case GAMEPAD::X: return 2;
	case GAMEPAD::Y: return 3;
	case GAMEPAD::UP: return 4;
	case GAMEPAD::RIGHT: return 5;
	case GAMEPAD::DOWN: return 6;
	case GAMEPAD::LEFT: return 7;
	case GAMEPAD::LEFT_SHOULDER: return 8;
	case GAMEPAD::RIGHT_SHOULDER: return 9;
	case GAMEPAD::LEFT_TRIGGER: return 10;
	case GAMEPAD::RIGHT_TRIGGER: return 11;
	case GAMEPAD::LEFT_STICK_CLICK: return 12;
	case GAMEPAD::RIGHT_STICK_CLICK: return 13;
	case GAMEPAD::BACK: return 14;
	case GAMEPAD::START: return 15;
	default: return -1;
	}
}

static std::string KeyLabel(uint32 scancode) {
	switch (scancode) {
	case DI8::KEY::ESCAPE: return "ESC";
	case DI8::KEY::ENTER: return "ENTER";
	case DI8::KEY::SPACE: return "SPACE";
	case DI8::KEY::TAB: return "TAB";
	case DI8::KEY::BACKSPACE: return "BKSP";
	case DI8::KEY::LEFT_SHIFT: return "L_SHIFT";
	case DI8::KEY::RIGHT_SHIFT: return "R_SHIFT";
	case DI8::KEY::LEFT_CONTROL: return "L_CTRL";
	case DI8::KEY::RIGHT_CONTROL: return "R_CTRL";
	case DI8::KEY::LEFT_ALT: return "L_ALT";
	case DI8::KEY::RIGHT_ALT: return "R_ALT";
	case DI8::KEY::CAPSLOCK: return "CAPS";
	case DI8::KEY::NUMLOCK: return "NUMLK";
	case DI8::KEY::SCROLLLOCK: return "SCRLK";
	case DI8::KEY::UP: return "UP";
	case DI8::KEY::DOWN: return "DOWN";
	case DI8::KEY::LEFT: return "LEFT";
	case DI8::KEY::RIGHT: return "RIGHT";
	case DI8::KEY::PRINT: return "PRTSC";
	case DI8::KEY::PAUSE: return "PAUSE";
	case DI8::KEY::PAGE_UP: return "PGUP";
	case DI8::KEY::PAGE_DOWN: return "PGDN";
	case DI8::KEY::INSERT: return "INS";
	case DI8::KEY::DELETE: return "DEL";
	case DI8::KEY::HOME: return "HOME";
	case DI8::KEY::END: return "END";
	case DI8::KEY::ONE: return "1";
	case DI8::KEY::TWO: return "2";
	case DI8::KEY::THREE: return "3";
	case DI8::KEY::FOUR: return "4";
	case DI8::KEY::FIVE: return "5";
	case DI8::KEY::SIX: return "6";
	case DI8::KEY::SEVEN: return "7";
	case DI8::KEY::EIGHT: return "8";
	case DI8::KEY::NINE: return "9";
	case DI8::KEY::ZERO: return "0";
	case DI8::KEY::MINUS: return "-";
	case DI8::KEY::EQUALS: return "=";
	case DI8::KEY::LEFT_BRACKET: return "[";
	case DI8::KEY::RIGHT_BRACKET: return "]";
	case DI8::KEY::SEMICOLON: return ";";
	case DI8::KEY::APOSTROPHE: return "'";
	case DI8::KEY::TILDE: return "`";
	case DI8::KEY::BACKSLASH: return "\\";
	case DI8::KEY::COMMA: return ",";
	case DI8::KEY::PERIOD: return ".";
	case DI8::KEY::SLASH: return "/";
	case DI8::KEY::NUMPAD_0: return "NUM0";
	case DI8::KEY::NUMPAD_1: return "NUM1";
	case DI8::KEY::NUMPAD_2: return "NUM2";
	case DI8::KEY::NUMPAD_3: return "NUM3";
	case DI8::KEY::NUMPAD_4: return "NUM4";
	case DI8::KEY::NUMPAD_5: return "NUM5";
	case DI8::KEY::NUMPAD_6: return "NUM6";
	case DI8::KEY::NUMPAD_7: return "NUM7";
	case DI8::KEY::NUMPAD_8: return "NUM8";
	case DI8::KEY::NUMPAD_9: return "NUM9";
	case DI8::KEY::NUMPAD_MULTIPLY: return "NUM*";
	case DI8::KEY::NUMPAD_SUB: return "NUM-";
	case DI8::KEY::NUMPAD_ADD: return "NUM+";
	case DI8::KEY::NUMPAD_DIVIDE: return "NUM/";
	case DI8::KEY::NUMPAD_DECIMAL: return "NUM.";
	case DI8::KEY::F1: return "F1";
	case DI8::KEY::F2: return "F2";
	case DI8::KEY::F3: return "F3";
	case DI8::KEY::F4: return "F4";
	case DI8::KEY::F5: return "F5";
	case DI8::KEY::F6: return "F6";
	case DI8::KEY::F7: return "F7";
	case DI8::KEY::F8: return "F8";
	case DI8::KEY::F9: return "F9";
	case DI8::KEY::F10: return "F10";
	case DI8::KEY::F11: return "F11";
	case DI8::KEY::F12: return "F12";
	default: break;
	}
	if (scancode >= static_cast<uint32>(DI8::KEY::COUNT)) {
		return std::string();
	}
	std::string out;
	for (const char* raw = DI8::keyNames[scancode]; raw && *raw; raw++) {
		out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(*raw))));
	}
	return out;
}

static bool IsLabelableKey(uint32 scancode) {
	if (!CrimsonInput::IsKeyBind(scancode)) {
		return false;
	}
	const char* name = DI8::keyNames[scancode];
	return name && std::strncmp(name, "UNKNOWN_", 8) != 0;
}

static bool IsUsableBind(uint32 value) {
	if (CrimsonInput::IsMouseBind(value)) {
		return static_cast<int>(value - CrimsonInput::MOUSE_BIND) < CrimsonMouse::WHEEL_UP;
	}
	return IsLabelableKey(value);
}

static uint32 PickBind(const CrimsonInput::BindPair& bind) {
	if (IsUsableBind(bind.slotA)) {
		return bind.slotA;
	}
	if (IsUsableBind(bind.slotB)) {
		return bind.slotB;
	}
	return 0;
}

static FooterItem BindItem(const CrimsonInput::BindPair& bind) {
	FooterItem item;
	const uint32 value = PickBind(bind);
	if (CrimsonInput::IsKeyBind(value)) {
		item.icon = FooterIcon::Key;
		item.keyLabel = KeyLabel(value);
	}
	else if (CrimsonInput::IsMouseBind(value)) {
		item.icon = FooterIcon::Mouse;
		item.mouseButton = static_cast<int>(value - CrimsonInput::MOUSE_BIND);
	}
	return item;
}

static FooterItem KeyboardItem(int menuBind) {
	return BindItem(GetRuntimeProfile(activeCrimsonInput).menuBinds[menuBind]);
}

static FooterItem ControllerItem(uintptr_t maskOffset) {
	FooterItem item;
	const int cell = CellForMask(*reinterpret_cast<const uint32*>(appBaseAddr + maskOffset));
	if (cell >= 0) {
		item.icon = FooterIcon::Sheet;
		item.cell = cell;
	}
	return item;
}

struct SheetRect {
	float x0, y0, x1, y1;
};

// Glyph rects in 256 space, from the stock i001_90 sheet
static const SheetRect SHEET_RECTS[16] = {
	{120, 0, 158, 40},   // south/A
	{0, 0, 40, 38},      // east/B
	{80, 0, 120, 40},    // west/X
	{40, 0, 80, 40},     // north/Y
	{122, 41, 158, 78},  // up
	{162, 40, 198, 78},  // right
	{202, 42, 238, 78},  // down
	{122, 82, 158, 118}, // left
	{0, 83, 40, 120},    // LB
	{0, 40, 40, 77},     // RB
	{40, 80, 80, 120},   // LT
	{40, 40, 80, 80},    // RT
	{80, 80, 119, 120},  // LS click
	{80, 40, 119, 79},   // RS click
	{10, 122, 59, 157},  // back
	{80, 120, 134, 160}, // start
};

static float SheetIconWidth(int cell, float iconH) {
	const SheetRect& rect = SHEET_RECTS[cell];
	return iconH * (rect.x1 - rect.x0) / (rect.y1 - rect.y0);
}

static float s_fadeBrightness = 1.0f;

static ImU32 FadeTint(int r, int g, int b, int a) {
	return IM_COL32(static_cast<int>(r * s_fadeBrightness), static_cast<int>(g * s_fadeBrightness),
		static_cast<int>(b * s_fadeBrightness), a);
}

// Follows the game's screen fade while drawing, resets to 1.0f so the debug previews stay untinted
struct FadeTintScope {
	FadeTintScope() {
		const auto& fade = *reinterpret_cast<CFadeControl*>(appBaseAddr + 0x5CFA90);
		s_fadeBrightness = 1.0f - (std::min)(1.0f, static_cast<float>(fade.colour >> 24) / 128.0f);
	}
	~FadeTintScope() {
		s_fadeBrightness = 1.0f;
	}
};

static bool FadingToBlack() {
	const auto& fade = *reinterpret_cast<CFadeControl*>(appBaseAddr + 0x5CFA90);
	return !fade.done && (fade.targetColour >> 24) > (fade.colour >> 24);
}

static void DrawSheetIcon(ImDrawList* drawList, ImTextureID id, int cell, const ImVec2& pos, float iconH) {
	const SheetRect& rect = SHEET_RECTS[cell];
	drawList->AddImage(id, pos, ImVec2(pos.x + SheetIconWidth(cell, iconH), pos.y + iconH),
		ImVec2(rect.x0 / 256.0f, rect.y0 / 256.0f), ImVec2(rect.x1 / 256.0f, rect.y1 / 256.0f),
		FadeTint(255, 255, 255, 255));
}

static void DrawKeyIcon(ImDrawList* drawList, Texture2DD3D11* texture, float width, const std::string& label, const ImVec2& pos, float iconH) {
	drawList->AddImage(texture->GetTexture(), pos, ImVec2(pos.x + width, pos.y + iconH),
		ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), FadeTint(255, 255, 255, 255));

	ImFont* font = UI::g_ImGuiFont_Benguiat256 ? UI::g_ImGuiFont_Benguiat256 : ImGui::GetFont();
	if (!font) {
		return;
	}

	// Keycap face in key.png, 42..213 x 37..184 of a 256px square
	const float faceLeft = 42.0f / 256.0f;
	const float faceTop = 37.0f / 256.0f;
	const float faceWidth = 171.0f / 256.0f;
	const float faceHeight = 147.0f / 256.0f;
	const float inset = iconH * (6.0f / 256.0f);

	float size = iconH * 0.55f;
	const char* text = label.c_str();
	ImVec2 textSize = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
	const float maxWidth = width * faceWidth - inset;
	const float maxHeight = iconH * faceHeight - inset;
	if (textSize.x > maxWidth && textSize.x > 0.0f) {
		size *= maxWidth / textSize.x;
		textSize = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
	}
	if (textSize.y > maxHeight && textSize.y > 0.0f) {
		size *= maxHeight / textSize.y;
		textSize = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
	}
	const ImVec2 faceCenter(pos.x + width * (faceLeft + faceWidth * 0.5f), pos.y + iconH * (faceTop + faceHeight * 0.5f));
	const ImVec2 textPos(faceCenter.x - textSize.x * 0.5f, faceCenter.y - textSize.y * 0.5f);
	drawList->AddText(font, size, textPos, FadeTint(0, 0, 0, 255), text);
}

static void DrawMouseIcon(ImDrawList* drawList, Texture2DD3D11* texture, float width, int button, const ImVec2& pos, float iconH) {
	drawList->AddImage(texture->GetTexture(), pos, ImVec2(pos.x + width, pos.y + iconH),
		ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), FadeTint(255, 255, 255, 255));
	if (Texture2DD3D11* maskTexture = MouseMaskTexture(button)) {
		drawList->AddImage(maskTexture->GetTexture(), pos, ImVec2(pos.x + width, pos.y + iconH), ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), IM_COL32(0, 0, 0, 170));
	}
}

static void DrawFooterLabel(ImDrawList* drawList, ImFont* font, const char* label, const ImVec2& pos, float size) {
	drawList->AddText(font, size, ImVec2(pos.x + 2.0f, pos.y + 2.0f), IM_COL32(0, 0, 0, 255), label);
	drawList->AddText(font, size, pos, FadeTint(255, 255, 255, 255), label);
}

struct FooterEntry {
	FooterItem icons[2];
	int iconCount = 0;
	const char* label = nullptr;

	void Add(const FooterItem& item) {
		if (iconCount < 2) {
			icons[iconCount++] = item;
		}
	}
};

void DrawMenuFooter() {
	UpdateAuto();

	// The game drops the screen the frame its fade-out starts, so hold the last footer until black
	static CrimsonMouseMenu::ActiveFooterScreens s_lastFooterScreens;
	CrimsonMouseMenu::ActiveFooterScreens active = CrimsonMouseMenu::GetActiveFooterScreens();
	if (active.screen >= 0 || active.popup >= 0) {
		s_lastFooterScreens = active;
	}
	else if (FadingToBlack()) {
		active = s_lastFooterScreens;
	}
	else {
		s_lastFooterScreens = {};
	}
	const ScreenPromptSettings* settings = nullptr;
	if (active.popup >= 0) {
		if (active.screen >= 0) {
			const ScreenPromptSettings* screenSettings = FindScreenPromptSettings(CrimsonMouseMenu::ScreenName(active.screen));
			if (screenSettings && screenSettings->groups[PROMPT_GROUP_CONFIRM_BACK].enabled &&
				EffectiveSource(*screenSettings, PROMPT_GROUP_CONFIRM_BACK) == PromptSource::Game) {
				return;
			}
		}
		settings = FindScreenPromptSettings(CrimsonMouseMenu::ScreenName(active.popup));
	}
	else if (active.screen >= 0) {
		settings = FindScreenPromptSettings(CrimsonMouseMenu::ScreenName(active.screen));
	}
	if (!settings || !settings->visible) {
		return;
	}

	ImDrawList* drawList = ImGui::GetBackgroundDrawList();
	const ImGuiIO& io = ImGui::GetIO();
	if (!drawList || io.DisplaySize.x <= 0.0f || io.DisplaySize.y <= 0.0f) {
		return;
	}

	ImFont* font = UI::g_ImGuiFont_Benguiat256 ? UI::g_ImGuiFont_Benguiat256 : ImGui::GetFont();
	if (!font) {
		return;
	}

	const float iconH = io.DisplaySize.y * 0.03125f * settings->scale;
	const float fontSize = iconH * 0.6f;

	const bool autoPrompts = activeCrimsonConfig.System.buttonPrompts == "Auto";
	const bool keyboardMouse = autoPrompts && CrimsonMouse::KeyboardLastUsed();

	auto groupOurs = [&](int group) {
		return settings->groups[group].enabled && EffectiveSource(*settings, group) == PromptSource::Ours;
	};

	constexpr int FOOTER_ENTRY_MAX = 4;
	FooterEntry entries[FOOTER_ENTRY_MAX];
	int entryCount = 0;
	if (groupOurs(PROMPT_GROUP_CONFIRM_BACK)) {
		if (settings->showConfirm) {
			FooterEntry& entry = entries[entryCount++];
			entry.label = "Confirm";
			entry.Add(keyboardMouse ? KeyboardItem(CrimsonInput::MENU_BIND_CONFIRM) : ControllerItem(CONFIRM_MASK_OFFSET));
		}
		if (settings->showBack) {
			FooterEntry& entry = entries[entryCount++];
			entry.label = "Back";
			entry.Add(keyboardMouse ? KeyboardItem(CrimsonInput::MENU_BIND_BACK) : ControllerItem(BACK_MASK_OFFSET));
		}
	}
	if (groupOurs(PROMPT_GROUP_TABS)) {
		FooterEntry& entry = entries[entryCount++];
		entry.label = settings->tabLabel;
		if (keyboardMouse) {
			entry.Add(KeyboardItem(CrimsonInput::MENU_BIND_TAB_L1));
			entry.Add(KeyboardItem(CrimsonInput::MENU_BIND_TAB_R1));
		}
		else {
			const int activeScreen = active.popup >= 0 ? active.popup : active.screen;
			const bool shoulders = (CrimsonMouseMenu::ScreenShoulderBits(activeScreen) & 0xC) != 0;
			FooterItem first;
			first.icon = FooterIcon::Sheet;
			first.cell = shoulders ? 8 : 10;
			FooterItem second;
			second.icon = FooterIcon::Sheet;
			second.cell = shoulders ? 9 : 11;
			entry.Add(first);
			entry.Add(second);
		}
	}
	if (groupOurs(PROMPT_GROUP_INFO)) {
		FooterEntry& entry = entries[entryCount++];
		entry.label = settings->infoLabel;
		entry.Add(keyboardMouse ? KeyboardItem(CrimsonInput::MENU_BIND_INFO) : ControllerItem(INFO_MASK_OFFSET));
	}
	if (entryCount == 0) {
		return;
	}

	FadeTintScope fadeTint;

	const PromptSheet* prompts = keyboardMouse
		? nullptr
		: PromptsTexture(autoPrompts ? AutoPackName() : s_appliedPack.c_str(), autoPrompts);
	Texture2DD3D11* keyTexture = nullptr;
	Texture2DD3D11* mouseTexture = nullptr;

	float iconWidths[FOOTER_ENTRY_MAX][2] = {};
	for (int i = 0; i < entryCount; i++) {
		for (int j = 0; j < entries[i].iconCount; j++) {
			const FooterItem& item = entries[i].icons[j];
			if (item.icon == FooterIcon::Sheet) {
				iconWidths[i][j] = prompts ? SheetIconWidth(item.cell, iconH) : 0.0f;
			}
			else if (item.icon == FooterIcon::Key) {
				if (!keyTexture) {
					keyTexture = KeyTexture();
				}
				iconWidths[i][j] = keyTexture ? iconH * keyTexture->GetWidth() / keyTexture->GetHeight() : 0.0f;
			}
			else if (item.icon == FooterIcon::Mouse) {
				if (!mouseTexture) {
					mouseTexture = MouseTexture();
				}
				iconWidths[i][j] = mouseTexture ? iconH * mouseTexture->GetWidth() / mouseTexture->GetHeight() : 0.0f;
			}
		}
	}

	float labelWidths[FOOTER_ENTRY_MAX] = {};
	float labelHeights[FOOTER_ENTRY_MAX] = {};
	for (int i = 0; i < entryCount; i++) {
		const ImVec2 size = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, entries[i].label);
		labelWidths[i] = size.x;
		labelHeights[i] = size.y;
	}

	const float iconGap = iconH * 0.3f;
	const float itemGap = iconH * 1.0f;
	float itemWidths[FOOTER_ENTRY_MAX] = {};
	for (int i = 0; i < entryCount; i++) {
		itemWidths[i] = labelWidths[i];
		for (int j = 0; j < entries[i].iconCount; j++) {
			if (iconWidths[i][j] > 0.0f) {
				itemWidths[i] += iconWidths[i][j] + iconGap;
			}
		}
	}

	float totalWidth = 0.0f;
	for (int i = 0; i < entryCount; i++) {
		if (i > 0) {
			totalWidth += itemGap;
		}
		totalWidth += itemWidths[i];
	}
	const float centerX = io.DisplaySize.x * 0.5f + settings->offsetX * io.DisplaySize.y / 1080.0f;
	const float centerY = io.DisplaySize.y * 0.905f + io.DisplaySize.y * (FOOTER_OFFSET_1080P + settings->offsetY) / 1080.0f;
	float x = centerX - totalWidth * 0.5f;
	const float iconTop = centerY - iconH * 0.5f;

	for (int i = 0; i < entryCount; i++) {
		for (int j = 0; j < entries[i].iconCount; j++) {
			if (iconWidths[i][j] <= 0.0f) {
				continue;
			}
			const FooterItem& item = entries[i].icons[j];
			if (item.icon == FooterIcon::Sheet) {
				DrawSheetIcon(drawList, prompts->id, item.cell, ImVec2(x, iconTop), iconH);
			}
			else if (item.icon == FooterIcon::Key) {
				DrawKeyIcon(drawList, keyTexture, iconWidths[i][j], item.keyLabel, ImVec2(x, iconTop), iconH);
			}
			else if (item.icon == FooterIcon::Mouse) {
				DrawMouseIcon(drawList, mouseTexture, iconWidths[i][j], item.mouseButton, ImVec2(x, iconTop), iconH);
			}
			x += iconWidths[i][j] + iconGap;
		}

		const ImVec2 textPos(x, iconTop + (iconH - labelHeights[i]) * 0.5f);
		DrawFooterLabel(drawList, font, entries[i].label, textPos, fontSize);
		x += labelWidths[i];
		if (i + 1 < entryCount) {
			x += itemGap;
		}
	}
}

constexpr int INLINE_ICON_CAPACITY = 64;
constexpr uintptr_t ICON_TEXTURE_HANDLE_OFFSET = 0xCB9370;

static InlineIcon s_iconBuilding[INLINE_ICON_CAPACITY];
static InlineIcon s_iconDrawn[INLINE_ICON_CAPACITY];
static int s_iconBuildingCount = 0;
static int s_iconDrawnCount = 0;
static int s_pendingBtnCode = -1;
static bool s_pendingMenuText = false;
static bool s_menuTextHasWords = false;
static uintptr_t s_menuTextCaller = 0;
static int s_menuTextDepth = 0;
static int s_pendingPenX = 0;
static int s_pendingPenY = 0;
static bool s_afterIcon = false;
static bool s_hidingLabel = false;
static char s_pendingLabel[64];

struct GameLabel {
	char text[64];
	int x, y, w, h;
};

constexpr int GAME_LABEL_CAPACITY = 32;
static GameLabel s_gameLabelBuilding[GAME_LABEL_CAPACITY];
static GameLabel s_gameLabelDrawn[GAME_LABEL_CAPACITY];
static int s_gameLabelBuildingCount = 0;
static int s_gameLabelDrawnCount = 0;

bool g_replaceInlineTextIcons = true;
int g_inlineIconsDrawn = 0;

bool g_imguiGameLabels = false;
float g_gameLabelScale = 1.0f;
float g_gameLabelOffsetY = 0.0f;

struct MeshGlyphDraw {
	int cell;
	float minX;
	float minY;
	float maxX;
	float maxY;
};

constexpr int MESH_GLYPH_DRAW_CAPACITY = 16;
static MeshGlyphDraw s_meshGlyphBuilding[MESH_GLYPH_DRAW_CAPACITY];
static MeshGlyphDraw s_meshGlyphDrawn[MESH_GLYPH_DRAW_CAPACITY];
static int s_meshGlyphBuildingCount = 0;
static int s_meshGlyphDrawnCount = 0;

bool g_replaceMeshGlyphs = true;
int g_meshGlyphsDrawn = 0;

void AddMeshGlyph(int cell, float minX, float minY, float maxX, float maxY) {
	if (cell < 0 || cell >= 16 || s_meshGlyphBuildingCount >= MESH_GLYPH_DRAW_CAPACITY) {
		return;
	}
	MeshGlyphDraw& glyph = s_meshGlyphBuilding[s_meshGlyphBuildingCount++];
	glyph.cell = cell;
	glyph.minX = minX;
	glyph.minY = minY;
	glyph.maxX = maxX;
	glyph.maxY = maxY;
}

using MenuTextDrawBtnIconFn = __int64(__fastcall*)(__int64, int, int);
using TutorialTextDrawBtnIconFn = __int64(__fastcall*)(__int64, int);
using IconSpriteEmitFn = __int64(__fastcall*)(__int64, int16, int16, int16, int16, uint8, __int64, int, int);
using DrawMenuTextFn = __int64(__fastcall*)(__int64, char*, int, unsigned int, int, unsigned int, unsigned int, char);

static std::unique_ptr<Utility::Detour_t> s_menuTextDrawBtnIconHook;
static std::unique_ptr<Utility::Detour_t> s_tutorialTextDrawBtnIconHook;
static std::unique_ptr<Utility::Detour_t> s_iconSpriteEmitHook;
static std::unique_ptr<Utility::Detour_t> s_drawMenuTextHook;

static bool IsInlineIconCode(int code) {
	return (code >= 0 && code <= 15) || (code >= 0x10 && code <= 0x12);
}

static __int64 __fastcall DrawMenuTextHook(__int64 ctx, char* text, int x, unsigned int y, int a5, unsigned int a6, unsigned int a7, char a8) {
	const size_t first = static_cast<size_t>(s_iconBuildingCount);
	if (s_menuTextDepth == 0) {
		s_menuTextHasWords = false;
	}
	// Our detour hides the real caller from the MenuTextRect stub, so we hand it over here
	const uintptr_t prevCaller = s_menuTextCaller;
	s_menuTextCaller = reinterpret_cast<uintptr_t>(_ReturnAddress());
	s_menuTextDepth++;
	const __int64 result = s_drawMenuTextHook->GetTrampoline<DrawMenuTextFn>()(ctx, text, x, y, a5, a6, a7, a8);
	if (s_hidingLabel) {
		const auto font = reinterpret_cast<GameFontObject*>(appBaseAddr + 0xCAC970);
		font->measureOnly = 0;
		s_hidingLabel = false;
	}
	s_afterIcon = false;
	s_menuTextDepth--;
	s_menuTextCaller = prevCaller;
	// Icon-only strings are tab hints and keep the tab binds
	if (s_menuTextHasWords) {
		for (size_t i = first; i < static_cast<size_t>(s_iconBuildingCount); i++) {
			s_iconBuilding[i].menuText = false;
		}
	}
	if (s_menuTextDepth == 0) {
		s_menuTextHasWords = false;
	}
	return result;
}

uintptr_t MenuTextCaller() {
	return s_menuTextCaller;
}

void OnMenuTextWords() {
	s_menuTextHasWords = true;
}

void OnMenuTextSegmentBegin(char* buf, char** endPtr) {
	const bool afterIcon = s_afterIcon;
	s_afterIcon = false;

	const auto font = reinterpret_cast<GameFontObject*>(appBaseAddr + 0xCAC970);
	if (s_hidingLabel) {
		font->measureOnly = 0;
		s_hidingLabel = false;
	}

	if (!g_imguiGameLabels || !afterIcon || font->drawEnabled != 1 || font->measureOnly != 0 ||
		!buf || !endPtr || *endPtr <= buf) {
		return;
	}

	char* start = buf;
	char* end = *endPtr;
	while (start < end && *start == ' ') {
		start++;
	}
	if (start >= end || *start != ':') {
		return;
	}
	char* text = start + 1;
	while (text < end && *text == ' ') {
		text++;
	}
	while (end > start && end[-1] == ' ') {
		end--;
	}

	size_t length = (text < end) ? static_cast<size_t>(end - text) : 0;
	if (length >= sizeof(s_pendingLabel)) {
		length = sizeof(s_pendingLabel) - 1;
	}
	if (length > 0) {
		std::memcpy(s_pendingLabel, text, length);
	}
	s_pendingLabel[length] = '\0';
	font->measureOnly = 1;
	s_hidingLabel = true;
}

void OnMenuTextSegmentDrawn(int32_t startX, int32_t y) {
	if (!s_hidingLabel) {
		return;
	}

	const auto font = reinterpret_cast<GameFontObject*>(appBaseAddr + 0xCAC970);
	font->measureOnly = 0;
	s_hidingLabel = false;

	int height = (font->altSize != 0) ? font->altSizeY : font->sizeY;
	if (font->fontType == 8) {
		height = (height * 12) / 10;
	}
	const int width = font->penX - startX;
	if (width <= 0 || height <= 0 || s_gameLabelBuildingCount >= GAME_LABEL_CAPACITY) {
		return;
	}

	GameLabel& label = s_gameLabelBuilding[s_gameLabelBuildingCount++];
	std::memcpy(label.text, s_pendingLabel, sizeof(label.text));
	label.x = startX;
	label.y = y;
	label.w = width;
	label.h = height;
}

int GameLabelCount() {
	return s_gameLabelDrawnCount;
}

static __int64 __fastcall MenuTextDrawBtnIconHook(__int64 ctx, int btnCode, int color) {
	s_pendingBtnCode = btnCode;
	s_pendingMenuText = true;
	const auto font = reinterpret_cast<GameFontObject*>(appBaseAddr + 0xCAC970);
	s_pendingPenX = font->penX + 1;
	s_pendingPenY = font->penY;

	const __int64 result = s_menuTextDrawBtnIconHook->GetTrampoline<MenuTextDrawBtnIconFn>()(ctx, btnCode, color);
	s_afterIcon = true;

	s_pendingBtnCode = -1;
	s_pendingMenuText = false;
	return result;
}

static __int64 __fastcall TutorialTextDrawBtnIconHook(__int64 ctx, int btnCode) {
	s_pendingBtnCode = btnCode;
	const auto font = reinterpret_cast<GameFontObject*>(appBaseAddr + 0xCAC970);
	s_pendingPenX = font->penX + 1;
	s_pendingPenY = font->penY;

	const __int64 result = s_tutorialTextDrawBtnIconHook->GetTrampoline<TutorialTextDrawBtnIconFn>()(ctx, btnCode);

	s_pendingBtnCode = -1;
	return result;
}

static __int64 __fastcall IconSpriteEmitHook(__int64 cmd, int16 x, int16 y, int16 w, int16 h, uint8 alpha, __int64 tex, int cell, int color) {
	const __int64 iconTex = *reinterpret_cast<const __int64*>(appBaseAddr + ICON_TEXTURE_HANDLE_OFFSET);
	const auto font = reinterpret_cast<GameFontObject*>(appBaseAddr + 0xCAC970);

	if (g_replaceInlineTextIcons && s_pendingBtnCode >= 0 && IsInlineIconCode(s_pendingBtnCode) &&
		iconTex && tex == iconTex && font->drawEnabled == 1 && font->measureOnly == 0 &&
		cell >= 0 && cell < 16 && s_iconBuildingCount < INLINE_ICON_CAPACITY) {
		InlineIcon& icon = s_iconBuilding[s_iconBuildingCount++];
		icon.code = s_pendingBtnCode;
		icon.cell = cell;
		icon.x = s_pendingPenX;
		icon.y = s_pendingPenY;
		icon.w = w;
		icon.h = h;
		icon.menuText = s_pendingMenuText;
		// Zero alpha keeps the game's cell width and pen advance
		alpha = 0;
	}

	return s_iconSpriteEmitHook->GetTrampoline<IconSpriteEmitFn>()(cmd, x, y, w, h, alpha, tex, cell, color);
}

// Game i001_90 cell -> our SHEET_RECTS index, from the UV table at dmc3.exe+5CFA20
static const int GAME_CELL_TO_SHEET[16] = { 1, 3, 2, 0, 9, 11, 13, 8, 10, 12, 5, 4, 7, 6, 14, 15 };

int GameCellToSheet(int cell) {
	return cell >= 0 && cell < 16 ? GAME_CELL_TO_SHEET[cell] : -1;
}

const InlineIcon* GetInlineIcons(int& count) {
	count = s_iconDrawnCount;
	return s_iconDrawn;
}

// Defaults for the mesh glyph table, the debug window copies new entries in this shape
struct DefaultMeshGlyph {
	const char* screen;
	uint32 meshOffset;
	int meshIndex;
	int cell;
};

constexpr DefaultMeshGlyph DEFAULT_MESH_GLYPHS[] = {
	{ "CUIDMisSelect", 0x880, 13, 7 },
	{ "CUIDMisSelect", 0x880, 12, 4 },
	{ "CUIDCustomWeapon", 0x21C0, 0, 4 },
	{ "CUIDCustomWeapon", 0x21C0, 3, 7 },
	{ "CUIDCustomSkill", 0x1000, 3, 7 },
	{ "CUIDCustomSkill", 0x1000, 2, 4 },
};

static void FillDefaultMeshGlyphs(std::vector<MeshGlyph>& glyphs) {
	for (const auto& defaults : DEFAULT_MESH_GLYPHS) {
		MeshGlyph& glyph = glyphs.emplace_back();
		glyph.screen     = defaults.screen;
		glyph.meshOffset = defaults.meshOffset;
		glyph.meshIndex  = defaults.meshIndex;
		glyph.cell       = defaults.cell;
	}
}

static std::vector<MeshGlyph>& MeshGlyphsMutable() {
	static std::vector<MeshGlyph> glyphs;
	static bool seeded = false;
	if (!seeded) {
		seeded = true;
		FillDefaultMeshGlyphs(glyphs);
	}
	return glyphs;
}

const std::vector<MeshGlyph>& MeshGlyphList() {
	return MeshGlyphsMutable();
}

void AddMeshGlyphEntry(const char* screen, uint32 meshOffset, int meshIndex, int cell) {
	if (!screen || !*screen || cell < 0 || cell >= 16) {
		return;
	}
	auto& glyphs = MeshGlyphsMutable();
	for (auto& glyph : glyphs) {
		if (glyph.meshOffset == meshOffset && glyph.meshIndex == meshIndex && glyph.screen == screen) {
			glyph.cell = cell;
			return;
		}
	}
	MeshGlyph& glyph = glyphs.emplace_back();
	glyph.screen     = screen;
	glyph.meshOffset = meshOffset;
	glyph.meshIndex  = meshIndex;
	glyph.cell       = cell;
}

void RemoveMeshGlyphEntry(int index) {
	auto& glyphs = MeshGlyphsMutable();
	if (index < 0 || index >= static_cast<int>(glyphs.size())) {
		return;
	}
	glyphs.erase(glyphs.begin() + index);
}

void ResetMeshGlyphs() {
	auto& glyphs = MeshGlyphsMutable();
	glyphs.clear();
	FillDefaultMeshGlyphs(glyphs);
}

int FindMeshGlyphCell(const char* screen, uint32 meshOffset, int meshIndex) {
	if (!screen) {
		return -1;
	}
	for (const auto& glyph : MeshGlyphList()) {
		if (glyph.meshOffset == meshOffset && glyph.meshIndex == meshIndex && glyph.screen == screen) {
			return glyph.cell;
		}
	}
	return -1;
}

// False while the footer already draws the tab prompts itself
bool ShouldDrawMeshGlyphAtNative(const char* screen) {
	const ScreenPromptSettings* settings = FindScreenPromptSettings(screen);
	if (!settings || !settings->visible || settings->mode == PromptMode::Game) {
		return true;
	}
	return !(settings->groups[PROMPT_GROUP_TABS].enabled &&
		EffectiveSource(*settings, PROMPT_GROUP_TABS) == PromptSource::Ours);
}

constexpr int PANEL_PACKET_CAPACITY = 128;
constexpr int PANEL_OVERLAY_DRAW_CAPACITY = 16;
constexpr int PANEL_GLYPH_DRAW_CAPACITY = 256;

struct DefaultPanelOverlay {
	const char* screen;
	const char* texture;
	const PanelSlot* slots;
	int slotCount;
};

// Style Select info panels, glyphs baked into the texture. "Copy as code" in the debug window dumps this shape
constexpr PanelSlot PANEL_OVERLAY_SLOTS_0[] = {
	{ 0, 0.638f, 0.797f, 0.060f },
	{ 0, 0.791f, 0.297f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_1[] = {
	{ 0, 0.641f, 0.768f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_2[] = {
	{ 4, 0.578f, 0.730f, 0.061f },
	{ 0, 0.771f, 0.729f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_3[] = {
	{ 4, 0.637f, 0.717f, 0.061f },
	{ 0, 0.662f, 0.775f, 0.060f },
	{ 0, 0.932f, 0.775f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_4[] = {
	{ 4, 0.575f, 0.764f, 0.061f },
	{ 0, 0.768f, 0.765f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_5[] = {
	{ 4, 0.642f, 0.760f, 0.061f },
	{ 0, 0.831f, 0.762f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_6[] = {
	{ 0, 0.632f, 0.375f, 0.060f },
	{ 0, 0.600f, 0.816f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_7[] = {
	{ 4, 0.610f, 0.642f, 0.061f },
	{ 0, 0.805f, 0.642f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_8[] = {
	{ 4, 0.639f, 0.704f, 0.061f },
	{ 0, 0.866f, 0.762f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_9[] = {
	{ 0, 0.671f, 0.738f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_10[] = {
	{ 4, 0.576f, 0.757f, 0.061f },
	{ 0, 0.773f, 0.757f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_11[] = {
	{ 4, 0.596f, 0.696f, 0.061f },
	{ 0, 0.787f, 0.696f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_12[] = {
	{ 0, 0.601f, 0.427f, 0.060f },
	{ 0, 0.671f, 0.802f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_13[] = {
	{ 4, 0.574f, 0.353f, 0.061f },
	{ 0, 0.770f, 0.353f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_14[] = {
	{ 4, 0.703f, 0.703f, 0.061f },
	{ 0, 0.859f, 0.761f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_15[] = {
	{ 0, 0.908f, 0.445f, 0.060f },
	{ 0, 0.921f, 0.782f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_16[] = {
	{ 0, 0.910f, 0.443f, 0.060f },
	{ 0, 0.709f, 0.676f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_17[] = {
	{ 4, 0.606f, 0.292f, 0.061f },
	{ 0, 0.788f, 0.292f, 0.060f },
	{ 0, 0.599f, 0.782f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_18[] = {
	{ 2, 0.582f, 0.414f, 0.060f },
	{ 2, 0.920f, 0.286f, 0.060f },
	{ 0, 0.765f, 0.791f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_19[] = {
	{ 2, 0.627f, 0.263f, 0.060f },
	{ 2, 0.767f, 0.142f, 0.060f },
	{ 0, 0.630f, 0.748f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_20[] = {
	{ 4, 0.622f, 0.742f, 0.061f },
	{ 0, 0.819f, 0.742f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_21[] = {
	{ 0, 0.692f, 0.743f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_22[] = {
	{ 4, 0.625f, 0.751f, 0.061f },
	{ 0, 0.813f, 0.751f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_23[] = {
	{ 0, 0.680f, 0.786f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_24[] = {
	{ 4, 0.618f, 0.379f, 0.061f },
	{ 0, 0.806f, 0.379f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_25[] = {
	{ 0, 0.678f, 0.763f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_26[] = {
	{ 4, 0.624f, 0.694f, 0.061f },
	{ 0, 0.821f, 0.694f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_27[] = {
	{ 0, 0.601f, 0.296f, 0.060f },
	{ 4, 0.638f, 0.750f, 0.061f },
	{ 0, 0.833f, 0.750f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_28[] = {
	{ 0, 0.675f, 0.349f, 0.060f },
	{ 4, 0.847f, 0.698f, 0.061f },
	{ 0, 0.679f, 0.754f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_29[] = {
	{ 4, 0.618f, 0.714f, 0.061f },
	{ 0, 0.809f, 0.714f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_30[] = {
	{ 4, 0.665f, 0.849f, 0.061f },
	{ 0, 0.745f, 0.849f, 0.060f },
};
constexpr PanelSlot PANEL_OVERLAY_SLOTS_31[] = {
	{ 4, 0.720f, 0.820f, 0.061f },
	{ 0, 0.799f, 0.820f, 0.060f },
};
constexpr DefaultPanelOverlay DEFAULT_PANEL_OVERLAYS[] = {
	{ "CUIDStyleSelect", "id\\id300\\id331.pac#0", PANEL_OVERLAY_SLOTS_0, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id344.pac#0", PANEL_OVERLAY_SLOTS_1, 1 },
	{ "CUIDStyleSelect", "id\\id300\\id338.pac#0", PANEL_OVERLAY_SLOTS_2, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id339.pac#0", PANEL_OVERLAY_SLOTS_3, 3 },
	{ "CUIDStyleSelect", "id\\id300\\id345.pac#0", PANEL_OVERLAY_SLOTS_4, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id346.pac#0", PANEL_OVERLAY_SLOTS_5, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id347.pac#0", PANEL_OVERLAY_SLOTS_6, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id348.pac#0", PANEL_OVERLAY_SLOTS_7, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id349.pac#0", PANEL_OVERLAY_SLOTS_8, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id350.pac#0", PANEL_OVERLAY_SLOTS_9, 1 },
	{ "CUIDStyleSelect", "id\\id300\\id351.pac#0", PANEL_OVERLAY_SLOTS_10, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id352.pac#0", PANEL_OVERLAY_SLOTS_11, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id353.pac#0", PANEL_OVERLAY_SLOTS_12, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id354.pac#0", PANEL_OVERLAY_SLOTS_13, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id355.pac#0", PANEL_OVERLAY_SLOTS_14, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id330.pac#0", PANEL_OVERLAY_SLOTS_15, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id336.pac#0", PANEL_OVERLAY_SLOTS_16, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id337.pac#0", PANEL_OVERLAY_SLOTS_17, 3 },
	{ "CUIDStyleSelect", "id\\id300\\id332.pac#0", PANEL_OVERLAY_SLOTS_18, 3 },
	{ "CUIDStyleSelect", "id\\id300\\id356.pac#0", PANEL_OVERLAY_SLOTS_19, 3 },
	{ "CUIDStyleSelect", "id\\id300\\id358.pac#0", PANEL_OVERLAY_SLOTS_20, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id359.pac#0", PANEL_OVERLAY_SLOTS_21, 1 },
	{ "CUIDStyleSelect", "id\\id300\\id360.pac#0", PANEL_OVERLAY_SLOTS_22, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id362.pac#0", PANEL_OVERLAY_SLOTS_23, 1 },
	{ "CUIDStyleSelect", "id\\id300\\id364.pac#0", PANEL_OVERLAY_SLOTS_24, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id365.pac#0", PANEL_OVERLAY_SLOTS_25, 1 },
	{ "CUIDStyleSelect", "id\\id300\\id366.pac#0", PANEL_OVERLAY_SLOTS_26, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id333.pac#0", PANEL_OVERLAY_SLOTS_27, 3 },
	{ "CUIDStyleSelect", "id\\id300\\id342.pac#0", PANEL_OVERLAY_SLOTS_28, 3 },
	{ "CUIDStyleSelect", "id\\id300\\id343.pac#0", PANEL_OVERLAY_SLOTS_29, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id334.pac#0", PANEL_OVERLAY_SLOTS_30, 2 },
	{ "CUIDStyleSelect", "id\\id300\\id335.pac#0", PANEL_OVERLAY_SLOTS_31, 2 },
};

static void FillDefaultPanelOverlays(std::vector<PanelOverlay>& overlays) {
	for (const auto& defaults : DEFAULT_PANEL_OVERLAYS) {
		if (!defaults.screen || !*defaults.screen) {
			continue;
		}
		PanelOverlay& overlay = overlays.emplace_back();
		overlay.screen = defaults.screen;
		overlay.texture = defaults.texture;
		for (int i = 0; i < defaults.slotCount; i++) {
			overlay.slots.push_back(defaults.slots[i]);
		}
	}
}

std::vector<PanelOverlay>& PanelOverlayList() {
	static std::vector<PanelOverlay> overlays;
	static bool seeded = false;
	if (!seeded) {
		seeded = true;
		FillDefaultPanelOverlays(overlays);
	}
	return overlays;
}

bool HasPanelOverlays() {
	return !PanelOverlayList().empty();
}

void AddPanelOverlay(const char* screen, const char* texture) {
	if (!screen || !*screen || !texture || !*texture) {
		return;
	}
	auto& overlays = PanelOverlayList();
	for (const auto& overlay : overlays) {
		if (overlay.screen == screen && overlay.texture == texture) {
			return;
		}
	}
	PanelOverlay& overlay = overlays.emplace_back();
	overlay.screen = screen;
	overlay.texture = texture;
}

void RemovePanelOverlay(int index) {
	auto& overlays = PanelOverlayList();
	if (index < 0 || index >= static_cast<int>(overlays.size())) {
		return;
	}
	overlays.erase(overlays.begin() + index);
}

void ResetPanelOverlays() {
	auto& overlays = PanelOverlayList();
	overlays.clear();
	FillDefaultPanelOverlays(overlays);
}

std::string PanelOverlaysAsCode() {
	std::string out;
	char number[64];
	const auto& overlays = PanelOverlayList();
	for (int i = 0; i < static_cast<int>(overlays.size()); i++) {
		const auto& overlay = overlays[i];
		if (overlay.slots.empty()) {
			continue;
		}
		std::snprintf(number, sizeof(number), "constexpr PanelSlot PANEL_OVERLAY_SLOTS_%d[] = {\n", i);
		out += number;
		for (const auto& slot : overlay.slots) {
			std::snprintf(number, sizeof(number), "\t{ %d, %.3ff, %.3ff, %.3ff },\n", slot.cell, slot.x, slot.y, slot.scale);
			out += number;
		}
		out += "};\n";
	}
	out += "constexpr DefaultPanelOverlay DEFAULT_PANEL_OVERLAYS[] = {\n";
	if (overlays.empty()) {
		out += "\t{ nullptr, nullptr, nullptr, 0 },\n";
	}
	for (int i = 0; i < static_cast<int>(overlays.size()); i++) {
		const auto& overlay = overlays[i];
		out += "\t{ ";
		out += EscapeCodeString(overlay.screen.c_str());
		out += ", ";
		out += EscapeCodeString(overlay.texture.c_str());
		if (overlay.slots.empty()) {
			out += ", nullptr, 0 },\n";
		}
		else {
			std::snprintf(number, sizeof(number), ", PANEL_OVERLAY_SLOTS_%d, %d },\n", i, static_cast<int>(overlay.slots.size()));
			out += number;
		}
	}
	out += "};";
	return out;
}

static PanelOverlayDraw s_panelOverlayBuilding[PANEL_OVERLAY_DRAW_CAPACITY];
static PanelOverlayDraw s_panelOverlayDrawn[PANEL_OVERLAY_DRAW_CAPACITY];
static int s_panelOverlayBuildingCount = 0;
static int s_panelOverlayDrawnCount = 0;
static PanelGlyphDraw s_panelGlyphDrawn[PANEL_GLYPH_DRAW_CAPACITY];
static int s_panelGlyphDrawnCount = 0;
static PanelPacketEntry s_panelPacketBuilding[PANEL_PACKET_CAPACITY];
static PanelPacketEntry s_panelPacketDrawn[PANEL_PACKET_CAPACITY];
static int s_panelPacketBuildingCount = 0;
static int s_panelPacketDrawnCount = 0;

bool g_drawPanelGlyphs = true;
bool g_listPanelTextures = false;
int g_panelGlyphsDrawn = 0;

void OnPanelPacketDrawn(const char* screen, void* srv, uint32 meshOffset, int meshIndex, const float rect[4]) {
	if (!screen || !rect) {
		return;
	}
	const SrvTextureInfo* info = FindSrvTexture(srv);
	const char* id = info ? info->id.c_str() : nullptr;
	if (g_drawPanelGlyphs && id) {
		const auto& overlays = PanelOverlayList();
		for (int i = 0; i < static_cast<int>(overlays.size()); i++) {
			if (overlays[i].screen != screen || overlays[i].texture != id) {
				continue;
			}
			if (s_panelOverlayBuildingCount < PANEL_OVERLAY_DRAW_CAPACITY) {
				PanelOverlayDraw& draw = s_panelOverlayBuilding[s_panelOverlayBuildingCount++];
				draw.overlay = i;
				std::memcpy(draw.rect, rect, sizeof(draw.rect));
			}
			break;
		}
	}
	if (!g_listPanelTextures) {
		return;
	}
	for (int i = 0; i < s_panelPacketBuildingCount; i++) {
		const PanelPacketEntry& entry = s_panelPacketBuilding[i];
		if (entry.meshOffset == meshOffset && entry.meshIndex == meshIndex &&
			std::strcmp(entry.screen, screen) == 0 && std::strcmp(entry.texture, id ? id : "?") == 0) {
			return;
		}
	}
	if (s_panelPacketBuildingCount >= PANEL_PACKET_CAPACITY) {
		return;
	}
	PanelPacketEntry& entry = s_panelPacketBuilding[s_panelPacketBuildingCount++];
	std::snprintf(entry.screen, sizeof(entry.screen), "%s", screen);
	std::snprintf(entry.texture, sizeof(entry.texture), "%s", id ? id : "?");
	entry.width = info ? info->width : 0;
	entry.height = info ? info->height : 0;
	entry.meshOffset = meshOffset;
	entry.meshIndex = meshIndex;
	std::memcpy(entry.rect, rect, sizeof(entry.rect));
}

const PanelOverlayDraw* GetPanelOverlayDraws(int& count) {
	count = s_panelOverlayDrawnCount;
	return s_panelOverlayDrawn;
}

const PanelGlyphDraw* GetPanelGlyphDraws(int& count) {
	count = s_panelGlyphDrawnCount;
	return s_panelGlyphDrawn;
}

const PanelPacketEntry* GetPanelPackets(int& count) {
	count = s_panelPacketDrawnCount;
	return s_panelPacketDrawn;
}

// Cell order matches SHEET_RECTS, values index KeyboardConfig::keybinds
static const int CELL_KEYBOARD_BIND[16] = {
	12, 11, 13, 10,
	3, 4, 5, 6,
	1, 8, 22, 23,
	2, 9, 0, 7,
};

static FooterItem InlineIconItem(int code, int cell, bool keyboardMouse, uint8 tabShoulders) {
	FooterItem item;
	const int sheetCell = GameCellToSheet(cell);
	if (code >= 0x10 && code <= 0x12) {
		if (keyboardMouse) {
			const int menuBind = code == 0x10 ? CrimsonInput::MENU_BIND_CONFIRM
				: code == 0x11 ? CrimsonInput::MENU_BIND_BACK
				: CrimsonInput::MENU_BIND_INFO;
			item = KeyboardItem(menuBind);
		}
	}
	else if (code >= 0 && code <= 15 && keyboardMouse && sheetCell >= 0) {
		// Tab screens' L1/L2/R1/R2 show the tab binds instead of the gameplay ones, cell is the game's i001_90 cell
		const bool tabL1 = (cell == 7 && (tabShoulders & 0x4)) || (cell == 8 && (tabShoulders & 0x1));
		const bool tabR1 = (cell == 4 && (tabShoulders & 0x8)) || (cell == 5 && (tabShoulders & 0x2));
		if (tabL1) {
			item = KeyboardItem(CrimsonInput::MENU_BIND_TAB_L1);
		}
		else if (tabR1) {
			item = KeyboardItem(CrimsonInput::MENU_BIND_TAB_R1);
		}
		else {
			item = BindItem(GetRuntimeProfile(activeCrimsonInput).binds[CELL_KEYBOARD_BIND[sheetCell]]);
		}
	}

	if (item.icon == FooterIcon::None && sheetCell >= 0) {
		item.icon = FooterIcon::Sheet;
		item.cell = sheetCell;
	}
	return item;
}

struct InlineIconCaches {
	const PromptSheet* prompts = nullptr;
	bool promptsTried = false;
	Texture2DD3D11* keyTexture = nullptr;
	Texture2DD3D11* mouseTexture = nullptr;
};

static bool DrawInlineIconItem(ImDrawList* drawList, const FooterItem& item, const ImVec2& center, float iconH, bool autoPrompts, InlineIconCaches& caches, float* outWidth = nullptr) {
	float iconWidth = 0.0f;
	if (item.icon == FooterIcon::Sheet) {
		if (item.cell < 0 || item.cell >= 16) {
			return false;
		}
		if (!caches.promptsTried) {
			caches.promptsTried = true;
			caches.prompts = PromptsTexture(autoPrompts ? AutoPackName() : s_appliedPack.c_str(), autoPrompts);
		}
		if (!caches.prompts) {
			return false;
		}
		iconWidth = SheetIconWidth(item.cell, iconH);
	}
	else if (item.icon == FooterIcon::Key) {
		if (!caches.keyTexture) {
			caches.keyTexture = KeyTexture();
		}
		if (!caches.keyTexture) {
			return false;
		}
		iconWidth = iconH * caches.keyTexture->GetWidth() / caches.keyTexture->GetHeight();
	}
	else if (item.icon == FooterIcon::Mouse) {
		if (!caches.mouseTexture) {
			caches.mouseTexture = MouseTexture();
		}
		if (!caches.mouseTexture) {
			return false;
		}
		iconWidth = iconH * caches.mouseTexture->GetWidth() / caches.mouseTexture->GetHeight();
	}
	else {
		return false;
	}

	if (iconWidth <= 0.0f) {
		return false;
	}

	const ImVec2 pos(center.x - iconWidth * 0.5f, center.y - iconH * 0.5f);
	if (item.icon == FooterIcon::Sheet) {
		DrawSheetIcon(drawList, caches.prompts->id, item.cell, pos, iconH);
	}
	else if (item.icon == FooterIcon::Key) {
		DrawKeyIcon(drawList, caches.keyTexture, iconWidth, item.keyLabel, pos, iconH);
	}
	else {
		DrawMouseIcon(drawList, caches.mouseTexture, iconWidth, item.mouseButton, pos, iconH);
	}
	if (outWidth) {
		*outWidth = iconWidth;
	}
	return true;
}

void DrawInlineIcons() {
	s_panelFrame++;

	const int count = s_iconBuildingCount;
	s_iconDrawnCount = count;
	for (int i = 0; i < count; i++) {
		s_iconDrawn[i] = s_iconBuilding[i];
	}
	s_iconBuildingCount = 0;

	const int meshCount = s_meshGlyphBuildingCount;
	s_meshGlyphDrawnCount = meshCount;
	for (int i = 0; i < meshCount; i++) {
		s_meshGlyphDrawn[i] = s_meshGlyphBuilding[i];
	}
	s_meshGlyphBuildingCount = 0;

	s_panelOverlayDrawnCount = s_panelOverlayBuildingCount;
	for (int i = 0; i < s_panelOverlayDrawnCount; i++) {
		s_panelOverlayDrawn[i] = s_panelOverlayBuilding[i];
	}
	s_panelOverlayBuildingCount = 0;

	s_panelPacketDrawnCount = s_panelPacketBuildingCount;
	for (int i = 0; i < s_panelPacketDrawnCount; i++) {
		s_panelPacketDrawn[i] = s_panelPacketBuilding[i];
	}
	s_panelPacketBuildingCount = 0;

	s_gameLabelDrawnCount = s_gameLabelBuildingCount;
	for (int i = 0; i < s_gameLabelDrawnCount; i++) {
		s_gameLabelDrawn[i] = s_gameLabelBuilding[i];
	}
	s_gameLabelBuildingCount = 0;

	if (s_meshCaptureFrozen) {
		s_meshCaptureBuildingCount = 0;
	}
	else {
		s_meshCaptureDrawnCount = s_meshCaptureBuildingCount;
		std::memcpy(s_meshCaptureDrawn, s_meshCaptureBuilding, sizeof(MeshCaptureEntry) * s_meshCaptureBuildingCount);
		s_meshPromptSrvDrawnCount = s_meshPromptSrvCount;
		std::memcpy(s_meshPromptSrvsDrawn, s_meshPromptSrvs, sizeof(void*) * s_meshPromptSrvCount);
		std::memcpy(s_meshPromptTexturesDrawn, s_meshPromptTextures, sizeof(GfxTexture*) * s_meshPromptSrvCount);
		s_meshPromptPacSlotsDrawn = s_meshPromptPacSlots;
		s_meshPromptValidTexturesDrawn = s_meshPromptValidTextures;
		s_meshCaptureBuildingCount = 0;
	}
	s_meshCaptureRefreshed = false;

	g_inlineIconsDrawn = 0;
	g_meshGlyphsDrawn = 0;
	g_panelGlyphsDrawn = 0;
	s_panelGlyphDrawnCount = 0;

	const bool drawTextIcons = g_replaceInlineTextIcons && s_iconDrawnCount > 0;
	const bool drawMeshGlyphs = g_replaceMeshGlyphs && s_meshGlyphDrawnCount > 0;
	const bool drawPanelGlyphs = g_drawPanelGlyphs && s_panelOverlayDrawnCount > 0;
	const bool drawGameLabels = g_imguiGameLabels && s_gameLabelDrawnCount > 0;
	if (!drawTextIcons && !drawMeshGlyphs && !drawPanelGlyphs && !drawGameLabels) {
		return;
	}

	ImDrawList* drawList = ImGui::GetBackgroundDrawList();
	const ImGuiIO& io = ImGui::GetIO();
	if (!drawList || io.DisplaySize.x <= 0.0f || io.DisplaySize.y <= 0.0f) {
		return;
	}

	FadeTintScope fadeTint;

	const bool autoPrompts = activeCrimsonConfig.System.buttonPrompts == "Auto";
	const bool keyboardMouse = autoPrompts && CrimsonMouse::KeyboardLastUsed();
	const CrimsonMouseMenu::ActiveFooterScreens active = CrimsonMouseMenu::GetActiveFooterScreens();
	const uint8 tabBits = active.screen >= 0 ? CrimsonMouseMenu::ScreenShoulderBits(active.screen) : 0;
	InlineIconCaches caches;

	if (drawGameLabels) {
		ImFont* font = UI::g_ImGuiFont_Benguiat256 ? UI::g_ImGuiFont_Benguiat256 : ImGui::GetFont();
		if (font) {
			for (int i = 0; i < s_gameLabelDrawnCount; i++) {
				const GameLabel& label = s_gameLabelDrawn[i];
				bool ok = false;
				const ImVec2 min = CrimsonMouseMenu::PenToScreen(static_cast<float>(label.x), static_cast<float>(label.y), ok);
				if (!ok) {
					continue;
				}
				const ImVec2 max = CrimsonMouseMenu::PenToScreen(
					static_cast<float>(label.x + label.w), static_cast<float>(label.y + label.h), ok);
				if (!ok || max.y <= min.y || max.x <= min.x) {
					continue;
				}

				const float size = (max.y - min.y) * g_gameLabelScale;
				const ImVec2 textSize = font->CalcTextSizeA(size, FLT_MAX, 0.0f, label.text);
				const ImVec2 pos(min.x, min.y + (max.y - min.y - textSize.y) * 0.5f + g_gameLabelOffsetY);
				DrawFooterLabel(drawList, font, label.text, pos, size);
			}
		}
	}

	if (drawTextIcons) {
		for (int i = 0; i < s_iconDrawnCount; i++) {
			const InlineIcon& icon = s_iconDrawn[i];
			if (!IsInlineIconCode(icon.code) || icon.cell < 0 || icon.cell >= 16) {
				continue;
			}

			bool ok = false;
			const ImVec2 min = CrimsonMouseMenu::PenToScreen(static_cast<float>(icon.x), static_cast<float>(icon.y), ok);
			if (!ok) {
				continue;
			}
			const ImVec2 max = CrimsonMouseMenu::PenToScreen(
				static_cast<float>(icon.x + icon.w), static_cast<float>(icon.y + icon.h), ok);
			if (!ok || max.y <= min.y || max.x <= min.x) {
				continue;
			}

			const FooterItem item = InlineIconItem(icon.code, icon.cell, keyboardMouse, icon.menuText ? tabBits : 0);
			const ImVec2 center((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
			if (DrawInlineIconItem(drawList, item, center, max.y - min.y, autoPrompts, caches)) {
				g_inlineIconsDrawn++;
			}
		}
	}

	if (drawMeshGlyphs) {
		for (int i = 0; i < s_meshGlyphDrawnCount; i++) {
			const MeshGlyphDraw& glyph = s_meshGlyphDrawn[i];
			const ImVec2 min(glyph.minX, glyph.minY);
			const ImVec2 max(glyph.maxX, glyph.maxY);
			if (max.y <= min.y || max.x <= min.x) {
				continue;
			}

			// Mesh glyphs are always tabs
			const FooterItem item = InlineIconItem(glyph.cell, glyph.cell, keyboardMouse, 0xF);
			const ImVec2 center((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
			if (DrawInlineIconItem(drawList, item, center, max.y - min.y, autoPrompts, caches)) {
				g_meshGlyphsDrawn++;
			}
		}
	}

	if (drawPanelGlyphs) {
		const std::vector<PanelOverlay>& overlays = PanelOverlayList();
		for (int i = 0; i < s_panelOverlayDrawnCount; i++) {
			const PanelOverlayDraw& overlayDraw = s_panelOverlayDrawn[i];
			if (overlayDraw.overlay < 0 || overlayDraw.overlay >= static_cast<int>(overlays.size())) {
				continue;
			}
			const float rectW = overlayDraw.rect[2] - overlayDraw.rect[0];
			const float rectH = overlayDraw.rect[3] - overlayDraw.rect[1];
			if (rectW <= 0.0f || rectH <= 0.0f) {
				continue;
			}
			const PanelOverlay& overlay = overlays[overlayDraw.overlay];
			for (int slotIndex = 0; slotIndex < static_cast<int>(overlay.slots.size()); slotIndex++) {
				const PanelSlot& slot = overlay.slots[slotIndex];
				if (slot.cell < 0 || slot.cell >= 16) {
					continue;
				}
				const float iconH = slot.scale * rectH;
				if (iconH <= 0.0f) {
					continue;
				}
				const ImVec2 center(overlayDraw.rect[0] + slot.x * rectW, overlayDraw.rect[1] + slot.y * rectH);
				const FooterItem item = InlineIconItem(slot.cell, slot.cell, keyboardMouse, 0);
				float iconWidth = 0.0f;
				if (!DrawInlineIconItem(drawList, item, center, iconH, autoPrompts, caches, &iconWidth)) {
					continue;
				}
				g_panelGlyphsDrawn++;
				if (s_panelGlyphDrawnCount < PANEL_GLYPH_DRAW_CAPACITY) {
					PanelGlyphDraw& glyph = s_panelGlyphDrawn[s_panelGlyphDrawnCount++];
					glyph.overlay = overlayDraw.overlay;
					glyph.slot = slotIndex;
					glyph.cell = slot.cell;
					glyph.rect[0] = center.x - iconWidth * 0.5f;
					glyph.rect[1] = center.y - iconH * 0.5f;
					glyph.rect[2] = center.x + iconWidth * 0.5f;
					glyph.rect[3] = center.y + iconH * 0.5f;
				}
			}
		}
	}
}

void InitHooks() {
	static bool run = false;
	if (run) {
		return;
	}
	run = true;

	// dmc3.exe+2F0B20 - 40 55 - push rbp
	s_drawMenuTextHook = std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x2F0B20, &DrawMenuTextHook);
	s_drawMenuTextHook->Toggle(true);

	// dmc3.exe+2F09B0 - 48 89 5C 24 08 - mov [rsp+8],rbx
	s_menuTextDrawBtnIconHook = std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x2F09B0, &MenuTextDrawBtnIconHook);
	s_menuTextDrawBtnIconHook->Toggle(true);

	// dmc3.exe+2EFF70 - 48 89 5C 24 08 - mov [rsp+8],rbx
	s_tutorialTextDrawBtnIconHook = std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x2EFF70, &TutorialTextDrawBtnIconHook);
	s_tutorialTextDrawBtnIconHook->Toggle(true);

	// dmc3.exe+2E0840 - 40 57 48 83 EC 50 - push rdi / sub rsp,50h
	s_iconSpriteEmitHook = std::make_unique<Utility::Detour_t>((uintptr_t)appBaseAddr + 0x2E0840, &IconSpriteEmitHook);
	s_iconSpriteEmitHook->Toggle(true);
}

}

namespace CrimsonButtonPromptsDebug {

namespace {

const char* const MODE_NAMES[] = { "Ours", "Hybrid", "Game" };
const char* const SOURCE_NAMES[] = { "Ours", "Game" };
const char* const GROUP_NAMES[CrimsonButtonPrompts::PROMPT_GROUP_COUNT] = { "Confirm/Back", "Tabs", "Info" };

bool IsActiveScreen(const CrimsonButtonPrompts::ScreenPromptSettings& settings, const CrimsonMouseMenu::ActiveFooterScreens& active) {
	if (active.screen >= 0 && settings.screen == CrimsonMouseMenu::ScreenName(active.screen)) {
		return true;
	}
	return active.popup >= 0 && settings.screen == CrimsonMouseMenu::ScreenName(active.popup);
}

void AppendStreamHex(std::string& out, const uint8 bytes[4][16]) {
	for (int vertex = 0; vertex < 4; vertex++) {
		if (vertex) {
			out += '|';
		}
		char hex[4];
		for (int i = 0; i < 16; i++) {
			std::snprintf(hex, sizeof(hex), "%02X", bytes[vertex][i]);
			out += hex;
		}
	}
}

void DrawMeshCaptureSection() {
	static bool showUnmatched = false;
	static bool drawRects = true;

	if (ImGui::CollapsingHeader("id440 mesh capture")) {
		ImGui::Checkbox("Capture", &CrimsonButtonPrompts::g_captureMenuMeshes);
		ImGui::SameLine();
		bool frozen = CrimsonButtonPrompts::GetMeshCaptureFrozen();
		if (ImGui::Checkbox("Freeze", &frozen)) {
			CrimsonButtonPrompts::SetMeshCaptureFrozen(frozen);
		}
		ImGui::SameLine();
		ImGui::Checkbox("Show unmatched packets", &showUnmatched);
		ImGui::SameLine();
		ImGui::Checkbox("Draw rects", &drawRects);

		int count = 0;
		const CrimsonButtonPrompts::MeshCaptureEntry* capture = CrimsonButtonPrompts::GetMeshCapture(count);
		int matched = 0;
		for (int i = 0; i < count; i++) {
			if (capture[i].matchSlot >= 0) {
				matched++;
			}
		}
		ImGui::Text("Matched: %d / %d", matched, count);

		const uint64* strides = CrimsonButtonPrompts::GetMeshCaptureStrides();
		ImGui::TextUnformatted("Strides:");
		for (int i = 0; i < 9; i++) {
			ImGui::SameLine();
			ImGui::Text("%d:%llu", i, static_cast<unsigned long long>(strides[i]));
		}

		int pacSlots = 0;
		int validTextures = 0;
		CrimsonButtonPrompts::GetMeshPromptDiag(pacSlots, validTextures);
		void* const* promptSrvs = nullptr;
		const int promptSrvCount = CrimsonButtonPrompts::GetMeshPromptSrvs(promptSrvs);
		GfxTexture* const* promptTextures = nullptr;
		CrimsonButtonPrompts::GetMeshPromptTextures(promptTextures);
		ImGui::Text("Prompt pac slots: %d, valid textures: %d, SRVs: %d", pacSlots, validTextures, promptSrvCount);
		for (int i = 0; i < promptSrvCount; i++) {
			ImGui::Text("  0x%llX -> 0x%llX",
				static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(promptTextures[i])),
				static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(promptSrvs[i])));
		}

		if (ImGui::Button("Copy capture")) {
			std::string text;
			char line[512];
			std::snprintf(line, sizeof(line), "Prompt pac slots: %d, valid textures: %d, SRVs: %d", pacSlots, validTextures, promptSrvCount);
			text += line;
			for (int i = 0; i < promptSrvCount; i++) {
				std::snprintf(line, sizeof(line), " 0x%llX->0x%llX",
					static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(promptTextures[i])),
					static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(promptSrvs[i])));
				text += line;
			}
			text += '\n';
			for (int i = 0; i < count; i++) {
				const auto& entry = capture[i];
				if (!showUnmatched && entry.matchSlot < 0) {
					continue;
				}
				const int written = std::snprintf(line, sizeof(line),
					"%d packet=0x%llX model=0x%llX mesh=%d slot=%d srv0=0x%llX verts=%u indices=%u topo=%u flags=0x%X key=0x%X hasRect=%d rect=%.1f,%.1f,%.1f,%.1f tex=%ux%u fmt=%u stride2=%llu stride8=%llu s2=",
					i,
					static_cast<unsigned long long>(entry.packet),
					static_cast<unsigned long long>(entry.model),
					entry.meshIndex,
					entry.matchSlot,
					static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(entry.srv0)),
					entry.vertexCount,
					entry.indexCount,
					entry.topology,
					entry.flags,
					entry.renderKey,
					entry.hasRect ? 1 : 0,
					entry.rect[0], entry.rect[1], entry.rect[2], entry.rect[3],
					entry.texWidth, entry.texHeight, entry.texFormat,
					static_cast<unsigned long long>(entry.stride2),
					static_cast<unsigned long long>(entry.stride8));
				if (written <= 0) {
					continue;
				}
				text.append(line, static_cast<size_t>(written) < sizeof(line) ? static_cast<size_t>(written) : sizeof(line) - 1);
				AppendStreamHex(text, entry.stream2);
				text += " s8=";
				AppendStreamHex(text, entry.stream8);
				text += '\n';
			}
			ImGui::SetClipboardText(text.c_str());
		}

		const ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable
			| ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoSavedSettings;
		if (ImGui::BeginTable("meshcapture", 14, tableFlags, ImVec2(0.0f, 300.0f))) {
			ImGui::TableSetupScrollFreeze(0, 1);
			ImGui::TableSetupColumn("idx");
			ImGui::TableSetupColumn("packet");
			ImGui::TableSetupColumn("model");
			ImGui::TableSetupColumn("mesh");
			ImGui::TableSetupColumn("slot");
			ImGui::TableSetupColumn("srv0");
			ImGui::TableSetupColumn("verts");
			ImGui::TableSetupColumn("idx count");
			ImGui::TableSetupColumn("topo");
			ImGui::TableSetupColumn("flags");
			ImGui::TableSetupColumn("key");
			ImGui::TableSetupColumn("rect");
			ImGui::TableSetupColumn("tex");
			ImGui::TableSetupColumn("fmt");
			ImGui::TableHeadersRow();

			for (int i = 0; i < count; i++) {
				const auto& entry = capture[i];
				if (!showUnmatched && entry.matchSlot < 0) {
					continue;
				}

				ImGui::TableNextRow();
				ImGui::PushID(i);

				ImGui::TableNextColumn();
				char indexLabel[16];
				std::snprintf(indexLabel, sizeof(indexLabel), "%d", i);
				const bool open = ImGui::TreeNodeEx(indexLabel, ImGuiTreeNodeFlags_SpanAvailWidth);
				ImGui::TableNextColumn();
				ImGui::Text("0x%llX", static_cast<unsigned long long>(entry.packet));
				ImGui::TableNextColumn();
				ImGui::Text("0x%llX", static_cast<unsigned long long>(entry.model));
				ImGui::TableNextColumn();
				ImGui::Text("%d", entry.meshIndex);
				ImGui::TableNextColumn();
				ImGui::Text("%d", entry.matchSlot);
				ImGui::TableNextColumn();
				ImGui::Text("0x%llX", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(entry.srv0)));
				ImGui::TableNextColumn();
				ImGui::Text("%u", entry.vertexCount);
				ImGui::TableNextColumn();
				ImGui::Text("%u", entry.indexCount);
				ImGui::TableNextColumn();
				ImGui::Text("%u", entry.topology);
				ImGui::TableNextColumn();
				ImGui::Text("0x%X", entry.flags);
				ImGui::TableNextColumn();
				ImGui::Text("0x%X", entry.renderKey);
				ImGui::TableNextColumn();
				if (entry.hasRect) {
					ImGui::Text("%.0f,%.0f - %.0f,%.0f", entry.rect[0], entry.rect[1], entry.rect[2], entry.rect[3]);
				}
				ImGui::TableNextColumn();
				ImGui::Text("%ux%u", entry.texWidth, entry.texHeight);
				ImGui::TableNextColumn();
				ImGui::Text("%u", entry.texFormat);

				if (open) {
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(11);
					char row[48];
					for (int vertex = 0; vertex < 4; vertex++) {
						int length = std::snprintf(row, sizeof(row), "s2[%d] ", vertex);
						for (int b = 0; b < 16; b++) {
							length += std::snprintf(row + length, sizeof(row) - length, "%02X", entry.stream2[vertex][b]);
						}
						ImGui::TextUnformatted(row);
						length = std::snprintf(row, sizeof(row), "s8[%d] ", vertex);
						for (int b = 0; b < 16; b++) {
							length += std::snprintf(row + length, sizeof(row) - length, "%02X", entry.stream8[vertex][b]);
						}
						ImGui::TextUnformatted(row);
					}
					ImGui::TreePop();
				}
				ImGui::PopID();
			}
			ImGui::EndTable();
		}
	}

	if (!drawRects) {
		return;
	}

	int count = 0;
	const CrimsonButtonPrompts::MeshCaptureEntry* capture = CrimsonButtonPrompts::GetMeshCapture(count);
	ImDrawList* drawList = ImGui::GetForegroundDrawList();
	for (int i = 0; i < count; i++) {
		const auto& entry = capture[i];
		if (entry.matchSlot < 0 || !entry.hasRect) {
			continue;
		}
		const ImVec2 min(entry.rect[0], entry.rect[1]);
		const ImVec2 max(entry.rect[2], entry.rect[3]);
		drawList->AddRect(min, max, IM_COL32(255, 255, 0, 255), 0.0f, 0, 1.5f);
		char label[16];
		std::snprintf(label, sizeof(label), "%d", i);
		drawList->AddText(min, IM_COL32(255, 255, 0, 255), label);
	}
}

void DrawMeshGlyphsSection() {
	static const int ROLE_CELL_VALUES[] = { 7, 4, 8, 5 };
	static const char* const ROLE_CELL_NAMES[] = { "L1 (7)", "R1 (4)", "L2 (8)", "R2 (5)" };

	if (!ImGui::CollapsingHeader("Mesh glyphs")) {
		return;
	}

	ImGui::Checkbox("Replace mesh glyphs", &CrimsonButtonPrompts::g_replaceMeshGlyphs);
	ImGui::SameLine();
	ImGui::Text("Drawn: %d", CrimsonButtonPrompts::g_meshGlyphsDrawn);

	constexpr int ROW_CAP = 64;
	CrimsonMouseMenu::RoleMeshInfo meshes[ROW_CAP];
	const int meshCount = CrimsonMouseMenu::GetActiveRoleMeshes(meshes, ROW_CAP);
	const ImVec2 mouse = ImGui::GetIO().MousePos;

	const ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable
		| ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoSavedSettings;

	if (ImGui::BeginTable("rolem eshes", 6, tableFlags, ImVec2(0.0f, 160.0f))) {
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("screen");
		ImGui::TableSetupColumn("role");
		ImGui::TableSetupColumn("mesh");
		ImGui::TableSetupColumn("drawn");
		ImGui::TableSetupColumn("rect");
		ImGui::TableSetupColumn("add");
		ImGui::TableHeadersRow();

		static int rowCells[ROW_CAP] = {};
		static char rowRoles[ROW_CAP][8] = {};

		for (int i = 0; i < meshCount; i++) {
			const auto& mesh = meshes[i];
			ImGui::PushID(i);
			if (std::strcmp(rowRoles[i], mesh.role) != 0) {
				std::snprintf(rowRoles[i], sizeof(rowRoles[i]), "%s", mesh.role);
				rowCells[i] = 7;
				if (std::strcmp(mesh.role, "R1") == 0) {
					rowCells[i] = 4;
				}
				else if (std::strcmp(mesh.role, "L2") == 0) {
					rowCells[i] = 8;
				}
				else if (std::strcmp(mesh.role, "R2") == 0) {
					rowCells[i] = 5;
				}
			}

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(mesh.screen);
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(mesh.role);
			ImGui::TableNextColumn();
			ImGui::Text("M%X_%d", mesh.meshOffset, mesh.meshIndex);
			ImGui::TableNextColumn();
			ImGui::Text("%d", mesh.drawn ? 1 : 0);
			ImGui::TableNextColumn();
			bool rectHovered = false;
			if (mesh.drawn) {
				ImGui::Text("%.0f,%.0f - %.0f,%.0f", mesh.rect[0], mesh.rect[1], mesh.rect[2], mesh.rect[3]);
				rectHovered = ImGui::IsItemHovered();
			}
			ImGui::TableNextColumn();
			int comboIndex = 0;
			for (int c = 0; c < IM_ARRAYSIZE(ROLE_CELL_VALUES); c++) {
				if (ROLE_CELL_VALUES[c] == rowCells[i]) {
					comboIndex = c;
					break;
				}
			}
			if (ImGui::Combo("##cell", &comboIndex, ROLE_CELL_NAMES, IM_ARRAYSIZE(ROLE_CELL_NAMES))) {
				rowCells[i] = ROLE_CELL_VALUES[comboIndex];
			}
			ImGui::SameLine();
			if (ImGui::Button("Add glyph")) {
				CrimsonButtonPrompts::AddMeshGlyphEntry(mesh.screen, mesh.meshOffset, mesh.meshIndex, rowCells[i]);
			}
			const bool buttonHovered = ImGui::IsItemHovered();
			if (mesh.drawn) {
				const ImVec2 min(mesh.rect[0], mesh.rect[1]);
				const ImVec2 max(mesh.rect[2], mesh.rect[3]);
				const bool overRect = mouse.x >= min.x && mouse.x < max.x && mouse.y >= min.y && mouse.y < max.y;
				if (buttonHovered || rectHovered || overRect) {
					ImGui::GetForegroundDrawList()->AddRect(min, max, IM_COL32(255, 128, 0, 255), 0.0f, 0, 2.0f);
				}
			}
			ImGui::PopID();
		}
		ImGui::EndTable();
	}

	const std::vector<CrimsonButtonPrompts::MeshGlyph>& glyphs = CrimsonButtonPrompts::MeshGlyphList();
	if (ImGui::BeginTable("meshglyphtable", 4, tableFlags, ImVec2(0.0f, 120.0f))) {
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("screen");
		ImGui::TableSetupColumn("mesh");
		ImGui::TableSetupColumn("cell");
		ImGui::TableSetupColumn("remove");
		ImGui::TableHeadersRow();

		for (int i = 0; i < static_cast<int>(glyphs.size()); i++) {
			const CrimsonButtonPrompts::MeshGlyph& glyph = glyphs[i];
			ImGui::PushID(i);
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(glyph.screen.c_str());
			ImGui::TableNextColumn();
			ImGui::Text("M%X_%d", glyph.meshOffset, glyph.meshIndex);
			ImGui::TableNextColumn();
			ImGui::Text("%d", glyph.cell);
			ImGui::TableNextColumn();
			const bool removed = ImGui::SmallButton("x");
			ImGui::PopID();
			if (removed) {
				CrimsonButtonPrompts::RemoveMeshGlyphEntry(i);
				break;
			}
		}
		ImGui::EndTable();
	}

	if (ImGui::Button("Reset")) {
		CrimsonButtonPrompts::ResetMeshGlyphs();
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy as code##meshglyphs")) {
		std::string text = "constexpr DefaultMeshGlyph DEFAULT_MESH_GLYPHS[] = {\n";
		char line[160];
		for (const auto& glyph : glyphs) {
			std::snprintf(line, sizeof(line), "\t{ \"%s\", 0x%X, %d, %d },\n",
				glyph.screen.c_str(), static_cast<unsigned>(glyph.meshOffset), glyph.meshIndex, glyph.cell);
			text += line;
		}
		text += "};";
		ImGui::SetClipboardText(text.c_str());
	}
}

const char* const PANEL_CELL_NAMES[16] = {
	"0 Circle", "1 Triangle", "2 Square", "3 Cross",
	"4 R1", "5 R2", "6 R3", "7 L1",
	"8 L2", "9 L3", "10 Right", "11 Up",
	"12 Left", "13 Down", "14 Select", "15 Start",
};

void DrawPanelGlyphsSection() {
	if (!ImGui::CollapsingHeader("Panel glyphs")) {
		return;
	}

	ImGui::Checkbox("Draw panel glyphs", &CrimsonButtonPrompts::g_drawPanelGlyphs);
	ImGui::SameLine();
	ImGui::Checkbox("List panel textures", &CrimsonButtonPrompts::g_listPanelTextures);
	ImGui::SameLine();
	ImGui::Text("Drawn: %d", CrimsonButtonPrompts::g_panelGlyphsDrawn);

	const ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable
		| ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoSavedSettings;
	ImDrawList* foreground = ImGui::GetForegroundDrawList();
	const ImVec2 mouse = ImGui::GetIO().MousePos;

	int packetCount = 0;
	const CrimsonButtonPrompts::PanelPacketEntry* packets = CrimsonButtonPrompts::GetPanelPackets(packetCount);
	if (ImGui::BeginTable("panelpackets", 6, tableFlags, ImVec2(0.0f, 160.0f))) {
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("screen");
		ImGui::TableSetupColumn("texture");
		ImGui::TableSetupColumn("size");
		ImGui::TableSetupColumn("mesh");
		ImGui::TableSetupColumn("rect");
		ImGui::TableSetupColumn("track");
		ImGui::TableHeadersRow();

		for (int i = 0; i < packetCount; i++) {
			const auto& entry = packets[i];
			ImGui::PushID(i);
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(entry.screen);
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(entry.texture);
			ImGui::TableNextColumn();
			ImGui::Text("%ux%u", entry.width, entry.height);
			ImGui::TableNextColumn();
			ImGui::Text("M%X_%d", entry.meshOffset, entry.meshIndex);
			ImGui::TableNextColumn();
			ImGui::Text("%.0f,%.0f - %.0f,%.0f", entry.rect[0], entry.rect[1], entry.rect[2], entry.rect[3]);
			const bool rectHovered = ImGui::IsItemHovered();
			ImGui::TableNextColumn();
			if (ImGui::Button("Track") && std::strcmp(entry.texture, "?") != 0) {
				CrimsonButtonPrompts::AddPanelOverlay(entry.screen, entry.texture);
			}
			ImGui::PopID();
			const bool overRect = mouse.x >= entry.rect[0] && mouse.x < entry.rect[2] && mouse.y >= entry.rect[1] && mouse.y < entry.rect[3];
			if (rectHovered || overRect) {
				foreground->AddRect(ImVec2(entry.rect[0], entry.rect[1]), ImVec2(entry.rect[2], entry.rect[3]), IM_COL32(255, 128, 0, 255), 0.0f, 0, 2.0f);
			}
		}
		ImGui::EndTable();
	}

	auto& overlays = CrimsonButtonPrompts::PanelOverlayList();
	int overlayDrawCount = 0;
	const CrimsonButtonPrompts::PanelOverlayDraw* overlayDraws = CrimsonButtonPrompts::GetPanelOverlayDraws(overlayDrawCount);
	int glyphDrawCount = 0;
	const CrimsonButtonPrompts::PanelGlyphDraw* glyphDraws = CrimsonButtonPrompts::GetPanelGlyphDraws(glyphDrawCount);

	int removeOverlay = -1;
	for (int i = 0; i < static_cast<int>(overlays.size()); i++) {
		auto& overlay = overlays[i];
		bool currentlyDrawn = false;
		for (int d = 0; d < overlayDrawCount; d++) {
			if (overlayDraws[d].overlay == i) {
				currentlyDrawn = true;
				break;
			}
		}

		std::string label = overlay.screen + "  " + overlay.texture;
		label += "###paneloverlay";
		label += std::to_string(i);
		ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth;
		if (currentlyDrawn) {
			flags |= ImGuiTreeNodeFlags_Selected;
		}
		ImGui::PushID(i);
		if (currentlyDrawn) {
			ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.24f, 0.46f, 0.71f, 0.85f));
			ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.30f, 0.54f, 0.80f, 0.90f));
			ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.34f, 0.60f, 0.86f, 0.95f));
		}
		const bool open = ImGui::TreeNodeEx(label.c_str(), flags);
		if (currentlyDrawn) {
			ImGui::PopStyleColor(3);
		}

		if (open) {
			int removeSlot = -1;
			for (int s = 0; s < static_cast<int>(overlay.slots.size()); s++) {
				auto& slot = overlay.slots[s];
				ImGui::PushID(s);
				int cell = slot.cell;
				ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7.0f);
				if (ImGui::Combo("cell", &cell, PANEL_CELL_NAMES, IM_ARRAYSIZE(PANEL_CELL_NAMES))) {
					slot.cell = cell;
				}
				ImGui::SameLine();
				ImGui::SetNextItemWidth(ImGui::GetFontSize() * 4.0f);
				ImGui::DragFloat("x", &slot.x, 0.001f, 0.0f, 1.0f);
				ImGui::SameLine();
				ImGui::SetNextItemWidth(ImGui::GetFontSize() * 4.0f);
				ImGui::DragFloat("y", &slot.y, 0.001f, 0.0f, 1.0f);
				ImGui::SameLine();
				ImGui::SetNextItemWidth(ImGui::GetFontSize() * 4.0f);
				ImGui::DragFloat("scale", &slot.scale, 0.001f);
				ImGui::SameLine();
				if (ImGui::SmallButton("remove")) {
					removeSlot = s;
				}
				ImGui::PopID();
			}
			if (removeSlot >= 0) {
				overlay.slots.erase(overlay.slots.begin() + removeSlot);
			}
			if (ImGui::Button("Add slot")) {
				CrimsonButtonPrompts::PanelSlot slot;
				slot.cell = 4;
				overlay.slots.push_back(slot);
			}
			ImGui::SameLine();
			if (ImGui::Button("Remove overlay")) {
				removeOverlay = i;
			}
			ImGui::TreePop();
		}
		ImGui::PopID();

		if (removeOverlay >= 0) {
			CrimsonButtonPrompts::RemovePanelOverlay(removeOverlay);
			break;
		}
	}

	// Drawn slot rects only exist while the overlay is actually on screen
	for (int d = 0; d < glyphDrawCount; d++) {
		const auto& glyph = glyphDraws[d];
		foreground->AddRect(ImVec2(glyph.rect[0], glyph.rect[1]), ImVec2(glyph.rect[2], glyph.rect[3]), IM_COL32(255, 255, 0, 255), 0.0f, 0, 1.5f);
	}

	if (ImGui::Button("Reset##panelglyphs")) {
		CrimsonButtonPrompts::ResetPanelOverlays();
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy as code##panelglyphs")) {
		ImGui::SetClipboardText(CrimsonButtonPrompts::PanelOverlaysAsCode().c_str());
	}
}

} // namespace

void Window(bool& open) {
	if (!open) {
		return;
	}
	ImGui::SetNextWindowSize(ImVec2(560.0f, 0.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Button Prompts", &open)) {
		ImGui::End();
		return;
	}

	auto& list = CrimsonButtonPrompts::ScreenPromptSettingsList();
	const CrimsonMouseMenu::ActiveFooterScreens active = CrimsonMouseMenu::GetActiveFooterScreens();
	const char* screenName = active.screen >= 0 ? CrimsonMouseMenu::ScreenName(active.screen) : "none";
	const char* popupName = active.popup >= 0 ? CrimsonMouseMenu::ScreenName(active.popup) : "none";

	ImGui::Checkbox("Replace inline text icons", &CrimsonButtonPrompts::g_replaceInlineTextIcons);
	ImGui::SameLine();
	ImGui::Text("Drawn: %d", CrimsonButtonPrompts::g_inlineIconsDrawn);

	int inlineIconCount = 0;
	const CrimsonButtonPrompts::InlineIcon* inlineIcons = CrimsonButtonPrompts::GetInlineIcons(inlineIconCount);
	char inlineIconsLabel[48];
	std::snprintf(inlineIconsLabel, sizeof(inlineIconsLabel), "Inline icons (%d)###inlineicons", inlineIconCount);
	if (ImGui::TreeNode(inlineIconsLabel)) {
		for (int i = 0; i < inlineIconCount; i++) {
			const auto& icon = inlineIcons[i];
			ImGui::Text("0x%02X cell %d sheet %d pen %d,%d %dx%d",
				static_cast<unsigned>(icon.code), icon.cell, CrimsonButtonPrompts::GameCellToSheet(icon.cell),
				icon.x, icon.y, icon.w, icon.h);
		}
		ImGui::TreePop();
	}
	ImGui::Checkbox("ImGui game footer labels", &CrimsonButtonPrompts::g_imguiGameLabels);
	ImGui::SliderFloat("Label scale", &CrimsonButtonPrompts::g_gameLabelScale, 0.5f, 2.0f);
	ImGui::SliderFloat("Label Y offset", &CrimsonButtonPrompts::g_gameLabelOffsetY, -40.0f, 40.0f);
	ImGui::Text("Labels this frame: %d", CrimsonButtonPrompts::GameLabelCount());
	ImGui::Text("Screen: %s", screenName);
	ImGui::SameLine();
	ImGui::Text("Popup: %s", popupName);

	static bool onlyActive = false;
	ImGui::Checkbox("Only active", &onlyActive);
	if (ImGui::Button("Copy as code")) {
		ImGui::SetClipboardText(CrimsonButtonPrompts::ScreenPromptSettingsAsCode().c_str());
	}
	ImGui::SameLine();
	if (ImGui::Button("Reset all")) {
		CrimsonButtonPrompts::ResetScreenPromptSettings(nullptr);
	}
	ImGui::Separator();

	DrawMeshCaptureSection();
	DrawMeshGlyphsSection();
	DrawPanelGlyphsSection();

	for (auto& settings : list) {
		const bool activeScreen = IsActiveScreen(settings, active);
		if (onlyActive && !activeScreen) {
			continue;
		}

		const bool modified = !CrimsonButtonPrompts::IsDefaultScreenPromptSettings(settings);
		std::string header = settings.screen;
		if (modified) {
			header += "*";
		}
		if (activeScreen) {
			header += " (active)";
		}
		header += "###";
		header += settings.screen;

		ImGui::PushID(settings.screen.c_str());
		if (activeScreen) {
			ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.24f, 0.46f, 0.71f, 0.85f));
			ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.30f, 0.54f, 0.80f, 0.90f));
			ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.34f, 0.60f, 0.86f, 0.95f));
		}
		const bool expanded = ImGui::CollapsingHeader(header.c_str());
		if (activeScreen) {
			ImGui::PopStyleColor(3);
		}

		if (expanded) {
			ImGui::Checkbox("Visible", &settings.visible);
			int mode = static_cast<int>(settings.mode);
			if (ImGui::Combo("Mode", &mode, MODE_NAMES, IM_ARRAYSIZE(MODE_NAMES))) {
				settings.mode = static_cast<CrimsonButtonPrompts::PromptMode>(mode);
			}

			for (int group = 0; group < CrimsonButtonPrompts::PROMPT_GROUP_COUNT; group++) {
				ImGui::PushID(group);
				ImGui::Checkbox(GROUP_NAMES[group], &settings.groups[group].enabled);
				if (settings.mode == CrimsonButtonPrompts::PromptMode::Hybrid) {
					ImGui::SameLine();
					int source = static_cast<int>(settings.groups[group].source);
					if (ImGui::Combo("Source", &source, SOURCE_NAMES, IM_ARRAYSIZE(SOURCE_NAMES))) {
						settings.groups[group].source = static_cast<CrimsonButtonPrompts::PromptSource>(source);
					}
				}
				if (group == CrimsonButtonPrompts::PROMPT_GROUP_CONFIRM_BACK) {
					ImGui::Indent();
					ImGui::Checkbox("Confirm", &settings.showConfirm);
					ImGui::SameLine();
					ImGui::Checkbox("Back", &settings.showBack);
					ImGui::Unindent();
				}
				ImGui::PopID();
			}

			ImGui::InputText("Tab label", settings.tabLabel, sizeof(settings.tabLabel));
			ImGui::InputText("Info label", settings.infoLabel, sizeof(settings.infoLabel));
			ImGui::SliderFloat("Scale", &settings.scale, 0.25f, 3.0f);
			ImGui::DragFloat("Offset X", &settings.offsetX, 1.0f, 0.0f, 0.0f, "%.1f");
			ImGui::DragFloat("Offset Y", &settings.offsetY, 1.0f, 0.0f, 0.0f, "%.1f");
			if (ImGui::Button("Reset")) {
				CrimsonButtonPrompts::ResetScreenPromptSettings(settings.screen.c_str());
			}
		}
		ImGui::PopID();
	}

	ImGui::End();
}

} // namespace CrimsonButtonPromptsDebug
