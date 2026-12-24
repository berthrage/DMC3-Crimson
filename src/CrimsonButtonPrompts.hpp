#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "Core/DataTypes.hpp"

struct GfxTexture;

namespace CrimsonButtonPrompts {

// The folders under Paths::buttons
extern std::vector<std::string> names;

// Rescans Paths::buttons, every folder with both prompt files becomes an entry
void Scan();

// Points the loaded font/menu textures at the selected DDS files
bool Apply(const std::string& name);

// Pack the active pad maps to, "Xbox" or the first installed one when that's missing
const char* AutoPackName();

// Re-evaluates Auto on pad use
void UpdateAuto();

enum class PromptMode : uint8 {
	Ours,
	Hybrid,
	Game,
};

enum class PromptSource : uint8 {
	Ours,
	Game,
};

enum PromptGroup {
	PROMPT_GROUP_CONFIRM_BACK,
	PROMPT_GROUP_TABS,
	PROMPT_GROUP_INFO,
	PROMPT_GROUP_COUNT,
};

struct PromptGroupSettings {
	bool enabled = false;
	PromptSource source = PromptSource::Ours;
};

struct ScreenPromptSettings {
	std::string screen;
	bool visible = true;
	PromptMode mode = PromptMode::Game;
	PromptGroupSettings groups[PROMPT_GROUP_COUNT];
	bool showConfirm = true;
	bool showBack = true;
	char tabLabel[32] = {};
	char infoLabel[32] = {};
	float scale = 1.0f;
	float offsetX = 0.0f;
	float offsetY = 0.0f; // 1080p px
};

// Runtime settings, built lazily from the defaults table
std::vector<ScreenPromptSettings>& ScreenPromptSettingsList();
const ScreenPromptSettings* FindScreenPromptSettings(const char* screen);
void ResetScreenPromptSettings(const char* screen /*nullptr = all*/);
std::string ScreenPromptSettingsAsCode();
PromptSource EffectiveSource(const ScreenPromptSettings& settings, int group);
bool IsDefaultScreenPromptSettings(const ScreenPromptSettings& settings);

// Native options menu footer, called every present from SwapChainWrapper
void DrawMenuFooter();

// Replaces the game's inline <BTN n> icons, same present pass as the footer
void DrawInlineIcons();

struct InlineIcon {
	int code = 0;
	int cell = 0;
	int x = 0;
	int y = 0;
	int w = 0;
	int h = 0;
	bool menuText = false;
};

// Last present's inline icons, cell is the game's i001_90 cell
const InlineIcon* GetInlineIcons(int& count);
int GameCellToSheet(int cell);

// Menu-model glyphs (e.g. Mission Select's L1/R1) replaced by our sheet icons
struct MeshGlyph {
	std::string screen;
	uint32 meshOffset;
	int meshIndex;
	int cell;
};

const std::vector<MeshGlyph>& MeshGlyphList();
void AddMeshGlyphEntry(const char* screen, uint32 meshOffset, int meshIndex, int cell);
void RemoveMeshGlyphEntry(int index);
void ResetMeshGlyphs();
int FindMeshGlyphCell(const char* screen, uint32 meshOffset, int meshIndex);
bool ShouldDrawMeshGlyphAtNative(const char* screen);

// From the menu mesh packet hook, drawn in screen space on the next DrawInlineIcons
void AddMeshGlyph(int cell, float minX, float minY, float maxX, float maxY);
extern bool g_replaceMeshGlyphs;
extern int g_meshGlyphsDrawn;

// Debug capture of the menu mesh packets drawing with the id440 prompt texture
struct MeshCaptureEntry {
	uintptr_t packet;
	void* srv0;
	uint32 texWidth;
	uint32 texHeight;
	uint32 texFormat;
	int matchSlot;
	float rect[4];
	bool hasRect;
	uint32 vertexCount;
	uint32 indexCount;
	uint32 topology;
	uint32 flags;
	uint32 renderKey;
	int64 model;
	int meshIndex;
	uint64 stride2;
	uint64 stride8;
	uint8 stream2[4][16];
	uint8 stream8[4][16];
};

void OnMeshPacketDrawn(int64 packet, const float* rect, int64 model, int meshIndex);
const MeshCaptureEntry* GetMeshCapture(int& count);
const uint64* GetMeshCaptureStrides();
int GetMeshPromptSrvs(void* const*& out);
int GetMeshPromptTextures(GfxTexture* const*& out);
void GetMeshPromptDiag(int& pacSlots, int& validTextures);
void SetMeshCaptureFrozen(bool frozen);
bool GetMeshCaptureFrozen();

// Panel glyph overlays, our icons on top of panels with pad glyphs baked into their texture
struct PanelSlot {
	int cell = 0;
	float x = 0.5f;
	float y = 0.5f;
	float scale = 0.05f;
};

struct PanelOverlay {
	std::string screen;
	std::string texture;
	std::vector<PanelSlot> slots;
};

std::vector<PanelOverlay>& PanelOverlayList();
void AddPanelOverlay(const char* screen, const char* texture);
void RemovePanelOverlay(int index);
void ResetPanelOverlays();
std::string PanelOverlaysAsCode();
bool HasPanelOverlays();

// "path#subfile" of the texture behind a bound SRV, the cache rebuilds on a miss once per frame
const char* TextureIdForSrv(void* srv);

struct PanelOverlayDraw {
	int overlay;
	float rect[4];
};
const PanelOverlayDraw* GetPanelOverlayDraws(int& count);

struct PanelGlyphDraw {
	int overlay;
	int slot;
	int cell;
	float rect[4];
};
const PanelGlyphDraw* GetPanelGlyphDraws(int& count);

struct PanelPacketEntry {
	char screen[64];
	char texture[160];
	uint32 width;
	uint32 height;
	uint32 meshOffset;
	int meshIndex;
	float rect[4];
};
const PanelPacketEntry* GetPanelPackets(int& count);

// From the menu mesh packet hook, overlays get drawn on the next DrawInlineIcons
void OnPanelPacketDrawn(const char* screen, void* srv, uint32 meshOffset, int meshIndex, const float rect[4]);

extern bool g_drawPanelGlyphs;
extern bool g_listPanelTextures;
extern int g_panelGlyphsDrawn;

void InitHooks();
uintptr_t MenuTextCaller();
void OnMenuTextWords();

// FlushMenuTextSegment entry, hides a game footer label segment so ImGui draws it instead
void OnMenuTextSegmentBegin(char* buf, char** endPtr);
// From the MenuTextRect hook, turns the hidden segment into a GameLabel
void OnMenuTextSegmentDrawn(int32_t startX, int32_t y);
int GameLabelCount();

extern bool g_imguiGameLabels;
extern float g_gameLabelScale;
extern float g_gameLabelOffsetY;

extern bool g_replaceInlineTextIcons;
extern int g_inlineIconsDrawn;
extern bool g_captureMenuMeshes;

extern "C" void ButtonPromptTextureLoad(GfxTexture* texture);

}

namespace CrimsonButtonPromptsDebug {

void Window(bool& open);

}
