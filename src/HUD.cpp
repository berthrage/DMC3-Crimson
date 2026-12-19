// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include "HUD.hpp"
#include "Core/Core.hpp"
#include "File.hpp"
#include "Internal.hpp"
#include "Model.hpp"
#include "Global.hpp"
#include "Vars.hpp"

#include "Core/Macros.h"

#include "Core/DebugSwitch.hpp"
#include "Config.hpp"
#include "CrimsonConfig.hpp"
#include "Actor.hpp"
#include "CrimsonDarkslayer.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonSplitscreen.hpp"
#include "CrimsonUltrawide.hpp"
#include "CrimsonEnemyAITarget.hpp"
#include "Utility/Detour.hpp"
#include "ImGui/imgui.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <intrin.h>
#include <iterator>
#include <limits>
#include <memory>

struct HUDIconHelper {
    byte8* modelFile;
    byte8* textureFile;
};

HUDIconHelper styleIcons[STYLE::MAX]      = {};
HUDIconHelper darkSlayerIcon              = {};
HUDIconHelper quicksilverVergilIcon       = {};
HUDIconHelper doppelgangerVergilIcon      = {};
HUDIconHelper weaponIcons[WEAPON::MAX]    = {};
HUDIconHelper devilTriggerGaugeDante      = {};
HUDIconHelper devilTriggerLightningDante  = {};
HUDIconHelper devilTriggerExplosionDante  = {};
HUDIconHelper devilTriggerGaugeVergil     = {};
HUDIconHelper devilTriggerLightningVergil = {};
HUDIconHelper devilTriggerExplosionVergil = {};
HUDIconHelper hpBarDante   = {};
HUDIconHelper hpFrameDante = {};
HUDIconHelper hpBarVergil   = {};
HUDIconHelper hpFrameVergil = {};
HUDIconHelper hpBackgroundDante   = {};
HUDIconHelper hpBackgroundVergil  = {};

HUDIconHelper lockOnIconDante  = {};
HUDIconHelper lockOnIconVergil = {};

byte8* g_dynamicHUD_id100  = nullptr;
byte8* g_dynamicHUD_id100V = nullptr;

void InitIcons(const std::string& selectedHUD) {
    // Style Icons DAnte

	// Select the right archive source based on the HUD selection
	byte8* id100Arch  = nullptr;
	byte8* id100VArch = nullptr;

	if (selectedHUD == "Crimson HUD" || CrimsonFiles::IsCrimsonHUD2(selectedHUD)) {
		// Load dynamically if not already loaded; moved out of File_Init static loading
		if (!newCrimsonHUD1_0_id_100) {
			std::string hudPath = std::string(Paths::gameMods) + "\\newCrimsonHUD1_0_id_100.pac";
			if (!CrimsonFiles::LoadSinglePAC(hudPath, newCrimsonHUD1_0_id_100)) {
				Log("InitIcons: Failed to load newCrimsonHUD1_0_id_100.pac dynamically, falling back to originals");
			}
		}
		if (!newCrimsonHUD1_0_id_100V) {
			std::string hudPath = std::string(Paths::gameMods) + "\\newCrimsonHUD1_0_id_100V.pac";
			if (!CrimsonFiles::LoadSinglePAC(hudPath, newCrimsonHUD1_0_id_100V)) {
				Log("InitIcons: Failed to load newCrimsonHUD1_0_id_100V.pac dynamically, falling back to originals");
			}
		}
		id100Arch  = newCrimsonHUD1_0_id_100 ? newCrimsonHUD1_0_id_100 : (byte8*)File_staticFiles[id100];
		id100VArch = newCrimsonHUD1_0_id_100V ? newCrimsonHUD1_0_id_100V : (byte8*)File_staticFiles[id100V];
	} else if (selectedHUD == "Classic HUD") {
		id100Arch  = (byte8*)File_staticFiles[id100];
		id100VArch = (byte8*)File_staticFiles[id100V];
	} else if (g_dynamicHUD_id100 != nullptr) {
		id100Arch  = g_dynamicHUD_id100;
		id100VArch = g_dynamicHUD_id100V;
	} else {
		// Fallback — should not be reached if ApplySelectedHUD was called
		id100Arch  = (byte8*)File_staticFiles[id100];
		id100VArch = (byte8*)File_staticFiles[id100V];
	}

	// Helper to get subfile pointer from a PAC archive
	auto SubfilePtr = [](byte8* archive, uint32 fileIndex) -> byte8* {
		if (!archive || !IsArchive(archive)) return nullptr;
		auto& archMeta = *reinterpret_cast<ArchiveMetadata*>(archive);
		if (fileIndex >= archMeta.fileCount) return nullptr;
		return archive + archMeta.fileOffs[fileIndex];
	};

    {
        constexpr uint8 fileIndices[STYLE::MAX] = {
            20,
            22,
            18,
            24,
            26,
            28,
        };
        old_for_all(uint8, style, countof(fileIndices)) {
            auto& item       = styleIcons[style];
            auto& fileIndex  = fileIndices[style];
            item.modelFile   = SubfilePtr(id100Arch, (fileIndex + 1));
            item.textureFile = SubfilePtr(id100Arch, (fileIndex + 0));
        }

        darkSlayerIcon.modelFile           = SubfilePtr(id100VArch, (18 + 1));
        darkSlayerIcon.textureFile         = SubfilePtr(id100VArch, (18 + 0));
        quicksilverVergilIcon.modelFile    = SubfilePtr(id100VArch, (26 + 1));
        quicksilverVergilIcon.textureFile  = SubfilePtr(id100VArch, (26 + 0));
        doppelgangerVergilIcon.modelFile   = SubfilePtr(id100VArch, (28 + 1));
        doppelgangerVergilIcon.textureFile = SubfilePtr(id100VArch, (28 + 0));

        devilTriggerGaugeDante.modelFile   = SubfilePtr(id100Arch, (6));
        devilTriggerGaugeDante.textureFile = SubfilePtr(id100Arch, (0));

        devilTriggerLightningDante.modelFile   = SubfilePtr(id100Arch, (54));
        devilTriggerLightningDante.textureFile = SubfilePtr(id100Arch, (53));

        devilTriggerExplosionDante.modelFile   = SubfilePtr(id100Arch, (57));
        devilTriggerExplosionDante.textureFile = SubfilePtr(id100Arch, (0));

        devilTriggerGaugeVergil.modelFile   = SubfilePtr(id100VArch, (6));
        devilTriggerGaugeVergil.textureFile = SubfilePtr(id100VArch, (0));

        devilTriggerLightningVergil.modelFile   = SubfilePtr(id100VArch, (54));
        devilTriggerLightningVergil.textureFile = SubfilePtr(id100VArch, (53));

        devilTriggerExplosionVergil.modelFile   = SubfilePtr(id100VArch, (57));
        devilTriggerExplosionVergil.textureFile = SubfilePtr(id100VArch, (0));

        // HP Bar — model: 4 = frame, 5 = fill bar; texture: 0 for both
        hpBarDante.modelFile   = SubfilePtr(id100Arch, 5);
        hpBarDante.textureFile = SubfilePtr(id100Arch, 0);
        hpFrameDante.modelFile   = SubfilePtr(id100Arch, 4);
        hpFrameDante.textureFile = SubfilePtr(id100Arch, 0);

        hpBarVergil.modelFile   = SubfilePtr(id100VArch, 5);
        hpBarVergil.textureFile = SubfilePtr(id100VArch, 0);
        hpFrameVergil.modelFile   = SubfilePtr(id100VArch, 4);
        hpFrameVergil.textureFile = SubfilePtr(id100VArch, 0);

        hpBackgroundDante.modelFile   = SubfilePtr(id100Arch, 5);
        hpBackgroundDante.textureFile = SubfilePtr(id100Arch, 0);
        hpBackgroundVergil.modelFile   = SubfilePtr(id100VArch, 5);
        hpBackgroundVergil.textureFile = SubfilePtr(id100VArch, 0);

        // Lock-On icon — texture: 7, model: 8
        lockOnIconDante.modelFile   = SubfilePtr(id100Arch, 8);
        lockOnIconDante.textureFile = SubfilePtr(id100Arch, 7);
        lockOnIconVergil.modelFile   = SubfilePtr(id100VArch, 8);
        lockOnIconVergil.textureFile = SubfilePtr(id100VArch, 7);
    }

    // Weapon Icons Dante
    {
        constexpr uint8 fileIndices[] = {
            42,
            44,
            46,
            48,
            50,
            30,
            32,
            34,
            36,
            38,
        };
        old_for_all(uint8, weapon, countof(fileIndices)) {
            auto& item       = weaponIcons[(WEAPON::REBELLION + weapon)];
            auto& fileIndex  = fileIndices[weapon];
            item.modelFile   = SubfilePtr(id100Arch, (fileIndex + 1));
            item.textureFile = SubfilePtr(id100Arch, (fileIndex + 0));
        }
    }

    // Weapon Icons Vergil
    {
        constexpr uint8 fileIndices[] = {
            42,
            44,
            30,
        };
        old_for_all(uint8, weapon, countof(fileIndices)) {
            auto& item       = weaponIcons[(WEAPON::YAMATO_VERGIL + weapon)];
            auto& fileIndex  = fileIndices[weapon];
            item.modelFile   = SubfilePtr(id100VArch, (fileIndex + 1));
            item.textureFile = SubfilePtr(id100VArch, (fileIndex + 0));
        }
    }
}

uint32 g_hudIconSerial = 0;

void HUD_UpdateStyleIcon(uint8 style, uint8 character, bool darkslayer) {
    g_hudIconSerial++;
    HUD_NoteReload("style icon");
    if ((InCutscene()) || (InCredits()) || (style >= STYLE::MAX)) {
        return;
    }

    auto name_143 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
    if (!name_143) {
        return;
    }
    name_143 -= 0x180;
    auto hudTop    = *reinterpret_cast<byte8**>(name_143 + 0x1B070);
    auto hudBottom = *reinterpret_cast<byte8**>(name_143 + 0x1B078);

    // 0x1AEF0 (0x1B070 - 0x180) -- CUIDCockpit00
	// 0x1AEF8 (0x1B078 - 0x180) -- CUIDCockpit02
	// 0x1AF00 (0x1B080 - 0x180) -- CUIDLockOnCuror
	// 0x1AF08 (0x1B088 - 0x180) -- CUIDPause
	// 0x1AF10 (0x1B090 - 0x180) -- CUIDStylishCombo

    if constexpr (debug) {
        LogFunction();
    }


    auto modelFile   = styleIcons[style].modelFile;
    auto textureFile = styleIcons[style].textureFile;
    auto effectIndex = style;

    if (darkslayer) {
        // Darkslayer reuses Vergil's badge and effect.
        modelFile   = darkSlayerIcon.modelFile;
        textureFile = darkSlayerIcon.textureFile;
        effectIndex = STYLE::DARK_SLAYER;
    }
    else if (((character == CHARACTER::BOB) || (character == CHARACTER::VERGIL))) {

        if (style == STYLE::DARK_SLAYER) {
            modelFile   = darkSlayerIcon.modelFile;
            textureFile = darkSlayerIcon.textureFile;
        } else if (style == STYLE::QUICKSILVER) {
            modelFile   = quicksilverVergilIcon.modelFile;
            textureFile = quicksilverVergilIcon.textureFile;
        } else if (style == STYLE::DOPPELGANGER) {
            modelFile   = doppelgangerVergilIcon.modelFile;
            textureFile = doppelgangerVergilIcon.textureFile;
        }

    } else {
        styleIcons[style].modelFile;
        styleIcons[style].textureFile;
    }

    auto& modelData = *reinterpret_cast<ModelData*>(hudTop + hudTopOffs[HUD_TOP::STYLE_ICON]);

    ResetModel(modelData);

    func_89960(modelData, modelFile, textureFile);
    func_89E30(modelData, 1);

    auto map     = reinterpret_cast<uint8*>(appBaseAddr + 0x4E9070);
    auto& effect = *reinterpret_cast<uint8*>(hudTop + 0x690E) = map[effectIndex];
}

void HUD_UpdateDevilTriggerGauge(uint8 character) {
    g_hudIconSerial++;
    HUD_NoteReload("DT gauge");
    if ((InCutscene()) || (InCredits())) {
        return;
    }

    auto name_202 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
    if (!name_202) {
        return;
    }
    name_202 -= 0x180;
    auto hudTop    = *reinterpret_cast<byte8**>(name_202 + 0x1B070);
    auto hudBottom = *reinterpret_cast<byte8**>(name_202 + 0x1B078);


    if constexpr (debug) {
        LogFunction();
    }


    auto modelFile   = devilTriggerGaugeDante.modelFile;
    auto textureFile = devilTriggerGaugeDante.textureFile;

    if (((character == CHARACTER::BOB) || (character == CHARACTER::VERGIL))) {


        modelFile   = devilTriggerGaugeVergil.modelFile;
        textureFile = devilTriggerGaugeVergil.textureFile;


    } else {
        devilTriggerGaugeDante.modelFile;
        devilTriggerGaugeDante.textureFile;
    }

    auto& modelData = *reinterpret_cast<ModelData*>(hudTop + hudTopOffs[HUD_TOP::MAGIC_ORBS]);

    ResetModel(modelData);

    func_89960(modelData, modelFile, textureFile);
    func_89E30(modelData, 1);

    auto map = reinterpret_cast<uint8*>(appBaseAddr + 0x4E9070);
    // auto & effect = *reinterpret_cast<uint8 *>(hudTop + 0x690E) = map[style];
}

void HUD_UpdateDevilTriggerLightning(uint8 character) {
    g_hudIconSerial++;
    HUD_NoteReload("DT lightning");
    if ((InCutscene()) || (InCredits())) {
        return;
    }

    auto name_254 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
    if (!name_254) {
        return;
    }
    name_254 -= 0x180;
    auto hudTop    = *reinterpret_cast<byte8**>(name_254 + 0x1B070);
    auto hudBottom = *reinterpret_cast<byte8**>(name_254 + 0x1B078);


    if constexpr (debug) {
        LogFunction();
    }


    auto modelFile   = devilTriggerLightningDante.modelFile;
    auto textureFile = devilTriggerLightningDante.textureFile;

    if (((character == CHARACTER::BOB) || (character == CHARACTER::VERGIL))) {


        modelFile   = devilTriggerLightningVergil.modelFile;
        textureFile = devilTriggerLightningVergil.textureFile;


    } else {
        devilTriggerLightningDante.modelFile;
        devilTriggerLightningDante.textureFile;
    }

    auto& modelData = *reinterpret_cast<ModelData*>(hudTop + hudTopOffs[HUD_TOP::FLUX]);

    ResetModel(modelData);

    func_89960(modelData, modelFile, textureFile);
    func_89E30(modelData, 1);

    auto map = reinterpret_cast<uint8*>(appBaseAddr + 0x4E9070);
    // auto & effect = *reinterpret_cast<uint8 *>(hudTop + 0x690E) = map[style];
}

void HUD_UpdateDevilTriggerExplosion(uint8 character) {
    g_hudIconSerial++;
    HUD_NoteReload("DT explosion");
    if ((InCutscene()) || (InCredits())) {
        return;
    }

    auto name_306 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
    if (!name_306) {
        return;
    }
    name_306 -= 0x180;
    auto hudTop    = *reinterpret_cast<byte8**>(name_306 + 0x1B070);
    auto hudBottom = *reinterpret_cast<byte8**>(name_306 + 0x1B078);


    if constexpr (debug) {
        LogFunction();
    }


    auto modelFile   = devilTriggerExplosionDante.modelFile;
    auto textureFile = devilTriggerExplosionDante.textureFile;

    if (((character == CHARACTER::BOB) || (character == CHARACTER::VERGIL))) {


        modelFile   = devilTriggerExplosionVergil.modelFile;
        textureFile = devilTriggerExplosionVergil.textureFile;


    } else {
        devilTriggerExplosionDante.modelFile;
        devilTriggerExplosionDante.textureFile;
    }

    auto& modelData = *reinterpret_cast<ModelData*>(hudTop + hudTopOffs[HUD_TOP::DTEXPLOSION]);

    ResetModel(modelData);

    func_89960(modelData, modelFile, textureFile);
    func_89E30(modelData, 1);

    auto map = reinterpret_cast<uint8*>(appBaseAddr + 0x4E9070);
    // auto & effect = *reinterpret_cast<uint8 *>(hudTop + 0x690E) = map[style];
}

bool HUD_UpdateWeaponIcon(uint8 index, uint8 weapon) {
    g_hudIconSerial++;
    HUD_NoteReload("weapon icon");
    if ((InCutscene()) || (InCredits()) || (weapon >= WEAPON::MAX)) {
        return false;
    }

    auto name_360 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
    if (!name_360) {
        return false;
    }
    name_360 -= 0x180;
    auto hudTop    = *reinterpret_cast<byte8**>(name_360 + 0x1B070);
    auto hudBottom = *reinterpret_cast<byte8**>(name_360 + 0x1B078);
    if (!hudBottom) {
        return false;
    }


    if constexpr (debug) {
        LogFunction();
    }

    auto& modelData = *reinterpret_cast<ModelData*>(hudBottom + hudBottomOffs[index]);

    ResetModel(modelData);

    auto modelFile   = weaponIcons[weapon].modelFile;
    auto textureFile = weaponIcons[weapon].textureFile;

    func_89960(modelData, modelFile, textureFile);
    func_89E30(modelData, 1);

    return true;
}

void HUD_UpdateHPBar(uint8 character) {
    g_hudIconSerial++;
    HUD_NoteReload("HP bar");
    if ((InCutscene()) || (InCredits())) {
        return;
    }

    auto name = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
    if (!name) {
        return;
    }
    name -= 0x180;
    auto hudTop = *reinterpret_cast<byte8**>(name + 0x1B070);

    if constexpr (debug) {
        LogFunction();
    }

    // Choose Dante or Vergil helpers
    bool isVergil = (character == CHARACTER::BOB) || (character == CHARACTER::VERGIL);
    auto& barFile   = isVergil ? hpBarVergil   : hpBarDante;
    auto& frameFile = isVergil ? hpFrameVergil : hpFrameDante;
    auto& bgFile    = isVergil ? hpBackgroundVergil : hpBackgroundDante;

    // Helper to apply a model+texture to a HUD element at a given HUD_TOP offset
    auto UpdateElement = [hudTop](uint32 elementOff, HUDIconHelper& files) {
        auto& modelData = *reinterpret_cast<ModelData*>(hudTop + elementOff);
        ResetModel(modelData);
        func_89960(modelData, files.modelFile, files.textureFile);
        func_89E30(modelData, 1);
    };

    // Frame uses index 4 (same file for both upper/lower)
    UpdateElement(hudTopOffs[HUD_TOP::UPPER_HIT_POINTS_FRAME], frameFile);
    UpdateElement(hudTopOffs[HUD_TOP::LOWER_HIT_POINTS_FRAME], frameFile);

    // Bar (fill) uses index 5 (same file for both upper/lower)
    UpdateElement(hudTopOffs[HUD_TOP::UPPER_HIT_POINTS_BAR], barFile);
    UpdateElement(hudTopOffs[HUD_TOP::LOWER_HIT_POINTS_BAR], barFile);

    // Background uses index 5 (same as bar fill)
    UpdateElement(hudTopOffs[HUD_TOP::UPPER_HIT_POINTS_BACKGROUND], bgFile);
    UpdateElement(hudTopOffs[HUD_TOP::LOWER_HIT_POINTS_BACKGROUND], bgFile);
}

namespace {

// CDrawModel_t layout (0x780): loaded flag +0x18, heap handle +0x30 (CKernelHeapHandle_t: arena +8, data +0x10,
// first block +0x18, block count +0x1C), internal +0x80 with mesh count +0xE8, flags +0xE0 (builder type in the top
// nibble), block size +0xF0, mesh array +0x100 (0x380 each, per frame command slots at mesh +0x40) and block start
// +0x188. The heap arenas are g_HeapArena0..2 at dmc3.exe+CA8910 (0x28 each, byte map at arena +0).
constexpr size_t DRAW_HEAP_HANDLE = 0x30;
constexpr size_t DRAW_INTERNAL    = 0x80;
constexpr size_t MESH_STRIDE      = 0x380;
constexpr size_t LOCKON_RETICLE   = 0x80;
constexpr size_t LOCKON_MARKERS   = 0x8C0;
constexpr size_t LOCKON_CURSOR_SLOT = 0x1B080; // CUIDLockOnCursor in the UI object table
constexpr size_t COCKPIT_BOTTOM_ICONS = 0x880;
constexpr size_t COCKPIT_BOTTOM_ICON_COUNT = 4;
constexpr size_t COCKPIT_BOTTOM_FRAME = 0x100;
constexpr size_t COCKPIT_TOP_MODEL_COUNT = 13;

struct HudModel {
	byte8* model;
	const char* name;
};

constexpr const char* TOP_MODEL_NAMES[COCKPIT_TOP_MODEL_COUNT] = {"UpperHPFrame", "UpperHPBar", "UpperHPRed", "LowerHPFrame", "LowerHPBar",
	"LowerHPRed", "DTOrbs", "StyleIcons", "RedOrbCounter", "Unknown1", "Unknown2", "DTFlux", "DTExplosion"};
constexpr const char* BOTTOM_ICON_NAMES[COCKPIT_BOTTOM_ICON_COUNT] = {"Ranged1", "Ranged2", "Melee1", "Melee2"};

byte8* HudObject(size_t slotOffset) {
	auto name = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
	if (!name) {
		return nullptr;
	}
	return *reinterpret_cast<byte8**>(name - 0x180 + slotOffset);
}

// Every CDraw model of the original HUD (cockpit top / bottom, lock-on cursor) that exists right now.
size_t CollectHudModels(HudModel (&out)[32]) {
	size_t n = 0;
	if (auto top = HudObject(0x1B070)) {
		for (size_t i = 0; i < COCKPIT_TOP_MODEL_COUNT; i++) {
			out[n++] = {top + hudTopOffs[i], TOP_MODEL_NAMES[i]};
		}
	}
	if (auto bottom = HudObject(0x1B078)) {
		out[n++] = {bottom + COCKPIT_BOTTOM_FRAME, "BottomFrame"};
		for (size_t i = 0; i < COCKPIT_BOTTOM_ICON_COUNT; i++) {
			out[n++] = {bottom + hudBottomOffs[i], BOTTOM_ICON_NAMES[i]};
		}
	}
	if (auto cursor = HudObject(LOCKON_CURSOR_SLOT)) {
		out[n++] = {cursor + LOCKON_RETICLE, "LockOnReticle"};
		out[n++] = {cursor + LOCKON_MARKERS, "LockOnMarkers"};
	}
	return n;
}

struct HeapRun {
	byte8* begin;
	byte8* end;
};

// Returns what is wrong with a loaded model's heap block (arena map, builder command slots), or nullptr. run = the
// block range when the handle is sane.
const char* ModelBlockProblem(byte8* model, char* detail, size_t detailSize, HeapRun& run) {
	run = {};
	byte8* handle   = model + DRAW_HEAP_HANDLE;
	byte8* internal = model + DRAW_INTERNAL;

	auto arena = *reinterpret_cast<byte8**>(handle + 8);
	if (!arena || !*(model + 0x18)) {
		return nullptr;
	}

	int arenaIndex = -1;
	for (int i = 0; i < 3; i++) {
		if (arena == appBaseAddr + 0xCA8910 + i * 0x28) {
			arenaIndex = i;
		}
	}
	if (arenaIndex < 0) {
		snprintf(detail, detailSize, "handle arena %p is not a heap arena", arena);
		return "arena";
	}

	auto data       = *reinterpret_cast<byte8**>(handle + 0x10);
	auto first      = *reinterpret_cast<int32*>(handle + 0x18);
	auto count      = *reinterpret_cast<int32*>(handle + 0x1C);
	auto map        = *reinterpret_cast<byte8**>(arena);
	auto arenaData  = *reinterpret_cast<byte8**>(arena + 8);
	auto arenaCount = *reinterpret_cast<int32*>(arena + 0x10);
	auto blockSize  = *reinterpret_cast<int32*>(arena + 0x14);
	if (first < 0 || count <= 0 || first + count > arenaCount) {
		snprintf(detail, detailSize, "arena %d handle first %d count %d outside %d blocks", arenaIndex, first, count, arenaCount);
		return "handle";
	}
	run = {data, data + static_cast<size_t>(count) * blockSize};

	int freeBlocks = 0;
	for (int i = 0; i < count; i++) {
		if (map[first + i] != 1) {
			freeBlocks++;
		}
	}
	if (freeBlocks || data != arenaData + static_cast<size_t>(first) * blockSize) {
		snprintf(detail, detailSize, "arena %d first %d count %d: %d blocks not marked used, data %p expected %p allocCount %d", arenaIndex,
			first, count, freeBlocks, data, arenaData + static_cast<size_t>(first) * blockSize, *reinterpret_cast<int32*>(arena + 0x20));
		return "freed";
	}

	// The layout and command slots below are only known for the builder types 1 and 2.
	const uint32 builder = *reinterpret_cast<uint32*>(internal + 0xE0) & 0xF0000000;
	if (builder != 0x10000000 && builder != 0x20000000) {
		return nullptr;
	}

	auto start      = *reinterpret_cast<byte8**>(internal + 0x188);
	auto blockBytes = *reinterpret_cast<uint32*>(internal + 0xF0);
	auto meshCount  = *reinterpret_cast<uint16*>(internal + 0xE8);
	auto meshes     = *reinterpret_cast<byte8**>(internal + 0x100);
	if (!start || start < run.begin || start + blockBytes > run.end || meshCount > 32 || !meshes || meshes < start ||
		meshes + MESH_STRIDE * meshCount > start + blockBytes) {
		snprintf(detail, detailSize, "block start %p size %X meshes %p x%u outside heap block %p", start, blockBytes, meshes, meshCount, data);
		return "layout";
	}

	// Every command slot of every mesh points into the draw's own block.
	for (uint32 i = 0; i < meshCount; i++) {
		auto slots = reinterpret_cast<uint64*>(meshes + MESH_STRIDE * i + 0x40);
		for (int frame = 0; frame < 2; frame++) {
			auto slot = reinterpret_cast<byte8*>(slots[frame]);
			if (slot < start || slot >= start + blockBytes) {
				snprintf(detail, detailSize, "mesh %u slot[%d] = %llX, block %p+%X, mesh %p", i, frame, slots[frame], start, blockBytes,
					meshes + MESH_STRIDE * i);
				return "slot";
			}
		}
	}
	return nullptr;
}

const char* s_lastReload = "none";
ULONGLONG s_lastReloadTime = 0;
uint32 s_reloadCount = 0;

} // namespace

// Breadcrumb for the audit log: which HUD model loader ran last.
void HUD_NoteReload(const char* what) {
	s_lastReload     = what;
	s_lastReloadTime = GetTickCount64();
	s_reloadCount++;
}

// Walks every HUD model: its heap block must still be marked used in the arena, its command slots must point into
// its own block, and no two models may share heap blocks. Logs the first problem of each kind per model (until the
// HUD objects are rebuilt) and returns true when something is wrong. Cheap enough to run every tick.
bool HUD_AuditModels(const char* where) {
	static byte8* s_objects[3] = {};
	static uint32 s_reported[32] = {};
	static uint32 s_total = 0;

	byte8* objects[3] = {HudObject(0x1B070), HudObject(0x1B078), HudObject(LOCKON_CURSOR_SLOT)};
	if (std::memcmp(objects, s_objects, sizeof(objects)) != 0) {
		std::memcpy(s_objects, objects, sizeof(objects));
		std::memset(s_reported, 0, sizeof(s_reported));
	}

	HudModel models[32];
	const size_t count = CollectHudModels(models);
	HeapRun runs[32] = {};
	bool bad = false;

	auto report = [&](size_t index, const char* problem, const char* detail) {
		bad = true;
		const uint32 bit = 1u << (problem[0] & 31);
		if ((s_reported[index] & bit) || s_total >= 64) {
			return;
		}
		s_reported[index] |= bit;
		s_total++;
		Log("HudModel %s (%s): %s %p serial %u, last reload %s %llu ms ago (#%u): %s", problem, where, models[index].name, models[index].model,
			g_hudIconSerial, s_lastReload, GetTickCount64() - s_lastReloadTime, s_reloadCount, detail);
	};

	char detail[256];
	for (size_t i = 0; i < count; i++) {
		if (const char* problem = ModelBlockProblem(models[i].model, detail, sizeof(detail), runs[i])) {
			report(i, problem, detail);
		}
	}
	for (size_t i = 0; i < count; i++) {
		for (size_t j = i + 1; j < count; j++) {
			if (runs[i].begin && runs[j].begin && runs[i].begin < runs[j].end && runs[j].begin < runs[i].end) {
				snprintf(detail, sizeof(detail), "shares heap blocks with %s %p: %p..%p and %p..%p", models[j].name, models[j].model, runs[i].begin,
					runs[i].end, runs[j].begin, runs[j].end);
				report(i, "overlap", detail);
			}
		}
	}
	return bad;
}

namespace {

// Watches the game's kernel heap for blocks that a live HUD model still uses: a free through another handle, or an
// allocation that overlaps a model block (the second owner is logged with its caller). CKernelHeap_Alloc_sub_1402C6150
// and CKernelHeapHandle_Free_sub_140337710 are called from every loader, so the checks only read.
using HeapAllocFn = void*(__fastcall*)(byte8*, uint32, int);
using HeapFreeFn  = __int64(__fastcall*)(byte8*);
std::unique_ptr<Utility::Detour_t> s_heapAllocHook;
std::unique_ptr<Utility::Detour_t> s_heapFreeHook;
constexpr uintptr_t HEAP_ALLOC_OFFSET = 0x2C6150;
constexpr uintptr_t HEAP_FREE_OFFSET  = 0x337710;

// Range of heap blocks a handle owns, false when it owns none.
bool HandleRange(byte8* handle, byte8*& begin, byte8*& end) {
	auto arena = *reinterpret_cast<byte8**>(handle + 8);
	if (!arena) {
		return false;
	}
	auto data      = *reinterpret_cast<byte8**>(handle + 0x10);
	auto count     = *reinterpret_cast<int32*>(handle + 0x1C);
	auto blockSize = *reinterpret_cast<int32*>(arena + 0x14);
	if (!data || count <= 0 || blockSize <= 0 || count > 0x100000) {
		return false;
	}
	begin = data;
	end   = data + static_cast<size_t>(count) * blockSize;
	return true;
}

// The live HUD model (other than ignoreHandle's own) whose blocks overlap [begin, end), or nullptr. Reads game memory
// that other threads may release, so a fault counts as no match.
const char* OverlappingHudModel(byte8* begin, byte8* end, byte8* ignoreHandle) {
	__try {
		HudModel models[32];
		const size_t count = CollectHudModels(models);
		for (size_t i = 0; i < count; i++) {
			byte8* handle = models[i].model + DRAW_HEAP_HANDLE;
			byte8* b      = nullptr;
			byte8* e      = nullptr;
			if (handle != ignoreHandle && HandleRange(handle, b, e) && begin < e && b < end) {
				return models[i].name;
			}
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) {
	}
	return nullptr;
}

uint32 s_heapReports = 0;

void* __fastcall HeapAllocHook(byte8* handle, uint32 size, int poolSel) {
	const auto original = s_heapAllocHook->GetTrampoline<HeapAllocFn>();
	void* const caller  = _ReturnAddress();
	void* const result  = original(handle, size, poolSel);
	byte8* begin        = nullptr;
	byte8* end          = nullptr;
	if (result && s_heapReports < 32 && HandleRange(handle, begin, end)) {
		if (const char* name = OverlappingHudModel(begin, end, handle)) {
			s_heapReports++;
			Log("HeapWatch alloc overlaps %s: handle %p %p..%p size %X pool %d, caller dmc3.exe+%llX, serial %u, last reload %s", name, handle, begin,
				end, size, poolSel, reinterpret_cast<uintptr_t>(caller) - reinterpret_cast<uintptr_t>(appBaseAddr), g_hudIconSerial, s_lastReload);
		}
	}
	return result;
}

__int64 __fastcall HeapFreeHook(byte8* handle) {
	const auto original = s_heapFreeHook->GetTrampoline<HeapFreeFn>();
	void* const caller  = _ReturnAddress();
	byte8* begin        = nullptr;
	byte8* end          = nullptr;
	if (s_heapReports < 32 && HandleRange(handle, begin, end)) {
		if (const char* name = OverlappingHudModel(begin, end, handle)) {
			s_heapReports++;
			Log("HeapWatch free through another handle of %s's blocks: handle %p %p..%p, caller dmc3.exe+%llX, serial %u, last reload %s", name, handle,
				begin, end, reinterpret_cast<uintptr_t>(caller) - reinterpret_cast<uintptr_t>(appBaseAddr), g_hudIconSerial, s_lastReload);
		}
	}
	return original(handle);
}

} // namespace

void HUD_InitHeapWatch() {
	s_heapAllocHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + HEAP_ALLOC_OFFSET, &HeapAllocHook, 0, "CKernelHeap_Alloc_sub_1402C6150");
	s_heapAllocHook->Toggle(true);
	s_heapFreeHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + HEAP_FREE_OFFSET, &HeapFreeHook, 0, "CKernelHeapHandle_Free_sub_140337710");
	s_heapFreeHook->Toggle(true);
}

namespace {

// Per player copies of the original HUD models the mod reloads (HP bar, DT gauge / flux / explosion, style icon,
// weapon icons, lock-on reticle). The HUD objects are shared by all views and each tick is built for one player, so
// reloading them for the viewed player every tick (freeing and loading heap blocks, GPU resources and resetting the
// model animation) flickers and breaks the heap. Instead every player keeps its own loaded CDrawModel_t image and the
// images are swapped in place, always at the same address, so the models are only loaded once per player.
constexpr size_t DRAW_MODEL_SIZE = sizeof(ModelData);
constexpr uint32 TOP_SWAPPED[]    = {hudTopOffs[HUD_TOP::UPPER_HIT_POINTS_FRAME], hudTopOffs[HUD_TOP::UPPER_HIT_POINTS_BAR],
	hudTopOffs[HUD_TOP::UPPER_HIT_POINTS_BACKGROUND], hudTopOffs[HUD_TOP::LOWER_HIT_POINTS_FRAME], hudTopOffs[HUD_TOP::LOWER_HIT_POINTS_BAR],
	hudTopOffs[HUD_TOP::LOWER_HIT_POINTS_BACKGROUND], hudTopOffs[HUD_TOP::MAGIC_ORBS], hudTopOffs[HUD_TOP::STYLE_ICON],
	hudTopOffs[HUD_TOP::FLUX], hudTopOffs[HUD_TOP::DTEXPLOSION]};
constexpr uint32 BOTTOM_SWAPPED[] = {hudBottomOffs[HUD_BOTTOM::RANGED_WEAPON_1], hudBottomOffs[HUD_BOTTOM::MELEE_WEAPON_1]};
constexpr uint32 CURSOR_SWAPPED[] = {static_cast<uint32>(LOCKON_RETICLE)};
constexpr size_t MAX_SWAPPED = std::size(TOP_SWAPPED);

struct ModelGroup {
	size_t slotOffset;
	const uint32* offsets;
	size_t count;
	byte8* object = nullptr;
	int owner     = -1; // player whose images are in the live object, -1 = nobody's (the game's own)
	bool valid[PLAYER_COUNT] = {};
	alignas(16) uint8 saved[PLAYER_COUNT][MAX_SWAPPED][DRAW_MODEL_SIZE];
};

ModelGroup s_modelGroups[3] = {
	{0x1B070, TOP_SWAPPED, std::size(TOP_SWAPPED)},
	{0x1B078, BOTTOM_SWAPPED, std::size(BOTTOM_SWAPPED)},
	{LOCKON_CURSOR_SLOT, CURSOR_SWAPPED, std::size(CURSOR_SWAPPED)},
};

byte8* GroupModel(ModelGroup& group, size_t i) {
	return group.object + group.offsets[i];
}

// Releases the heap block and texture of a saved image through a scratch copy (the real object may be gone).
void FreeImage(const uint8* image) {
	alignas(16) static uint8 scratch[DRAW_MODEL_SIZE];
	std::memcpy(scratch, image, DRAW_MODEL_SIZE);
	func_897B0(*reinterpret_cast<ModelData*>(scratch));
}

void DiscardSavedImages(ModelGroup& group) {
	for (int p = 0; p < PLAYER_COUNT; p++) {
		if (group.valid[p]) {
			for (size_t i = 0; i < group.count; i++) {
				FreeImage(group.saved[p][i]);
			}
			group.valid[p] = false;
		}
	}
}

// Empties the live model without freeing it: its heap block belongs to a saved image.
void DetachModel(byte8* model) {
	auto& modelData = *reinterpret_cast<ModelData*>(model);
	SetMemory(&modelData, 0, sizeof(ModelData));
	func_89270(modelData);
}

constexpr unsigned MODEL_GROUP_BLANK[3] = {HUD_MODELS_TOP_BLANK, HUD_MODELS_BOTTOM_BLANK, HUD_MODELS_CURSOR_BLANK};

// Makes player's images the live ones. Returns the blank flag when the player has no image yet, and HUD_MODELS_REBUILT
// when the game made a new HUD object (all saved images are dropped).
unsigned ActivateGroup(ModelGroup& group, int groupIndex, int player) {
	byte8* object = HudObject(group.slotOffset);
	unsigned flags = 0;
	if (object != group.object) {
		DiscardSavedImages(group);
		group.object = object;
		group.owner  = -1;
		flags |= HUD_MODELS_REBUILT;
	}
	if (!object || group.owner == player) {
		return flags;
	}
	if (group.owner >= 0) {
		for (size_t i = 0; i < group.count; i++) {
			std::memcpy(group.saved[group.owner][i], GroupModel(group, i), DRAW_MODEL_SIZE);
		}
		group.valid[group.owner] = true;
		if (group.valid[player]) {
			for (size_t i = 0; i < group.count; i++) {
				std::memcpy(GroupModel(group, i), group.saved[player][i], DRAW_MODEL_SIZE);
			}
			group.valid[player] = false;
		} else {
			for (size_t i = 0; i < group.count; i++) {
				DetachModel(GroupModel(group, i));
			}
			flags |= MODEL_GROUP_BLANK[groupIndex];
		}
	}
	group.owner = player;
	return flags;
}

// ---- Per player vanilla style meters (CUIDStylishCombo) ----
// One combo object per player: the game's factory (CUIDStylishCombo_Create_sub_1402BA790) allocates the object, links it
// into the UI manager so the game updates and draws it, allocates its 49 draw blocks (7 per rank model) and loads its own
// 7 rank models. Sharing the game's single object between players does not work: the rank models belong to it and their
// animation is stepped for the style data it currently shows, so another player could only show ranks whose model had
// already been animated.
constexpr size_t COMBO_STYLE_POINTER = 0x3D10; // pointer to the style data the meter reads
constexpr uintptr_t COMBO_CREATE_OFFSET  = 0x2BA790; // CUIDStylishCombo_Create_sub_1402BA790 (resource): one meter
constexpr uintptr_t COMBO_CLEANUP_OFFSET = 0x2BA6E0; // destroys the rank models, the blocks and the object
constexpr uintptr_t UI_UNLINK_OFFSET     = 0x326800; // UnlinkUIObject_sub_140326800 (manager, object)
constexpr uintptr_t UI_MANAGER_ADDR      = 0xCF2520; // sCWorkManager
constexpr uintptr_t PLAYTIME_ADDR        = 0x564590; // frame counter, one tick per increment

struct ComboMeter {
	uint8* object = nullptr;
	int player    = -1;
	uint32 updatedFrame = 0;
};
ComboMeter s_comboMeters[PLAYER_COUNT]; // extra meters (players 2..n), player 1 uses the game's own object
int s_comboMeterCount = 0;
uint8* s_comboMeterSource = nullptr;    // the game's combo those meters were created for

// Each player's own style data, so the meter shows that player's rank and meter.
PlayerActorData* ComboStyleActor(int player) {
	auto& playerData = GetPlayerData(static_cast<uint8>(player));
	auto& actorData  = GetNewActorData(static_cast<uint8>(player), playerData.activeCharacterIndex, ENTITY::MAIN);
	if (actorData.baseAddr) {
		return reinterpret_cast<PlayerActorData*>(actorData.baseAddr);
	}
	return GetVanillaPlayerActor();
}

void PointComboAtPlayer(uint8* combo, int player) {
	if (PlayerActorData* styleActor = ComboStyleActor(player)) {
		*reinterpret_cast<uint64*>(combo + COMBO_STYLE_POINTER) = reinterpret_cast<uint64>(&styleActor->styleData);
	}
}

void DestroyComboMeter(int index) {
	uint8* object = s_comboMeters[index].object;
	s_comboMeters[index] = {};
	if (!object) {
		return;
	}
	using UnlinkFn  = void(__fastcall*)(void*, void*);
	using CleanupFn = void(__fastcall*)(void*);
	reinterpret_cast<UnlinkFn>(appBaseAddr + UI_UNLINK_OFFSET)(
		reinterpret_cast<void*>(appBaseAddr + UI_MANAGER_ADDR), object);
	reinterpret_cast<CleanupFn>(appBaseAddr + COMBO_CLEANUP_OFFSET)(object);
}

void DestroyComboMeters() {
	for (int i = 0; i < s_comboMeterCount; ++i) {
		DestroyComboMeter(i);
	}
	s_comboMeterCount  = 0;
	s_comboMeterSource = nullptr;
}

// Player index the given combo object shows, -1 when it is not one of ours.
int ComboMeterPlayer(const uint8* combo) {
	for (int i = 0; i < s_comboMeterCount; ++i) {
		if (s_comboMeters[i].object == combo) {
			return s_comboMeters[i].player;
		}
	}
	return (combo == HudObject(0x1B090)) ? 0 : -1;
}

// An extra meter is only usable while it holds the same HUD models as the game's own combo (the game rebuilds them on a
// room / mission change; the tick then re-creates the extra meters).
bool ComboMeterReady(const uint8* combo, int player) {
	if (player <= 0) {
		return true;
	}
	byte8* mainCombo = HudObject(0x1B090);
	if (!mainCombo) {
		return false;
	}
	return *reinterpret_cast<void* const*>(combo + 0x688) == *reinterpret_cast<void* const*>(mainCombo + 0x688);
}

// One vanilla meter per player, or 0 when the Crimson meter shows them instead.
int ComboMeterPlayers() {
	if (!activeConfig.Actor.enable || activeConfig.Actor.playerCount < 2) {
		return 0;
	}
	if (activeCrimsonConfig.CrimsonHudAddons.styleRanksMeter || activeCrimsonConfig.HudOptions.hideStyleMeter) {
		return 0;
	}
	const int splitViews = CrimsonSplitscreen::ViewCount();
	if (splitViews >= 2) {
		return (splitViews > PLAYER_COUNT) ? PLAYER_COUNT : splitViews;
	}
	return (activeConfig.Actor.playerCount > PLAYER_COUNT) ? PLAYER_COUNT : activeConfig.Actor.playerCount;
}

} // namespace

// Creates / frees the extra vanilla style meters (one combo object per player) and points each at its player's style data.
void HUD_SyncVanillaStyleMeters() {
	byte8* mainCombo = HudObject(0x1B090);
	const int players = ComboMeterPlayers();
	if (!mainCombo || players < 2) {
		DestroyComboMeters();
		return;
	}
	if (s_comboMeterSource != mainCombo) {
		DestroyComboMeters();
		s_comboMeterSource = mainCombo;
	}
	while (s_comboMeterCount > players - 1) {
		DestroyComboMeter(--s_comboMeterCount);
	}
	for (int player = 1 + s_comboMeterCount; player < players; ++player) {
		auto resource = *reinterpret_cast<void**>(mainCombo + 0x688);
		if (!resource) {
			return;
		}
		using CreateFn = uint8* (__fastcall*)(void*);
		uint8* object = reinterpret_cast<CreateFn>(appBaseAddr + COMBO_CREATE_OFFSET)(resource);
		if (!object) {
			Log("Vanilla style meter: could not create the meter for player %d", player + 1);
			return;
		}
		s_comboMeters[s_comboMeterCount].object = object;
		s_comboMeters[s_comboMeterCount].player = player;
		++s_comboMeterCount;
	}
	PointComboAtPlayer(mainCombo, 0);
	for (int i = 0; i < s_comboMeterCount; ++i) {
		PointComboAtPlayer(s_comboMeters[i].object, s_comboMeters[i].player);
	}
}

unsigned HUD_ActivatePlayerModels(int player, unsigned groups) {
	if (player < 0 || player >= PLAYER_COUNT) {
		return 0;
	}
	unsigned flags = 0;
	for (int g = 0; g < 3; g++) {
		if (groups & (1u << g)) {
			flags |= ActivateGroup(s_modelGroups[g], g, player);
		}
	}
	return flags;
}

// Back to a single set of models (player 1's), the other players' images are freed.
unsigned HUD_ReleasePlayerModels() {
	unsigned flags = 0;
	for (int g = 0; g < 3; g++) {
		auto& group = s_modelGroups[g];
		bool any = group.owner > 0;
		for (int p = 0; p < PLAYER_COUNT; p++) {
			any = any || group.valid[p];
		}
		if (!any) {
			continue;
		}
		flags |= ActivateGroup(group, g, 0);
		DiscardSavedImages(group);
	}
	return flags;
}

void HUD_UpdateLockOn(uint8 character) {
    g_hudIconSerial++;
    HUD_NoteReload("lock-on");
    if ((InCutscene()) || (InCredits())) {
        return;
    }

	auto name_143 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E28);
	if (!name_143) {
		return;
	}
	name_143 -= 0x180;
	auto lockOnCursor = *reinterpret_cast<byte8**>(name_143 + LOCKON_CURSOR_SLOT);
	if (!lockOnCursor) {
		return;
	}

	// A reload that finds the block already released would free blocks that now belong to someone else.
	HUD_AuditModels("before lock-on reload");
	static uint32 s_reloads = 0;
	const uint32 reload = ++s_reloads;
	const bool logReload = reload <= 16 || reload % 600 == 0;
	auto handle = lockOnCursor + LOCKON_RETICLE + DRAW_HEAP_HANDLE;
	if (logReload) {
		Log("HUD_UpdateLockOn #%u: character %u cursor %p handle arena %p first %d count %d", reload, character, lockOnCursor,
			*reinterpret_cast<void**>(handle + 8), *reinterpret_cast<int32*>(handle + 0x18), *reinterpret_cast<int32*>(handle + 0x1C));
	}

	// 0x1AEF0 (0x1B070 - 0x180) -- CUIDCockpit00
	// 0x1AEF8 (0x1B078 - 0x180) -- CUIDCockpit02
	// 0x1AF00 (0x1B080 - 0x180) -- CUIDLockOnCuror
	// 0x1AF08 (0x1B088 - 0x180) -- CUIDPause
	// 0x1AF10 (0x1B090 - 0x180) -- CUIDStylishCombo

    if constexpr (debug) {
        LogFunction();
    }

    auto modelFile   = lockOnIconDante.modelFile;
    auto textureFile = lockOnIconDante.textureFile;

    if (((character == CHARACTER::BOB) || (character == CHARACTER::VERGIL))) {
        modelFile   = lockOnIconVergil.modelFile;
        textureFile = lockOnIconVergil.textureFile;
    }

    auto& modelData = *reinterpret_cast<ModelData*>(lockOnCursor + 0x80);

    ResetModel(modelData);

    func_89960(modelData, modelFile, textureFile);
    func_89E30(modelData, 1);

    HUD_AuditModels("after lock-on reload");
}

void HUD_Init() {
    LogFunction();

    InitIcons(activeCrimsonConfig.HudOptions.selectedHUD);
}


void ToggleHideMainHUD(bool enable) {
    LogFunction(enable);

    static bool run = false;


    // Top
    {
        auto addr             = (appBaseAddr + 0x27E59C);
        constexpr uint32 size = 2;
        /*
        dmc3.exe+27E59C - 75 0F    - jne dmc3.exe+27E5AD
        dmc3.exe+27E59E - 48 8B D7 - mov rdx,rdi
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            Write<byte8>(addr, 0xEB);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Bottom
    {
        auto addr             = (appBaseAddr + 0x2810F8);
        constexpr uint32 size = 2;
        /*
        dmc3.exe+2810F8 - 75 0F    - jne dmc3.exe+281109
        dmc3.exe+2810FA - 49 8B D6 - mov rdx,r14
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            Write<byte8>(addr, 0xEB);
        } else {
            backupHelper.Restore(addr);
        }
    }

    // Style Rank
//     {
//         auto addr             = (appBaseAddr + 0x2BB194);
//         constexpr uint32 size = 6;
//         /*
//         dmc3.exe+2BB194 - 0F85 18020000     - jne dmc3.exe+2BB3B2
//         dmc3.exe+2BB19A - 83 B9 203D0000 00 - cmp dword ptr [rcx+00003D20],00
//         */
// 		//dmc3.exe + 2BB194 - 0F 85 18 02 00 00 - jne dmc3.exe + 2BB3B2
// 		// goes to dmc3.exe+2BB195 - E9 18 02 00 00 - jmp dmc3.exe+2BB3B2
// 
// 
//         if (!run) {
//             backupHelper.Save(addr, size);
//         }
// 
//         if (enable) {
//             Write<byte16>(addr, 0xE990);
//         } else {
//             backupHelper.Restore(addr);
//         }
//     }


    run = true;
}

void ToggleHideBossHUD(bool enable) {
    LogFunction(enable);

    static bool run = false;


    {
        auto addr             = (appBaseAddr + 0x27FF69);
        constexpr uint32 size = 2;
        /*
        dmc3.exe+27FF69 - 75 0F    - jne dmc3.exe+27FF7A
        dmc3.exe+27FF6B - 48 8B D7 - mov rdx,rdi
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            Write<byte8>(addr, 0xEB);
        } else {
            backupHelper.Restore(addr);
        }
    }


    run = true;
}

void ToggleForceVisibleHUD(bool enable) {
    static bool run = false;


    {
        auto addr             = (appBaseAddr + 0x27E800);
        constexpr uint32 size = 2;
        /*
        dmc3.exe+27E800 - 74 63          - je dmc3.exe+27E865
        dmc3.exe+27E802 - 8B 86 28690000 - mov eax,[rsi+00006928]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            Write<byte8>(addr, 0xEB);
        } else {
            backupHelper.Restore(addr);
        }
    }

    {
        auto addr             = (appBaseAddr + 0x27DF3E);
        constexpr uint32 size = 2;
        /*
        dmc3.exe+27DF3E - 75 59               - jne dmc3.exe+27DF99
        dmc3.exe+27DF40 - F3 0F10 8F 18690000 - movss xmm1,[rdi+00006918]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            Write<byte8>(addr, 0xEB);
        } else {
            backupHelper.Restore(addr);
        }
    }


    run = true;
}

static void ToggleForceVisibleWeaponHUD(bool enable) {
    static bool run = false;

    {
        auto addr             = (appBaseAddr + 0x280DB9);
        constexpr uint32 size = 6;
        /*
        dmc3.exe+280DB9 - 0F86 3F020000 - jbe dmc3.exe+280FFE
        dmc3.exe+280DBF - 41 FE 07      - inc byte ptr [r15]
        */

        if (!run) {
            backupHelper.Save(addr, size);
        }

        if (enable) {
            Write<byte16>(addr, 0xE990);
        } else {
            backupHelper.Restore(addr);
        }
    }


    run = true;
}

void HUD_ReloadIcons() {
    LogFunction();

    // The other players' saved model images were loaded from the files that are being replaced: drop them (the next
    // tick loads them again from the new files) before anything draws them.
    HUD_ReleasePlayerModels();

    // Re-read file pointers from the game's static file cache.
    // Uses Crimson HUD 1.0 dedicated archives, dynamic custom HUD, or originals.
    InitIcons(activeCrimsonConfig.HudOptions.selectedHUD);

	// Fetch Player 1's currently active character.
	// CCS route: GetNewActorData — direct lookup via the Crimson config system.
	// Vanilla route: GetVanillaPlayerActor — mirrors GetNewActorData for vanilla actors.
	PlayerActorData* actorDataPtr = nullptr;
	auto& playerData = GetPlayerData(0);

	if (activeConfig.Actor.enable) {
		auto& activeNewActorData = GetNewActorData(0, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (activeNewActorData.baseAddr) {
			actorDataPtr = reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
		}
	} else {
		actorDataPtr = GetVanillaPlayerActor();
	}

    static bool actorNotFoundLogged = false;
	if (!actorDataPtr) {
		if (!actorNotFoundLogged) {
			Log("Player actor not found, cannot reload HUD");
			actorNotFoundLogged = true;
		}
		return;
	}
	actorNotFoundLogged = false;
	auto& actorData = *actorDataPtr;
    uint8 character = actorData.character;

    // Re-apply style icons for all styles
    HUD_UpdateStyleIcon(actorData.style, character, CrimsonDarkslayer::IsActive(actorData));

    // Re-apply HP bar frame and fill
    HUD_UpdateHPBar(character);

    // Re-apply DT gauge, lightning, and explosion
    HUD_UpdateDevilTriggerGauge(character);
    HUD_UpdateDevilTriggerLightning(character);
    HUD_UpdateDevilTriggerExplosion(character);

    // Re-apply lock-on icon
    HUD_UpdateLockOn(character);

    // Re-apply weapon icons — the game uses a direct index + weapon pair.
    // WEAPON::REBELLION + 0..9 covers both Dante melee & ranged indices.
//     for (uint8 i = 0; i < 10; ++i) {
//         uint8 weapon = WEAPON::REBELLION + i;
//         if (weapon < WEAPON::MAX) {
//             HUD_UpdateWeaponIcon(i, weapon);
//         }
//     }
}

static bool s_repairRequested = false;

void HUD_RequestRepair() {
    s_repairRequested = true;
}

// After a HUD draw fault: reload every HUD model for player 1's character, then the weapon icons, and let the
// splitscreen icon cache start over. At most 3 times in 10 s, so a model that cannot be repaired only skips its draw.
void HUD_RunRepair() {
    if (!s_repairRequested || InCutscene() || InCredits()) {
        return;
    }
    s_repairRequested = false;

    static ULONGLONG s_windowStart = 0;
    static uint32 s_repairs        = 0;
    const ULONGLONG now = GetTickCount64();
    if (now - s_windowStart > 10000) {
        s_windowStart = now;
        s_repairs     = 0;
    }
    if (s_repairs++ >= 3) {
        return;
    }

    Log("HUD repair #%u: reloading the HUD models", s_repairs);
    HUD_ReloadIcons();

    auto& playerData    = GetPlayerData(0);
    auto& characterData = GetCharacterData(0, playerData.activeCharacterIndex, ENTITY::MAIN);
    if (characterData.meleeWeaponIndex < MELEE_WEAPON_COUNT) {
        HUD_UpdateWeaponIcon(HUD_BOTTOM::MELEE_WEAPON_1, static_cast<uint8>(characterData.meleeWeapons[characterData.meleeWeaponIndex]));
    }
    if (characterData.rangedWeaponIndex < RANGED_WEAPON_COUNT) {
        HUD_UpdateWeaponIcon(HUD_BOTTOM::RANGED_WEAPON_1, static_cast<uint8>(characterData.rangedWeapons[characterData.rangedWeaponIndex]));
    }
    g_hudIconSerial++;
}

#pragma region Adjustments of the original game HUD (CUIDCockpit)

namespace {

constexpr uintptr_t COCKPIT_TOP_DRAW_OFFSET    = 0x27F1F0;
constexpr uintptr_t COCKPIT_BOTTOM_DRAW_OFFSET = 0x281120;
// CUIDCockpit00: 13 element matrices, 0x80 apart. The first is the upper HP frame.
constexpr size_t COCKPIT_TOP_MATRIX_BASE   = 0xB0;
constexpr size_t COCKPIT_TOP_MATRIX_STRIDE = 0x80;
constexpr size_t COCKPIT_TOP_MATRIX_COUNT  = 13;
// CUIDCockpit02: two consecutive matrices (identity, the layout lives in the model).
constexpr size_t COCKPIT_BOTTOM_MATRIX_BASE  = 0x26E0;
constexpr size_t COCKPIT_BOTTOM_MATRIX_COUNT = 2;

constexpr uintptr_t RENDER_FRAME_STATE_OFFSET  = 0xD6D300; // pRenderFrameState_140D6D300: +0x20 / +0x22 = HUD frame width / height (int16)
constexpr uintptr_t HUD_WIDESCREEN_FLAG_OFFSET = 0x553034; // HudWidescreenFlag_140553034
constexpr float HUD_WIDESCREEN_WIDTH_FACTOR    = 1.3f;     // visible width = frame width * this when the flag is set

// Every point of the top-left group goes through p' = S * p + (1 - S) * pivot + G on the screen (G = general x/y,
// y down). The game HUD scales around its own origin, so its matrices only get p' = S * p + G / k (k = pixels per
// HUD unit relative to screenHeight / 448; HUD y points up), and the addons use the screen position of that HUD
// origin as pivot. k comes from the game's HUD frame size and widescreen flag; the calibration only trims it.
// Splitscreen applies the general values per layout on top of that layout's top-left group.
struct HudCalibration {
	float unitX; // multiplier on the derived k, x
	float unitY; // multiplier on the derived k, y
	float pivotX; // screen position of the HUD origin, from the screen centre, in units of screenHeight / 448
	float pivotY;
	float scaleRate; // game HUD scale = 1 + (S - 1) * scaleRate; the addons use S as is
};

constexpr HudGeneral HUD_GENERAL_SINGLE = { 1.0f, 0.0f, 0.0f };
constexpr HudGroupTuning HUD_GROUP_IDENTITY = { 1.0f, 1.0f, 0.0f, 0.0f };
constexpr HudCalibration HUD_CALIBRATION = { 0.988f, 0.665f, -19.0f, -3.0f, 1.0f };
constexpr HudPreset HUD_PRESETS_SINGLE[] = {
	{ "Default", { 1.000f, 0.0f, 0.0f } },
	{ "Compact", { 0.810f, -2.0f, 4.0f } },
	{ "Smaller", { 0.800f, -75.5f, -39.0f } },
};

HudGeneral s_singleHudGeneral = HUD_GENERAL_SINGLE;
HudCalibration s_hudCalibration = HUD_CALIBRATION;
bool s_singleHudSyncAddons = true;
bool s_hudShowPivot = false;

using CockpitFn = void(__fastcall*)(uint8_t*);
std::unique_ptr<Utility::Detour_t> s_cockpitTopDrawHook;
std::unique_ptr<Utility::Detour_t> s_cockpitBottomDrawHook;
std::unique_ptr<Utility::Detour_t> s_lockOnDrawHook;
std::unique_ptr<Utility::Detour_t> s_lockOnReticleUpdateHook;
std::unique_ptr<Utility::Detour_t> s_lockOnMarkersUpdateHook;
std::unique_ptr<Utility::Detour_t> s_styleComboDrawHook;
constexpr uintptr_t LOCKON_DRAW_OFFSET = 0x297540; // DrawCUIDLockOnCursor_sub_140297540
constexpr uintptr_t LOCKON_RETICLE_UPDATE_OFFSET = 0x297320; // CUIDLockOnCursor_UpdateTargetReticle_sub_140297320
constexpr uintptr_t LOCKON_MARKERS_UPDATE_OFFSET = 0x296EA0; // CUIDLockOnCursor_UpdateTargetMarkers_sub_140296EA0
constexpr uintptr_t LOCKON_PROJECT_MARKER_OFFSET = 0x296BA0; // CUIDLockOnCursor_ProjectMarker_sub_140296BA0
constexpr uintptr_t PLAYER_LOCKON_COUNT_OFFSET = 0x1FAB70; // CPlGetLockOnCount_sub_1401FAB70
constexpr uintptr_t PLAYER_LOCKON_TARGET_OFFSET = 0x1FAB80; // CPlGetLockOnTarget_sub_1401FAB80
constexpr uintptr_t IS_OUTSIDE_HUD_FRAME_OFFSET = 0x32E790; // IsOutsideHudFrame_sub_14032E790
constexpr uintptr_t MODEL_HIDE_ALL_JOINTS_OFFSET = 0x2F73A0; // ModelHideAllJoints_sub_1402F73A0
constexpr uintptr_t MODEL_SHOW_JOINT_OFFSET = 0x2F74E0; // ModelShowJoint_sub_1402F74E0
constexpr uintptr_t MODEL_HIDE_JOINT_OFFSET = 0x2F7350; // ModelHideJoint_sub_1402F7350
constexpr uintptr_t MATRIX_SCALE_ROWS_OFFSET = 0x3304F0; // MatrixScaleRows_sub_1403304F0
constexpr uintptr_t STYLE_COMBO_DRAW_OFFSET = 0x2BB160; // DrawCUIDStylishCombo_sub_1402BB160
constexpr uintptr_t SCENE_STATE_CURSOR_OFFSET = 0xCF2330; // pSceneStateCursor_140CF2330
constexpr uintptr_t LOCKON_DISPLAY_OFFSET = 0xD6CEA8; // LockOnDisplayEnabled_140D6CEA8, the game's Lock On Display setting

// The original HUD draws go through the game's model code, which faults when a model's heap block is gone. Skip that
// draw instead of taking the game down, log what is wrong and rebuild the HUD models on the next tick.
LONG DrawFault(EXCEPTION_POINTERS* info, const char* what) {
	if (info->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) {
		return EXCEPTION_CONTINUE_SEARCH;
	}
	static uint32 s_faults = 0;
	if (s_faults++ < 8) {
		Log("HUD draw fault (%s): dmc3.exe+%llX address %llX", what, info->ContextRecord->Rip - reinterpret_cast<DWORD64>(appBaseAddr),
			info->ExceptionRecord->ExceptionInformation[1]);
		HUD_AuditModels("draw fault");
	}
	return EXCEPTION_EXECUTE_HANDLER;
}

bool GuardedDraw(CockpitFn draw, uint8_t* object, const char* what) {
	__try {
		draw(object);
		return true;
	} __except (DrawFault(GetExceptionInformation(), what)) {
		HUD_RequestRepair();
		return false;
	}
}

using LockOnReticleUpdateFn = __int64(__fastcall*)(uint8_t*);
using LockOnMarkersUpdateFn = void(__fastcall*)(uint8_t*);
using PlayerLockOnCountFn = uint32_t(__fastcall*)(uintptr_t);
using PlayerLockOnTargetFn = void*(__fastcall*)(uintptr_t, uint32_t, float*);
using IsOutsideHudFrameFn = int(__fastcall*)(float*, int, int);
using ProjectMarkerFn = char(__fastcall*)(uint8_t*, float*, uint8_t*);
using ModelHideAllJointsFn = void(__fastcall*)(uint8_t*);
using ModelShowJointFn = void(__fastcall*)(uint8_t*, uint32_t);
using ModelHideJointFn = void(__fastcall*)(uint8_t*, uint32_t);
using MatrixScaleRowsFn = void(__fastcall*)(float*, float*, float*);

// CUIDLockOnCursor: candidate marker lists and the pop-in scale, per marker slot (the model joint of a slot is its index).
constexpr size_t LOCKON_MARKER_TARGETS = 0x10C0;
constexpr size_t LOCKON_MARKER_SCALE   = 0x1160;
constexpr size_t DRAW_MATRIX_BLOCK     = 0x188; // per joint matrices, joint i at (i + 1) * 0x40
constexpr int    LOCKON_MARKER_MAX     = 10;
constexpr size_t MARKER_ELEMENT_SIZE   = 0x80;  // flags, position +0x10, rotation +0x20, scale +0x30, matrix +0x40
constexpr float  LOCKON_MARKER_POP     = 4.0f;
constexpr float  LOCKON_MARKER_POP_STEP = 0.2f;

// The cursor's own projection of an entry position, the one the Artemis markers use. On success the element holds the
// projected position at +0x10, the distance scale at +0x30 and the draw matrix at +0x40.
static bool ProjectLockOnElement(uint8_t* cursor, float* position, uint8_t* element) {
	if (!cursor) {
		return false;
	}
	const auto isOutside = reinterpret_cast<IsOutsideHudFrameFn>(appBaseAddr + IS_OUTSIDE_HUD_FRAME_OFFSET);
	if (isOutside(position, 0, 0)) {
		return false;
	}
	std::memset(element, 0, MARKER_ELEMENT_SIZE);
	reinterpret_cast<float*>(element + 0x20)[3] = 1.0f;
	const auto projectMarker = reinterpret_cast<ProjectMarkerFn>(appBaseAddr + LOCKON_PROJECT_MARKER_OFFSET);
	return projectMarker(cursor, position, element) == 1;
}

uint8_t* PlayerMainActorForHud(int player) {
	auto& playerData = GetPlayerData(static_cast<uint8>(player));
	return reinterpret_cast<uint8_t*>(GetNewActorData(static_cast<uint8>(player), playerData.activeCharacterIndex, ENTITY::MAIN).baseAddr);
}

// Lock-on debug window ("Lock-On HUD"): the original cursor next to the Crimson rings, each placed by hand.
LockOnHudDebug s_lockOnDebug;
static_assert(PLAYER_COUNT == HUD_LOCKON_DEBUG_PLAYERS);

// Row 3 of a cursor element matrix (x, y, z, w): the translation. y grows upward in the game's HUD.
constexpr size_t MATRIX_TRANSLATION = 0x30;
constexpr size_t LOCKON_TARGET_PTR = 0x800;          // locked target actor entry, set by the reticle update
constexpr size_t LOCKON_RETICLE_ELEMENT = 0x820;     // 0x80: position +0x10, rotation +0x20, scale +0x30, matrix +0x40
constexpr size_t LOCKON_RETICLE_ELEMENT_SIZE = 0x80;
constexpr size_t LOCKON_RETICLE_MATRIX = 0x860;
constexpr size_t LOCKON_RETICLE_ELEMENT_POS = 0x830; // element +0x10: HUD position the projection produced
constexpr size_t LOCKON_RETICLE_DRAW_SLOT = 0x198;   // reticle model's draw, called by DrawCUIDLockOnCursor_sub_140297540
constexpr float  LOCKON_ELEMENT_Y_SCALE = 12.0f / 7.0f; // the cursor scales element y by this (ProjectMarker)

// The cursor is shared and splitscreen builds each frame for one player, so its reticle and target belong to whoever's
// frame ran last. Kept per player as the reticle update leaves them.
struct LockOnReticleCapture {
	float elementX = 0.0f;
	float elementY = 0.0f;
	uint64_t target = 0;
};
static LockOnReticleCapture s_lockOnReticle[PLAYER_COUNT];

void ShiftMatrixTranslation(float* matrix) {
	matrix[MATRIX_TRANSLATION / sizeof(float)]     += s_lockOnDebug.vanillaX;
	matrix[MATRIX_TRANSLATION / sizeof(float) + 1] -= s_lockOnDebug.vanillaY;
}

// The markers are rewritten every tick for the slots that are shown, so shifting them after the update does not pile up.
void ShiftLockOnMarkers(uint8_t* cursor) {
	if (s_lockOnDebug.vanillaX == 0.0f && s_lockOnDebug.vanillaY == 0.0f) {
		return;
	}
	const auto* targets = reinterpret_cast<const uint64_t*>(cursor + LOCKON_MARKER_TARGETS);
	uint8_t* matrices = *reinterpret_cast<uint8_t**>(cursor + LOCKON_MARKERS + DRAW_INTERNAL + DRAW_MATRIX_BLOCK);
	if (!matrices) {
		return;
	}
	for (int i = 0; i < LOCKON_MARKER_MAX; ++i) {
		if (targets[i]) {
			ShiftMatrixTranslation(reinterpret_cast<float*>(matrices + (i + 1) * 0x40));
		}
	}
}

// One reticle model per seat of a shared view. The cursor object is shared, so the model is swapped in for that seat's
// update and draw and its projected matrix is kept here. Cleared every reticle update.
struct ExtraReticle {
	byte8* cursor = nullptr;           // the cursor object the matrix was prepared against
	alignas(16) float matrix[16] = {};
	uint8 character = CHARACTER::MAX;  // character loaded in this seat's cursor image
	bool valid = false;
};
static ExtraReticle s_extraReticles[PLAYER_COUNT];

// The one cursor only ever carries player 1's reticle, so on a shared view the other seats get their own reticle model
// and a draw of their own. Only for the game's current cursor, and off while the vanilla reticle is hidden.
static bool SharedVanillaReticles(const uint8_t* cursor) {
	if (!cursor || cursor != HudObject(LOCKON_CURSOR_SLOT)) {
		return false;
	}
	return HUD_SeatCount() >= 2 && !activeCrimsonConfig.HudOptions.hideLockOn
		&& (!activeCrimsonConfig.CrimsonHudAddons.lockOn || s_lockOnDebug.showVanillaReticle);
}

static uint8 LockOnCharacterFor(int player) {
	byte8* actor = nullptr;
	if (player == 0) {
		if (auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28); pool) {
			actor = pool[3];
		}
	}
	if (!actor) {
		actor = PlayerMainActorForHud(player);
	}
	return actor ? reinterpret_cast<PlayerActorData*>(actor)->character : CHARACTER::MAX;
}

// Runs the original reticle update once per extra seat of a shared view with that seat's lock state, and keeps what it
// projected, element position and target for the Crimson ring, plus the matrix when the seat draws its own reticle.
// The cursor's reticle element belongs to player 1, so it is put back afterwards.
static void PrepareExtraReticles(uint8_t* cursor, bool withModels) {
	auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool) {
		return;
	}
	uint8_t* element = cursor + LOCKON_RETICLE_ELEMENT;
	alignas(16) uint8_t savedElement[LOCKON_RETICLE_ELEMENT_SIZE];
	std::memcpy(savedElement, element, sizeof(savedElement));
	const uint64_t savedTarget = *reinterpret_cast<const uint64_t*>(cursor + LOCKON_TARGET_PTR);
	auto* matrix = reinterpret_cast<float*>(cursor + LOCKON_RETICLE_MATRIX);
	float* translation = matrix + MATRIX_TRANSLATION / sizeof(float);
	const float savedX = translation[0];
	const float savedY = translation[1];
	const auto update = s_lockOnReticleUpdateHook->GetTrampoline<LockOnReticleUpdateFn>();
	const int seats = HUD_SeatCount();

	for (int player = 1; player < seats && player < PLAYER_COUNT; ++player) {
		s_lockOnDebug.targetOnScreen[player] = false;
		byte8* actor = PlayerMainActorForHud(player);
		if (!actor) {
			continue;
		}
		if (withModels) {
			const uint8 character = reinterpret_cast<PlayerActorData*>(actor)->character;
			const unsigned flags = HUD_ActivatePlayerModels(player, HUD_GROUP_CURSOR);
			if ((flags & HUD_MODELS_CURSOR_BLANK) || s_extraReticles[player].character != character) {
				HUD_UpdateLockOn(character);
				s_extraReticles[player].character = character;
			}
		}

		byte8* mainActor = pool[3];
		pool[3] = actor;
		translation[0] = std::numeric_limits<float>::quiet_NaN();
		CrimsonEnemyAITarget::RunWithActorLockState(reinterpret_cast<uintptr_t>(actor), [&]() { update(cursor); });
		const bool projected = !std::isnan(translation[0]);
		if (projected) {
			const float* position = reinterpret_cast<const float*>(cursor + LOCKON_RETICLE_ELEMENT_POS);
			s_lockOnDebug.targetOnScreen[player] = true;
			s_lockOnReticle[player].elementX = position[0];
			s_lockOnReticle[player].elementY = position[1];
			s_lockOnReticle[player].target = *reinterpret_cast<const uint64_t*>(cursor + LOCKON_TARGET_PTR);
			if (withModels) {
				ShiftMatrixTranslation(matrix);
				std::memcpy(s_extraReticles[player].matrix, matrix, sizeof(s_extraReticles[player].matrix));
				s_extraReticles[player].valid = true;
			}
		}
		pool[3] = mainActor;
		std::memcpy(element, savedElement, sizeof(savedElement));
		*reinterpret_cast<uint64_t*>(cursor + LOCKON_TARGET_PTR) = savedTarget;
	}
	translation[0] = savedX;
	translation[1] = savedY;

	if (withModels) {
		HUD_ActivatePlayerModels(0, HUD_GROUP_CURSOR);
	}
	const uintptr_t p1Actor = pool[3] ? reinterpret_cast<uintptr_t>(pool[3]) : reinterpret_cast<uintptr_t>(PlayerMainActorForHud(0));
	if (p1Actor) {
		CrimsonEnemyAITarget::RunWithActorLockState(p1Actor, []() {});
	}
}

// CUIDLockOnCursor_UpdateTargetReticle_sub_140297320
// The Crimson lock-on addon draws its own reticle, so the original one is blanked while the cursor itself keeps
// running for the Artemis charge markers. A shared view also runs the update once per extra seat, with that seat's
// lock state, which is where the secondary seats get their ring anchor, see PrepareExtraReticles.
__int64 __fastcall LockOnReticleUpdateHook(uint8_t* cursor) {
	s_lockOnDebug.cursor = cursor;
	for (int player = 1; player < PLAYER_COUNT; ++player) {
		s_extraReticles[player].valid = false;
		if (s_extraReticles[player].cursor != cursor) {
			s_extraReticles[player].cursor = cursor;
			s_extraReticles[player].character = CHARACTER::MAX;
		}
	}
	const bool sharedNative = SharedVanillaReticles(cursor);
	const bool sharedCapture = sharedNative || (activeCrimsonConfig.CrimsonHudAddons.lockOn
		&& cursor == HudObject(LOCKON_CURSOR_SLOT) && HUD_SeatCount() >= 2);
	if (sharedNative) {
		const unsigned flags = HUD_ActivatePlayerModels(0, HUD_GROUP_CURSOR);
		if (flags & HUD_MODELS_CURSOR_BLANK) {
			const uint8 character = LockOnCharacterFor(0);
			if (character != CHARACTER::MAX) {
				HUD_UpdateLockOn(character);
			}
		}
	}
	auto* matrix = reinterpret_cast<float*>(cursor + LOCKON_RETICLE_MATRIX);
	float* translation = matrix + MATRIX_TRANSLATION / sizeof(float);
	const float savedX = translation[0];
	const float savedY = translation[1];
	// The matrix is only rebuilt on a tick the reticle is shown; a sentinel tells whether that happened.
	translation[0] = std::numeric_limits<float>::quiet_NaN();

	const __int64 result = s_lockOnReticleUpdateHook->GetTrampoline<LockOnReticleUpdateFn>()(cursor);

	// The sentinel also says whether the game projected the reticle this tick: it skips that when the target is off
	// screen (IsOutsideHudFrame_sub_14032E790), so the Crimson ring has to disappear with it.
	const bool projected = !std::isnan(translation[0]);
	const int player = CrimsonSplitscreen::CameraPlayer();
	s_lockOnDebug.targetOnScreen[player] = projected;
	if (projected) {
		const float* element = reinterpret_cast<const float*>(cursor + LOCKON_RETICLE_ELEMENT_POS);
		s_lockOnReticle[player].elementX = element[0];
		s_lockOnReticle[player].elementY = element[1];
		s_lockOnReticle[player].target = *reinterpret_cast<const uint64_t*>(cursor + LOCKON_TARGET_PTR);
	}

	if (!projected) {
		translation[0] = savedX;
		translation[1] = savedY;
	} else {
		ShiftMatrixTranslation(matrix);
	}
	if (sharedCapture) {
		PrepareExtraReticles(cursor, sharedNative);
	}
	// Last, the extra updates can run on player 1's model and show its joints again.
	if (activeCrimsonConfig.CrimsonHudAddons.lockOn && !s_lockOnDebug.showVanillaReticle) {
		reinterpret_cast<ModelHideAllJointsFn>(appBaseAddr + MODEL_HIDE_ALL_JOINTS_OFFSET)(cursor + LOCKON_RETICLE + DRAW_INTERNAL);
	}
	return result;
}

// CUIDLockOnCursor_UpdateTargetMarkers_sub_140296EA0 for every player. The original reads player 1's locks only
// (pool_10222[3]); with a shared camera every player's locks go into the same 10 marker slots.
void UpdateLockOnMarkersAllPlayers(uint8_t* cursor, int players) {
	const auto hideAll = reinterpret_cast<ModelHideAllJointsFn>(appBaseAddr + MODEL_HIDE_ALL_JOINTS_OFFSET);
	const auto showJoint = reinterpret_cast<ModelShowJointFn>(appBaseAddr + MODEL_SHOW_JOINT_OFFSET);
	const auto getCount = reinterpret_cast<PlayerLockOnCountFn>(appBaseAddr + PLAYER_LOCKON_COUNT_OFFSET);
	const auto getTarget = reinterpret_cast<PlayerLockOnTargetFn>(appBaseAddr + PLAYER_LOCKON_TARGET_OFFSET);
	const auto scaleRows = reinterpret_cast<MatrixScaleRowsFn>(appBaseAddr + MATRIX_SCALE_ROWS_OFFSET);

	uint8_t* model = cursor + LOCKON_MARKERS + DRAW_INTERNAL;
	auto* targets = reinterpret_cast<uint64_t*>(cursor + LOCKON_MARKER_TARGETS);
	uint64_t* targetsPrev = targets + LOCKON_MARKER_MAX;
	auto* popScale = reinterpret_cast<float*>(cursor + LOCKON_MARKER_SCALE);

	hideAll(model);
	std::memcpy(targetsPrev, targets, sizeof(uint64_t) * LOCKON_MARKER_MAX);
	std::memset(targets, 0, sizeof(uint64_t) * LOCKON_MARKER_MAX);

	// The count says how many entries are occupied in the 10 slot table, not how far it is filled, so every slot has to
	// be probed. Only the entries the cursor can project take one of the shared output slots.
	struct Candidate {
		uint64_t entry;
		alignas(16) float matrix[16];
		float scale[4];
	};
	Candidate candidates[PLAYER_COUNT][LOCKON_MARKER_MAX];
	uintptr_t actors[PLAYER_COUNT] = {};
	int visible[PLAYER_COUNT] = {};
	for (int player = 0; player < players && player < PLAYER_COUNT; ++player) {
		actors[player] = reinterpret_cast<uintptr_t>(PlayerMainActorForHud(player));
		if (!actors[player] || getCount(actors[player]) == 0) {
			continue;
		}
		CrimsonEnemyAITarget::RunWithActorLockState(actors[player], [&]() {
			for (int input = 0; input < LOCKON_MARKER_MAX && visible[player] < LOCKON_MARKER_MAX; ++input) {
				alignas(16) float position[4] = {};
				void* entry = getTarget(actors[player], static_cast<uint32_t>(input), position);
				if (!entry) {
					continue;
				}
				alignas(16) uint8_t element[MARKER_ELEMENT_SIZE];
				if (!ProjectLockOnElement(cursor, position, element)) {
					continue;
				}
				Candidate& candidate = candidates[player][visible[player]];
				candidate.entry = reinterpret_cast<uint64_t>(entry);
				std::memcpy(candidate.matrix, element + 0x40, 0x40);
				std::memcpy(candidate.scale, element + 0x30, sizeof(candidate.scale));
				++visible[player];
			}
		});
	}

	// Leave the lock state of player 1 loaded, like the original update expects.
	uintptr_t mainActor = actors[0];
	if (auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28); pool && pool[3]) {
		mainActor = reinterpret_cast<uintptr_t>(pool[3]);
	}
	if (mainActor) {
		CrimsonEnemyAITarget::RunWithActorLockState(mainActor, []() {});
	}

	// Hand the slots out one per player in turn so a player with many locks cannot take them all.
	int share[PLAYER_COUNT] = {};
	int used = 0;
	for (bool progress = true; progress && used < LOCKON_MARKER_MAX;) {
		progress = false;
		for (int player = 0; player < PLAYER_COUNT && used < LOCKON_MARKER_MAX; ++player) {
			if (share[player] < visible[player]) {
				++share[player];
				++used;
				progress = true;
			}
		}
	}
	if (used == 0) {
		return;
	}

	uint8_t* matrices = *reinterpret_cast<uint8_t**>(model + DRAW_MATRIX_BLOCK);
	if (!matrices) {
		return;
	}
	alignas(16) float lastScale[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
	int slot = 0;
	for (int player = 0; player < PLAYER_COUNT; ++player) {
		for (int i = 0; i < share[player]; ++i, ++slot) {
			showJoint(model, static_cast<uint32_t>(slot));
			targets[slot] = candidates[player][i].entry;
			std::memcpy(lastScale, candidates[player][i].scale, sizeof(lastScale));
			std::memcpy(matrices + (slot + 1) * 0x40, candidates[player][i].matrix, 0x40);
		}
	}

	// Pop-in animation: a new target in a slot starts big and eases to its size. The original scales every marker by
	// the last projected one's distance scale.
	for (int i = 0; i < LOCKON_MARKER_MAX; ++i) {
		if (targets[i] && targetsPrev[i] != targets[i]) {
			popScale[i] = LOCKON_MARKER_POP;
		}
	}
	for (int i = 0; i < LOCKON_MARKER_MAX; ++i) {
		if (!targets[i]) {
			continue;
		}
		float scale = popScale[i];
		if (scale > 1.0f) {
			scale -= LOCKON_MARKER_POP_STEP;
			popScale[i] = scale;
		}
		if (scale < 1.0f) {
			scale = 1.0f;
			popScale[i] = 1.0f;
		}
		alignas(16) float scaled[4] = { lastScale[0] * scale, lastScale[1] * scale, lastScale[2] * scale, lastScale[3] };
		auto* matrix = reinterpret_cast<float*>(matrices + (i + 1) * 0x40);
		scaleRows(matrix, matrix, scaled);
	}
}

// The marker of the target the Crimson ring is drawn on would sit on top of that ring, so it is hidden while the lock-on
// addon draws the ring (the "Show vanilla reticle" debug option brings it back). The other multi-lock markers stay.
void HideDuplicateLockedMarker(uint8_t* cursor) {
	if (!activeCrimsonConfig.CrimsonHudAddons.lockOn || s_lockOnDebug.showVanillaReticle) {
		return;
	}
	const auto lockedTarget = *reinterpret_cast<const uint64_t*>(cursor + LOCKON_TARGET_PTR);
	const auto* targets = reinterpret_cast<const uint64_t*>(cursor + LOCKON_MARKER_TARGETS);
	uint8_t* model = cursor + LOCKON_MARKERS + DRAW_INTERNAL;
	if (!lockedTarget || !model) {
		return;
	}
	const auto hideJoint = reinterpret_cast<ModelHideJointFn>(appBaseAddr + MODEL_HIDE_JOINT_OFFSET);
	for (int i = 0; i < LOCKON_MARKER_MAX; ++i) {
		if (targets[i] == lockedTarget) {
			hideJoint(model, static_cast<uint32_t>(i));
		}
	}
}

// CUIDLockOnCursor_UpdateTargetMarkers_sub_140296EA0
void __fastcall LockOnMarkersUpdateHook(uint8_t* cursor) {
	s_lockOnDebug.cursor = cursor;
	const int players = HUD_SeatCount();
	if (players < 2) {
		s_lockOnMarkersUpdateHook->GetTrampoline<LockOnMarkersUpdateFn>()(cursor);
	} else {
		UpdateLockOnMarkersAllPlayers(cursor, players);
	}
	ShiftLockOnMarkers(cursor);
	HideDuplicateLockedMarker(cursor);
}

// DrawCUIDLockOnCursor_sub_140297540 calls this slot of the reticle model with the matrix at +0x860.
static void __fastcall DrawLockOnReticle(uint8_t* cursor) {
	auto* model = cursor + LOCKON_RETICLE;
	auto vtable = *reinterpret_cast<void* const**>(model);
	const auto draw = reinterpret_cast<void(__fastcall*)(uint8_t*, const float*)>(vtable[LOCKON_RETICLE_DRAW_SLOT / sizeof(void*)]);
	draw(model, reinterpret_cast<const float*>(cursor + LOCKON_RETICLE_MATRIX));
}

// DrawCUIDLockOnCursor_sub_140297540
void __fastcall LockOnDrawHook(uint8_t* cursor) {
	if (!GuardedDraw(s_lockOnDrawHook->GetTrampoline<CockpitFn>(), cursor, "lock-on cursor")) {
		return;
	}
	if (!SharedVanillaReticles(cursor)) {
		return;
	}
	float* matrix = reinterpret_cast<float*>(cursor + LOCKON_RETICLE_MATRIX);
	alignas(16) float savedMatrix[16];
	std::memcpy(savedMatrix, matrix, sizeof(savedMatrix));
	const int seats = HUD_SeatCount();
	for (int player = 1; player < seats && player < PLAYER_COUNT; ++player) {
		const ExtraReticle& extra = s_extraReticles[player];
		if (!extra.valid || extra.cursor != cursor) {
			continue;
		}
		const unsigned flags = HUD_ActivatePlayerModels(player, HUD_GROUP_CURSOR);
		if (flags & HUD_MODELS_CURSOR_BLANK) {
			continue; // the draw never loads a model
		}
		std::memcpy(matrix, extra.matrix, sizeof(extra.matrix));
		GuardedDraw(&DrawLockOnReticle, cursor, "lock-on reticle");
	}
	std::memcpy(matrix, savedMatrix, sizeof(savedMatrix));
	HUD_ActivatePlayerModels(0, HUD_GROUP_CURSOR);
}

bool SplitscreenActive() {
	return CrimsonSplitscreen::ViewCount() >= 2;
}

// Interface option "HUD Scale: Smaller": the general adjustment single player runs with (the Single Player HUD window
// values apply with "Default").
constexpr HudGeneral HUD_GENERAL_SINGLE_SMALLER = { 0.800f, -75.5f, -39.0f };

bool SmallerSinglePlayerHud() {
	return activeCrimsonConfig.HudOptions.hudScale == HUDSCALE::SMALLER;
}

const HudGeneral& SinglePlayerGeneral() {
	return SmallerSinglePlayerHud() ? HUD_GENERAL_SINGLE_SMALLER : s_singleHudGeneral;
}

// Red orb counter: one for all players (they share the count). Vanilla = the cockpit's right group, moved like the
// top-left general (scale around the HUD origin, x / y in HUD units, y downward) in single player and on the shared /
// single player camera. In splitscreen the game would draw it inside every view, so it is left out there and the
// ImGui counter (vanilla orb texture when the Crimson addon is off) stands in for it. Crimson = that ImGui counter:
// scale around its top-right corner, x / y in HUD units from its default place.
constexpr HudGeneral HUD_RED_ORB_VANILLA = { 1.0f, 0.0f, 0.0f };
constexpr HudGeneral HUD_RED_ORB_CRIMSON = { 1.0f, 0.0f, 0.0f };
constexpr HudPreset HUD_PRESETS_RED_ORB[] = {
	{ "Default", { 1.000f, 0.0f, 0.0f } },
};
HudGeneral s_redOrbVanilla = HUD_RED_ORB_VANILLA;
HudGeneral s_redOrbCrimson = HUD_RED_ORB_CRIMSON;

bool RedOrbVanillaTouched() {
	const HudGeneral& g = s_redOrbVanilla;
	return g.scale != 1.0f || g.offsetX != 0.0f || g.offsetY != 0.0f;
}

bool SinglePlayerHudTouched() {
	const HudGeneral& g = SinglePlayerGeneral();
	return g.scale != 1.0f || g.offsetX != 0.0f || g.offsetY != 0.0f || RedOrbVanillaTouched();
}

// Pixels per HUD unit of the game HUD, relative to screenHeight / 448, before the calibration trim.
struct HudFrameInfo {
	int frameWidth = 0;
	int frameHeight = 0;
	bool widescreen = false;
	float unitX = 1.0f;
	float unitY = 1.0f;
	float screenWidth = 0.0f;
	float screenHeight = 0.0f;
	bool valid = false;
};

HudFrameInfo ReadHudFrameInfo(float screenWidth, float screenHeight) {
	HudFrameInfo info;
	const auto frameState = *reinterpret_cast<const uintptr_t*>(appBaseAddr + RENDER_FRAME_STATE_OFFSET);
	if (frameState <= 0x10000 || (frameState & 0xFFF0000000000000ull) || screenWidth <= 0.0f || screenHeight <= 0.0f) {
		return info;
	}
	info.frameWidth  = *reinterpret_cast<const int16_t*>(frameState + 0x20);
	info.frameHeight = *reinterpret_cast<const int16_t*>(frameState + 0x22);
	info.widescreen  = *reinterpret_cast<const uint8_t*>(appBaseAddr + HUD_WIDESCREEN_FLAG_OFFSET) != 0;
	if (info.frameWidth <= 0 || info.frameHeight <= 0) {
		return info;
	}
	// The ultrawide fix squeezes the 2D projection, widening the visible HUD space.
	const float visibleWidth = static_cast<float>(info.frameWidth) * (info.widescreen ? HUD_WIDESCREEN_WIDTH_FACTOR : 1.0f) *
		CrimsonUltrawide::Multiplier();
	const float unit = screenHeight / HUD_HEIGHT;
	info.unitX = (screenWidth / visibleWidth) / unit;
	info.unitY = (screenHeight / static_cast<float>(info.frameHeight)) / unit * CrimsonUltrawide::HudVerticalScale();
	info.screenWidth = screenWidth;
	info.screenHeight = screenHeight;
	info.valid = true;
	return info;
}

// Matrix units the vanilla cockpit moves outward to reach the HUD edges, 0 when it stays in its 16:9 area.
float VanillaEdgeShiftUnits(const HudFrameInfo& frame) {
	if (!frame.valid) {
		return 0.0f;
	}
	const float px = HUD_VanillaInset(frame.screenWidth, frame.screenHeight) - HUD_EdgeInset(frame.screenWidth, frame.screenHeight);
	if (px <= 0.0f) {
		return 0.0f;
	}
	const float unit = frame.screenHeight / HUD_HEIGHT;
	return px / (unit * frame.unitX * s_hudCalibration.unitX);
}

float VanillaEdgeShiftPx(float width, float height) {
	return HUD_VanillaInset(width, height) - HUD_EdgeInset(width, height);
}

// Matrix transform ShrinkHudMatrix applies to the top-left cockpit elements: the layout base (identity in single
// player), then p' = p * S + G / k around the HUD origin (y up).
HudGroupTuning ComposeTopLeftGroup(const HudGroupTuning& base, const HudGeneral& g) {
	const HudCalibration& c = s_hudCalibration;
	const HudFrameInfo frame = ReadHudFrameInfo(g_uiSize.x, g_uiSize.y);
	const float unitX = frame.unitX * c.unitX;
	const float unitY = frame.unitY * c.unitY;
	const float gameScale = 1.0f + (g.scale - 1.0f) * c.scaleRate;
	return {
		base.sizeScale * gameScale,
		base.posScale * gameScale,
		base.offsetX * gameScale + g.offsetX / unitX,
		base.offsetY * gameScale - g.offsetY / unitY,
	};
}

// Row-vector matrix: output x/y are columns 0/1, translation is the last row.
void ShrinkHudMatrix(float* m, const HudGroupTuning& group) {
	for (int row = 0; row < 3; ++row) {
		m[row * 4 + 0] *= group.sizeScale;
		m[row * 4 + 1] *= group.sizeScale;
	}
	m[12] = m[12] * group.posScale + group.offsetX;
	m[13] = m[13] * group.posScale + group.offsetY;
}

// The red orb counter group is anchored to the right of the screen, the rest to the left.
bool IsRightHudElement(size_t i) {
	return i >= 8 && i <= 10;
}

// Multiplayer cockpits (shared / single player camera): every player's top-left cockpit group sits in a screen corner
// (player 1 top-left, 2 top-right, 3 bottom-left, 4 bottom-right), scaled around its own corner and then moved to the
// screen corner, mirroring the margins of the original top-left position. The group's size is a measured guess (HUD
// units, y up, from the HUD origin at the screen centre); the margins mirror the vanilla top-left ones.
constexpr int SEAT_MAX = 4;
struct SeatBounds {
	float width;
	float height;
	float margin;    // gap between the group and the left / right screen edge
	float topMargin; // gap between the group and the top / bottom screen edge
};
constexpr SeatBounds HUD_SEAT_BOUNDS = { 245.0f, 30.0f, 20.0f, 12.0f };
constexpr HudGeneral HUD_SEAT_GENERAL[SEAT_MAX] = {
	{ 0.700f, 1.5f, -17.5f },
	{ 0.700f, -104.0f, -17.5f },
	{ 0.700f, 1.5f, 90.0f },
	{ 0.700f, -104.0f, 90.0f },
};
constexpr HudPreset HUD_PRESETS_SEAT[] = {
	{ "Default", { 0.800f, 0.0f, 0.0f } },
	{ "Large", { 1.000f, 0.0f, 0.0f } },
};
HudGeneral s_seatGeneral[SEAT_MAX] = { HUD_SEAT_GENERAL[0], HUD_SEAT_GENERAL[1], HUD_SEAT_GENERAL[2], HUD_SEAT_GENERAL[3] };
SeatBounds s_seatBounds = HUD_SEAT_BOUNDS;

// Crimson style meter placement, see HUD.hpp. HUD units, y downward, one entry per player / view.
constexpr HudGeneral HUD_STYLE_METER_SINGLE = { 1.0f, 0.0f, 0.0f };
constexpr HudGeneral HUD_STYLE_METER_SEATS[SEAT_MAX] = {
	{ 0.600f, -428.0f, 24.0f },
	{ 0.600f, -2.5f, 24.5f },
	{ 0.600f, -428.0f, 270.5f },
	{ 0.600f, -2.5f, 270.5f },
};
constexpr HudGeneral HUD_STYLE_METER_HALVES[2] = {
	{ 0.630f, -182.0f, 0.0f },
	{ 0.630f, -182.0f, 0.0f },
};
constexpr HudGeneral HUD_STYLE_METER_QUADS[SEAT_MAX] = {
	{ 1.0f, 0.0f, 0.0f },
	{ 1.0f, 0.0f, 0.0f },
	{ 1.0f, 0.0f, 0.0f },
	{ 1.0f, 0.0f, 0.0f },
};
constexpr HudPreset HUD_PRESETS_STYLE_METER[] = {
	{ "Default", { 1.000f, 0.0f, 0.0f } },
	{ "Smaller", { 0.600f, 0.0f, 0.0f } },
};
HudGeneral s_styleMeterSingle = HUD_STYLE_METER_SINGLE;
HudGeneral s_styleMeterSeats[SEAT_MAX] = { HUD_STYLE_METER_SEATS[0], HUD_STYLE_METER_SEATS[1], HUD_STYLE_METER_SEATS[2], HUD_STYLE_METER_SEATS[3] };
HudGeneral s_styleMeterHalves[2] = { HUD_STYLE_METER_HALVES[0], HUD_STYLE_METER_HALVES[1] };
HudGeneral s_styleMeterQuads[SEAT_MAX] = { HUD_STYLE_METER_QUADS[0], HUD_STYLE_METER_QUADS[1], HUD_STYLE_METER_QUADS[2], HUD_STYLE_METER_QUADS[3] };

// Vanilla style meter (CUIDStylishCombo draw): the game draws it at the right edge of the frame, which the halves' centre
// crop cuts off, and on the shared camera every player needs their own. Placement in HUD units: x / y move it (y downward),
// scale scales it. The rank models are placed through the draw matrix the combo passes to them (combo + 0x3CD0), the bar
// is a 2D rect that is moved / scaled in its own coordinates (see DrawHudRectHook).
struct VanillaStyleShift {
	float x, y;
	float scale = 1.0f;
	float barX = 0.0f, barY = 0.0f; // extra offset of the charge bar only
};
constexpr VanillaStyleShift HUD_VANILLA_STYLE_HALVES[2] = { { -187.5f, -14.0f, 0.720f, -13.0f, -4.0f }, { -187.5f, -14.0f, 0.720f, -13.0f, -4.0f } };
constexpr VanillaStyleShift HUD_VANILLA_STYLE_QUADS[SEAT_MAX] = { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f } };
// Shared / single player camera: one copy per player (each one shows its own player). 1P is where
// the game draws it.
constexpr VanillaStyleShift HUD_VANILLA_STYLE_SEATS[SEAT_MAX] = { { -359.5f, 14.0f, 0.550f, -33.5f, -20.5f }, { 5.5f, 14.0f, 0.550f, 57.5f, -20.5f }, { -359.5f, 226.5f, 0.550f, -33.5f, -110.0f }, { 5.5f, 226.5f, 0.550f, 57.5f, -110.0f } };
VanillaStyleShift s_vanillaStyleHalves[2] = { HUD_VANILLA_STYLE_HALVES[0], HUD_VANILLA_STYLE_HALVES[1] };
VanillaStyleShift s_vanillaStyleQuads[SEAT_MAX] = { HUD_VANILLA_STYLE_QUADS[0], HUD_VANILLA_STYLE_QUADS[1], HUD_VANILLA_STYLE_QUADS[2], HUD_VANILLA_STYLE_QUADS[3] };
VanillaStyleShift s_vanillaStyleSeats[SEAT_MAX] = { HUD_VANILLA_STYLE_SEATS[0], HUD_VANILLA_STYLE_SEATS[1], HUD_VANILLA_STYLE_SEATS[2], HUD_VANILLA_STYLE_SEATS[3] };
// Pivot of the vanilla meter's scale, HUD units from the screen centre (y up): the models scale about it, so scaling keeps
// the meter in place. A guess from the bar (x 592..621, y 54 in the 640 x 448 space); tune in the debug window.
constexpr float HUD_VANILLA_STYLE_PIVOT_X = 286.0f;
constexpr float HUD_VANILLA_STYLE_PIVOT_Y = 169.0f;
float s_vanillaStylePivotX = HUD_VANILLA_STYLE_PIVOT_X;
float s_vanillaStylePivotY = HUD_VANILLA_STYLE_PIVOT_Y;
bool s_vanillaStyleAllSeats = true; // one vanilla style meter per player; off = a single one at the 1P position
// On: the rank animation plays while shifted (the pose is re-evaluated with the shifted matrix). Off: the older path, which
// clears the model's motion flag for the draw and shows the rest pose (static).
bool s_vanillaStyleAnimate = true;

// Weapon wheel placement. Splitscreen: one size for every view (fraction of the view height). Shared / single player
// camera: one size (fraction of the screen height) and a top-left position per player (fraction of the screen).
struct WheelSeat {
	float meleeX, meleeY;
	float rangedX, rangedY;
};
constexpr float HUD_WHEEL_SPLIT_SCALE = 0.300f;
constexpr float HUD_WHEEL_SEAT_SCALE  = 0.132f;
constexpr WheelSeat HUD_WHEEL_SEATS[SEAT_MAX] = {
	{ 0.1433f, 0.1540f, 0.0853f, 0.1540f },
	{ 0.6793f, 0.1540f, 0.6213f, 0.1540f },
	{ 0.1433f, 0.7102f, 0.0853f, 0.7102f },
	{ 0.6842f, 0.7102f, 0.6262f, 0.7102f },
};
float s_splitWheelScale = HUD_WHEEL_SPLIT_SCALE;
float s_seatWheelScale  = HUD_WHEEL_SEAT_SCALE;
WheelSeat s_wheelSeats[SEAT_MAX] = { HUD_WHEEL_SEATS[0], HUD_WHEEL_SEATS[1], HUD_WHEEL_SEATS[2], HUD_WHEEL_SEATS[3] };

// Anchor corner of a seat's group in HUD units (y up) and how far the scaling keeps it from its screen corner.
struct SeatPlacement {
	float cornerX, cornerY;
	float moveX, moveY;
	bool right, lower;
};

SeatPlacement ComputeSeatPlacement(int seat, const HudFrameInfo& frame) {
	const float halfWidth  = frame.valid ? 0.5f * static_cast<float>(frame.frameWidth) * (frame.widescreen ? HUD_WIDESCREEN_WIDTH_FACTOR : 1.0f) : 416.0f;
	const float halfHeight = frame.valid ? 0.5f * static_cast<float>(frame.frameHeight) : 224.0f;
	const SeatBounds& b = s_seatBounds;
	const float minX    = -halfWidth + b.margin;
	const float maxX    = minX + b.width;
	const float top     = halfHeight - b.topMargin;
	const float bottom  = top - b.height;

	SeatPlacement p;
	p.right   = (seat & 1) != 0;
	p.lower   = (seat & 2) != 0;
	p.cornerX = p.right ? maxX : minX;
	p.cornerY = p.lower ? bottom : top;
	p.moveX   = p.right ? (halfWidth - b.margin - maxX) : 0.0f;
	p.moveY   = p.lower ? (-halfHeight + b.topMargin - bottom) : 0.0f;
	const float edge = VanillaEdgeShiftUnits(frame);
	p.moveX += p.right ? edge : -edge;
	return p;
}

// Matrix transform of a seat's cockpit group: p' = S * (p - corner) + corner + move + nudge (S = the game HUD scale).
HudGroupTuning SeatGroup(int seat, const HudFrameInfo& frame) {
	const HudCalibration& c = s_hudCalibration;
	const HudGeneral& g = s_seatGeneral[seat];
	const SeatPlacement p = ComputeSeatPlacement(seat, frame);
	const float unitX = frame.unitX * c.unitX;
	const float unitY = frame.unitY * c.unitY;
	const float gameScale = 1.0f + (g.scale - 1.0f) * c.scaleRate;
	return {
		gameScale,
		gameScale,
		(1.0f - gameScale) * p.cornerX + p.moveX + g.offsetX / unitX,
		(1.0f - gameScale) * p.cornerY + p.moveY - g.offsetY / unitY,
	};
}

// The three red orb counter models of the cockpit (elements 8-10) are shared, not per player: hide them (clear their
// loaded flag, the draw then skips them) for a draw that must not show the counter.
constexpr size_t DRAW_LOADED_FLAG = 0x18;
void HideRedOrbModels(uint8_t* cockpit, uint8 (&saved)[3]) {
	for (size_t k = 0; k < 3; ++k) {
		uint8* flag = cockpit + hudTopOffs[8 + k] + DRAW_LOADED_FLAG;
		saved[k] = *flag;
		*flag = 0;
	}
}

void RestoreRedOrbModels(uint8_t* cockpit, const uint8 (&saved)[3]) {
	for (size_t k = 0; k < 3; ++k) {
		cockpit[hudTopOffs[8 + k] + DRAW_LOADED_FLAG] = saved[k];
	}
}

// Crimson HUD 2.0 replaces the top-left group: those models are skipped, the red orb counter models and anything
// drawn outside the models (secret mission timer) are kept.
void HideTopLeftModels(uint8_t* cockpit, uint8 (&saved)[COCKPIT_TOP_MATRIX_COUNT]) {
	for (size_t i = 0; i < COCKPIT_TOP_MATRIX_COUNT; ++i) {
		if (!IsRightHudElement(i)) {
			saved[i] = cockpit[hudTopOffs[i] + DRAW_LOADED_FLAG];
			cockpit[hudTopOffs[i] + DRAW_LOADED_FLAG] = 0;
		}
	}
}

void RestoreTopLeftModels(uint8_t* cockpit, const uint8 (&saved)[COCKPIT_TOP_MATRIX_COUNT]) {
	for (size_t i = 0; i < COCKPIT_TOP_MATRIX_COUNT; ++i) {
		if (!IsRightHudElement(i)) {
			cockpit[hudTopOffs[i] + DRAW_LOADED_FLAG] = saved[i];
		}
	}
}

// Draws the cockpit once with the seat's transform. Player 1's seat also draws the red orb counter (with its own
// placement); the other seats leave it out, a second draw of the shared models would overwrite the first.
void DrawCockpitSeat(CockpitFn original, uint8_t* cockpit, int seat) {
	auto matrix = [cockpit](size_t i) {
		return reinterpret_cast<float*>(cockpit + COCKPIT_TOP_MATRIX_BASE + COCKPIT_TOP_MATRIX_STRIDE * i);
	};
	const HudFrameInfo frame = ReadHudFrameInfo(g_uiSize.x, g_uiSize.y);
	const HudGroupTuning group = SeatGroup(seat, frame);
	HudGroupTuning redOrbGroup = ComposeTopLeftGroup(HUD_GROUP_IDENTITY, s_redOrbVanilla);
	redOrbGroup.offsetX += VanillaEdgeShiftUnits(frame);

	float backup[COCKPIT_TOP_MATRIX_COUNT][16];
	for (size_t i = 0; i < COCKPIT_TOP_MATRIX_COUNT; ++i) {
		std::memcpy(backup[i], matrix(i), sizeof(backup[i]));
		if (!IsRightHudElement(i)) {
			ShrinkHudMatrix(matrix(i), group);
		} else if (seat == 0) {
			ShrinkHudMatrix(matrix(i), redOrbGroup);
		}
	}
	uint8 loaded[3] = {};
	if (seat > 0) {
		HideRedOrbModels(cockpit, loaded);
	}
	const bool hud2 = HUD_CrimsonHUD2ActiveFor(seat);
	uint8 topLeftLoaded[COCKPIT_TOP_MATRIX_COUNT] = {};
	if (hud2) {
		HideTopLeftModels(cockpit, topLeftLoaded);
	}
	GuardedDraw(original, cockpit, "cockpit top");
	if (hud2) {
		RestoreTopLeftModels(cockpit, topLeftLoaded);
	}
	if (seat > 0) {
		RestoreRedOrbModels(cockpit, loaded);
	}
	for (size_t i = 0; i < COCKPIT_TOP_MATRIX_COUNT; ++i) {
		std::memcpy(matrix(i), backup[i], sizeof(backup[i]));
	}
}

// Player 1's cockpit is the game's own; for every other player the tick update kept their state, matrices and top
// models, which CrimsonSplitscreen::SeatCockpitBegin swaps in for their draw.
void DrawCockpitSeats(CockpitFn original, uint8_t* cockpit, int seats) {
	DrawCockpitSeat(original, cockpit, 0);
	for (int seat = 1; seat < seats; ++seat) {
		if (!CrimsonSplitscreen::SeatCockpitBegin(cockpit, seat)) {
			continue;
		}
		DrawCockpitSeat(original, cockpit, seat);
		CrimsonSplitscreen::SeatCockpitEnd(cockpit);
	}
}

// The draw copies the matrix, so it can be restored right after.
void DrawCockpitTop(CockpitFn original, uint8_t* cockpit) {
	HudSplitLayout layout;
	const bool split = CrimsonSplitscreen::HudLayoutInUse(layout);
	const int seats = split ? 0 : HUD_SeatCount();
	if (cockpit && seats >= 2) {
		DrawCockpitSeats(original, cockpit, seats);
		return;
	}
	const float edge = split ? 0.0f : VanillaEdgeShiftUnits(ReadHudFrameInfo(g_uiSize.x, g_uiSize.y));
	if (!cockpit || (!split && !SinglePlayerHudTouched() && edge == 0.0f)) {
		GuardedDraw(original, cockpit, "cockpit top");
		return;
	}

	auto matrix = [cockpit](size_t i) {
		return reinterpret_cast<float*>(cockpit + COCKPIT_TOP_MATRIX_BASE + COCKPIT_TOP_MATRIX_STRIDE * i);
	};
	HudGroupTuning topLeftGroup = split
		? ComposeTopLeftGroup(layout.topLeft, layout.general)
		: ComposeTopLeftGroup(HUD_GROUP_IDENTITY, SinglePlayerGeneral());
	HudGroupTuning redOrbGroup = ComposeTopLeftGroup(HUD_GROUP_IDENTITY, s_redOrbVanilla);
	topLeftGroup.offsetX -= edge;
	redOrbGroup.offsetX += edge;
	float backup[COCKPIT_TOP_MATRIX_COUNT][16];
	for (size_t i = 0; i < COCKPIT_TOP_MATRIX_COUNT; ++i) {
		std::memcpy(backup[i], matrix(i), sizeof(backup[i]));
		if (split) {
			if (!IsRightHudElement(i)) {
				ShrinkHudMatrix(matrix(i), topLeftGroup);
			}
		} else if (IsRightHudElement(i)) {
			ShrinkHudMatrix(matrix(i), redOrbGroup);
		} else {
			ShrinkHudMatrix(matrix(i), topLeftGroup);
		}
	}
	// Splitscreen: the red orb counter is global, the ImGui counter stands in for it (see s_redOrbVanilla).
	uint8 loaded[3] = {};
	if (split) {
		HideRedOrbModels(cockpit, loaded);
	}
	GuardedDraw(original, cockpit, "cockpit top");
	if (split) {
		RestoreRedOrbModels(cockpit, loaded);
	}
	for (size_t i = 0; i < COCKPIT_TOP_MATRIX_COUNT; ++i) {
		std::memcpy(matrix(i), backup[i], sizeof(backup[i]));
	}
}

// CUIDCockpit00 draw (vtable +0x20)
void __fastcall CockpitTopDrawHook(uint8_t* cockpit) {
	const auto original = s_cockpitTopDrawHook->GetTrampoline<CockpitFn>();
	// Splitscreen draws one frame per player, this one is the camera player's.
	const int view = (CrimsonSplitscreen::ViewCount() >= 2) ? CrimsonSplitscreen::CameraPlayer() : -1;
	if (!cockpit || !HUD_CrimsonHUD2ActiveFor(view)) {
		DrawCockpitTop(original, cockpit);
		return;
	}

	uint8 loaded[COCKPIT_TOP_MATRIX_COUNT] = {};
	HideTopLeftModels(cockpit, loaded);
	DrawCockpitTop(original, cockpit);
	RestoreTopLeftModels(cockpit, loaded);
}

// CUIDCockpit02 draw (vtable +0x20)
void __fastcall CockpitBottomDrawHook(uint8_t* cockpit) {
	const auto original = s_cockpitBottomDrawHook->GetTrampoline<CockpitFn>();
	HUD_AuditModels("draw");
	HudSplitLayout layout;
	if (!cockpit || !CrimsonSplitscreen::HudLayoutInUse(layout)) {
		GuardedDraw(original, cockpit, "cockpit bottom");
		return;
	}

	auto matrix = [cockpit](size_t i) {
		return reinterpret_cast<float*>(cockpit + COCKPIT_BOTTOM_MATRIX_BASE + 0x40 * i);
	};
	float backup[COCKPIT_BOTTOM_MATRIX_COUNT][16];
	for (size_t i = 0; i < COCKPIT_BOTTOM_MATRIX_COUNT; ++i) {
		std::memcpy(backup[i], matrix(i), sizeof(backup[i]));
		ShrinkHudMatrix(matrix(i), layout.bottom);
	}
	GuardedDraw(original, cockpit, "cockpit bottom");
	for (size_t i = 0; i < COCKPIT_BOTTOM_MATRIX_COUNT; ++i) {
		std::memcpy(matrix(i), backup[i], sizeof(backup[i]));
	}
}

// DrawCUIDStylishCombo_sub_1402BB160: the vanilla style meter. It draws the active rank model with the matrix at combo +0x3CD0
// (CDraw vtbl +0x198) and a bar as a 2D rect in absolute HUD coordinates (DrawHudRect_sub_1402E32F0: x / y in the 640 x 448
// HUD space, y downward). That matrix is the identity and the model ignores it: the loader attached a motion to each rank
// model (CDraw vtbl +0x150, sub_14008A000), which sets the byte +0x19, and CDraw_DrawWithMatrix then only updates the
// joints from the animation (the position lives in the joints). Shifting the scene HUD origin does not move the models
// either. So while the combo draws, the active rank model's +0x19 is cleared (the matrix path: CDraw_SetMatrix, then the
// same joint update) and the matrix is set to scale about the pivot and shift (x / y in HUD units, y downward). The same
// shift and scale are applied to the rect (the bar scales about its left centre). One draw per splitscreen view, or one per
// player on the shared / single player camera (the style meter is shared, every copy shows the same).
using DrawHudRectFn = __int64(__fastcall*)(__int64, int16_t, int16_t, int, uint16_t, uint16_t, void*, int);
std::unique_ptr<Utility::Detour_t> s_drawHudRectHook;
constexpr uintptr_t DRAW_HUD_RECT_OFFSET = 0x2E32F0; // DrawHudRect_sub_1402E32F0
constexpr size_t COMBO_DRAW_MATRIX = 0x3CD0;
// Pivot of the style meter in HUD units. It is not the screen centre (320): the rank model is drawn through the HUD
// camera, which reaches the screen slightly right of that, so squeezing the bar about 320 left it behind the model at
// 21:9 and further at 32:9. Calibrated against the model at 2560x1080 and 3840x1080.
constexpr float HUD_RECT_CENTER_X = 370.0f;
bool s_inStyleCombo = false;
VanillaStyleShift s_comboShift = {};
// The charge bar rect maps 640 units to the screen width.
float s_comboEdgeRectX = 0.0f;
float s_comboEdgeUnits = 0.0f;

__int64 __fastcall DrawHudRectHook(__int64 list, int16_t x, int16_t y, int colour, uint16_t w, uint16_t h, void* colours, int count) {
	const auto original = s_drawHudRectHook->GetTrampoline<DrawHudRectFn>();
	if (s_inStyleCombo) {
		static uint32 s_logged = 0;
		if (s_logged++ < 6) {
			Log("StyleCombo bar rect: x %d y %d w %u h %u, shift %.1f %.1f scale %.3f", x, y, w, h, s_comboShift.x, s_comboShift.y, s_comboShift.scale);
		}
		const float s = s_comboShift.scale;
		const int newW = (std::max)(1, static_cast<int>(std::lround(w * s)));
		const int newH = (std::max)(1, static_cast<int>(std::lround(h * s)));
		x = static_cast<int16_t>(x + static_cast<int>(std::lround(s_comboShift.x - s_comboEdgeUnits + s_comboShift.barX)));
		y = static_cast<int16_t>(y + static_cast<int>(std::lround(s_comboShift.y + s_comboShift.barY)) + (static_cast<int>(h) - newH) / 2);
		w = static_cast<uint16_t>(newW);
		h = static_cast<uint16_t>(newH);
		if (CrimsonUltrawide::Active()) {
			// The rect skips the 2D camera, so squeeze it towards the centre like the ultrawide HUD projection.
			const float inv = 1.0f / CrimsonUltrawide::Multiplier();
			x = static_cast<int16_t>(std::lround(HUD_RECT_CENTER_X + (x - HUD_RECT_CENTER_X) * inv));
			w = static_cast<uint16_t>((std::max)(1, static_cast<int>(std::lround(w * inv))));
			const float vertical = CrimsonUltrawide::HudVerticalScale();
			const auto frame = ReadHudFrameInfo(g_uiSize.x, g_uiSize.y);
			if (vertical < 1.0f && frame.valid) {
				const float centerY = static_cast<float>(frame.frameHeight) * 0.5f;
				y = static_cast<int16_t>(std::lround(centerY + (y - centerY) * vertical));
				h = static_cast<uint16_t>((std::max)(1, static_cast<int>(std::lround(h * vertical))));
			}
		}
		x = static_cast<int16_t>(x + std::lround(s_comboEdgeRectX));
	}
	return original(list, x, y, colour, w, h, colours, count);
}

void DrawStyleComboShifted(CockpitFn original, uint8_t* combo, const VanillaStyleShift& shift, bool useMotion = true) {
	float* matrix = reinterpret_cast<float*>(combo + COMBO_DRAW_MATRIX);
	float saved[16];
	std::memcpy(saved, matrix, sizeof(saved));

	// Only a meter that is moved or scaled leaves the game's own path.
	uint8_t* model = nullptr;
	uint8_t savedFlag = 0;
	if (shift.x != 0.0f || shift.y != 0.0f || shift.scale != 1.0f) {
		const int rank = *reinterpret_cast<int*>(combo + 0x3D18);
		if (rank >= 1 && rank <= 7) {
			model = combo + 0x6C0 + 0x780 * static_cast<size_t>(rank - 1);
			savedFlag = model[0x19];
		}
	}

	// The animation path needs the rank model's motion to have been stepped, which the game only does for player 1's
	// meter; a meter the game does not tick is posed through the matrix instead.
	const bool animate = s_vanillaStyleAnimate && useMotion;

	if (model) {
		if (!animate) {
			model[0x19] = 0;
		}
		const float s = shift.scale;
		for (int row = 0; row < 3; ++row) {
			matrix[row * 4 + 0] *= s;
			matrix[row * 4 + 1] *= s;
		}
		matrix[12] = matrix[12] * s + (1.0f - s) * s_vanillaStylePivotX + shift.x;
		matrix[13] = matrix[13] * s + (1.0f - s) * s_vanillaStylePivotY - shift.y;
		if (animate && savedFlag) {
			// Re-poses the animated model with the shifted matrix (CDraw vtbl +0x190, the call the update makes with the
			// identity), the flagged draw then keeps that pose instead of resetting it to the rest pose.
			using PoseFn = void(__fastcall*)(uint8_t*, float*);
			(*reinterpret_cast<PoseFn*>(*reinterpret_cast<uint8_t**>(model) + 0x190))(model, matrix);
		}
	}

	s_comboShift = shift;
	s_inStyleCombo = true;
	original(combo);
	s_inStyleCombo = false;
	if (model) {
		model[0x19] = savedFlag;
	}
	std::memcpy(matrix, saved, sizeof(saved));
}

void __fastcall StyleComboDrawHook(uint8_t* combo) {
	const auto original = s_styleComboDrawHook->GetTrampoline<CockpitFn>();
	const int player = ComboMeterPlayer(combo);
	if (player < 0 || !ComboMeterReady(combo, player)) {
		original(combo);
		return;
	}
	if (ComboMeterPlayers() < 2) {
		// single player: the game's own meter, where the game puts it (the bar still goes through DrawHudRectHook)
		const HudFrameInfo frame = ReadHudFrameInfo(g_uiSize.x, g_uiSize.y);
		const float edge = VanillaEdgeShiftUnits(frame);
		if (edge > 0.0f) {
			// Model shifts go through the camera's 1/mult x scale, rects through DrawHudRect's x * frameWidth / 640.
			s_comboEdgeRectX = edge * 640.0f / (static_cast<float>(frame.frameWidth) * CrimsonUltrawide::Multiplier());
			s_comboEdgeUnits = edge;
			VanillaStyleShift shift = {};
			shift.x = edge;
			DrawStyleComboShifted(original, combo, shift);
			s_comboEdgeRectX = 0.0f;
			s_comboEdgeUnits = 0.0f;
			return;
		}
		s_comboShift = {};
		s_inStyleCombo = true;
		original(combo);
		s_inStyleCombo = false;
		return;
	}

	const int views = CrimsonSplitscreen::ViewCount();
	if (views >= 2) {
		// Each view shows its own player's meter only.
		if (player != CrimsonSplitscreen::CameraPlayer()) {
			return;
		}
		DrawStyleComboShifted(original, combo, (views == 2) ? s_vanillaStyleHalves[player] : s_vanillaStyleQuads[player]);
		return;
	}
	if (player > 0 && !s_vanillaStyleAllSeats) {
		return; // a single meter at the 1P position
	}
	VanillaStyleShift shift = s_vanillaStyleSeats[player];
	const HudFrameInfo frame = ReadHudFrameInfo(g_uiSize.x, g_uiSize.y);
	const float edge = VanillaEdgeShiftUnits(frame);
	if (edge > 0.0f) {
		shift.x += edge;
		s_comboEdgeRectX = edge * 640.0f / (static_cast<float>(frame.frameWidth) * CrimsonUltrawide::Multiplier());
		s_comboEdgeUnits = edge;
	}
	DrawStyleComboShifted(original, combo, shift);
	s_comboEdgeRectX = 0.0f;
	s_comboEdgeUnits = 0.0f;
}

// CUIDStylishCombo update (vtable +0x08, sub_1402BAC10): animates the rank model from the style data the object points at.
// Every player owns one object (see HUD_SyncVanillaStyleMeters), so each is updated once per tick, whichever way the game
// calls it (it runs the HUD update once per view in splitscreen).
constexpr uintptr_t STYLE_COMBO_UPDATE_OFFSET = 0x2BAC10;
std::unique_ptr<Utility::Detour_t> s_styleComboUpdateHook;

void __fastcall StyleComboUpdateHook(uint8_t* combo) {
	const auto original = s_styleComboUpdateHook->GetTrampoline<CockpitFn>();
	if (!combo) {
		original(combo);
		return;
	}
	const int player = ComboMeterPlayer(combo);
	if (player < 0 || !ComboMeterReady(combo, player)) {
		original(combo);
		return;
	}
	PointComboAtPlayer(combo, player);

	const uint32 frame = *reinterpret_cast<uint32*>(appBaseAddr + PLAYTIME_ADDR);
	ComboMeter* meter = nullptr;
	if (player > 0) {
		for (int i = 0; i < s_comboMeterCount; ++i) {
			if (s_comboMeters[i].object == combo) {
				meter = &s_comboMeters[i];
				break;
			}
		}
		if (meter && meter->updatedFrame == frame) {
			return;
		}
	}
	if (meter) {
		meter->updatedFrame = frame;
	}
	original(combo);
}

} // namespace

void HUD_InitAdjustmentHooks() {
	HUD_InitHeapWatch();
	s_styleComboUpdateHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + STYLE_COMBO_UPDATE_OFFSET, &StyleComboUpdateHook, 0, "UpdateCUIDStylishCombo_sub_1402BAC10");
	s_styleComboUpdateHook->Toggle(true);
	s_drawHudRectHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + DRAW_HUD_RECT_OFFSET, &DrawHudRectHook, 0, "DrawHudRect_sub_1402E32F0");
	s_drawHudRectHook->Toggle(true);
	s_styleComboDrawHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + STYLE_COMBO_DRAW_OFFSET, &StyleComboDrawHook, 0, "DrawCUIDStylishCombo_sub_1402BB160");
	s_styleComboDrawHook->Toggle(true);
	s_lockOnDrawHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + LOCKON_DRAW_OFFSET, &LockOnDrawHook, 0, "DrawCUIDLockOnCursor_sub_140297540");
	s_lockOnDrawHook->Toggle(true);
	s_lockOnReticleUpdateHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + LOCKON_RETICLE_UPDATE_OFFSET, &LockOnReticleUpdateHook, 0, "CUIDLockOnCursor_UpdateTargetReticle_sub_140297320");
	s_lockOnReticleUpdateHook->Toggle(true);
	s_lockOnMarkersUpdateHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + LOCKON_MARKERS_UPDATE_OFFSET, &LockOnMarkersUpdateHook, 0, "CUIDLockOnCursor_UpdateTargetMarkers_sub_140296EA0");
	s_lockOnMarkersUpdateHook->Toggle(true);

	s_cockpitTopDrawHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + COCKPIT_TOP_DRAW_OFFSET, &CockpitTopDrawHook, 0, "DrawCUIDCockpit00_sub_14027F1F0");
	s_cockpitTopDrawHook->Toggle(true);

	s_cockpitBottomDrawHook = std::make_unique<Utility::Detour_t>(
		(uintptr_t)appBaseAddr + COCKPIT_BOTTOM_DRAW_OFFSET, &CockpitBottomDrawHook, 0, "DrawCUIDCockpit02_sub_140281120");
	s_cockpitBottomDrawHook->Toggle(true);
}

int HUD_SeatCount() {
	if (!activeConfig.Actor.enable || activeConfig.Actor.playerCount < 2 || g_multiplayerCameraMode == MULTIPLAYERCAMERA::SPLITSCREEN) {
		return 0;
	}
	if (!InGame() || g_inGameCutscene || InCutscene()) {
		return 0;
	}
	return (activeConfig.Actor.playerCount > PLAYER_COUNT) ? PLAYER_COUNT : activeConfig.Actor.playerCount;
}

static bool DanteHUD2Selected() {
	// Not InGame(): the cockpit keeps drawing (and fading) through teleport / death / item events, not only EVENT::MAIN.
	return CrimsonFiles::IsCrimsonHUD2(activeCrimsonConfig.HudOptions.selectedHUD) && g_scene == SCENE::GAME;
}

// Character the view's Crimson HUD 2.0 is for, CHARACTER::MAX when it is off.
static uint8 CrimsonHUD2CharacterFor(int view) {
	if (!DanteHUD2Selected()) {
		return CHARACTER::MAX;
	}
	// The actor can be gone for a few frames while a room loads, keep the last known character meanwhile.
	if (view < 0) {
		if (CrimsonSplitscreen::ViewCount() >= 2 || HUD_SeatCount() >= 2) {
			return CHARACTER::MAX;
		}
		static uint8 s_lastCharacter = CHARACTER::MAX;
		auto pool = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
		if (pool && pool[3]) {
			s_lastCharacter = reinterpret_cast<PlayerActorData*>(pool[3])->character;
		}
		return s_lastCharacter;
	}
	const int views = (CrimsonSplitscreen::ViewCount() >= 2) ? CrimsonSplitscreen::ViewCount() : HUD_SeatCount();
	if (view >= PLAYER_COUNT || view >= views) {
		return CHARACTER::MAX;
	}
	static uint8 s_lastCharacter[PLAYER_COUNT] = { CHARACTER::MAX, CHARACTER::MAX, CHARACTER::MAX, CHARACTER::MAX };
	if (auto* actor = PlayerMainActorForHud(view)) {
		s_lastCharacter[view] = reinterpret_cast<PlayerActorData*>(actor)->character;
	}
	return s_lastCharacter[view];
}

bool HUD_DanteHUD2Active() {
	return CrimsonHUD2CharacterFor(-1) == CHARACTER::DANTE;
}

bool HUD_DanteHUD2ActiveFor(int view) {
	return CrimsonHUD2CharacterFor(view) == CHARACTER::DANTE;
}

bool HUD_VergilHUD2Active() {
	return CrimsonHUD2CharacterFor(-1) == CHARACTER::VERGIL;
}

bool HUD_VergilHUD2ActiveFor(int view) {
	return CrimsonHUD2CharacterFor(view) == CHARACTER::VERGIL;
}

bool HUD_CrimsonHUD2ActiveFor(int view) {
	const uint8 character = CrimsonHUD2CharacterFor(view);
	return character == CHARACTER::DANTE || character == CHARACTER::VERGIL;
}

// ProjectToFixed_sub_140031130: (out int4, matrix, vec4, skipDepthWrite) row vector * matrix, perspective divide, 12.4 fixed point
// around 0x800. The SSE code needs 16 byte aligned operands.
using ProjectToFixedFn = void(__fastcall*)(int32_t*, const float*, const float*, int32_t);
constexpr uintptr_t PROJECT_TO_FIXED_OFFSET = 0x31130;
constexpr uintptr_t SCENE_PROJECTION_OFFSET = 0x140; // pSceneStateCursor_140CF2330 + 0x140

// World point into the player's HUD frame units (y down), through the splitscreen view's matrix when one runs.
static bool ProjectWorldToFrame(int player, const float world[3], float& frameX, float& frameY) {
	if (!world || !std::isfinite(world[0]) || !std::isfinite(world[1]) || !std::isfinite(world[2])) {
		return false;
	}
	alignas(16) float point[4] = { world[0], world[1], world[2], 1.0f };
	alignas(16) float matrix[16];
	if (SplitscreenActive()) {
		const uint8_t* slot = CrimsonSplitscreen::ProjectionMatrix(player);
		if (!slot) {
			return false;
		}
		std::memcpy(matrix, slot, sizeof(matrix));
	} else {
		const auto scene = *reinterpret_cast<const uint8_t* const*>(appBaseAddr + SCENE_STATE_CURSOR_OFFSET);
		if (!scene) {
			return false;
		}
		std::memcpy(matrix, scene + SCENE_PROJECTION_OFFSET, sizeof(matrix));
	}

	alignas(16) int32_t fixedPoint[4] = {};
	reinterpret_cast<ProjectToFixedFn>(appBaseAddr + PROJECT_TO_FIXED_OFFSET)(fixedPoint, matrix, point, 1);
	if ((fixedPoint[2] >> 4) < 0) {
		return false;
	}
	frameX = static_cast<float>(fixedPoint[0]) / 16.0f - 0x800;
	frameY = static_cast<float>(fixedPoint[1]) / 16.0f - 0x800;
	return true;
}

// 0x800 is the centre of the HUD frame, which is as wide as the frame * 1.3 in widescreen (IsOutsideHudFrame_sub_14032E790).
static void FrameToScreen(int player, const HudFrameInfo& frame, float frameX, float frameY, float screenWidth, float screenHeight,
	float& x, float& y) {
	const float visibleWidth = static_cast<float>(frame.frameWidth) * (frame.widescreen ? HUD_WIDESCREEN_WIDTH_FACTOR : 1.0f);
	x = screenWidth * 0.5f + (frameX + s_lockOnDebug.frameOffsetX) * (screenWidth / visibleWidth) * s_lockOnDebug.frameScaleX;
	y = screenHeight * 0.5f + (frameY + s_lockOnDebug.frameOffsetY) * (screenHeight / static_cast<float>(frame.frameHeight)) * s_lockOnDebug.frameScaleY;
	if (SplitscreenActive()) {
		CrimsonSplitscreen::MapPoint(player, screenWidth, screenHeight, x, y);
	}
}

LockOnHudDebug& HUD_LockOnDebug() {
	return s_lockOnDebug;
}

bool HUD_LockOnScreenPoint(int player, const float world[3], float screenWidth, float screenHeight, float& x, float& y,
	byte8** anchorActor) {
	const HudFrameInfo frame = ReadHudFrameInfo(screenWidth, screenHeight);
	if (anchorActor) {
		*anchorActor = nullptr;
	}
	if (!frame.valid || player < 0 || player >= PLAYER_COUNT) {
		return false;
	}
	LockOnHudDebug& lockOnDebug = s_lockOnDebug;

	// Frame units from the frame centre (x right, y down), the space IsOutsideHudFrame_sub_14032E790 tests against.
	float frameX = 0.0f;
	float frameY = 0.0f;

	// Every seat anchors on its own reticle capture, secondary seats of a shared view get theirs from PrepareExtraReticles.
	const bool sharedSeat = player > 0 && player < HUD_SeatCount();
	if (!lockOnDebug.targetOnScreen[player]) {
		return false;
	}

	// The vanilla reticle's own projected position: element x and the element y divided back by the 12/7 the cursor
	// bakes into it (see CUIDLockOnCursor_ProjectMarker_sub_140296BA0), as this player's reticle update left them.
	// One source only: the caller keeps the last position when this fails, so the ring never jumps between two anchors.
	if (lockOnDebug.anchorOnReticle) {
		if (!lockOnDebug.cursor) {
			return false;
		}
		const LockOnReticleCapture& reticle = s_lockOnReticle[player];
		if (!reticle.target || !std::isfinite(reticle.elementX) || !std::isfinite(reticle.elementY)) {
			return false;
		}
		frameX = reticle.elementX;
		frameY = -reticle.elementY / LOCKON_ELEMENT_Y_SCALE;
		if (anchorActor) {
			*anchorActor = reinterpret_cast<byte8*>(reticle.target); // CUIDLockOnCursor::target, the enemy it projected
		}
	} else {
		if (!world || !std::isfinite(world[0]) || !std::isfinite(world[1]) || !std::isfinite(world[2])) {
			return false;
		}
		alignas(16) float point[4] = { world[0], world[1], world[2], 1.0f };
		if (sharedSeat) {
			// One cursor, one vanilla reticle, so a secondary seat's ring follows its own entry through the cursor's own
			// projection, gated by the same display setting as player 1's.
			if (!*reinterpret_cast<const uint8_t*>(appBaseAddr + LOCKON_DISPLAY_OFFSET)) {
				return false;
			}
			alignas(16) uint8_t element[MARKER_ELEMENT_SIZE];
			if (!ProjectLockOnElement(HudObject(LOCKON_CURSOR_SLOT), point, element)) {
				return false;
			}
			const float* projected = reinterpret_cast<const float*>(element + 0x10);
			frameX = projected[0];
			frameY = -projected[1] / LOCKON_ELEMENT_Y_SCALE;
		} else {
			if (!ProjectWorldToFrame(player, world, frameX, frameY)) {
				return false;
			}
		}
	}

	FrameToScreen(player, frame, frameX, frameY, screenWidth, screenHeight, x, y);
	if (player >= 0 && player < PLAYER_COUNT) {
		lockOnDebug.projectedX[player] = x;
		lockOnDebug.projectedY[player] = y;
	}
	const float pixelScale = (screenHeight / 1080.0f) * CrimsonSplitscreen::ViewScale(player);
	x += lockOnDebug.crimsonX * pixelScale;
	y += lockOnDebug.crimsonY * pixelScale;
	return true;
}

bool HUD_LockOnProjectWorld(int player, const float world[3], float screenWidth, float screenHeight, float& x, float& y) {
	const HudFrameInfo frame = ReadHudFrameInfo(screenWidth, screenHeight);
	if (!frame.valid || player < 0 || player >= PLAYER_COUNT) {
		return false;
	}
	float frameX = 0.0f;
	float frameY = 0.0f;
	if (!ProjectWorldToFrame(player, world, frameX, frameY)) {
		return false;
	}
	FrameToScreen(player, frame, frameX, frameY, screenWidth, screenHeight, x, y);
	const float pixelScale = (screenHeight / 1080.0f) * CrimsonSplitscreen::ViewScale(player);
	x += s_lockOnDebug.crimsonX * pixelScale;
	y += s_lockOnDebug.crimsonY * pixelScale;
	return true;
}

// "Lock-On HUD" debug window: the original lock-on cursor (reticle + Artemis markers) next to the Crimson rings.
void HUD_LockOnWindow(bool* open) {
	ImGui::SetNextWindowSize(ImVec2(460, 0), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Lock-On HUD", open)) {
		ImGui::End();
		return;
	}
	LockOnHudDebug& d = s_lockOnDebug;
	const LockOnHudDebug defaults;

	ImGui::TextWrapped("Both are placed from the same projected point. Vanilla: the original reticle and Artemis markers, moved in HUD "
		"units. Crimson: every ring, moved in pixels at 1080p (scales with the resolution). y grows downward. With one-screen "
		"multiplayer the extra seats draw their own reticle models from their own lock, and their Crimson rings anchor on "
		"those reticles like player 1's.");
	ImGui::Checkbox("Show vanilla reticle with the Crimson lock-on", &d.showVanillaReticle);
	ImGui::SameLine();
	ImGui::Checkbox("Projected point", &d.showProjectedPoint);
	ImGui::SliderInt("Player", &d.player, 0, PLAYER_COUNT - 1);

	ImGui::Separator();
	ImGui::TextUnformatted("Vanilla (HUD units)");
	ImGui::DragFloat("vanilla x", &d.vanillaX, 0.1f, -400.0f, 400.0f, "%.1f");
	ImGui::DragFloat("vanilla y", &d.vanillaY, 0.1f, -400.0f, 400.0f, "%.1f");
	ImGui::Separator();
	ImGui::TextUnformatted("Crimson (pixels at 1080p)");
	ImGui::DragFloat("crimson x", &d.crimsonX, 0.1f, -400.0f, 400.0f, "%.1f");
	ImGui::DragFloat("crimson y", &d.crimsonY, 0.1f, -400.0f, 400.0f, "%.1f");

	ImGui::Separator();
	ImGui::TextUnformatted("Anchor mapping (frame units, y down)");
	ImGui::Checkbox("Anchor on the vanilla reticle position", &d.anchorOnReticle);
	ImGui::DragFloat("anchor smoothing (per sec, 0 = off)", &d.anchorSmoothing, 0.1f, 0.0f, 60.0f, "%.1f");
	ImGui::DragFloat("frame scale x", &d.frameScaleX, 0.002f, 0.1f, 3.0f, "%.3f");
	ImGui::DragFloat("frame scale y", &d.frameScaleY, 0.002f, 0.1f, 3.0f, "%.3f");
	ImGui::DragFloat("frame offset x", &d.frameOffsetX, 0.1f, -300.0f, 300.0f, "%.1f");
	ImGui::DragFloat("frame offset y", &d.frameOffsetY, 0.1f, -300.0f, 300.0f, "%.1f");

	ImGui::Separator();
	ImGui::TextUnformatted("Crimson ring window");
	ImGui::Checkbox("Centre vertically (0.5 instead of 0.47)", &d.centerRingsVertically);
	ImGui::SameLine();
	ImGui::Checkbox("Ring box", &d.showRingBox);
	ImGui::DragFloat("ring window size (px at 1080p, 0 = default)", &d.ringWindowOverride, 0.5f, 0.0f, 2000.0f, "%.1f");

	ImGui::Separator();
	ImGui::TextUnformatted("Crimson ring effect");
	ImGui::Checkbox("Main ring uses the Effekseer effect", &d.ringEffect);
	ImGui::Checkbox("Cut the effect with the code pie mask", &d.ringEffectCodePie);
	ImGui::Checkbox("Colour through the effect's custom data (off: tint in code)", &d.ringEffectCustomDataColor);
	ImGui::DragFloat("effect scale (px per unit)", &d.ringEffectScale, 0.5f, 1.0f, 512.0f, "%.1f");
	ImGui::DragFloat("effect draw scale", &d.ringEffectDrawScale, 0.005f, 0.1f, 4.0f, "%.3f");
	ImGui::Checkbox("Lint only below 100%", &d.lintOnlyBelowFull);
	ImGui::DragFloat("lint radius", &d.lintRadius, 0.001f, 0.5f, 1.0f, "%.3f");
	ImGui::DragFloat("main lint whiteness", &d.mainLintWhiteness, 0.005f, 0.0f, 1.0f, "%.3f");
	ImGui::DragFloat("displacement lint whiteness", &d.displacementLintWhiteness, 0.005f, 0.0f, 1.0f, "%.3f");
	ImGui::DragFloat("stun lint whiteness", &d.stunLintWhiteness, 0.005f, 0.0f, 1.0f, "%.3f");
	ImGui::DragFloat("shield lint whiteness", &d.shieldLintWhiteness, 0.005f, 0.0f, 1.0f, "%.3f");
	ImGui::DragFloat("effect offset x (px)", &d.ringEffectOffsetX, 0.5f, -256.0f, 256.0f, "%.1f");
	ImGui::DragFloat("effect offset y (px, up)", &d.ringEffectOffsetY, 0.5f, -256.0f, 256.0f, "%.1f");
	ImGui::Checkbox("Main ring foreground sprite", &d.ringForeground);
	ImGui::DragFloat("Dante foreground scale", &d.ringForegroundScale[0], 0.005f, 0.1f, 4.0f, "%.3f");
	ImGui::DragFloat2("Dante foreground x / y", d.ringForegroundOffset[0], 0.001f, -1.0f, 1.0f, "%.3f");
	ImGui::DragFloat("Vergil foreground scale", &d.ringForegroundScale[1], 0.005f, 0.1f, 4.0f, "%.3f");
	ImGui::DragFloat2("Vergil foreground x / y", d.ringForegroundOffset[1], 0.001f, -1.0f, 1.0f, "%.3f");
	ImGui::Checkbox("Displacement ring uses the Effekseer effect", &d.displacementRingEffect);
	ImGui::DragFloat("displacement effect scale (px per unit)", &d.displacementRingEffectScale, 0.5f, 1.0f, 512.0f, "%.1f");
	ImGui::DragFloat("displacement effect draw scale", &d.displacementRingEffectDrawScale, 0.005f, 0.1f, 4.0f, "%.3f");
	ImGui::Checkbox("Stun ring uses the Effekseer effect", &d.stunRingEffect);
	ImGui::DragFloat("stun effect scale (px per unit)", &d.stunRingEffectScale, 0.5f, 1.0f, 512.0f, "%.1f");
	ImGui::DragFloat("stun effect draw scale", &d.stunRingEffectDrawScale, 0.005f, 0.1f, 4.0f, "%.3f");
	ImGui::Checkbox("Shield ring uses the Effekseer effect", &d.shieldRingEffect);
	ImGui::DragFloat("shield effect scale (px per unit)", &d.shieldRingEffectScale, 0.5f, 1.0f, 512.0f, "%.1f");
	ImGui::DragFloat("shield effect draw scale", &d.shieldRingEffectDrawScale, 0.005f, 0.1f, 4.0f, "%.3f");

	if (ImGui::Button("Reset")) {
		d.vanillaX = defaults.vanillaX;
		d.vanillaY = defaults.vanillaY;
		d.crimsonX = defaults.crimsonX;
		d.crimsonY = defaults.crimsonY;
		d.ringWindowOverride = defaults.ringWindowOverride;
		d.centerRingsVertically = defaults.centerRingsVertically;
		d.ringEffect = defaults.ringEffect;
		d.ringEffectCodePie = defaults.ringEffectCodePie;
		d.ringEffectCustomDataColor = defaults.ringEffectCustomDataColor;
		d.ringEffectScale = defaults.ringEffectScale;
		d.ringEffectDrawScale = defaults.ringEffectDrawScale;
		d.lintOnlyBelowFull = defaults.lintOnlyBelowFull;
		d.lintRadius = defaults.lintRadius;
		d.mainLintWhiteness = defaults.mainLintWhiteness;
		d.displacementLintWhiteness = defaults.displacementLintWhiteness;
		d.stunLintWhiteness = defaults.stunLintWhiteness;
		d.shieldLintWhiteness = defaults.shieldLintWhiteness;
		d.ringEffectOffsetX = defaults.ringEffectOffsetX;
		d.ringEffectOffsetY = defaults.ringEffectOffsetY;
		d.ringForeground = defaults.ringForeground;
		std::memcpy(d.ringForegroundScale, defaults.ringForegroundScale, sizeof(d.ringForegroundScale));
		std::memcpy(d.ringForegroundOffset, defaults.ringForegroundOffset, sizeof(d.ringForegroundOffset));
		d.displacementRingEffect = defaults.displacementRingEffect;
		d.displacementRingEffectScale = defaults.displacementRingEffectScale;
		d.displacementRingEffectDrawScale = defaults.displacementRingEffectDrawScale;
		d.stunRingEffect = defaults.stunRingEffect;
		d.stunRingEffectScale = defaults.stunRingEffectScale;
		d.stunRingEffectDrawScale = defaults.stunRingEffectDrawScale;
		d.shieldRingEffect = defaults.shieldRingEffect;
		d.shieldRingEffectScale = defaults.shieldRingEffectScale;
		d.shieldRingEffectDrawScale = defaults.shieldRingEffectDrawScale;
		d.anchorOnReticle = defaults.anchorOnReticle;
		d.anchorSmoothing = defaults.anchorSmoothing;
		d.frameScaleX = defaults.frameScaleX;
		d.frameScaleY = defaults.frameScaleY;
		d.frameOffsetX = defaults.frameOffsetX;
		d.frameOffsetY = defaults.frameOffsetY;
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy as code")) {
		char text[384];
		snprintf(text, sizeof(text), "// vanilla (HUD units) %.1ff, %.1ff; crimson (px at 1080p) %.1ff, %.1ff; ring window %.1ff; vertical centre %s; "
			"anchor reticle %s; frame scale %.3ff, %.3ff; frame offset %.1ff, %.1ff\n",
			d.vanillaX, d.vanillaY, d.crimsonX, d.crimsonY, d.ringWindowOverride, d.centerRingsVertically ? "on" : "off",
			d.anchorOnReticle ? "on" : "off", d.frameScaleX, d.frameScaleY, d.frameOffsetX, d.frameOffsetY);
		ImGui::SetClipboardText(text);
	}

	ImGui::Separator();
	ImGui::TextUnformatted("Readout");
	const SimpleVec3& crimsonPos = crimsonPlayer[d.player].lockedEnemyScreenPosition;
	ImGui::Text("Projected point (screen px): %.1f, %.1f", d.projectedX[d.player], d.projectedY[d.player]);
	ImGui::Text("Crimson ring centre (screen px): %.1f, %.1f", crimsonPos.x, crimsonPos.y);
	if (d.ringValid[d.player]) {
		ImGui::Text("Ring window requested: %.1f x %.1f", d.ringWindowRequested[d.player][0], d.ringWindowRequested[d.player][1]);
		ImGui::Text("Ring window actual:    %.1f x %.1f", d.ringWindowActual[d.player][0], d.ringWindowActual[d.player][1]);
		ImGui::Text("Ring window at:        %.1f, %.1f", d.ringWindowPos[d.player][0], d.ringWindowPos[d.player][1]);
		ImGui::Text("Ring texture:          %.1f x %.1f", d.ringTexture[d.player][0], d.ringTexture[d.player][1]);
		ImGui::Text("Ring texture centre:   %.1f, %.1f", d.ringCentre[d.player][0], d.ringCentre[d.player][1]);
	} else {
		ImGui::TextUnformatted("Crimson ring not drawn yet.");
	}
	if (d.cursor) {
		__try {
			const float* element = reinterpret_cast<const float*>(d.cursor + LOCKON_RETICLE_ELEMENT_POS);
			const float* matrix = reinterpret_cast<const float*>(d.cursor + LOCKON_RETICLE_MATRIX);
			ImGui::Text("Vanilla reticle element (HUD units): %.1f, %.1f", element[0], element[1]);
			ImGui::Text("Vanilla reticle matrix (HUD units): %.1f, %.1f", matrix[MATRIX_TRANSLATION / sizeof(float)], matrix[MATRIX_TRANSLATION / sizeof(float) + 1]);
		} __except (EXCEPTION_EXECUTE_HANDLER) {
			ImGui::TextUnformatted("Vanilla cursor not readable.");
		}
	} else {
		ImGui::TextUnformatted("Vanilla cursor not created yet.");
	}

	if (d.showProjectedPoint && (d.projectedX[d.player] != 0.0f || d.projectedY[d.player] != 0.0f)) {
		ImDrawList* draw = ImGui::GetForegroundDrawList();
		const ImVec2 centre(d.projectedX[d.player], d.projectedY[d.player]);
		const ImU32 colour = IM_COL32(255, 255, 0, 255);
		draw->AddLine(ImVec2(centre.x - 12.0f, centre.y), ImVec2(centre.x + 12.0f, centre.y), colour);
		draw->AddLine(ImVec2(centre.x, centre.y - 12.0f), ImVec2(centre.x, centre.y + 12.0f), colour);
	}
	if (d.showRingBox && d.ringValid[d.player]) {
		ImDrawList* draw = ImGui::GetForegroundDrawList();
		const ImVec2 lowLeft(d.ringWindowPos[d.player][0], d.ringWindowPos[d.player][1]);
		const ImVec2 upRight(lowLeft.x + d.ringWindowActual[d.player][0], lowLeft.y + d.ringWindowActual[d.player][1]);
		draw->AddRect(lowLeft, upRight, IM_COL32(0, 190, 255, 255));
		const ImVec2 centre(d.ringCentre[d.player][0], d.ringCentre[d.player][1]);
		const ImU32 colour = IM_COL32(0, 255, 140, 255);
		draw->AddLine(ImVec2(centre.x - 20.0f, centre.y), ImVec2(centre.x + 20.0f, centre.y), colour);
		draw->AddLine(ImVec2(centre.x, centre.y - 20.0f), ImVec2(centre.x, centre.y + 20.0f), colour);
	}
	ImGui::End();
}

// Seat version of the addon transform, in screen pixels: P' = S * (P - corner) + corner + move + nudge, the pixel
// counterpart of SeatGroup (same corner, move and nudge, converted with the calibrated pixels per HUD unit).
static bool SeatAddonTransform(int seat, float screenWidth, float screenHeight, float& posScale, float& sizeScale, float& offsetX, float& offsetY) {
	if (seat >= HUD_SeatCount()) {
		return false;
	}
	const HudCalibration& c = s_hudCalibration;
	const HudFrameInfo frame = ReadHudFrameInfo(screenWidth, screenHeight);
	const SeatPlacement p = ComputeSeatPlacement(seat, frame);
	const HudGeneral& g = s_seatGeneral[seat];
	const float unit = screenHeight / HUD_HEIGHT;
	const float kx = frame.unitX * c.unitX * unit;
	const float ky = frame.unitY * c.unitY * unit;
	const float pivotPxX = screenWidth * 0.5f + c.pivotX * unit;
	const float pivotPxY = screenHeight * 0.5f + c.pivotY * unit;
	const float cornerPxX = pivotPxX + p.cornerX * kx;
	const float cornerPxY = pivotPxY - p.cornerY * ky;

	posScale  = g.scale;
	sizeScale = g.scale;
	offsetX   = (1.0f - g.scale) * cornerPxX + p.moveX * kx + g.offsetX * unit;
	offsetY   = (1.0f - g.scale) * cornerPxY - p.moveY * ky + g.offsetY * unit;
	return true;
}

// The classic switch setting only applies to single player, multiplayer keeps the wheel on.
bool HUD_WeaponWheelEnabled() {
	return activeConfig.Actor.enable && (!activeCrimsonConfig.WeaponWheel.hide || activeConfig.Actor.playerCount > 1);
}

// Bottom weapon HUD stays visible. Classic switch UI (Vanilla Mode, or CCS with the wheel off) follows Wheel Always Show, otherwise Always Show Main HUD.
static bool ClassicWeaponHUDAlwaysShow() {
	if (!HUD_WeaponWheelEnabled()) {
		const uint8 state = activeCrimsonConfig.WeaponWheel.alwaysShow;
		return state == HUDELEMENTSHOWSTATE::ALWAYS ||
			(state == HUDELEMENTSHOWSTATE::ONLY_IN_MP && activeConfig.Actor.playerCount > 1);
	}
	return activeCrimsonConfig.HudOptions.forceVisibleHUD;
}

// Per tick from CrimsonOnTick, only rewrites the patch when the state changes.
void HUD_SyncWeaponHUDVisibility() {
	static int8 s_lastState = -1;
	const int8 state = ClassicWeaponHUDAlwaysShow() ? 1 : 0;
	if (state == s_lastState) {
		return;
	}
	s_lastState = state;
	ToggleForceVisibleWeaponHUD(state == 1);
}

bool HUD_WheelPlacement(int player, bool melee, bool force1P, float screenWidth, float screenHeight, float& x, float& y, float& size) {
	if (player < 0 || player >= SEAT_MAX || !activeConfig.Actor.enable || screenWidth <= 0.0f || screenHeight <= 0.0f) {
		return false;
	}
	const int count = (activeConfig.Actor.playerCount > PLAYER_COUNT) ? PLAYER_COUNT : activeConfig.Actor.playerCount;

	// Same view layout as CrimsonSplitscreen::ViewRect, without its settle delay so the wheels do not jump meanwhile.
	if (CrimsonSplitscreen::Enabled()) {
		if (player >= count) {
			return false;
		}
		float minX, minY, maxX, maxY;
		if (count == 2) {
			minX = static_cast<float>(player) * screenWidth * 0.5f;
			minY = 0.0f;
			maxY = screenHeight;
		} else {
			minX = static_cast<float>(player & 1) * screenWidth * 0.5f;
			minY = static_cast<float>(player >> 1) * screenHeight * 0.5f;
			maxY = minY + screenHeight * 0.5f;
		}
		maxX = minX + screenWidth * 0.5f;
		size = s_splitWheelScale * (maxY - minY);
		x    = melee ? maxX - size : minX;
		y    = maxY - size;
		return true;
	}

	if (count >= 2 || (force1P && player == 0)) {
		const WheelSeat& seat = s_wheelSeats[player];
		const float inset = HUD_EdgeInset(screenWidth, screenHeight);
		size = s_seatWheelScale * screenHeight;
		x    = inset + (melee ? seat.meleeX : seat.rangedX) * (screenWidth - 2.0f * inset);
		y    = (melee ? seat.meleeY : seat.rangedY) * screenHeight;
		return true;
	}
	return false;
}

void HUD_SplitWheelControls() {
	ImGui::DragFloat("weapon wheel size", &s_splitWheelScale, 0.002f, 0.05f, 0.8f, "%.3f of view height");
	ImGui::SameLine();
	if (ImGui::Button("Reset##splitWheel")) {
		s_splitWheelScale = HUD_WHEEL_SPLIT_SCALE;
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy##splitWheel")) {
		char text[96];
		snprintf(text, sizeof(text), "constexpr float HUD_WHEEL_SPLIT_SCALE = %.3ff;\n", s_splitWheelScale);
		ImGui::SetClipboardText(text);
	}
}

float HUD_VanillaInset(float screenWidth, float screenHeight) {
	if (!CrimsonUltrawide::Active() || CrimsonSplitscreen::ViewCount() >= 2 || screenWidth <= 0.0f) {
		return 0.0f;
	}
	return 0.5f * screenWidth * (1.0f - 1.0f / CrimsonUltrawide::Multiplier());
}

float HUD_EdgeInset(float screenWidth, float screenHeight) {
	return (activeCrimsonConfig.HudOptions.hudAnchoring == HUDANCHORING::CENTERED_16_9)
		? HUD_VanillaInset(screenWidth, screenHeight)
		: 0.0f;
}

bool HUD_RedOrbCrimsonPlacement(float& scale, float& offsetXPx, float& offsetYPx, float screenHeight) {
	const float unit = screenHeight / HUD_HEIGHT;
	scale     = s_redOrbCrimson.scale;
	offsetXPx = s_redOrbCrimson.offsetX * unit - HUD_EdgeInset(g_uiSize.x, screenHeight);
	offsetYPx = s_redOrbCrimson.offsetY * unit;
	return true;
}

// Both red orb counters of the "Red Orb Counter" debug section: vanilla (cockpit group, single player and shared /
// single player camera) and Crimson (ImGui counter, every mode; in splitscreen it also stands in for the vanilla one).
void HUD_RedOrbControls() {
	if (!ImGui::CollapsingHeader("Red Orb Counter (one for all players)")) {
		return;
	}
	ImGui::TextWrapped("Vanilla: the game's counter, in single player and on the shared / single player camera (hidden in splitscreen, "
		"where the Crimson counter with the vanilla orb stands in for it). Crimson: the overlay counter. Scale, x and y as in the "
		"general controls (HUD units, y downward).");
	ImGui::PushID("redOrbVanilla");
	ImGui::Text("Vanilla");
	HUD_GeneralControls(s_redOrbVanilla, HUD_RED_ORB_VANILLA, HUD_PRESETS_RED_ORB, std::size(HUD_PRESETS_RED_ORB));
	ImGui::PopID();
	ImGui::PushID("redOrbCrimson");
	ImGui::Text("Crimson");
	HUD_GeneralControls(s_redOrbCrimson, HUD_RED_ORB_CRIMSON, HUD_PRESETS_RED_ORB, std::size(HUD_PRESETS_RED_ORB));
	ImGui::PopID();
	if (ImGui::Button("Copy red orb counters as code")) {
		char text[256];
		snprintf(text, sizeof(text),
			"constexpr HudGeneral HUD_RED_ORB_VANILLA = { %.3ff, %.1ff, %.1ff };\nconstexpr HudGeneral HUD_RED_ORB_CRIMSON = { %.3ff, %.1ff, %.1ff };\n",
			s_redOrbVanilla.scale, s_redOrbVanilla.offsetX, s_redOrbVanilla.offsetY, s_redOrbCrimson.scale, s_redOrbCrimson.offsetX,
			s_redOrbCrimson.offsetY);
		ImGui::SetClipboardText(text);
	}
}

bool HUD_StyleMeterTransform(int view, float screenWidth, float screenHeight, float& posScale, float& sizeScale, float& offsetX, float& offsetY) {
	if (screenWidth <= 0.0f || screenHeight <= 0.0f) {
		return false;
	}
	const HudGeneral* g = &s_styleMeterSingle;
	float areaRight = screenWidth;
	float areaTop = 0.0f;
	float originX = 0.0f;
	float originY = 0.0f;
	float viewScale = 1.0f;

	if (SplitscreenActive()) {
		const int count = CrimsonSplitscreen::ViewCount();
		float minX, minY, maxX, maxY;
		if (view < 0 || view >= count || !CrimsonSplitscreen::ViewRect(view, screenWidth, screenHeight, minX, minY, maxX, maxY)) {
			return false;
		}
		g = (count == 2) ? &s_styleMeterHalves[view] : &s_styleMeterQuads[view];
		areaRight = maxX;
		areaTop = minY;
		// Frame pixels -> the view (crop for halves, 0.5 for downscaled quadrants), as the cockpit addons do.
		float unitPointX = 1.0f, unitPointY = 1.0f;
		CrimsonSplitscreen::MapPoint(view, screenWidth, screenHeight, originX, originY);
		CrimsonSplitscreen::MapPoint(view, screenWidth, screenHeight, unitPointX, unitPointY);
		viewScale = unitPointX - originX;
	} else if (view >= 0) {
		if (view >= HUD_SeatCount()) {
			return false;
		}
		g = &s_styleMeterSeats[view];
	}
	if (!SplitscreenActive()) {
		const float inset = HUD_EdgeInset(screenWidth, screenHeight);
		areaRight -= inset;
		originX -= inset;
	}

	// P' = S * (P_view - A) + A + G * unit with P_view = viewScale * P + origin and A the top-right corner of the area.
	const float unit = screenHeight / HUD_HEIGHT * viewScale;
	posScale  = g->scale * viewScale;
	sizeScale = g->scale * viewScale;
	offsetX   = g->scale * (originX - areaRight) + areaRight + g->offsetX * unit;
	offsetY   = g->scale * (originY - areaTop) + areaTop + g->offsetY * unit;
	return true;
}

void HUD_StyleMeterControls(int kind) {
	if (!ImGui::CollapsingHeader("Crimson style meter (one per player)")) {
		return;
	}
	ImGui::TextWrapped("The rank meter and the Stylish PTS counter move as one, scaled about the top-right corner of their screen (or "
		"splitscreen view), x / y in HUD units (y downward). Not anchored to the cockpit.");

	HudGeneral* entries = &s_styleMeterSingle;
	const HudGeneral* defaults = &HUD_STYLE_METER_SINGLE;
	int count = 1;
	const char* codeName = "HUD_STYLE_METER_SINGLE";
	switch (kind) {
	case HUD_STYLE_SEATS:
		entries = s_styleMeterSeats; defaults = HUD_STYLE_METER_SEATS; count = SEAT_MAX; codeName = "HUD_STYLE_METER_SEATS[SEAT_MAX]";
		break;
	case HUD_STYLE_HALVES:
		entries = s_styleMeterHalves; defaults = HUD_STYLE_METER_HALVES; count = 2; codeName = "HUD_STYLE_METER_HALVES[2]";
		break;
	case HUD_STYLE_QUADS:
		entries = s_styleMeterQuads; defaults = HUD_STYLE_METER_QUADS; count = SEAT_MAX; codeName = "HUD_STYLE_METER_QUADS[SEAT_MAX]";
		break;
	}

	for (int i = 0; i < count; ++i) {
		ImGui::PushID(2000 + kind * 10 + i);
		if (count > 1) {
			ImGui::Text("%dP", i + 1);
		}
		HUD_GeneralControls(entries[i], defaults[i], HUD_PRESETS_STYLE_METER, std::size(HUD_PRESETS_STYLE_METER));
		ImGui::PopID();
	}

	if (ImGui::Button("Copy style meters as code")) {
		char text[512];
		int n = snprintf(text, sizeof(text), "constexpr HudGeneral %s = {\n", codeName);
		for (int i = 0; i < count && n > 0 && n < static_cast<int>(sizeof(text)); ++i) {
			n += snprintf(text + n, sizeof(text) - n, "\t{ %.3ff, %.1ff, %.1ff },\n", entries[i].scale, entries[i].offsetX, entries[i].offsetY);
		}
		if (n > 0 && n < static_cast<int>(sizeof(text)) - 4) {
			snprintf(text + n, sizeof(text) - n, "};\n");
		}
		ImGui::SetClipboardText(text);
	}
}

void HUD_VanillaStyleMeterControls(int kind) {
	if (!ImGui::CollapsingHeader("Vanilla style meter (per view / player)")) {
		return;
	}
	ImGui::TextWrapped("The game's own style meter, drawn at the right edge of the frame. x / y shift it (models and bar) in HUD units "
		"(negative x moves it left, y grows downward), scale scales it. One copy per view or player, each showing its own player. "
		"Only visible while the Crimson rank meter is off.");
	VanillaStyleShift* shifts = s_vanillaStyleSeats;
	const VanillaStyleShift* defaults = HUD_VANILLA_STYLE_SEATS;
	int count = SEAT_MAX;
	const char* codeName = "HUD_VANILLA_STYLE_SEATS[SEAT_MAX]";
	if (kind == HUD_STYLE_HALVES) {
		shifts = s_vanillaStyleHalves; defaults = HUD_VANILLA_STYLE_HALVES; count = 2; codeName = "HUD_VANILLA_STYLE_HALVES[2]";
	} else if (kind == HUD_STYLE_QUADS) {
		shifts = s_vanillaStyleQuads; defaults = HUD_VANILLA_STYLE_QUADS; codeName = "HUD_VANILLA_STYLE_QUADS[SEAT_MAX]";
	}
	for (int i = 0; i < count; ++i) {
		ImGui::PushID(3000 + kind * 10 + i);
		ImGui::Text("%dP", i + 1);
		ImGui::DragFloat("x", &shifts[i].x, 0.5f, -800.0f, 800.0f, "%.1f");
		ImGui::DragFloat("y", &shifts[i].y, 0.5f, -800.0f, 800.0f, "%.1f");
		ImGui::DragFloat("scale", &shifts[i].scale, 0.005f, 0.1f, 3.0f, "%.3f");
		ImGui::DragFloat("charge bar x", &shifts[i].barX, 0.5f, -800.0f, 800.0f, "%.1f");
		ImGui::DragFloat("charge bar y", &shifts[i].barY, 0.5f, -800.0f, 800.0f, "%.1f");
		ImGui::PopID();
	}
	if (kind == HUD_STYLE_SEATS) {
		ImGui::Checkbox("Draw one for every player", &s_vanillaStyleAllSeats);
		ImGui::TextWrapped("Off: a single vanilla meter at the 1P position.");
	}
	ImGui::Checkbox("Play rank animation while moved / scaled", &s_vanillaStyleAnimate);
	if (ImGui::Button("Reset vanilla style meters")) {
		for (int i = 0; i < count; ++i) {
			shifts[i] = defaults[i];
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy vanilla style meters as code")) {
		char text[768];
		int n = snprintf(text, sizeof(text), "constexpr VanillaStyleShift %s = {", codeName);
		for (int i = 0; i < count && n > 0 && n < static_cast<int>(sizeof(text)); ++i) {
			n += snprintf(text + n, sizeof(text) - n, " { %.1ff, %.1ff, %.3ff, %.1ff, %.1ff },", shifts[i].x, shifts[i].y, shifts[i].scale,
				shifts[i].barX, shifts[i].barY);
		}
		if (n > 0 && n < static_cast<int>(sizeof(text)) - 4) {
			snprintf(text + n, sizeof(text) - n, " };\n");
		}
		ImGui::SetClipboardText(text);
	}
}

bool HUD_AddonTransform(int view, float screenWidth, float screenHeight, float& posScale, float& sizeScale, float& offsetX, float& offsetY) {
	if (screenWidth <= 0.0f || screenHeight <= 0.0f) {
		return false;
	}
	if (view >= 0 && !SplitscreenActive()) {
		return SeatAddonTransform(view, screenWidth, screenHeight, posScale, sizeScale, offsetX, offsetY);
	}
	const float edgePx = VanillaEdgeShiftPx(screenWidth, screenHeight);
	HudSplitLayout layout;
	if (view < 0 ? (SplitscreenActive() || !s_singleHudSyncAddons || !SinglePlayerHudTouched())
	             : (!CrimsonSplitscreen::HudLayoutInUse(layout) || view >= CrimsonSplitscreen::ViewCount())) {
		if (view < 0 && edgePx > 0.0f && !SplitscreenActive()) {
			posScale = sizeScale = 1.0f;
			offsetX = -edgePx;
			offsetY = 0.0f;
			return true;
		}
		return false;
	}

	const HudCalibration& c = s_hudCalibration;
	const float unit = screenHeight / HUD_HEIGHT;
	const float pivotPxX = screenWidth * 0.5f + c.pivotX * unit;
	const float pivotPxY = screenHeight * 0.5f + c.pivotY * unit;

	// The layout base (identity in single player), then the general adjustment, on the frame in pixels:
	// P' = S * (basePos * P + (1 - basePos) * pivot + baseOffset) + (1 - S) * pivot + G * unit.
	// The matching matrix transform is ComposeTopLeftGroup; the base offset is in matrix units (y up).
	const HudFrameInfo frame = ReadHudFrameInfo(screenWidth, screenHeight);
	const HudGroupTuning& base = (view < 0) ? HUD_GROUP_IDENTITY : layout.topLeft;
	const HudGeneral& g = (view < 0) ? SinglePlayerGeneral() : layout.general;
	const float baseOffsetPxX = base.offsetX * frame.unitX * c.unitX * unit;
	const float baseOffsetPxY = -base.offsetY * frame.unitY * c.unitY * unit;
	const float framePosScale = g.scale * base.posScale;
	const float frameSizeScale = g.scale * base.sizeScale;
	const float frameOffsetX = (1.0f - framePosScale) * pivotPxX + g.scale * baseOffsetPxX + g.offsetX * unit;
	const float frameOffsetY = (1.0f - framePosScale) * pivotPxY + g.scale * baseOffsetPxY + g.offsetY * unit;

	if (view < 0) {
		posScale = framePosScale;
		sizeScale = frameSizeScale;
		offsetX = frameOffsetX - edgePx;
		offsetY = frameOffsetY;
		return true;
	}

	// Frame pixels -> the view (crop for halves, 0.5 for downscaled quadrants).
	float originX = 0.0f, originY = 0.0f, unitPointX = 1.0f, unitPointY = 1.0f;
	CrimsonSplitscreen::MapPoint(view, screenWidth, screenHeight, originX, originY);
	CrimsonSplitscreen::MapPoint(view, screenWidth, screenHeight, unitPointX, unitPointY);
	const float viewScale = unitPointX - originX;

	posScale = viewScale * framePosScale;
	sizeScale = viewScale * frameSizeScale;
	offsetX = viewScale * frameOffsetX + originX;
	offsetY = viewScale * frameOffsetY + originY;
	return true;
}

// Player tag placement for the cockpits that aren't Crimson HUD 2.0, indexed by HUD_STYLE_*: scale and x / y in HUD
// units (y downward) from the tag's original spot, before the addon transform so the tag keeps following its cockpit.
constexpr HudGeneral HUD_PLAYER_TAGS[4] = {
	{ 1.000f, 0.0f, 0.0f },
	{ 1.000f, 0.0f, 0.0f },
	{ 1.000f, 0.0f, 0.0f },
	{ 1.000f, 0.0f, 0.0f },
};
constexpr HudPreset HUD_PRESETS_PLAYER_TAG[] = {
	{ "Default", { 1.000f, 0.0f, 0.0f } },
};
HudGeneral s_playerTags[4] = { HUD_PLAYER_TAGS[0], HUD_PLAYER_TAGS[1], HUD_PLAYER_TAGS[2], HUD_PLAYER_TAGS[3] };

void HUD_PlayerTagControls(int kind) {
	if (kind < 0 || kind >= static_cast<int>(std::size(s_playerTags)) || !ImGui::CollapsingHeader("Player names")) {
		return;
	}
	ImGui::TextWrapped("Moves and scales the player name tags beside the cockpits (x / y in HUD units, y downward); they keep "
		"following their cockpit. Crimson HUD 2.0 places its own in the Crimson HUD 2.0 windows.");
	ImGui::PushID(3000 + kind);
	HUD_GeneralControls(s_playerTags[kind], HUD_PLAYER_TAGS[kind], HUD_PRESETS_PLAYER_TAG, std::size(HUD_PRESETS_PLAYER_TAG));
	ImGui::PopID();
}

bool HUD_PlayerTagAnchor(int player, float screenWidth, float screenHeight, float& x, float& y, float& scale, bool& alignRight) {
	alignRight = false;
	int view = -1;
	int kind = HUD_STYLE_SINGLE;
	if (SplitscreenActive()) {
		if (player >= CrimsonSplitscreen::ViewCount()) {
			return false;
		}
		view = player;
		kind = (CrimsonSplitscreen::ViewCount() > 2) ? HUD_STYLE_QUADS : HUD_STYLE_HALVES;
	} else if (HUD_SeatCount() >= 2) {
		if (player >= HUD_SeatCount()) {
			return false;
		}
		view = player;
		kind = HUD_STYLE_SEATS;
	} else if (player != 0) {
		return false;
	}

	// Right of the cockpit group at its original top-left place, for every seat; the addon transform then moves it together
	// with the group (it scales about the same corner as the group, so the tag keeps its place relative to the cockpit).
	const HudGeneral& tag = s_playerTags[kind];
	const float unit = screenHeight / HUD_HEIGHT;
	const float inset = HUD_VanillaInset(screenWidth, screenHeight);
	const float baseX = inset + (screenWidth - 2.0f * inset) * 0.3272f + tag.offsetX * unit;
	const float baseY = screenHeight * 0.015f + tag.offsetY * unit;
	float posScale = 1.0f, sizeScale = 1.0f, offsetX = 0.0f, offsetY = 0.0f;
	HUD_AddonTransform(view, screenWidth, screenHeight, posScale, sizeScale, offsetX, offsetY);
	x = baseX * posScale + offsetX;
	y = baseY * posScale + offsetY;
	scale = sizeScale * tag.scale;
	return true;
}

// Scale / x / y, preset picker, reset and copy: the same controls in the single player and splitscreen windows.
void HUD_GeneralControls(HudGeneral& general, const HudGeneral& defaults, const HudPreset* presets, size_t presetCount) {
	ImGui::DragFloat("scale", &general.scale, 0.005f, 0.2f, 2.0f, "%.3f");
	ImGui::DragFloat("x", &general.offsetX, 0.5f, -800.0f, 800.0f, "%.1f");
	ImGui::DragFloat("y", &general.offsetY, 0.5f, -800.0f, 800.0f, "%.1f");

	if (ImGui::BeginCombo("Preset", "Apply...")) {
		for (size_t i = 0; i < presetCount; ++i) {
			if (ImGui::Selectable(presets[i].name)) {
				general = presets[i].general;
			}
		}
		ImGui::EndCombo();
	}

	if (ImGui::Button("Reset")) {
		general = defaults;
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy general as code")) {
		char text[128];
		snprintf(text, sizeof(text), "{ \"Name\", { %.3ff, %.1ff, %.1ff } },\n", general.scale, general.offsetX, general.offsetY);
		ImGui::SetClipboardText(text);
	}
}

// Draws the pivot the addons scale around (once per view while splitscreen runs).
void HUD_DrawPivotMarker() {
	if (!s_hudShowPivot) {
		return;
	}
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	const float unit = size.y / HUD_HEIGHT;
	const float pivotX = size.x * 0.5f + s_hudCalibration.pivotX * unit;
	const float pivotY = size.y * 0.5f + s_hudCalibration.pivotY * unit;
	auto* draw = ImGui::GetForegroundDrawList();
	const ImU32 colour = IM_COL32(255, 0, 255, 220);
	auto cross = [draw, colour](float x, float y) {
		draw->AddLine(ImVec2(x - 12.0f, y), ImVec2(x + 12.0f, y), colour, 2.0f);
		draw->AddLine(ImVec2(x, y - 12.0f), ImVec2(x, y + 12.0f), colour, 2.0f);
	};
	const int views = CrimsonSplitscreen::ViewCount();
	if (views < 2) {
		cross(pivotX, pivotY);
		return;
	}
	for (int view = 0; view < views; ++view) {
		float x = pivotX;
		float y = pivotY;
		CrimsonSplitscreen::MapPoint(view, size.x, size.y, x, y);
		cross(x, y);
	}
}

// Shared by the single player and splitscreen windows: one calibration drives both.
void HUD_CalibrationControls() {
	if (!ImGui::CollapsingHeader("Calibration")) {
		return;
	}
	HudCalibration& calibration = s_hudCalibration;
	const HudFrameInfo frame = ReadHudFrameInfo(ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y);
	if (frame.valid) {
		ImGui::Text("Game HUD frame %dx%d%s -> unit %.3f x %.3f", frame.frameWidth, frame.frameHeight,
			frame.widescreen ? " (widescreen x1.3)" : "", frame.unitX, frame.unitY);
	} else {
		ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Game HUD frame not available, unit 1.0 assumed.");
	}
	ImGui::TextWrapped("The unit (pixels per HUD unit) is derived from the game HUD frame; unitX/unitY only trim it (1.0 = as derived). "
		"With scale 1, move x/y: if the addons run ahead of the game HUD raise the trim, if they lag lower it. "
		"With x/y 0, change scale: if the game HUD shrinks faster or slower than the addons change scaleRate (above 1.0 = game HUD "
		"shrinks faster), then if they still slide apart move pivotX/pivotY until they shrink toward the same point "
		"(the marker shows the pivot the addons use).");
	ImGui::DragFloat("unitX", &calibration.unitX, 0.001f, 0.2f, 3.0f, "%.3f");
	ImGui::DragFloat("unitY", &calibration.unitY, 0.001f, 0.2f, 3.0f, "%.3f");
	ImGui::DragFloat("scaleRate", &calibration.scaleRate, 0.001f, 0.2f, 3.0f, "%.3f");
	ImGui::DragFloat("pivotX", &calibration.pivotX, 0.5f, -1200.0f, 1200.0f, "%.1f");
	ImGui::DragFloat("pivotY", &calibration.pivotY, 0.5f, -1200.0f, 1200.0f, "%.1f");
	ImGui::Checkbox("Show pivot marker", &s_hudShowPivot);
	if (ImGui::Button("Reset calibration")) {
		calibration = HUD_CALIBRATION;
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy calibration as code")) {
		char text[192];
		snprintf(text, sizeof(text), "constexpr HudCalibration HUD_CALIBRATION = { %.3ff, %.3ff, %.1ff, %.1ff, %.3ff };\n",
			calibration.unitX, calibration.unitY, calibration.pivotX, calibration.pivotY, calibration.scaleRate);
		ImGui::SetClipboardText(text);
	}
}

void HUD_SinglePlayerWindow(bool* open) {
	ImGui::SetNextWindowSize(ImVec2(440, 0), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Single Player HUD", open)) {
		ImGui::End();
		return;
	}

	if (SplitscreenActive()) {
		ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Splitscreen is running: use the Splitscreen HUD window. These values are ignored.");
	}
	if (SmallerSinglePlayerHud()) {
		ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Interface > HUD Scale is Smaller: its own values are used (Default uses the ones below).");
	}
	ImGui::TextWrapped("General: moves and scales the top-left cockpit group and the style addons as one (x/y in HUD units, %.0f tall, "
		"y grows downward). The calibration is shared with the Splitscreen HUD window.", HUD_HEIGHT);

	ImGui::Checkbox("Sync style icons and names", &s_singleHudSyncAddons);
	HUD_GeneralControls(s_singleHudGeneral, HUD_GENERAL_SINGLE, HUD_PRESETS_SINGLE, std::size(HUD_PRESETS_SINGLE));
	HUD_RedOrbControls();
	HUD_StyleMeterControls(HUD_STYLE_SINGLE);
	HUD_PlayerTagControls(HUD_STYLE_SINGLE);
	HUD_CalibrationControls();
	HUD_DrawPivotMarker();

	ImGui::End();
}

// "Multiplayer HUD (non Splitscreen)" debug window: where every player's cockpit goes on the shared / single player camera.
void HUD_MultiplayerWindow(bool* open) {
	ImGui::SetNextWindowSize(ImVec2(440, 0), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Multiplayer HUD (non Splitscreen)", open)) {
		ImGui::End();
		return;
	}

	const int seats = HUD_SeatCount();
	ImGui::TextWrapped("Every player's cockpit sits in a screen corner (1P top-left, 2P top-right, 3P bottom-left, 4P bottom-right) and "
		"is scaled around that corner; x / y nudge it from there (HUD units, %.0f tall, y grows downward). The player tags and the style "
		"addons follow their cockpit. Splitscreen has its own window; the calibration is shared. %s",
		HUD_HEIGHT, seats >= 2 ? "Running now." : "Not running (needs 2+ players on the shared or single player camera).");

	for (int seat = 0; seat < SEAT_MAX; ++seat) {
		ImGui::PushID(seat);
		ImGui::Separator();
		ImGui::Text("%dP", seat + 1);
		HUD_GeneralControls(s_seatGeneral[seat], HUD_SEAT_GENERAL[seat], HUD_PRESETS_SEAT, std::size(HUD_PRESETS_SEAT));
		ImGui::PopID();
	}

	ImGui::Separator();
	ImGui::TextWrapped("Cockpit group size and screen margins (HUD units). The size only places the far corner of the group: raise the "
		"margins if a cockpit touches the screen edge, change the width if the right cockpits are too far in or out.");
	ImGui::DragFloat("group width", &s_seatBounds.width, 0.5f, 50.0f, 500.0f, "%.1f");
	ImGui::DragFloat("group height", &s_seatBounds.height, 0.5f, 30.0f, 300.0f, "%.1f");
	ImGui::DragFloat("side margin", &s_seatBounds.margin, 0.5f, -300.0f, 300.0f, "%.1f");
	ImGui::DragFloat("top / bottom margin", &s_seatBounds.topMargin, 0.5f, -300.0f, 300.0f, "%.1f");
	if (ImGui::Button("Reset all")) {
		s_seatBounds = HUD_SEAT_BOUNDS;
		for (int seat = 0; seat < SEAT_MAX; ++seat) {
			s_seatGeneral[seat] = HUD_SEAT_GENERAL[seat];
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy all as code")) {
		char text[768];
		int n = snprintf(text, sizeof(text), "constexpr SeatBounds HUD_SEAT_BOUNDS = { %.1ff, %.1ff, %.1ff, %.1ff };\n"
			"constexpr HudGeneral HUD_SEAT_GENERAL[SEAT_MAX] = {\n", s_seatBounds.width, s_seatBounds.height, s_seatBounds.margin, s_seatBounds.topMargin);
		for (int seat = 0; seat < SEAT_MAX && n > 0 && n < static_cast<int>(sizeof(text)); ++seat) {
			n += snprintf(text + n, sizeof(text) - n, "\t{ %.3ff, %.1ff, %.1ff },\n", s_seatGeneral[seat].scale, s_seatGeneral[seat].offsetX,
				s_seatGeneral[seat].offsetY);
		}
		if (n > 0 && n < static_cast<int>(sizeof(text)) - 4) {
			snprintf(text + n, sizeof(text) - n, "};\n");
		}
		ImGui::SetClipboardText(text);
	}

	HUD_RedOrbControls();
	HUD_StyleMeterControls(HUD_STYLE_SEATS);
	HUD_VanillaStyleMeterControls(HUD_STYLE_SEATS);
	HUD_PlayerTagControls(HUD_STYLE_SEATS);

	ImGui::Separator();
	ImGui::TextWrapped("Weapon wheels: one size for every player and a top-left position per wheel (fraction of the screen). "
		"Splitscreen puts them in the bottom corners of each view (size in the Splitscreen HUD window); the Weapon Wheel scale option "
		"only applies to single player.");
	ImGui::DragFloat("wheel size", &s_seatWheelScale, 0.002f, 0.05f, 0.8f, "%.3f of screen height");
	for (int seat = 0; seat < SEAT_MAX; ++seat) {
		ImGui::PushID(1000 + seat);
		WheelSeat& wheel = s_wheelSeats[seat];
		ImGui::Text("%dP wheels", seat + 1);
		ImGui::DragFloat2("melee x, y", &wheel.meleeX, 0.002f, -0.5f, 1.5f, "%.4f");
		ImGui::DragFloat2("ranged x, y", &wheel.rangedX, 0.002f, -0.5f, 1.5f, "%.4f");
		ImGui::PopID();
	}
	if (ImGui::Button("Reset wheels")) {
		s_seatWheelScale = HUD_WHEEL_SEAT_SCALE;
		for (int seat = 0; seat < SEAT_MAX; ++seat) {
			s_wheelSeats[seat] = HUD_WHEEL_SEATS[seat];
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy wheels as code")) {
		char text[640];
		int n = snprintf(text, sizeof(text), "constexpr float HUD_WHEEL_SEAT_SCALE = %.3ff;\nconstexpr WheelSeat HUD_WHEEL_SEATS[SEAT_MAX] = {\n",
			s_seatWheelScale);
		for (int seat = 0; seat < SEAT_MAX && n > 0 && n < static_cast<int>(sizeof(text)); ++seat) {
			const WheelSeat& w = s_wheelSeats[seat];
			n += snprintf(text + n, sizeof(text) - n, "\t{ %.4ff, %.4ff, %.4ff, %.4ff },\n", w.meleeX, w.meleeY, w.rangedX, w.rangedY);
		}
		if (n > 0 && n < static_cast<int>(sizeof(text)) - 4) {
			snprintf(text + n, sizeof(text) - n, "};\n");
		}
		ImGui::SetClipboardText(text);
	}

	HUD_CalibrationControls();
	HUD_DrawPivotMarker();

	ImGui::End();
}

#pragma endregion

#ifdef __GARBAGE__
#endif
