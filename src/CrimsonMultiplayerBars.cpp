#include "CrimsonMultiplayerBars.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "Config.hpp"
#include "Core/GUI.hpp"
#include "CrimsonClock.hpp"
#include "CrimsonConfig.hpp"
#include "CrimsonDarkslayer.hpp"
#include "CrimsonRevive.hpp"
#include "CrimsonUtil.hpp"
#include "Global.hpp"
#include "ImGuiExtra.hpp"
#include "imgui_internal.h"
#include "UI/DanteHUD2HardcodedData.hpp"
#include "UI/HUD2DamageTrail.hpp"
#include "UI/HUD2HealthLint.hpp"
#include "UI/Texture2DD3D11.hpp"
#include "UI/WeaponWheelAtlasData.hpp"
#include "Vars.hpp"

#include "stb_image.h"

namespace CrimsonMultiplayerBars {

namespace {

namespace Atlas = WW::Atlas;
namespace CompassLetters = HUD::Dante::HC::CompassLetters;

constexpr const char* kAtlasPath = R"(Crimson\assets\crimsonhud\hud2_atlases\atlas2.png)";
constexpr const char* kStyleAtlasPath = R"(Crimson\assets\crimsonhud\hud2_atlases\atlas1.png)";

// ImGui samples with wrap + mips, a wide clear border keeps far mips from bleeding the opposite edge in
constexpr int ATLAS_PAD = 64;
constexpr int HUD2_ATLAS_SIZE = 4096;
// 8px clear border around isolated weapon crops keeps their mip chain clean.
constexpr int WEAPON_ATLAS_PAD = 8;

struct AtlasRect {
	int left;
	int top;
	int right;
	int bottom;
};

enum AtlasSprite {
	ATLAS_FRAME,
	ATLAS_FILL_HP,
	ATLAS_BG_HP,
	ATLAS_FILL_DT,
	ATLAS_BG_DT,
	ATLAS_ICON,
	ATLAS_HIGHLIGHT,
	ATLAS_COUNT,
};

constexpr AtlasRect ATLAS_RECTS[ATLAS_COUNT] = {
	{ 24, 564, 1360, 725 },    // Frame
	{ 24, 742, 1335, 829 },    // FillHP
	{ 1352, 742, 2663, 829 },  // BgHP
	{ 24, 846, 1335, 904 },    // FillDT
	{ 1352, 846, 2663, 905 },  // BgDT
	{ 2680, 564, 3194, 1079 }, // Icon
	{ 3211, 564, 3275, 805 },  // Highlight
};

// Style letters, the colored ones in atlas1.
enum StyleSprite {
	STYLE_S,
	STYLE_G,
	STYLE_T,
	STYLE_R,
	STYLE_QS,
	STYLE_DG,
	STYLE_DS,
	STYLE_COUNT,
};

constexpr AtlasRect STYLE_RECTS[STYLE_COUNT] = {
	{ 581, 994, 877, 1310 },  // Swordmaster
	{ 3769, 559, 4017, 875 }, // Gunslinger
	{ 894, 994, 1172, 1310 }, // Trickster
	{ 323, 994, 564, 1310 },  // Royalguard
	{ 24, 994, 306, 1310 },   // Quicksilver
	{ 3160, 559, 3440, 875 }, // Doppelganger
	{ 3457, 559, 3752, 875 }, // Darkslayer
};

enum MeleeIcon {
	MELEE_REBELLION_AWAKENED,
	MELEE_REBELLION_DORMANT,
	MELEE_FORCE_EDGE_DANTE,
	MELEE_CERBERUS,
	MELEE_AGNI_RUDRA,
	MELEE_NEVAN,
	MELEE_BEOWULF,
	MELEE_YAMATO,
	MELEE_FORCE_EDGE_VERGIL,
	MELEE_COUNT,
};

enum RangedIcon {
	RANGED_EBONY_IVORY,
	RANGED_SHOTGUN,
	RANGED_ARTEMIS,
	RANGED_SPIRAL,
	RANGED_KALINA,
	RANGED_COUNT,
};

constexpr Atlas::SpriteId MELEE_ICON_SPRITES[MELEE_COUNT] = {
	Atlas::SpriteId::RebellionAwakenedActive,
	Atlas::SpriteId::RebellionDormantActive,
	Atlas::SpriteId::ForceEdgeActive,
	Atlas::SpriteId::CerberusActive,
	Atlas::SpriteId::AgniRudraActive,
	Atlas::SpriteId::NevanActive,
	Atlas::SpriteId::BeowulfActive,
	Atlas::SpriteId::YamatoActive,
	Atlas::SpriteId::YamatoForceEdgeActive,
};

constexpr Atlas::SpriteId RANGED_ICON_SPRITES[RANGED_COUNT] = {
	Atlas::SpriteId::EbonyIvoryActive,
	Atlas::SpriteId::ShotgunActive,
	Atlas::SpriteId::ArtemisActive,
	Atlas::SpriteId::SpiralActive,
	Atlas::SpriteId::KalinaActive,
};

constexpr const char* MELEE_ICON_NAMES[MELEE_COUNT] = {
	"Rebellion (awakened)",
	"Rebellion (dormant)",
	"Force Edge (Dante)",
	"Cerberus",
	"Agni & Rudra",
	"Nevan",
	"Beowulf",
	"Yamato",
	"Force Edge (Vergil)",
};

constexpr const char* RANGED_ICON_NAMES[RANGED_COUNT] = {
	"Ebony & Ivory",
	"Shotgun",
	"Artemis",
	"Spiral",
	"Kalina Ann",
};

constexpr const char* PLAYER_LABELS[PLAYER_COUNT] = { "1P", "2P", "3P", "4P" };

// Frame sprite proportions.
constexpr float FRAME_ASPECT = 161.0f / 1336.0f;

struct Sprite {
	std::unique_ptr<Texture2DD3D11> texture;
	ImVec2 uv0 = ImVec2(0, 0);
	ImVec2 uv1 = ImVec2(1, 1);
	ImVec2 canvasUv0 = ImVec2(0, 0);
	ImVec2 canvasUv1 = ImVec2(1, 1);
	float width = 0.0f;
	float height = 0.0f;
};

Sprite s_Atlas[ATLAS_COUNT];
Sprite s_Styles[STYLE_COUNT];
Sprite s_DamageHP;
Sprite s_QuicksilverSelected;
Sprite s_HandSelected;
Sprite s_DoppelgangerSelected;
Sprite s_DoppelgangerOrbs[IM_ARRAYSIZE(CompassLetters::DoppelgangerOrbs)];
Sprite s_DoppelgangerIdle;
Sprite s_DoppelgangerGlow;
Sprite s_DarkslayerSelected;
Sprite s_SlashSelected;

Sprite s_LintTint;
Sprite s_LintWhite;
Sprite s_IdleLints[2];
Sprite s_BossIdleLints[2];
Sprite s_TintedIdleLints[2];

struct WorldBarLint {
	const PlayerActorData* actor = nullptr;
	int frame = -1;
	HUD2HealthLint::Fade fade;
};
WorldBarLint s_WorldBarLints[PLAYER_COUNT];

struct WorldBarHealth {
	const PlayerActorData* actor = nullptr;
	int frame = -1;
	HUD2DamageTrail::State damageTrail;
};
WorldBarHealth s_WorldBarHealth[PLAYER_COUNT];
double s_QuicksilverClock[PLAYER_COUNT] = {};
int s_QuicksilverClockFrame[PLAYER_COUNT] = { -1, -1, -1, -1 };
bool s_ClassicStyleLetters = false;
bool s_ClassicDarkslayerLetter = false;

// Glow_HP_Straight, the glow at the end of the HP bar.
constexpr AtlasRect LINT_RECT = { 1374, 2120, 1588, 2206 };

Sprite s_Melee[MELEE_COUNT];
Sprite s_Ranged[RANGED_COUNT];

// Sizes in pixels at 1080p, the fractions are of the frame sprite.
struct BarsLayout {
	float barWidth = 255.0f;
	float yOffset = 45.0f;

	float distanceReference = 20.0f;
	float distanceMin = 0.35f;
	float distanceMax = 1.4f;

	float blockX = 0.02041f;
	float blockW = 0.9813f;
	float hpY = 0.0497f;
	float hpH = 0.540f;
	float dtFillY = 0.596f;
	float dtFillH = 0.360f;
	float dtBgY = 0.590f;
	float dtBgH = 0.366f;
	float fillX0 = 0.0187f;
	float fillX1 = 0.978f;
	float lintWidth = 1.0f;
	float lintAlpha = 1.0f;

	float iconDiameter = 0.296f;
	float iconOffsetX = 0.161f;
	float iconInnerScale = 0.84f;
	float iconOverlayAlpha = 0.35f;
	float iconLabelScale = 0.45f;

	float nameSize = 0.10f;
	float nameX = 0.04f;
	float highlightWidth = 1.0f;
	float highlightHeight = 1.4f;
	float highlightAlpha = 0.9f;

	float styleHeight = 0.17f;

	float weaponLength = 0.339f;
	float meleeAngles[MELEE_COUNT] = { -143.0f, -143.0f, -143.0f, 0.0f, -18.0f, -39.0f, -4.0f, 26.0f, 0.0f };
	float rangedAngles[RANGED_COUNT] = { 13.0f, 7.0f, 35.0f, 35.0f, 35.0f };
	float meleeOffsetX = 0.097f;
	float meleeOffsetY = 0.107f;
	float rangedOffsetX = -0.153f;
	float rangedOffsetY = 0.107f;
	float weaponFadeTime = 0.0f;

	float wheelHeight = 2.0f;
};

BarsLayout s_Layout;

struct BarGeometry {
	float pixelScale = 1.0f;
	float frameWidth = 0.0f;
	float frameHeight = 0.0f;
	ImVec2 frameMin = ImVec2(0, 0);
	ImVec2 frameMax = ImVec2(0, 0);
	ImVec2 iconCenter = ImVec2(0, 0);
	float iconDiameter = 0.0f;
	float nameSize = 0.0f;
};

BarGeometry MakeGeometry(const ImVec2& anchor, float pixelScale) {
	const BarsLayout& layout = s_Layout;

	BarGeometry geometry;
	geometry.pixelScale = pixelScale;
	geometry.frameWidth = layout.barWidth * pixelScale;
	geometry.frameHeight = geometry.frameWidth * FRAME_ASPECT;
	geometry.frameMin = ImVec2(anchor.x - geometry.frameWidth * 0.5f, anchor.y - layout.yOffset * pixelScale - geometry.frameHeight);
	geometry.frameMax = ImVec2(anchor.x + geometry.frameWidth * 0.5f, anchor.y - layout.yOffset * pixelScale);
	geometry.iconDiameter = geometry.frameWidth * layout.iconDiameter;
	geometry.iconCenter = ImVec2(geometry.frameMin.x - geometry.frameWidth * layout.iconOffsetX, geometry.frameMin.y);
	geometry.nameSize = geometry.frameWidth * layout.nameSize;
	return geometry;
}

float DistanceFactor(int distanceClamped) {
	if (distanceClamped <= 0) {
		return s_Layout.distanceMax;
	}
	return CrimsonUtil::sexy_clamp(s_Layout.distanceReference / static_cast<float>(distanceClamped), s_Layout.distanceMin, s_Layout.distanceMax);
}

float Clamp01(float value) {
	return CrimsonUtil::sexy_clamp(value, 0.0f, 1.0f);
}

ImU32 Tint(const ImVec4& color, float alpha = 1.0f) {
	return ImGui::GetColorU32(ImVec4(color.x, color.y, color.z, color.w * alpha));
}

void AddSpriteUv(ImDrawList* drawList, const Sprite& sprite, const ImVec2& min, const ImVec2& max, ImU32 color,
	const ImVec2& uvMin, const ImVec2& uvMax) {
	if (!drawList || !sprite.texture || !sprite.texture->IsValid()) {
		return;
	}
	drawList->AddImage(sprite.texture->GetTexture(), min, max, uvMin, uvMax, color);
}

// Sprites draw through their inner UVs, the crop padding stays unused.
void AddSprite(ImDrawList* drawList, const Sprite& sprite, const ImVec2& min, const ImVec2& max, ImU32 color) {
	AddSpriteUv(drawList, sprite, min, max, color, sprite.uv0, sprite.uv1);
}

// Partial bars keep the sprite's own rounded left cap and cut the right end through the UVs.
void AddFillSprite(ImDrawList* drawList, const Sprite& sprite, float left, float width, float right, float top, float height, ImU32 color) {
	if (!drawList || !sprite.texture || !sprite.texture->IsValid() || width <= 0.0f) {
		return;
	}
	const float clippedRight = ImMin(right, left + width);
	if (clippedRight <= left) {
		return;
	}
	const float uRight = ImLerp(sprite.uv0.x, sprite.uv1.x, (clippedRight - left) / width);
	AddSpriteUv(drawList, sprite, ImVec2(left, top), ImVec2(clippedRight, top + height), color,
		ImVec2(sprite.uv0.x, sprite.uv0.y), ImVec2(uRight, sprite.uv1.y));
}

// Glow at the right end of a fill, clipped so it never shows past the start of the bar.
void DrawFillLint(ImDrawList* drawList, float fillLeft, float fillRight, float top, float height, ImU32 color) {
	if (!drawList || fillRight <= fillLeft || height <= 0.0f) {
		return;
	}

	const Sprite& tint = s_LintTint;
	const Sprite& white = s_LintWhite;
	if (!tint.texture || !tint.texture->IsValid() || !white.texture || !white.texture->IsValid() || tint.height <= 0.0f) {
		return;
	}

	const float width = height * (tint.width / tint.height) * s_Layout.lintWidth;
	if (width <= 0.0f) {
		return;
	}

	const float unclippedLeft = fillRight - width;
	const float left = ImMax(unclippedLeft, fillLeft);
	if (left >= fillRight) {
		return;
	}
	const float fraction = (left - unclippedLeft) / width;

	const int alpha = (int)(static_cast<float>((color >> IM_COL32_A_SHIFT) & 0xFF) * s_Layout.lintAlpha);
	const ImU32 tintColor = (color & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha) << IM_COL32_A_SHIFT);

	const ImVec2 min(left, top);
	const ImVec2 max(fillRight, top + height);
	AddSpriteUv(drawList, tint, min, max, tintColor,
		ImVec2(ImLerp(tint.uv0.x, tint.uv1.x, fraction), tint.uv0.y), tint.uv1);
	AddSpriteUv(drawList, white, min, max, IM_COL32(255, 255, 255, alpha),
		ImVec2(ImLerp(white.uv0.x, white.uv1.x, fraction), white.uv0.y), white.uv1);
}

void AddRotatedSprite(ImDrawList* drawList, const Sprite& sprite, const ImVec2& center, float size, float radians, ImU32 color) {
	if (!drawList || !sprite.texture || !sprite.texture->IsValid() || size <= 0.0f) {
		return;
	}

	const float cosine = std::cos(radians);
	const float sine = std::sin(radians);
	const float left = (sprite.canvasUv0.x - 0.5f) * size;
	const float top = (sprite.canvasUv0.y - 0.5f) * size;
	const float right = (sprite.canvasUv1.x - 0.5f) * size;
	const float bottom = (sprite.canvasUv1.y - 0.5f) * size;
	auto rotate = [&](float x, float y) {
		return ImVec2(center.x + x * cosine - y * sine, center.y + x * sine + y * cosine);
	};

	drawList->AddImageQuad(sprite.texture->GetTexture(),
		rotate(left, top), rotate(right, top), rotate(right, bottom), rotate(left, bottom),
		sprite.uv0, ImVec2(sprite.uv1.x, sprite.uv0.y), sprite.uv1, ImVec2(sprite.uv0.x, sprite.uv1.y), color);
}

void DrawCompassLayer(ImDrawList* drawList, const Sprite& sprite, const CompassLetters::Layer& layer,
	const glm::vec2& layerCenter, const ImVec2& center, float scale) {
	if (!sprite.texture || !sprite.texture->IsValid()) {
		return;
	}
	AddSprite(drawList, sprite,
		ImVec2(center.x + (layer.crop.x - layerCenter.x) * scale, center.y + (layer.crop.y - layerCenter.y) * scale),
		ImVec2(center.x + (layer.crop.z - layerCenter.x) * scale, center.y + (layer.crop.w - layerCenter.y) * scale),
		IM_COL32_WHITE);
}

void DrawCompassHand(ImDrawList* drawList, const Sprite& sprite, const CompassLetters::Layer& layer,
	double clock, const ImVec2& center, float scale) {
	if (!sprite.texture || !sprite.texture->IsValid()) {
		return;
	}
	const glm::vec2& pivot = CompassLetters::QuicksilverPivot;
	const glm::vec2& layerCenter = CompassLetters::QuicksilverCenter;
	const ImVec2 pivotPos(center.x + (pivot.x - layerCenter.x) * scale, center.y + (pivot.y - layerCenter.y) * scale);
	const float angle = static_cast<float>(CompassLetters::ClockHandSteps(clock) * (6.283185307179586 / 60.0));
	const float cosine = std::cos(angle);
	const float sine = std::sin(angle);
	auto corner = [&](float x, float y) {
		const float dx = (x - pivot.x) * scale;
		const float dy = (y - pivot.y) * scale;
		return ImVec2(pivotPos.x + dx * cosine - dy * sine, pivotPos.y + dx * sine + dy * cosine);
	};
	drawList->AddImageQuad(sprite.texture->GetTexture(),
		corner(layer.crop.x, layer.crop.y), corner(layer.crop.z, layer.crop.y),
		corner(layer.crop.z, layer.crop.w), corner(layer.crop.x, layer.crop.w),
		sprite.uv0, ImVec2(sprite.uv1.x, sprite.uv0.y), sprite.uv1, ImVec2(sprite.uv0.x, sprite.uv1.y), IM_COL32_WHITE);
}

struct WeaponFade {
	int current = -1;
	int previous = -1;
	float progress = 1.0f;
};

WeaponFade s_MeleeFade[PLAYER_COUNT];
WeaponFade s_RangedFade[PLAYER_COUNT];

void UpdateWeaponFade(WeaponFade& fade, int icon) {
	if (icon == fade.current) {
		if (fade.progress < 1.0f) {
			const float step = s_Layout.weaponFadeTime > 0.0f ? ImGui::GetIO().DeltaTime / s_Layout.weaponFadeTime : 1.0f;
			fade.progress = ImMin(1.0f, fade.progress + step);
		}
		return;
	}

	fade.previous = fade.current >= 0 ? fade.current : -1;
	fade.current = icon;
	fade.progress = fade.previous >= 0 ? 0.0f : 1.0f;
}

void DrawWeapon(const WeaponFade& fade, ImDrawList* drawList, const Sprite* sprites, const float* angles,
	const ImVec2& center, float size) {
	auto draw = [&](int index, float alpha) {
		AddRotatedSprite(drawList, sprites[index], center, size, angles[index] * 3.14159265f / 180.0f,
			IM_COL32(255, 255, 255, (int)(255.0f * alpha)));
	};

	if (fade.progress < 1.0f && fade.previous >= 0) {
		draw(fade.previous, 1.0f - fade.progress);
	}
	if (fade.current >= 0) {
		draw(fade.current, (fade.progress < 1.0f && fade.previous >= 0) ? fade.progress : 1.0f);
	}
}

int MeleeIconFor(const PlayerActorData& actorData, const CharacterData& characterData, bool unlockDevilTrigger) {
	if (characterData.meleeWeaponIndex >= MELEE_WEAPON_COUNT) {
		return -1;
	}
	const uint8 weapon = characterData.meleeWeapons[characterData.meleeWeaponIndex];

	switch (actorData.character) {
	case CHARACTER::DANTE:
		switch (weapon) {
		case WEAPON::REBELLION:
			if (characterData.sparda) {
				return MELEE_FORCE_EDGE_DANTE;
			}
			return unlockDevilTrigger ? MELEE_REBELLION_AWAKENED : MELEE_REBELLION_DORMANT;
		case WEAPON::CERBERUS:
			return MELEE_CERBERUS;
		case WEAPON::AGNI_RUDRA:
			return MELEE_AGNI_RUDRA;
		case WEAPON::NEVAN:
			return MELEE_NEVAN;
		case WEAPON::BEOWULF_DANTE:
			return MELEE_BEOWULF;
		default:
			return -1;
		}
	case CHARACTER::VERGIL:
		switch (weapon) {
		case WEAPON::YAMATO_VERGIL:
			return MELEE_YAMATO;
		case WEAPON::BEOWULF_VERGIL:
			return MELEE_BEOWULF;
		case WEAPON::YAMATO_FORCE_EDGE:
			return MELEE_FORCE_EDGE_VERGIL;
		default:
			return -1;
		}
	default:
		return -1;
	}
}

int RangedIconFor(const PlayerActorData& actorData, const CharacterData& characterData) {
	// Vergil has no guns.
	if (actorData.character != CHARACTER::DANTE || characterData.rangedWeaponIndex >= RANGED_WEAPON_COUNT) {
		return -1;
	}

	switch (characterData.rangedWeapons[characterData.rangedWeaponIndex]) {
	case WEAPON::EBONY_IVORY:
		return RANGED_EBONY_IVORY;
	case WEAPON::SHOTGUN:
		return RANGED_SHOTGUN;
	case WEAPON::ARTEMIS:
		return RANGED_ARTEMIS;
	case WEAPON::SPIRAL:
		return RANGED_SPIRAL;
	case WEAPON::KALINA_ANN:
		return RANGED_KALINA;
	default:
		return -1;
	}
}

int StyleSpriteFor(const PlayerActorData& actorData) {
	if (actorData.character != CHARACTER::DANTE) {
		return -1;
	}

	switch (CrimsonDarkslayer::GetDisplayStyle(const_cast<PlayerActorData&>(actorData))) {
	case STYLE::SWORDMASTER: return STYLE_S;
	case STYLE::GUNSLINGER: return STYLE_G;
	case STYLE::TRICKSTER: return STYLE_T;
	case STYLE::ROYALGUARD: return STYLE_R;
	case STYLE::QUICKSILVER: return STYLE_QS;
	case STYLE::DOPPELGANGER: return STYLE_DG;
	case STYLE_DISPLAY::DANTE_DARKSLAYER: return STYLE_DS;
	default: return -1;
	}
}

void GroupBounds(const BarGeometry& geometry, float& minX, float& minY, float& maxX, float& maxY) {
	const BarsLayout& layout = s_Layout;

	minX = geometry.frameMin.x - geometry.frameWidth * (layout.iconOffsetX + layout.iconDiameter * 0.5f);
	maxX = geometry.frameMax.x;
	minY = geometry.frameMin.y - geometry.frameWidth * (std::max)(layout.nameSize * layout.highlightHeight, layout.styleHeight);
	maxY = geometry.frameMax.y;

	const float weaponHalf = geometry.frameWidth * layout.weaponLength * 0.70710678f;
	const float meleeX = geometry.iconCenter.x + geometry.frameWidth * layout.meleeOffsetX;
	const float meleeY = geometry.iconCenter.y + geometry.frameWidth * layout.meleeOffsetY;
	const float rangedX = geometry.iconCenter.x + geometry.frameWidth * layout.rangedOffsetX;
	const float rangedY = geometry.iconCenter.y + geometry.frameWidth * layout.rangedOffsetY;
	minX = ImMin(minX, ImMin(meleeX, rangedX) - weaponHalf);
	maxX = ImMax(maxX, ImMax(meleeX, rangedX) + weaponHalf);
	minY = ImMin(minY, ImMin(meleeY, rangedY) - weaponHalf);
	maxY = ImMax(maxY, ImMax(meleeY, rangedY) + weaponHalf);
}

// The lint is green with a white hot spot. Split it so the bar tints the color and keeps the white.
void LintTintFilter(unsigned char* pixel) {
	const unsigned char brightest = (std::max)({ pixel[0], pixel[1], pixel[2] });
	const unsigned char darkest = (std::min)({ pixel[0], pixel[1], pixel[2] });
	pixel[0] = pixel[1] = pixel[2] = 255;
	pixel[3] = static_cast<unsigned char>(pixel[3] * (brightest - darkest) / 255);
}

void LintWhiteFilter(unsigned char* pixel) {
	const unsigned char darkest = (std::min)({ pixel[0], pixel[1], pixel[2] });
	pixel[0] = pixel[1] = pixel[2] = 255;
	pixel[3] = static_cast<unsigned char>(pixel[3] * darkest / 255);
}

void IdleBossFilter(unsigned char* pixel) {
	float hue, saturation, value;
	ImGui::ColorConvertRGBtoHSV(pixel[0] / 255.0f, pixel[1] / 255.0f, pixel[2] / 255.0f, hue, saturation, value);
	hue = hue - 0.304f;
	if (hue < 0.0f) hue += 1.0f;
	float red, green, blue;
	ImGui::ColorConvertHSVtoRGB(hue, saturation, value, red, green, blue);
	pixel[0] = static_cast<unsigned char>(red * 255.0f + 0.5f);
	pixel[1] = static_cast<unsigned char>(green * 255.0f + 0.5f);
	pixel[2] = static_cast<unsigned char>(blue * 255.0f + 0.5f);
}

void IdleGrayscaleFilter(unsigned char* pixel) {
	const unsigned char value = (std::max)({ pixel[0], pixel[1], pixel[2] });
	pixel[0] = pixel[1] = pixel[2] = value;
}

using PixelFilter = void (*)(unsigned char* pixel);

void LoadAtlasSprite(Sprite& sprite, const AtlasRect& rect, const unsigned char* atlas, int atlasWidth, int atlasHeight,
	ID3D11Device* pd3dDevice, PixelFilter filter = nullptr, int pad = ATLAS_PAD) {
	const int spriteWidth = rect.right - rect.left;
	const int spriteHeight = rect.bottom - rect.top;
	if (spriteWidth <= 0 || spriteHeight <= 0 || rect.left < 0 || rect.top < 0 || rect.right > atlasWidth || rect.bottom > atlasHeight) {
		Log("[CrimsonMultiplayerBars] Invalid atlas rect L%d T%d R%d B%d for %dx%d atlas",
			rect.left, rect.top, rect.right, rect.bottom, atlasWidth, atlasHeight);
		return;
	}

	const int cropWidth = spriteWidth + pad * 2;
	const int cropHeight = spriteHeight + pad * 2;

	std::vector<unsigned char> pixels(static_cast<size_t>(cropWidth) * cropHeight * 4, 0);
	for (int y = 0; y < spriteHeight; y++) {
		unsigned char* row = pixels.data() + (static_cast<size_t>(y + pad) * cropWidth + pad) * 4;
		std::memcpy(row, atlas + (static_cast<size_t>(rect.top + y) * atlasWidth + rect.left) * 4,
			static_cast<size_t>(spriteWidth) * 4);
		if (filter) {
			for (int x = 0; x < spriteWidth; x++) {
				filter(row + static_cast<size_t>(x) * 4);
			}
		}
	}

	sprite.uv0 = ImVec2(static_cast<float>(pad) / cropWidth, static_cast<float>(pad) / cropHeight);
	sprite.uv1 = ImVec2(static_cast<float>(pad + spriteWidth) / cropWidth, static_cast<float>(pad + spriteHeight) / cropHeight);
	sprite.width = static_cast<float>(spriteWidth);
	sprite.height = static_cast<float>(spriteHeight);
	sprite.texture = std::make_unique<Texture2DD3D11>(pixels.data(), cropWidth, cropHeight, pd3dDevice);
	if (!sprite.texture->IsValid()) {
		Log("[CrimsonMultiplayerBars] Failed to create atlas crop texture %dx%d: %s",
			cropWidth, cropHeight, sprite.texture->GetLastError().c_str());
	}
}


unsigned char* DecodeAtlasPage(const char* path, int expectedSize, int& width, int& height) {
	width = 0;
	height = 0;
	unsigned char* pixels = stbi_load(path, &width, &height, nullptr, 4);
	if (!pixels) {
		const char* reason = stbi_failure_reason();
		Log("[CrimsonMultiplayerBars] Failed to decode '%s': %s", path, reason ? reason : "unknown");
		return nullptr;
	}
	if (width <= 0 || height <= 0 || width != expectedSize || height != expectedSize) {
		Log("[CrimsonMultiplayerBars] Invalid atlas dimensions %dx%d for '%s', expected %dx%d",
			width, height, path, expectedSize, expectedSize);
		stbi_image_free(pixels);
		return nullptr;
	}
	return pixels;
}

void LoadWeaponAtlasSprite(Sprite& sprite, Atlas::SpriteId id, const unsigned char* atlas, int atlasWidth, int atlasHeight,
	ID3D11Device* pd3dDevice) {
	const Atlas::Region& region = Atlas::Get(id);
	const AtlasRect rect{ region.left, region.top, region.right, region.bottom };
	LoadAtlasSprite(sprite, rect, atlas, atlasWidth, atlasHeight, pd3dDevice, nullptr, WEAPON_ATLAS_PAD);
	sprite.canvasUv0 = ImVec2(
		static_cast<float>(region.sourceLeft) / region.sourceWidth,
		static_cast<float>(region.sourceTop) / region.sourceHeight);
	sprite.canvasUv1 = ImVec2(
		static_cast<float>(region.sourceLeft + (region.right - region.left)) / region.sourceWidth,
		static_cast<float>(region.sourceTop + (region.bottom - region.top)) / region.sourceHeight);
}
} // namespace

bool DrawIdleLint(ImDrawList* drawList, float fillLeft, float fillRight, float top, float height, float widthScale,
	ImVec4 tint, ImVec4 tip, float opacity, IdleLintColor color) {
	const int variant = HUD2HealthLint::idleVariant;
	const Sprite& sprite = color == IdleLintColor::Boss ? s_BossIdleLints[variant] :
		color == IdleLintColor::Tint ? s_TintedIdleLints[variant] : s_IdleLints[variant];
	if (!sprite.texture || !sprite.texture->IsValid() || sprite.height <= 0.0f) return false;
	const float width = height * (sprite.width / sprite.height) * widthScale;
	if (!drawList || fillRight <= fillLeft || width <= 0.0f || opacity <= 0.0f) return true;
	const float unclippedLeft = fillRight - width;
	const float left = ImMax(fillLeft, unclippedLeft);
	const float fraction = (left - unclippedLeft) / width;
	const int firstVertex = drawList->VtxBuffer.Size;
	AddSpriteUv(drawList, sprite, ImVec2(left, top), ImVec2(fillRight, top + height), Tint(tip, opacity),
		ImVec2(ImLerp(sprite.uv0.x, sprite.uv1.x, fraction), sprite.uv0.y), sprite.uv1);
	ImGui::ShadeVertsLinearColorGradientKeepAlpha(drawList, firstVertex, drawList->VtxBuffer.Size,
		ImVec2(unclippedLeft, top), ImVec2(fillRight, top), Tint(tint), Tint(tip));
	return true;
}

void InitTextures(ID3D11Device* pd3dDevice) {
	if (!pd3dDevice) {
		return;
	}

	int atlasWidth = 0;
	int atlasHeight = 0;
	unsigned char* atlas = DecodeAtlasPage(kAtlasPath, HUD2_ATLAS_SIZE, atlasWidth, atlasHeight);
	if (atlas) {
		for (size_t i = 0; i < ATLAS_COUNT; i++) {
			LoadAtlasSprite(s_Atlas[i], ATLAS_RECTS[i], atlas, atlasWidth, atlasHeight, pd3dDevice);
		}
		stbi_image_free(atlas);
	}

	atlas = DecodeAtlasPage(kStyleAtlasPath, HUD2_ATLAS_SIZE, atlasWidth, atlasHeight);
	if (atlas) {
		for (size_t i = 0; i < STYLE_COUNT; i++) {
			LoadAtlasSprite(s_Styles[i], STYLE_RECTS[i], atlas, atlasWidth, atlasHeight, pd3dDevice);
		}
		const auto& damageRect = HUD::Dante::HC::Sprites::GetSpriteInfo(HUD::Dante::HC::Sprites::SpriteID_t::Dmg_HP).RegionRect;
		LoadAtlasSprite(s_DamageHP, {
			static_cast<int>(damageRect.L * HUD2_ATLAS_SIZE),
			static_cast<int>(damageRect.T * HUD2_ATLAS_SIZE),
			static_cast<int>(damageRect.R * HUD2_ATLAS_SIZE),
			static_cast<int>(damageRect.B * HUD2_ATLAS_SIZE)
		}, atlas, atlasWidth, atlasHeight, pd3dDevice);
		const auto loadLayer = [&](Sprite& sprite, const CompassLetters::Layer& layer) {
			const auto& r = layer.atlas;
			LoadAtlasSprite(sprite, { static_cast<int>(r.x), static_cast<int>(r.y), static_cast<int>(r.z), static_cast<int>(r.w) },
				atlas, atlasWidth, atlasHeight, pd3dDevice);
		};
		loadLayer(s_QuicksilverSelected, CompassLetters::QuicksilverSelected);
		loadLayer(s_HandSelected, CompassLetters::HandSelected);
		loadLayer(s_DoppelgangerSelected, CompassLetters::DoppelgangerSelected);
		for (int i = 0; i < IM_ARRAYSIZE(s_DoppelgangerOrbs); i++) {
			loadLayer(s_DoppelgangerOrbs[i], CompassLetters::DoppelgangerOrbs[i]);
		}
		loadLayer(s_DoppelgangerIdle, CompassLetters::DoppelgangerIdle);
		loadLayer(s_DoppelgangerGlow, CompassLetters::DoppelgangerGlow);
		loadLayer(s_DarkslayerSelected, CompassLetters::DarkslayerSelected);
		loadLayer(s_SlashSelected, CompassLetters::SlashSelected);
		LoadAtlasSprite(s_LintTint, LINT_RECT, atlas, atlasWidth, atlasHeight, pd3dDevice, LintTintFilter);
		LoadAtlasSprite(s_LintWhite, LINT_RECT, atlas, atlasWidth, atlasHeight, pd3dDevice, LintWhiteFilter);
		for (int variant = 0; variant < IM_ARRAYSIZE(s_IdleLints); ++variant) {
			const auto& rect = HUD2HealthLint::IdleRects[variant];
			LoadAtlasSprite(s_IdleLints[variant], {rect.left, rect.top, rect.right, rect.bottom}, atlas, atlasWidth, atlasHeight, pd3dDevice);
			LoadAtlasSprite(s_BossIdleLints[variant], {rect.left, rect.top, rect.right, rect.bottom}, atlas, atlasWidth, atlasHeight, pd3dDevice, IdleBossFilter);
			LoadAtlasSprite(s_TintedIdleLints[variant], {rect.left, rect.top, rect.right, rect.bottom}, atlas, atlasWidth, atlasHeight, pd3dDevice, IdleGrayscaleFilter);
		}
		stbi_image_free(atlas);
	}

	const int pageCount = static_cast<int>(Atlas::PagePaths.size());
	for (int page = 0; page < pageCount; page++) {
		bool needed = false;
		for (size_t i = 0; i < MELEE_COUNT && !needed; i++) {
			needed = Atlas::Get(MELEE_ICON_SPRITES[i]).page == page;
		}
		for (size_t i = 0; i < RANGED_COUNT && !needed; i++) {
			needed = Atlas::Get(RANGED_ICON_SPRITES[i]).page == page;
		}
		if (!needed) {
			continue;
		}

		int pageWidth = 0;
		int pageHeight = 0;
		unsigned char* pagePixels = DecodeAtlasPage(Atlas::PagePaths[page], Atlas::PageSize, pageWidth, pageHeight);
		if (!pagePixels) {
			continue;
		}

		for (size_t i = 0; i < MELEE_COUNT; i++) {
			if (Atlas::Get(MELEE_ICON_SPRITES[i]).page == page) {
				LoadWeaponAtlasSprite(s_Melee[i], MELEE_ICON_SPRITES[i], pagePixels, pageWidth, pageHeight, pd3dDevice);
			}
		}
		for (size_t i = 0; i < RANGED_COUNT; i++) {
			if (Atlas::Get(RANGED_ICON_SPRITES[i]).page == page) {
				LoadWeaponAtlasSprite(s_Ranged[i], RANGED_ICON_SPRITES[i], pagePixels, pageWidth, pageHeight, pd3dDevice);
			}
		}

		stbi_image_free(pagePixels);
	}
}

void DrawPlayerIcon(ImDrawList* drawList, ImVec2 center, float diameter, int playerIndex, float alpha) {
	if (!drawList || diameter <= 0.0f) {
		return;
	}

	playerIndex = (int)CrimsonUtil::sexy_clamp(static_cast<float>(playerIndex), 0.0f, static_cast<float>(PLAYER_COUNT - 1));

	const BarsLayout& layout = s_Layout;
	const float radius = diameter * 0.5f;
	const ImVec2 min(center.x - radius, center.y - radius);
	const ImVec2 max(center.x + radius, center.y + radius);

	const ImU32 alphaTint = IM_COL32(255, 255, 255, (int)(255.0f * alpha));
	AddSprite(drawList, s_Atlas[ATLAS_ICON], min, max, alphaTint);

	const ImVec4 playerColor = ConvertColorFromUint8ToVec4(activeCrimsonConfig.PlayerProperties.playerColor[playerIndex]);
	drawList->AddCircleFilled(center, radius * layout.iconInnerScale, Tint(playerColor, alpha));

	AddSprite(drawList, s_Atlas[ATLAS_ICON], min, max, IM_COL32(255, 255, 255, (int)(255.0f * alpha * layout.iconOverlayAlpha)));

	ImFont* font = UI::g_ImGuiFont_Benguiat256;
	if (!font) {
		return;
	}

	const float fontSize = (std::max)(diameter * layout.iconLabelScale, 10.0f);
	const char* label = PLAYER_LABELS[playerIndex];
	const ImVec2 textSize = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, label);
	const ImVec2 textPos(center.x - textSize.x * 0.5f, center.y - textSize.y * 0.5f);
	drawList->AddText(font, fontSize, ImVec2(textPos.x + 1.0f, textPos.y + 1.0f), IM_COL32(0, 0, 0, (int)(255.0f * alpha)), label);
	drawList->AddText(font, fontSize, textPos, alphaTint, label);
}

ImVec2 MeasureGroup(int playerIndex, float screenScale, int distanceClamped, ImVec2& anchorOffset) {
	const BarGeometry geometry = MakeGeometry(ImVec2(0.0f, 0.0f), screenScale * DistanceFactor(distanceClamped));

	float minX, minY, maxX, maxY;
	GroupBounds(geometry, minX, minY, maxX, maxY);

	if (activeCrimsonConfig.MultiplayerBarsWorldSpace.showPlayerNames) {
		ImFont* font = UI::g_ImGuiFont_Benguiat256;
		const bool validPlayer = playerIndex >= 0 && playerIndex < PLAYER_COUNT;
		if (font && validPlayer) {
			const std::string& name = activeCrimsonConfig.PlayerProperties.playerName[playerIndex];
			const float nameWidth = font->CalcTextSizeA(geometry.nameSize, FLT_MAX, 0.0f, name.c_str()).x;
			maxX = ImMax(maxX, geometry.frameMin.x + geometry.frameWidth * s_Layout.nameX + nameWidth);
		}
	}

	anchorOffset = ImVec2(-minX, -minY);
	return ImVec2(maxX - minX, maxY - minY);
}

void SetClassicStyleLetters(bool classic) {
	s_ClassicStyleLetters = classic;
}
void SetClassicDarkslayerLetter(bool classic) {
	s_ClassicDarkslayerLetter = classic;
}

void UpdateWorldSpaceBarHealth(const PlayerActorData& actorData) {
	const int playerIndex = actorData.newPlayerIndex;
	if (playerIndex < 0 || playerIndex >= PLAYER_COUNT) {
		return;
	}

	WorldBarHealth& health = s_WorldBarHealth[playerIndex];
	const int frame = ImGui::GetFrameCount();
	const bool actorChanged = health.actor != &actorData;
	if (actorChanged || health.frame + 1 < frame) {
		health.damageTrail = {};
	}
	if (!actorChanged && health.frame == frame) {
		return;
	}
	health.actor = &actorData;
	health.frame = frame;
	const float hpFraction = actorData.maxHitPoints > 0.0f ? actorData.hitPoints / actorData.maxHitPoints : 0.0f;
	health.damageTrail.Update(hpFraction, CrimsonClock::DeltaTime(), actorChanged);
}

void DrawWorldSpaceBar(ImDrawList* drawList, const PlayerActorData& actorData, ImVec2 screenPos, float screenScale,
	int distanceClamped, float cameraPlayerDistance) {
	if (!drawList) {
		return;
	}

	const int playerIndex = actorData.newPlayerIndex;
	if (playerIndex < 0 || playerIndex >= PLAYER_COUNT) {
		return;
	}

	const BarsLayout& layout = s_Layout;
	const BarGeometry geometry = MakeGeometry(screenPos, screenScale * DistanceFactor(distanceClamped));
	const ImVec4 playerColor = ConvertColorFromUint8ToVec4(activeCrimsonConfig.PlayerProperties.playerColor[playerIndex]);

	const auto reviveProgress = CrimsonRevive::GetDisplayedProgress(static_cast<uint8>(playerIndex));
	ImVec4 hpColor = reviveProgress ? ImVec4(0.231f, 0.612f, 1.0f, 1.0f) : CrimsonUtil::HexToImVec4(0x43fe65FF);
	const bool vergilDt = actorData.character == CHARACTER::VERGIL;
	ImVec4 dtColor = vergilDt ? ImVec4(0.06f, 0.74f, 0.81f, 1.0f) : CrimsonUtil::HexToImVec4(0xde1c4cFF);
	if (activeCrimsonConfig.MultiplayerBarsWorldSpace.hpDistanceColorShift) {
		const float distanceTint = ImLerp(0.27f, 1.0f, CrimsonUtil::smoothstep(0.0f, 1390.0f, cameraPlayerDistance));
		if (!reviveProgress) {
			hpColor.z = distanceTint;
		}
		// Vergil's DT blue goes green when shifted.
		if (!vergilDt) {
			dtColor.z = distanceTint;
		}
	}

	const bool showNames = activeCrimsonConfig.MultiplayerBarsWorldSpace.showPlayerNames;

	if (showNames) {
		// The name's backdrop, a player colored gradient going up from the frame.
		const float highlightBottom = geometry.frameMin.y;
		const float highlightTop = highlightBottom - geometry.nameSize * layout.highlightHeight;
		const float highlightRight = geometry.frameMin.x + geometry.frameWidth * layout.highlightWidth;
		AddSprite(drawList, s_Atlas[ATLAS_HIGHLIGHT], ImVec2(geometry.frameMin.x, highlightTop),
			ImVec2(highlightRight, highlightBottom), Tint(playerColor, layout.highlightAlpha));
	}

	// Slots and fills share the same block, the DT background sits under both of its bars.
	const float blockLeft = geometry.frameMin.x + geometry.frameWidth * layout.blockX;
	const float blockWidth = geometry.frameWidth * layout.blockW;
	const float hpTop = geometry.frameMin.y + geometry.frameHeight * layout.hpY;
	const float hpHeight = geometry.frameHeight * layout.hpH;
	const float dtBgTop = geometry.frameMin.y + geometry.frameHeight * layout.dtBgY;
	const float dtBgHeight = geometry.frameHeight * layout.dtBgH;
	const float dtFillTop = geometry.frameMin.y + geometry.frameHeight * layout.dtFillY;
	const float dtFillHeight = geometry.frameHeight * layout.dtFillH;

	AddSprite(drawList, s_Atlas[ATLAS_BG_HP], ImVec2(blockLeft, hpTop), ImVec2(blockLeft + blockWidth, hpTop + hpHeight), IM_COL32_WHITE);
	AddSprite(drawList, s_Atlas[ATLAS_BG_DT], ImVec2(blockLeft, dtBgTop), ImVec2(blockLeft + blockWidth, dtBgTop + dtBgHeight), IM_COL32_WHITE);

	const float hitFraction = reviveProgress
		? Clamp01(*reviveProgress)
		: Clamp01(actorData.maxHitPoints > 0.0f ? actorData.hitPoints / actorData.maxHitPoints : 0.0f);
	const float magicFraction = Clamp01(actorData.maxMagicPoints > 0.0f ? actorData.magicPoints / actorData.maxMagicPoints : 0.0f);

	auto fillRight = [&](float fraction) {
		return geometry.frameMin.x + geometry.frameWidth * (layout.fillX0 + fraction * (layout.fillX1 - layout.fillX0));
	};

	if (!reviveProgress) {
		const WorldBarHealth& health = s_WorldBarHealth[playerIndex];
		if (health.actor == &actorData) {
			const float damageFraction = Clamp01(health.damageTrail.damage);
			if (damageFraction > hitFraction) {
				const float damageRight = fillRight(damageFraction);
				const float vitalityRight = hitFraction > 0.0f ? fillRight(hitFraction) : blockLeft;
				if (damageRight > vitalityRight) {
					drawList->PushClipRect(ImVec2(vitalityRight, hpTop), ImVec2(blockLeft + blockWidth, hpTop + hpHeight), true);
					AddFillSprite(drawList, s_DamageHP, blockLeft, blockWidth, damageRight, hpTop, hpHeight, IM_COL32_WHITE);
					drawList->PopClipRect();
				}
			}
		}
	}

	AddFillSprite(drawList, s_Atlas[ATLAS_FILL_HP], blockLeft, blockWidth, fillRight(hitFraction), hpTop, hpHeight, Tint(hpColor));
	AddFillSprite(drawList, s_Atlas[ATLAS_FILL_DT], blockLeft, blockWidth, fillRight(magicFraction), dtFillTop, dtFillHeight, Tint(dtColor));

	auto& hpLint = s_WorldBarLints[playerIndex];
	const int frame = ImGui::GetFrameCount();
	if (hpLint.actor != &actorData || hpLint.frame + 1 < frame) hpLint.fade = {};
	if (hpLint.frame != frame || hpLint.actor != &actorData) {
		hpLint.actor = &actorData;
		hpLint.frame = frame;
		hpLint.fade.Update(actorData.hitPoints, ImGui::GetIO().DeltaTime, !reviveProgress);
	}
	const auto relativeTint = [](ImVec4 fill) {
		const auto tint = HUD2HealthLint::RelativeTint({fill.x, fill.y, fill.z});
		return ImVec4(tint.red, tint.green, tint.blue, 1.0f);
	};
	const ImVec4 white(1.0f, 1.0f, 1.0f, 1.0f);
	if (hitFraction > 0.0f && hitFraction < 1.0f) {
		const float right = ImMin(fillRight(hitFraction), blockLeft + blockWidth);
		const ImVec4 hpTint = reviveProgress ? relativeTint(hpColor) : white;
		const float mix = hpLint.fade.mix;
		const bool hasIdle = DrawIdleLint(drawList, blockLeft, right, hpTop, hpHeight, layout.lintWidth, hpTint, white,
			layout.lintAlpha * (1.0f - mix), reviveProgress ? IdleLintColor::Tint : IdleLintColor::Player);
		if (mix > 0.0f || !hasIdle) DrawFillLint(drawList, blockLeft, right, hpTop, hpHeight, Tint(hpColor, hasIdle ? mix : 1.0f));
	}
	if (magicFraction > 0.0f && magicFraction < 1.0f) {
		const float right = ImMin(fillRight(magicFraction), blockLeft + blockWidth);
		const ImVec4 dtTint = relativeTint(dtColor);
		if (!DrawIdleLint(drawList, blockLeft, right, dtFillTop, dtFillHeight, layout.lintWidth, dtTint, white, layout.lintAlpha, IdleLintColor::Tint)) {
			DrawFillLint(drawList, blockLeft, right, dtFillTop, dtFillHeight, Tint(dtTint));
		}
	}

	AddSprite(drawList, s_Atlas[ATLAS_FRAME], geometry.frameMin, geometry.frameMax, IM_COL32_WHITE);

	if (showNames) {
		ImFont* font = UI::g_ImGuiFont_Benguiat256;
		if (font) {
			const std::string& name = activeCrimsonConfig.PlayerProperties.playerName[playerIndex];
			const ImVec2 namePos(geometry.frameMin.x + geometry.frameWidth * layout.nameX, geometry.frameMin.y - geometry.nameSize);
			drawList->AddText(font, geometry.nameSize, namePos, IM_COL32_WHITE, name.c_str());
		}
	}

	// Weapon sprites cross over the icon's lower left.
	auto& characterData = GetCharacterData(actorData.newPlayerIndex, actorData.newCharacterIndex, actorData.newEntityIndex);
	auto& sessionData = *reinterpret_cast<SessionData*>(appBaseAddr + 0xC8F250);
	UpdateWeaponFade(s_MeleeFade[playerIndex], MeleeIconFor(actorData, characterData, sessionData.unlockDevilTrigger));
	UpdateWeaponFade(s_RangedFade[playerIndex], RangedIconFor(actorData, characterData));

	const float weaponSize = geometry.frameWidth * layout.weaponLength;
	const ImVec2 meleeCenter(geometry.iconCenter.x + geometry.frameWidth * layout.meleeOffsetX,
		geometry.iconCenter.y + geometry.frameWidth * layout.meleeOffsetY);
	const ImVec2 rangedCenter(geometry.iconCenter.x + geometry.frameWidth * layout.rangedOffsetX,
		geometry.iconCenter.y + geometry.frameWidth * layout.rangedOffsetY);

	DrawPlayerIcon(drawList, geometry.iconCenter, geometry.iconDiameter, playerIndex, 1.0f);

	DrawWeapon(s_MeleeFade[playerIndex], drawList, s_Melee, layout.meleeAngles, meleeCenter, weaponSize);
	DrawWeapon(s_RangedFade[playerIndex], drawList, s_Ranged, layout.rangedAngles, rangedCenter, weaponSize);

	if (actorData.character == CHARACTER::DANTE && s_QuicksilverClockFrame[playerIndex] != frame) {
		s_QuicksilverClockFrame[playerIndex] = frame;
		if (InGame() && !g_inGUIPause && !g_inGameCutscene) {
			const bool quicksilver = actorData.quicksilver && actorData.quicksilverStage == QUICKSILVER_STAGE::ON;
			const float speed = quicksilver ? activeCrimsonGameplay.Cheats.Speed.quicksilverEnemy : GetCurrentGameSpeed();
			CompassLetters::AdvanceClock(s_QuicksilverClock[playerIndex], static_cast<double>(CrimsonClock::DeltaTime()) * speed);
		}
	}

	const int styleSprite = StyleSpriteFor(actorData);
	if (!s_ClassicStyleLetters && (styleSprite == STYLE_QS || styleSprite == STYLE_DG || (styleSprite == STYLE_DS && !s_ClassicDarkslayerLetter))) {
		const float height = geometry.frameWidth * layout.styleHeight;
		const int oldWidth = STYLE_RECTS[styleSprite].right - STYLE_RECTS[styleSprite].left;
		const float width = height * oldWidth / 316.0f;
		const ImVec2 center(geometry.frameMax.x - width * 0.5f, geometry.frameMin.y - height * 0.5f);
		if (styleSprite == STYLE_QS) {
			const float scale = height / CompassLetters::QuicksilverSelectedHeight;
			DrawCompassLayer(drawList, s_QuicksilverSelected, CompassLetters::QuicksilverSelected, CompassLetters::QuicksilverCenter, center, scale);
			DrawCompassHand(drawList, s_HandSelected, CompassLetters::HandSelected, s_QuicksilverClock[playerIndex], center, scale);
		} else if (styleSprite == STYLE_DG) {
			const float scale = height / CompassLetters::DoppelgangerSelectedHeight;
			const bool cloneOut = actorData.cloneActorBaseAddr && (actorData.doppelganger || actorData.cloneStatus == CLONE_STATUS::ACTIVE);
			DrawCompassLayer(drawList, s_DoppelgangerSelected, CompassLetters::DoppelgangerSelected, CompassLetters::DoppelgangerCenter, center, scale);
			if (cloneOut) {
				DrawCompassLayer(drawList, s_DoppelgangerGlow, CompassLetters::DoppelgangerGlow, CompassLetters::DoppelgangerCenter, center, scale);
			}
			if (cloneOut && actorData.cloneRate < static_cast<uint32>(IM_ARRAYSIZE(s_DoppelgangerOrbs))) {
				DrawCompassLayer(drawList, s_DoppelgangerOrbs[actorData.cloneRate], CompassLetters::DoppelgangerOrbs[actorData.cloneRate],
					CompassLetters::DoppelgangerCenter, center, scale);
			} else {
				DrawCompassLayer(drawList, s_DoppelgangerIdle, CompassLetters::DoppelgangerIdle, CompassLetters::DoppelgangerCenter, center, scale);
			}
		} else {
			const float scale = height / CompassLetters::DarkslayerSelectedHeight;
			DrawCompassLayer(drawList, s_SlashSelected, CompassLetters::SlashSelected, CompassLetters::DarkslayerCenter, center, scale);
			DrawCompassLayer(drawList, s_DarkslayerSelected, CompassLetters::DarkslayerSelected, CompassLetters::DarkslayerCenter, center, scale);
		}
	} else {
		const Sprite* style = styleSprite >= 0 ? &s_Styles[styleSprite] : nullptr;
		if (style && style->texture && style->texture->IsValid() && style->height > 0.0f) {
			const float styleHeight = geometry.frameWidth * layout.styleHeight;
			const float styleWidth = styleHeight * style->width / style->height;
			AddSprite(drawList, *style, ImVec2(geometry.frameMax.x - styleWidth, geometry.frameMin.y - styleHeight),
				ImVec2(geometry.frameMax.x, geometry.frameMin.y), IM_COL32_WHITE);
		}
	}
}

float GetWorldSpaceWheelHeight() {
	return s_Layout.wheelHeight;
}

void DrawTuningWindow(bool* open) {
	ImGui::SetNextWindowSize(ImVec2(480.0f, 0.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Multiplayer Bars", open)) {
		ImGui::End();
		return;
	}

	BarsLayout& layout = s_Layout;
	ImGui::TextWrapped("Pixels at 1080p, fractions are of the frame sprite.");
	ImGui::PushItemWidth(220.0f);

	ImGui::Separator();
	ImGui::SliderFloat("Bar width", &layout.barWidth, 80.0f, 600.0f, "%.0f");
	ImGui::SliderFloat("Y offset", &layout.yOffset, 0.0f, 120.0f, "%.0f");
	ImGui::SliderFloat("Wheel height", &layout.wheelHeight, 0.0f, 4.0f, "%.2f");
	ImGui::SliderFloat("Distance reference", &layout.distanceReference, 1.0f, 100.0f, "%.1f");
	ImGui::SliderFloat("Min distance scale", &layout.distanceMin, 0.1f, 1.0f, "%.2f");
	ImGui::SliderFloat("Max distance scale", &layout.distanceMax, 1.0f, 3.0f, "%.2f");

	ImGui::Separator();
	ImGui::SliderFloat("Fill block x", &layout.blockX, 0.0f, 0.2f, "%.5f");
	ImGui::SliderFloat("Fill block width", &layout.blockW, 0.5f, 1.0f, "%.5f");
	ImGui::SliderFloat("HP y", &layout.hpY, 0.0f, 0.4f, "%.4f");
	ImGui::SliderFloat("HP height", &layout.hpH, 0.1f, 0.9f, "%.4f");
	ImGui::SliderFloat("DT fill y", &layout.dtFillY, 0.0f, 0.95f, "%.4f");
	ImGui::SliderFloat("DT fill height", &layout.dtFillH, 0.05f, 0.45f, "%.4f");
	ImGui::SliderFloat("DT bg y", &layout.dtBgY, 0.0f, 0.95f, "%.4f");
	ImGui::SliderFloat("DT bg height", &layout.dtBgH, 0.05f, 0.45f, "%.4f");
	ImGui::SliderFloat("Fill min x", &layout.fillX0, 0.0f, 0.2f, "%.4f");
	ImGui::SliderFloat("Fill max x", &layout.fillX1, 0.6f, 1.0f, "%.4f");
	ImGui::SliderFloat("Lint width", &layout.lintWidth, 0.1f, 4.0f, "%.2f");
	ImGui::SliderFloat("Lint alpha", &layout.lintAlpha, 0.0f, 1.0f, "%.2f");

	ImGui::Separator();
	ImGui::SliderFloat("Icon diameter", &layout.iconDiameter, 0.1f, 0.6f, "%.3f");
	ImGui::SliderFloat("Icon x offset", &layout.iconOffsetX, 0.0f, 0.5f, "%.3f");
	ImGui::SliderFloat("Icon inner scale", &layout.iconInnerScale, 0.3f, 1.0f, "%.2f");
	ImGui::SliderFloat("Icon overlay alpha", &layout.iconOverlayAlpha, 0.0f, 1.0f, "%.2f");
	ImGui::SliderFloat("Icon label scale", &layout.iconLabelScale, 0.1f, 1.0f, "%.2f");

	ImGui::Separator();
	ImGui::SliderFloat("Name size", &layout.nameSize, 0.02f, 0.3f, "%.3f");
	ImGui::SliderFloat("Name x", &layout.nameX, 0.0f, 0.3f, "%.3f");
	ImGui::SliderFloat("Highlight width", &layout.highlightWidth, 0.1f, 1.0f, "%.2f");
	ImGui::SliderFloat("Highlight height", &layout.highlightHeight, 0.5f, 4.0f, "%.2f");
	ImGui::SliderFloat("Highlight alpha", &layout.highlightAlpha, 0.0f, 1.0f, "%.2f");

	ImGui::Separator();
	ImGui::SliderFloat("Style letter height", &layout.styleHeight, 0.05f, 0.5f, "%.3f");

	ImGui::Separator();
	ImGui::SliderFloat("Weapon length", &layout.weaponLength, 0.1f, 1.0f, "%.3f");
	for (int i = 0; i < MELEE_COUNT; i++) {
		ImGui::SliderFloat(MELEE_ICON_NAMES[i], &layout.meleeAngles[i], -180.0f, 180.0f, "%.0f");
	}
	for (int i = 0; i < RANGED_COUNT; i++) {
		ImGui::SliderFloat(RANGED_ICON_NAMES[i], &layout.rangedAngles[i], -180.0f, 180.0f, "%.0f");
	}
	ImGui::SliderFloat("Melee x offset", &layout.meleeOffsetX, -0.5f, 0.5f, "%.3f");
	ImGui::SliderFloat("Melee y offset", &layout.meleeOffsetY, -0.5f, 0.5f, "%.3f");
	ImGui::SliderFloat("Ranged x offset", &layout.rangedOffsetX, -0.5f, 0.5f, "%.3f");
	ImGui::SliderFloat("Ranged y offset", &layout.rangedOffsetY, -0.5f, 0.5f, "%.3f");
	ImGui::SliderFloat("Weapon fade time", &layout.weaponFadeTime, 0.0f, 1.0f, "%.2f");

	ImGui::PopItemWidth();
	ImGui::Separator();
	if (ImGui::Button("Reset")) {
		layout = BarsLayout{};
	}
	ImGui::SameLine();
	if (ImGui::Button("Copy as code")) {
		auto appendValue = [](std::string& out, float value, const char* format) {
			char buffer[32];
			snprintf(buffer, sizeof(buffer), format, value);
			out += buffer;
		};

		std::string code = "float meleeAngles[MELEE_COUNT] = { ";
		for (int i = 0; i < MELEE_COUNT; i++) {
			if (i > 0) {
				code += ", ";
			}
			appendValue(code, layout.meleeAngles[i], "%.1ff");
		}
		code += " };\nfloat rangedAngles[RANGED_COUNT] = { ";
		for (int i = 0; i < RANGED_COUNT; i++) {
			if (i > 0) {
				code += ", ";
			}
			appendValue(code, layout.rangedAngles[i], "%.1ff");
		}
		code += " };\nfloat meleeOffsetX = ";
		appendValue(code, layout.meleeOffsetX, "%.3ff");
		code += ";\nfloat meleeOffsetY = ";
		appendValue(code, layout.meleeOffsetY, "%.3ff");
		code += ";\nfloat rangedOffsetX = ";
		appendValue(code, layout.rangedOffsetX, "%.3ff");
		code += ";\nfloat rangedOffsetY = ";
		appendValue(code, layout.rangedOffsetY, "%.3ff");
		code += ";\nfloat wheelHeight = ";
		appendValue(code, layout.wheelHeight, "%.2ff");
		code += ";\nfloat lintWidth = ";
		appendValue(code, layout.lintWidth, "%.2ff");
		code += ";\nfloat lintAlpha = ";
		appendValue(code, layout.lintAlpha, "%.2ff");
		code += ";\n";

		ImGui::SetClipboardText(code.c_str());
	}

	ImGui::End();
}

}
