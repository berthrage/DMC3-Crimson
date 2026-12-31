// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <thread>
#include <chrono>
#include <math.h>
#include "../ThirdParty/glm/glm.hpp"
#include "../ThirdParty/ImGui/imgui.h"
#include <ctime>
#include <iostream>
#include <cstdio>
#include "stb_image.h"
#include "Utility/Detour.hpp"
#include "DebugDrawDX11.hpp"
#define DEBUG_DRAW_EXPLICIT_CONTEXT
#include "debug_draw.hpp"
#include "DMC3Input.hpp"
#include "File.hpp"
#include "Internal.hpp"
#include "ActorBase.hpp"
#include "Actor.hpp"
#include "Core/Core.hpp"
#include "Memory.hpp"
#include "Model.hpp"
#include "ActorRelocations.hpp"
#include "Config.hpp"
#include "CrimsonProgression.hpp"
#include "Global.hpp"
#include "HUD.hpp"
#include "Sound.hpp"
#include "SoundRelocations.hpp"
#include "Speed.hpp"
#include "Vars.hpp"
#include "Core/Macros.h"
#include <deque>
#include <algorithm>
#include <memory>
#include <atomic>
#include <mutex>
#include <vector>
#include <cmath>
#include <cstring>
#include "Training.hpp"
#include "CrimsonDetours.hpp"
#include "CrimsonSDL.hpp"
#include "CrimsonPatches.hpp"
#include "CrimsonTimers.hpp"
#include "CrimsonMusicSwitcher.hpp"
#include "CrimsonStyleMeterAnim.hpp"
#include "CrimsonUtil.hpp"
#include "CrimsonClock.hpp"
#include "UI\EmbeddedImages.hpp"
#include "UI\DanteHUD2.hpp"
#include "UI\VergilHUD2.hpp"
#include "UI\LockOnRingEffect.hpp"
#include "UI\WeaponWheel.hpp"
#include "CrimsonGUI.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonHUD.hpp"
#include "CrimsonReversedCalls.hpp"
#include "CrimsonMultiplayerBars.hpp"
#include "UI/HUD2DamageTrail.hpp"
#include "UI/HUD2HealthLint.hpp"
#include <unordered_map>
#include "CrimsonGameplay.hpp"
#include "CrimsonRevive.hpp"
#include "CrimsonFX.hpp"
#include "CrimsonDarkslayer.hpp"
#include "CrimsonSplitscreen.hpp"
#include "images/hittorevive.hpp"
#include "DebugDrawDX11.hpp"
#define DEBUG_DRAW_EXPLICIT_CONTEXT
#include "debug_draw.hpp"
#include <Backend/imgui_impl_dx11.cpp>

namespace CrimsonHUD {

using namespace CrimsonGUI;

// Keeps the current window's drawing inside the splitscreen view of playerIndex.
static bool PushSplitscreenViewClip(int playerIndex) {
	const ImVec2 size = ImGui::GetIO().DisplaySize;
	float minX, minY, maxX, maxY;
	if (!CrimsonSplitscreen::ViewRect(playerIndex, size.x, size.y, minX, minY, maxX, maxY)) {
		return false;
	}
	ImGui::PushClipRect(ImVec2(minX, minY), ImVec2(maxX, maxY), true);
	return true;
}

static void PopSplitscreenViewClip(bool pushed) {
	if (pushed) {
		ImGui::PopClipRect();
	}
}

// Keeps what the current window draws inside splitscreen view `view` (-1 = no clipping). Declare it right after
// ImGui::Begin; it works on the window's draw list, so it can outlive ImGui::End.
struct HudViewClipGuard {
	ImDrawList* list = nullptr;

	explicit HudViewClipGuard(int view) {
		if (view < 0) {
			return;
		}
		const ImVec2 size = ImGui::GetIO().DisplaySize;
		float minX, minY, maxX, maxY;
		if (CrimsonSplitscreen::ViewRect(view, size.x, size.y, minX, minY, maxX, maxY)) {
			list = ImGui::GetWindowDrawList();
			list->PushClipRect(ImVec2(minX, minY), ImVec2(maxX, maxY), true);
		}
	}
	~HudViewClipGuard() {
		if (list) {
			list->PopClipRect();
		}
	}
	HudViewClipGuard(const HudViewClipGuard&) = delete;
	HudViewClipGuard& operator=(const HudViewClipGuard&) = delete;
};


// Kept so runtime art (album covers) can be uploaded when a song starts.
static ID3D11Device* g_hudDevice{ nullptr };

// RED ORB
static Texture2DD3D11* RedOrbTexture{ nullptr };
static Texture2DD3D11* RedOrbVanillaTexture{ nullptr };
static Texture2DD3D11* RedOrbStyleSwitcherTexture{ nullptr };
static Texture2DD3D11* RedOrbCrimsonTexture{ nullptr };
static Texture2DD3D11* RedOrbCustomTexture{ nullptr };


// STYLE RANK METER
static Texture2DD3D11* DStyleRankFillTexture{ nullptr };
static Texture2DD3D11* DStyleRankBackgroundTexture{ nullptr };
static Texture2DD3D11* DStyleRankBackground2Texture{ nullptr };
static Texture2DD3D11* DStyleRankBackgroundHighlightTexture{ nullptr };
static Texture2DD3D11* DStyleRankTextTexture{ nullptr };
static Texture2DD3D11* DStyleRankTextHighlightTexture{ nullptr };

static Texture2DD3D11* CStyleRankFillTexture{ nullptr };
static Texture2DD3D11* CStyleRankBackgroundTexture{ nullptr };
static Texture2DD3D11* CStyleRankBackground2Texture{ nullptr };
static Texture2DD3D11* CStyleRankBackgroundHighlightTexture{ nullptr };
static Texture2DD3D11* CStyleRankTextTexture{ nullptr };
static Texture2DD3D11* CStyleRankTextHighlightTexture{ nullptr };

static Texture2DD3D11* BStyleRankFillTexture{ nullptr };
static Texture2DD3D11* BStyleRankBackgroundTexture{ nullptr };
static Texture2DD3D11* BStyleRankBackground2Texture{ nullptr };
static Texture2DD3D11* BStyleRankBackgroundHighlightTexture{ nullptr };
static Texture2DD3D11* BStyleRankTextTexture{ nullptr };
static Texture2DD3D11* BStyleRankTextHighlightTexture{ nullptr };

static Texture2DD3D11* AStyleRankFillTexture{ nullptr };
static Texture2DD3D11* AStyleRankBackgroundTexture{ nullptr };
static Texture2DD3D11* AStyleRankBackground2Texture{ nullptr };
static Texture2DD3D11* AStyleRankBackgroundHighlightTexture{ nullptr };
static Texture2DD3D11* AStyleRankTextTexture{ nullptr };
static Texture2DD3D11* AStyleRankTextHighlightTexture{ nullptr };

static Texture2DD3D11* SStyleRankFillTexture{ nullptr };
static Texture2DD3D11* SStyleRankBackgroundTexture{ nullptr };
static Texture2DD3D11* SStyleRankBackground2Texture{ nullptr };
static Texture2DD3D11* SStyleRankBackgroundHighlightTexture{ nullptr };
static Texture2DD3D11* SStyleRankTextTexture{ nullptr };
static Texture2DD3D11* SStyleRankTextHighlightTexture{ nullptr };

static Texture2DD3D11* SSStyleRankFillTexture{ nullptr };
static Texture2DD3D11* SSStyleRankBackgroundTexture{ nullptr };
static Texture2DD3D11* SSStyleRankBackground2Texture{ nullptr };
static Texture2DD3D11* SSStyleRankBackgroundHighlightTexture{ nullptr };
static Texture2DD3D11* SSStyleRankTextTexture{ nullptr };
static Texture2DD3D11* SSStyleRankTextHighlightTexture{ nullptr };

static Texture2DD3D11* SSSStyleRankFillTexture{ nullptr };
static Texture2DD3D11* SSSStyleRankBackgroundTexture{ nullptr };
static Texture2DD3D11* SSSStyleRankBackground2Texture{ nullptr };
static Texture2DD3D11* SSSStyleRankBackgroundHighlightTexture{ nullptr };
static Texture2DD3D11* SSSStyleRankTextTexture{ nullptr };
static Texture2DD3D11* SSSStyleRankTextHighlightTexture{ nullptr };

// LOCK ON
static Texture2DD3D11* LockOnTexture{ nullptr };
static Texture2DD3D11* LockOnForegroundTexture{ nullptr };
static std::vector<unsigned char> s_lockOnForegroundPixels[2];
static int s_lockOnForegroundWidth[2] = {};
static int s_lockOnForegroundHeight[2] = {};
static ID3D11Device* s_lockOnForegroundDevice{ nullptr };
struct LockOnForegroundSlot {
	Texture2DD3D11* texture = nullptr;
	int character = -1;
	uint32 packedColor = 0;
};
static LockOnForegroundSlot s_lockOnForegroundSlots[PLAYER_COUNT];
static Texture2DD3D11* LockOnStunTexture{ nullptr };
static Texture2DD3D11* LockOnShieldTexture{ nullptr };
static Texture2DD3D11* LockOnLintTexture{ nullptr };
static Texture2DD3D11* LockOnLintMidTexture{ nullptr };
static Texture2DD3D11* LockOnLintCoreTexture{ nullptr };
static HUD::LockOnRingEffect* s_lockOnRingEffect{ nullptr };
static HUD::LockOnRingEffect* s_lockOnDisplacementRingEffect{ nullptr };
static HUD::LockOnRingEffect* s_lockOnStunRingEffect{ nullptr };
static HUD::LockOnRingEffect* s_lockOnShieldRingEffect{ nullptr };

// Built on first use; loads the effect's material and textures with it.
static HUD::LockOnRingEffect* LockOnRingEffectCreate(HUD::LockOnRingEffect*& effect, const wchar_t* effectPath,
	ID3D11Device* pDevice, ID3D11DeviceContext* pDeviceContext) {
	if (effect) {
		return effect;
	}
	ID3D11Device* device = pDevice ? pDevice : D3D11::device;
	ID3D11DeviceContext* deviceContext = pDeviceContext ? pDeviceContext : D3D11::deviceContext;
	if (!device || !deviceContext) {
		return nullptr;
	}
	effect = new HUD::LockOnRingEffect(device, deviceContext, effectPath, PLAYER_COUNT);
	return effect;
}

static HUD::LockOnRingEffect* LockOnRingEffectGet(ID3D11Device* pDevice = nullptr, ID3D11DeviceContext* pDeviceContext = nullptr) {
	return LockOnRingEffectCreate(s_lockOnRingEffect, LR"(Crimson\vfx\lockon\mainring.efkefc)", pDevice, pDeviceContext);
}

static HUD::LockOnRingEffect* LockOnDisplacementRingEffectGet(ID3D11Device* pDevice = nullptr, ID3D11DeviceContext* pDeviceContext = nullptr) {
	return LockOnRingEffectCreate(s_lockOnDisplacementRingEffect, LR"(Crimson\vfx\lockon\displacementring.efkefc)",
		pDevice, pDeviceContext);
}

static HUD::LockOnRingEffect* LockOnStunRingEffectGet(ID3D11Device* pDevice = nullptr, ID3D11DeviceContext* pDeviceContext = nullptr) {
	return LockOnRingEffectCreate(s_lockOnStunRingEffect, LR"(Crimson\vfx\lockon\stunring.efkefc)", pDevice, pDeviceContext);
}

static HUD::LockOnRingEffect* LockOnShieldRingEffectGet(ID3D11Device* pDevice = nullptr, ID3D11DeviceContext* pDeviceContext = nullptr) {
	return LockOnRingEffectCreate(s_lockOnShieldRingEffect, LR"(Crimson\vfx\lockon\shieldring.efkefc)", pDevice, pDeviceContext);
}

// STYLE GLASSES HUD
static Texture2DD3D11* tSmall{ nullptr };
static Texture2DD3D11* tBig{ nullptr };
static Texture2DD3D11* sSmall{ nullptr };
static Texture2DD3D11* sBig{ nullptr };
static Texture2DD3D11* gSmall{ nullptr };
static Texture2DD3D11* gBig{ nullptr };
static Texture2DD3D11* rSmall{ nullptr };
static Texture2DD3D11* rBig{ nullptr };
static Texture2DD3D11* dSmall{ nullptr };
static Texture2DD3D11* dBig{ nullptr };
static Texture2DD3D11* qSmall{ nullptr };
static Texture2DD3D11* qBig{ nullptr };
static Texture2DD3D11* diamondTGSR{ nullptr };

static Texture2DD3D11* darkslayerVergilGlass{ nullptr };
static Texture2DD3D11* darkslayerVergilBadge{ nullptr };
static Texture2DD3D11* quicksilverVergilGlass{ nullptr };
static Texture2DD3D11* quicksilverVergilBadge{ nullptr };
static Texture2DD3D11* doppelgangerGlass{ nullptr };
static Texture2DD3D11* doppelgangerBadge{ nullptr };
static Texture2DD3D11* gunslingerGlass{ nullptr };
static Texture2DD3D11* gunslingerBadge{ nullptr };
static Texture2DD3D11* quicksilverGlass{ nullptr };
static Texture2DD3D11* quicksilverBadge{ nullptr };
static Texture2DD3D11* royalguardGlass{ nullptr };
static Texture2DD3D11* royalguardBadge{ nullptr };
static Texture2DD3D11* swordmasterGlass{ nullptr };
static Texture2DD3D11* swordmasterBadge{ nullptr };
static Texture2DD3D11* tricksterGlass{ nullptr };
static Texture2DD3D11* tricksterBadge{ nullptr };

static Texture2DD3D11* doppelgangerText{ nullptr };
static Texture2DD3D11* doppelgangerTextBlur{ nullptr };
static Texture2DD3D11* gunslingerText{ nullptr };
static Texture2DD3D11* gunslingerTextBlur{ nullptr };
static Texture2DD3D11* quicksilverText{ nullptr };
static Texture2DD3D11* quicksilverTextBlur{ nullptr };
static Texture2DD3D11* royalguardText{ nullptr };
static Texture2DD3D11* royalguardTextBlur{ nullptr };
static Texture2DD3D11* swordmasterText{ nullptr };
static Texture2DD3D11* swordmasterTextBlur{ nullptr };
static Texture2DD3D11* tricksterText{ nullptr };
static Texture2DD3D11* tricksterTextBlur{ nullptr };
// Darkslayer's name art isn't shipped yet, so these stay null and the Swordmaster art gets used
static Texture2DD3D11* darkslayerText{ nullptr };
static Texture2DD3D11* darkslayerTextBlur{ nullptr };

static Texture2DD3D11* styleExpBarBorder{ nullptr };
static Texture2DD3D11* styleExpBarBorderVergil{ nullptr };
static Texture2DD3D11* styleExpBarFill{ nullptr };
static Texture2DD3D11* styleLevelDiamond{ nullptr };

static Texture2DD3D11* royalGaugeCircle{ nullptr };

static Texture2DD3D11* mirageGaugeDpadTexture{ nullptr };
static Texture2DD3D11* mirageGaugeDpadActiveTexture{ nullptr };

static Texture2DD3D11* crimsonTitleGradient{ nullptr };
static Texture2DD3D11* s_hitToReviveTexture{ nullptr };

void InitRedOrbTexture(ID3D11Device* pd3dDevice) {
	//RedOrbTexture = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "RedorbVanilla3.png").c_str(), pd3dDevice);
	RedOrbTexture = new Texture2DD3D11(g_Image_RedOrb.GetRGBAData(), g_Image_RedOrb.GetWidth(), g_Image_RedOrb.GetHeight(), pd3dDevice);
	RedOrbVanillaTexture = new Texture2DD3D11(g_Image_RedOrbVanilla.GetRGBAData(), g_Image_RedOrbVanilla.GetWidth(), g_Image_RedOrbVanilla.GetHeight(), pd3dDevice);
	RedOrbStyleSwitcherTexture = new Texture2DD3D11(g_Image_RedOrbStyleSwitcher.GetRGBAData(), g_Image_RedOrbStyleSwitcher.GetWidth(), g_Image_RedOrbStyleSwitcher.GetHeight(), pd3dDevice);
	RedOrbCrimsonTexture = new Texture2DD3D11(g_Image_RedOrbCrimson.GetRGBAData(), g_Image_RedOrbCrimson.GetWidth(), g_Image_RedOrbCrimson.GetHeight(), pd3dDevice);
	RedOrbCustomTexture = new Texture2DD3D11(g_Image_RedOrbCustom.GetRGBAData(), g_Image_RedOrbCustom.GetWidth(), g_Image_RedOrbCustom.GetHeight(), pd3dDevice);
	assert(RedOrbTexture);
}

void InitStyleRankTextures(ID3D11Device* pd3dDevice) {
	std::string styleRanksAccoladesPath = Paths::styleRanks + (std::string)"\\" + activeCrimsonConfig.CrimsonHudAddons.selectedStyleRanks + 
		"\\" + activeCrimsonConfig.CrimsonHudAddons.selectedStyleRanksAccolades;
	DStyleRankFillTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Dfill.png").c_str(), pd3dDevice);
	DStyleRankBackgroundTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Dbg.png").c_str(), pd3dDevice);
	DStyleRankBackground2Texture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Dbg2.png").c_str(), pd3dDevice);
	DStyleRankBackgroundHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Dbghighlight.png").c_str(), pd3dDevice);
	DStyleRankTextTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Dtext.png").c_str(), pd3dDevice);
	DStyleRankTextHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Dtexthighlight.png").c_str(), pd3dDevice);

	CStyleRankFillTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Cfill.png").c_str(), pd3dDevice);
	CStyleRankBackgroundTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Cbg.png").c_str(), pd3dDevice);
	CStyleRankBackground2Texture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Cbg2.png").c_str(), pd3dDevice);
	CStyleRankBackgroundHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Cbghighlight.png").c_str(), pd3dDevice);
	CStyleRankTextTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Ctext.png").c_str(), pd3dDevice);
	CStyleRankTextHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Ctexthighlight.png").c_str(), pd3dDevice);

	BStyleRankFillTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Bfill.png").c_str(), pd3dDevice);
	BStyleRankBackgroundTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Bbg.png").c_str(), pd3dDevice);
	BStyleRankBackground2Texture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Bbg2.png").c_str(), pd3dDevice);
	BStyleRankBackgroundHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Bbghighlight.png").c_str(), pd3dDevice);
	BStyleRankTextTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Btext.png").c_str(), pd3dDevice);
	BStyleRankTextHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Btexthighlight.png").c_str(), pd3dDevice);

	AStyleRankFillTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Afill.png").c_str(), pd3dDevice);
	AStyleRankBackgroundTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Abg.png").c_str(), pd3dDevice);
	AStyleRankBackground2Texture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Abg2.png").c_str(), pd3dDevice); 
	AStyleRankBackgroundHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Abghighlight.png").c_str(), pd3dDevice);
	AStyleRankTextTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Atext.png").c_str(), pd3dDevice);
	AStyleRankTextHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Atexthighlight.png").c_str(), pd3dDevice);

	SStyleRankFillTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Sfill.png").c_str(), pd3dDevice);
	SStyleRankBackgroundTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Sbg.png").c_str(), pd3dDevice);
	SStyleRankBackground2Texture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Sbg2.png").c_str(), pd3dDevice);
	SStyleRankBackgroundHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Sbghighlight.png").c_str(), pd3dDevice);
	SStyleRankTextTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Stext.png").c_str(), pd3dDevice);
	SStyleRankTextHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "Stexthighlight.png").c_str(), pd3dDevice);

	SSStyleRankFillTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SSfill.png").c_str(), pd3dDevice);
	SSStyleRankBackgroundTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SSbg.png").c_str(), pd3dDevice);
	SSStyleRankBackground2Texture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SSbg2.png").c_str(), pd3dDevice);
	SSStyleRankBackgroundHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SSbghighlight.png").c_str(), pd3dDevice);
	SSStyleRankTextTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SStext.png").c_str(), pd3dDevice);
	SSStyleRankTextHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SStexthighlight.png").c_str(), pd3dDevice);

	SSSStyleRankFillTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SSSfill.png").c_str(), pd3dDevice);
	SSSStyleRankBackgroundTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SSSbg.png").c_str(), pd3dDevice);
	SSSStyleRankBackground2Texture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SSSbg2.png").c_str(), pd3dDevice);
	SSSStyleRankBackgroundHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SSSbghighlight.png").c_str(), pd3dDevice);
	SSSStyleRankTextTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SSStext.png").c_str(), pd3dDevice);
	SSSStyleRankTextHighlightTexture = new Texture2DD3D11(((std::string)styleRanksAccoladesPath + "\\" + "SSStexthighlight.png").c_str(), pd3dDevice);

	assert(DStyleRankFillTexture);
	assert(DStyleRankBackgroundTexture);
	assert(DStyleRankBackground2Texture);
	assert(DStyleRankBackgroundHighlightTexture);
	assert(DStyleRankTextTexture);
	assert(DStyleRankTextHighlightTexture);
	assert(CStyleRankFillTexture);
	assert(CStyleRankBackgroundTexture);
	assert(CStyleRankBackground2Texture);
	assert(CStyleRankBackgroundHighlightTexture);
	assert(CStyleRankTextTexture);
	assert(CStyleRankTextHighlightTexture);
	assert(BStyleRankFillTexture);
	assert(BStyleRankBackgroundTexture);
	assert(BStyleRankBackground2Texture);
	assert(BStyleRankBackgroundHighlightTexture);
	assert(BStyleRankTextTexture);
	assert(BStyleRankTextHighlightTexture);
	assert(AStyleRankFillTexture);
	assert(AStyleRankBackgroundTexture);
	assert(AStyleRankBackground2Texture);
	assert(AStyleRankBackgroundHighlightTexture);
	assert(AStyleRankTextTexture);
	assert(AStyleRankTextHighlightTexture);
	assert(SStyleRankFillTexture);
	assert(SStyleRankBackgroundTexture);
	assert(SStyleRankBackground2Texture);
	assert(SStyleRankBackgroundHighlightTexture);
	assert(SStyleRankTextTexture);
	assert(SStyleRankTextHighlightTexture);
	assert(SSStyleRankFillTexture);
	assert(SSStyleRankBackgroundTexture);
	assert(SSStyleRankBackground2Texture);
	assert(SSStyleRankBackgroundHighlightTexture);
	assert(SSStyleRankTextTexture);
	assert(SSStyleRankTextHighlightTexture);
	assert(SSSStyleRankFillTexture);
	assert(SSSStyleRankBackgroundTexture);
	assert(SSSStyleRankBackground2Texture);
	assert(SSSStyleRankBackgroundHighlightTexture);
	assert(SSSStyleRankTextTexture);
	assert(SSSStyleRankTextHighlightTexture);
}

void InitLockOnTexture(ID3D11Device* pd3dDevice) {
	LockOnTexture = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "lockon.png").c_str(), pd3dDevice);
	LockOnForegroundTexture = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "lockonforeground.png").c_str(), pd3dDevice);
	s_lockOnForegroundDevice = pd3dDevice;
	// Optional, the main ring just goes without its foreground if these are missing.
	static const char* foregroundFiles[2] = { "lockonforeground_dante.png", "lockonforeground_vergil.png" };
	for (int character = 0; character < 2; ++character) {
		s_lockOnForegroundPixels[character].clear();
		int width = 0;
		int height = 0;
		unsigned char* pixels = stbi_load(((std::string)Paths::assets + "\\" + foregroundFiles[character]).c_str(),
			&width, &height, nullptr, 4);
		if (pixels) {
			s_lockOnForegroundPixels[character].assign(pixels, pixels + (size_t)width * height * 4);
			s_lockOnForegroundWidth[character] = width;
			s_lockOnForegroundHeight[character] = height;
			stbi_image_free(pixels);
		}
	}
	LockOnStunTexture = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "lockonstun.png").c_str(), pd3dDevice);
	LockOnShieldTexture = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "lockonshield.png").c_str(), pd3dDevice);
	// Optional, the rings just go without the tip marker if they're missing.
	LockOnLintTexture = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "lockonlintgray.png").c_str(), pd3dDevice);
	LockOnLintMidTexture = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "lockonlintmid.png").c_str(), pd3dDevice);
	LockOnLintCoreTexture = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "lockonlintcore.png").c_str(), pd3dDevice);
	assert(LockOnTexture);
	assert(LockOnForegroundTexture);
	assert(LockOnStunTexture);
	assert(LockOnShieldTexture);
}

void InitStyleGlassTextures(ID3D11Device* pd3dDevice) {
	tSmall = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\tSmall.png").c_str(), pd3dDevice);
	tBig = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\tBig.png").c_str(), pd3dDevice);
	sSmall = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\sSmall.png").c_str(), pd3dDevice);
	sBig = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\sBig.png").c_str(), pd3dDevice);
	gSmall = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\gSmall.png").c_str(), pd3dDevice);
	gBig = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\gBig.png").c_str(), pd3dDevice);
	rSmall = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\rSmall.png").c_str(), pd3dDevice);
	rBig = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\rBig.png").c_str(), pd3dDevice);
	dSmall = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\dSmall.png").c_str(), pd3dDevice);
	dBig = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\dBig.png").c_str(), pd3dDevice);
	qSmall = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\qSmall.png").c_str(), pd3dDevice);
	qBig = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\qBig.png").c_str(), pd3dDevice);
	diamondTGSR = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\tgrs\\diamond.png").c_str(), pd3dDevice);

	darkslayerVergilGlass = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\darkslayer-vergil-glass.png").c_str(), pd3dDevice);
	darkslayerVergilBadge = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\darkslayer-vergil-badge.png").c_str(), pd3dDevice);
	quicksilverVergilGlass = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\quicksilver-vergil-glass.png").c_str(), pd3dDevice);
	quicksilverVergilBadge = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\quicksilver-vergil-badge.png").c_str(), pd3dDevice);
	doppelgangerGlass = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\doppelganger-glass.png").c_str(), pd3dDevice);
	doppelgangerBadge = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\doppelganger-badge.png").c_str(), pd3dDevice);
	gunslingerGlass = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\gunslinger-glass.png").c_str(), pd3dDevice);
	gunslingerBadge = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\gunslinger-badge.png").c_str(), pd3dDevice);
	quicksilverGlass = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\quicksilver-glass.png").c_str(), pd3dDevice);
	quicksilverBadge = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\quicksilver-badge.png").c_str(), pd3dDevice);
	royalguardGlass = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\royalguard-glass.png").c_str(), pd3dDevice);
	royalguardBadge = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\royalguard-badge.png").c_str(), pd3dDevice);
	swordmasterGlass = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\swordmaster-glass.png").c_str(), pd3dDevice);
	swordmasterBadge = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\swordmaster-badge.png").c_str(), pd3dDevice);
	tricksterGlass = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\trickster-glass.png").c_str(), pd3dDevice);
	tricksterBadge = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\styles\\trickster-badge.png").c_str(), pd3dDevice);

	styleExpBarBorder = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\exp\\style-exp-border.png").c_str(), pd3dDevice);
	styleExpBarBorderVergil = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\exp\\style-exp-border-vergil.png").c_str(), pd3dDevice);
	styleExpBarFill = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\exp\\style-exp-inside.png").c_str(), pd3dDevice);
	styleLevelDiamond = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\exp\\diamondLevel.png").c_str(), pd3dDevice);

	royalGaugeCircle = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\royal\\gauge.png").c_str(), pd3dDevice);

	assert(tSmall);
	assert(tBig);
	assert(sSmall);
	assert(sBig);
	assert(gSmall);
	assert(gBig);
	assert(rSmall);
	assert(rBig);
	assert(dSmall);
	assert(dBig);
	assert(qSmall);
	assert(qBig);
	assert(diamondTGSR);
	assert(darkslayerVergilGlass);
	assert(darkslayerVergilBadge);
	assert(quicksilverVergilGlass);
	assert(quicksilverVergilBadge);
	assert(doppelgangerGlass);
	assert(doppelgangerBadge);
	assert(gunslingerGlass);
	assert(gunslingerBadge);
	assert(quicksilverGlass);
	assert(quicksilverBadge);
	assert(royalguardGlass);
	assert(royalguardBadge);
	assert(swordmasterGlass);
	assert(swordmasterBadge);
	assert(tricksterGlass);
	assert(tricksterBadge);

	InitStyleNameTextures(pd3dDevice);
	assert(quicksilverText);
	assert(quicksilverTextBlur);
	assert(royalguardText);
	assert(royalguardTextBlur);
	assert(swordmasterText);
	assert(swordmasterTextBlur);
	assert(tricksterText);
	assert(tricksterTextBlur);
	assert(styleExpBarBorder);
	assert(styleExpBarBorderVergil);
	assert(styleExpBarFill);
	assert(styleLevelDiamond);
	assert(royalGaugeCircle);
}

static std::string GetStyleNamesBasePath() {
	if (activeCrimsonConfig.CrimsonHudAddons.styleNamesSet == STYLENAMESSET::DMC3_SWITCH) {
		return (std::string)Paths::assets + "\\crimsonhud\\stylenames_switch";
	}

	return (std::string)Paths::assets + "\\crimsonhud\\stylenames_crimson";
}

void InitStyleNameTextures(ID3D11Device* pd3dDevice) {
	std::string styleNamesPath = GetStyleNamesBasePath();

	doppelgangerText = new Texture2DD3D11(((std::string)styleNamesPath + "\\doppelganger.png").c_str(), pd3dDevice);
	doppelgangerTextBlur = new Texture2DD3D11(((std::string)styleNamesPath + "\\doppelganger-blur.png").c_str(), pd3dDevice);
	gunslingerText = new Texture2DD3D11(((std::string)styleNamesPath + "\\gunslinger.png").c_str(), pd3dDevice);
	gunslingerTextBlur = new Texture2DD3D11(((std::string)styleNamesPath + "\\gunslinger-blur.png").c_str(), pd3dDevice);
	quicksilverText = new Texture2DD3D11(((std::string)styleNamesPath + "\\quicksilver.png").c_str(), pd3dDevice);
	quicksilverTextBlur = new Texture2DD3D11(((std::string)styleNamesPath + "\\quicksilver-blur.png").c_str(), pd3dDevice);
	royalguardText = new Texture2DD3D11(((std::string)styleNamesPath + "\\royalguard.png").c_str(), pd3dDevice);
	royalguardTextBlur = new Texture2DD3D11(((std::string)styleNamesPath + "\\royalguard-blur.png").c_str(), pd3dDevice);
	swordmasterText = new Texture2DD3D11(((std::string)styleNamesPath + "\\swordmaster.png").c_str(), pd3dDevice);
	swordmasterTextBlur = new Texture2DD3D11(((std::string)styleNamesPath + "\\swordmaster-blur.png").c_str(), pd3dDevice);
	tricksterText = new Texture2DD3D11(((std::string)styleNamesPath + "\\trickster.png").c_str(), pd3dDevice);
	tricksterTextBlur = new Texture2DD3D11(((std::string)styleNamesPath + "\\trickster-blur.png").c_str(), pd3dDevice);

	assert(doppelgangerText);
	assert(doppelgangerTextBlur);
	assert(gunslingerText);
	assert(gunslingerTextBlur);
	assert(quicksilverText);
	assert(quicksilverTextBlur);
	assert(royalguardText);
	assert(royalguardTextBlur);
	assert(swordmasterText);
	assert(swordmasterTextBlur);
	assert(tricksterText);
	assert(tricksterTextBlur);

	// No assert, the Darkslayer art comes later and a missing file only costs the name texture
	darkslayerText = new Texture2DD3D11(((std::string)styleNamesPath + "\\darkslayer.png").c_str(), pd3dDevice);
	darkslayerTextBlur = new Texture2DD3D11(((std::string)styleNamesPath + "\\darkslayer_blur.png").c_str(), pd3dDevice);
	if (!darkslayerTextBlur->IsValid()) {
		darkslayerTextBlur =
			new Texture2DD3D11(((std::string)styleNamesPath + "\\darkslayer-blur.png").c_str(), pd3dDevice);
	}
	if (!darkslayerText->IsValid()) {
		darkslayerText = nullptr;
	}
	if (!darkslayerTextBlur->IsValid()) {
		darkslayerTextBlur = nullptr;
	}
}

// Crimson HUD 2.0's Crimson theme, [STYLE][text, blur]. Loaded on first use; a missing file falls back to the selected set.
static std::unique_ptr<Texture2DD3D11> s_StyleNamesHUD2Crimson[STYLE::MAX][2];
// Darkslayer is display style 6, its own pair, spelled out because the art uses an underscore
static std::unique_ptr<Texture2DD3D11> s_StyleNameHUD2CrimsonDarkslayer[2];
static bool s_StyleNamesHUD2CrimsonLoaded = false;

static ID3D11ShaderResourceView* StyleNameHUD2CrimsonTexture(int style, bool blur) {
	if (style < 0 || style >= STYLE_DISPLAY::MAX || !g_hudDevice) {
		return nullptr;
	}
	if (!s_StyleNamesHUD2CrimsonLoaded) {
		s_StyleNamesHUD2CrimsonLoaded = true;
		static constexpr const char* names[STYLE::MAX] = {
			"swordmaster", "gunslinger", "trickster", "royalguard", "quicksilver", "doppelganger",
		};
		const std::string path = (std::string)Paths::assets + "\\crimsonhud\\stylenames_hud2_crimson\\";
		for (int i = 0; i < STYLE::MAX; i++) {
			s_StyleNamesHUD2Crimson[i][0] = std::make_unique<Texture2DD3D11>((path + names[i] + ".png").c_str(), g_hudDevice);
			s_StyleNamesHUD2Crimson[i][1] = std::make_unique<Texture2DD3D11>((path + names[i] + "-blur.png").c_str(), g_hudDevice);
		}
		s_StyleNameHUD2CrimsonDarkslayer[0] =
			std::make_unique<Texture2DD3D11>((path + "darkslayer.png").c_str(), g_hudDevice);
		s_StyleNameHUD2CrimsonDarkslayer[1] =
			std::make_unique<Texture2DD3D11>((path + "darkslayer_blur.png").c_str(), g_hudDevice);
		if (!s_StyleNameHUD2CrimsonDarkslayer[1] || !s_StyleNameHUD2CrimsonDarkslayer[1]->IsValid()) {
			s_StyleNameHUD2CrimsonDarkslayer[1] =
				std::make_unique<Texture2DD3D11>((path + "darkslayer-blur.png").c_str(), g_hudDevice);
		}
	}
	const auto& texture = (style >= STYLE::MAX) ? s_StyleNameHUD2CrimsonDarkslayer[blur ? 1 : 0]
	                                            : s_StyleNamesHUD2Crimson[style][blur ? 1 : 0];
	return texture && texture->IsValid() ? texture->GetTexture() : nullptr;
}

void InitMirageGaugeTextures(ID3D11Device* pd3dDevice) {
	mirageGaugeDpadTexture = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\miragegauge\\dpad.png").c_str(), pd3dDevice);
	mirageGaugeDpadActiveTexture = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "crimsonHud\\miragegauge\\dpad-active.png").c_str(), pd3dDevice);
	assert(mirageGaugeDpadTexture);
	assert(mirageGaugeDpadActiveTexture);
}

void InitGradientTextures(ID3D11Device* pd3dDevice) {
	crimsonTitleGradient = new Texture2DD3D11(((std::string)Paths::assets + "\\" + "CrimsonGradient.png").c_str(), pd3dDevice);
	assert(crimsonTitleGradient);
}


void RenderMeterWithFill(ImTextureID texture, ImVec2 pos, ImVec2 size, float fillRatio, ImColor color, float angle = 0.0f) {
	fillRatio = ImClamp(fillRatio, 0.0f, 1.0f);
	float visibleHeight = size.y * fillRatio;
	ImVec2 fillPos = ImVec2(pos.x, pos.y + size.y - visibleHeight);
	ImVec2 uv0 = ImVec2(0.0f, 1.0f - fillRatio);
	ImVec2 uv1 = ImVec2(1.0f, 1.0f);

	// Center of the fill area
	ImVec2 center = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);

	// Four corners of the filled rect
	ImVec2 corners[4] = {
		ImVec2(fillPos.x, fillPos.y),                         // Bottom-left
		ImVec2(fillPos.x + size.x, fillPos.y),                // Bottom-right
		ImVec2(pos.x + size.x, pos.y + size.y),               // Top-right
		ImVec2(pos.x, pos.y + size.y)                         // Top-left
	};

	// UVs for the filled area
	ImVec2 uvs[4] = {
		ImVec2(uv0.x, uv0.y),
		ImVec2(uv1.x, uv0.y),
		ImVec2(uv1.x, uv1.y),
		ImVec2(uv0.x, uv1.y)
	};

	// Rotate corners around center if angle != 0
	if (angle != 0.0f) {
		float s = sinf(angle), c = cosf(angle);
		for (int i = 0; i < 4; ++i) {
			ImVec2 p = corners[i] - center;
			corners[i] = ImVec2(
				center.x + p.x * c - p.y * s,
				center.y + p.x * s + p.y * c
			);
		}
	}

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	drawList->AddImageQuad(
		texture,
		corners[0], corners[1], corners[2], corners[3],
		uvs[0], uvs[1], uvs[2], uvs[3],
		color
	);
}

void RenderExpWithFill(ImTextureID texture, ImVec2 pos, ImVec2 size, float fillRatio, ImColor color, float angle = 0.0f) {
	fillRatio = ImClamp(fillRatio, 0.0f, 1.0f);
	float visibleHeight = size.y * fillRatio;
	ImVec2 fillPos = ImVec2(pos.x, pos.y); // Start at the top
	ImVec2 uv0 = ImVec2(0.0f, 0.0f);
	ImVec2 uv1 = ImVec2(1.0f, fillRatio);

	// Center of the fill area
	ImVec2 center = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);

	// Four corners of the filled rect (top to bottom)
	ImVec2 corners[4] = {
		ImVec2(fillPos.x, fillPos.y),                         // Top-left
		ImVec2(fillPos.x + size.x, fillPos.y),                // Top-right
		ImVec2(pos.x + size.x, pos.y + visibleHeight),        // Bottom-right
		ImVec2(pos.x, pos.y + visibleHeight)                  // Bottom-left
	};

	// UVs for the filled area
	ImVec2 uvs[4] = {
		ImVec2(uv0.x, uv0.y),
		ImVec2(uv1.x, uv0.y),
		ImVec2(uv1.x, uv1.y),
		ImVec2(uv0.x, uv1.y)
	};

	// Rotate corners around center if angle != 0
	if (angle != 0.0f) {
		float s = sinf(angle), c = cosf(angle);
		for (int i = 0; i < 4; ++i) {
			ImVec2 p = corners[i] - center;
			corners[i] = ImVec2(
				center.x + p.x * c - p.y * s,
				center.y + p.x * s + p.y * c
			);
		}
	}

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	drawList->AddImageQuad(
		texture,
		corners[0], corners[1], corners[2], corners[3],
		uvs[0], uvs[1], uvs[2], uvs[3],
		color
	);
}

inline float StyleHudHybridPositioningOffsetX() {
	return (440.0f - 395.0f) * scaleFactorY;
}

// HUD adjustments (CrimsonSplitscreen single player / splitscreen HUD windows) applied to the vanilla top-left cockpit.
// The style icon/name addons sit on top of it, so they get the same position and size transform.
struct TopLeftHudSync {
	float scale = 1.0f;    // sizes
	float posScale = 1.0f; // positions
	ImVec2 offset = ImVec2(0.0f, 0.0f);

	ImVec2 Pos(ImVec2 p) const {
		return ImVec2(p.x * posScale + offset.x, p.y * posScale + offset.y);
	}
};

// view = splitscreen view (player index), -1 = the whole screen.
static TopLeftHudSync GetTopLeftHudSync(int view) {
	TopLeftHudSync sync;
	HUD_AddonTransform(view, ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y,
		sync.posScale, sync.scale, sync.offset.x, sync.offset.y);
	return sync;
}

// The style addons draw once per splitscreen view, once per multiplayer cockpit (shared / single player camera), or
// once on the whole screen.
template <typename F>
static void ForEachHudView(F&& draw) {
	int views = CrimsonSplitscreen::ViewCount();
	if (views < 2) {
		views = HUD_SeatCount();
	}
	if (views < 2) {
		draw(-1);
		return;
	}
	for (int view = 0; view < views; ++view) {
		draw(view);
	}
}

static PlayerActorData* HudViewActor(int view) {
	if (view < 0) {
		auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
		return (pool_10222 && pool_10222[3]) ? reinterpret_cast<PlayerActorData*>(pool_10222[3]) : nullptr;
	}
	auto& playerData = GetPlayerData(static_cast<uint8>(view));
	auto& actorData = GetNewActorData(static_cast<uint8>(view), playerData.activeCharacterIndex, ENTITY::MAIN);
	return actorData.baseAddr ? reinterpret_cast<PlayerActorData*>(actorData.baseAddr) : nullptr;
}

// Fade the cockpit addons with the player's own top-left group, not with the alpha the shared cockpit object holds
// between draws (always player 1's).
static float HudViewTopLeftAlpha(int view) {
	return CrimsonSplitscreen::CockpitTopLeftAlpha(view < 0 ? 0 : view) / 127.0f;
}

static const char* HudViewWindowName(const char* name, int view) {
	if (view < 0) {
		return name;
	}
	static char buffers[16][64];
	static int next = 0;
	char* buffer = buffers[next++ & 15];
	snprintf(buffer, 64, "%s##view%d", name, view);
	return buffer;
}

void RenderTexture(ImTextureID texture, ImVec2 pos, ImVec2 size, ImColor color, float angle = 0.0f) {
	ImVec2 center = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);

	ImVec2 corners[4] = {
		ImVec2(pos.x, pos.y),
		ImVec2(pos.x + size.x, pos.y),
		ImVec2(pos.x + size.x, pos.y + size.y),
		ImVec2(pos.x, pos.y + size.y)
	};

	ImVec2 uvs[4] = {
		ImVec2(0, 0),
		ImVec2(1, 0),
		ImVec2(1, 1),
		ImVec2(0, 1)
	};

	if (angle != 0.0f) {
		float s = sinf(angle), c = cosf(angle);
		for (int i = 0; i < 4; ++i) {
			ImVec2 p = corners[i] - center;
			corners[i] = ImVec2(
				center.x + p.x * c - p.y * s,
				center.y + p.x * s + p.y * c
			);
		}
	}

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	drawList->AddImageQuad(
		texture,
		corners[0], corners[1], corners[2], corners[3],
		uvs[0], uvs[1], uvs[2], uvs[3],
		color
	);
}

void RenderSkewedMeterWithFill(ImTextureID texture, ImVec2 pos, ImVec2 size, float fillRatio, ImColor color, float angle, float skewT) {
	fillRatio = ImClamp(fillRatio, 0.0f, 1.0f);
	float visibleHeight = size.y * fillRatio;

	// EXTREME skew and pointiness
	float skewAmount = (1.0f - skewT) * 4.2f;

	ImVec2 fillPos = ImVec2(pos.x, pos.y + size.y - visibleHeight);
	float fillTop = fillPos.y;
	float fillBottom = pos.y + size.y;

	ImVec2 center = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);

	ImVec2 corners[4] = {
		ImVec2(pos.x + size.x * skewAmount * 2.0f, fillTop),                                   // Top-left - far right when animating
		ImVec2(pos.x + size.x + size.x * skewAmount, fillTop),                                 // Top-right - even further right
		ImVec2(pos.x + size.x, fillBottom),                                                     // Bottom-right - normal
		ImVec2(pos.x + size.x * skewAmount, fillBottom)                                        // Bottom-left - also pulled right
	};

	float uvFill = 1.0f - fillRatio;
	ImVec2 uvs[4] = {
		ImVec2(0, uvFill),
		ImVec2(1, uvFill),
		ImVec2(1, 1),
		ImVec2(0, 1)
	};

	if (angle != 0.0f) {
		float s = sinf(angle), c = cosf(angle);
		for (int i = 0; i < 4; ++i) {
			ImVec2 p = corners[i] - center;
			corners[i] = ImVec2(
				center.x + p.x * c - p.y * s,
				center.y + p.x * s + p.y * c
			);
		}
	}

	ImGui::GetWindowDrawList()->AddImageQuad(
		texture,
		corners[0], corners[1], corners[2], corners[3],
		uvs[0], uvs[1], uvs[2], uvs[3],
		color
	);
}

void RenderSkewedTexture(ImTextureID texture, ImVec2 pos, ImVec2 size, ImColor color, float angle, float skewT) {
	ImVec2 center = pos + size * 0.5f;
	float skewAmount = (1.0f - skewT) * 4.2f;

	ImVec2 corners[4] = {
		ImVec2(pos.x + size.x * skewAmount * 2.0f, pos.y),                             // Top-left - far right when animating
		ImVec2(pos.x + size.x + size.x * skewAmount, pos.y),                           // Top-right - even further right
		ImVec2(pos.x + size.x, pos.y + size.y),                                        // Bottom-right - normal
		ImVec2(pos.x + size.x * skewAmount, pos.y + size.y)                            // Bottom-left - also pulled right
	};

	if (angle != 0.0f) {
		float s = sinf(angle), c = cosf(angle);
		for (int i = 0; i < 4; ++i) {
			ImVec2 p = corners[i] - center;
			corners[i] = ImVec2(
				center.x + p.x * c - p.y * s,
				center.y + p.x * s + p.y * c
			);
		}
	}

	ImVec2 uvs[4] = {
		ImVec2(0, 0),
		ImVec2(1, 0),
		ImVec2(1, 1),
		ImVec2(0, 1)
	};

	ImGui::GetWindowDrawList()->AddImageQuad(
		texture,
		corners[0], corners[1], corners[2], corners[3],
		uvs[0], uvs[1], uvs[2], uvs[3],
		color
	);
}

struct StyleMeterAnimState {
	FadeState fade;
	bool prevActive = false;
	float animTimer = 0.0f;
	bool animating = false;
};

// Global previous style rank for entrance animation logic (one per view, index view + 1)
static int prevGlobalStyleRanks[PLAYER_COUNT + 1] = { -1, -1, -1, -1, -1 };
static constexpr float kStyleMeterScale = 0.76f;
static float g_styleMeterOutOfCombatTimer = 0.0f;
static bool g_styleMeterForceHidden = false;
static float g_stylishPtsOutOfCombatTimer = 0.0f;
// The view the style meter windows are being drawn for (-1 = the whole screen), see StyleMeterWindows.
static int s_styleView = -1;

// Same entrance as the vanilla meter: the letter and word fly in from the right, stretched 2x wide, at 60 frames a second.
// Offsets are in vanilla HUD units (640 x 448).
static constexpr float kVanillaHudUnit = 1080.0f / 448.0f; // pixels per HUD unit at 1080p
static constexpr float kVanillaFlashFrame = 10.0f; // the whole meter flashes here, then dims 6 / 127 a frame
static constexpr float kVanillaFlashDecayPerFrame = 6.0f / 127.0f;
static constexpr float kStyleLetterPivot = 0.65f; // where the stretch pivots, as a fraction of the sprite width
static constexpr float kStyleWordPivot = 0.19f;
static constexpr float kStyleWordMaxTravel = 270.0f; // longest word run in the tracks, so the window can fit it
static constexpr float kStyleWordMaxRise = 40.0f;

// Experiment switches, one per part of the meter. Crimson = the original skewed pop-in, Vanilla = the vanilla clips.
// Both on Crimson gives the old meter, both on Vanilla gives the vanilla one.
enum class StyleMeterAnimSource { Crimson, Vanilla };
static constexpr StyleMeterAnimSource kStyleLetterAnim = StyleMeterAnimSource::Vanilla; // A, B, C, D...
static constexpr StyleMeterAnimSource kStyleTextAnim = StyleMeterAnimSource::Crimson; // "ope!", "razy", ...
static constexpr bool kVanillaLetters = kStyleLetterAnim == StyleMeterAnimSource::Vanilla;
static constexpr bool kVanillaText = kStyleTextAnim == StyleMeterAnimSource::Vanilla;

// Timings of the original Crimson entrance, in seconds.
static constexpr float kCrimsonAnimDuration = 0.32f;
static constexpr float kStyleTextDelay = 0.49f; // seconds until the text starts moving (Crimson was 0.64 originally)
static constexpr float kCrimsonTextAnimDuration = 0.22f;
static constexpr float kCrimsonFlashDuration = 0.6f;

static CrimsonStyleMeterAnim::Sample SampleStyleMeterTrack(int track, float frame) {
	using namespace CrimsonStyleMeterAnim;
	if (track < 0 || frame >= kFrameCount - 1) {
		return { 0.0f, 0.0f, 1.0f };
	}
	frame = (std::max)(frame, 0.0f);
	const int index = static_cast<int>(frame);
	const float t = frame - index;
	const Sample& a = kTracks[track].frames[index];
	const Sample& b = kTracks[track].frames[index + 1];
	return { ImLerp(a.dx, b.dx, t), ImLerp(a.dy, b.dy, t), ImLerp(a.sx, b.sx, t) };
}

// First frame where the track starts to travel sideways; the words wait off screen until then.
static float StyleMeterTrackStartFrame(int track) {
	using namespace CrimsonStyleMeterAnim;
	if (track < 0) {
		return 0.0f;
	}
	for (int i = 1; i < kFrameCount; ++i) {
		if (kTracks[track].frames[i].dx != kTracks[track].frames[0].dx) {
			return static_cast<float>(i - 1);
		}
	}
	return 0.0f;
}

// Moves a sprite by the sample (y up) and stretches it sideways around its pivot.
static void ApplyStyleMeterSample(const CrimsonStyleMeterAnim::Sample& sample, float pivot, float unitPx, ImVec2& pos, ImVec2& size) {
	pos.x += (1.0f - sample.sx) * pivot * size.x + sample.dx * unitPx;
	pos.y -= sample.dy * unitPx;
	size.x *= sample.sx;
}

// Position / size transform of the style meter of a view (HUD.cpp); identity when none applies.
static TopLeftHudSync GetStyleMeterSync(int view) {
	TopLeftHudSync sync;
	HUD_StyleMeterTransform(view, ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y,
		sync.posScale, sync.scale, sync.offset.x, sync.offset.y);
	return sync;
}

// The style data each view shows: the view's own player, so every screen has its own rank meter and Stylish Pts.
static PlayerActorData* StyleMeterSourceActor(int view) {
	if (view >= 0 && activeConfig.Actor.enable) {
		if (auto* actorData = HudViewActor(view)) {
			return actorData;
		}
	}
	return HudViewActor(-1);
}

void StyleMeterWindowRank(
	int currentRank,
	ImTextureID fillTexture,
	ImTextureID bgTexture,
	ImTextureID bgHighlightTexture,
	ImTextureID textTexture,
	ImTextureID textHighlightTexture,
	uint32 auraColor,
	uint32 fillColor,
	uint32 textColor,
	ImVec2 windowPos = ImVec2(g_uiSize.x - (480.0 * scaleFactorY), 190.0f * scaleFactorY),
	bool sSStyle = false,
	bool sSSStyle = false,
	ImTextureID bgTexture2 = nullptr
) {
	// Use a static map to store animation state per rank (and per view)
	static std::unordered_map<int, StyleMeterAnimState> animStatesPerView[PLAYER_COUNT + 1];
	StyleMeterAnimState& state = animStatesPerView[s_styleView + 1][currentRank];
	int& prevGlobalStyleRank = prevGlobalStyleRanks[s_styleView + 1];

	// The animation runs until the flash has faded and the text (if it's the Crimson one) has landed.
	const float flashEnd = kVanillaLetters
		? (kVanillaFlashFrame - 1.0f + 1.0f / kVanillaFlashDecayPerFrame) / CrimsonStyleMeterAnim::kFramesPerSecond
		: kCrimsonFlashDuration;
	const float wordTail = (CrimsonStyleMeterAnim::kFrameCount - StyleMeterTrackStartFrame(CrimsonStyleMeterAnim::kRankTracks[currentRank - 1].word)) / CrimsonStyleMeterAnim::kFramesPerSecond;
	const float textEnd = kStyleTextDelay + (kVanillaText ? wordTail : kCrimsonTextAnimDuration);
	const float animEnd = (std::max)(flashEnd, textEnd);
	const float crimsonIntensity = currentRank >= 5 ? 1.5f : 1.0f; // how far the Crimson pop-in starts from

	float fillRatio = 0.0f;
	bool active = false;

	if (!fillTexture || !bgTexture || !textTexture || !textHighlightTexture)
		return;

	if (InGame() && !g_inGameCutscene) {
		if (auto* mainActorPtr = StyleMeterSourceActor(s_styleView)) {
			auto& mainActorData = *mainActorPtr;
			if (activeCrimsonConfig.CrimsonHudAddons.styleRanksMeter) {
				auto& styleData = mainActorData.styleData;
				if (styleData.rank == currentRank) {
					fillRatio = styleData.meter / 700.0f;
					active = fillRatio > 0.0f;
				}
			}
		}
	}

// 	if (g_styleMeterForceHidden) {
// 		active = false;
// 		fillRatio = 0.0f;
// 		state.animating = false;
// 	}

	if (activeCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode > 0) {
		if (currentRank < activeCrimsonGameplay.Gameplay.ExtraDifficulty.mustStyleMode) {
			auraColor = 0xccccccFF;
			fillColor = 0xccccccFF;
			textColor = 0xccccccFF;
		} else {
			auraColor = 0xfff727FF;
			fillColor = 0xfffdb9FF;
			textColor = 0xece400FF;
		}
	}

	float deltaTime = ImGui::GetIO().DeltaTime;
	float targetAlpha = active ? 1.0f : 0.0f;
	float fadeSpeed = 8.0f;
	state.fade.alpha = SmoothLerp(state.fade.alpha, targetAlpha, fadeSpeed, deltaTime);

	// Animation trigger: only when going up in rank (including rank 0 to rank 1)
	if (!state.prevActive && active && currentRank > prevGlobalStyleRank) {
		state.animTimer = 0.0f;
		state.animating = true;
		if constexpr (kVanillaLetters || kVanillaText) {
			state.fade.alpha = 1.0f; // vanilla shows the new rank fully opaque right away
		}
	}
	state.prevActive = active;

	// Update the global previous style rank if this rank is active
	// For rank transitions, set to 0 when no rank is active to allow rank 1 animation
	if (active) {
		prevGlobalStyleRank = currentRank;
	} else if (prevGlobalStyleRank == currentRank) {
		// When this rank becomes inactive, reset to 0 to allow proper rank 1 animation
		prevGlobalStyleRank = 0;
	}

	// --- Animation update ---
	if (state.animating) {
		state.animTimer += deltaTime;
		if (state.animTimer > animEnd)
			state.animating = false;
	}

	if (state.fade.alpha <= 0.01f && !state.animating)
		return;

	windowPos.x += 50.0f * scaleFactorY;

	// Per player placement (HUD.cpp): move / scale about the top-right corner of the player's screen or view. Everything
	// below is sized with the scale that includes it.
	const TopLeftHudSync styleSync = GetStyleMeterSync(s_styleView);
	windowPos = styleSync.Pos(windowPos);
	const float scaleFactorY = CrimsonGUI::scaleFactorY * styleSync.scale;

	ImVec2 baseMeterSize = ImVec2(301.0f * scaleFactorY * 0.95f, 303.0f * scaleFactorY * 0.95f);
	ImVec2 meterSize = ImVec2(baseMeterSize.x * kStyleMeterScale, baseMeterSize.y * kStyleMeterScale);
	ImColor white = { 1.0f, 1.0f, 1.0f, state.fade.alpha };
	ImVec4 colorHex = ImGui::ColorConvertU32ToFloat4(UI::SwapColorEndianness(auraColor));
	ImColor color = (colorHex);
	float h, s, v;
	ImGui::ColorConvertRGBtoHSV(color.Value.x, color.Value.y, color.Value.z, h, s, v);

	s = ImClamp(s * 1.0f, 0.0f, 1.0f);
	v = ImClamp(v * 1.3f, 0.0f, 1.0f);

	ImVec4 poppedColor;
	ImGui::ColorConvertHSVtoRGB(h, s, v, poppedColor.x, poppedColor.y, poppedColor.z);
	poppedColor.w = state.fade.alpha;

	// --- Flash color logic ---
	const float animFrames = state.animTimer * CrimsonStyleMeterAnim::kFramesPerSecond;
	float flashT = 0.0f;
	if constexpr (kVanillaLetters) {
		if (state.animating && animFrames + 1.0f >= kVanillaFlashFrame) {
			flashT = ImClamp(1.0f - (animFrames + 1.0f - kVanillaFlashFrame) * kVanillaFlashDecayPerFrame, 0.0f, 1.0f);
		}
	} else if (state.animating && state.animTimer < kCrimsonFlashDuration) {
		flashT = ImClamp(1.0f - (state.animTimer / kCrimsonFlashDuration), 0.0f, 1.0f);
	}
	ImVec4 poppedColorV = poppedColor;
	ImVec4 whiteV = ImVec4(1.0f, 1.0f, 1.0f, state.fade.alpha);
	ImVec4 flashBgV = ImLerp(poppedColorV, whiteV, flashT);
	ImColor flashBg(flashBgV);

	ImColor fillColorC = ImColor(ImGui::ColorConvertU32ToFloat4(UI::SwapColorEndianness(fillColor)));
	if constexpr (kVanillaLetters) {
		fillColorC = ImColor(ImLerp(fillColorC.Value, whiteV, flashT));
	} else if (state.animating && state.animTimer < kCrimsonAnimDuration) {
		fillColorC = ImColor(ImLerp(poppedColorV, whiteV, flashT));
	}
	fillColorC.Value.w = state.fade.alpha;

	ImColor highlightColor = white;

	float extraLeft = (g_uiSize.y - 100.0f * scaleFactorY);
	ImVec2 adjustedWindowPos = ImVec2(windowPos.x - extraLeft, windowPos.y);
	ImVec2 adjustedWindowSize = meterSize + ImVec2(g_uiSize.x, g_uiSize.y);

	ImGui::SetNextWindowPos(adjustedWindowPos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(adjustedWindowSize, ImGuiCond_Always);

	ImGui::Begin(HudViewWindowName("StyleMeter", s_styleView), nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoBackground);
	HudViewClipGuard meterClip(s_styleView);

	const auto& rankTracks = CrimsonStyleMeterAnim::kRankTracks[currentRank - 1];
	const float unitPx = kVanillaHudUnit * scaleFactorY;

	// Original Crimson pop-in: slides in from the right, shrinks from 2.8x, skewed and wobbling.
	float crimsonScale = 1.0f;
	float crimsonAngle = 0.0f;
	float crimsonSkewT = 1.0f;
	ImVec2 crimsonOffset(0.0f, 0.0f);
	if constexpr (!kVanillaLetters) {
		if (state.animating && state.animTimer < kCrimsonAnimDuration) {
			float t = ImClamp(state.animTimer / kCrimsonAnimDuration, 0.0f, 1.0f);

			auto easeInOut = [](float t) {
				return t < 0.5f ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) / 2.0f;
				};

			float phase1 = 0.55f;
			float centerDist = meterSize.x * crimsonIntensity;

			if (t < phase1) {
				float t1 = easeInOut(t / phase1);
				crimsonOffset.x = centerDist * (1.0f - t1);
				crimsonSkewT = t1 * 0.5f;
				crimsonScale = 2.8f - 1.2f * t1;
				crimsonAngle = (1.0f - t1) * 0.18f * sinf(t1 * 8.0f);
			} else {
				float t2 = easeInOut((t - phase1) / (1.0f - phase1));
				crimsonSkewT = 0.5f + t2 * 0.5f;
				crimsonScale = 1.6f - 0.6f * t2;
				crimsonAngle = (1.0f - t2) * 0.08f * sinf(t2 * 8.0f);
			}

			if (t > 0.96f) {
				float snapT = (t - 0.96f) / 0.04f;
				crimsonScale = ImLerp(crimsonScale, 1.0f, snapT);
				crimsonAngle = ImLerp(crimsonAngle, 0.0f, snapT);
				crimsonOffset.x = ImLerp(crimsonOffset.x, 0.0f, snapT);
				crimsonSkewT = ImLerp(crimsonSkewT, 1.0f, snapT);
			}
		}
	}

	struct LetterPose {
		ImVec2 pos;
		ImVec2 size;
		float angle;
		float skewT;
	};
	auto letterPose = [&](int track, ImVec2 restPos) {
		LetterPose pose = { restPos, meterSize, 0.0f, 1.0f };
		if constexpr (kVanillaLetters) {
			const auto sample = SampleStyleMeterTrack(state.animating ? track : -1, animFrames);
			ApplyStyleMeterSample(sample, kStyleLetterPivot, unitPx, pose.pos, pose.size);
		} else {
			pose.pos = restPos + crimsonOffset + meterSize * ((1.0f - crimsonScale) * 0.5f);
			pose.size = meterSize * crimsonScale;
			pose.angle = crimsonAngle;
			pose.skewT = crimsonSkewT;
		}
		return pose;
	};

	const ImVec2 bodyRestPos = ImVec2(ImGui::GetCursorScreenPos().x + extraLeft, ImGui::GetCursorScreenPos().y);
	const ImVec2 SSStyleRestPos = ImVec2(bodyRestPos.x - (50.0f * scaleFactorY * kStyleMeterScale), bodyRestPos.y + (50.0f * scaleFactorY * kStyleMeterScale));
	const ImVec2 SSSStyleRestPos = ImVec2(bodyRestPos.x - (100.0f * scaleFactorY * kStyleMeterScale), bodyRestPos.y + (20.0f * scaleFactorY * kStyleMeterScale));

	auto drawLetter = [&](const LetterPose& pose) {
		if (bgTexture2) {
			RenderSkewedTexture(bgTexture2, pose.pos, pose.size, flashBg, pose.angle, pose.skewT);
		}
		RenderSkewedMeterWithFill(fillTexture, pose.pos, pose.size, fillRatio, fillColorC, pose.angle, pose.skewT);
		RenderSkewedTexture(bgTexture, pose.pos, pose.size, flashBg, pose.angle, pose.skewT);
		RenderSkewedTexture(bgHighlightTexture, pose.pos, pose.size, highlightColor, pose.angle, pose.skewT);
	};

	if (sSSStyle) {
		drawLetter(letterPose(rankTracks.extraB, SSSStyleRestPos));
	}
	if (sSStyle || sSSStyle) {
		drawLetter(letterPose(rankTracks.extraA, SSStyleRestPos));
	}
	drawLetter(letterPose(rankTracks.letter, bodyRestPos));

	ImGui::End();

	// --- Text: vanilla clip or the original Crimson slide ---
	ImVec2 textSize = ImVec2(1000.0f * scaleFactorY * 0.55f * kStyleMeterScale, 243.0f * scaleFactorY * 0.55f * kStyleMeterScale);
	ImVec2 textWindowPos = ImVec2(windowPos.x + (194.0f * scaleFactorY * kStyleMeterScale), windowPos.y + (125.0f * scaleFactorY * kStyleMeterScale));
	ImVec4 textColorHex = ImGui::ColorConvertU32ToFloat4(UI::SwapColorEndianness(textColor));
	ImColor textColorC = (textColorHex);
	float hT, sT, vT;
	ImGui::ColorConvertRGBtoHSV(textColorC.Value.x, textColorC.Value.y, textColorC.Value.z, hT, sT, vT);

	sT = ImClamp(sT * 1.9f, 0.0f, 1.0f);
	vT = ImClamp(vT * 1.8f, 0.0f, 1.0f);

	ImVec4 poppedTextColor;
	ImGui::ColorConvertHSVtoRGB(hT, sT, vT, poppedTextColor.x, poppedTextColor.y, poppedTextColor.z);
	poppedTextColor.w = state.fade.alpha;
	if constexpr (kVanillaText) {
		poppedTextColor = ImLerp(poppedTextColor, whiteV, flashT);
	}

	// The vanilla word needs room to come in from the right and rise above its spot without getting clipped.
	const float wordTravelPx = kVanillaText ? kStyleWordMaxTravel * unitPx : 0.0f;
	const float wordRisePx = kVanillaText ? kStyleWordMaxRise * unitPx : 0.0f;
	textWindowPos.y -= wordRisePx;
	ImGui::SetNextWindowPos(textWindowPos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(textSize + ImVec2(50.0f + wordTravelPx, 50.0f + wordRisePx), ImGuiCond_Always);

	ImGui::Begin(HudViewWindowName("StyleMeterText", s_styleView), nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoBackground);
	HudViewClipGuard textClip(s_styleView);

	ImVec2 wordPos = ImGui::GetCursorScreenPos() + ImVec2(0.0f, wordRisePx);
	ImVec2 wordSize = textSize;
	if constexpr (kVanillaText) {
		// The vanilla word sits off screen until its clip starts it, so line that start up with the text delay.
		const float wordStartFrame = StyleMeterTrackStartFrame(rankTracks.word);
		const float wordFrames = animFrames - (kStyleTextDelay * CrimsonStyleMeterAnim::kFramesPerSecond - wordStartFrame);
		const auto wordSample = SampleStyleMeterTrack(state.animating ? rankTracks.word : -1, wordFrames);
		ApplyStyleMeterSample(wordSample, kStyleWordPivot, unitPx, wordPos, wordSize);
	} else {
		float textAnimT = 1.0f;
		if (state.animating) {
			if (state.animTimer > kStyleTextDelay) {
				float t = ImClamp((state.animTimer - kStyleTextDelay) / kCrimsonTextAnimDuration, 0.0f, 1.0f);
				textAnimT = t < 0.5f ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) / 2.0f;
			} else {
				textAnimT = 0.0f;
			}
		}
		wordPos.x += (1.0f - textAnimT) * -meterSize.x * 1.2f * crimsonIntensity;
	}
	RenderTexture(textTexture, wordPos, wordSize, poppedTextColor);
	RenderTexture(textHighlightTexture, wordPos, wordSize, white);

	ImGui::End();
}

static void StyleMeterWindowsView(int view) {
	s_styleView = view;
	// postponing this until we get better inCombat detection
// 	float deltaTime = ImGui::GetIO().DeltaTime;
// 	if (!InGame() || g_inGameCutscene) {
// 		g_styleMeterOutOfCombatTimer = 0.0f;
// 		g_styleMeterForceHidden = false;
// 	} else if (g_inCombat) {
// 		g_styleMeterOutOfCombatTimer = 0.0f;
// 		g_styleMeterForceHidden = false;
// 	} else {
// 		g_styleMeterOutOfCombatTimer += deltaTime;
// 		g_styleMeterForceHidden = g_styleMeterOutOfCombatTimer >= 3.0f;
// 	}

	CrimsonDetours::ToggleHideStyleRankHUD(activeCrimsonConfig.CrimsonHudAddons.styleRanksMeter); // Hide the original style rank HUD

	// D
	StyleMeterWindowRank(
		1,
		DStyleRankFillTexture->GetTexture(),
		DStyleRankBackgroundTexture->GetTexture(),
		DStyleRankBackgroundHighlightTexture->GetTexture(),
		DStyleRankTextTexture->GetTexture(),
		DStyleRankTextHighlightTexture->GetTexture(),
		0x1f5d8aFF,
		0xFFFFFFFF,
		0x93beb9FF,
		ImVec2(g_uiSize.x - (480.0 * scaleFactorY), 190.0f * scaleFactorY),
		false,
		false,
		DStyleRankBackground2Texture->GetTexture()
	);

	// C
	StyleMeterWindowRank(
		2,
		CStyleRankFillTexture->GetTexture(),
		CStyleRankBackgroundTexture->GetTexture(),
		CStyleRankBackgroundHighlightTexture->GetTexture(),
		CStyleRankTextTexture->GetTexture(),
		CStyleRankTextHighlightTexture->GetTexture(),
		0x2d6a4eFF,
		0xFFFFFFFF,
		0x8de7c9FF,
		ImVec2(g_uiSize.x - (480.0 * scaleFactorY), 190.0f * scaleFactorY),
		false,
		false,
		CStyleRankBackground2Texture->GetTexture()
	);

	// B
	StyleMeterWindowRank(
		3,
		BStyleRankFillTexture->GetTexture(),
		BStyleRankBackgroundTexture->GetTexture(),
		BStyleRankBackgroundHighlightTexture->GetTexture(),
		BStyleRankTextTexture->GetTexture(),
		BStyleRankTextHighlightTexture->GetTexture(),
		0x887018FF,
		0xFFFFFFFF,
		0xd8cb78FF,
		ImVec2(g_uiSize.x - (480.0 * scaleFactorY), 190.0f * scaleFactorY),
		false,
		false,
		BStyleRankBackground2Texture->GetTexture()
	);

	// A
	StyleMeterWindowRank(
		4,
		AStyleRankFillTexture->GetTexture(),
		AStyleRankBackgroundTexture->GetTexture(),
		AStyleRankBackgroundHighlightTexture->GetTexture(),
		AStyleRankTextTexture->GetTexture(),
		AStyleRankTextHighlightTexture->GetTexture(),
		0xbb5b10FF,
		0xFFFFFFFF,
		0xdea264FF,
		ImVec2(g_uiSize.x - (480.0 * scaleFactorY), 190.0f * scaleFactorY),
		false,
		false,
		AStyleRankBackground2Texture->GetTexture()
	);

	// S
	StyleMeterWindowRank(
		5,
		SStyleRankFillTexture->GetTexture(),
		SStyleRankBackgroundTexture->GetTexture(),
		SStyleRankBackgroundHighlightTexture->GetTexture(),
		SStyleRankTextTexture->GetTexture(),
		SStyleRankTextHighlightTexture->GetTexture(),
		0x97418cFF,
		0xFFFFFFFF,
		0xdb86d4FF,
		ImVec2(g_uiSize.x - (480.0 * scaleFactorY), 190.0f * scaleFactorY),
		false,
		false,
		SStyleRankBackground2Texture->GetTexture()
	);

	// SS
	StyleMeterWindowRank(
		6,
		SSStyleRankFillTexture->GetTexture(),
		SSStyleRankBackgroundTexture->GetTexture(),
		SSStyleRankBackgroundHighlightTexture->GetTexture(),
		SSStyleRankTextTexture->GetTexture(),
		SSStyleRankTextHighlightTexture->GetTexture(),
		0x632881FF,
		0xFFFFFFFF,
		0xb303ceFF,
		ImVec2(g_uiSize.x - (480.0 * scaleFactorY), 190.0f * scaleFactorY),
		true,
		false,
		SSStyleRankBackground2Texture->GetTexture()
	);

	// SSS
	StyleMeterWindowRank(
		7,
		SSSStyleRankFillTexture->GetTexture(),
		SSSStyleRankBackgroundTexture->GetTexture(),
		SSSStyleRankBackgroundHighlightTexture->GetTexture(),
		SSSStyleRankTextTexture->GetTexture(),
		SSSStyleRankTextHighlightTexture->GetTexture(),
		0x82141aFF,
		0xf6bbadFF,
		0xeb0024FF,
		ImVec2(g_uiSize.x - (480.0 * scaleFactorY), 190.0f * scaleFactorY),
		true,
		true,
		SSSStyleRankBackground2Texture->GetTexture()
	);
}


void StyleMeterWindows() {
	if (activeCrimsonConfig.HudOptions.hideStyleMeter) {
		return;
	}
	ForEachHudView(StyleMeterWindowsView);
	s_styleView = -1;
}

static void StylishPointsWindowView(int view, float stylishPtsFadeAlpha, bool outOfCombatDone) {
	auto* mainActorPtr = StyleMeterSourceActor(view);
	if (!mainActorPtr) return;
	auto& mainActorData = *mainActorPtr;
	ImVec2 windowPos = ImVec2(g_uiSize.x - (320.0f * scaleFactorY), 395.0f * scaleFactorY);
	ImVec2 windowPosClassic = ImVec2(g_uiSize.x - (415.0f * scaleFactorY), 290.0f * scaleFactorY);
	ImVec2 windowSize = ImVec2(301.0f * 0.95f, 303.0f * scaleFactorY * 0.95f);
	float extraLeft = (g_uiSize.y - 100.0f * scaleFactorY);
	ImVec2 adjustedWindowPos = !activeCrimsonConfig.CrimsonHudAddons.styleRanksMeter ? ImVec2(windowPosClassic.x, windowPosClassic.y) 
		: ImVec2(windowPos.x, windowPos.y);
	ImVec2 adjustedWindowSize = windowSize + ImVec2(g_uiSize.x, g_uiSize.y); 

	// Same per player placement as the rank meter (it is bound to it); sized with the scale that includes it.
	const TopLeftHudSync styleSync = GetStyleMeterSync(view);
	adjustedWindowPos = styleSync.Pos(adjustedWindowPos);
	const float scaleFactorY = CrimsonGUI::scaleFactorY * styleSync.scale;

	auto stylePoints = (mainActorData.styleData.quotient * 100.0f);

	// Animation state for stylish points text, one per view
	struct State {
		float animTimer = 0.0f;
		bool animating = false;
		bool wasVisible = false;
		float prevStylePoints = 0.0f;
	};
	static State states[PLAYER_COUNT + 1];
	State& state = states[view + 1];
	float& animTimer = state.animTimer;
	bool& animating = state.animating;
	bool& wasVisible = state.wasVisible;
	float& prevStylePoints = state.prevStylePoints;

	if (outOfCombatDone) {
		wasVisible = false;
		animTimer = 0.0f;
		animating = true;
		return;
	}
	if (mainActorData.styleData.rank <= 0 || stylePoints <= 0 
		|| !InGame() || g_inGameCutscene || !activeCrimsonConfig.CrimsonHudAddons.stylishPtsCounter) {
		wasVisible = false;
		animTimer = 0.0f;
		animating = true;
		return;
	}

	// Animation constants
	const float delayDuration = 0.3f; // 1 second delay
	const float animDuration = 0.13f; // 130ms
	const float totalDuration = delayDuration + animDuration;
	
	// Check if we should start animation (when stylePoints changes or first appears)
	bool currentlyVisible = (mainActorData.styleData.rank > 0 && stylePoints > 0);
	if (currentlyVisible && (!wasVisible)) {
		animTimer = 0.0f;
		animating = true;
	}
	wasVisible = currentlyVisible;
	prevStylePoints = stylePoints;

	// Update animation timer
	if (animating) {
		animTimer += ImGui::GetIO().DeltaTime;
		if (animTimer >= totalDuration) {
			animTimer = totalDuration;
			animating = false;
		}
	}

	// EaseInOutCirc function
	auto easeInOutCirc = [](float t) -> float {
		if (t < 0.5f) {
			return 0.5f * (1.0f - sqrtf(1.0f - 4.0f * t * t));
		} else {
			return 0.5f * (sqrtf(1.0f - powf(-2.0f * t + 2.0f, 2.0f)) + 1.0f);
		}
	};

	// Calculate animation progress and offset
	float progress = 0.0f;
	if (animating) {
		if (animTimer < delayDuration) {
			// During delay phase, progress stays at 0
			progress = 0.0f;
		} else {
			// During animation phase, calculate progress from 0 to 1
			float animPhaseTimer = animTimer - delayDuration;
			progress = easeInOutCirc(animPhaseTimer / animDuration);
		}
	} else {
		progress = 1.0f;
	}
	float animOffset = (1.0f - progress) * 500.0f * scaleFactorY; // Start from right (positive offset)

	ImGui::SetNextWindowPos(adjustedWindowPos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(adjustedWindowSize, ImGuiCond_Always);

	ImGui::Begin(HudViewWindowName("StylishPointsWindow", view), nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoBackground);
	HudViewClipGuard stylishClip(view);

	
	float fontSize = 44.0f;
	ImGui::SetWindowFontScale(scaleFactorY);
	
	// Draw "Stylish PTS: " with red outline
	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[fontSize * 0.75f]);
	ImVec2 cursorPos = ImGui::GetCursorScreenPos();
	ImDrawList* drawList = ImGui::GetWindowDrawList();

	ImGui::SetCursorScreenPos(ImVec2(cursorPos.x, cursorPos.y + (02.0f * scaleFactorY)));

	ImVec2 textPos = ImGui::GetCursorScreenPos();
	textPos.x += animOffset; // Apply animation offset
	
	// Draw red outline 
	const char* stylishText = "Stylish PTS: ";
	ImU32 outlineColor = ImColor(0.49f, 0.0f, 0.0f, stylishPtsFadeAlpha); // #7f0000; 
	ImU32 textColor = ImColor(1.0f, 1.0f, 1.0f, stylishPtsFadeAlpha); 
	float outlineThickness = 1.0f;
	
	// Draw outline by rendering text multiple times with slight offsets
	for (int x = -outlineThickness; x <= outlineThickness; x++) {
		for (int y = -outlineThickness; y <= outlineThickness; y++) {
			if (x == 0 && y == 0) continue; // Skip center position
			drawList->AddText(ImVec2(textPos.x + x, textPos.y + y), outlineColor, stylishText);
		}
	}
	// Draw main text on top
	drawList->AddText(textPos, textColor, stylishText);
	
	// Calculate text width for positioning
	ImVec2 textSize = ImGui::CalcTextSize(stylishText);
	ImGui::SetCursorScreenPos(ImVec2(textPos.x + textSize.x, textPos.y - (02.0f * scaleFactorY)));
	ImGui::PopFont();
	
	// Draw stylePoints with red outline
	ImGui::PushFont(UI::g_ImGuiFont_RedOrbRusso[fontSize]);
	ImVec2 textPos2 = ImGui::GetCursorScreenPos();
	ImVec2 pointsTextPos = ImVec2(textPos2.x + animOffset, textPos2.y); // Apply animation offset to points text
	
	// Format the stylePoints text
	char pointsText[32];
	snprintf(pointsText, sizeof(pointsText), "%.0f", stylePoints);
	
	// Draw red outline for stylePoints
	ImGui::PushFont(UI::g_ImGuiFont_RedOrbRussoBackdrop[fontSize]);
	drawList->AddText(pointsTextPos, outlineColor, pointsText);
	ImGui::PopFont();
	// Draw main text on top
	drawList->AddText(pointsTextPos, textColor, pointsText);
	
	ImGui::PopFont();
	ImGui::End();
}

// The out of combat fade is global (combat is), so it advances once per frame here, not once per view.
void StylishPointsWindow() {
	float deltaTime = ImGui::GetIO().DeltaTime;
	if (!InGame() || g_inGameCutscene) {
		g_stylishPtsOutOfCombatTimer = 0.0f;
	} else if (g_inCombat) {
		g_stylishPtsOutOfCombatTimer = 0.0f;
	} else {
		g_stylishPtsOutOfCombatTimer += deltaTime;
	}
	const float stylishPtsStayDuration = 3.5f;
	const float stylishPtsFadeDuration = 2.0f;
	float stylishPtsFadeAlpha = 1.0f;
	if (g_stylishPtsOutOfCombatTimer > stylishPtsStayDuration) {
		float fadeT = (g_stylishPtsOutOfCombatTimer - stylishPtsStayDuration) / stylishPtsFadeDuration;
		stylishPtsFadeAlpha = ImClamp(1.0f - fadeT, 0.0f, 1.0f);
	}
	const bool outOfCombatDone = g_stylishPtsOutOfCombatTimer >= stylishPtsStayDuration + stylishPtsFadeDuration;

	ForEachHudView([&](int view) { StylishPointsWindowView(view, stylishPtsFadeAlpha, outOfCombatDone); });
}

void MissionTimerDisplay() {
	auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!(pool_10222 && pool_10222[3])) return;
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(pool_10222[3]);
	auto name_10723 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_10723) return;
	auto& missionData = *reinterpret_cast<MissionData*>(name_10723);
	auto  pool_10298 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E10);
	if (!pool_10298 || !pool_10298[8]) return;
	auto& eventData = *reinterpret_cast<EventData*>(pool_10298[8]);
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

	auto& config = activeCrimsonConfig.CrimsonHudAddons.missionTimerDisplay;

	// Display conditions
	if (eventData.event != EVENT::MAIN ||
		g_inGameCutscene ||
		config == MISSIONTIMERDISPLAY::OFF ||
		(config == MISSIONTIMERDISPLAY::ONLY_IN_BP && sessionData.mission != MISSION::BLOODY_PALACE)) {
		return;
	}

	// Centred on the screen (display size, whatever the mode): the text width is measured at its final size.
	const ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	ImVec2 windowSize = ImVec2(301.0f * scaleFactorY * 0.95f, 303.0f * scaleFactorY * 0.95f);

	// Convert shown missionTimer to hours, minutes, seconds
	unsigned int hours = (unsigned int)(g_missionTimer / 3600.0f);
	unsigned int minutes = (unsigned int)(fmod(g_missionTimer, 3600.0f) / 60.0f);
	unsigned int seconds = (unsigned int)fmod(g_missionTimer, 60.0f);

	float fontSize = 44.0f;
	ImGui::PushFont(UI::g_ImGuiFont_RedOrbRusso[fontSize * 0.9f]);
	char timeText[32];
	snprintf(timeText, sizeof(timeText), "%02u:%02u:%02u", hours, minutes, seconds);

	ImVec2 adjustedWindowSize = windowSize + displaySize;

	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
	ImGui::SetNextWindowSize(adjustedWindowSize, ImGuiCond_Always);

	ImGui::Begin("MissionTimerDisplayWindow", nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoBackground);

	ImGui::SetWindowFontScale(scaleFactorY);

	ImDrawList* drawList = ImGui::GetWindowDrawList();

	const float textWidth = ImGui::CalcTextSize(timeText).x;
	ImVec2 textPos = ImVec2(displaySize.x * 0.5f - textWidth * 0.5f, 12.0f * scaleFactorY);
	ImU32 outlineColor = IM_COL32(100, 10, 10, 255); // #500812
	ImU32 textColor = IM_COL32(255, 255, 255, 255);
	float outlineThickness = 1.0f;

	// Draw red backdrop on the background
	ImGui::PushFont(UI::g_ImGuiFont_RedOrbRussoBackdrop[fontSize * 0.9]);
	drawList->AddText(textPos, outlineColor, timeText);
	ImGui::PopFont();
	// Draw main text on top
	drawList->AddText(textPos, textColor, timeText);

	ImGui::PopFont();
	ImGui::End();
}


void DrawRotatedImage(ImTextureID tex_id, ImVec2 pos, ImVec2 size, float angle, ImU32 color, bool mirrorX = false) {
	ImVec2 center = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);

	float cos_theta = cosf(angle);
	float sin_theta = sinf(angle);

	ImVec2 uvs[4] = {
		ImVec2(0.0f, 0.0f),
		ImVec2(1.0f, 0.0f),
		ImVec2(1.0f, 1.0f),
		ImVec2(0.0f, 1.0f)
	};

	ImVec2 points[4];
	for (int i = 0; i < 4; i++) {
		ImVec2 p = ImVec2(
			(uvs[i].x - 0.5f) * size.x,
			(uvs[i].y - 0.5f) * size.y
		);

		points[i] = ImVec2(
			cos_theta * p.x - sin_theta * p.y,
			sin_theta * p.x + cos_theta * p.y
		) + center;
	}

	if (mirrorX) {
		for (int i = 0; i < 4; i++) {
			uvs[i].x = 1.0f - uvs[i].x;
		}
	}

	ImGui::GetWindowDrawList()->AddImageQuad(
		tex_id,
		points[0], points[1], points[2], points[3],
		uvs[0], uvs[1], uvs[2], uvs[3],
		color
	);
}


static float PieEndAngle(float angle, float fill, bool reverseFill) {
	const float startAngle = -IM_PI / 2.0f + angle;
	return reverseFill ? startAngle + fill * 2.0f * IM_PI : startAngle - fill * 2.0f * IM_PI;
}

void DrawRotatedImagePie(ImTextureID tex_id, ImVec2 pos, ImVec2 size, float angle, ImU32 color, float fill, bool reverseFill = false) {
	if (fill <= 0.0f) return;
	if (fill >= 1.0f) {
		DrawRotatedImage(tex_id, pos, size, angle, color);
		return;
	}

	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	ImVec2 center = ImVec2(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);

	const int NUM_SEGMENTS = 64;
	int arc_segments = std::max(1, (int)(NUM_SEGMENTS * fill));

	float rx = size.x * 0.5f;
	float ry = size.y * 0.5f;

	const float start_angle = -IM_PI / 2.0f + angle;
	const float end_angle = PieEndAngle(angle, fill, reverseFill);

	for (int i = 0; i < arc_segments; ++i) {
		float t0 = (float)i / arc_segments;
		float t1 = (float)(i + 1) / arc_segments;
		float theta0 = start_angle + t0 * (end_angle - start_angle);
		float theta1 = start_angle + t1 * (end_angle - start_angle);

		ImVec2 p0 = center;
		ImVec2 p1 = ImVec2(center.x + cosf(theta0) * rx, center.y + sinf(theta0) * ry);
		ImVec2 p2 = ImVec2(center.x + cosf(theta1) * rx, center.y + sinf(theta1) * ry);

		ImVec2 uv0(0.5f, 0.5f);
		ImVec2 uv1(0.5f + 0.5f * cosf(theta0), 0.5f + 0.5f * sinf(theta0));
		ImVec2 uv2(0.5f + 0.5f * cosf(theta1), 0.5f + 0.5f * sinf(theta1));

		draw_list->AddImageQuad(
			tex_id,
			p0, p1, p2, p0,
			uv0, uv1, uv2, uv0,
			color
		);
	}
}

// Tip marker for the pie rings. The art points down, so turn the full frame until it sits where the fill ends.
static void DrawLockOnLint(ImVec2 ringPos, ImVec2 ringSize, float ringAngle, float fill, ImVec4 ringColor, float whiteness, bool reverseFill = false) {
	if (!LockOnLintTexture || !LockOnLintCoreTexture
		|| !LockOnLintTexture->IsValid() || !LockOnLintCoreTexture->IsValid()) {
		return;
	}
	if (!(reverseFill ? fill >= 0.0f : fill > 0.0f)) {
		return;
	}
	fill = ImMin(fill, 1.0f);
	if (HUD_LockOnDebug().lintOnlyBelowFull && fill >= 0.9999f) {
		return;
	}

	const float endAngle = PieEndAngle(ringAngle, fill, reverseFill);
	const float rotation = endAngle - IM_PI / 2.0f;

	// Art head sits at 0.8955 of the half size, pull it in onto the ring's centreline.
	const float shift = (HUD_LockOnDebug().lintRadius - 0.8955f) * ringSize.x * 0.5f;
	const ImVec2 lintPos(ringPos.x + cosf(endAngle) * shift, ringPos.y + sinf(endAngle) * shift);

	const ImVec4 tint(
		ringColor.x + (1.0f - ringColor.x) * whiteness,
		ringColor.y + (1.0f - ringColor.y) * whiteness,
		ringColor.z + (1.0f - ringColor.z) * whiteness,
		ringColor.w);

	DrawRotatedImage(LockOnLintTexture->GetTexture(), lintPos, ringSize, rotation,
		ImColor(tint.x, tint.y, tint.z, ringColor.w), reverseFill);
	// Pale halo between the streak and the white dot.
	if (LockOnLintMidTexture && LockOnLintMidTexture->IsValid()) {
		const ImVec4 midTint(
			tint.x + (1.0f - tint.x) * 0.55f,
			tint.y + (1.0f - tint.y) * 0.55f,
			tint.z + (1.0f - tint.z) * 0.55f,
			ringColor.w);
		DrawRotatedImage(LockOnLintMidTexture->GetTexture(), lintPos, ringSize, rotation,
			ImColor(midTint.x, midTint.y, midTint.z, midTint.w), reverseFill);
	}
	DrawRotatedImage(LockOnLintCoreTexture->GetTexture(), lintPos, ringSize, rotation,
		ImColor(1.0f, 1.0f, 1.0f, ringColor.w), reverseFill);
}

// The Crimson counter shows exactly when the vanilla one is drawn. DrawUILayers_sub_140326870 only draws UI objects whose
// byte +0x5D is set; UpdateCWorkEntities_sub_1403265A0 clears it every frame and CUIDCockpit00_Tick_sub_14027DEA0 marks it
// again (MarkUIObjectVisible_sub_140326C80), except while the HUD is hidden (pause, events: PlayerActorPool+0x12).
// DrawCUIDCockpit00_sub_14027F1F0 then leaves the counter out during the credits (PlayerActorPool+0x11).
static const byte8* VanillaCockpitMarkedVisible() {
	constexpr size_t UI_OBJECT_VISIBLE = 0x5D;
	constexpr size_t POOL_COCKPIT00    = 0x1B070 - 0x180; // CSceneGameMain+0x1B070, the pool sits at +0x180

	auto pool = *reinterpret_cast<const byte8* const*>(appBaseAddr + 0xC90E28);
	if (g_scene != SCENE::GAME || !pool) {
		return nullptr;
	}
	auto cockpit = *reinterpret_cast<const byte8* const*>(pool + POOL_COCKPIT00);
	if (!cockpit || cockpit[UI_OBJECT_VISIBLE] != 1) {
		return nullptr;
	}
	return cockpit;
}

// Hide Main HUD (dmc3.exe+27E59C) jumps over the cockpit's MarkUIObjectVisible_sub_140326C80 call, so check what that
// call is gated on instead: the HUD not being hidden (PlayerActorPool+0x12).
static bool CockpitShownForDanteHUD2() {
	if (VanillaCockpitMarkedVisible()) {
		return true;
	}
	if (!activeCrimsonConfig.HudOptions.hideMainHUD || g_scene != SCENE::GAME) {
		return false;
	}
	auto pool = *reinterpret_cast<const byte8* const*>(appBaseAddr + 0xC90E28);
	return pool && !pool[0x12];
}

static bool VanillaRedOrbCounterDrawn() {
	constexpr size_t COCKPIT_ACTOR     = 0x6880; // set for a cockpit bound to a specific actor
	constexpr size_t POOL_CREDITS      = 0x11;

	auto cockpit = VanillaCockpitMarkedVisible();
	if (!cockpit) {
		return false;
	}
	auto pool = *reinterpret_cast<const byte8* const*>(appBaseAddr + 0xC90E28);
	if (*reinterpret_cast<const uintptr_t*>(cockpit + COCKPIT_ACTOR) == 0 && pool[POOL_CREDITS]) {
		return false;
	}
	return true;
}

void RedOrbCounterWindow() {
	assert(RedOrbTexture);

	auto name_7058 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_7058) {
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(name_7058);
	if (g_inGameCutscene) {
		return;
	}

	auto name_80 = *reinterpret_cast<byte8**>(appBaseAddr + 0xCF2680);
	if (!name_80) {
		return;
	}
	auto& hudData = *reinterpret_cast<HUDData*>(name_80);
	auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	// This element is mandatory for non-vanilla modes
// 	if (activeCrimsonGameplay.GameMode.preset >= GAMEMODEPRESETS::STYLE_SWITCHER) {
// 		activeCrimsonConfig.CrimsonHudAddons.redOrbCounter = true;
// 		queuedCrimsonConfig.CrimsonHudAddons.redOrbCounter = true;
// 	}

	// In splitscreen the game's own counter is left out of every view; this counter stands in for it (vanilla orb
	// texture when the Crimson addon is off).
	const bool standIn = CrimsonSplitscreen::ViewCount() >= 2;
	const bool crimsonCounter = activeCrimsonConfig.CrimsonHudAddons.redOrbCounter;
	if (activeCrimsonConfig.HudOptions.hideMainHUD || (!crimsonCounter && !standIn)) {
		CrimsonDetours::RerouteRedOrbsCounterAlpha(false, crimsonHud.redOrbAlpha);
		CrimsonPatches::SetRebOrbCounterDurationTillFadeOut(false, 90);
		return;
	}

	// Set up Rerouting Alpha to our Red Orb Counter
	hudData.orbsCountAlpha = 0;
	CrimsonDetours::RerouteRedOrbsCounterAlpha(true, crimsonHud.redOrbAlpha);
	CrimsonPatches::SetRebOrbCounterDurationTillFadeOut(true, crimsonHud.redOrbAlphaDurationToAlpha);

	if (!VanillaRedOrbCounterDrawn()) {
		return;
	}

	// Get the current display size
	ImVec2 displaySize = ImGui::GetIO().DisplaySize;

	// Placement from the debug windows (HUD.cpp): scale around the top-right corner, offset from the default place.
	float placementScale = 1.0f, placementX = 0.0f, placementY = 0.0f;
	HUD_RedOrbCrimsonPlacement(placementScale, placementX, placementY, displaySize.y);
	const float scaleFactorY = CrimsonGUI::scaleFactorY * placementScale;
	const float scaleFactorX = CrimsonGUI::scaleFactorX * placementScale;

	// Define the orb count and cap it at 999999
	int orbCount = (std::min)(999999, (int)missionData.redOrbs);
	std::string orbCountStr = std::to_string(orbCount);

	// Adjust the font size and the proportional texture size
	float fontSize = 44.0f;

	// previously 142x200 -> 43x61; now 178x250 -> 54x76 to make space for the glow.
	float textureBaseSizeX = 54.0f;
	float textureBaseSizeY = 76.0f;
	float textureWidth = textureBaseSizeX * scaleFactorY;
	float textureHeight = textureBaseSizeY * scaleFactorY;
	float centerX = textureWidth / 2.0f;
	float centerY = textureHeight / 2.0f;

	// Define the window size and position
	ImVec2 windowSize = ImVec2(300.0f * scaleFactorX, 100.0f * scaleFactorY);
	float edgeOffsetX = 38.0f * scaleFactorY;
	float edgeOffsetY = 30.0f * scaleFactorY;
	ImVec2 windowPos = ImVec2(displaySize.x - windowSize.x - edgeOffsetX + placementX, edgeOffsetY + placementY);

	ImGui::SetNextWindowSize(windowSize);
	ImGui::SetNextWindowPos(windowPos);
	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	ImGui::Begin("RedOrbWindow", nullptr, windowFlags);

	// Set the color with alpha for the Red Orb texture
	float alpha = crimsonHud.redOrbAlpha / 127.0f;
	ImColor colorWithAlpha(1.0f, 1.0f, 1.0f, alpha);

	// Adjust the text position
	ImGui::SetWindowFontScale(scaleFactorY);
	ImGui::PushFont(UI::g_ImGuiFont_RedOrbRusso[fontSize]);
	ImVec2 textSize = ImGui::CalcTextSize(orbCountStr.c_str(), nullptr, true);
	ImVec2 textPos = ImVec2(windowSize.x - textSize.x - 74.0f * scaleFactorY, (windowSize.y - textSize.y) / 2);

	// Correct the texture position by considering the window's screen position
	ImVec2 texturePos = ImVec2(windowPos.x + textPos.x - textureWidth - 5.916f * scaleFactorY, windowPos.y + (windowSize.y - textureHeight) / 2);

	static auto* redOrbGameMode = RedOrbCrimsonTexture;
	switch (activeCrimsonGameplay.GameMode.preset) {
	case(GAMEMODEPRESETS::VANILLA):
		redOrbGameMode = RedOrbVanillaTexture;
		break;
	case(GAMEMODEPRESETS::STYLE_SWITCHER):
		redOrbGameMode = RedOrbStyleSwitcherTexture;
		break;
	case(GAMEMODEPRESETS::CRIMSON):
		redOrbGameMode = RedOrbCrimsonTexture;
		break;
	case(GAMEMODEPRESETS::CUSTOM):
		redOrbGameMode = RedOrbCustomTexture;
		break;
	default:
		redOrbGameMode = RedOrbCrimsonTexture;
		break;
	}

	// Stand-in for the vanilla counter: the vanilla orb.
	if (!crimsonCounter && RedOrbVanillaTexture) {
		redOrbGameMode = RedOrbVanillaTexture;
	}

	// Render the texture or a white square if the texture is not valid
	if (redOrbGameMode->IsValid()) {
		ImGui::GetWindowDrawList()->AddImage(redOrbGameMode->GetTexture(), texturePos, ImVec2(texturePos.x + textureWidth, texturePos.y + textureHeight), ImVec2(0, 0), ImVec2(1, 1), colorWithAlpha);
	}
	else {
		ImGui::GetWindowDrawList()->AddRectFilled(texturePos, ImVec2(texturePos.x + textureWidth, texturePos.y + textureHeight), ImColor(1.0f, 1.0f, 1.0f, alpha));
	}

	// Render the orb count text with a red shadow using AddText
	ImDrawList* drawList = ImGui::GetWindowDrawList();
	ImFont* font = UI::g_ImGuiFont_RedOrbRusso[fontSize];
	ImFont* backdropFont = UI::g_ImGuiFont_RedOrbRussoBackdrop[fontSize];
	ImVec2 screenTextPos = ImGui::GetWindowPos() + textPos;

	// Shadow offset and color
	ImVec2 shadowOffset = ImVec2(2.0f * scaleFactorY, 2.0f * scaleFactorY);
	ImU32 shadowColor = IM_COL32(100, 10, 10, 255 * alpha); // #500812
	

	// Main text color
	//ImU32 mainColor = ImColor(0.83f, 0.85f, 0.858f, alpha); // #D5D9DB
	ImU32 mainColor = ImColor(1.0f, 1.0f, 1.0f, alpha); // Pure White

	// Draw shadow
	drawList->AddText(backdropFont, fontSize * scaleFactorY, screenTextPos, shadowColor, orbCountStr.c_str());
	// Draw main text
	drawList->AddText(font, fontSize * scaleFactorY, screenTextPos, mainColor, orbCountStr.c_str());

	ImGui::PopFont();
	ImGui::End();
}

void CheatsHUDIndicatorWindow() {
	auto name_7058 = *reinterpret_cast<byte8**>(appBaseAddr + 0xC90E30);
	if (!name_7058) {
		return;
	}
	auto& missionData = *reinterpret_cast<MissionData*>(name_7058);
	if (!(InGame() && !g_inGameCutscene)) {
		return;
	}
	if (activeCrimsonConfig.HudOptions.hideMainHUD) {
		return;
	}

	auto name_80 = *reinterpret_cast<byte8**>(appBaseAddr + 0xCF2680);
	if (!name_80) {
		return;
	}
	auto& hudData = *reinterpret_cast<HUDData*>(name_80);
	auto pool_10222 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_10222 || !pool_10222[3]) {
		return;
	}

	// Shown and faded with the red orb counter; the vanilla counter keeps its own alpha when the Crimson one is off.
	if (!VanillaRedOrbCounterDrawn()) {
		return;
	}
	const bool crimsonCounter = activeCrimsonConfig.CrimsonHudAddons.redOrbCounter || CrimsonSplitscreen::ViewCount() >= 2;
	const float counterAlpha = (crimsonCounter ? crimsonHud.redOrbAlpha : hudData.orbsCountAlpha) / 127.0f;
	if (counterAlpha <= 0.0f) {
		return;
	}

	// The labels belong to the Crimson red orb counter: same scale (about the top-right corner) and offset from the debug
	// windows (HUD.cpp), so they move and scale with it as one thing.
	float placementScale = 1.0f, placementX = 0.0f, placementY = 0.0f;
	HUD_RedOrbCrimsonPlacement(placementScale, placementX, placementY, ImGui::GetIO().DisplaySize.y);
	const float scaleFactorY = CrimsonGUI::scaleFactorY * placementScale;
	const float scaleFactorX = CrimsonGUI::scaleFactorX * placementScale;
	const float scaledFontSize = CrimsonGUI::scaledFontSize * placementScale;

	auto CheatIndicatorWindow = [&](ImVec2 windowSize, ImVec2 windowPos, std::vector<uint8> cheatIndices, const char* label) {
		// Define the window size and position
		float edgeOffsetX = 0.0f * scaleFactorY;
		float edgeOffsetY = 15.0f * scaleFactorY;
		auto& currentGameMode = activeCrimsonGameplay.GameMode.preset;

		ImGui::SetNextWindowSize(windowSize);
		ImGui::SetNextWindowPos(windowPos);
		ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

		// Adjust the font size and the proportional texture size
		float fontSize = 18.0f;

		ImGui::Begin(label, nullptr, windowFlags);
		const float alpha = (std::min)(counterAlpha, 1.0f);
		ImGui::SetWindowFontScale(scaleFactorY);
		ImGui::PushFont(UI::g_ImGuiFont_Benguiat[fontSize]);

		// Prepare button and text colors with alpha
		ImVec4 buttonColor = ImColor(UI::SwapColorEndianness(gameModeData.colors[currentGameMode]));
		buttonColor.w *= alpha;
		ImVec4 textColor = (currentGameMode <= 1)
			? ImColor(UI::SwapColorEndianness(0x151515FF))
			: ImColor(UI::SwapColorEndianness(0xFFFFFFFF));
		textColor.w *= alpha;
		ImVec4 borderColor = ImGui::GetStyleColorVec4(ImGuiCol_Border);
		borderColor.w *= alpha;
		ImGui::PushStyleColor(ImGuiCol_Border, borderColor);
		ImGui::PushStyleColor(ImGuiCol_Button, buttonColor);
		ImGui::PushStyleColor(ImGuiCol_Text, textColor);

		// Prepare the list of cheats to show in this window
		std::vector<uint8> cheatsToShow;
		for (auto cheatIdx : cheatIndices) {
			// Only show if this cheat is currently active
			if (std::find(gameModeData.currentlyUsedCheats.begin(), gameModeData.currentlyUsedCheats.end(), cheatIdx) != gameModeData.currentlyUsedCheats.end()) {
				cheatsToShow.push_back(cheatIdx);
			}
		}

		// Calculate total width of all buttons and spacing
		float totalButtonsWidth = 0.0f;
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f * scaledFontSize);
		float spacing = ImGui::GetStyle().ItemSpacing.x * scaleFactorY;
		std::vector<ImVec2> btnSizes;
		for (size_t i = 0; i < cheatsToShow.size(); ++i) {
			auto cheat = cheatsToShow[i];
			const std::string& btnLabel = gameModeData.cheatsNames[cheat];
			ImVec2 btnSize = ImGui::CalcTextSize(btnLabel.c_str());
			btnSize.x += ImGui::GetStyle().FramePadding.x * 2.0f * scaleFactorY;
			btnSize.y += ImGui::GetStyle().FramePadding.y * 2.0f * scaleFactorY;
			btnSizes.push_back(btnSize);
			totalButtonsWidth += btnSize.x;
		}
		if (!btnSizes.empty())
			totalButtonsWidth += spacing * (btnSizes.size() - 1);

		// Center the group
		float groupStartX = (windowSize.x - totalButtonsWidth) * 0.5f;
		ImGui::SetCursorPosX(groupStartX);

		// Draw buttons
		for (size_t i = 0; i < cheatsToShow.size(); ++i) {
			auto cheat = cheatsToShow[i];
			const std::string& btnLabel = gameModeData.cheatsNames[cheat];
			ImGui::Button(btnLabel.c_str(), btnSizes[i]);
			if (i + 1 < cheatsToShow.size()) {
				ImGui::SameLine();
				ImGui::SameLine(0.0f, spacing); // Use calculated spacing
			}
		}

		ImGui::PopStyleVar();
		ImGui::PopStyleColor(3);
		ImGui::PopFont();
		ImGui::End();
		};

	// Top window: TRAINING, DAMAGE, SPEED, MOBILITY
	CheatIndicatorWindow(
		ImVec2(367.0f * scaleFactorX, 100.0f * scaleFactorY),
		ImVec2(g_uiSize.x - (367.0f * scaleFactorX) + placementX, 15.0f * scaleFactorY + placementY),
		{ CHEATS::TRAINING, CHEATS::DAMAGE, CHEATS::SPEED, CHEATS::MOBILITY },
		"CheatsHUDIndicatorWindow1"
	);

	// Bottom window: DEBUG, RMS, IJT
	CheatIndicatorWindow(
		ImVec2(367.0f * scaleFactorX, 100.0f * scaleFactorY),
		ImVec2(g_uiSize.x - (367.0f * scaleFactorX) + placementX, 117.0f * scaleFactorY + placementY),
		{ CHEATS::DEBUG, CHEATS::RMS, CHEATS::IJT },
		"CheatsHUDIndicatorWindow2"
	);
}

void CheatHotkeysPopUpWindow() {
	// Define the window size and position
	ImVec2 windowSize = ImVec2(367.0f * scaleFactorX, 100.0f * scaleFactorY);
	float edgeOffsetX = (g_uiSize.x * 0.7f) - (windowSize.x * 0.5f);
	float edgeOffsetY = 15.0f * scaleFactorY;
	ImVec2 windowPos = ImVec2(edgeOffsetX, edgeOffsetY);
	auto& currentGameMode = activeCrimsonGameplay.GameMode.preset;

	ImGui::SetNextWindowSize(windowSize);
	ImGui::SetNextWindowPos(windowPos);
	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;


	float fontSize = 23.0f;

	if (cheatsPopUp.popupTime <= 0) {
		cheatsPopUp.showPopUp = false;
		cheatsPopUp.popupTime = 2.0f;
	}

	if (!cheatsPopUp.showPopUp || !activeCrimsonConfig.GUI.cheatsPopup) {
		return;
	} else {
		cheatsPopUp.popupTime -= ImGui::GetIO().DeltaTime;
	}

	ImGui::PushFont(UI::g_ImGuiFont_Benguiat[fontSize]);
	ImVec4 windowColor = ImColor(UI::SwapColorEndianness(gameModeData.colors[currentGameMode]));
	windowColor.w = 0.6f; // window opacity
	ImVec4 textColor = ImColor(UI::SwapColorEndianness(0xFFFFFFFF));
	ImGui::PushStyleColor(ImGuiCol_WindowBg, windowColor);
	ImGui::PushStyleColor(ImGuiCol_Text, textColor);

	ImGui::Begin("CheatHotkeysPopUpWindow", nullptr, windowFlags);
	ImGui::SetWindowFontScale(scaleFactorY);
	// Calculate total width of the text
	float textWidth = ImGui::CalcTextSize(cheatsPopUp.cheatText).x;

	// Draw custom background with alpha
// 	ImDrawList* draw_list = ImGui::GetWindowDrawList();
// 	ImVec2 min = ImGui::GetWindowPos();
// 	ImVec2 max = ImVec2(min.x + windowSize.x, min.y + windowSize.y);
// 	draw_list->AddRectFilled(min, max, ImGui::ColorConvertFloat4ToU32(windowColor), 8.0f);

	// Center the text
	float textStartX = (windowSize.x - textWidth) * 0.5f;
	float textStartY = (windowSize.y - ImGui::GetFontSize()) * 0.2f;
	ImGui::SetCursorPosX(textStartX);
	ImGui::SetCursorPosY(textStartY);


	ImGui::Text(cheatsPopUp.cheatText);

	ImGui::PopStyleColor(2);
	ImGui::PopFont();
	ImGui::End();
}

// Shrinks a title/artist until it fits, with an ellipsis when it cannot.
static std::string FitBannerText(ImFont* font, float sizePx, const std::string& text, float maxWidth) {
	if (font == nullptr || text.empty()) {
		return text;
	}

	if (font->CalcTextSizeA(sizePx, FLT_MAX, 0.0f, text.c_str()).x <= maxWidth) {
		return text;
	}

	std::string fitted = text;
	while (!fitted.empty() &&
		font->CalcTextSizeA(sizePx, FLT_MAX, 0.0f, (fitted + "...").c_str()).x > maxWidth) {
		fitted.pop_back();
	}

	return fitted + "...";
}

// Now Playing banner: the song the switcher started, top left. It fades in when
// a song starts, holds, then fades out on its own clock, not the game's.
void NowPlayingBannerWindow() {
	const auto& config = activeCrimsonConfig.MusicSwitcher;

	if (!config.nowPlayingBanner || g_showMain || !CrimsonMusicSwitcher::IsPlaying()) {
		return;
	}

	static uint32 bannerRevision = 0;
	static double bannerShownAt  = 0.0;
	static uint32 artRevision    = 0;
	static std::unique_ptr<Texture2DD3D11> coverArt;

	const uint32 revision = CrimsonMusicSwitcher::PlayingRevision();
	const double now      = ImGui::GetTime();

	if (revision != bannerRevision) {
		bannerRevision = revision;
		bannerShownAt  = now;
	}

	const float visibleSeconds = (config.bannerSeconds > 1.0f) ? config.bannerSeconds : 4.0f;
	const double elapsed       = now - bannerShownAt;

	if (elapsed < 0.0 || elapsed > visibleSeconds) {
		return;
	}

	constexpr float kFadeInSeconds  = 0.35f;
	constexpr float kFadeOutSeconds = 1.0f;

	float alpha = 1.0f;
	if (elapsed < kFadeInSeconds) {
		alpha = static_cast<float>(elapsed) / kFadeInSeconds;
	} else if (visibleSeconds - elapsed < kFadeOutSeconds) {
		alpha = static_cast<float>((visibleSeconds - elapsed) / kFadeOutSeconds);
	}
	alpha = std::clamp(alpha, 0.0f, 1.0f);

	const MusicSwitcherSong* song = CrimsonMusicSwitcher::PlayingSong();

	if (song == NULL || alpha <= 0.0f) {
		return;
	}

	// Cover art is uploaded once per song and released by the next one.
	if (revision != artRevision) {
		artRevision = revision;
		coverArt.reset();

		if (config.bannerShowArtwork && song->HasArtwork() && g_hudDevice != nullptr) {
			std::vector<uint8> bytes;
			std::string mime;

			if (CrimsonMusicSwitcher::ReadArtwork(*song, bytes, mime) && !bytes.empty()) {
				auto texture = std::make_unique<Texture2DD3D11>(bytes.data(), bytes.size(), g_hudDevice);
				if (texture->IsValid()) {
					coverArt = std::move(texture);
				}
			}
		}
	}

	const float scaleX = CrimsonGUI::scaleFactorX;
	const float scaleY = CrimsonGUI::scaleFactorY;

	const ImVec2 size(429.0f * scaleX, 129.0f * scaleY);
	const ImVec2 pos(g_uiSize.x - size.x - 18.0f * scaleX - HUD_EdgeInset(g_uiSize.x, g_uiSize.y), 18.0f * scaleY);

	ImGui::SetNextWindowPos(pos);
	ImGui::SetNextWindowSize(size);

	ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoBackground;

	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
	ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);

	ImGui::Begin("NowPlayingBanner", nullptr, flags);

	// The red orb counter and the cheat readouts also live at the top; ImGui draws
	// windows by focus order, so ask for the front explicitly.
	ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());

	ImGui::SetWindowFontScale(scaleY);

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	const ImVec2 origin  = ImGui::GetWindowPos();
	const ImVec2 farCorner = ImVec2(origin.x + size.x, origin.y + size.y);

	// The overlay's own panel colour, edged with the Crimson red.
	const float rounding = 6.0f * scaleY;
	const ImU32 bgColor  = ImGui::GetColorU32(ImVec4(0.169f, 0.125f, 0.133f, 0.92f * alpha));
	const ImU32 edgeColor = ImGui::GetColorU32(ImVec4(0.855f, 0.106f, 0.325f, 0.85f * alpha));
	const ImU32 barBack   = ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, 0.5f * alpha));
	const ImU32 barFill   = ImGui::GetColorU32(ImVec4(0.855f, 0.106f, 0.325f, alpha));

	drawList->AddRectFilled(origin, farCorner, bgColor, rounding);
	drawList->AddRect(origin, farCorner, edgeColor, rounding, 15, 1.5f * scaleY);

	const float pad     = 12.0f * scaleY;
	const float artSize = 105.0f * scaleY;
	const float textRight = farCorner.x - pad;

	float textLeft = origin.x + pad;

	if (config.bannerShowArtwork && coverArt != nullptr) {
		const ImVec2 artMin(origin.x + pad, origin.y + (size.y - artSize) * 0.5f);

		drawList->AddImage((ImTextureID)coverArt->GetTexture(), artMin,
			ImVec2(artMin.x + artSize, artMin.y + artSize), ImVec2(0, 0), ImVec2(1, 1),
			ImGui::GetColorU32(ImVec4(1, 1, 1, alpha)));

		textLeft = artMin.x + artSize + pad;
	}

	ImFont* titleFont  = UI::g_ImGuiFont_Benguiat[24.0f];
	ImFont* artistFont = UI::g_ImGuiFont_Benguiat[16.0f];
	ImFont* smallFont  = UI::g_ImGuiFont_Benguiat[14.0f];

	const float titleSize  = titleFont->FontSize * scaleY;
	const float artistSize = artistFont->FontSize * scaleY;
	const float smallSize  = smallFont->FontSize * scaleY;

	const float titleY  = origin.y + 10.0f * scaleY;
	const float artistY = titleY + titleSize + 2.0f * scaleY;

	const std::string title = FitBannerText(titleFont, titleSize, song->title, textRight - textLeft);

	const std::string& artistSource = !song->artist.empty() ? song->artist : song->album;
	const std::string artist = FitBannerText(artistFont, artistSize, artistSource, textRight - textLeft);

	drawList->AddText(titleFont, titleSize, ImVec2(textLeft, titleY),
		ImGui::GetColorU32(ImVec4(1, 1, 1, alpha)), title.c_str());

	if (!artist.empty()) {
		drawList->AddText(artistFont, artistSize, ImVec2(textLeft, artistY),
			ImGui::GetColorU32(ImVec4(0.82f, 0.8f, 0.84f, alpha)), artist.c_str());
	}

	const int32 durationMs = song->durationMs;
	const int32 positionMs = CrimsonMusicSwitcher::PlayingPositionMs();

	float progress = 0.0f;
	if (durationMs > 0) {
		progress = std::clamp(positionMs / static_cast<float>(durationMs), 0.0f, 1.0f);
	}

	const float barY = artistY + artistSize + 8.0f * scaleY;
	const float barH = 5.0f * scaleY;
	const float barW = textRight - textLeft;

	drawList->AddRectFilled(ImVec2(textLeft, barY), ImVec2(textLeft + barW, barY + barH), barBack, barH);

	if (progress > 0.0f) {
		drawList->AddRectFilled(ImVec2(textLeft, barY), ImVec2(textLeft + barW * progress, barY + barH),
			barFill, barH);
	}

	if (durationMs > 0) {
		char timeText[48];
		snprintf(timeText, sizeof(timeText), "%d:%02d / %d:%02d", positionMs / 60000,
			(positionMs / 1000) % 60, durationMs / 60000, (durationMs / 1000) % 60);

		const ImVec2 timeSize = smallFont->CalcTextSizeA(smallSize, FLT_MAX, 0.0f, timeText);

		drawList->AddText(smallFont, smallSize,
			ImVec2(textRight - timeSize.x, barY + barH + 3.0f * scaleY),
			ImGui::GetColorU32(ImVec4(0.72f, 0.7f, 0.73f, alpha)), timeText);
	}

	// Placeholder transport controls until proper icons exist.
	ImGui::PushFont(smallFont);
	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.855f, 0.106f, 0.325f, 0.5f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.855f, 0.106f, 0.325f, 0.8f));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.855f, 0.106f, 0.325f, 1.0f));

	const ImVec2 buttonSize(78.0f * scaleY, 24.0f * scaleY);
	const float buttonsY = barY + barH + 20.0f * scaleY;

	ImGui::SetCursorScreenPos(ImVec2(textLeft, buttonsY));

	char loopLabel[24];
	snprintf(loopLabel, sizeof(loopLabel), "LOOP %s", CrimsonMusicSwitcher::PlayingLoopEnabled() ? "ON" : "OFF");

	if (ImGui::Button(loopLabel, buttonSize)) {
		if (CrimsonMusicSwitcher::TogglePlayingLoop()) {
			bannerShownAt = ImGui::GetTime();
		}
	}

	ImGui::SameLine();
	if (ImGui::Button("PREV", buttonSize)) {
		if (CrimsonMusicSwitcher::PreviousSong()) {
			bannerShownAt = ImGui::GetTime();
		}
	}

	ImGui::SameLine();
	if (ImGui::Button("NEXT", buttonSize)) {
		if (CrimsonMusicSwitcher::SkipSong()) {
			bannerShownAt = ImGui::GetTime();
		}
	}

	ImGui::PopStyleColor(3);
	ImGui::PopStyleVar();
	ImGui::PopFont();

	// Just a maker's mark, bottom right.
	ImFont* labelFont = UI::g_ImGuiFont_Benguiat[11.0f];
	const float labelSize = labelFont->FontSize * scaleY;
	const char* label = "MUSIC SWITCHER";
	const ImVec2 labelExtent = labelFont->CalcTextSizeA(labelSize, FLT_MAX, 0.0f, label);

	drawList->AddText(labelFont, labelSize,
		ImVec2(farCorner.x - pad - labelExtent.x, origin.y + size.y - pad * 0.6f - labelSize),
		ImGui::GetColorU32(ImVec4(0.62f, 0.62f, 0.65f, 0.32f * alpha)), label);

	ImGui::End();
	ImGui::PopStyleVar(2);
	ImGui::PopStyleColor(2);
}


struct LockOnRingMotion {
	ImVec2 screenPos = ImVec2(0.0f, 0.0f);
	float distance = 0.0f;
	byte8* enemy = nullptr;
	int frame = -1;
	bool tracking = false;
};
static LockOnRingMotion s_lockOnRingMotion[PLAYER_COUNT];

// Position follows the anchored point raw every frame, so the rings track it instantly. Only the distance-driven size is
// eased, computed once per frame and shared so every ring stays concentric. The size snaps when the ring appears or
// switches enemy, ringEnemy is null on frames that gave no anchor and that isn't a switch.
static const LockOnRingMotion& UpdateLockOnRingMotion(uint8 playerIndex, PlayerActorData& actorData, byte8* ringEnemy) {
	LockOnRingMotion& motion = s_lockOnRingMotion[playerIndex];
	const int frame = ImGui::GetFrameCount();
	if (motion.frame == frame) {
		return motion;
	}

	const bool active = (actorData.buttons[0] & GetBinding(BINDING::LOCK_ON)) && actorData.lockOnData.targetBaseAddr60 != 0
		&& ringEnemy != nullptr;
	const auto& rawPos = crimsonPlayer[playerIndex].lockedEnemyScreenPosition;
	const float rawDist = crimsonPlayer[playerIndex].cameraLockedEnemyDistance / 20.0f;

	const bool switchedEnemy = ringEnemy && ringEnemy != motion.enemy;
	if (ringEnemy) {
		motion.enemy = ringEnemy;
	}

	motion.screenPos = ImVec2(rawPos.x, rawPos.y);
	if (motion.frame != frame - 1 || (active && !motion.tracking) || switchedEnemy) {
		motion.distance = rawDist;
	} else {
		const float deltaTime = ImGui::GetIO().DeltaTime;
		const float distanceSpeed = 8.0f;
		motion.distance = SmoothLerp(motion.distance, rawDist, distanceSpeed, deltaTime);
	}
	motion.tracking = active;
	motion.frame = frame;
	return motion;
}

const float g_capDistance = 29.0f; // max size cap distance for the lockOns

// "Lock-On HUD" window (HUD.cpp): ring window size and vertical centring, and the readout of where a ring ends up.
static ImVec2 LockOnRingWindow(float scaleFactorY) {
	const float override = HUD_LockOnDebug().ringWindowOverride;
	const float side = (override > 0.0f ? override : 700.0f) * scaleFactorY;
	return ImVec2(side, side);
}

static float LockOnRingVertical() {
	return HUD_LockOnDebug().centerRingsVertically ? 0.5f : 0.47f;
}

static void RecordLockOnRing(uint8 player, ImVec2 windowPos, ImVec2 requested, ImVec2 texture, ImVec2 centre) {
	if (player >= HUD_LOCKON_DEBUG_PLAYERS) {
		return;
	}
	auto& d = HUD_LockOnDebug();
	const ImVec2 actual = ImGui::GetWindowSize();
	d.ringValid[player] = true;
	d.ringWindowPos[player][0] = windowPos.x;
	d.ringWindowPos[player][1] = windowPos.y;
	d.ringWindowRequested[player][0] = requested.x;
	d.ringWindowRequested[player][1] = requested.y;
	d.ringWindowActual[player][0] = actual.x;
	d.ringWindowActual[player][1] = actual.y;
	d.ringTexture[player][0] = texture.x;
	d.ringTexture[player][1] = texture.y;
	d.ringCentre[player][0] = centre.x;
	d.ringCentre[player][1] = centre.y;
}

static void HUD2PremultipliedBlendCallback(const ImDrawList*, const ImDrawCmd*);

static Texture2DD3D11* LockOnForegroundFor(int playerIndex, bool vergil, const ImVec4& ringColor) {
	if (playerIndex < 0 || playerIndex >= PLAYER_COUNT) {
		return nullptr;
	}
	const int character = vergil ? 1 : 0;
	if (s_lockOnForegroundPixels[character].empty() || !s_lockOnForegroundDevice) {
		return nullptr;
	}

	const uint32 packedColor = ((uint32)(ringColor.x * 255.0f) << 16) | ((uint32)(ringColor.y * 255.0f) << 8)
		| (uint32)(ringColor.z * 255.0f);
	LockOnForegroundSlot& slot = s_lockOnForegroundSlots[playerIndex];
	if (slot.texture && slot.character == character && slot.packedColor == packedColor) {
		return slot.texture;
	}

	delete slot.texture;
	slot.texture = nullptr;
	slot.character = character;
	slot.packedColor = packedColor;

	// Recoloured on the CPU, and only when the character or the ring colour changes.
	float hue, saturation, value;
	ImGui::ColorConvertRGBtoHSV(ringColor.x, ringColor.y, ringColor.z, hue, saturation, value);
	std::vector<unsigned char> buffer = s_lockOnForegroundPixels[character];
	for (size_t i = 0; i + 3 < buffer.size(); i += 4) {
		if (buffer[i + 3] == 0) {
			continue;
		}
		float h, s, v;
		ImGui::ColorConvertRGBtoHSV(buffer[i] / 255.0f, buffer[i + 1] / 255.0f, buffer[i + 2] / 255.0f, h, s, v);
		float red, green, blue;
		ImGui::ColorConvertHSVtoRGB(hue, s, v, red, green, blue);
		buffer[i] = (unsigned char)(ImClamp(red, 0.0f, 1.0f) * 255.0f + 0.5f);
		buffer[i + 1] = (unsigned char)(ImClamp(green, 0.0f, 1.0f) * 255.0f + 0.5f);
		buffer[i + 2] = (unsigned char)(ImClamp(blue, 0.0f, 1.0f) * 255.0f + 0.5f);
	}

	Texture2DD3D11* texture = new Texture2DD3D11(buffer.data(), s_lockOnForegroundWidth[character],
		s_lockOnForegroundHeight[character], s_lockOnForegroundDevice);
	if (!texture->IsValid()) {
		delete texture;
		return nullptr;
	}
	slot.texture = texture;
	return texture;
}

void LockOnWindows() {
	static float lockOnAngle[PLAYER_COUNT] = { 0.0f };
	static FadeState lockOnFade[PLAYER_COUNT];

	assert(LockOnTexture);
	if (!LockOnTexture->IsValid()) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}
	if (!InGame() || g_inGameCutscene || g_inCredits) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}
	auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
	if (!pool_4449 || !pool_4449[147]) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}
	auto& cameraData = *reinterpret_cast<CameraData*>(pool_4449[147]);


	ImVec2 displaySize = ImGui::GetIO().DisplaySize;

	// Spin speed in radians per second (adjust as needed)
	const float spinSpeed = 0.08f; // slow spin
	const float scaleFactorY = CrimsonGUI::scaleFactorY * CrimsonSplitscreen::ViewScale(0);

	if (!activeCrimsonConfig.CrimsonHudAddons.lockOn ) {
		CrimsonPatches::ToggleHideLockOn(activeCrimsonConfig.HudOptions.hideLockOn);
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}

	if (activeCrimsonConfig.HudOptions.hideLockOn) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}

	// The original cursor stays on for its Artemis markers, the reticle is hidden by LockOnReticleUpdateHook (HUD.cpp).
	CrimsonPatches::ToggleHideLockOn(false);

	HUD::LockOnRingEffect* ringEffect = nullptr;
	if (HUD_LockOnDebug().ringEffect) {
		ringEffect = LockOnRingEffectGet();
		if (ringEffect && !ringEffect->IsLoaded()) {
			ringEffect = nullptr;
		}
	}
	if (ringEffect) {
		bool anyRingVisible = false;
		for (int i = 0; i < PLAYER_COUNT; ++i) anyRingVisible |= lockOnFade[i].alpha > 0.01f;
		ringEffect->Update(ImGui::GetIO().DeltaTime, anyRingVisible);
	}

	// Determine player count based on actor module state
	uint8 playerCount = activeConfig.Actor.enable ? activeConfig.Actor.playerCount : 1;

	// Loop through player data
	for (uint8 playerIndex = 0; playerIndex < playerCount; ++playerIndex) {
		PlayerActorData* actorDataPtr = nullptr;

		if (activeConfig.Actor.enable) {
			// CCS route: GetNewActorData — direct lookup via the Crimson config system.
			auto& playerData = GetPlayerData(playerIndex);
			auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
			if (!newActorData.baseAddr) {
				continue; // FIX: Use continue instead of return to avoid mismatched Begin/End
			}
			actorDataPtr = reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
		} else {
			// Vanilla route: GetVanillaPlayerActor — only playerIndex 0 is valid.
			if (playerIndex > 0) continue;
			actorDataPtr = GetVanillaPlayerActor();
			if (!actorDataPtr) continue;
		}
		auto& actorData = *actorDataPtr;

		// Update angle
		float deltaTime = ImGui::GetIO().DeltaTime;
		lockOnAngle[playerIndex] += spinSpeed * deltaTime;

		// Keep angle in [0, 2*PI]
		if (lockOnAngle[playerIndex] > IM_PI * 2.0f) lockOnAngle[playerIndex] -= IM_PI * 2.0f;

		// Compute lock-on screen position, camera distance, and clamped distance
		byte8* lockedEnemy = CrimsonFX::ComputeLockOnScreenData(actorData, cameraData, playerIndex);
		const LockOnRingMotion& ringMotion = UpdateLockOnRingMotion(playerIndex, actorData, lockedEnemy);
		const ImVec2 lockedEnemyScreenPosition = ringMotion.screenPos;

		// Adjusts size dynamically based on the distance between Camera and Player
		float textureBaseSizeX = 600.0f * scaleFactorY;
		float textureBaseSizeY = 581.0f * scaleFactorY;

		float smoothDist = ringMotion.distance;
		float safeDistance = (std::max)(smoothDist, g_capDistance);  // capped to prevent oversized icons when close

		ImVec2 sizeDistance = {
			(textureBaseSizeX * (1.0f / (safeDistance / 40))),
			(textureBaseSizeY * (1.0f / (safeDistance / 40)))
		};

		float textureWidth = sizeDistance.x * 0.25f;
		float textureHeight = sizeDistance.y * 0.25f;

		ImVec2 windowSize = LockOnRingWindow(scaleFactorY);
		float edgeOffsetX = 350.0f * scaleFactorY;
		float edgeOffsetY = 350.0f * scaleFactorY;

		float offsetX = 0.45f;
		float offsetY = 0.39f;

		ImVec2 texturePos = ImVec2(
			lockedEnemyScreenPosition.x - (sizeDistance.x / 2.0f) + offsetX - (offsetX * 0.03f * playerIndex),
			lockedEnemyScreenPosition.y - (sizeDistance.y / 2.0f) + offsetY - (offsetY *  0.03f * playerIndex)
		);

		ImVec2 windowPos = ImVec2(
			texturePos.x + (sizeDistance.x / 2.0f) - (windowSize.x / 2.0f),
			texturePos.y + (sizeDistance.y / 2.0f) - (windowSize.y / 2.0f)
		);
		ImGui::SetNextWindowSize(windowSize);
		ImGui::SetNextWindowPos(windowPos);

		ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

		std::string windowName = "LockOnWindow" + std::to_string(playerIndex);

		// Only call Begin if you will always call End in this loop iteration!
		bool windowOpen = ImGui::Begin(windowName.c_str(), nullptr, windowFlags);
		// Main ring + its foreground sit under the displacement/stun/shield windows, ImGui orders them by creation otherwise
		ImGui::BringWindowToDisplayBack(ImGui::GetCurrentWindow());
		const bool viewClipped = PushSplitscreenViewClip(playerIndex);

		float alpha = 1.0f;

		// Decide the Lock-On Color
		PlayerActorData* corpse = CrimsonRevive::FindLockOnCorpse(actorData, lockedEnemy);
		auto& hud = activeCrimsonConfig.CrimsonHudAddons;
		const bool characterColor = activeConfig.Actor.playerCount == 1
			? hud.lockOnColorsCharacter
			: hud.lockOnMultiplayerCharacterColor[playerIndex];
		ImVec4 usedColor;
		if (characterColor) {
			if (actorData.character == CHARACTER::DANTE) {
				usedColor = ConvertColorFromUint8ToVec4(hud.lockOnDanteColor);
			} else {
				usedColor = ConvertColorFromUint8ToVec4(hud.lockOnVergilColor);
			}
		} else {
			usedColor = ConvertColorFromUint8ToVec4(activeCrimsonConfig.PlayerProperties.playerColor[playerIndex]);
		}

		ImVec4 poppedColor;
		if (corpse) {
			// Revive blue without the HSV boost, so it stays recognizable.
			poppedColor = CrimsonUtil::HexToImVec4(0x1723DEFF);
		} else {
			ImColor color(usedColor);
			float h, s, v;
			ImGui::ColorConvertRGBtoHSV(color.Value.x, color.Value.y, color.Value.z, h, s, v);

			// Boost saturation and value for more "pop"
			s = ImClamp(s * 1.4f, 0.0f, 1.0f); // Increase saturation by 40%
			v = ImClamp(v * 1.8f, 0.0f, 1.0f); // Increase brightness by 80%

			ImGui::ColorConvertHSVtoRGB(h, s, v, poppedColor.x, poppedColor.y, poppedColor.z);
		}
		poppedColor.w = lockOnFade[playerIndex].alpha; // Set alpha

		ImColor colorWithAlpha(poppedColor);
		ImColor fgColorWithAlpha(1.0f, 1.0f, 1.0f, lockOnFade[playerIndex].alpha);

		CrimsonGameplay::GetLockedOnEnemyHitPoints(actorData, lockedEnemy);
		float maxHealth = crimsonPlayer[playerIndex].lockedOnEnemyMaxHP;
		float healthFraction = maxHealth > 0.0f ? crimsonPlayer[playerIndex].lockedOnEnemyHP / maxHealth : 0.0f;
		const float ringFill = corpse ? 1.0f : healthFraction;

		const float fadeInDuration = 0.25f;
		const float fadeOutDuration = 0.25f;
		UpdateFade(lockOnFade[playerIndex], ringMotion.tracking, fadeInDuration, fadeOutDuration, ImGui::GetIO().DeltaTime);

		// Same centering as the stun / displacement / shield rings, so they stay concentric on every player.
		// windowPos rather than GetWindowPos(), which ImGui floors to whole pixels.
		ImVec2 windowContentPos = windowPos;
		ImVec2 centeredTexturePos = ImVec2(
			windowContentPos.x + (windowSize.x - textureWidth) * 0.5f,
			windowContentPos.y + (windowSize.y - textureHeight) * LockOnRingVertical()
		);
		RecordLockOnRing(playerIndex, windowPos, windowSize, ImVec2(textureWidth, textureHeight),
			ImVec2(centeredTexturePos.x + textureWidth * 0.5f, centeredTexturePos.y + textureHeight * 0.5f));

		if (lockOnFade[playerIndex].alpha > 0.01f) {
			const bool spriteRing = LockOnTexture->IsValid();
			bool ringDrawn = false;

			if (ringEffect && D3D11::deviceContext) {
				const LockOnHudDebug& d = HUD_LockOnDebug();
				const bool codePie = d.ringEffectCodePie;
				const float effectFill = codePie ? 1.0f : ringFill;
				const float pieFill = codePie ? ringFill : 1.0f;
				const glm::vec3 ringColor(poppedColor.x, poppedColor.y, poppedColor.z);
				ID3D11ShaderResourceView* ringView = ringEffect->Render(D3D11::deviceContext, playerIndex,
					d.ringEffectCustomDataColor ? &ringColor : nullptr, effectFill, d.ringEffectScale,
					glm::vec2(d.ringEffectOffsetX, d.ringEffectOffsetY));
				if (ringView) {
					ImDrawList* drawList = ImGui::GetWindowDrawList();
					// Premultiplied target, so the fade scales the colour too; without custom data colour it's tinted here.
					const float fade = lockOnFade[playerIndex].alpha;
					const ImVec4 tint = d.ringEffectCustomDataColor ? ImVec4(1.0f, 1.0f, 1.0f, 1.0f) : poppedColor;
					const float drawScale = d.ringEffectDrawScale;
					const ImVec2 effectPos(centeredTexturePos.x - (textureWidth * (drawScale - 1.0f)) * 0.5f,
						centeredTexturePos.y - (textureHeight * (drawScale - 1.0f)) * 0.5f);
					drawList->AddCallback(HUD2PremultipliedBlendCallback, nullptr);
					DrawRotatedImagePie(
						(ImTextureID)ringView,
						effectPos,
						ImVec2(textureWidth * drawScale, textureHeight * drawScale),
						lockOnAngle[playerIndex],
						ImColor(tint.x * fade, tint.y * fade, tint.z * fade, fade),
						pieFill
					);
					drawList->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
					ringDrawn = true;
				}
			}

			if (!ringDrawn) {
				if (spriteRing) {
					DrawRotatedImagePie(
						LockOnTexture->GetTexture(),
						centeredTexturePos,
						ImVec2(textureWidth, textureHeight),
						lockOnAngle[playerIndex],
						colorWithAlpha,
						ringFill
					);
				} else {
					ImGui::GetWindowDrawList()->AddRectFilled(texturePos, ImVec2(texturePos.x + textureWidth, texturePos.y + textureHeight), ImColor(1.0f, 1.0f, 1.0f, alpha));
				}
			}

			if (HUD_LockOnDebug().ringForeground) {
				const LockOnHudDebug& d = HUD_LockOnDebug();
				const int fgCharacter = actorData.character == CHARACTER::VERGIL ? 1 : 0;
				Texture2DD3D11* foreground = LockOnForegroundFor(playerIndex, fgCharacter == 1, poppedColor);
				if (foreground) {
					const float foregroundScale = d.ringForegroundScale[fgCharacter];
					const ImVec2 foregroundPos(centeredTexturePos.x - (textureWidth * (foregroundScale - 1.0f)) * 0.5f + d.ringForegroundOffset[fgCharacter][0] * textureWidth,
						centeredTexturePos.y - (textureHeight * (foregroundScale - 1.0f)) * 0.5f + d.ringForegroundOffset[fgCharacter][1] * textureHeight);
					DrawRotatedImagePie(
						foreground->GetTexture(),
						foregroundPos,
						ImVec2(textureWidth * foregroundScale, textureHeight * foregroundScale),
						0.0f,
						fgColorWithAlpha,
						1.0f
					);
				}
			}

			DrawLockOnLint(centeredTexturePos, ImVec2(textureWidth, textureHeight), lockOnAngle[playerIndex],
				ringFill, poppedColor, HUD_LockOnDebug().mainLintWhiteness, corpse != nullptr);
		}

		PopSplitscreenViewClip(viewClipped);
		ImGui::End();
	}
}

static const ImVec4 kDisplacementLintColor(1.0f, 0.82f, 0.32f, 1.0f);

// Numeric countdown tint: teal full, green halfway, red as it runs out.
static ImVec4 StunDisplacementNumericTint(float value, float maxValue) {
	if (!std::isfinite(value) || !std::isfinite(maxValue) || !(maxValue > 0.0f)) {
		return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
	}
	const ImVec4 red(1.0f, 0.29f, 0.26f, 1.0f);
	const ImVec4 green(0.43f, 1.0f, 0.29f, 1.0f);
	const ImVec4 teal(0.25f, 0.88f, 0.82f, 1.0f);
	const float remaining = ImClamp(value / maxValue, 0.0f, 1.0f);
	return remaining < 0.5f ? ImLerp(red, green, remaining * 2.0f) : ImLerp(green, teal, (remaining - 0.5f) * 2.0f);
}

static void DrawShadowedHudText(ImDrawList* drawList, ImFont* font, float fontSize, ImVec2 pos, const char* text,
	float scale, float alpha = 1.0f, ImVec4 tint = ImVec4(1.0f, 1.0f, 1.0f, 1.0f)) {
	const float shadowOffset = 2.0f * scale;
	drawList->AddText(font, fontSize, ImVec2(pos.x + shadowOffset, pos.y + shadowOffset),
		IM_COL32(0, 0, 0, static_cast<int>(180.0f * alpha + 0.5f)), text);
	drawList->AddText(font, fontSize, pos,
		IM_COL32(static_cast<int>(tint.x * 255.0f + 0.5f), static_cast<int>(tint.y * 255.0f + 0.5f),
			static_cast<int>(tint.z * 255.0f + 0.5f), static_cast<int>(255.0f * alpha + 0.5f)), text);
}

void StunDisplacementLockOnWindows() {
	static float lockOnAngle[PLAYER_COUNT] = { 0.0f };
	static FadeState lockOnFade[PLAYER_COUNT];

	assert(LockOnStunTexture);
	if (!LockOnStunTexture->IsValid()) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}
	if (!InGame() || g_inGameCutscene || g_inCredits) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}

	if (activeCrimsonConfig.HudOptions.hideLockOn) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}

	ImVec2 displaySize = ImGui::GetIO().DisplaySize;

	// Spin speed in radians per second (adjust as needed)
	const float spinSpeed = -0.12f; // slow spin
	const float scaleFactorY = CrimsonGUI::scaleFactorY * CrimsonSplitscreen::ViewScale(0);

	auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
	if (!pool_4449 || !pool_4449[147]) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}
	auto& cameraData = *reinterpret_cast<CameraData*>(pool_4449[147]);

	HUD::LockOnRingEffect* ringEffect = nullptr;
	if (HUD_LockOnDebug().displacementRingEffect && activeCrimsonConfig.CrimsonHudAddons.lockOnStunDisplacement) {
		ringEffect = LockOnDisplacementRingEffectGet();
		if (ringEffect && !ringEffect->IsLoaded()) {
			ringEffect = nullptr;
		}
	}
	HUD::LockOnRingEffect* stunRingEffect = nullptr;
	if (HUD_LockOnDebug().stunRingEffect && activeCrimsonConfig.CrimsonHudAddons.lockOnStunDisplacement) {
		stunRingEffect = LockOnStunRingEffectGet();
		if (stunRingEffect && !stunRingEffect->IsLoaded()) {
			stunRingEffect = nullptr;
		}
	}
	bool anyRingVisible = false;
	for (int i = 0; i < PLAYER_COUNT; ++i) anyRingVisible |= lockOnFade[i].alpha > 0.01f;
	if (ringEffect) {
		ringEffect->Update(ImGui::GetIO().DeltaTime, anyRingVisible);
	}
	if (stunRingEffect) {
		stunRingEffect->Update(ImGui::GetIO().DeltaTime, anyRingVisible);
	}

	// Loop through player data
	for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; ++playerIndex) {
		auto& playerData = GetPlayerData(playerIndex);
		auto& characterData = GetCharacterData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
		auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
		PlayerActorData* actorDataPtr = nullptr;

		if (activeConfig.Actor.enable) {
			// CCS route: GetNewActorData — direct lookup via the Crimson config system.
			auto& playerData = GetPlayerData(playerIndex);
			auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
			if (!newActorData.baseAddr) {
				continue; // FIX: Use continue instead of return to avoid mismatched Begin/End
			}
			actorDataPtr = reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
		}
		else {
			// Vanilla route: GetVanillaPlayerActor — only playerIndex 0 is valid.
			if (playerIndex > 0) continue;
			actorDataPtr = GetVanillaPlayerActor();
			if (!actorDataPtr) continue;
		}
		auto& actorData = *actorDataPtr;

		if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) continue;

		// Update angle
		float deltaTime = ImGui::GetIO().DeltaTime;
		lockOnAngle[playerIndex] += spinSpeed * deltaTime;

		// Keep angle in [0, 2*PI]
		if (lockOnAngle[playerIndex] > IM_PI * 2.0f) lockOnAngle[playerIndex] -= IM_PI * 2.0f;

		byte8* ringEnemy = CrimsonFX::ComputeLockOnScreenData(actorData, cameraData, playerIndex);
		const LockOnRingMotion& ringMotion = UpdateLockOnRingMotion(playerIndex, actorData, ringEnemy);
		const ImVec2 lockedEnemyScreenPosition = ringMotion.screenPos;

		// Adjusts size dynamically based on the distance between Camera and Player
		float textureBaseSizeX = 600.0f * scaleFactorY;
		float textureBaseSizeY = 581.0f * scaleFactorY;

		float smoothDist = ringMotion.distance;
		float safeDistance = (std::max)(smoothDist, g_capDistance);  // capped to prevent oversized icons when close

		// DISPLACEMENT LOCK-ON (OUTER DARKER CIRCLE)

		ImVec2 sizeDistance = {
			(textureBaseSizeX * (1.0f / (safeDistance / 40))),
			(textureBaseSizeY * (1.0f / (safeDistance / 40)))
		};

		float textureWidth = sizeDistance.x * 0.18f;
		float textureHeight = sizeDistance.y * 0.18f;

		ImVec2 windowSize = LockOnRingWindow(scaleFactorY);
		float edgeOffsetX = 350.0f * scaleFactorY;
		float edgeOffsetY = 350.0f * scaleFactorY;

		float offsetX = 0.45f;
		float offsetY = 0.39f;

		ImVec2 texturePos = ImVec2(
			lockedEnemyScreenPosition.x - (sizeDistance.x / 2.0f) + offsetX - (offsetX * 0.03f * playerIndex),
			lockedEnemyScreenPosition.y - (sizeDistance.y / 2.0f) + offsetY - (offsetY * 0.03f * playerIndex)
		);

		ImVec2 windowPos = ImVec2(
			texturePos.x + (sizeDistance.x / 2.0f) - (windowSize.x / 2.0f),
			texturePos.y + (sizeDistance.y / 2.0f) - (windowSize.y / 2.0f)
		);
		ImGui::SetNextWindowSize(windowSize);
		ImGui::SetNextWindowPos(windowPos);

		ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

		std::string windowName = "LockOnDisplacementWindow" + std::to_string(playerIndex);

		ImGui::Begin(windowName.c_str(), nullptr, windowFlags);
		const bool viewClipped = PushSplitscreenViewClip(playerIndex);

		float alpha = 1.0f;

		ImVec4 displacementColor = ImGui::ColorConvertU32ToFloat4(UI::SwapColorEndianness(0x5948a7FF));

		ImColor color(displacementColor);
		float h, s, v;
		ImGui::ColorConvertRGBtoHSV(color.Value.x, color.Value.y, color.Value.z, h, s, v);

		// Boost saturation and value for more "pop"
		s = ImClamp(s * 1.4f, 0.0f, 1.0f); // Increase saturation by 40%
		v = ImClamp(v * 1.8f, 0.0f, 1.0f); // Increase brightness by 80%

		ImVec4 poppedColor;
		ImGui::ColorConvertHSVtoRGB(h, s, v, poppedColor.x, poppedColor.y, poppedColor.z);
		poppedColor.w = lockOnFade[playerIndex].alpha; // Set alpha

		ImColor colorWithAlpha(poppedColor);
		ImColor fgColorWithAlpha(1.0f, 1.0f, 1.0f, lockOnFade[playerIndex].alpha);

		CrimsonGameplay::GetLockedOnEnemyStunDisplacement(actorData);
		auto& lockedOnEnemyStun = crimsonPlayer[playerIndex].lockedOnEnemyStun;
		auto& lockedOnEnemyMaxStun = crimsonPlayer[playerIndex].lockedOnEnemyMaxStun;
		auto& lockedOnEnemyDisplacement = crimsonPlayer[playerIndex].lockedOnEnemyDisplacement;
		auto& lockedOnEnemyMaxDisplacement = crimsonPlayer[playerIndex].lockedOnEnemyMaxDisplacement;
		auto& lockedOnEnemyMinusStun = crimsonPlayer[playerIndex].lockedOnEnemyMinusStun;
		auto& lockedOnEnemyMinusDisplacement = crimsonPlayer[playerIndex].lockedOnEnemyMinusDisplacement;

		float displacementFraction = 1.0f - (lockedOnEnemyDisplacement / lockedOnEnemyMaxDisplacement);

		const float fadeInDuration = 0.25f;
		const float fadeOutDuration = 0.25f;
		UpdateFade(lockOnFade[playerIndex], ringMotion.tracking, fadeInDuration, fadeOutDuration, ImGui::GetIO().DeltaTime);

		// Calculate centered texture position within the window
		ImVec2 windowContentPos = windowPos;
		ImVec2 centeredTexturePos = ImVec2(
			windowContentPos.x + (windowSize.x - textureWidth) * 0.5f,
			windowContentPos.y + (windowSize.y - textureHeight) * LockOnRingVertical()
		);
		RecordLockOnRing(playerIndex, windowPos, windowSize, ImVec2(textureWidth, textureHeight),
			ImVec2(centeredTexturePos.x + textureWidth * 0.5f, centeredTexturePos.y + textureHeight * 0.5f));

		if (lockOnFade[playerIndex].alpha > 0.01f) {
			if (LockOnTexture->IsValid()) {
				if (activeCrimsonConfig.CrimsonHudAddons.lockOnStunDisplacement) {
					bool ringDrawn = false;
					float lintFill = displacementFraction;
					if (ringEffect && D3D11::deviceContext) {
						const LockOnHudDebug& d = HUD_LockOnDebug();
						const float effectFill = d.ringEffectCodePie ? 1.0f : displacementFraction;
						const float pieFill = d.ringEffectCodePie ? displacementFraction : 1.0f;
						// The effect carries its own colour.
						ID3D11ShaderResourceView* ringView = ringEffect->Render(D3D11::deviceContext, playerIndex,
							nullptr, effectFill, d.displacementRingEffectScale,
							glm::vec2(d.ringEffectOffsetX, d.ringEffectOffsetY));
						if (ringView) {
							ImDrawList* drawList = ImGui::GetWindowDrawList();
							const float fade = lockOnFade[playerIndex].alpha;
							const float drawScale = d.displacementRingEffectDrawScale;
							const ImVec2 effectPos(centeredTexturePos.x - (textureWidth * (drawScale - 1.0f)) * 0.5f,
								centeredTexturePos.y - (textureHeight * (drawScale - 1.0f)) * 0.5f);
							drawList->AddCallback(HUD2PremultipliedBlendCallback, nullptr);
							DrawRotatedImagePie(
								(ImTextureID)ringView,
								effectPos,
								ImVec2(textureWidth * drawScale, textureHeight * drawScale),
								lockOnAngle[playerIndex],
								ImColor(fade, fade, fade, fade),
								pieFill
							);
							drawList->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
							ringDrawn = true;
							lintFill = d.ringEffectCodePie ? pieFill : effectFill;
						}
					}

					if (!ringDrawn) {
						DrawRotatedImagePie(
							LockOnStunTexture->GetTexture(),
							centeredTexturePos,
							ImVec2(textureWidth, textureHeight),
							lockOnAngle[playerIndex],
							colorWithAlpha,
							displacementFraction
						);
						DrawRotatedImagePie(
							LockOnForegroundTexture->GetTexture(),
							centeredTexturePos,
							ImVec2(textureWidth, textureHeight),
							lockOnAngle[playerIndex],
							fgColorWithAlpha,
							displacementFraction
						);
					}

					if (lockedOnEnemyDisplacement > 0.0f) {
						DrawLockOnLint(centeredTexturePos, ImVec2(textureWidth, textureHeight),
							lockOnAngle[playerIndex], lintFill,
							ImVec4(kDisplacementLintColor.x, kDisplacementLintColor.y, kDisplacementLintColor.z,
								lockOnFade[playerIndex].alpha),
							HUD_LockOnDebug().displacementLintWhiteness);
					}
				}
			} else {
				ImGui::GetWindowDrawList()->AddRectFilled(texturePos, ImVec2(texturePos.x + textureWidth, texturePos.y + textureHeight), ImColor(1.0f, 1.0f, 1.0f, alpha));
			}

			if (actorData.lockOnData.targetBaseAddr60 != 0) {
				ImVec2 sizeDistance = {
					(textureBaseSizeX * (1.0f / (safeDistance / 40))),
					(textureBaseSizeY * (1.0f / (safeDistance / 40)))
				};

				float textureWidth = sizeDistance.x * 0.18f;
				float textureHeight = sizeDistance.y * 0.18f;

				ImVec2 windowSize = LockOnRingWindow(scaleFactorY);
				float edgeOffsetX = 350.0f * scaleFactorY;
				float edgeOffsetY = 350.0f * scaleFactorY;

				float offsetX = 0.45f;
				float offsetY = 0.39f;

				ImVec2 texturePos = ImVec2(
					lockedEnemyScreenPosition.x - (sizeDistance.x / 2.0f) + offsetX - (offsetX * 0.03f * playerIndex),
					lockedEnemyScreenPosition.y - (sizeDistance.y / 2.0f) + offsetY - (offsetY * 0.03f * playerIndex)
				);

				ImVec2 windowPos = ImVec2(
					texturePos.x + (sizeDistance.x / 2.0f) - (windowSize.x / 2.0f),
					texturePos.y + (sizeDistance.y / 2.0f) - (windowSize.y / 2.0f)
				);

				float textureBaseSizeXStun = 600.0f * scaleFactorY;
				float textureBaseSizeYStun = 581.0f * scaleFactorY;

				// STUN LOCK-ON (INNER LIGHTER CIRCLE)

				ImVec2 sizeDistanceStun = {
					(textureBaseSizeXStun * (1.0f / (safeDistance / 40))),
					(textureBaseSizeYStun * (1.0f / (safeDistance / 40)))
				};

				float textureWidthStun = textureBaseSizeXStun * 0.10f;
				float textureHeightStun = textureBaseSizeYStun * 0.10f;

				ImVec2 windowSizeStun = ImVec2(sizeDistanceStun.x, sizeDistanceStun.y);

				// --- Center the StunLockOn on the Regular Lock On ---
				ImVec2 texturePosStun = ImVec2(
					lockedEnemyScreenPosition.x - (sizeDistance.x / 2.0f) + offsetX - (offsetX * 0.03f * playerIndex),
					lockedEnemyScreenPosition.y - (sizeDistance.y / 2.0f) + offsetY - (offsetY * 0.03f * playerIndex)
				);

				ImVec2 windowPosStun = ImVec2(
					texturePosStun.x + (sizeDistanceStun.x / 2.0f) - (windowSize.x / 2.0f),
					texturePosStun.y + (sizeDistanceStun.y / 2.0f) - (windowSize.y / 2.0f)
				);
				ImGui::SetNextWindowSize(windowSize);
				ImGui::SetNextWindowPos(windowPos);

				std::string windowNameStun = "LockOnStunWindow" + std::to_string(playerIndex);

				ImGui::Begin(windowNameStun.c_str(), nullptr, windowFlags);
				const bool stunViewClipped = PushSplitscreenViewClip(playerIndex);

				ImVec4 stunColor = ImGui::ColorConvertU32ToFloat4(UI::SwapColorEndianness(0xcfc4ffFF));

				ImColor colorStunC(stunColor);
				float hS, sS, vS;
				ImGui::ColorConvertRGBtoHSV(colorStunC.Value.x, colorStunC.Value.y, colorStunC.Value.z, hS, sS, vS);

				// Boost saturation and value for more "pop"
				sS = ImClamp(sS * 1.4f, 0.0f, 1.0f); // Increase saturation by 40%
				vS = ImClamp(vS * 2.0f, 0.0f, 1.0f); // Increase brightness by 80%

				ImVec4 poppedColorStun;
				ImGui::ColorConvertHSVtoRGB(hS, sS, vS, poppedColorStun.x, poppedColorStun.y, poppedColorStun.z);
				poppedColorStun.w = lockOnFade[playerIndex].alpha; // Set alpha

				ImColor colorStunWithAlpha(poppedColorStun);

				// Calculate centered texture position for the STUN window
				ImVec2 windowContentPosStun = windowPos;
				ImVec2 centeredTexturePosStun = ImVec2(
					windowContentPosStun.x + (windowSize.x - textureWidthStun) * 0.5f,
					windowContentPosStun.y + (windowSize.y - textureHeightStun) * LockOnRingVertical()
				);


				float stunFraction = 1.0f - (lockedOnEnemyStun / lockedOnEnemyMaxStun);

				if (activeCrimsonConfig.CrimsonHudAddons.lockOnStunDisplacement) {
					bool stunRingDrawn = false;
					float lintFill = stunFraction;
					if (stunRingEffect && D3D11::deviceContext) {
						const LockOnHudDebug& d = HUD_LockOnDebug();
						const float effectFill = d.ringEffectCodePie ? 1.0f : stunFraction;
						const float pieFill = d.ringEffectCodePie ? stunFraction : 1.0f;
						// The effect carries its own colour.
						ID3D11ShaderResourceView* ringView = stunRingEffect->Render(D3D11::deviceContext, playerIndex,
							nullptr, effectFill, d.stunRingEffectScale, glm::vec2(d.ringEffectOffsetX, d.ringEffectOffsetY));
						if (ringView) {
							ImDrawList* drawList = ImGui::GetWindowDrawList();
							const float fade = lockOnFade[playerIndex].alpha;
							const float drawScale = d.stunRingEffectDrawScale;
							const ImVec2 effectPos(centeredTexturePosStun.x - (textureWidthStun * (drawScale - 1.0f)) * 0.5f,
								centeredTexturePosStun.y - (textureHeightStun * (drawScale - 1.0f)) * 0.5f);
							drawList->AddCallback(HUD2PremultipliedBlendCallback, nullptr);
							DrawRotatedImagePie(
								(ImTextureID)ringView,
								effectPos,
								ImVec2(textureWidthStun * drawScale, textureHeightStun * drawScale),
								lockOnAngle[playerIndex],
								ImColor(fade, fade, fade, fade),
								pieFill
							);
							drawList->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
							stunRingDrawn = true;
							lintFill = d.ringEffectCodePie ? pieFill : effectFill;
						}
					}

					if (!stunRingDrawn && LockOnTexture->IsValid()) {
						DrawRotatedImagePie(
							LockOnStunTexture->GetTexture(),
							centeredTexturePosStun,
							ImVec2(textureWidthStun, textureHeightStun),
							lockOnAngle[playerIndex],
							colorStunWithAlpha,
							stunFraction
						);
						DrawRotatedImagePie(
							LockOnForegroundTexture->GetTexture(),
							centeredTexturePosStun,
							ImVec2(textureWidthStun, textureHeightStun),
							lockOnAngle[playerIndex],
							fgColorWithAlpha,
							stunFraction
						);
					} else if (!stunRingDrawn) {
						ImGui::GetWindowDrawList()->AddRectFilled(texturePos, ImVec2(texturePos.x + textureWidth, texturePos.y + textureHeight), ImColor(1.0f, 1.0f, 1.0f, alpha));
					}

					if (lockedOnEnemyStun > 0.0f) {
						DrawLockOnLint(centeredTexturePosStun, ImVec2(textureWidthStun, textureHeightStun),
							lockOnAngle[playerIndex], lintFill, ImVec4(0.94f, 0.92f, 1.0f, lockOnFade[playerIndex].alpha),
							HUD_LockOnDebug().stunLintWhiteness);
					}
				}

				// STUN / DISPLACEMENT NUMERIC HUD

				if (activeCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHud) {
					CrimsonGameplay::CalculateLockedOnEnemyLastStunDisplacementValue(actorData);
					ImFont* font = UI::g_ImGuiFont_Benguiat256;
					if (font) {
						const bool staticMode = activeCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHudStatic;
						const float textScale = staticMode
							? CrimsonGUI::scaleFactorY * CrimsonSplitscreen::ViewScale(playerIndex)
							: scaleFactorY;
						const float fontSize = 21.0f * textScale;
						const float rowGap = 4.0f * textScale;
						ImDrawList* drawList = ImGui::GetWindowDrawList();
						ImVec2 textPos = ImGui::GetCursorScreenPos();
						bool staticClipPushed = false;
						if (staticMode) {
							float percentX = activeCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHudX;
							float percentY = activeCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHudY;
							if (!std::isfinite(percentX)) percentX = 5.0f;
							if (!std::isfinite(percentY)) percentY = 22.0f;
							percentX = ImClamp(percentX, 0.0f, 100.0f);
							percentY = ImClamp(percentY, 0.0f, 100.0f);

							float viewMinX = 0.0f, viewMinY = 0.0f, viewMaxX = displaySize.x, viewMaxY = displaySize.y;
							const bool splitView = CrimsonSplitscreen::ViewRect(playerIndex, displaySize.x, displaySize.y,
								viewMinX, viewMinY, viewMaxX, viewMaxY);
							if (!splitView) {
								viewMinX = 0.0f;
								viewMinY = 0.0f;
								viewMaxX = displaySize.x;
								viewMaxY = displaySize.y;
							}
							const float viewWidth = viewMaxX - viewMinX;
							const float viewHeight = viewMaxY - viewMinY;
							textPos = ImVec2(viewMinX + viewWidth * (percentX * 0.01f), viewMinY + viewHeight * (percentY * 0.01f));
							if (activeConfig.Actor.playerCount > 1 && !splitView) {
								textPos.y += static_cast<float>(playerIndex) * (fontSize + rowGap) * 2.5f;
							}
							ImDrawList* foreground = ImGui::GetForegroundDrawList();
							if (foreground) {
								drawList = foreground;
								drawList->PushClipRect(ImVec2(viewMinX, viewMinY), ImVec2(viewMaxX, viewMaxY), true);
								staticClipPushed = true;
							}
						}

						const float alpha = lockOnFade[playerIndex].alpha;
						auto drawRow = [&](const char* label, float value, float maxValue, float minusValue, float y,
							const ImVec4& labelTint) {
							char labelText[32];
							ImFormatString(labelText, IM_ARRAYSIZE(labelText), "%s: ", label);
							char valueText[64];
							const int len = ImFormatString(valueText, IM_ARRAYSIZE(valueText), "%.2f", value);
							if (minusValue > 0.0f) {
								ImFormatString(valueText + len, static_cast<size_t>(IM_ARRAYSIZE(valueText) - len), " -%.1f", minusValue);
							}
							const float labelWidth = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, labelText).x;
							DrawShadowedHudText(drawList, font, fontSize, ImVec2(textPos.x, y), labelText, textScale, alpha, labelTint);
							DrawShadowedHudText(drawList, font, fontSize, ImVec2(textPos.x + labelWidth, y), valueText, textScale, alpha,
								StunDisplacementNumericTint(value, maxValue));
						};
						drawRow("STUN", lockedOnEnemyStun, lockedOnEnemyMaxStun, lockedOnEnemyMinusStun, textPos.y,
							ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
						drawRow("DISPLACEMENT", lockedOnEnemyDisplacement, lockedOnEnemyMaxDisplacement, lockedOnEnemyMinusDisplacement,
							textPos.y + fontSize + rowGap, kDisplacementLintColor);

						if (staticClipPushed) {
							drawList->PopClipRect();
						}
					}
				}

				PopSplitscreenViewClip(stunViewClipped);
				ImGui::End(); // End LockOnStunWindow
			}
		}

		PopSplitscreenViewClip(viewClipped);
		ImGui::End(); // End LockOnDisplacementWindow
	}
}

void ShieldLockOnWindows() {
	static float lockOnAngle[PLAYER_COUNT] = { 0.0f };
	static FadeState lockOnFade[PLAYER_COUNT];

	assert(LockOnShieldTexture);
	if (!LockOnShieldTexture->IsValid()) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}
	if (!InGame() || g_inGameCutscene || g_inCredits) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}

	ImVec2 displaySize = ImGui::GetIO().DisplaySize;

	// Spin speed in radians per second (adjust as needed)
	const float spinSpeed = -0.12f; // slow spin
	const float scaleFactorY = CrimsonGUI::scaleFactorY * CrimsonSplitscreen::ViewScale(0);

	if (activeCrimsonConfig.HudOptions.hideMainHUD || !activeCrimsonConfig.CrimsonHudAddons.lockOn) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}

	auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
	if (!pool_4449 || !pool_4449[147]) {
		for (int i = 0; i < PLAYER_COUNT; ++i) ForceFadeOut(lockOnFade[i]);
		return;
	}
	auto& cameraData = *reinterpret_cast<CameraData*>(pool_4449[147]);

	HUD::LockOnRingEffect* ringEffect = nullptr;
	if (HUD_LockOnDebug().shieldRingEffect) {
		ringEffect = LockOnShieldRingEffectGet();
		if (ringEffect && !ringEffect->IsLoaded()) {
			ringEffect = nullptr;
		}
	}
	if (ringEffect) {
		bool anyRingVisible = false;
		for (int i = 0; i < PLAYER_COUNT; ++i) anyRingVisible |= lockOnFade[i].alpha > 0.01f;
		ringEffect->Update(ImGui::GetIO().DeltaTime, anyRingVisible);
	}

	// Loop through player data
	for (uint8 playerIndex = 0; playerIndex < activeConfig.Actor.playerCount; ++playerIndex) {
		PlayerActorData* actorDataPtr = nullptr;

		if (activeConfig.Actor.enable) {
			// CCS route: GetNewActorData — direct lookup via the Crimson config system.
			auto& playerData = GetPlayerData(playerIndex);
			auto& newActorData = GetNewActorData(playerIndex, playerData.characterIndex, ENTITY::MAIN);
			if (!newActorData.baseAddr) {
				continue; // FIX: Use continue instead of return to avoid mismatched Begin/End
			}
			actorDataPtr = reinterpret_cast<PlayerActorData*>(newActorData.baseAddr);
		}
		else {
			// Vanilla route: GetVanillaPlayerActor — only playerIndex 0 is valid.
			if (playerIndex > 0) continue;
			actorDataPtr = GetVanillaPlayerActor();
			if (!actorDataPtr) continue;
		}
		auto& actorData = *actorDataPtr;

		if (actorData.character != CHARACTER::DANTE && actorData.character != CHARACTER::VERGIL) continue;

		// Update angle
		float deltaTime = ImGui::GetIO().DeltaTime;
		lockOnAngle[playerIndex] += spinSpeed * deltaTime;

		// Keep angle in [0, 2*PI]
		if (lockOnAngle[playerIndex] > IM_PI * 2.0f) lockOnAngle[playerIndex] -= IM_PI * 2.0f;

		byte8* ringEnemy = CrimsonFX::ComputeLockOnScreenData(actorData, cameraData, playerIndex);
		const LockOnRingMotion& ringMotion = UpdateLockOnRingMotion(playerIndex, actorData, ringEnemy);
		const ImVec2 lockedEnemyScreenPosition = ringMotion.screenPos;

		// Adjusts size dynamically based on the distance between Camera and Player
		float textureBaseSizeX = 600.0f * scaleFactorY;
		float textureBaseSizeY = 581.0f * scaleFactorY;

		float smoothDist = ringMotion.distance;
		float safeDistance = (std::max)(smoothDist, g_capDistance);  // capped to prevent oversized icons when close

		ImVec2 sizeDistance = {
			(textureBaseSizeX * (1.0f / (safeDistance / 40))),
			(textureBaseSizeY * (1.0f / (safeDistance / 40)))
		};

		float textureWidth = sizeDistance.x * 0.18f;
		float textureHeight = sizeDistance.y * 0.18f;

		ImVec2 windowSize = LockOnRingWindow(scaleFactorY);
		float edgeOffsetX = 350.0f * scaleFactorY;
		float edgeOffsetY = 350.0f * scaleFactorY;

		float offsetX = 0.45f;
		float offsetY = 0.39f;

		ImVec2 texturePos = ImVec2(
			lockedEnemyScreenPosition.x - (sizeDistance.x / 2.0f) + offsetX - (offsetX * 0.03f * playerIndex),
			lockedEnemyScreenPosition.y - (sizeDistance.y / 2.0f) + offsetY - (offsetY * 0.03f * playerIndex)
		);

		ImVec2 windowPos = ImVec2(
			texturePos.x + (sizeDistance.x / 2.0f) - (windowSize.x / 2.0f),
			texturePos.y + (sizeDistance.y / 2.0f) - (windowSize.y / 2.0f)
		);
		ImGui::SetNextWindowSize(windowSize);
		ImGui::SetNextWindowPos(windowPos);

		ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

		std::string windowName = "LockOnShieldWindow" + std::to_string(playerIndex);

		ImGui::Begin(windowName.c_str(), nullptr, windowFlags);
		const bool viewClipped = PushSplitscreenViewClip(playerIndex);

		float alpha = 1.0f;

		ImVec4 shieldColor = ImGui::ColorConvertU32ToFloat4(UI::SwapColorEndianness(0xFFFFFFFF));

		ImColor color(shieldColor);
		float h, s, v;
		ImGui::ColorConvertRGBtoHSV(color.Value.x, color.Value.y, color.Value.z, h, s, v);

		// Boost saturation and value for more "pop"
		s = ImClamp(s * 1.4f, 0.0f, 1.0f); // Increase saturation by 40%
		v = ImClamp(v * 1.8f, 0.0f, 1.0f); // Increase brightness by 80%

		ImVec4 poppedColor;
		ImGui::ColorConvertHSVtoRGB(h, s, v, poppedColor.x, poppedColor.y, poppedColor.z);
		poppedColor.w = lockOnFade[playerIndex].alpha; // Set alpha

		ImColor colorWithAlpha(poppedColor);
		ImColor fgColorWithAlpha(1.0f, 1.0f, 1.0f, lockOnFade[playerIndex].alpha);

		CrimsonGameplay::GetLockedOnEnemyShield(actorData);
		auto& lockedOnEnemyShield = crimsonPlayer[playerIndex].lockedOnEnemyShield;
		auto& lockedOnEnemyMaxShield = crimsonPlayer[playerIndex].lockedOnEnemyMaxShield;

		float shieldFraction = lockedOnEnemyShield / lockedOnEnemyMaxShield;

		const float fadeInDuration = 0.25f;
		const float fadeOutDuration = 0.25f;
		UpdateFade(lockOnFade[playerIndex], ringMotion.tracking, fadeInDuration, fadeOutDuration, ImGui::GetIO().DeltaTime);

		// Calculate centered texture position within the window
		ImVec2 windowContentPos = windowPos;
		ImVec2 centeredTexturePos = ImVec2(
			windowContentPos.x + (windowSize.x - textureWidth) * 0.5f,
			windowContentPos.y + (windowSize.y - textureHeight) * LockOnRingVertical()
		);
		RecordLockOnRing(playerIndex, windowPos, windowSize, ImVec2(textureWidth, textureHeight),
			ImVec2(centeredTexturePos.x + textureWidth * 0.5f, centeredTexturePos.y + textureHeight * 0.5f));

		if (lockOnFade[playerIndex].alpha > 0.01f) {
			bool shieldRingDrawn = false;
			float lintFill = shieldFraction;
			if (ringEffect && D3D11::deviceContext) {
				const LockOnHudDebug& d = HUD_LockOnDebug();
				const float effectFill = d.ringEffectCodePie ? 1.0f : shieldFraction;
				const float pieFill = d.ringEffectCodePie ? shieldFraction : 1.0f;
				// The effect carries its own colour.
				ID3D11ShaderResourceView* ringView = ringEffect->Render(D3D11::deviceContext, playerIndex,
					nullptr, effectFill, d.shieldRingEffectScale, glm::vec2(d.ringEffectOffsetX, d.ringEffectOffsetY));
				if (ringView) {
					ImDrawList* drawList = ImGui::GetWindowDrawList();
					const float fade = lockOnFade[playerIndex].alpha;
					const float drawScale = d.shieldRingEffectDrawScale;
					const ImVec2 effectPos(centeredTexturePos.x - (textureWidth * (drawScale - 1.0f)) * 0.5f,
						centeredTexturePos.y - (textureHeight * (drawScale - 1.0f)) * 0.5f);
					drawList->AddCallback(HUD2PremultipliedBlendCallback, nullptr);
					DrawRotatedImagePie(
						(ImTextureID)ringView,
						effectPos,
						ImVec2(textureWidth * drawScale, textureHeight * drawScale),
						lockOnAngle[playerIndex],
						ImColor(fade, fade, fade, fade),
						pieFill
					);
					drawList->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
					shieldRingDrawn = true;
					lintFill = d.ringEffectCodePie ? pieFill : effectFill;
				}
			}

			if (!shieldRingDrawn && LockOnTexture->IsValid()) {
				DrawRotatedImagePie(
					LockOnShieldTexture->GetTexture(),
					centeredTexturePos,
					ImVec2(textureWidth, textureHeight),
					lockOnAngle[playerIndex],
					colorWithAlpha,
					shieldFraction
				);
				DrawRotatedImagePie(
					LockOnShieldTexture->GetTexture(),
					centeredTexturePos,
					ImVec2(textureWidth, textureHeight),
					lockOnAngle[playerIndex],
					fgColorWithAlpha,
					shieldFraction
				);
			} else if (!shieldRingDrawn) {
				ImGui::GetWindowDrawList()->AddRectFilled(texturePos, ImVec2(texturePos.x + textureWidth, texturePos.y + textureHeight), ImColor(1.0f, 1.0f, 1.0f, alpha));
			}

			// The shield art is drawn white, but its lint stays blue.
			DrawLockOnLint(centeredTexturePos, ImVec2(textureWidth, textureHeight), lockOnAngle[playerIndex],
				lintFill, ImVec4(0.60f, 0.78f, 1.0f, lockOnFade[playerIndex].alpha), HUD_LockOnDebug().shieldLintWhiteness);
		}

		PopSplitscreenViewClip(viewClipped);
		ImGui::End();
	}
}

ImColor GetStyleFlashColor(int style, uint8 character) {
	switch (style) {
	case STYLE::TRICKSTER:     if (character == CHARACTER::DANTE) return ImColor(UI::SwapColorEndianness(0xf4dc07FF)); 
								else return ImColor(UI::SwapColorEndianness(0x44bccdFF)); // Yellow / Light Blue
	case STYLE::SWORDMASTER:   return ImColor(UI::SwapColorEndianness(0xf30202FF)); // Red
	case STYLE::GUNSLINGER:    return ImColor(UI::SwapColorEndianness(0x0096bfff)); // Blue
	case STYLE::ROYALGUARD:    return ImColor(UI::SwapColorEndianness(0x00fe27FF)); // Green
	case STYLE::DOPPELGANGER:  return ImColor(UI::SwapColorEndianness(0xfe5102FF)); // Orange
	case STYLE::QUICKSILVER:   if (character == CHARACTER::DANTE) return ImColor(UI::SwapColorEndianness(0xd40af0FF));
						   else return ImColor(UI::SwapColorEndianness(0xb5b5b5FF));
		 // Purple
	default:                   return ImColor(UI::SwapColorEndianness(0xFFFFFFFF)); // White fallback
	}
}

static void StyleDisplayWindowView(int view) {
	auto* mainActorPtr = HudViewActor(view);
	if (!mainActorPtr) {
		return;
	}
	auto& mainActorData = *mainActorPtr;
	if (!(InGame() && !g_inGameCutscene)) {
		return;
	}
	if (!activeCrimsonConfig.CrimsonHudAddons.stylesDisplay || g_inCredits) {
		return;
	}
	// dmc3.exe + 27E86A - C7 86 38 69 00 00 00 00 48 43 - mov[rsi + 00006938], 43480000 { Top Left Count Alpha Timer
	// setting max alpha value(127) }

	// Animation state, one per view.
	struct State {
		int prevStyle = -1;
		int prevCharacter = -1;
		double shakeStartTime = 0.0;
		bool shaking = false;
		double flashStartTime = 0.0;
		bool flashing = false;
		ImColor lastFlashColor = ImColor(0xFFFFFFFF);
		double scaleStartTime = 0.0;
		bool scaling = false;
		float currentScale = 1.0f;
		double compassFlashStartTime = 0.0;
		bool compassFlashing = false;
		ImColor compassLastFlashColor = ImColor(0xDE1C4CFF);
	};
	static State states[PLAYER_COUNT + 1];
	State& state = states[view + 1];

	// --- Shake Animation State ---
	int& prevStyle = state.prevStyle;
	int& prevCharacter = state.prevCharacter;
	double& shakeStartTime = state.shakeStartTime;
	bool& shaking = state.shaking;
	const float shakeDuration = 0.1f; // seconds

	// --- Flash Animation State ---
	double& flashStartTime = state.flashStartTime;
	bool& flashing = state.flashing;
	const float flashDuration = 0.6f;
	ImColor& lastFlashColor = state.lastFlashColor;

	// --- Scale Animation State ---
	double& scaleStartTime = state.scaleStartTime;
	bool& scaling = state.scaling;
	const float scaleDuration = 0.1f;
	float& currentScale = state.currentScale;

	// --- Compass Letter Flash Animation State ---
	double& compassFlashStartTime = state.compassFlashStartTime;
	bool& compassFlashing = state.compassFlashing;
	const float compassFlashDuration = 0.25f;
	ImColor& compassLastFlashColor = state.compassLastFlashColor;

	auto& character = mainActorData.character;
	float inGameAlpha = HudViewTopLeftAlpha(view);

	int currentStyle = mainActorData.style;
	int currentCharacter = mainActorData.character;

	// Detect style or character change
	if (currentStyle != prevStyle || currentCharacter != prevCharacter) {
		shakeStartTime = ImGui::GetTime();
		shaking = true;
		// Flash logic
		flashStartTime = ImGui::GetTime();
		flashing = true;
		lastFlashColor = GetStyleFlashColor(currentStyle, character);
		// Scale logic
		scaleStartTime = ImGui::GetTime();
		scaling = true;
		// Compass Letter Flash logic
		compassFlashStartTime = ImGui::GetTime();
		compassFlashing = true;
		compassLastFlashColor = GetStyleFlashColor(currentStyle, character);
		prevStyle = currentStyle;
		prevCharacter = currentCharacter;
	}

	float styleGlassTextureSizeX = 596.0f * 0.95f * scaleFactorY;
	float styleGlassTextureSizeY = 485.50f * 0.95f * scaleFactorY;

	ImVec2 styleGlassWindowSize = ImVec2(
		styleGlassTextureSizeX + (50.0f * scaleFactorY),
		styleGlassTextureSizeY + (50.0f * scaleFactorY));

	// Get the center of the screen 
	float screenCenterX = ImGui::GetIO().DisplaySize.x * 0.5f - styleGlassWindowSize.x;
	float screenCenterY = ImGui::GetIO().DisplaySize.y * 0.5f - styleGlassWindowSize.y;

	// Apply your negative offset from center
	ImVec2 styleGlassWindowPos = ImVec2(
		screenCenterX - (440.0f * scaleFactorY),
		-120.0f * scaleFactorY
	);

	ImVec2 styleCompassHybridWindowPos = ImVec2(
		screenCenterX - (395.0f * scaleFactorY),
		-120.0f * scaleFactorY
	);

	ImVec2 styleCompassWindowPos = activeCrimsonConfig.CrimsonHudAddons.positionings ?
		styleGlassWindowPos :
		styleCompassHybridWindowPos;

	const TopLeftHudSync hudSync = GetTopLeftHudSync(view);
	styleGlassWindowPos = hudSync.Pos(styleGlassWindowPos);
	styleCompassWindowPos = hudSync.Pos(styleCompassWindowPos);
	styleGlassTextureSizeX *= hudSync.scale;
	styleGlassTextureSizeY *= hudSync.scale;
	styleGlassWindowSize = ImVec2(styleGlassWindowSize.x * hudSync.scale, styleGlassWindowSize.y * hudSync.scale);

	ImGui::SetNextWindowSize(styleGlassWindowSize);
	ImGui::SetNextWindowPos(styleCompassWindowPos);

	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	// STYLE COMPASS
	ImGui::Begin(HudViewWindowName("StyleCompassWindow", view), nullptr, windowFlags);
	HudViewClipGuard compassClip(view);

	{
		float textureWidth = styleGlassTextureSizeX;
		float textureHeight = styleGlassTextureSizeY;

		ImVec2 windowPos = ImGui::GetWindowPos();
		ImVec2 texturePos = ImVec2(
			windowPos.x,
			windowPos.y + (styleGlassWindowSize.y - textureHeight) * 0.5f
		);

		auto DrawSmallLetterCompass = [](ID3D11ShaderResourceView* texture, uint8 currentStyle, uint8 style,
			ImVec2 windowPos, ImVec2 styleGlassTextureSize, ImColor colorWithAlpha) {
				auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);

				float textureWidth = styleGlassTextureSize.x;
				float textureHeight = styleGlassTextureSize.y;
				ImVec2 texturePosNoShake = ImVec2(
					windowPos.x,
					windowPos.y + (styleGlassTextureSize.y - textureHeight) * 0.5f
				);

				if (style != currentStyle) {
					if (style == STYLE::QUICKSILVER && !sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::QUICKSILVER]) return;
					if (style == STYLE::DOPPELGANGER && !sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::DOPPELGANGER]) return;
					ImGui::GetWindowDrawList()->AddImage(
						texture,
						texturePosNoShake,
						ImVec2(texturePosNoShake.x + textureWidth, texturePosNoShake.y + textureHeight),
						ImVec2(0, 0), ImVec2(1, 1),
						colorWithAlpha
					);
				}
			};

		// --- Apply Shake Offset ---
		float shakeOffsetX = 0.0f;
		float shakeOffsetY = 0.0f;
		const float shakeAmountX = 1.5f;
		const float shakeAmountY = 2.0f;
		if (shaking) {
			float t = static_cast<float>(ImGui::GetTime() - shakeStartTime);
			if (t < shakeDuration) {
				float norm = t / shakeDuration;
				float ease = -0.5f * (cosf(3.14159265f * norm) - 1.0f);
				float wave = sinf(norm * 8.0f * 3.14159265f);
				shakeOffsetX = wave * shakeAmountX * ease;
				shakeOffsetY = wave * shakeAmountY * ease;
			} else {
				shaking = false;
			}
		}
		texturePos.x += shakeOffsetX;
		texturePos.y += shakeOffsetY;

		ImColor colorWithAlpha(1.0f, 1.0f, 1.0f, inGameAlpha);
		auto usedActiveCompassTexture = tBig->GetTexture();

		if (character == CHARACTER::DANTE) {
			switch (mainActorData.style) {
			case (STYLE::TRICKSTER):
				usedActiveCompassTexture = tBig->GetTexture();
				break;
			case (STYLE::SWORDMASTER):
				usedActiveCompassTexture = sBig->GetTexture();
				break;
			case (STYLE::GUNSLINGER):
				usedActiveCompassTexture = gBig->GetTexture();
				break;
			case (STYLE::ROYALGUARD):
				usedActiveCompassTexture = rBig->GetTexture();
				break;
			case (STYLE::DOPPELGANGER):
				usedActiveCompassTexture = dBig->GetTexture();
				break;
			case (STYLE::QUICKSILVER):
				usedActiveCompassTexture = qBig->GetTexture();
				break;
			default:
				usedActiveCompassTexture = tBig->GetTexture();
				break;
			}
		}
		if (character == CHARACTER::DANTE) {
			DrawSmallLetterCompass(tSmall->GetTexture(), mainActorData.style, STYLE::TRICKSTER,
				texturePos, ImVec2(styleGlassTextureSizeX, styleGlassTextureSizeY), colorWithAlpha);
			DrawSmallLetterCompass(sSmall->GetTexture(), mainActorData.style, STYLE::SWORDMASTER,
				texturePos, ImVec2(styleGlassTextureSizeX, styleGlassTextureSizeY), colorWithAlpha);
			DrawSmallLetterCompass(gSmall->GetTexture(), mainActorData.style, STYLE::GUNSLINGER,
				texturePos, ImVec2(styleGlassTextureSizeX, styleGlassTextureSizeY), colorWithAlpha);
			DrawSmallLetterCompass(rSmall->GetTexture(), mainActorData.style, STYLE::ROYALGUARD,
				texturePos, ImVec2(styleGlassTextureSizeX, styleGlassTextureSizeY), colorWithAlpha);
			DrawSmallLetterCompass(dSmall->GetTexture(), mainActorData.style, STYLE::DOPPELGANGER,
				texturePos, ImVec2(styleGlassTextureSizeX, styleGlassTextureSizeY), colorWithAlpha);
			DrawSmallLetterCompass(qSmall->GetTexture(), mainActorData.style, STYLE::QUICKSILVER,
				texturePos, ImVec2(styleGlassTextureSizeX, styleGlassTextureSizeY), colorWithAlpha);

			// --- Scaling Animation for Active Compass Texture ---
			float scale = 1.0f;
			if (scaling) {
				float t = static_cast<float>(ImGui::GetTime() - scaleStartTime);
				if (t < scaleDuration) {
					float norm = t / scaleDuration;
					const float s = 9.70158f;
					float ease = 1.0f + s * powf(norm - 1.0f, 3) + s * (norm - 1.0f) * powf(norm - 1.0f, 2);
					scale = ImLerp(0.87f, 1.0f, ease);
				} else {
					scaling = false;
					scale = 1.0f;
				}
			}
			ImVec2 scaledSize = ImVec2(textureWidth * scale, textureHeight * scale);
			ImVec2 scaledPos = ImVec2(
				texturePos.x + (textureWidth - scaledSize.x) * 0.5f,
				texturePos.y + (textureHeight - scaledSize.y) * 0.5f
			);

			// --- Flash Color Animation for Active Compass Texture ---
			ImColor compassColorWithAlpha = ImColor(1.0f, 1.0f, 1.0f, inGameAlpha);
			ImVec4 flashV = compassLastFlashColor;
			ImVec4 whiteV = ImVec4(1.0f, 1.0f, 1.0f, inGameAlpha);
			ImVec4 baseV = ImLerp(flashV, whiteV, 1.0f);
			baseV.w = inGameAlpha;

			if (compassFlashing) {
				float t = static_cast<float>(ImGui::GetTime() - compassFlashStartTime);
				if (t < compassFlashDuration) {
					float lerpT = t / compassFlashDuration;
					lerpT = ImClamp(lerpT, 0.0f, 1.0f);
					ImVec4 lerped = ImLerp(flashV, baseV, lerpT); // Lerp from 100% color to 45% color
					lerped.w = inGameAlpha;
					compassColorWithAlpha = ImColor(lerped);
				} else {
					compassFlashing = false;
					compassColorWithAlpha = ImColor(baseV);
				}
			} else {
				compassColorWithAlpha = ImColor(baseV);
			}

			if (usedActiveCompassTexture) {
				ImGui::GetWindowDrawList()->AddImage(
					usedActiveCompassTexture,
					scaledPos,
					ImVec2(scaledPos.x + scaledSize.x, scaledPos.y + scaledSize.y),
					ImVec2(0, 0), ImVec2(1, 1),
					compassColorWithAlpha
				);
			}
		}
	}

	ImGui::End(); // End StyleCompassWindow

	ImGui::SetNextWindowSize(styleGlassWindowSize);
	ImGui::SetNextWindowPos(styleCompassWindowPos);

	// STYLE BADGE
	ImGui::Begin(HudViewWindowName("StyleBadgeWindow", view), nullptr, windowFlags);
	HudViewClipGuard badgeClip(view);

	{
		float textureWidth = styleGlassTextureSizeX;
		float textureHeight = styleGlassTextureSizeY;

		ImVec2 windowPos = ImGui::GetWindowPos();
		ImVec2 texturePos = ImVec2(
			windowPos.x,
			windowPos.y + (styleGlassWindowSize.y - textureHeight) * 0.5f
		);

		// --- Apply Shake Offset ---
		float shakeOffsetX = 0.0f;
		float shakeOffsetY = 0.0f;
		const float shakeAmountX = 1.5f;
		const float shakeAmountY = 2.0f;
		if (shaking) {
			float t = static_cast<float>(ImGui::GetTime() - shakeStartTime);
			if (t < shakeDuration) {
				float norm = t / shakeDuration;
				float ease = -0.5f * (cosf(3.14159265f * norm) - 1.0f);
				float wave = sinf(norm * 8.0f * 3.14159265f);
				shakeOffsetX = wave * shakeAmountX * ease;
				shakeOffsetY = wave * shakeAmountY * ease;
			} else {
				shaking = false;
			}
		}
		texturePos.x += shakeOffsetX;
		texturePos.y += shakeOffsetY;

		// --- Flash Color Logic ---
		ImColor badgeColor = ImColor(1.0f, 1.0f, 1.0f, inGameAlpha);
		ImVec4 flashV = lastFlashColor;
		ImVec4 whiteV = ImVec4(1.0f, 1.0f, 1.0f, inGameAlpha);
		ImVec4 baseV = ImLerp(flashV, whiteV, 0.55f); // 45% color, 55% white
		baseV.w = inGameAlpha;

		if (flashing) {
			float t = static_cast<float>(ImGui::GetTime() - flashStartTime);
			if (t < flashDuration) {
				float lerpT = t / flashDuration;
				lerpT = ImClamp(lerpT, 0.0f, 1.0f);
				ImVec4 lerped = ImLerp(flashV, baseV, lerpT); // Lerp from 100% color to 45% color
				lerped.w = inGameAlpha;
				badgeColor = ImColor(lerped);
			} else {
				flashing = false;
				badgeColor = ImColor(baseV);
			}
		} else {
			badgeColor = ImColor(baseV);
		}

		auto usedBadgeTexture = tricksterBadge->GetTexture();
		if (character == CHARACTER::DANTE) {
			switch (mainActorData.style) {
			case (STYLE::TRICKSTER):
				usedBadgeTexture = tricksterBadge->GetTexture();
				break;
			case (STYLE::SWORDMASTER):
				usedBadgeTexture = swordmasterBadge->GetTexture();
				break;
			case (STYLE::GUNSLINGER):
				usedBadgeTexture = gunslingerBadge->GetTexture();
				break;
			case (STYLE::ROYALGUARD):
				usedBadgeTexture = royalguardBadge->GetTexture();
				break;
			case (STYLE::DOPPELGANGER):
				usedBadgeTexture = doppelgangerBadge->GetTexture();
				break;
			case (STYLE::QUICKSILVER):
				usedBadgeTexture = quicksilverBadge->GetTexture();
				break;
			}
		} else if (character == CHARACTER::VERGIL) {
			switch (mainActorData.style) {
			case (STYLE::DARK_SLAYER):
				usedBadgeTexture = darkslayerVergilBadge->GetTexture();
				break;
			case (STYLE::QUICKSILVER):
				usedBadgeTexture = quicksilverVergilBadge->GetTexture();
				break;
			}
		}

		// Draw the texture
		if (usedBadgeTexture) {
			ImGui::GetWindowDrawList()->AddImage(
				usedBadgeTexture,
				texturePos,
				ImVec2(texturePos.x + textureWidth, texturePos.y + textureHeight),
				ImVec2(0, 0), ImVec2(1, 1),
				badgeColor
			);
		}

		if (diamondTGSR->GetTexture() && mainActorData.character == CHARACTER::DANTE) {
			ImGui::GetWindowDrawList()->AddImage(
				diamondTGSR->GetTexture(),
				texturePos,
				ImVec2(texturePos.x + textureWidth, texturePos.y + textureHeight),
				ImVec2(0, 0), ImVec2(1, 1),
				badgeColor
			);
		}
	}

	ImGui::End(); // End StyleBadgeWindow

	// STYLE GLASS 
	if (activeCrimsonConfig.CrimsonHudAddons.stylesDisplay == STYLESDISPLAY::WITH_BROKEN_GLASS) {
		ImGui::SetNextWindowSize(styleGlassWindowSize);
		ImGui::SetNextWindowPos(styleGlassWindowPos);

		ImGui::Begin(HudViewWindowName("StyleGlassWindow", view), nullptr, windowFlags);
		HudViewClipGuard glassClip(view);

		{
			float textureWidth = styleGlassTextureSizeX;
			float textureHeight = styleGlassTextureSizeY;

			ImVec2 windowPos = ImGui::GetWindowPos();
			ImVec2 texturePos = ImVec2(
				windowPos.x,
				windowPos.y + (styleGlassWindowSize.y - textureHeight) * 0.5f
			);

			// --- Apply Shake Offset ---
			float shakeOffsetX = 0.0f;
			float shakeOffsetY = 0.0f;
			const float shakeAmountX = 1.5f;
			const float shakeAmountY = 2.0f;
			if (shaking) {
				float t = static_cast<float>(ImGui::GetTime() - shakeStartTime);
				if (t < shakeDuration) {
					float norm = t / shakeDuration;
					float ease = -0.5f * (cosf(3.14159265f * norm) - 1.0f);
					float wave = sinf(norm * 8.0f * 3.14159265f);
					shakeOffsetX = wave * shakeAmountX * ease;
					shakeOffsetY = wave * shakeAmountY * ease;
				} else {
					shaking = false;
				}
			}
			texturePos.x += shakeOffsetX;
			texturePos.y += shakeOffsetY;

			// --- Scaling Animation for Glass Texture (same as style letter) ---
			float scale = 1.0f;
			if (scaling) {
				float t = static_cast<float>(ImGui::GetTime() - scaleStartTime);
				if (t < scaleDuration) {
					float norm = t / scaleDuration;
					const float s = -5.70158f;
					float ease = 1.0f + s * powf(norm - 1.0f, 3) + s * (norm - 1.0f) * powf(norm - 1.0f, 2);
					scale = ImLerp(0.87f, 1.0f, ease);
				} else {
					scale = 1.0f;
				}
			}
			ImVec2 scaledSize = ImVec2(textureWidth * scale, textureHeight * scale);
			ImVec2 scaledPos = ImVec2(
				texturePos.x + (textureWidth - scaledSize.x) * 0.5f,
				texturePos.y + (textureHeight - scaledSize.y) * 0.5f
			);

			ImColor colorWithAlpha(1.0f, 1.0f, 1.0f, inGameAlpha);

			auto usedGlassTexture = tricksterGlass->GetTexture();
			if (character == CHARACTER::DANTE) {
				switch (mainActorData.style) {
				case (STYLE::TRICKSTER):
					usedGlassTexture = tricksterGlass->GetTexture();
					break;
				case (STYLE::SWORDMASTER):
					usedGlassTexture = swordmasterGlass->GetTexture();
					break;
				case (STYLE::GUNSLINGER):
					usedGlassTexture = gunslingerGlass->GetTexture();
					break;
				case (STYLE::ROYALGUARD):
					usedGlassTexture = royalguardGlass->GetTexture();
					break;
				case (STYLE::DOPPELGANGER):
					usedGlassTexture = doppelgangerGlass->GetTexture();
					break;
				case (STYLE::QUICKSILVER):
					usedGlassTexture = quicksilverGlass->GetTexture();
					break;
				}
			} else if (character == CHARACTER::VERGIL) {
				switch (mainActorData.style) {
				case (STYLE::DARK_SLAYER):
					usedGlassTexture = darkslayerVergilGlass->GetTexture();
					break;
				case (STYLE::QUICKSILVER):
					usedGlassTexture = quicksilverVergilGlass->GetTexture();
					break;
				}
			}

			// Draw the texture with scaling
			if (usedGlassTexture) {
				ImGui::GetWindowDrawList()->AddImage(
					usedGlassTexture,
					scaledPos,
					ImVec2(scaledPos.x + scaledSize.x, scaledPos.y + scaledSize.y),
					ImVec2(0, 0), ImVec2(1, 1),
					colorWithAlpha
				);
			}
		}

		ImGui::End(); // End StyleGlassWindow
	}
}

void StyleDisplayWindow() {
	// Crimson HUD 2.0 draws its own top-left group.
	ForEachHudView([](int view) {
		if (!HUD_CrimsonHUD2ActiveFor(view)) {
			StyleDisplayWindowView(view);
		}
	});
}

static bool DanteHUD2StyleNamePlacement(int view, ImVec2& pos, float& scale, float& alpha, bool& crimsonTheme, int& style);

static void StyleTextDisplayWindowView(int view) {
	const bool hud2Active = HUD_DanteHUD2ActiveFor(view);
	auto* mainActorPtr = HudViewActor(view);
	if (!hud2Active && !mainActorPtr) {
		return;
	}
	if (hud2Active) {
		if (g_inGameCutscene || g_inCredits || activeCrimsonConfig.HudOptions.hideMainHUD) {
			return;
		}
	} else {
		if (!mainActorPtr || !(InGame() && !g_inGameCutscene)) {
			return;
		}
		if (activeCrimsonConfig.HudOptions.hideMainHUD || g_inCredits) {
			return;
		}
	}
	int currentStyle = mainActorPtr ? CrimsonDarkslayer::GetDisplayStyle(*mainActorPtr) : -1;
	int currentCharacter = hud2Active ? CHARACTER::DANTE : mainActorPtr->character;
	if (!activeCrimsonConfig.CrimsonHudAddons.displayStyleNames || currentCharacter != CHARACTER::DANTE) return;

	float styleTextTextureSizeX = (1100.0f * 0.5f) * scaleFactorY;
	float styleTextTextureSizeY = (200.00f * 0.5f) * scaleFactorY;

	ImVec2 styleTextWindowSize = ImVec2(
		styleTextTextureSizeX + (50.0f * scaleFactorY),
		styleTextTextureSizeY + (50.0f * scaleFactorY));

	// Get the center of the screen 
	float screenCenterX = ImGui::GetIO().DisplaySize.x * 0.5f - styleTextWindowSize.x;
	float screenCenterY = ImGui::GetIO().DisplaySize.y * 0.5f - styleTextWindowSize.y;

	// Apply your negative offset from center
	ImVec2 styleTextWindowPos = ImVec2(
		screenCenterX - (200.0f * scaleFactorY),
		-47.0f * scaleFactorY);

	ImVec2 styleTextHybridWindowPos = ImVec2(
		screenCenterX - (200.0f * scaleFactorY),
		-20.0f * scaleFactorY);

	const TopLeftHudSync hudSync = GetTopLeftHudSync(view);
	const ImVec2 styleTextBasePos = activeCrimsonConfig.CrimsonHudAddons.positionings ? styleTextWindowPos : styleTextHybridWindowPos;
	float sizeScale = hudSync.scale;
	ImVec2 styleTextPos = hudSync.Pos(styleTextBasePos);
	float alpha = HudViewTopLeftAlpha(view);
	bool hud2CrimsonTheme = false;
	if (hud2Active) {
		ImVec2 texturePos;
		if (!DanteHUD2StyleNamePlacement(view, texturePos, sizeScale, alpha, hud2CrimsonTheme, currentStyle)) {
			return;
		}
		// Placement is the texture's top-left, the window pads 25px above it.
		styleTextPos = ImVec2(texturePos.x, texturePos.y - 25.0f * scaleFactorY * sizeScale);
	} else if (currentStyle < 0) {
		return;
	}
	styleTextTextureSizeX *= sizeScale;
	styleTextTextureSizeY *= sizeScale;
	styleTextWindowSize = ImVec2(styleTextWindowSize.x * sizeScale, styleTextWindowSize.y * sizeScale);

	ImGui::SetNextWindowSize(styleTextWindowSize);
	ImGui::SetNextWindowPos(styleTextPos);

	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	// Animation state, one per view.
	struct State {
		int prevStyle = -1;
		int prevCharacter = -1;
		double blurStartTime = 0.0;
		bool showBlur = false;
		double slideStartTime = 0.0;
		bool sliding = false;
	};
	static State states[PLAYER_COUNT + 1];
	State& state = states[view + 1];

	// --- Blur Animation State ---
	int& prevStyle = state.prevStyle;
	int& prevCharacter = state.prevCharacter;
	double& blurStartTime = state.blurStartTime;
	const float blurDuration = 0.13f;
	bool& showBlur = state.showBlur;

	// --- Slide Animation State ---
	double& slideStartTime = state.slideStartTime;
	const float slideDuration = 0.2f;
	bool& sliding = state.sliding;

	// Detect style or character change
	if (currentStyle != prevStyle || currentCharacter != prevCharacter) {
		blurStartTime = ImGui::GetTime();
		showBlur = true;
		sliding = false; // Reset sliding, will start after blur
		prevStyle = currentStyle;
		prevCharacter = currentCharacter;
	}

	ImGui::Begin(HudViewWindowName("StyleTextWindow", view), nullptr, windowFlags);
	HudViewClipGuard textClip(view);
	{
		float textureWidth = styleTextTextureSizeX;
		float textureHeight = styleTextTextureSizeY;
		ImVec2 windowPos = ImGui::GetWindowPos();
		ImVec2 texturePos = ImVec2(
			windowPos.x,
			windowPos.y + (styleTextWindowSize.y - textureHeight) * 0.5f
		);

		auto usedActiveTextTexture = tricksterText->GetTexture();
		auto usedActiveTextBlurTexture = tricksterTextBlur->GetTexture();
		if (currentCharacter == CHARACTER::DANTE) {
			switch (currentStyle) {
			case (STYLE::TRICKSTER):
				usedActiveTextTexture = tricksterText->GetTexture();
				usedActiveTextBlurTexture = tricksterTextBlur->GetTexture();
				break;
			case (STYLE::SWORDMASTER):
				usedActiveTextTexture = swordmasterText->GetTexture();
				usedActiveTextBlurTexture = swordmasterTextBlur->GetTexture();
				break;
			case (STYLE::GUNSLINGER):
				usedActiveTextTexture = gunslingerText->GetTexture();
				usedActiveTextBlurTexture = gunslingerTextBlur->GetTexture();
				break;
			case (STYLE::ROYALGUARD):
				usedActiveTextTexture = royalguardText->GetTexture();
				usedActiveTextBlurTexture = royalguardTextBlur->GetTexture();
				break;
			case (STYLE::DOPPELGANGER):
				usedActiveTextTexture = doppelgangerText->GetTexture();
				usedActiveTextBlurTexture = doppelgangerTextBlur->GetTexture();
				break;
			case (STYLE::QUICKSILVER):
				usedActiveTextTexture = quicksilverText->GetTexture();
				usedActiveTextBlurTexture = quicksilverTextBlur->GetTexture();
				break;
			case (STYLE_DISPLAY::DANTE_DARKSLAYER):
				if (darkslayerText && darkslayerTextBlur) {
					usedActiveTextTexture = darkslayerText->GetTexture();
					usedActiveTextBlurTexture = darkslayerTextBlur->GetTexture();
				}
				break;
			default:
				usedActiveTextTexture = tricksterText->GetTexture();
				usedActiveTextBlurTexture = tricksterTextBlur->GetTexture();
				break;
			}
		}
		if (hud2CrimsonTheme) {
			if (auto texture = StyleNameHUD2CrimsonTexture(currentStyle, false)) {
				usedActiveTextTexture = texture;
			}
			if (auto texture = StyleNameHUD2CrimsonTexture(currentStyle, true)) {
				usedActiveTextBlurTexture = texture;
			}
		}

		// Blur logic: show blur for blurDuration after style change
		bool blurActive = false;
		if (showBlur) {
			float t = static_cast<float>(ImGui::GetTime() - blurStartTime);
			if (t < blurDuration) {
				blurActive = true;
			} else {
				showBlur = false;
				sliding = true;
				slideStartTime = ImGui::GetTime();
			}
		}

		if (blurActive && usedActiveTextBlurTexture) {
			ImGui::GetWindowDrawList()->AddImage(
				usedActiveTextBlurTexture,
				texturePos,
				ImVec2(texturePos.x + textureWidth, texturePos.y + textureHeight),
				ImVec2(0, 0), ImVec2(1, 1),
				ImColor(1.0f, 1.0f, 1.0f, alpha)
			);
		} else if (usedActiveTextTexture) {
			// --- Slide Animation for non-blurred text ---
			float offsetX = 0.0f;
			if (sliding) {
				float t = static_cast<float>(ImGui::GetTime() - slideStartTime);
				if (t < slideDuration) {
					float norm = t / slideDuration;
					// Ease out back (bouncy) curve
					const float s = 1.70158f * 1.2f; // slightly more bounce
					float ease = 1.0f + s * powf(norm - 1.0f, 3) + s * (norm - 1.0f) * powf(norm - 1.0f, 2);
					offsetX = ImLerp(-100.0f * scaleFactorY * sizeScale, 0.0f, ease);
				} else {
					sliding = false;
					offsetX = 0.0f;
				}
			}
			ImVec2 animatedPos = ImVec2(texturePos.x + offsetX, texturePos.y);


			ImGui::GetWindowDrawList()->AddImage(
				usedActiveTextTexture,
				animatedPos,
				ImVec2(animatedPos.x + textureWidth, animatedPos.y + textureHeight),
				ImVec2(0, 0), ImVec2(1, 1),
				ImColor(1.0f, 1.0f, 1.0f, alpha)
			);
		}
	}
	ImGui::End();
}

void StyleTextDisplayWindow() {
	ForEachHudView(StyleTextDisplayWindowView);
}

static void StyleEXPDisplayWindowView(int view) {
	auto* mainActorPtr = HudViewActor(view);
	if (!mainActorPtr) {
		return;
	}
	auto& mainActorData = *mainActorPtr;
	if (!(InGame() && !g_inGameCutscene)) {
		return;
	}
	if (!activeCrimsonConfig.CrimsonHudAddons.stylesDisplay || g_inCredits) {
		return;
	}

	if (mainActorData.style == STYLE::DOPPELGANGER || mainActorData.style == STYLE::QUICKSILVER) return;

	auto& character = mainActorData.character;
	if (character != CHARACTER::DANTE && character != CHARACTER::VERGIL) return;
	float alpha = HudViewTopLeftAlpha(view);
	float styleExpTextureSizeX = (80.0f * 0.23f) * scaleFactorY;
	float styleExpTextureSizeY = (513.00f * 0.23f) * scaleFactorY;

	ImVec2 styleExpDispWindowSize = ImVec2(
		styleExpTextureSizeX + (50.0f * scaleFactorY),
		styleExpTextureSizeY + (50.0f * scaleFactorY));

	// Get the center of the screen 
	float screenCenterX = ImGui::GetIO().DisplaySize.x * 0.5f - styleExpDispWindowSize.x;
	float screenCenterY = ImGui::GetIO().DisplaySize.y * 0.5f - styleExpDispWindowSize.y;

	// Apply your negative offset from center
	ImVec2 styleExpDispWindowPosDefault = ImVec2(
		screenCenterX - (830.0f * scaleFactorY),
		180 * scaleFactorY);

	const float styleHudHyrbidPositioningOffsetX = StyleHudHybridPositioningOffsetX();
	ImVec2 styleExpDispWindowPos = styleExpDispWindowPosDefault;
	if (!activeCrimsonConfig.CrimsonHudAddons.positionings) {
		styleExpDispWindowPos.x += styleHudHyrbidPositioningOffsetX;
	}

	const TopLeftHudSync hudSync = GetTopLeftHudSync(view);
	styleExpDispWindowPos = hudSync.Pos(styleExpDispWindowPos);
	styleExpTextureSizeX *= hudSync.scale;
	styleExpTextureSizeY *= hudSync.scale;
	styleExpDispWindowSize = ImVec2(styleExpDispWindowSize.x * hudSync.scale, styleExpDispWindowSize.y * hudSync.scale);

	ImGui::SetNextWindowSize(styleExpDispWindowSize);
	ImGui::SetNextWindowPos(styleExpDispWindowPos);

	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	// Animation state, one per view.
	struct State {
		double expShakeStartTime = 0.0;
		bool expShaking = false;
		int prevExpStyle = -1;
	};
	static State states[PLAYER_COUNT + 1];
	State& state = states[view + 1];

	// --- EXP Bar Shake Animation State ---
	double& expShakeStartTime = state.expShakeStartTime;
	bool& expShaking = state.expShaking;
	const float expShakeDuration = 0.1f; // seconds

	// Detect style change for shake (you may want to trigger this externally)
	int& prevExpStyle = state.prevExpStyle;
	int currentExpStyle = mainActorData.style;
	if (currentExpStyle != prevExpStyle) {
		expShakeStartTime = ImGui::GetTime();
		expShaking = true;
		prevExpStyle = currentExpStyle;
	}

	if (mainActorData.styleLevel == 2) return;

	ImGui::Begin(HudViewWindowName("StyleExpDisplayWindow", view), nullptr, windowFlags);
	HudViewClipGuard expClip(view);

	{
		float textureWidth = styleExpTextureSizeX;
		float textureHeight = styleExpTextureSizeY;
		ImVec2 windowPos = ImGui::GetWindowPos();
		ImVec2 texturePos = ImVec2(
			windowPos.x,
			windowPos.y + (styleExpDispWindowSize.y - textureHeight) * 0.5f
		);

		// --- Apply EXP Shake Offset ---
		float expShakeOffsetX = 0.0f;
		float expShakeOffsetY = 0.0f;
		const float expShakeAmountX = 1.5f;
		const float expShakeAmountY = 2.0f;
		if (expShaking) {
			float t = static_cast<float>(ImGui::GetTime() - expShakeStartTime);
			if (t < expShakeDuration) {
				float norm = t / expShakeDuration;
				float ease = -0.5f * (cosf(3.14159265f * norm) - 1.0f);
				float wave = sinf(norm * 8.0f * 3.14159265f);
				expShakeOffsetX = wave * expShakeAmountX * ease;
				expShakeOffsetY = wave * expShakeAmountY * ease;
			} else {
				expShaking = false;
			}
		}
		texturePos.x += expShakeOffsetX;
		texturePos.y += expShakeOffsetY;

		auto expBorderTexture = character == CHARACTER::DANTE ? styleExpBarBorder->GetTexture() : styleExpBarBorderVergil->GetTexture();
		auto expFillTexture = styleExpBarFill->GetTexture();

		// Determine fill amount

		float maxFillAmount = mainActorData.styleLevel == 0 ? 30000.0f : 99999.0f;

		// Draw fill first
		if (expFillTexture) {
			RenderExpWithFill(expFillTexture,
				texturePos,
				ImVec2(textureWidth, textureHeight),
				mainActorData.styleExpPoints / maxFillAmount,
				ImColor(1.0f, 1.0f, 1.0f, alpha)
			);
		}

		// Draw border on top
		if (expBorderTexture) {
			ImGui::GetWindowDrawList()->AddImage(
				expBorderTexture,
				texturePos,
				ImVec2(texturePos.x + textureWidth, texturePos.y + textureHeight),
				ImVec2(0, 0), ImVec2(1, 1),
				ImColor(1.0f, 1.0f, 1.0f, alpha)
			);
		}
	}

	ImGui::End();
}

void StyleEXPDisplayWindow() {
	ForEachHudView([](int view) {
		if (!HUD_CrimsonHUD2ActiveFor(view)) {
			StyleEXPDisplayWindowView(view);
		}
	});
}

static void StyleLvlDispWindowView(int view) {
	PlayerActorData* actorDataPtr = nullptr;
	if (view >= 0) {
		actorDataPtr = HudViewActor(view);
	} else if (activeConfig.Actor.enable) {
		auto& playerData = GetPlayerData(0);
		auto& activeNewActorData = GetNewActorData(0, playerData.activeCharacterIndex, ENTITY::MAIN);
		if (activeNewActorData.baseAddr) {
			actorDataPtr = reinterpret_cast<PlayerActorData*>(activeNewActorData.baseAddr);
		}
	}
	else {
		actorDataPtr = GetVanillaPlayerActor();
	}

	if (!actorDataPtr) {
		return;
	}
	auto& actorData = *actorDataPtr;
	if (!(InGame() && !g_inGameCutscene)) {
		return;
	}
	if (!activeCrimsonConfig.CrimsonHudAddons.stylesDisplay || g_inCredits) {
		return;
	}
	
	if (actorData.style == STYLE::DOPPELGANGER || actorData.style == STYLE::QUICKSILVER) return;

	uint8 character = actorData.character;
	if (character != CHARACTER::DANTE && character != CHARACTER::VERGIL) return;
	float alpha = HudViewTopLeftAlpha(view);
	float styleLvlTextureSizeX = (76.0f * 0.17f) * scaleFactorY;
	float styleLvlTextureSizeY = (97.0f * 0.17f) * scaleFactorY;

	ImVec2 styleLvlDispWindowSize = ImVec2(
		styleLvlTextureSizeX + (50.0f * 3 * scaleFactorY),
		styleLvlTextureSizeY + (50.0f * 3 * scaleFactorY));

	// Center of the screen
	float screenCenterX = ImGui::GetIO().DisplaySize.x * 0.5f;
	float screenCenterY = ImGui::GetIO().DisplaySize.y * 0.5f;

	ImVec2 styleLvlDispWindowPosDefault = character == CHARACTER::DANTE ? 
		ImVec2(
		screenCenterX - (920.0f * scaleFactorY),
		67.0f * scaleFactorY) : 
		ImVec2(
		screenCenterX - (858.0f * scaleFactorY),
		37.0f * scaleFactorY);

	const float styleHudHyrbidPositioningOffsetX = StyleHudHybridPositioningOffsetX();
	ImVec2 styleLvlDispWindowPos = styleLvlDispWindowPosDefault;
	if (!activeCrimsonConfig.CrimsonHudAddons.positionings) {
		styleLvlDispWindowPos.x += styleHudHyrbidPositioningOffsetX;
	}

	const TopLeftHudSync hudSync = GetTopLeftHudSync(view);
	styleLvlDispWindowPos = hudSync.Pos(styleLvlDispWindowPos);
	styleLvlTextureSizeX *= hudSync.scale;
	styleLvlTextureSizeY *= hudSync.scale;
	styleLvlDispWindowSize = ImVec2(styleLvlDispWindowSize.x * hudSync.scale, styleLvlDispWindowSize.y * hudSync.scale);
	const float scaleFactorY = CrimsonGUI::scaleFactorY * hudSync.scale;

	ImGui::SetNextWindowSize(styleLvlDispWindowSize);
	ImGui::SetNextWindowPos(styleLvlDispWindowPos);

	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	ImGui::Begin(HudViewWindowName("StyleLvlDisplayWindow", view), nullptr, windowFlags);
	HudViewClipGuard lvlClip(view);

	ImColor diamondStyleColor = GetStyleFlashColor(actorData.style, character);
	diamondStyleColor.Value.w = alpha;

	ImVec2 windowPos = ImGui::GetWindowPos();
	ImVec2 diamondMin = ImVec2(windowPos.x + 25.0f * scaleFactorY, windowPos.y + 25.0f * scaleFactorY);
	ImVec2 diamondMax = ImVec2(diamondMin.x + styleLvlTextureSizeX, diamondMin.y + styleLvlTextureSizeY);

	ImGui::GetWindowDrawList()->AddImage(
		styleLevelDiamond->GetTexture(),
		diamondMin,
		diamondMax,
		ImVec2(0, 0), ImVec2(1, 1),
		diamondStyleColor
	);


	if (actorData.styleLevel == 0) {
		ImGui::End(); 
		return;
	}

	ImGui::GetWindowDrawList()->AddImage(
		styleLevelDiamond->GetTexture(),
		diamondMin + ImVec2(20 * scaleFactorY, 0),
		diamondMax + ImVec2(20 * scaleFactorY, 0),
		ImVec2(0, 0), ImVec2(1, 1),
		diamondStyleColor
	);

	if (actorData.styleLevel == 1) {
		ImGui::End();
		return;
	}

	ImGui::GetWindowDrawList()->AddImage(
		styleLevelDiamond->GetTexture(),
		diamondMin + ImVec2(40 * scaleFactorY, 0),
		diamondMax + ImVec2(40 * scaleFactorY, 0),
		ImVec2(0, 0), ImVec2(1, 1),
		diamondStyleColor
	);

	bool isInStyleLevel4 = actorData.character == CHARACTER::DANTE && (
		(actorData.style == STYLE::SWORDMASTER && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::SWORDMASTER_MODDED_MOVES]) ||
		(actorData.style == STYLE::TRICKSTER && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::TRICKSTER_MODDED_MOVES]) ||
		(actorData.style == STYLE::ROYALGUARD && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::ROYALGUARD_MODDED_MOVES]) ||
		(actorData.style == STYLE::GUNSLINGER && ExpConfig::missionExpDataDante.unlocks[UNLOCK_DANTE::GUNSLINGER_MODDED_MOVES]) );

	if (!isInStyleLevel4) {
		ImGui::End();
		return;
	}

	ImGui::GetWindowDrawList()->AddImage(
		styleLevelDiamond->GetTexture(),
		diamondMin + ImVec2(60 * scaleFactorY, 0),
		diamondMax + ImVec2(60 * scaleFactorY, 0),
		ImVec2(0, 0), ImVec2(1, 1),
		diamondStyleColor
	);

	ImGui::End();
}

void StyleLvlDispWindow() {
	ForEachHudView([](int view) {
		if (!HUD_CrimsonHUD2ActiveFor(view)) {
			StyleLvlDispWindowView(view);
		}
	});
}

static void RoyalGaugeDispWindowView(int view) {
	auto* mainActorPtr = HudViewActor(view);
	if (!mainActorPtr) {
		return;
	}
	auto& mainActorData = *mainActorPtr;
	if (!(InGame() && !g_inGameCutscene)) {
		return;
	}
	if (!activeCrimsonConfig.CrimsonHudAddons.stylesDisplay || g_inCredits) {
		return;
	}

	auto& character = mainActorData.character;
	if (character != CHARACTER::DANTE) return;

	float alpha = HudViewTopLeftAlpha(view);
	float royalGaugeTextureSizeX = (200.0f * 0.5f) * scaleFactorY;
	float royalGaugeTextureSizeY = (200.0f * 0.5f) * scaleFactorY;

	ImVec2 royalGaugeWindowSize = ImVec2(
		royalGaugeTextureSizeX + (50.0f * 3 * scaleFactorY),
		royalGaugeTextureSizeY + (50.0f * 3 * scaleFactorY));

	// Center of the screen
	float screenCenterX = ImGui::GetIO().DisplaySize.x * 0.5f;
	float screenCenterY = ImGui::GetIO().DisplaySize.y * 0.5f;

	ImVec2 royalGaugeWindowPosDefault =
		ImVec2(
			screenCenterX - (845.0f * scaleFactorY),
			83.0f * scaleFactorY);

	const float styleHudHyrbidPositioningOffsetX = StyleHudHybridPositioningOffsetX();
	ImVec2 royalGaugeWindowPos = royalGaugeWindowPosDefault;
	if (!activeCrimsonConfig.CrimsonHudAddons.positionings) {
		royalGaugeWindowPos.x += styleHudHyrbidPositioningOffsetX;
	}

	const TopLeftHudSync hudSync = GetTopLeftHudSync(view);
	royalGaugeWindowPos = hudSync.Pos(royalGaugeWindowPos);
	royalGaugeTextureSizeX *= hudSync.scale;
	royalGaugeTextureSizeY *= hudSync.scale;
	royalGaugeWindowSize = ImVec2(royalGaugeWindowSize.x * hudSync.scale, royalGaugeWindowSize.y * hudSync.scale);
	const float scaleFactorY = CrimsonGUI::scaleFactorY * hudSync.scale;

	ImGui::SetNextWindowSize(royalGaugeWindowSize);
	ImGui::SetNextWindowPos(royalGaugeWindowPos);

	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	ImGui::Begin(HudViewWindowName("RoyalGaugeWindow", view), nullptr, windowFlags);
	HudViewClipGuard royalClip(view);

	float textureWidth = royalGaugeTextureSizeX;
	float textureHeight = royalGaugeTextureSizeY;
	ImVec2 windowPos = ImGui::GetWindowPos();
	ImVec2 texturePos = ImVec2(
		windowPos.x,
		windowPos.y + (royalGaugeWindowSize.y - textureHeight) * 0.5f
	);

	float divisorRGLevel = 0.0;
	if (heldStyleExpDataDante.missionStyleLevels[STYLE::ROYALGUARD] == 0) {
		divisorRGLevel = 3000.0f;
	}
	else if (heldStyleExpDataDante.missionStyleLevels[STYLE::ROYALGUARD] == 1) {
		divisorRGLevel = 6000.0f;
	}
	else if (heldStyleExpDataDante.missionStyleLevels[STYLE::ROYALGUARD] == 2) {
		divisorRGLevel = 9000.0f;
	}

	float royalGaugeFraction = divisorRGLevel / 9000.0f; // Should be 0.0f to 1.0f
	float royalGaugeFraction2 = mainActorData.royalguardReleaseDamage / 9000.0f; // Should be 0.0f to 1.0f

	ImColor pinkColor = ImColor(UI::SwapColorEndianness(0x221b67FF));
	pinkColor.Value.w = alpha;

	if (mainActorData.style == STYLE::ROYALGUARD) {
		// LARGE CIRCLE (Pie)
			DrawRotatedImagePie(
				royalGaugeCircle->GetTexture(),
				texturePos,
				ImVec2(textureWidth, textureHeight),
				0.0f,
				pinkColor,
				royalGaugeFraction
		);

			DrawRotatedImagePie(
				royalGaugeCircle->GetTexture(),
				texturePos,
				ImVec2(textureWidth, textureHeight),
				0.0f,
				ImColor(1.0f, 1.0f, 1.0f, alpha),
				royalGaugeFraction2
			);
	} else {
		// Small CIRCLE (Pie, scaled and centered over the big one)
		float smallScale = 0.6f;
		float smallWidth = textureWidth * smallScale;
		float smallHeight = textureHeight * smallScale;
		ImVec2 smallPos = ImVec2(
			texturePos.x + (textureWidth - smallWidth) * 0.5f,
			texturePos.y + (textureHeight - smallHeight) * 0.5f - (15.0f * scaleFactorY)
		);
		DrawRotatedImagePie(
			royalGaugeCircle->GetTexture(),
			smallPos,
			ImVec2(smallWidth, smallHeight),
			0.0f,
			pinkColor,
			royalGaugeFraction
		);

		DrawRotatedImagePie(
			royalGaugeCircle->GetTexture(),
			smallPos,
			ImVec2(smallWidth, smallHeight),
			0.0f,
			ImColor(1.0f, 1.0f, 1.0f, alpha),
			royalGaugeFraction2
		);
	}

	ImGui::End();
}

void RoyalGaugeDispWindow() {
	ForEachHudView([](int view) {
		if (!HUD_CrimsonHUD2ActiveFor(view)) {
			RoyalGaugeDispWindowView(view);
		}
	});
}

static void MirageGaugeMainPlayerView(int view) {
	const int playerIndex = (view < 0) ? 0 : view;
	if (!(activeConfig.Actor.enable &&
		InGame() &&
		crimsonPlayer[playerIndex].character == CHARACTER::VERGIL &&
		!g_inGameCutscene &&
		activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger)) {
		return;
	}
	static bool show = true;
	auto* mainActorPtr = HudViewActor(view);
	if (!mainActorPtr) {
		return;
	}
	auto& mainActorData = *mainActorPtr;

	auto& vergilDoppelganger = crimsonPlayer[playerIndex].vergilDoppelganger;
	auto miragePoints = vergilDoppelganger.miragePoints / vergilDoppelganger.maxMiragePoints;
	auto& mirageTriggerActive = mainActorData.doppelganger;

	const TopLeftHudSync hudSync = GetTopLeftHudSync(view);
	const float baseScaleFactorY = CrimsonGUI::scaleFactorY;
	const float scaleFactorY = baseScaleFactorY * hudSync.scale;

	float dpadTextureWidth = (200.0f * 0.17f) * scaleFactorY;
	float dpadTextureHeight = (200.0f * 0.17f) * scaleFactorY;

	// Adjust the size of the bar
	float barLength = 130.0f * (vergilDoppelganger.maxMiragePoints / maxMiragePointsAmount) * scaleFactorY;
	vec2 size = { barLength, 10.0f * scaleFactorY };

	// Calculate positions
	float padding = 8.0f * scaleFactorY;
	const ImVec2 gaugePos = hudSync.Pos(ImVec2(HUD_VanillaInset(ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y) + 70.0f * baseScaleFactorY, 150.0f * baseScaleFactorY));
	float posX = gaugePos.x;
	float posY = gaugePos.y;

	// The bar's X position is shifted to the right by the dpad texture width + padding
	float barPosX = posX + dpadTextureWidth + padding;

	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	// Window size should fit both dpad and bar
	float windowWidth = dpadTextureWidth + padding + barLength + (50.0f * scaleFactorY);
	float windowHeight = std::max(dpadTextureHeight, 70.0f * scaleFactorY);

	ImGui::SetNextWindowPos(ImVec2(posX, posY));
	ImGui::SetNextWindowSize(ImVec2(windowWidth, windowHeight));

	// --- Fade logic ---
	static float fades[PLAYER_COUNT + 1] = {};
	float& fade = fades[view + 1];
	const float fadeSpeed = 6.0f * ImGui::GetIO().DeltaTime; // Adjust speed as needed

	if (mirageTriggerActive) {
		fade += fadeSpeed;
		if (fade > 1.0f) fade = 1.0f;
	} else {
		fade -= fadeSpeed;
		if (fade < 0.0f) fade = 0.0f;
	}

	// Colors
	ImVec4 inactiveColor = CrimsonUtil::HexToImVec4(0xFFFFFFFF);
	ImVec4 activeColor = CrimsonUtil::HexToImVec4(0x0791d9FF);

	// Lerp between inactive and active color based on fade
	ImVec4 mirageGaugeColor;
	mirageGaugeColor.x = inactiveColor.x + (activeColor.x - inactiveColor.x) * fade;
	mirageGaugeColor.y = inactiveColor.y + (activeColor.y - inactiveColor.y) * fade;
	mirageGaugeColor.z = inactiveColor.z + (activeColor.z - inactiveColor.z) * fade;
	const float hudAlpha = HudViewTopLeftAlpha(view);
	mirageGaugeColor.w = hudAlpha;

	float miragePointsColor[4] = { 1.0f , 1.0f, 1.0, hudAlpha };
	float progressBarBgColor[4] = { 0.2f , 0.2f, 0.2f, hudAlpha };

	if (ImGui::Begin(HudViewWindowName("MirageMainPlayer", view), &show, windowFlags)) {
		HudViewClipGuard mirageClip(view);
		ImDrawList* drawList = ImGui::GetWindowDrawList();
		ImVec2 windowPos = ImGui::GetWindowPos();

		// Draw dpad texture at the left
		ImVec2 dpadPos = ImVec2(windowPos.x, (windowPos.y + 19.0f * scaleFactorY));
		drawList->AddImage(
			mirageGaugeDpadTexture->GetTexture(),
			dpadPos,
			ImVec2(dpadPos.x + dpadTextureWidth, dpadPos.y + dpadTextureHeight),
			ImVec2(0, 0), ImVec2(1, 1),
			*reinterpret_cast<ImColor*>(&miragePointsColor)
		);
		// Draw active overlay with fade
		if (fade > 0.0f) {
			ImColor fadeColor = ImColor(mirageGaugeColor);
			drawList->AddImage(
				mirageGaugeDpadActiveTexture->GetTexture(),
				dpadPos,
				ImVec2(dpadPos.x + dpadTextureWidth, dpadPos.y + dpadTextureHeight),
				ImVec2(0, 0), ImVec2(1, 1),
				fadeColor
			);
		}

		// Move cursor to the right for the bar
		ImGui::SetCursorPos(ImVec2(dpadTextureWidth + padding, (windowHeight - size.y) * 0.5f));

		ImGui::PushStyleColor(ImGuiCol_PlotHistogram, mirageGaugeColor);
		ImGui::PushStyleColor(ImGuiCol_FrameBg, *reinterpret_cast<ImVec4*>(&progressBarBgColor));
		ImGui::PushStyleColor(ImGuiCol_Border, *reinterpret_cast<ImVec4*>(&progressBarBgColor));
		ImGui::ProgressBar(miragePoints, *reinterpret_cast<ImVec2*>(&size), "");
		ImGui::PopStyleColor(3);
	}

	ImGui::End();
}

void MirageGaugeMainPlayer() {
	// Vergil's Crimson HUD 2.0 has its own Mirage gauge.
	ForEachHudView([](int view) {
		if (!HUD_VergilHUD2ActiveFor(view)) {
			MirageGaugeMainPlayerView(view);
		}
	});
}

Texture2DD3D11 *getCrimsonGradient()
{
	return crimsonTitleGradient;
}

Texture2DD3D11 *getRedOrbTexture()
{
	if (!activeCrimsonConfig.CrimsonHudAddons.redOrbCounter && RedOrbVanillaTexture && RedOrbVanillaTexture->IsValid()) {
		return RedOrbVanillaTexture;
	}
	return RedOrbTexture;
}

#pragma region Player Icons

// Screen area a world-space HUD element belongs to: the whole screen, or one splitscreen view.
struct WorldHudView {
	int viewer = -1; // splitscreen view index, -1 = whole screen
	float minX = 0.0f;
	float minY = 0.0f;
	float maxX = 0.0f;
	float maxY = 0.0f;
	float scale = 1.0f;

	float Width() const { return maxX - minX; }
	float Height() const { return maxY - minY; }
};

static WorldHudView MakeWorldHudView(int viewer) {
	WorldHudView view;
	view.maxX = g_uiSize.x;
	view.maxY = g_uiSize.y;
	if (viewer >= 0 && CrimsonSplitscreen::ViewRect(viewer, g_uiSize.x, g_uiSize.y, view.minX, view.minY, view.maxX, view.maxY)) {
		view.viewer = viewer;
		view.scale = CrimsonSplitscreen::ViewScale(viewer);
	}
	return view;
}

static void RenderOutOfViewIcon(PlayerActorData actorData, SimpleVec3& screen_pos, float screenMargin, const WorldHudView& view) {
	auto pool_4449 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC8FBD0);
	if (!pool_4449 || !pool_4449[147]) return;
	auto& cameraData = *reinterpret_cast<CameraData*>(pool_4449[147]);

	auto pool_12857 = *reinterpret_cast<byte8***>(appBaseAddr + 0xC90E28);
	if (!pool_12857 || !pool_12857[3]) return;
	auto& mainActorData = *reinterpret_cast<PlayerActorDataDante*>(pool_12857[3]);

	auto playerIndex = actorData.newPlayerIndex;

	// Everything below works in view-local coordinates and is offset by the view origin at the end.
	const float screenWidth = view.Width();
	const float screenHeight = view.Height();
	const float screenCenterX = screenWidth / 2.0f;
	const float screenCenterY = screenHeight / 2.0f;
	const size_t iconSlotBase = static_cast<size_t>((view.viewer >= 0) ? view.viewer : 0) * PLAYER_COUNT;

	ImVec2 iconPosition;

	glm::vec3 cameraPos = { cameraData.data[0].x, cameraData.data[0].y, cameraData.data[0].z };
	glm::vec3 playerPos = { actorData.position.x, actorData.position.y, actorData.position.z };

	// The distance shown is from the player the view belongs to, or from 1P without splitscreen.
	float distanceToViewer = crimsonPlayer[playerIndex].playerTo1PDistance;
	if (view.viewer >= 0) {
		const auto& viewerPos = g_plEntityPositions[view.viewer * 2];
		distanceToViewer = glm::distance(playerPos, glm::vec3(viewerPos.x, viewerPos.y, viewerPos.z));
	}

	// Calculate the camera's forward vector based on the main actor's (1P) position
	glm::vec3 mainActorPos = { mainActorData.position.x, mainActorData.position.y, mainActorData.position.z };
	SimpleVec3 cameraForwardVec = {
		mainActorPos.x - cameraPos.x,
		mainActorPos.y - cameraPos.y,
		mainActorPos.z - cameraPos.z
	};
	if (const uint8_t* camCopy = CrimsonSplitscreen::CameraCopy(view.viewer)) {
		// Each splitscreen view has its own camera.
		const float* eye = reinterpret_cast<const float*>(camCopy + 0x70);
		const float* lookAt = reinterpret_cast<const float*>(camCopy + 0x80);
		cameraPos = { eye[0], eye[1], eye[2] };
		cameraForwardVec = { lookAt[0] - eye[0], lookAt[1] - eye[1], lookAt[2] - eye[2] };
	}

	// Normalize the camera forward vector
	float magnitude = sqrt(cameraForwardVec.x * cameraForwardVec.x +
		cameraForwardVec.y * cameraForwardVec.y +
		cameraForwardVec.z * cameraForwardVec.z);
	cameraForwardVec.x /= magnitude;
	cameraForwardVec.y /= magnitude;
	cameraForwardVec.z /= magnitude;

	// Calculate and normalize the vector from the camera to the player
	SimpleVec3 cameraToPlayerVec = {
		playerPos.x - cameraPos.x,
		playerPos.y - cameraPos.y,
		playerPos.z - cameraPos.z
	};
	float magnitudeCameraToPlayer = sqrt(cameraToPlayerVec.x * cameraToPlayerVec.x +
		cameraToPlayerVec.y * cameraToPlayerVec.y +
		cameraToPlayerVec.z * cameraToPlayerVec.z);
	cameraToPlayerVec.x /= magnitudeCameraToPlayer;
	cameraToPlayerVec.y /= magnitudeCameraToPlayer;
	cameraToPlayerVec.z /= magnitudeCameraToPlayer;

	// Determine if the player is behind the camera
	float dotProduct = cameraToPlayerVec.x * cameraForwardVec.x +
		cameraToPlayerVec.y * cameraForwardVec.y +
		cameraToPlayerVec.z * cameraForwardVec.z;

	bool isBehindCamera = dotProduct < 0.0f;

	if (isBehindCamera) {
		float deltaX = -cameraToPlayerVec.x;
		float deltaY = -cameraToPlayerVec.y;

		// Introduce bias towards the bottom of the screen
		deltaY += screenHeight * 0.003f;

		// Determine the screen edge closest to the player's position
		float absDeltaX = fabs(deltaX);
		float absDeltaY = fabs(deltaY);

		if (absDeltaX > absDeltaY) {
			// Player is more to the left or right
			if (deltaX > 0) {
				// Right side of the screen
				iconPosition = ImVec2(screenWidth - screenMargin, screenCenterY + deltaY / absDeltaX * (screenHeight / 2.0f - screenMargin));
			}
			else {
				// Left side of the screen
				iconPosition = ImVec2(screenMargin, screenCenterY + deltaY / absDeltaX * (screenHeight / 2.0f - screenMargin));
			}
		}
		else {
			// Player is more to the top or bottom
			if (deltaY > 0) {
				// Bottom side of the screen
				iconPosition = ImVec2(screenCenterX + deltaX / absDeltaY * (screenWidth / 2.0f - screenMargin), screenHeight - screenMargin);
			}
			else {
				// Top side of the screen
				iconPosition = ImVec2(screenCenterX + deltaX / absDeltaY * (screenWidth / 2.0f - screenMargin), screenMargin);
			}
		}
	}
	else {
		// Apply a magnetic effect to pull the icon toward the edges of the screen
		float deltaX = screen_pos.x - view.minX - screenCenterX;
		float deltaY = screen_pos.y - view.minY - screenCenterY;
		float edgePullFactor = 0.7f;

		if (fabs(deltaX) > fabs(deltaY)) {
			// More horizontal movement
			iconPosition.x = screenCenterX + edgePullFactor * deltaX;
			iconPosition.y = screenCenterY + edgePullFactor * deltaY * (screenHeight / screenWidth);
		}
		else {
			// More vertical movement
			iconPosition.x = screenCenterX + edgePullFactor * deltaX * (screenWidth / screenHeight);
			iconPosition.y = screenCenterY + edgePullFactor * deltaY;
		}

		// Clamp icon position to screen edges
		iconPosition.x = CrimsonUtil::sexy_clamp(iconPosition.x, screenMargin, screenWidth - screenMargin);
		iconPosition.y = CrimsonUtil::sexy_clamp(iconPosition.y, screenMargin, screenHeight - screenMargin);
	}

	// Scale factor based on 1080p for responsiveness
	float baseResX = 1920.0f;
	float baseResY = 1080.0f;
	float scaleFactorX = g_uiSize.x * view.scale / baseResX;
	float scaleFactorY = g_uiSize.y * view.scale / baseResY;

	ImVec2 buttonSize(80.0f * scaleFactorX, 80.0f * scaleFactorY);

	// Clamp the Icon Position again to ensure Button doesn't go out of screen bounds:
	iconPosition.x = CrimsonUtil::sexy_clamp(iconPosition.x, screenMargin, screenWidth - screenMargin - buttonSize.x + 30.0f);
	iconPosition.y = CrimsonUtil::sexy_clamp(iconPosition.y, screenMargin, screenHeight - screenMargin - buttonSize.y + 30.0f);

	auto IsOverlapping = [&](ImVec2 pos1, ImVec2 pos2, ImVec2 size) {
		return !(pos1.x + size.x <= pos2.x || pos1.x >= pos2.x + size.x ||
			pos1.y + size.y <= pos2.y || pos1.y >= pos2.y + size.y);
		};

	// Check for overlap between icons and reposition if necessary
	for (int i = 0; i < PLAYER_COUNT; ++i) {
		if (i == playerIndex) continue;

		const auto& previousPos = crimsonHud.playerOutViewIconPositions[iconSlotBase + i];
		if (IsOverlapping(iconPosition, previousPos, buttonSize)) {

			// Check if both icons are near the top or bottom
			if (iconPosition.y <= screenMargin || iconPosition.y >= screenHeight - screenMargin - buttonSize.y) {
				// Both icons are on top or bottom, move one to the side
				iconPosition.x += buttonSize.x + 5.0f;
				if (iconPosition.x + buttonSize.x > screenWidth - screenMargin) {
					// Wrap around if out of bounds horizontally
					iconPosition.x = screenMargin;
				}
			}
			// Check if both icons are near the left or right
			else if (iconPosition.x <= screenMargin || iconPosition.x >= screenWidth - screenMargin - buttonSize.x) {
				// Both icons are on left or right, move one up or down
				iconPosition.y += buttonSize.y + 5.0f;
				if (iconPosition.y + buttonSize.y > screenHeight - screenMargin) {
					// Wrap around if out of bounds vertically
					iconPosition.y = screenMargin;
				}
			}
		}
	}

	crimsonHud.playerOutViewIconPositions[iconSlotBase + playerIndex] = iconPosition;

	// Render the icon at the adjusted position with label and distance
	ImGuiWindowFlags windowFlags =
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysAutoResize |
		ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	ImGui::SetNextWindowPos(ImVec2(view.minX + iconPosition.x, view.minY + iconPosition.y));
	const std::string iconWindowName = "out of view icon " + std::to_string(view.viewer) + "_" + std::to_string(playerIndex);
	ImGui::Begin(iconWindowName.c_str(), nullptr, windowFlags);
	if (view.viewer >= 0) {
		ImGui::PushClipRect(ImVec2(view.minX, view.minY), ImVec2(view.maxX, view.maxY), true);
	}

	ImGui::InvisibleButton("##button", buttonSize);

	// Draw the button manually
	ImDrawList* drawList = ImGui::GetWindowDrawList();
	ImVec2 buttonPos = ImGui::GetItemRectMin();
	ImVec4 playerColor = ConvertColorFromUint8ToVec4(activeCrimsonConfig.PlayerProperties.playerColor[playerIndex]);
	CrimsonMultiplayerBars::DrawPlayerIcon(drawList, ImVec2(buttonPos.x + buttonSize.x * 0.5f, buttonPos.y + buttonSize.y * 0.5f),
		(std::min)(buttonSize.x, buttonSize.y), playerIndex, 1.0f);

	// Calculate luminance (perceived brightness)
	float luminance = 0.299f * playerColor.x + 0.587f * playerColor.y + 0.114f * playerColor.z;
	// Choose text color based on luminance
	ImVec4 textColor = (luminance > 0.4f) ? ImVec4(0.1f, 0.1f, 0.1f, 1.0f) : ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

	float minFontSize = 10.0f; // Font cannot go below 10 or else ImGui asserts will come in.
	float fontSizeDistance = (std::max)(17.0f * scaleFactorY, minFontSize);

	// Draw the distance text centered inside the button
	ImGui::PushFont(UI::g_ImGuiFont_RussoOne[fontSizeDistance]);
	ImGui::PushStyleColor(ImGuiCol_Text, textColor);
	std::string distanceText = std::to_string(static_cast<int>(distanceToViewer));
	ImVec2 distanceTextSize = ImGui::CalcTextSize(distanceText.c_str());
	ImVec2 distanceTextPos = ImVec2(
		buttonPos.x + (buttonSize.x - distanceTextSize.x) * 0.5f,
		buttonPos.y + 5.0f * scaleFactorY
	);
	drawList->AddText(distanceTextPos, ImGui::GetColorU32(ImGuiCol_Text), distanceText.c_str());
	ImGui::PopStyleColor();
	ImGui::PopFont();

	// Calculate positions and sizes for progress bars
	ImVec2 progressBarSize = ImVec2(buttonSize.x, 7.0f * scaleFactorY);
	float progressBarPadding = 1.0f * scaleFactorY;  // Space between progress bars

	ImVec4 hitColor = CrimsonUtil::HexToImVec4(0x43fe65FF);
	ImVec4 magicColor = CrimsonUtil::HexToImVec4(0xde1c4cFF);
	ImVec4 magicColorVergil = { 0.06f, 0.74f, 0.81f, 1.0f };
	const auto reviveProgress = CrimsonRevive::GetDisplayedProgress(static_cast<uint8>(playerIndex));

	// HP Bar
	ImGui::SetCursorScreenPos(ImVec2(buttonPos.x, buttonPos.y + (buttonSize.y * 0.75f)));
	const float hitFraction = reviveProgress
		? CrimsonUtil::sexy_clamp(*reviveProgress, 0.0f, 1.0f)
		: actorData.hitPoints / actorData.maxHitPoints;
	if (reviveProgress) {
		hitColor = ImVec4(0.231f, 0.612f, 1.0f, 1.0f);
	}
	ImGui::PushStyleColor(ImGuiCol_PlotHistogram, *reinterpret_cast<ImVec4*>(&hitColor));
	ImGui::ProgressBar(hitFraction, progressBarSize, "");
	ImGui::PopStyleColor();

	// DT Bar
	ImGui::SetCursorScreenPos(ImVec2(buttonPos.x, buttonPos.y + (buttonSize.y * 0.75f) + progressBarSize.y + progressBarPadding));
	auto& magicColorChosen = actorData.character != CHARACTER::VERGIL ? magicColor : magicColorVergil;
	ImGui::PushStyleColor(ImGuiCol_PlotHistogram, magicColorChosen);
	ImGui::ProgressBar(actorData.magicPoints / actorData.maxMagicPoints, progressBarSize, "");
	ImGui::PopStyleColor();

	if (view.viewer >= 0) {
		ImGui::PopClipRect();
	}
	ImGui::End();
}

static void RenderWorldSpacePlayerIcon(const PlayerActorData& actorData, const char* baseLabel, int viewer) {
	auto playerIndex = actorData.newPlayerIndex;

	const WorldHudView view = MakeWorldHudView(viewer);
	const float scaleFactorY = CrimsonGUI::scaleFactorY * view.scale;
	// Each splitscreen view draws its own copy of the bar, projected with that view's camera.
	const std::string labelStorage = (view.viewer >= 0) ? (std::string(baseLabel) + "##view" + std::to_string(view.viewer)) : std::string(baseLabel);
	const char* label = labelStorage.c_str();

	auto distanceClamped = crimsonPlayer[playerIndex].cameraPlayerDistanceClamped;
	float cameraPlayerDistance = crimsonPlayer[playerIndex].cameraPlayerDistance;
	SimpleVec3 playerScreenPosition = crimsonPlayer[playerIndex].playerScreenPosition;
	if (view.viewer >= 0) {
		playerScreenPosition = debug_draw_world_to_screen_for_player(reinterpret_cast<const float*>(&actorData.position), 1.0f, view.viewer);
		float eye[3];
		if (CrimsonSplitscreen::CameraEye(view.viewer, eye)) {
			const glm::vec3 eyePos(eye[0], eye[1], eye[2]);
			cameraPlayerDistance = glm::distance(glm::vec3(actorData.position.x, actorData.position.y, actorData.position.z), eyePos);
			distanceClamped = static_cast<decltype(distanceClamped)>(glm::clamp(static_cast<int>(cameraPlayerDistance) / 20, 0, 255));
		}
	}

	// Coordinates below are in screen space; the view bounds are the whole screen without splitscreen.
	const float screenMargin = 50.0f * view.scale;

	// If player is outside view: Handle Out of View Icons and stop rendering WorldSpace Bars
	if (playerScreenPosition.x < view.minX + screenMargin || playerScreenPosition.x > view.maxX - screenMargin ||
		playerScreenPosition.y < view.minY + screenMargin || playerScreenPosition.y > view.maxY - screenMargin) {

		if (activeCrimsonConfig.MultiplayerBarsWorldSpace.showOutOfViewIcons) {
			RenderOutOfViewIcon(actorData, playerScreenPosition, screenMargin, view);
		}

		return;
	}

	ImVec2 groupAnchorOffset;
	const ImVec2 groupSize = CrimsonMultiplayerBars::MeasureGroup(playerIndex, scaleFactorY, distanceClamped, groupAnchorOffset);
	ImGui::SetNextWindowPos(ImVec2(playerScreenPosition.x - groupAnchorOffset.x, playerScreenPosition.y - groupAnchorOffset.y));

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(0, 0));

	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));

	ImGuiWindowFlags windowFlags =
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize |
		ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoMouseInputs;

	const bool windowOpen = ImGui::Begin(label, &activeCrimsonConfig.MultiplayerBarsWorldSpace.show, windowFlags);
	if (view.viewer >= 0) {
		ImGui::PushClipRect(ImVec2(view.minX, view.minY), ImVec2(view.maxX, view.maxY), true);
	}
	if (windowOpen) {
		ImGui::Dummy(groupSize);
		CrimsonMultiplayerBars::DrawWorldSpaceBar(ImGui::GetWindowDrawList(), actorData, ImVec2(playerScreenPosition.x, playerScreenPosition.y), scaleFactorY, distanceClamped, cameraPlayerDistance);
	}

	if (view.viewer >= 0) {
		ImGui::PopClipRect();
	}
	ImGui::End();
	ImGui::PopStyleColor();
	ImGui::PopStyleVar(4);
}

// Splitscreen: every view gets its own copy of the player's bar and out-of-view icon.
void WorldSpacePlayerIcons(const PlayerActorData& actorData, const char* label) {
	CrimsonMultiplayerBars::UpdateWorldSpaceBarHealth(actorData);
	const int views = CrimsonSplitscreen::ViewCount();
	if (views < 2) {
		RenderWorldSpacePlayerIcon(actorData, label, -1);
		return;
	}
	for (int viewer = 0; viewer < views; ++viewer) {
		RenderWorldSpacePlayerIcon(actorData, label, viewer);
	}
}

// World-space revive arrows, one per splitscreen view. Prompt text shows on every revivable corpse except the
// downed player's own split view, until a hit revive succeeds; Gold Orbs don't count.
void RenderRevivePrompts() {
	if (!InGame() || InCutscene() || InCredits() || g_inGameCutscene || g_inCredits || !CrimsonGameplay::IsMultiplayerDeathRules()) {
		return;
	}

	const bool showPromptText = CrimsonRevive::ShouldShowPromptText();
	const int viewCount = CrimsonSplitscreen::ViewCount();
	const bool split = viewCount >= 2;
	const int firstViewer = split ? 0 : -1;
	const int endViewer = split ? viewCount : 0;

	const float time = static_cast<float>(ImGui::GetTime());
	const float wave = std::sin(time * (2.0f * 3.14159265358979323846f / 1.6f));

	ImDrawList* drawList = ImGui::GetForegroundDrawList();
	if (!drawList) {
		return;
	}

	for (int viewer = firstViewer; viewer < endViewer; ++viewer) {
		const WorldHudView view = MakeWorldHudView(viewer);
		if (viewer >= 0 && (view.viewer != viewer || !CrimsonSplitscreen::CameraCopy(viewer))) {
			continue;
		}

		const float scale = CrimsonGUI::scaleFactorY * view.scale;
		if (!(scale > 0.0f)) {
			continue;
		}

		drawList->PushClipRect(ImVec2(view.minX, view.minY), ImVec2(view.maxX, view.maxY), true);
		for (uint8 playerIndex = 0; playerIndex < PLAYER_COUNT; ++playerIndex) {
			PlayerActorData* actor = CrimsonRevive::GetActiveMainActor(playerIndex);
			if (!actor || !CrimsonRevive::IsTarget(actor)) {
				continue;
			}

			const float worldPos[3] = { actor->position.x, actor->position.y + 115.0f, actor->position.z };
			const SimpleVec3 screen = viewer >= 0
				? debug_draw_world_to_screen_for_player(worldPos, 1.0f, viewer)
				: debug_draw_world_to_screen(worldPos, 1.0f);
			if (!(screen.z > 0.0f)) {
				continue;
			}

			const float brightness = 0.88f + 0.12f * wave;
			const ImU32 arrowTint = IM_COL32(
				static_cast<int>(brightness * 255.0f + 0.5f),
				static_cast<int>(brightness * 255.0f + 0.5f),
				static_cast<int>(brightness * 255.0f + 0.5f),
				255);
			const float arrowWidth = 40.0f * scale;
			const bool arrowReady = s_hitToReviveTexture && s_hitToReviveTexture->IsValid();
			const float arrowAspect = arrowReady
				? static_cast<float>(s_hitToReviveTexture->GetHeight()) / static_cast<float>(s_hitToReviveTexture->GetWidth())
				: 0.75f;
			const float arrowHeight = arrowWidth * arrowAspect;
			const float arrowTipY = screen.y + wave * 4.0f * scale;
			const float arrowTop = arrowTipY - arrowHeight;

			if (arrowReady) {
				drawList->AddImage(s_hitToReviveTexture->GetTexture(),
					ImVec2(screen.x - arrowWidth * 0.5f, arrowTop),
					ImVec2(screen.x + arrowWidth * 0.5f, arrowTipY),
					ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), arrowTint);
			}

			ImFont* font = UI::g_ImGuiFont_Benguiat256;
			if (font && viewer != playerIndex && showPromptText) {
				constexpr const char* kPrompt = "HIT TO REVIVE";
				const float fontSize = 21.0f * scale;
				const ImVec2 textSize = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, kPrompt);
				const ImVec2 textPos(screen.x - textSize.x * 0.5f, arrowTop - 4.0f * scale - textSize.y);
				DrawShadowedHudText(drawList, font, fontSize, textPos, kPrompt, scale);
			}
		}
		drawList->PopClipRect();
	}
}

#pragma endregion



void InitTextures(ID3D11Device* pd3dDevice) {
	g_hudDevice = pd3dDevice;

	InitRedOrbTexture(pd3dDevice);
	InitStyleRankTextures(pd3dDevice);
	InitLockOnTexture(pd3dDevice);
	InitStyleGlassTextures(pd3dDevice);
	InitMirageGaugeTextures(pd3dDevice);
	InitGradientTextures(pd3dDevice);
	s_hitToReviveTexture = new Texture2DD3D11(kHitToRevivePng, kHitToRevivePngSize, pd3dDevice);
	if (!s_hitToReviveTexture->IsValid()) {
		Log("CrimsonHUD: revive marker texture failed to load: %s", s_hitToReviveTexture->GetLastError().c_str());
	}
	CrimsonMultiplayerBars::InitTextures(pd3dDevice);
}

#pragma region Crimson HUD 2.0

// HP and DT values a Crimson HUD 2.0 last applied, shared by Dante's and Vergil's.
struct CrimsonHUD2Bars {
	size_t lastHPLevel = 0;
	size_t lastDTLevel = SIZE_MAX;
	float lastDTFill = -1.0f;
	float lastHitPoints = -1.0f;
	HUD2DamageTrail::State damageTrail;
	HUD2HealthLint::Fade hpLint;
	// Room transitions re-create the player actor and HP settles to the carried-over value afterwards, which isn't damage.
	byte8* lastActorAddr = nullptr;
};

// One HUD per player (player 1's is also the single view's), each with the values it last applied.
struct DanteHUD2Instance : CrimsonHUD2Bars {
	std::unique_ptr<HUD::Dante::DanteHUD2> hud;
	int lastAppliedStyle = -1;
	uint32 lastStyleLevel = UINT32_MAX;
	float lastStyleExpFill = -1.0f;
	size_t lastRoyalguardLevel = 0;
	float lastRoyalguardFill = -1.0f;
};
static DanteHUD2Instance s_DanteHUD2[PLAYER_COUNT];

static DanteHUD2Instance& DanteHUD2InstanceFor(int view) {
	return s_DanteHUD2[view < 0 ? 0 : view];
}

struct VergilHUD2Instance : CrimsonHUD2Bars {
	std::unique_ptr<HUD::Vergil::VergilHUD2> hud;
};
static VergilHUD2Instance s_VergilHUD2[PLAYER_COUNT];

static VergilHUD2Instance& VergilHUD2InstanceFor(int view) {
	return s_VergilHUD2[view < 0 ? 0 : view];
}

// Per-group scale around the group's anchor sprite, then an offset in sprite space.
struct DanteHUD2Group {
	float scale;
	float offsetX;
	float offsetY;
};
static constexpr const char* DANTE_HUD2_GROUP_NAMES[(size_t)HUD::Dante::Group_t::SIZE] = {
	"HP bars", "DT bars", "EXP bar + Style name", "Style compass + Royal Gauge",
};

// Crimson HUD 1.0's style name and the player name, drawn as part of the HUD: top-left offset from the HUD's x / y and
// size, both multiplied by the HUD scale.
struct DanteHUD2Addon {
	float x;
	float y;
	float scale;
};

// Screen placement of the HUD texture: x / y in pixels and scale at 1080p, both follow the screen height.
struct DanteHUD2Layout {
	float x;
	float y;
	float scale;
	// Render target size multiplier, grows around the center without changing the sprites' on-screen size.
	float bounds;
	// Indexed by HUD::Dante::Group_t.
	DanteHUD2Group groups[(size_t)HUD::Dante::Group_t::SIZE];
	DanteHUD2Addon styleName;
	DanteHUD2Addon playerName;
};
// One per Interface option "HUD Scale".
constexpr DanteHUD2Layout DANTE_HUD2_LAYOUT = { 42.5f, 12.0f, 1.045f, 3.000f,
	{ { 0.940f, 0.0000f, 0.0000f }, { 1.055f, 0.0000f, 0.0000f }, { 1.100f, 0.0430f, 0.0000f }, { 1.020f, -0.0370f, 0.0000f } },
	{ 81.8681f, -18.1319f, 0.8571f }, { 560.0000f, 19.0000f, 0.9570f } };
constexpr DanteHUD2Layout DANTE_HUD2_LAYOUT_SMALLER = { 42.5f, 12.0f, 0.910f, 3.000f,
	{ { 0.940f, 0.0000f, 0.0000f }, { 1.055f, 0.0000f, 0.0000f }, { 1.100f, 0.0430f, 0.0000f }, { 1.020f, -0.0370f, 0.0000f } },
	{ 81.8681f, -18.1319f, 0.8571f }, { 560.0000f, 19.0000f, 0.9570f } };
static DanteHUD2Layout s_DanteHUD2LayoutDefault = DANTE_HUD2_LAYOUT;
static DanteHUD2Layout s_DanteHUD2LayoutSmaller = DANTE_HUD2_LAYOUT_SMALLER;

// Multiplayer, one per layout. Splitscreen: x / y from the top-left corner of each player's view. Shared camera: x / y
// from the screen corner of the player's seat, the corner its cockpit moves to.
enum DanteHUD2SplitLayout { DANTE_HUD2_SPLIT_HALVES, DANTE_HUD2_SPLIT_QUADS, DANTE_HUD2_SPLIT_SHARED, DANTE_HUD2_SPLIT_COUNT };
constexpr DanteHUD2Layout DANTE_HUD2_LAYOUT_HALVES = { 30.0f, 10.0f, 0.750f, 3.000f,
	{ { 0.940f, 0.0000f, 0.0000f }, { 1.055f, 0.0000f, 0.0000f }, { 1.100f, 0.0430f, 0.0000f }, { 1.020f, -0.0370f, 0.0000f } },
	{ 81.8681f, -18.1319f, 0.8571f }, { 560.0000f, 20.5000f, 0.9570f } };
constexpr DanteHUD2Layout DANTE_HUD2_LAYOUT_QUADS = { 20.0f, 6.0f, 0.500f, 3.000f,
	{ { 0.940f, 0.0000f, 0.0000f }, { 1.055f, 0.0000f, 0.0000f }, { 1.100f, 0.0430f, 0.0000f }, { 1.020f, -0.0370f, 0.0000f } },
	{ 81.8681f, -18.1319f, 0.8571f }, { 560.0000f, 19.0000f, 1.0420f } };
constexpr DanteHUD2Layout DANTE_HUD2_LAYOUT_SHARED = { 267.5f, 35.0f, 0.650f, 3.000f,
	{ { 0.940f, 0.0000f, 0.0000f }, { 1.055f, 0.0000f, 0.0000f }, { 1.100f, 0.0430f, 0.0000f }, { 1.020f, -0.0370f, 0.0000f } },
	{ 81.8681f, -18.1319f, 0.8571f }, { 560.0000f, 20.0000f, 0.9570f } };
static constexpr const DanteHUD2Layout* DANTE_HUD2_SPLIT_DEFAULTS[DANTE_HUD2_SPLIT_COUNT] = {
	&DANTE_HUD2_LAYOUT_HALVES, &DANTE_HUD2_LAYOUT_QUADS, &DANTE_HUD2_LAYOUT_SHARED,
};
static constexpr const char* DANTE_HUD2_SPLIT_CODE_NAMES[DANTE_HUD2_SPLIT_COUNT] = {
	"DANTE_HUD2_LAYOUT_HALVES", "DANTE_HUD2_LAYOUT_QUADS", "DANTE_HUD2_LAYOUT_SHARED",
};
static DanteHUD2Layout s_DanteHUD2SplitLayouts[DANTE_HUD2_SPLIT_COUNT] = {
	DANTE_HUD2_LAYOUT_HALVES, DANTE_HUD2_LAYOUT_QUADS, DANTE_HUD2_LAYOUT_SHARED,
};

// Vergil's groups, used in every layout in place of Dante's. His EXP bar group has no style name.
constexpr DanteHUD2Group VERGIL_HUD2_GROUPS[(size_t)HUD::Dante::Group_t::SIZE] = {
	{ 0.940f, 0.0000f, 0.0000f }, { 1.055f, 0.0000f, 0.0000f }, { 1.100f, 0.0430f, 0.0000f }, { 1.325f, -0.0370f, 0.0000f } };
static DanteHUD2Group s_VergilHUD2Groups[(size_t)HUD::Dante::Group_t::SIZE] = {
	VERGIL_HUD2_GROUPS[0], VERGIL_HUD2_GROUPS[1], VERGIL_HUD2_GROUPS[2], VERGIL_HUD2_GROUPS[3],
};
static constexpr const char* VERGIL_HUD2_GROUP_NAMES[(size_t)HUD::Dante::Group_t::SIZE] = {
	"HP bars", "DT bars", "EXP bar", "Compass + Mirage gauge",
};

// Render target size, keeps the 1500x430 ratio the sprite layout relies on.
static constexpr float kDanteHUD2Width = 1500.0f / 2.0f;
static constexpr float kDanteHUD2Height = 430.0f / 2.0f;

static bool DanteHUD2Smaller() {
	return activeCrimsonConfig.HudOptions.hudScale == HUDSCALE::SMALLER;
}

static DanteHUD2Layout& DanteHUD2ActiveLayout() {
	return DanteHUD2Smaller() ? s_DanteHUD2LayoutSmaller : s_DanteHUD2LayoutDefault;
}

static int DanteHUD2SplitLayoutInUse() {
	const int views = CrimsonSplitscreen::ViewCount();
	if (views < 2) {
		return DANTE_HUD2_SPLIT_SHARED;
	}
	return (views > 2) ? DANTE_HUD2_SPLIT_QUADS : DANTE_HUD2_SPLIT_HALVES;
}

static DanteHUD2Layout& DanteHUD2LayoutFor(int view) {
	return (view < 0) ? DanteHUD2ActiveLayout() : s_DanteHUD2SplitLayouts[DanteHUD2SplitLayoutInUse()];
}

// Where a view's HUD is placed and clipped: that player's splitscreen view, or the whole screen.
static void DanteHUD2ViewArea(int view, ImVec2& min, ImVec2& max) {
	const ImVec2 display = ImGui::GetIO().DisplaySize;
	min = ImVec2(0.0f, 0.0f);
	max = display;
	if (view >= 0) {
		CrimsonSplitscreen::ViewRect(view, display.x, display.y, min.x, min.y, max.x, max.y);
	}
}

// Top-left of the HUD's unscaled-bounds box on screen. Shared camera seats go to their cockpit's corner
// (SeatPlacement: odd seats right, seats 2-3 bottom), x / y then measure from that corner.
static ImVec2 DanteHUD2Origin(int view, const DanteHUD2Layout& layout) {
	ImVec2 areaMin, areaMax;
	DanteHUD2ViewArea(view, areaMin, areaMax);
	if (CrimsonSplitscreen::ViewCount() < 2) {
		const float inset = HUD_EdgeInset(ImGui::GetIO().DisplaySize.x, ImGui::GetIO().DisplaySize.y);
		areaMin.x += inset;
		areaMax.x -= inset;
	}
	const float screenScale = ImGui::GetIO().DisplaySize.y / 1080.0f;
	ImVec2 origin(areaMin.x + layout.x * screenScale, areaMin.y + layout.y * screenScale);
	if (view >= 0 && CrimsonSplitscreen::ViewCount() < 2) {
		if (view & 1) {
			origin.x = areaMax.x - (layout.x + kDanteHUD2Width * layout.scale) * screenScale;
		}
		if (view & 2) {
			origin.y = areaMax.y - (layout.y + kDanteHUD2Height * layout.scale) * screenScale;
		}
	}
	return origin;
}

static bool s_DanteHUD2FreezeValues = false;
static float s_DanteHUD2InactiveStyleLetterBrightness = HUD::Dante::DanteHUD2::kDefaultInactiveStyleLetterBrightness;
static bool s_DanteHUD2CompassNoStyleSwitch = true;
static bool s_DanteHUD2UnselectedDarkslayerSlash = false;
static bool s_DanteHUD2ClassicStyleLetters = false;
static bool s_DanteHUD2ClassicDarkslayerLetter = false;
static glm::vec2 s_DanteHUD2StyleLetterOffset = HUD::Dante::DanteHUD2::kDefaultStyleLetterOffset;
static bool s_DanteHUD2ForceVisible = false;
static bool s_DanteHUD2ShowBounds = false;

static HUD::Dante::Style_t MapGameStyleToHUD(int style) {
	switch (style) {
	case STYLE::SWORDMASTER:  return HUD::Dante::Style_t::Swordmaster;
	case STYLE::GUNSLINGER:   return HUD::Dante::Style_t::Gunslinger;
	case STYLE::TRICKSTER:    return HUD::Dante::Style_t::Trickster;
	case STYLE::ROYALGUARD:   return HUD::Dante::Style_t::Royalguard;
	case STYLE::QUICKSILVER:  return HUD::Dante::Style_t::Quicksilver;
	case STYLE::DOPPELGANGER: return HUD::Dante::Style_t::Doppleganger;
	case STYLE_DISPLAY::DANTE_DARKSLAYER: return HUD::Dante::Style_t::Darkslayer;
	default:                  return HUD::Dante::Style_t::Trickster;
	}
}

// Same style color the style switch flux uses.
static glm::vec4 DanteHUD2StyleColor(int style) {
	int colorIndex = style;
	switch (style) {
	case STYLE::SWORDMASTER: colorIndex = 1; break;
	case STYLE::GUNSLINGER:  colorIndex = 2; break;
	case STYLE::TRICKSTER:   colorIndex = 0; break;
	}
	if (colorIndex < 0 || colorIndex >= STYLE_DISPLAY::MAX) {
		colorIndex = 0;
	}
	const auto& color = activeCrimsonConfig.StyleSwitchFX.Flux.fluxColor[colorIndex];
	return glm::vec4(color[0], color[1], color[2], color[3]) / 255.0f;
}

// 1000 max HP per level, up to 20000 (level 20).
static size_t MapMaxHPToHPLevel(float maxHitPoints) {
	const float level = (std::max)(0.0f, maxHitPoints / 1000.0f + 0.5f);
	return (std::max)((size_t)1, (std::min)((size_t)20, (size_t)level));
}

// 3000 max DT is level 1, +1000 per level up to 10000 (level 8). Level 0 removes the DT bar (not unlocked yet).
static size_t MapMaxMagicToDTLevel(float maxMagicPoints) {
	if (maxMagicPoints < 3000.0f) {
		return 0;
	}
	const float level = (std::max)(0.0f, (maxMagicPoints - 3000.0f) / 1000.0f + 0.5f);
	return (std::max)((size_t)1, (std::min)((size_t)8, (size_t)level + (size_t)1));
}

static void DanteHUD2UpdateFromActor(DanteHUD2Instance& instance, int view, byte8* actorAddr);
static void VergilHUD2UpdateFromActor(VergilHUD2Instance& instance, int view, byte8* actorAddr);

// The HUD 2.0 target holds premultiplied color (sprites and Effekseer blend into a target cleared to 0), so ImGui's
// straight SrcAlpha blend would apply alpha twice and make the HUD effects look see-through.
static void HUD2PremultipliedBlendCallback(const ImDrawList*, const ImDrawCmd*) {
	static ID3D11BlendState* s_pBlendState = nullptr;
	if (!s_pBlendState) {
		if (!D3D11::device) {
			return;
		}
		D3D11_BLEND_DESC desc = {};
		desc.RenderTarget[0].BlendEnable = TRUE;
		desc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
		desc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
		desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
		desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
		desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
		desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
		desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
		if (FAILED(D3D11::device->CreateBlendState(&desc, &s_pBlendState))) {
			s_pBlendState = nullptr;
			return;
		}
	}
	const float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	D3D11::deviceContext->OMSetBlendState(s_pBlendState, blendFactor, 0xffffffff);
}

// Draws a view's Crimson HUD 2.0 into its render target and puts it on screen, the same for both characters.
template <typename HUDType>
static void CrimsonHUD2Present(int view, HUDType& hud, const DanteHUD2Group* groups = nullptr) {
	// Fades with the cockpit's top-left group, the part of CUIDCockpit00 this stands in for.
	const float alpha = s_DanteHUD2ForceVisible ? 1.0f : HudViewTopLeftAlpha(view);
	if (alpha <= 0.0f) {
		return;
	}
	// Hide Main HUD keeps only the compass, like Crimson HUD 1.0's Styles Display.
	const bool hideMain = activeCrimsonConfig.HudOptions.hideMainHUD && !s_DanteHUD2ForceVisible;
	const bool showCompass = activeCrimsonConfig.CrimsonHudAddons.stylesDisplay != STYLESDISPLAY::OFF || s_DanteHUD2ForceVisible;
	if (hideMain && !showCompass) {
		return;
	}
	const DanteHUD2Layout& layout = DanteHUD2LayoutFor(view);
	hud.SetBoundsScale(layout.bounds);
	for (size_t g = 0; g < (size_t)HUD::Dante::Group_t::SIZE; g++) {
		const DanteHUD2Group& group = groups ? groups[g] : layout.groups[g];
		const auto groupId = (HUD::Dante::Group_t)g;
		hud.SetGroupTransform(groupId, group.scale, { group.offsetX, group.offsetY });
		hud.SetGroupVisible(groupId, groupId == HUD::Dante::Group_t::CompassRoyalguard ? showCompass : !hideMain);
	}
	hud.OnDraw();

	ImVec2 areaMin, areaMax;
	DanteHUD2ViewArea(view, areaMin, areaMax);
	const float screenScale = ImGui::GetIO().DisplaySize.y / 1080.0f;
	const float sizeScale = layout.scale * screenScale;
	const float boundsScale = hud.GetBoundsScale();
	const ImVec2 baseSize((float)hud.GetWidth() * sizeScale, (float)hud.GetHeight() * sizeScale);
	// The origin stays the top-left of the unscaled bounds, bigger bounds grow out from its center.
	const ImVec2 origin = DanteHUD2Origin(view, layout);
	const ImVec2 pos(origin.x - baseSize.x * (boundsScale - 1.0f) * 0.5f, origin.y - baseSize.y * (boundsScale - 1.0f) * 0.5f);
	const ImVec2 end(pos.x + baseSize.x * boundsScale, pos.y + baseSize.y * boundsScale);
	auto* drawList = ImGui::GetBackgroundDrawList();
	drawList->PushClipRect(areaMin, areaMax, true);
	drawList->AddCallback(HUD2PremultipliedBlendCallback, nullptr);
	// Premultiplied, so the fade scales color too.
	const int fade = (int)(alpha * 255.0f);
	drawList->AddImage((ImTextureID)hud.GetSRV(), pos, end, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
		IM_COL32(fade, fade, fade, fade));
	drawList->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
	drawList->PopClipRect();
	if (s_DanteHUD2ShowBounds) {
		ImGui::GetForegroundDrawList()->AddRect(pos, end, IM_COL32(255, 0, 255, 200));
	}
}

// HUD 2.0 builds its sprite batch and loads its effects here, so the boot preload and the first stage frame share it.
static void CreateDanteHUD2(DanteHUD2Instance& instance, ID3D11Device* pD3D11Device, ID3D11DeviceContext* pD3D11DeviceContext) {
	instance.hud = std::make_unique<HUD::Dante::DanteHUD2>(pD3D11Device, pD3D11DeviceContext,
		(UINT)kDanteHUD2Width, (UINT)kDanteHUD2Height);
	instance.hud->SetHUDTheme(HUD::Dante::Theme_t::Colored);
	instance.hud->SetStyleInitialsVisible(HUD::Dante::Style_t::Darkslayer, CrimsonDarkslayer::IsEnabled());
	instance.hud->SetActiveStyleLevel(3);
	instance.hud->SetRGGaugeLevel(3);
	instance.hud->SetActiveStyleExpFillAmount(1.0f);
}

static void CreateVergilHUD2(VergilHUD2Instance& instance, ID3D11Device* pD3D11Device, ID3D11DeviceContext* pD3D11DeviceContext) {
	instance.hud = std::make_unique<HUD::Vergil::VergilHUD2>(pD3D11Device, pD3D11DeviceContext,
		(UINT)kDanteHUD2Width, (UINT)kDanteHUD2Height);
}

static void DanteHUD2RenderView(int view) {
	DanteHUD2Instance& instance = DanteHUD2InstanceFor(view);
	auto* actor = reinterpret_cast<byte8*>(HudViewActor(view));
	if (!actor && !instance.hud) {
		return;
	}

	if (!instance.hud) {
		CreateDanteHUD2(instance, D3D11::device, D3D11::deviceContext);
	}
	HUD::Dante::DanteHUD2& hud = *instance.hud;

	// No actor while a room loads: keep showing the last state.
	if (actor && !s_DanteHUD2FreezeValues) {
		DanteHUD2UpdateFromActor(instance, view, actor);
	}
	hud.SetInactiveStyleLetterBrightness(s_DanteHUD2InactiveStyleLetterBrightness);
	hud.SetStyleSwitchingOff(s_DanteHUD2CompassNoStyleSwitch && !activeConfig.Actor.enable);
	hud.SetUnselectedDarkslayerSlash(s_DanteHUD2UnselectedDarkslayerSlash);
	hud.SetClassicStyleLetters(s_DanteHUD2ClassicStyleLetters);
	hud.SetClassicDarkslayerLetter(s_DanteHUD2ClassicDarkslayerLetter);
	hud.SetStyleLetterOffset(s_DanteHUD2StyleLetterOffset);
	hud.SetCompassSmokeColor(activeCrimsonConfig.CrimsonHudAddons.compassSmokeMatchesStyleColor
		? DanteHUD2StyleColor(instance.lastAppliedStyle)
		: glm::vec4(252.0f / 255.0f, 43.0f / 255.0f, 51.0f / 255.0f, 1.0f));
	hud.OnUpdate((double)CrimsonClock::DeltaTime());

	CrimsonHUD2Present(view, hud);
}

// Same size and layout as Dante's, so it shares his placement, with its own group tuning.
static void VergilHUD2RenderView(int view) {
	VergilHUD2Instance& instance = VergilHUD2InstanceFor(view);
	auto* actor = reinterpret_cast<byte8*>(HudViewActor(view));
	if (!actor && !instance.hud) {
		return;
	}

	if (!instance.hud) {
		CreateVergilHUD2(instance, D3D11::device, D3D11::deviceContext);
	}
	HUD::Vergil::VergilHUD2& hud = *instance.hud;

	if (actor && !s_DanteHUD2FreezeValues) {
		VergilHUD2UpdateFromActor(instance, view, actor);
	}
	hud.OnUpdate((double)CrimsonClock::DeltaTime());

	CrimsonHUD2Present(view, hud, s_VergilHUD2Groups);
}

#pragma region Crimson HUD 2.0 Boss Bars

namespace {

constexpr uintptr_t BOSS_HUD2_FRAME_COUNTER = 0x564590; // one tick per increment, the counter HUD.cpp uses for combo meters
constexpr uintptr_t BOSS_HUD2_POOL_OFFSET = 0xC90E28;
constexpr const char* kBossHUD2AtlasPath = R"(Crimson\assets\crimsonhud\hud2_atlases\atlas2.png)";

constexpr int kBossHUD2CropLeft = 16;
constexpr int kBossHUD2CropTop = 1112;
constexpr int kBossHUD2CropRight = 2665;
constexpr int kBossHUD2CropBottom = 1356;
constexpr int kBossHUD2CropWidth = kBossHUD2CropRight - kBossHUD2CropLeft;
constexpr int kBossHUD2CropHeight = kBossHUD2CropBottom - kBossHUD2CropTop;
constexpr float kBossHUD2FrameDisplayWidth = 4710.0f;
constexpr float kBossHUD2FrameDisplayHeight = 103.0f;

struct BossHUD2Rect {
	int left;
	int top;
	int right;
	int bottom;
};

enum BossHUD2SpriteId {
	BOSS_HUD2_SPRITE_LEFT_TIP,
	BOSS_HUD2_SPRITE_RIGHT_TIP,
	BOSS_HUD2_SPRITE_FRAME,
	BOSS_HUD2_SPRITE_HP,
	BOSS_HUD2_SPRITE_DAMAGE,
	BOSS_HUD2_SPRITE_BACKING,
	BOSS_HUD2_SPRITE_LINT,
	BOSS_HUD2_SPRITE_COUNT,
};

constexpr BossHUD2Rect kBossHUD2Rects[BOSS_HUD2_SPRITE_COUNT] = {
	{ 2410, 1181, 2580, 1256 }, // left tip
	{ 2410, 1273, 2580, 1348 }, // right tip
	{ 24, 1120, 2379, 1172 },   // frame
	{ 24, 1189, 2373, 1231 },   // HP
	{ 24, 1248, 2367, 1289 },   // damage
	{ 24, 1306, 2372, 1348 },   // backing
	{ 2550, 1120, 2657, 1163 }, // lint
};

struct BossHUD2Sprite {
	ImVec2 uv0 = ImVec2(0.0f, 0.0f);
	ImVec2 uv1 = ImVec2(1.0f, 1.0f);
	float width = 0.0f;
	float height = 0.0f;
};

struct BossHUD2Tuning {
	float centerX = 0.494f;
	float centerY = 0.903f;
	float width = 0.448f;
	float frameHeight = 0.0219f;
	float laneSpacing = 0.030f;
	float hpLeft[3] = { 1.0f, 0.660f, 0.211f };
	float hpRight[3] = { 1.0f, 0.514f, 0.232f };
	float damage[3] = { 1.0f, 0.0f, 0.275f };
	float lintGold[3] = { HUD2HealthLint::BossTint.red, HUD2HealthLint::BossTint.green, HUD2HealthLint::BossTint.blue };
	float lintWhite[3] = { 1.0f, 1.0f, 1.0f };
	float tipRed[3] = { 1.0f, 0.17f, 0.12f };
	float tipBlue[3] = { 0.15f, 0.45f, 1.0f };
};

BossHUD2Tuning s_BossHUD2Tuning;

struct BossHUD2Debug {
	bool preview = false;
	bool loop = true;
	int previewLayout = 0;
	float previewTime = 0.0f;
};
BossHUD2Debug s_BossHUD2Debug;

constexpr float kBossHUD2PreviewExtendTime = 0.75f;
constexpr float kBossHUD2PreviewFillTime = 0.83f;
constexpr float kBossHUD2PreviewFillStart = kBossHUD2PreviewExtendTime;
constexpr float kBossHUD2PreviewFillEnd = kBossHUD2PreviewFillStart + kBossHUD2PreviewFillTime;
constexpr float kBossHUD2PreviewDamageEnd = 5.0f;
constexpr float kBossHUD2PreviewHealStart = 5.08f;
constexpr float kBossHUD2PreviewHealEnd = 5.38f;
constexpr float kBossHUD2PreviewFadeStart = 5.6f;
constexpr float kBossHUD2PreviewFadeEnd = 6.8f;
constexpr float kBossHUD2PreviewTotalTime = 7.2f;

constexpr const char* kBossHUD2PreviewLayoutNames[] = {
	"Normal",
	"Agni & Rudra together (1/2)",
	"Leviathan together (3/4/5)",
	"3 spawned normals",
	"4 spawned normals (overlap check)",
};
constexpr int kBossHUD2PreviewLayoutCount = static_cast<int>(sizeof(kBossHUD2PreviewLayoutNames) / sizeof(kBossHUD2PreviewLayoutNames[0]));

struct BossHUD2Sample {
	uintptr_t objectId = 0;
	uint32 frame = 0;
	uint8 phase = 0;
	uint32 layout = 0;
	float extend = 1.0f;
	float hpFraction = 1.0f;
	float trailFraction = 1.0f;
	float nativeY = 0.0f;
	float opacity = 1.0f;
	float lintMix = 0.0f;
};

struct BossHUD2Assigned {
	const BossHUD2Sample* sample = nullptr;
	int lane = 1; // 0 above, 1 base, 2 below
	int half = 0; // 0 full, 1 left, 2 right
};

std::mutex s_BossHUD2Mutex;
std::vector<BossHUD2Sample> s_BossHUD2Pending;
std::vector<uintptr_t> s_BossHUD2ObservedOrder;

struct BossHUD2LintState {
	HUD2HealthLint::Fade fade;
	uint32 frame = 0;
	bool settled = false;
};
std::unordered_map<uintptr_t, BossHUD2LintState> s_BossHUD2Lints;

void BossHUD2UpdateLint(BossHUD2Sample& sample, float deltaTime) {
	auto& state = s_BossHUD2Lints[sample.objectId];
	if (sample.extend < 1.0f || sample.phase < 2) {
		state = {};
		return;
	}
	if (sample.phase >= 5) {
		state.fade.Update(sample.hpFraction, deltaTime, false);
		return;
	}
	if (!state.settled) {
		state.settled = sample.hpFraction >= 1.0f || sample.trailFraction > sample.hpFraction ||
			(state.fade.previous >= 0.0f && state.frame != sample.frame && sample.hpFraction <= state.fade.previous);
		state.fade.previous = sample.hpFraction;
	} else {
		state.fade.Update(sample.hpFraction, deltaTime);
	}
	state.frame = sample.frame;
	sample.lintMix = state.fade.mix;
}

size_t BossHUD2OrderRank(const std::vector<uintptr_t>& order, uintptr_t objectId) {
	for (size_t i = 0; i < order.size(); ++i) {
		if (order[i] == objectId) return i;
	}
	return order.size();
}

void BossHUD2UpdateObservedOrder(const std::vector<BossHUD2Sample>& samples) {
	auto isLive = [&](uintptr_t objectId) {
		for (const BossHUD2Sample& sample : samples) {
			if (sample.objectId == objectId) return true;
		}
		return false;
	};
	std::vector<uintptr_t> next;
	next.reserve(samples.size());
	for (uintptr_t objectId : s_BossHUD2ObservedOrder) {
		if (isLive(objectId)) next.push_back(objectId);
	}
	auto known = [&](uintptr_t objectId) {
		for (uintptr_t existing : next) {
			if (existing == objectId) return true;
		}
		return false;
	};
	for (const BossHUD2Sample& sample : samples) {
		if (!known(sample.objectId)) next.push_back(sample.objectId);
	}
	s_BossHUD2ObservedOrder.swap(next);
}

std::mutex s_BossHUD2AtlasMutex;
std::unique_ptr<Texture2DD3D11> s_BossHUD2AtlasTexture;
BossHUD2Sprite s_BossHUD2Sprites[BOSS_HUD2_SPRITE_COUNT];
std::atomic<bool> s_BossHUD2AtlasReady{ false };
std::atomic<bool> s_BossHUD2AtlasFailed{ false };
bool s_BossHUD2AtlasLoggedFailure = false;

float BossHUD2ClampFinite(float value, float lo, float hi, float fallback) {
	if (!std::isfinite(value)) return fallback;
	return (std::max)(lo, (std::min)(hi, value));
}

float BossHUD2NativeBaseY(uint32 layout) {
	// layouts 2/3 are the upper full bars, +15 up from the normal 16 baseline
	return (layout == 2 || layout == 3) ? 31.0f : 16.0f;
}

uint32 BossHUD2GameFrame() {
	if (!appBaseAddr) return 0;
	return *reinterpret_cast<const uint32*>(appBaseAddr + BOSS_HUD2_FRAME_COUNTER);
}

bool BossHUD2Selected() {
	return CrimsonFiles::IsCrimsonHUD2(activeCrimsonConfig.HudOptions.selectedHUD);
}

bool BossHUD2ScreenStateReady() {
	if (!appBaseAddr) return false;
	if (g_scene != SCENE::GAME || g_inGameCutscene || g_inCredits || !InGame()) return false;
	auto pool = *reinterpret_cast<const byte8* const*>(appBaseAddr + BOSS_HUD2_POOL_OFFSET);
	return pool && !pool[0x12];
}

bool BossHUD2LiveReady() {
	return BossHUD2Selected() && activeCrimsonConfig.CrimsonHudAddons.bossHPBar &&
		!activeCrimsonConfig.HudOptions.hideBossHUD && BossHUD2ScreenStateReady();
}

void BossHUD2RemovePending(uintptr_t objectId) {
	std::lock_guard<std::mutex> lock(s_BossHUD2Mutex);
	auto& pending = s_BossHUD2Pending;
	pending.erase(std::remove_if(pending.begin(), pending.end(), [objectId](const BossHUD2Sample& sample) {
		return sample.objectId == objectId;
	}), pending.end());
}

void BossHUD2PushPending(const BossHUD2Sample& sample) {
	std::lock_guard<std::mutex> lock(s_BossHUD2Mutex);
	auto& pending = s_BossHUD2Pending;
	for (auto& existing : pending) {
		if (existing.objectId == sample.objectId) {
			existing = sample;
			return;
		}
	}
	pending.push_back(sample);
}

bool BossHUD2ValidateRect(const unsigned char* atlas, int atlasWidth, int atlasHeight, const BossHUD2Rect& rect) {
	if (!atlas || rect.left < 0 || rect.top < 0 || rect.right > atlasWidth || rect.bottom > atlasHeight ||
		rect.right <= rect.left || rect.bottom <= rect.top) {
		return false;
	}
	bool hasAlpha = false;
	for (int y = rect.top; y < rect.bottom && !hasAlpha; y++) {
		const unsigned char* row = atlas + (static_cast<size_t>(y) * atlasWidth + rect.left) * 4;
		for (int x = 0; x < rect.right - rect.left; x++) {
			if (row[x * 4 + 3] != 0) {
				hasAlpha = true;
				break;
			}
		}
	}
	return hasAlpha;
}

bool EnsureBossHUD2Atlas(ID3D11Device* device) {
	if (s_BossHUD2AtlasReady.load(std::memory_order_acquire)) return true;
	if (s_BossHUD2AtlasFailed.load(std::memory_order_acquire)) return false;
	if (!device) return false;

	std::lock_guard<std::mutex> lock(s_BossHUD2AtlasMutex);
	if (s_BossHUD2AtlasReady.load(std::memory_order_relaxed)) return true;
	if (s_BossHUD2AtlasFailed.load(std::memory_order_relaxed)) return false;

	auto fail = [&]() {
		if (!s_BossHUD2AtlasLoggedFailure) {
			s_BossHUD2AtlasLoggedFailure = true;
			Log("Crimson HUD 2.0: boss bar atlas failed to load or validate, keeping the vanilla boss bar");
		}
		s_BossHUD2AtlasFailed.store(true, std::memory_order_release);
		return false;
	};

	int atlasWidth = 0;
	int atlasHeight = 0;
	unsigned char* atlas = stbi_load(kBossHUD2AtlasPath, &atlasWidth, &atlasHeight, nullptr, 4);
	if (!atlas) return fail();

	if (atlasWidth < kBossHUD2CropRight || atlasHeight < kBossHUD2CropBottom) {
		stbi_image_free(atlas);
		return fail();
	}
	for (int i = 0; i < BOSS_HUD2_SPRITE_COUNT; i++) {
		if (!BossHUD2ValidateRect(atlas, atlasWidth, atlasHeight, kBossHUD2Rects[i])) {
			stbi_image_free(atlas);
			return fail();
		}
	}

	std::vector<unsigned char> crop(static_cast<size_t>(kBossHUD2CropWidth) * kBossHUD2CropHeight * 4, 0);
	for (int y = 0; y < kBossHUD2CropHeight; y++) {
		const unsigned char* source = atlas + (static_cast<size_t>(kBossHUD2CropTop + y) * atlasWidth + kBossHUD2CropLeft) * 4;
		unsigned char* dest = crop.data() + static_cast<size_t>(y) * kBossHUD2CropWidth * 4;
		std::memcpy(dest, source, static_cast<size_t>(kBossHUD2CropWidth) * 4);
	}
	stbi_image_free(atlas);

	auto texture = std::make_unique<Texture2DD3D11>(crop.data(), kBossHUD2CropWidth, kBossHUD2CropHeight, device);
	if (!texture || !texture->IsValid()) {
		return fail();
	}
	for (int i = 0; i < BOSS_HUD2_SPRITE_COUNT; i++) {
		const BossHUD2Rect& rect = kBossHUD2Rects[i];
		BossHUD2Sprite& sprite = s_BossHUD2Sprites[i];
		sprite.uv0 = ImVec2(static_cast<float>(rect.left - kBossHUD2CropLeft) / kBossHUD2CropWidth,
			static_cast<float>(rect.top - kBossHUD2CropTop) / kBossHUD2CropHeight);
		sprite.uv1 = ImVec2(static_cast<float>(rect.right - kBossHUD2CropLeft) / kBossHUD2CropWidth,
			static_cast<float>(rect.bottom - kBossHUD2CropTop) / kBossHUD2CropHeight);
		sprite.width = static_cast<float>(rect.right - rect.left);
		sprite.height = static_cast<float>(rect.bottom - rect.top);
	}
	s_BossHUD2AtlasTexture = std::move(texture);
	s_BossHUD2AtlasReady.store(true, std::memory_order_release);
	return true;
}

ImU32 BossHUD2Color(const float rgb[3], float alpha) {
	auto toByte = [](float value) -> int {
		if (!std::isfinite(value)) return 0;
		return static_cast<int>(BossHUD2ClampFinite(value, 0.0f, 1.0f, 0.0f) * 255.0f + 0.5f);
	};
	return IM_COL32(toByte(rgb[0]), toByte(rgb[1]), toByte(rgb[2]), toByte(alpha));
}

ImU32 BossHUD2LerpColor(const float a[3], const float b[3], float t, float alpha) {
	t = BossHUD2ClampFinite(t, 0.0f, 1.0f, 0.0f);
	const float rgb[3] = {
		a[0] + (b[0] - a[0]) * t,
		a[1] + (b[1] - a[1]) * t,
		a[2] + (b[2] - a[2]) * t,
	};
	return BossHUD2Color(rgb, alpha);
}

void BossHUD2AddImageGradient(ImDrawList* drawList, ImTextureID texture, const ImVec2& pMin, const ImVec2& pMax,
	const ImVec2& uvMin, const ImVec2& uvMax, ImU32 colorLeft, ImU32 colorRight) {
	if (!drawList || !texture || ((colorLeft | colorRight) & IM_COL32_A_MASK) == 0) return;
	if (pMax.x <= pMin.x || pMax.y <= pMin.y) return;
	drawList->PushTextureID(texture);
	drawList->PrimReserve(6, 4);
	const ImDrawIdx idx = static_cast<ImDrawIdx>(drawList->_VtxCurrentIdx);
	drawList->PrimWriteIdx(idx);
	drawList->PrimWriteIdx(static_cast<ImDrawIdx>(idx + 1));
	drawList->PrimWriteIdx(static_cast<ImDrawIdx>(idx + 2));
	drawList->PrimWriteIdx(idx);
	drawList->PrimWriteIdx(static_cast<ImDrawIdx>(idx + 2));
	drawList->PrimWriteIdx(static_cast<ImDrawIdx>(idx + 3));
	drawList->PrimWriteVtx(pMin, uvMin, colorLeft);
	drawList->PrimWriteVtx(ImVec2(pMax.x, pMin.y), ImVec2(uvMax.x, uvMin.y), colorRight);
	drawList->PrimWriteVtx(pMax, uvMax, colorRight);
	drawList->PrimWriteVtx(ImVec2(pMin.x, pMax.y), ImVec2(uvMin.x, uvMax.y), colorLeft);
	drawList->PopTextureID();
}

void BossHUD2DrawBar(ImDrawList* drawList, const BossHUD2Sample& sample, int lane, int half,
	float areaX, float areaY, float areaW, float areaH) {
	if (!drawList || !s_BossHUD2AtlasTexture || !s_BossHUD2AtlasTexture->IsValid()) return;
	const BossHUD2Tuning& layout = s_BossHUD2Tuning;
	const float alpha = BossHUD2ClampFinite(sample.opacity, 0.0f, 1.0f, 0.0f);
	const float extend = BossHUD2ClampFinite(sample.extend, 0.0f, 1.0f, 1.0f);
	if (alpha <= 0.0f || extend <= 0.0f) return;

	const float safeW = (std::min)(areaW, areaH * (16.0f / 9.0f));
	if (safeW <= 0.0f || areaH <= 0.0f) return;
	const float safeLeft = areaX + (areaW - safeW) * 0.5f;
	const float fullW = layout.width * safeW;
	const float frameH = layout.frameHeight * areaH;
	if (fullW <= 0.0f || frameH <= 0.0f) return;

	const float laneOffset = static_cast<float>(lane - 1);
	// nativeY is positive-up, screen Y is down.
	const float shake = BossHUD2ClampFinite(sample.nativeY - BossHUD2NativeBaseY(sample.layout), -480.0f, 480.0f, 0.0f) * (areaH / 480.0f);
	const float centerY = areaY + layout.centerY * areaH + laneOffset * layout.laneSpacing * areaH - shake;
	float slotCenterX = safeLeft + layout.centerX * safeW;
	float slotW = fullW;
	if (half == 1) {
		slotW = fullW * 0.5f;
		slotCenterX -= fullW * 0.25f;
	} else if (half == 2) {
		slotW = fullW * 0.5f;
		slotCenterX += fullW * 0.25f;
	}
	const float visibleW = slotW * extend;
	if (visibleW <= 0.5f) return;
	const float left = slotCenterX - visibleW * 0.5f;
	const float right = slotCenterX + visibleW * 0.5f;

	const BossHUD2Sprite& leftTipSprite = s_BossHUD2Sprites[BOSS_HUD2_SPRITE_LEFT_TIP];
	const BossHUD2Sprite& rightTipSprite = s_BossHUD2Sprites[BOSS_HUD2_SPRITE_RIGHT_TIP];
	const float frameScaleY = frameH / kBossHUD2FrameDisplayHeight;
	const float tipScale = (std::min)(frameScaleY, visibleW / (leftTipSprite.width + rightTipSprite.width));
	const float leftTipW = leftTipSprite.width * tipScale;
	const float leftTipH = leftTipSprite.height * tipScale;
	const float rightTipW = rightTipSprite.width * tipScale;
	const float rightTipH = rightTipSprite.height * tipScale;
	const float frameLeft = left + leftTipW;
	const float frameRight = right - rightTipW;
	const float frameWidth = frameRight - frameLeft;
	const float frameScaleX = frameWidth / kBossHUD2FrameDisplayWidth;

	const float white[3] = { 1.0f, 1.0f, 1.0f };
	const ImTextureID textureId = static_cast<ImTextureID>(s_BossHUD2AtlasTexture->GetTexture());

	if (frameWidth > 0.01f) {
		const BossHUD2Sprite& frameSprite = s_BossHUD2Sprites[BOSS_HUD2_SPRITE_FRAME];
		const BossHUD2Sprite& backingSprite = s_BossHUD2Sprites[BOSS_HUD2_SPRITE_BACKING];
		const BossHUD2Sprite& damageSprite = s_BossHUD2Sprites[BOSS_HUD2_SPRITE_DAMAGE];
		const BossHUD2Sprite& hpSprite = s_BossHUD2Sprites[BOSS_HUD2_SPRITE_HP];
		const BossHUD2Sprite& lintSprite = s_BossHUD2Sprites[BOSS_HUD2_SPRITE_LINT];
		if (frameSprite.width > 0.0f && frameSprite.height > 0.0f) {
			auto rowRect = [&](const BossHUD2Sprite& sprite, float& x0, float& x1, float& y0, float& y1) {
				const float w = sprite.width * 2.0f * frameScaleX;
				const float h = sprite.height * 2.0f * frameScaleY;
				x0 = frameLeft + (frameWidth - w) * 0.5f;
				x1 = x0 + w;
				y0 = centerY - h * 0.5f;
				y1 = centerY + h * 0.5f;
			};
			float bx0, bx1, by0, by1;
			rowRect(backingSprite, bx0, bx1, by0, by1);
			drawList->AddImage(textureId, ImVec2(bx0, by0), ImVec2(bx1, by1),
				backingSprite.uv0, backingSprite.uv1, BossHUD2Color(white, alpha));

			float dx0, dx1, dy0, dy1;
			rowRect(damageSprite, dx0, dx1, dy0, dy1);
			const float trail = BossHUD2ClampFinite(sample.trailFraction, 0.0f, 1.0f, 0.0f);
			if (trail > 0.0f) {
				const float trailRight = dx0 + (dx1 - dx0) * trail;
				const ImVec2 trailUv1(damageSprite.uv0.x + (damageSprite.uv1.x - damageSprite.uv0.x) * trail, damageSprite.uv1.y);
				drawList->AddImage(textureId, ImVec2(dx0, dy0), ImVec2(trailRight, dy1),
					damageSprite.uv0, trailUv1, BossHUD2Color(layout.damage, alpha));
			}

			float hx0, hx1, hy0, hy1;
			rowRect(hpSprite, hx0, hx1, hy0, hy1);
			const float hp = BossHUD2ClampFinite(sample.hpFraction, 0.0f, 1.0f, 0.0f);
			if (hp > 0.0f) {
				const float hpRight = hx0 + (hx1 - hx0) * hp;
				const ImVec2 hpUv1(hpSprite.uv0.x + (hpSprite.uv1.x - hpSprite.uv0.x) * hp, hpSprite.uv1.y);
				BossHUD2AddImageGradient(drawList, textureId, ImVec2(hx0, hy0), ImVec2(hpRight, hy1),
					hpSprite.uv0, hpUv1,
					BossHUD2Color(layout.hpLeft, alpha),
					BossHUD2LerpColor(layout.hpLeft, layout.hpRight, hp, alpha));

				const float lintH = lintSprite.height * 2.0f * frameScaleY;
				const float lintW = lintSprite.height > 0.0f ? lintH * (lintSprite.width / lintSprite.height) : 0.0f;
				const float ly0 = centerY - lintH * 0.5f;
				const float ly1 = centerY + lintH * 0.5f;
				const bool hasIdle = hp < 1.0f && CrimsonMultiplayerBars::DrawIdleLint(drawList, hx0, hpRight, ly0, lintH, 1.0f,
					ImVec4(layout.lintGold[0], layout.lintGold[1] / HUD2HealthLint::BossTint.green, 1.0f, 1.0f),
					ImVec4(layout.lintWhite[0], layout.lintWhite[1], layout.lintWhite[2], 1.0f), alpha * (1.0f - sample.lintMix),
					CrimsonMultiplayerBars::IdleLintColor::Boss);
				const float longAlpha = alpha * (hasIdle ? sample.lintMix : 1.0f);
				if (hp < 1.0f && lintW > 0.0f && longAlpha > 0.0f) {
					const float lintRight = hpRight;
					const float lintUnclippedLeft = lintRight - lintW;
					const float lintLeft = (std::max)(lintUnclippedLeft, hx0);
					if (lintLeft < lintRight) {
						const float frac0 = BossHUD2ClampFinite((lintLeft - lintUnclippedLeft) / lintW, 0.0f, 1.0f, 0.0f);
						const ImVec2 lintUv0(lintSprite.uv0.x + (lintSprite.uv1.x - lintSprite.uv0.x) * frac0, lintSprite.uv0.y);
						BossHUD2AddImageGradient(drawList, textureId, ImVec2(lintLeft, ly0), ImVec2(lintRight, ly1),
							lintUv0, lintSprite.uv1,
							BossHUD2LerpColor(layout.lintGold, layout.lintWhite, frac0, longAlpha),
							BossHUD2Color(layout.lintWhite, longAlpha));
					}
				}
			}

			drawList->AddImage(textureId, ImVec2(frameLeft, centerY - frameH * 0.5f), ImVec2(frameRight, centerY + frameH * 0.5f),
				frameSprite.uv0, frameSprite.uv1, BossHUD2Color(white, alpha));
		}
	}

	if (leftTipW > 0.0f) {
		const float* tipTint = white;
		if (sample.layout == 1) tipTint = layout.tipRed;
		else if (sample.layout == 2) tipTint = layout.tipBlue;
		const ImU32 tipColor = BossHUD2Color(tipTint, alpha);
		auto drawTip = [&](const BossHUD2Sprite& sprite, float x, float w, float h) {
			drawList->AddImage(textureId, ImVec2(x, centerY - h * 0.5f), ImVec2(x + w, centerY + h * 0.5f),
				sprite.uv0, sprite.uv1, tipColor);
		};
		drawTip(leftTipSprite, left, leftTipW, leftTipH);
		drawTip(rightTipSprite, right - rightTipW, rightTipW, rightTipH);
	}
}

void BossHUD2AssignLanes(const std::vector<BossHUD2Sample>& samples, const std::vector<uintptr_t>& order, std::vector<BossHUD2Assigned>& assigned) {
	assigned.clear();
	std::vector<const BossHUD2Sample*> halfLeft;
	std::vector<const BossHUD2Sample*> halfRight;
	std::vector<const BossHUD2Sample*> lowerFull;
	std::vector<const BossHUD2Sample*> upperFull;
	std::vector<const BossHUD2Sample*> generic;
	for (const auto& sample : samples) {
		switch (sample.layout) {
		case 4: halfLeft.push_back(&sample); break;
		case 5: halfRight.push_back(&sample); break;
		case 1: lowerFull.push_back(&sample); break;
		case 2:
		case 3: upperFull.push_back(&sample); break;
		default: generic.push_back(&sample); break;
		}
	}
	auto byObserved = [&](const BossHUD2Sample* a, const BossHUD2Sample* b) {
		return BossHUD2OrderRank(order, a->objectId) < BossHUD2OrderRank(order, b->objectId);
	};
	std::stable_sort(halfLeft.begin(), halfLeft.end(), byObserved);
	std::stable_sort(halfRight.begin(), halfRight.end(), byObserved);
	std::stable_sort(lowerFull.begin(), lowerFull.end(), byObserved);
	std::stable_sort(upperFull.begin(), upperFull.end(), byObserved);
	std::stable_sort(generic.begin(), generic.end(), byObserved);

	uint8_t occ[3] = { 0, 0, 0 }; // 0 above, 1 base, 2 below; bits 1/2 = left/right halves
	const int prefBase[3] = { 1, 0, 2 };
	const int prefUpper[3] = { 0, 1, 2 };
	auto placeHalf = [&](const BossHUD2Sample* sample, int half, uint8_t sideBit, const int pref[3]) {
		for (int i = 0; i < 3; i++) {
			const int lane = pref[i];
			if ((occ[lane] & sideBit) == 0) {
				occ[lane] |= sideBit;
				assigned.push_back({ sample, lane, half });
				return;
			}
		}
		assigned.push_back({ sample, pref[0], half });
	};
	auto placeFull = [&](const BossHUD2Sample* sample, const int pref[3]) {
		for (int i = 0; i < 3; i++) {
			const int lane = pref[i];
			if (occ[lane] == 0) {
				occ[lane] = 3;
				assigned.push_back({ sample, lane, 0 });
				return;
			}
		}
		assigned.push_back({ sample, pref[0], 0 });
	};
	for (const BossHUD2Sample* sample : halfLeft) placeHalf(sample, 1, 1, prefBase);
	for (const BossHUD2Sample* sample : halfRight) placeHalf(sample, 2, 2, prefBase);
	for (const BossHUD2Sample* sample : lowerFull) placeFull(sample, prefBase);
	for (const BossHUD2Sample* sample : upperFull) placeFull(sample, prefUpper);
	for (const BossHUD2Sample* sample : generic) placeFull(sample, prefBase);

	// Later-observed bars draw over earlier ones when overlaps happen.
	std::stable_sort(assigned.begin(), assigned.end(), [&](const BossHUD2Assigned& a, const BossHUD2Assigned& b) {
		if (a.lane != b.lane) return a.lane < b.lane;
		if (a.half != b.half) return a.half < b.half;
		return BossHUD2OrderRank(order, a.sample->objectId) < BossHUD2OrderRank(order, b.sample->objectId);
	});
}

BossHUD2Sample BossHUD2MakePreviewSample(int index, uint32 layout, float hpOffset) {
	const float t = s_BossHUD2Debug.previewTime;
	BossHUD2Sample sample;
	sample.objectId = static_cast<uintptr_t>(0x100000) + static_cast<uintptr_t>(index);
	sample.frame = BossHUD2GameFrame();
	sample.layout = layout;
	sample.nativeY = BossHUD2NativeBaseY(layout);
	if (t < kBossHUD2PreviewExtendTime) {
		sample.phase = 1;
		const float p = BossHUD2ClampFinite(t / kBossHUD2PreviewExtendTime, 0.0f, 1.0f, 0.0f);
		sample.extend = 0.12f + (1.0f - 0.12f) * p;
		sample.hpFraction = 0.0f;
		sample.trailFraction = 0.0f;
		sample.opacity = 1.0f;
	} else if (t < kBossHUD2PreviewFillEnd) {
		sample.phase = 2;
		sample.extend = 1.0f;
		const float p = BossHUD2ClampFinite((t - kBossHUD2PreviewFillStart) / kBossHUD2PreviewFillTime, 0.0f, 1.0f, 0.0f);
		sample.hpFraction = p;
		sample.trailFraction = p;
		sample.opacity = 1.0f;
	} else if (t < kBossHUD2PreviewDamageEnd) {
		sample.phase = 2;
		sample.extend = 1.0f;
		const float p = BossHUD2ClampFinite((t - kBossHUD2PreviewFillEnd) / (kBossHUD2PreviewDamageEnd - kBossHUD2PreviewFillEnd), 0.0f, 1.0f, 0.0f);
		sample.hpFraction = BossHUD2ClampFinite(1.0f - (0.85f + hpOffset) * p, 0.02f, 1.0f, 1.0f);
		sample.trailFraction = BossHUD2ClampFinite(1.0f - (0.45f + hpOffset * 0.5f) * p, sample.hpFraction, 1.0f, sample.hpFraction);
		sample.opacity = 1.0f;
	} else if (t < kBossHUD2PreviewFadeStart) {
		sample.phase = 2;
		sample.extend = 1.0f;
		const float heal = std::clamp((t - kBossHUD2PreviewHealStart) / (kBossHUD2PreviewHealEnd - kBossHUD2PreviewHealStart), 0.0f, 1.0f);
		sample.hpFraction = std::clamp(0.15f - hpOffset + 0.20f * heal, 0.02f, 1.0f);
		sample.lintMix = std::clamp((std::min)(t - kBossHUD2PreviewHealStart, kBossHUD2PreviewHealEnd + 0.20f - t) / 0.10f, 0.0f, 1.0f);
		sample.trailFraction = BossHUD2ClampFinite(0.55f - hpOffset * 0.5f, sample.hpFraction, 1.0f, 0.55f);
		sample.opacity = 1.0f;
	} else if (t < kBossHUD2PreviewFadeEnd) {
		sample.phase = 5;
		sample.extend = 1.0f;
		sample.hpFraction = BossHUD2ClampFinite(0.35f - hpOffset, 0.0f, 1.0f, 0.35f);
		sample.trailFraction = BossHUD2ClampFinite(0.55f - hpOffset * 0.5f, sample.hpFraction, 1.0f, 0.55f);
		const float p = (t - kBossHUD2PreviewFadeStart) / (kBossHUD2PreviewFadeEnd - kBossHUD2PreviewFadeStart);
		sample.opacity = BossHUD2ClampFinite(1.0f - p, 0.0f, 1.0f, 0.0f);
	} else {
		sample.phase = 6;
		sample.opacity = 0.0f;
	}
	return sample;
}

void BossHUD2AdvancePreview() {
	float dt = ImGui::GetIO().DeltaTime;
	if (!std::isfinite(dt) || dt <= 0.0f) return;
	dt = (std::min)(dt, 0.1f);
	s_BossHUD2Debug.previewTime += dt;
	if (s_BossHUD2Debug.previewTime >= kBossHUD2PreviewTotalTime) {
		s_BossHUD2Debug.previewTime = s_BossHUD2Debug.loop
			? static_cast<float>(std::fmod(s_BossHUD2Debug.previewTime, kBossHUD2PreviewTotalTime))
			: kBossHUD2PreviewTotalTime;
	}
}

void BossHUD2BuildPreviewSamples(std::vector<BossHUD2Sample>& out) {
	if (s_BossHUD2Debug.previewTime >= kBossHUD2PreviewFadeEnd) return;
	auto add = [&](int index, uint32 layout, float hpOffset) {
		BossHUD2Sample sample = BossHUD2MakePreviewSample(index, layout, hpOffset);
		if (sample.phase < 6) out.push_back(sample);
	};
	switch (s_BossHUD2Debug.previewLayout) {
	case 1:
		add(0, 1, 0.0f);
		add(1, 2, 0.05f);
		break;
	case 2:
		add(0, 3, 0.0f);
		add(1, 4, 0.05f);
		add(2, 5, 0.10f);
		break;
	case 3:
		add(0, 0, 0.0f);
		add(1, 0, 0.05f);
		add(2, 0, 0.10f);
		break;
	case 4:
		add(0, 0, 0.0f);
		add(1, 0, 0.05f);
		add(2, 0, 0.10f);
		add(3, 0, 0.15f);
		break;
	case 0:
	default: add(0, 0, 0.0f); break;
	}
}

} // namespace

bool CaptureBossHUD2(byte8* object) {
	if (!object) return false;
	if (activeCrimsonConfig.HudOptions.hideBossHUD) return true;
	if (!BossHUD2LiveReady()) return false;
	if (!s_BossHUD2AtlasReady.load(std::memory_order_acquire)) return false;

	const CUIDCockpit01& cockpit = *reinterpret_cast<const CUIDCockpit01*>(object);
	const uintptr_t objectId = reinterpret_cast<uintptr_t>(object);
	const uint8 phase = cockpit.phase;
	if (phase >= 6) {
		BossHUD2RemovePending(objectId);
		return true;
	}

	BossHUD2Sample sample;
	sample.objectId = objectId;
	sample.frame = BossHUD2GameFrame();
	sample.phase = phase;
	const uint32 rawLayout = cockpit.layout;
	sample.layout = rawLayout <= 5 ? rawLayout : 0;
	sample.extend = BossHUD2ClampFinite(cockpit.extend, 0.0f, 1.0f, 1.0f);
	sample.hpFraction = BossHUD2ClampFinite(cockpit.hpFraction, 0.0f, 1.0f, 0.0f);
	sample.trailFraction = BossHUD2ClampFinite(cockpit.trailFraction, 0.0f, 1.0f, sample.hpFraction);
	if (sample.trailFraction < sample.hpFraction) sample.trailFraction = sample.hpFraction;
	sample.nativeY = std::isfinite(cockpit.nativeY) ? cockpit.nativeY : BossHUD2NativeBaseY(sample.layout);
	sample.opacity = phase == 5 ? BossHUD2ClampFinite(static_cast<float>(cockpit.opacity), 0.0f, 255.0f, 0.0f) / 255.0f : 1.0f;
	BossHUD2PushPending(sample);
	return true;
}

uint8 CaptureBossHUD2Bridge(byte8* visibilityList, byte8* object) {
	if (CaptureBossHUD2(object)) {
		return 1;
	}
	return static_cast<uint8>(CrimsonReversedCalls::MarkUIObjectVisible_sub_140326C80(visibilityList, object));
}

void BossHUD2Render(bool windowOpen) {
	if (!windowOpen) {
		s_BossHUD2Debug.preview = false;
		s_BossHUD2Debug.previewTime = 0.0f;
	}
	const bool preview = s_BossHUD2Debug.preview;
	const bool liveGate = BossHUD2LiveReady();
	if (preview || (BossHUD2Selected() && activeCrimsonConfig.CrimsonHudAddons.bossHPBar)) {
		EnsureBossHUD2Atlas(D3D11::device);
	}
	std::vector<BossHUD2Sample> drained;
	{
		std::lock_guard<std::mutex> lock(s_BossHUD2Mutex);
		drained.swap(s_BossHUD2Pending);
	}
	if (!preview && !liveGate) {
		s_BossHUD2Lints.clear();
		return;
	}
	if (!s_BossHUD2AtlasReady.load(std::memory_order_acquire)) {
		return;
	}

	std::vector<BossHUD2Sample> samples;
	std::vector<uintptr_t> previewOrder;
	const std::vector<uintptr_t>* order = nullptr;
	if (preview) {
		BossHUD2AdvancePreview();
		BossHUD2BuildPreviewSamples(samples);
		previewOrder.reserve(samples.size());
		for (const BossHUD2Sample& sample : samples) previewOrder.push_back(sample.objectId);
		order = &previewOrder;
	} else {
		const uint32 frame = BossHUD2GameFrame();
		samples.reserve(drained.size());
		for (const BossHUD2Sample& sample : drained) {
			if (static_cast<uint32>(frame - sample.frame) <= 1) {
				samples.push_back(sample);
			}
		}
		BossHUD2UpdateObservedOrder(samples);
		std::erase_if(s_BossHUD2Lints, [&](const auto& entry) {
			return BossHUD2OrderRank(s_BossHUD2ObservedOrder, entry.first) == s_BossHUD2ObservedOrder.size();
		});
		for (auto& sample : samples) BossHUD2UpdateLint(sample, ImGui::GetIO().DeltaTime);
		order = &s_BossHUD2ObservedOrder;
	}
	if (samples.empty()) return;

	std::vector<BossHUD2Assigned> assigned;
	BossHUD2AssignLanes(samples, *order, assigned);
	if (assigned.empty()) return;

	const ImVec2 display = ImGui::GetIO().DisplaySize;
	if (display.x <= 0.0f || display.y <= 0.0f) return;
	auto drawArea = [&](float x, float y, float w, float h) {
		if (w <= 0.0f || h <= 0.0f) return;
		ImDrawList* drawList = ImGui::GetBackgroundDrawList();
		drawList->PushClipRect(ImVec2(x, y), ImVec2(x + w, y + h), true);
		for (const BossHUD2Assigned& item : assigned) {
			if (item.sample) {
				BossHUD2DrawBar(drawList, *item.sample, item.lane, item.half, x, y, w, h);
			}
		}
		drawList->PopClipRect();
	};

	const int splitViews = CrimsonSplitscreen::ViewCount();
	if (splitViews >= 2 && activeCrimsonConfig.CrimsonHudAddons.bossHPBar &&
		activeCrimsonConfig.CrimsonHudAddons.bossBarPerSplitView) {
		for (int view = 0; view < splitViews; ++view) {
			float minX, minY, maxX, maxY;
			if (CrimsonSplitscreen::ViewRect(view, display.x, display.y, minX, minY, maxX, maxY)) {
				drawArea(minX, minY, maxX - minX, maxY - minY);
			}
		}
	} else {
		drawArea(0.0f, 0.0f, display.x, display.y);
	}
}

void BossHUD2TuningWindow(bool* open) {
	ImGui::SetNextWindowSize(ImVec2(430.0f, 0.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Crimson HUD 2.0 Boss Bars", open)) {
		ImGui::End();
		return;
	}
	if (!BossHUD2Selected()) {
		ImGui::TextWrapped("Crimson HUD 2.0 is not selected. The preview below still works for tuning.");
	} else if (!activeCrimsonConfig.CrimsonHudAddons.bossHPBar) {
		ImGui::TextWrapped("Boss HP Bar addon is disabled. The preview below still works for tuning.");
	}
	ImGui::Checkbox("Preview", &s_BossHUD2Debug.preview);
	ImGui::SameLine();
	if (ImGui::Button("Replay")) {
		s_BossHUD2Debug.preview = true;
		s_BossHUD2Debug.previewTime = 0.0f;
	}
	ImGui::SameLine();
	ImGui::Checkbox("Loop", &s_BossHUD2Debug.loop);
	ImGui::Combo("Preview layout", &s_BossHUD2Debug.previewLayout, kBossHUD2PreviewLayoutNames, kBossHUD2PreviewLayoutCount);
	ImGui::Separator();
	BossHUD2Tuning& layout = s_BossHUD2Tuning;
	ImGui::Text("Placement (fractions of the view / 16:9-safe width)");
	ImGui::SliderFloat("Center X", &layout.centerX, 0.0f, 1.0f, "%.3f");
	ImGui::SliderFloat("Center Y", &layout.centerY, 0.0f, 1.0f, "%.3f");
	ImGui::SliderFloat("Width", &layout.width, 0.05f, 1.5f, "%.3f");
	ImGui::SliderFloat("Frame height", &layout.frameHeight, 0.002f, 0.08f, "%.4f");
	ImGui::SliderFloat("Lane spacing", &layout.laneSpacing, 0.0f, 0.15f, "%.3f");
	ImGui::Separator();
	ImGui::Text("Tints (RGB multipliers)");
	ImGui::ColorEdit3("HP left", layout.hpLeft);
	ImGui::ColorEdit3("HP right", layout.hpRight);
	ImGui::ColorEdit3("Damage", layout.damage);
	ImGui::ColorEdit3("Lint gold", layout.lintGold);
	ImGui::ColorEdit3("Lint white", layout.lintWhite);
	ImGui::ColorEdit3("Tip red (layout 1)", layout.tipRed);
	ImGui::ColorEdit3("Tip blue (layout 2)", layout.tipBlue);
	ImGui::Separator();
	if (ImGui::Button("Reset")) {
		s_BossHUD2Tuning = BossHUD2Tuning{};
	}
	ImGui::SameLine();
	ImGui::TextDisabled("Replay restarts entrance/HP/trail/death; no external file is used.");
	ImGui::End();
}

#pragma endregion

void PreloadHUD2Textures(ID3D11Device* pD3D11Device, ID3D11DeviceContext* pD3D11DeviceContext) {
	HUD::Dante::DanteHUD2::PreloadTextures(pD3D11Device);
	HUD::Vergil::VergilHUD2::PreloadTextures(pD3D11Device);
	EnsureBossHUD2Atlas(pD3D11Device);
	LockOnRingEffectGet(pD3D11Device, pD3D11DeviceContext);
	LockOnDisplacementRingEffectGet(pD3D11Device, pD3D11DeviceContext);
	LockOnStunRingEffectGet(pD3D11Device, pD3D11DeviceContext);
	LockOnShieldRingEffectGet(pD3D11Device, pD3D11DeviceContext);

	// Build the single-player HUDs now; their sprite batches, shader compiles and effect loads would otherwise all land
	// on the first frame of a stage.
	if (!s_DanteHUD2[0].hud) {
		CreateDanteHUD2(s_DanteHUD2[0], pD3D11Device, pD3D11DeviceContext);
	}
	if (!s_VergilHUD2[0].hud) {
		CreateVergilHUD2(s_VergilHUD2[0], pD3D11Device, pD3D11DeviceContext);
	}
}

void DanteHUD2Render() {
	if (g_inGameCutscene || g_inCredits || (!CockpitShownForDanteHUD2() && !s_DanteHUD2ForceVisible)) {
		return;
	}
	int views = CrimsonSplitscreen::ViewCount();
	if (views < 2) {
		views = HUD_SeatCount();
	}
	if (views < 2) {
		if (HUD_DanteHUD2Active()) {
			DanteHUD2RenderView(-1);
		} else if (HUD_VergilHUD2Active()) {
			VergilHUD2RenderView(-1);
		}
		return;
	}
	for (int view = 0; view < views; ++view) {
		if (HUD_DanteHUD2ActiveFor(view)) {
			DanteHUD2RenderView(view);
		} else if (HUD_VergilHUD2ActiveFor(view)) {
			VergilHUD2RenderView(view);
		}
	}
}

// Top-left and size scale of an addon placed relative to the HUD.
static ImVec2 DanteHUD2AddonPos(int view, const DanteHUD2Layout& layout, const DanteHUD2Addon& addon, float& scale) {
	const float screenScale = ImGui::GetIO().DisplaySize.y / 1080.0f;
	const ImVec2 origin = DanteHUD2Origin(view, layout);
	scale = addon.scale * layout.scale;
	return ImVec2(origin.x + addon.x * layout.scale * screenScale, origin.y + addon.y * layout.scale * screenScale);
}

static bool DanteHUD2StyleNamePlacement(int view, ImVec2& pos, float& scale, float& alpha, bool& crimsonTheme, int& style) {
	if (g_inGameCutscene || g_inCredits || !HUD_DanteHUD2ActiveFor(view)
		|| (!VanillaCockpitMarkedVisible() && !s_DanteHUD2ForceVisible)) {
		return false;
	}
	const DanteHUD2Layout& layout = DanteHUD2LayoutFor(view);
	pos = DanteHUD2AddonPos(view, layout, layout.styleName, scale);
	if (s_DanteHUD2ForceVisible) {
		alpha = 1.0f;
	} else {
		alpha = HudViewTopLeftAlpha(view);
	}
	if (alpha <= 0.0f) {
		return false;
	}
	const DanteHUD2Instance& instance = DanteHUD2InstanceFor(view);
	if (style < 0) {
		style = instance.lastAppliedStyle;
	}
	if (style < 0) {
		return false;
	}
	crimsonTheme = instance.hud && instance.hud->GetHUDTheme() == HUD::Dante::Theme_t::Crimson;
	return true;
}

bool DanteHUD2PlayerTagPlacement(int player, float& x, float& y, float& scale) {
	int view = player;
	if (CrimsonSplitscreen::ViewCount() < 2 && HUD_SeatCount() < 2) {
		if (player != 0) {
			return false;
		}
		view = -1;
	}
	if (!HUD_CrimsonHUD2ActiveFor(view)) {
		return false;
	}
	const DanteHUD2Layout& layout = DanteHUD2LayoutFor(view);
	const ImVec2 pos = DanteHUD2AddonPos(view, layout, layout.playerName, scale);
	x = pos.x;
	y = pos.y;
	return true;
}

static void DanteHUD2PlacementControls(DanteHUD2Layout& layout) {
	ImGui::DragFloat("x", &layout.x, 0.5f, -1920.0f, 1920.0f, "%.1f");
	ImGui::DragFloat("y", &layout.y, 0.5f, -1080.0f, 1080.0f, "%.1f");
	ImGui::DragFloat("scale", &layout.scale, 0.005f, 0.1f, 5.0f, "%.3f");
	ImGui::DragFloat("bounds scale", &layout.bounds, 0.005f, 0.5f, 3.0f, "%.3f");
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
		ImGui::SetTooltip("Grows the HUD texture around its center so scaled or moved groups aren't clipped.\n"
			"The HUD itself keeps its size and position.");
	}
	ImGui::Checkbox("Force visible (ignore the cockpit fade)", &s_DanteHUD2ForceVisible);
	ImGui::Checkbox("Show bounds", &s_DanteHUD2ShowBounds);
}

static void DanteHUD2GroupControls(DanteHUD2Layout& layout, const DanteHUD2Layout& defaults) {
	ImGui::Text("Group scale");
	ImGui::TextWrapped("Each group scales around its anchor (compass frame, EXP frame, first DT orb, HP bar start), "
		"then moves by the offset. Offsets use the same units as the sprite positions.");
	for (size_t g = 0; g < (size_t)HUD::Dante::Group_t::SIZE; g++) {
		DanteHUD2Group& group = layout.groups[g];
		ImGui::PushID((int)g);
		ImGui::Text("%s", DANTE_HUD2_GROUP_NAMES[g]);
		ImGui::DragFloat("scale", &group.scale, 0.005f, 0.1f, 3.0f, "%.3f");
		ImGui::DragFloat2("offset", &group.offsetX, 0.001f, -2.0f, 2.0f, "%.4f");
		ImGui::SameLine();
		if (ImGui::Button("Reset")) {
			group = defaults.groups[g];
		}
		ImGui::PopID();
	}
	ImGui::Separator();

	ImGui::Text("Style name");
	ImGui::TextWrapped("x / y is the name's top-left offset from the HUD's x / y. Offset and scale are multiplied by the HUD "
		"scale. Crimson theme names load from crimsonhud\\stylenames_hud2_crimson, missing files use the selected Style Names Set.");
	ImGui::PushID("styleName");
	ImGui::DragFloat("x", &layout.styleName.x, 0.5f, -1920.0f, 1920.0f, "%.4f");
	ImGui::DragFloat("y", &layout.styleName.y, 0.5f, -1080.0f, 1080.0f, "%.4f");
	ImGui::DragFloat("scale", &layout.styleName.scale, 0.005f, 0.1f, 5.0f, "%.4f");
	if (ImGui::Button("Reset")) {
		layout.styleName = defaults.styleName;
	}
	ImGui::PopID();
	ImGui::Separator();

	ImGui::Text("Player name");
	ImGui::TextWrapped("Same rules as the style name. Shown per the \"Show Player Tags\" option.");
	ImGui::PushID("playerName");
	ImGui::DragFloat("x", &layout.playerName.x, 0.5f, -1920.0f, 1920.0f, "%.4f");
	ImGui::DragFloat("y", &layout.playerName.y, 0.5f, -1080.0f, 1080.0f, "%.4f");
	ImGui::DragFloat("scale", &layout.playerName.scale, 0.005f, 0.1f, 5.0f, "%.4f");
	if (ImGui::Button("Reset")) {
		layout.playerName = defaults.playerName;
	}
	ImGui::PopID();
}

static void VergilHUD2GroupControls() {
	ImGui::Text("Vergil group scale");
	ImGui::TextWrapped("Vergil uses the same screen placement as Dante, with independent group transforms.");
	// Same labels as Dante's group controls in the same window, the IDs would collide without this.
	ImGui::PushID("VergilGroups");
	for (size_t g = 0; g < (size_t)HUD::Dante::Group_t::SIZE; g++) {
		const char* name = VERGIL_HUD2_GROUP_NAMES[g];
		if (!name) {
			continue;
		}
		DanteHUD2Group& group = s_VergilHUD2Groups[g];
		ImGui::PushID((int)g);
		ImGui::Text("%s", name);
		ImGui::DragFloat("scale", &group.scale, 0.005f, 0.1f, 3.0f, "%.3f");
		ImGui::DragFloat2("offset", &group.offsetX, 0.001f, -2.0f, 2.0f, "%.4f");
		ImGui::SameLine();
		if (ImGui::Button("Reset")) {
			group = VERGIL_HUD2_GROUPS[g];
		}
		ImGui::PopID();
	}
	ImGui::PopID();
}

static std::string VergilHUD2GroupCode() {
	char text[128];
	std::string code = "static DanteHUD2Group s_VergilHUD2Groups[(size_t)HUD::Dante::Group_t::SIZE] = { ";
	for (size_t g = 0; g < (size_t)HUD::Dante::Group_t::SIZE; g++) {
		const DanteHUD2Group& group = s_VergilHUD2Groups[g];
		snprintf(text, sizeof(text), "{ %.3ff, %.4ff, %.4ff }%s", group.scale, group.offsetX, group.offsetY,
			g + 1 < (size_t)HUD::Dante::Group_t::SIZE ? ", " : " };\n");
		code += text;
	}
	return code;
}

static std::string DanteHUD2LayoutCode(const char* name, const DanteHUD2Layout& layout) {
	char text[256];
	snprintf(text, sizeof(text), "constexpr DanteHUD2Layout %s = { %.1ff, %.1ff, %.3ff, %.3ff,\n\t{ ",
		name, layout.x, layout.y, layout.scale, layout.bounds);
	std::string code = text;
	for (size_t g = 0; g < (size_t)HUD::Dante::Group_t::SIZE; g++) {
		const DanteHUD2Group& group = layout.groups[g];
		snprintf(text, sizeof(text), "{ %.3ff, %.4ff, %.4ff }%s", group.scale, group.offsetX, group.offsetY,
			g + 1 < (size_t)HUD::Dante::Group_t::SIZE ? ", " : " },\n\t");
		code += text;
	}
	snprintf(text, sizeof(text), "{ %.4ff, %.4ff, %.4ff }, { %.4ff, %.4ff, %.4ff } };\n", layout.styleName.x,
		layout.styleName.y, layout.styleName.scale, layout.playerName.x, layout.playerName.y, layout.playerName.scale);
	code += text;
	return code;
}

void DanteHUD2TuningWindow(bool* open) {
	ImGui::SetNextWindowSize(ImVec2(520, 0), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Crimson HUD 2.0", open)) {
		ImGui::End();
		return;
	}

	if (!HUD_DanteHUD2Active() && !HUD_VergilHUD2Active()) {
		ImGui::TextWrapped("Crimson HUD 2.0 is not active (select it in Interface > Select HUD and play as Dante or Vergil in "
			"single player). Values still apply once it is. Multiplayer has its own window.");
	}

	const bool smaller = DanteHUD2Smaller();
	DanteHUD2Layout& layout = DanteHUD2ActiveLayout();
	const DanteHUD2Layout& defaults = smaller ? DANTE_HUD2_LAYOUT_SMALLER : DANTE_HUD2_LAYOUT;
	ImGui::Text("Screen placement (HUD Scale: %s)", smaller ? "Smaller" : "Default");
	ImGui::TextWrapped("x / y in pixels and scale at 1080p, both follow the screen height. Edits the layout of the current "
		"Interface > HUD Scale.");
	DanteHUD2PlacementControls(layout);
	ImGui::Checkbox("Freeze game values (the sprite controls below drive the HUD)", &s_DanteHUD2FreezeValues);
	if (ImGui::Combo("Idle HP lint", &HUD2HealthLint::idleVariant, "Short\0Shortest\0")) {
		for (auto& view : s_DanteHUD2) if (view.hud) view.hud->SetHPLintMix(view.hpLint.mix);
		for (auto& view : s_VergilHUD2) if (view.hud) view.hud->SetHPLintMix(view.hpLint.mix);
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("Stun/Displacement Numeric HUD")) {
		ImGui::TextWrapped("Static mode in Interface > Crimson HUD Addons places the stun/displacement numeric rows at these percentages "
			"of the view from its top-left. Select Static to see live movement; requires a working lock-on.");
		auto& activeHud = activeCrimsonConfig.CrimsonHudAddons;
		auto& queuedHud = queuedCrimsonConfig.CrimsonHudAddons;
		if (ImGui::SliderFloat("X (% of view)", &queuedHud.stunDisplacementNumericHudX, 0.0f, 100.0f, "%.1f%%", ImGuiSliderFlags_AlwaysClamp)) {
			activeHud.stunDisplacementNumericHudX = queuedHud.stunDisplacementNumericHudX;
			::GUI::save = true;
		}
		if (ImGui::SliderFloat("Y (% of view)", &queuedHud.stunDisplacementNumericHudY, 0.0f, 100.0f, "%.1f%%", ImGuiSliderFlags_AlwaysClamp)) {
			activeHud.stunDisplacementNumericHudY = queuedHud.stunDisplacementNumericHudY;
			::GUI::save = true;
		}
		if (ImGui::Button("Reset to defaults")) {
			activeHud.stunDisplacementNumericHudX = defaultCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHudX;
			queuedHud.stunDisplacementNumericHudX = defaultCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHudX;
			activeHud.stunDisplacementNumericHudY = defaultCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHudY;
			queuedHud.stunDisplacementNumericHudY = defaultCrimsonConfig.CrimsonHudAddons.stunDisplacementNumericHudY;
			::GUI::save = true;
		}
	}
	ImGui::Separator();
	DanteHUD2GroupControls(layout, defaults);
	ImGui::Separator();
	VergilHUD2GroupControls();
	ImGui::Separator();

	if (ImGui::Button("Reset placement")) {
		layout = defaults;
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy as code")) {
		std::string code = DanteHUD2LayoutCode(smaller ? "DANTE_HUD2_LAYOUT_SMALLER" : "DANTE_HUD2_LAYOUT", layout);
		code += VergilHUD2GroupCode();
		code += "// Groups: ";
		for (size_t g = 0; g < (size_t)HUD::Dante::Group_t::SIZE; g++) {
			code += DANTE_HUD2_GROUP_NAMES[g];
			code += g + 1 < (size_t)HUD::Dante::Group_t::SIZE ? ", " : "\n";
		}
		if (s_DanteHUD2[0].hud) {
			code += s_DanteHUD2[0].hud->DumpSpriteLayout();
		}
		if (s_VergilHUD2[0].hud) {
			code += s_VergilHUD2[0].hud->DumpSpriteLayout();
		}
		ImGui::SetClipboardText(code.c_str());
	}

	ImGui::Separator();
	ImGui::SliderFloat("Unselected style letter brightness (Dante)", &s_DanteHUD2InactiveStyleLetterBrightness, 0.0f, 3.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
	if (ImGui::IsItemHovered()) {
		ImGui::SetTooltip("%.2f = default, 1.00 = no adjustment. The selected style letter is unaffected.", HUD::Dante::DanteHUD2::kDefaultInactiveStyleLetterBrightness);
	}
	ImGui::Checkbox("Only show the selected style on the compass without Style Switching (Dante)", &s_DanteHUD2CompassNoStyleSwitch);
	if (ImGui::IsItemHovered()) {
		ImGui::SetTooltip("Vanilla mode etc, hides the unselected style letters and the Royalguard gauge outside Royalguard.");
	}
	ImGui::Checkbox("Show unselected Darkslayer slash (Dante)", &s_DanteHUD2UnselectedDarkslayerSlash);
	if (ImGui::Checkbox("Use old Qs/Dg/Ds letters (Dante)", &s_DanteHUD2ClassicStyleLetters)) {
		CrimsonMultiplayerBars::SetClassicStyleLetters(s_DanteHUD2ClassicStyleLetters);
	}
	if (ImGui::Checkbox("Keep old Ds letter (Dante)", &s_DanteHUD2ClassicDarkslayerLetter)) {
		CrimsonMultiplayerBars::SetClassicDarkslayerLetter(s_DanteHUD2ClassicDarkslayerLetter);
	}
	ImGui::SliderFloat2("New style letters offset X/Y (Dante)", &s_DanteHUD2StyleLetterOffset.x, -0.25f, 0.25f, "%.3f");
	ImGui::SameLine();
	if (ImGui::Button("Reset##styleLetterOffset")) {
		s_DanteHUD2StyleLetterOffset = HUD::Dante::DanteHUD2::kDefaultStyleLetterOffset;
	}
	ImGui::Separator();
	if (ImGui::CollapsingHeader("Hybrid Weapon Wheel view")) {
		ImGui::TextWrapped("Hybrid Weapon Wheel view size, horizontal pair spacing, shared-camera MP spacing, strip Y offset, radial hold delay, fade delay and fade-out duration, plus per-weapon icon rotation offsets in degrees for both the linear and radial wheels. Shared by every wheel for this session.");
		auto& tuning = WW::GetLinearWheelTuning();
		ImGui::SliderInt("Linear wheel size", &tuning.sizePercent, WW::LinearWheelSizeMinPercent, WW::LinearWheelSizeMaxPercent, "%d%%", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("Scales the complete linear strip, lens and icons. The radial wheel keeps its normal size.");
		ImGui::SliderInt("Small-scale linear wheel size", &tuning.smallSizePercent, WW::LinearWheelSizeMinPercent, WW::LinearWheelSizeMaxPercent, "%d%%", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("Additional size adjustment for both linear strips when the single-player wheel scale is Small. The radial wheel and other layouts are unaffected.");
		ImGui::SliderFloat("Wheel pair spacing", &tuning.spacingPercent, WW::LinearWheelSpacingMinPercent, WW::LinearWheelSpacingMaxPercent, "%.0f%%", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("%s", "Horizontal spacing between the melee and ranged linear strips everywhere except shared-camera multiplayer. 100% is unadjusted spacing, 0% puts them at the same X, and above 100% widens them. The midpoint and radial wheels stay in place.");
		ImGui::SliderFloat("Shared Cam MP spacing", &tuning.sharedCamSpacingPercent, WW::LinearWheelSpacingMinPercent, WW::LinearWheelSpacingMaxPercent, "%.0f%%", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("%s", "Horizontal spacing between the on-screen melee and ranged linear strips in shared-camera multiplayer. Does not affect world-space wheels. 100% is unadjusted spacing, 0% puts them at the same X, and above 100% widens them.");
		ImGui::SliderFloat("Carousel item spacing", &tuning.itemSpacingPercent, WW::LinearWheelItemSpacingMinPercent, WW::LinearWheelItemSpacingMaxPercent, "%.0f%%", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("Adjusts horizontal spacing between weapons in each linear strip. %.0f%% is the default.", WW::LinearWheelItemSpacingDefaultPercent);
		for (size_t item = 0; item < WW::LinearWheelItemCount; item++) {
			ImGui::PushID((int)item);
			char label[32];
			snprintf(label, sizeof(label), "Carousel item %zu position", item + 1);
			ImGui::SliderFloat2(label, tuning.itemOffsetsPercent[item].data(), WW::LinearWheelItemOffsetMinPercent, WW::LinearWheelItemOffsetMaxPercent, "%.1f%%", ImGuiSliderFlags_AlwaysClamp);
			if (ImGui::IsItemHovered())
				ImGui::SetTooltip("X and Y offsets for this carousel position. Ranged X is mirrored.");
			ImGui::PopID();
		}
		ImGui::SliderFloat("Big lens size", &tuning.lensSizePercent, WW::LinearWheelLensSizeMinPercent, WW::LinearWheelLensSizeMaxPercent, "%.0f%%", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("Scales the selected lens background without changing the weapon icon.");
		ImGui::Checkbox("Flip big lenses", &tuning.flipLens);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("Mirrors both melee and ranged big lenses horizontally.");
		ImGui::SliderFloat("Linear strip Y offset", &tuning.offsetYPercent, WW::LinearWheelOffsetMinPercent, WW::LinearWheelOffsetMaxPercent, "%.1f%%", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("Shifts the linear strip only, as a percentage of the base wheel footprint. Positive Y moves down; the radial wheel stays in place.");
		ImGui::SliderInt("Radial hold delay", &tuning.holdDelayMs, WW::LinearWheelHoldDelayMinMs, WW::LinearWheelHoldDelayMaxMs, "%d ms", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("How long the switch button is held before the radial wheel opens in Hybrid Weapon Wheel view. 0 opens on press. Stick activation stays immediate.");
		ImGui::SliderFloat("Linear wheel fade delay", &tuning.fadeDelayMs, WW::LinearWheelFadeDelayMinMs, WW::LinearWheelFadeDelayMaxMs, "%.1f ms", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("Idle delay after releasing the switch before the linear wheel starts fading out. Always Show and holding the switch suppress fading.");
		ImGui::SliderFloat("Fade-out duration", &tuning.fadeDurationMs, WW::LinearWheelFadeDurationMinMs, WW::LinearWheelFadeDurationMaxMs, "%.1f ms", ImGuiSliderFlags_AlwaysClamp);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("How long the linear wheel takes to fade out once the idle delay elapses. 0 = instant.");
		if (ImGui::Button("Reset wheel settings")) {
			tuning.sizePercent = WW::LinearWheelSizeDefaultPercent;
			tuning.smallSizePercent = WW::LinearWheelSmallSizeDefaultPercent;
			tuning.holdDelayMs = WW::LinearWheelHoldDelayDefaultMs;
			tuning.spacingPercent = WW::LinearWheelSpacingDefaultPercent;
			tuning.sharedCamSpacingPercent = WW::LinearWheelSharedCamSpacingDefaultPercent;
			tuning.itemSpacingPercent = WW::LinearWheelItemSpacingDefaultPercent;
			tuning.itemOffsetsPercent = WW::LinearWheelItemOffsetDefaultsPercent;
			tuning.lensSizePercent = WW::LinearWheelLensSizeDefaultPercent;
			tuning.flipLens = true;
			tuning.offsetYPercent = WW::LinearWheelOffsetDefaultPercent;
			tuning.fadeDelayMs = WW::LinearWheelFadeDelayDefaultMs;
			tuning.fadeDurationMs = WW::LinearWheelFadeDurationDefaultMs;
		}
		ImGui::Separator();
		auto& offsets = WW::GetWeaponAngleOffsets();
		const auto& defaultOffsets = WW::GetWeaponAngleOffsetDefaults();
		static constexpr const char* kWeaponAngleNames[WW::WeaponAngleOffsetCount] = {
			"Rebellion (Dormant)", "Rebellion (Awakened)", "Force Edge", "Cerberus",
			"Agni & Rudra", "Nevan", "Beowulf", "Yamato", "Force Edge + Yamato",
			"Ebony & Ivory", "Shotgun", "Artemis", "Spiral", "Kalina Ann"
		};
		for (size_t i = 0; i < WW::WeaponAngleOffsetCount; i++) {
			ImGui::PushID((int)i);
			ImGui::SliderFloat(kWeaponAngleNames[i], &offsets[i], WW::WeaponAngleOffsetMin, WW::WeaponAngleOffsetMax, "%.0f deg", ImGuiSliderFlags_AlwaysClamp);
			ImGui::SameLine();
			if (ImGui::Button("Reset"))
				offsets[i] = defaultOffsets[i];
			ImGui::PopID();
		}
		if (ImGui::Button("Reset all")) {
			offsets = defaultOffsets;
		}
	}
	ImGui::Separator();
	if (ImGui::CollapsingHeader("Compass smoke")) {
		if (s_DanteHUD2[0].hud) {
			ImGui::TextWrapped("Path is relative to the game folder. Effect units are centered on the compass, y up, front view. "
				"Author it white, it is tinted with the Style Switch Flux colors when Compass Smoke matches Style Color is on, otherwise crimson.");
			s_DanteHUD2[0].hud->DrawCompassSmokeControls();
		} else {
			ImGui::TextWrapped("The HUD has not been created yet, it is created the first time it shows in game.");
		}
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("DT lightning")) {
		if (s_DanteHUD2[0].hud) {
			ImGui::TextWrapped("Path is relative to the game folder. Effect units are centered on the first DT orb, y up, front view. "
				"Drawn over every HUD sprite, in its own colors.");
			s_DanteHUD2[0].hud->DrawDTLightningControls();
		} else {
			ImGui::TextWrapped("The HUD has not been created yet, it is created the first time it shows in game.");
		}
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("DT Explosion charge")) {
		if (s_DanteHUD2[0].hud) {
			s_DanteHUD2[0].hud->DrawDTExplosionControls();
		} else {
			ImGui::TextWrapped("The HUD has not been created yet, it is created the first time it shows in game.");
		}
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("Sprites")) {
		if (s_DanteHUD2[0].hud) {
			ImGui::TextWrapped("Sprite edits are reset when the style, theme or levels change. They edit player 1's HUD.");
			s_DanteHUD2[0].hud->DrawDebugControls();
		} else {
			ImGui::TextWrapped("The HUD has not been created yet, it is created the first time it shows in game.");
		}
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("Vergil compass void / storm")) {
		if (s_VergilHUD2[0].hud) {
			ImGui::TextWrapped("Path is relative to the game folder. Effect units are centered on the compass ring, y up, front view. "
				"Both draw under the compass, the storm over the void.");
			s_VergilHUD2[0].hud->DrawCompassEffectControls();
		} else {
			ImGui::TextWrapped("Vergil's HUD has not been created yet, it is created the first time it shows in game.");
		}
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("Vergil DT lightning")) {
		if (s_VergilHUD2[0].hud) {
			ImGui::TextWrapped("Path is relative to the game folder. Effect units are centered on the first DT orb, y up, front view.");
			s_VergilHUD2[0].hud->DrawDTLightningControls();
		} else {
			ImGui::TextWrapped("Vergil's HUD has not been created yet, it is created the first time it shows in game.");
		}
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("Vergil DT Explosion charge")) {
		if (s_VergilHUD2[0].hud) {
			s_VergilHUD2[0].hud->DrawDTExplosionControls();
		} else {
			ImGui::TextWrapped("Vergil's HUD has not been created yet, it is created the first time it shows in game.");
		}
	}

	ImGui::Separator();
	if (ImGui::CollapsingHeader("Vergil sprites")) {
		if (s_VergilHUD2[0].hud) {
			ImGui::TextWrapped("Sprite edits are reset when the levels change. They edit player 1's HUD.");
			s_VergilHUD2[0].hud->DrawDebugControls();
		} else {
			ImGui::TextWrapped("Vergil's HUD has not been created yet, it is created the first time it shows in game.");
		}
	}

	ImGui::End();
}

void DanteHUD2SplitTuningWindow(bool* open) {
	ImGui::SetNextWindowSize(ImVec2(520, 0), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Crimson HUD 2.0 Multiplayer", open)) {
		ImGui::End();
		return;
	}

	static int s_editLayout = DANTE_HUD2_SPLIT_HALVES;
	static int s_lastActiveLayout = -1;
	static bool s_showViewGuides = false;
	int viewCount = CrimsonSplitscreen::ViewCount();
	if (viewCount < 2) {
		viewCount = HUD_SeatCount();
	}
	if (viewCount >= 2) {
		const int activeLayout = DanteHUD2SplitLayoutInUse();
		if (activeLayout != s_lastActiveLayout) {
			s_editLayout = activeLayout;
			s_lastActiveLayout = activeLayout;
		}
		bool anyView = false;
		for (int view = 0; view < viewCount; ++view) {
			anyView = anyView || HUD_CrimsonHUD2ActiveFor(view);
		}
		if (!anyView) {
			ImGui::TextWrapped("Crimson HUD 2.0 is not active for any player (select it in Interface > Select HUD, it shows "
				"for players playing as Dante or Vergil).");
		}
	} else {
		ImGui::TextWrapped("Not in a multiplayer session (or in a cutscene). Values still apply once it is on.");
	}

	ImGui::RadioButton("Halves (2 players)", &s_editLayout, DANTE_HUD2_SPLIT_HALVES);
	ImGui::SameLine();
	ImGui::RadioButton("Quadrants (3-4 players)", &s_editLayout, DANTE_HUD2_SPLIT_QUADS);
	ImGui::SameLine();
	ImGui::RadioButton("Shared camera", &s_editLayout, DANTE_HUD2_SPLIT_SHARED);
	DanteHUD2Layout& layout = s_DanteHUD2SplitLayouts[s_editLayout];
	const DanteHUD2Layout& defaults = *DANTE_HUD2_SPLIT_DEFAULTS[s_editLayout];
	const bool quads = (s_editLayout != DANTE_HUD2_SPLIT_HALVES);

	ImGui::Separator();
	if (s_editLayout == DANTE_HUD2_SPLIT_SHARED) {
		ImGui::Text("Seat placement");
		ImGui::TextWrapped("Every player's HUD goes to their cockpit's screen corner (player 1 top-left, 2 top-right, 3 "
			"bottom-left, 4 bottom-right). x / y is the distance from that corner, in pixels at 1080p; scale at 1080p. "
			"Both follow the screen height. Applies to both Interface > HUD Scale options.");
	} else {
		ImGui::Text("View placement");
		ImGui::TextWrapped("x / y from the top-left corner of every player's view, in pixels at 1080p; scale at 1080p. Both "
			"follow the screen height. The HUD is clipped to its view. Applies to both Interface > HUD Scale options.");
	}
	DanteHUD2PlacementControls(layout);
	ImGui::Checkbox("Show view guides", &s_showViewGuides);

	ImGui::Separator();
	DanteHUD2GroupControls(layout, defaults);
	ImGui::Separator();

	if (ImGui::Button("Reset placement")) {
		layout = defaults;
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy as code")) {
		ImGui::SetClipboardText(DanteHUD2LayoutCode(DANTE_HUD2_SPLIT_CODE_NAMES[s_editLayout], layout).c_str());
	}

	if (s_showViewGuides) {
		auto* draw = ImGui::GetForegroundDrawList();
		const ImVec2 size = ImGui::GetIO().DisplaySize;
		const ImU32 colour = IM_COL32(255, 0, 255, 200);
		const int cells = quads ? PLAYER_COUNT : 2;
		for (int i = 0; i < cells; ++i) {
			const float x0 = static_cast<float>(i & 1) * size.x * 0.5f;
			const float y0 = quads ? static_cast<float>(i >> 1) * size.y * 0.5f : 0.0f;
			const float w = size.x * 0.5f;
			const float h = quads ? size.y * 0.5f : size.y;
			draw->AddRect(ImVec2(x0 + 1, y0 + 1), ImVec2(x0 + w - 1, y0 + h - 1), colour);
		}
	}

	ImGui::End();
}

// HP and DT bars, the same for both characters.
template <typename HUDType>
static void CrimsonHUD2UpdateBars(CrimsonHUD2Bars& bars, HUDType& hud, PlayerActorData& actorData, byte8* actorAddr, uint8 playerIndex) {
	const size_t hpLevel = MapMaxHPToHPLevel(actorData.maxHitPoints);
	if (hpLevel != bars.lastHPLevel) {
		bars.lastHPLevel = hpLevel;
		hud.SetHPLevel(hpLevel);
	}

	const size_t dtLevel = MapMaxMagicToDTLevel(actorData.maxMagicPoints);
	if (dtLevel != bars.lastDTLevel) {
		bars.lastDTLevel = dtLevel;
		hud.SetDTLevel(dtLevel);
	}

	const float dtFraction = actorData.maxMagicPoints > 0.0f ? actorData.magicPoints / actorData.maxMagicPoints : 0.0f;
	if (dtFraction != bars.lastDTFill) {
		bars.lastDTFill = dtFraction;
		hud.SetDTFill(dtFraction);
	}
	hud.SetDTReady(actorData.magicPoints >= 3000.0f && !actorData.devil);
	hud.SetDTActive(actorData.devil);
	hud.SetDTExplosionCharge(actorData.dtExplosionCharge);

	// The red damage bar trails vitality, then drains after a short hold.
	const float hpFraction = actorData.maxHitPoints > 0.0f ? actorData.hitPoints / actorData.maxHitPoints : 0.0f;
	const float deltaTime = CrimsonClock::DeltaTime();

	const bool actorChanged = actorAddr != bars.lastActorAddr;
	if (actorChanged) {
		bars.lastActorAddr = actorAddr;
		bars.hpLint = {};
	}
	const float previousVitality = bars.damageTrail.vitality;
	const float previousDamage = bars.damageTrail.damage;
	const bool hit = bars.damageTrail.Update(hpFraction, deltaTime, actorChanged);
	if (hit && bars.lastHitPoints >= 0.0f) {
		hud.TriggerHPShake(bars.lastHitPoints - actorData.hitPoints);
	}
	bars.lastHitPoints = actorData.hitPoints;
	if (bars.damageTrail.damage != previousDamage) {
		hud.SetHPDamageAmount(bars.damageTrail.damage);
	}
	if (bars.damageTrail.vitality != previousVitality) {
		hud.SetHPVitalityAmount(bars.damageTrail.vitality);
	}

	const auto reviveProgress = CrimsonRevive::GetDisplayedProgress(playerIndex);
	bars.hpLint.Update(actorData.hitPoints, deltaTime, !reviveProgress);
	hud.SetHPLintMix(bars.hpLint.mix);
	if (reviveProgress) {
		hud.SetHPReviveFill(*reviveProgress);
	} else {
		hud.ClearHPReviveFill();
	}
}

static void DanteHUD2UpdateFromActor(DanteHUD2Instance& instance, int view, byte8* actorAddr) {
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(actorAddr);

	const bool cloneActive = mainActorData.cloneActorBaseAddr &&
		(mainActorData.doppelganger || mainActorData.cloneStatus == CLONE_STATUS::ACTIVE);
	instance.hud->SetDoppelgangerDelay(cloneActive, mainActorData.cloneRate);
	if (InGame() && !g_inGUIPause && !g_inGameCutscene) {
		const bool quicksilverActive = mainActorData.quicksilver && mainActorData.quicksilverStage == QUICKSILVER_STAGE::ON;
		const float clockSpeed = quicksilverActive ? activeCrimsonGameplay.Cheats.Speed.quicksilverEnemy : GetCurrentGameSpeed();
		instance.hud->AdvanceQuicksilverClock(static_cast<double>(CrimsonClock::DeltaTime()) * clockSpeed);
	}

	const int displayStyle = CrimsonDarkslayer::GetDisplayStyle(mainActorData);
	if (displayStyle != instance.lastAppliedStyle) {
		instance.lastAppliedStyle = displayStyle;
		instance.hud->SetActiveStyle(MapGameStyleToHUD(displayStyle));
	}

	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	instance.hud->SetStyleInitialsVisible(HUD::Dante::Style_t::Quicksilver,
		sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::QUICKSILVER]);
	instance.hud->SetStyleInitialsVisible(HUD::Dante::Style_t::Doppleganger,
		sessionData.weaponAndStyleUnlocks[WEAPONANDSTYLEUNLOCKS::DOPPELGANGER]);
	instance.hud->SetStyleInitialsVisible(HUD::Dante::Style_t::Darkslayer, CrimsonDarkslayer::IsEnabled());

	// Quicksilver, Doppelganger and Darkslayer have no style exp, full bar, no level number
	const bool hasStyleExp = mainActorData.style != STYLE::QUICKSILVER && mainActorData.style != STYLE::DOPPELGANGER &&
		displayStyle != STYLE_DISPLAY::DANTE_DARKSLAYER;
	instance.hud->SetStyleLevelVisible(hasStyleExp);

	// Level 4 is the bought modded-moves unlock on top of a maxed style, same as Crimson HUD 1.0's diamonds.
	const auto& unlocks = ExpConfig::missionExpDataDante.unlocks;
	const bool styleLevel4 = mainActorData.styleLevel >= 2 && (
		(mainActorData.style == STYLE::SWORDMASTER && unlocks[UNLOCK_DANTE::SWORDMASTER_MODDED_MOVES]) ||
		(mainActorData.style == STYLE::TRICKSTER && unlocks[UNLOCK_DANTE::TRICKSTER_MODDED_MOVES]) ||
		(mainActorData.style == STYLE::ROYALGUARD && unlocks[UNLOCK_DANTE::ROYALGUARD_MODDED_MOVES]) ||
		(mainActorData.style == STYLE::GUNSLINGER && unlocks[UNLOCK_DANTE::GUNSLINGER_MODDED_MOVES]));
	const size_t displayedStyleLevel = styleLevel4 ? 4
		: (std::min)(static_cast<size_t>(mainActorData.styleLevel) + 1, static_cast<size_t>(3));
	if (displayedStyleLevel != instance.lastStyleLevel) {
		instance.lastStyleLevel = static_cast<uint32>(displayedStyleLevel);
		instance.hud->SetActiveStyleLevel(displayedStyleLevel);
	}
	const float styleExpMax = mainActorData.styleLevel == 0 ? 30000.0f : 99999.0f;
	const float styleExpFill = (!hasStyleExp || mainActorData.styleLevel >= 2)
		? 1.0f
		: (std::max)(0.0f, mainActorData.styleExpPoints) / styleExpMax;
	if (styleExpFill != instance.lastStyleExpFill) {
		instance.lastStyleExpFill = styleExpFill;
		instance.hud->SetActiveStyleExpFillAmount(styleExpFill);
	}

	// Dante always draws straight HP bars, flush stacked; Vergil's HUD keeps the slanted ones.
	instance.hud->SetStraightHPBars(true);

	CrimsonHUD2UpdateBars(instance, *instance.hud, mainActorData, actorAddr, static_cast<uint8>(view < 0 ? 0 : view));

	// Royalguard gauge holds 3000 release damage per Royalguard level.
	const size_t royalguardLevel = (std::min)(static_cast<size_t>(heldStyleExpDataDante.missionStyleLevels[STYLE::ROYALGUARD]) + 1, static_cast<size_t>(3));
	if (royalguardLevel != instance.lastRoyalguardLevel) {
		instance.lastRoyalguardLevel = royalguardLevel;
		instance.hud->SetRGGaugeLevel(royalguardLevel);
	}

	const float royalguardFraction = (std::min)(mainActorData.royalguardReleaseDamage / (3000.0f * royalguardLevel), 1.0f);
	if (royalguardFraction != instance.lastRoyalguardFill) {
		instance.lastRoyalguardFill = royalguardFraction;
		instance.hud->SetRGGuageAmount(royalguardFraction);
	}
}

static void VergilHUD2UpdateFromActor(VergilHUD2Instance& instance, int view, byte8* actorAddr) {
	auto& mainActorData = *reinterpret_cast<PlayerActorData*>(actorAddr);
	HUD::Vergil::VergilHUD2& hud = *instance.hud;

	using HUDStyle = HUD::Vergil::Style_t;
	hud.SetActiveStyle(mainActorData.style == STYLE::QUICKSILVER ? HUDStyle::Quicksilver
		: mainActorData.style == STYLE::DOPPELGANGER ? HUDStyle::Doppleganger : HUDStyle::Darkslayer);

	// Same rules as Dante's: Quicksilver and Doppelganger have no style exp. Dark Slayer tops out at level 3 for now,
	// the HUD already takes level 4 if Vergil gets one to buy.
	const bool hasStyleExp = mainActorData.style != STYLE::QUICKSILVER && mainActorData.style != STYLE::DOPPELGANGER;
	hud.SetStyleLevelVisible(hasStyleExp);

	hud.SetActiveStyleLevel((std::min)(static_cast<size_t>(mainActorData.styleLevel) + 1, static_cast<size_t>(3)));
	const float styleExpMax = mainActorData.styleLevel == 0 ? 30000.0f : 99999.0f;
	hud.SetActiveStyleExpFillAmount((!hasStyleExp || mainActorData.styleLevel >= 2)
		? 1.0f
		: (std::max)(0.0f, mainActorData.styleExpPoints) / styleExpMax);

	CrimsonHUD2UpdateBars(instance, hud, mainActorData, actorAddr, static_cast<uint8>(view < 0 ? 0 : view));

	const auto& doppel = crimsonPlayer[view < 0 ? 0 : view].vergilDoppelganger;
	const bool mirageEnabled = activeCrimsonGameplay.Gameplay.Vergil.mirageTrigger;
	hud.SetMirageGaugeVisible(mirageEnabled);
	hud.SetMirageFill(doppel.maxMiragePoints > 0.0f
		? (std::clamp)(doppel.miragePoints / doppel.maxMiragePoints, 0.0f, 1.0f) : 0.0f);
	hud.SetMirageReady(mirageEnabled && !mainActorData.doppelganger && doppel.miragePoints > 0 && doppel.cooldownTime <= 0);

	// activationDirection: 0 haste (right), 1 medium (up), 2 max (left).
	HUD::Vergil::DoppelDelay_t delay = HUD::Vergil::DoppelDelay_t::SIZE;
	if (mainActorData.doppelganger) {
		switch (doppel.activationDirection) {
		case 0: delay = HUD::Vergil::DoppelDelay_t::Right; break;
		case 1: delay = HUD::Vergil::DoppelDelay_t::Top; break;
		case 2: delay = HUD::Vergil::DoppelDelay_t::Left; break;
		default: break;
		}
	}
	hud.SetActiveDoppelDelay(delay);
}

#pragma endregion

}