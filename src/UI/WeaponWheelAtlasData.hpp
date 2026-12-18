#pragma once

#include <array>
#include <cstddef>

namespace WW::Atlas
{
	inline constexpr int PageSize = 4096;

	inline constexpr std::array<const char*, 6> PagePaths =
	{
		"Crimson\\assets\\weaponwheel\\atlases\\guns.png",
		"Crimson\\assets\\weaponwheel\\atlases\\melee.png",
		"Crimson\\assets\\weaponwheel\\atlases\\chud2.png",
		"Crimson\\assets\\weaponwheel\\atlases\\crimson.png",
		"Crimson\\assets\\weaponwheel\\atlases\\crimson-early-beta.png",
		"Crimson\\assets\\weaponwheel\\atlases\\dmc3-switch.png",
	};

	enum class SpriteId
	{
		ColoredDantePanel1Active = 0,
		ColoredDantePanel2Active,
		ColoredDantePanel3Active,
		ColoredDantePanel4Active,
		ColoredDantePanel5Active,
		ColoredDantePanel1Inactive,
		ColoredDantePanel2Inactive,
		ColoredDantePanel3Inactive,
		ColoredDantePanel4Inactive,
		ColoredDantePanel5Inactive,
		ColoredDanteArrow1,
		ColoredDanteArrow2,
		ColoredDanteArrow3,
		ColoredDanteArrow4,
		ColoredDanteArrow5,
		ColoredDanteCenter,
		ColoredVergilPanel1Active,
		ColoredVergilPanel2Active,
		ColoredVergilPanel3Active,
		ColoredVergilPanel4Active,
		ColoredVergilPanel5Active,
		ColoredVergilPanel1Inactive,
		ColoredVergilPanel2Inactive,
		ColoredVergilPanel3Inactive,
		ColoredVergilPanel4Inactive,
		ColoredVergilPanel5Inactive,
		ColoredVergilArrow1,
		ColoredVergilArrow2,
		ColoredVergilArrow3,
		ColoredVergilArrow4,
		ColoredVergilArrow5,
		ColoredVergilCenter,
		ColorlessPanel1Active,
		ColorlessPanel2Active,
		ColorlessPanel3Active,
		ColorlessPanel4Active,
		ColorlessPanel5Active,
		ColorlessPanel1Inactive,
		ColorlessPanel2Inactive,
		ColorlessPanel3Inactive,
		ColorlessPanel4Inactive,
		ColorlessPanel5Inactive,
		ColorlessArrow1,
		ColorlessArrow2,
		ColorlessArrow3,
		ColorlessArrow4,
		ColorlessArrow5,
		ColorlessCenter,
		RebellionAwakenedActive,
		RebellionDormantActive,
		CerberusActive,
		AgniRudraActive,
		NevanActive,
		BeowulfActive,
		ForceEdgeActive,
		EbonyIvoryActive,
		ShotgunActive,
		ArtemisActive,
		SpiralActive,
		KalinaActive,
		YamatoActive,
		YamatoForceEdgeActive,
		BetaDantePanel1Active,
		BetaDantePanel2Active,
		BetaDantePanel3Active,
		BetaDantePanel4Active,
		BetaDantePanel5Active,
		BetaDantePanel1Inactive,
		BetaDantePanel2Inactive,
		BetaDantePanel3Inactive,
		BetaDantePanel4Inactive,
		BetaDantePanel5Inactive,
		BetaDanteArrow1,
		BetaDanteArrow2,
		BetaDanteArrow3,
		BetaDanteArrow4,
		BetaDanteArrow5,
		BetaDanteCenter,
		BetaVergilPanel1Active,
		BetaVergilPanel2Active,
		BetaVergilPanel3Active,
		BetaVergilPanel4Active,
		BetaVergilPanel5Active,
		BetaVergilPanel1Inactive,
		BetaVergilPanel2Inactive,
		BetaVergilPanel3Inactive,
		BetaVergilPanel4Inactive,
		BetaVergilPanel5Inactive,
		BetaVergilArrow1,
		BetaVergilArrow2,
		BetaVergilArrow3,
		BetaVergilArrow4,
		BetaVergilArrow5,
		BetaVergilCenter,
		Hud2DantePanel1Active,
		Hud2DantePanel2Active,
		Hud2DantePanel3Active,
		Hud2DantePanel4Active,
		Hud2DantePanel5Active,
		Hud2DantePanel1Inactive,
		Hud2DantePanel2Inactive,
		Hud2DantePanel3Inactive,
		Hud2DantePanel4Inactive,
		Hud2DantePanel5Inactive,
		Hud2VergilPanel1Active,
		Hud2VergilPanel2Active,
		Hud2VergilPanel3Active,
		Hud2VergilPanel4Active,
		Hud2VergilPanel5Active,
		Hud2VergilPanel1Inactive,
		Hud2VergilPanel2Inactive,
		Hud2VergilPanel3Inactive,
		Hud2VergilPanel4Inactive,
		Hud2VergilPanel5Inactive,
		Hud2DanteArrow1,
		Hud2DanteArrow2,
		Hud2DanteArrow3,
		Hud2DanteArrow4,
		Hud2DanteArrow5,
		Hud2DanteCenter,
		Hud2VergilArrow1,
		Hud2VergilArrow2,
		Hud2VergilArrow3,
		Hud2VergilArrow4,
		Hud2VergilArrow5,
		Hud2VergilCenter,
		Hud2DanteLargeLens,
		Hud2VergilLargeLens,
		Size
	};

	// sourceLeft/sourceTop: crop offset in the source canvas; sourceWidth/sourceHeight: source canvas size.
	struct Region
	{
		int page;
		int left;
		int top;
		int right;
		int bottom;
		int sourceLeft;
		int sourceTop;
		int sourceWidth;
		int sourceHeight;
	};

	inline constexpr std::array<Region, static_cast<size_t>(SpriteId::Size)> Regions =
	{{
		{ 3, 591, 1114, 1237, 1651, 128, 94, 512, 512 }, // ColoredDantePanel1Active
		{ 3, 1253, 1114, 1780, 1733, 294, 113, 512, 512 }, // ColoredDantePanel2Active
		{ 3, 1796, 1114, 2323, 1670, 268, 246, 512, 512 }, // ColoredDantePanel3Active
		{ 3, 2339, 1114, 2945, 1660, 154, 291, 512, 512 }, // ColoredDantePanel4Active
		{ 3, 2961, 1114, 3505, 1762, 102, 194, 512, 512 }, // ColoredDantePanel5Active
		{ 3, 591, 1778, 1117, 2267, 128, 94, 512, 512 }, // ColoredDantePanel1Inactive
		{ 3, 1253, 1778, 1729, 2256, 294, 113, 512, 512 }, // ColoredDantePanel2Inactive
		{ 3, 1796, 1778, 2265, 2231, 268, 246, 512, 512 }, // ColoredDantePanel3Inactive
		{ 3, 2339, 1778, 2832, 2274, 154, 291, 512, 512 }, // ColoredDantePanel4Inactive
		{ 3, 2961, 1778, 3455, 2305, 102, 194, 512, 512 }, // ColoredDantePanel5Inactive
		{ 3, 2852, 373, 2917, 478, 241, 194, 512, 512 }, // ColoredDanteArrow1
		{ 3, 2933, 373, 3027, 458, 300, 223, 512, 512 }, // ColoredDanteArrow2
		{ 3, 3043, 373, 3140, 453, 272, 282, 512, 512 }, // ColoredDanteArrow3
		{ 3, 3156, 373, 3224, 482, 219, 283, 512, 512 }, // ColoredDanteArrow4
		{ 3, 3240, 373, 3353, 444, 201, 224, 512, 512 }, // ColoredDanteArrow5
		{ 3, 2852, 8, 3201, 357, 226, 224, 512, 512 }, // ColoredDanteCenter
		{ 3, 591, 2321, 1237, 2858, 128, 94, 512, 512 }, // ColoredVergilPanel1Active
		{ 3, 1253, 2321, 1780, 2908, 294, 113, 512, 512 }, // ColoredVergilPanel2Active
		{ 3, 1796, 2321, 2323, 2877, 268, 246, 512, 512 }, // ColoredVergilPanel3Active
		{ 3, 2339, 2321, 2945, 2867, 154, 291, 512, 512 }, // ColoredVergilPanel4Active
		{ 3, 2961, 2321, 3505, 2969, 102, 194, 512, 512 }, // ColoredVergilPanel5Active
		{ 3, 591, 2985, 1117, 3474, 128, 94, 512, 512 }, // ColoredVergilPanel1Inactive
		{ 3, 1253, 2985, 1729, 3463, 294, 113, 512, 512 }, // ColoredVergilPanel2Inactive
		{ 3, 1796, 2985, 2265, 3438, 268, 246, 512, 512 }, // ColoredVergilPanel3Inactive
		{ 3, 2339, 2985, 2832, 3481, 154, 291, 512, 512 }, // ColoredVergilPanel4Inactive
		{ 3, 2961, 2985, 3455, 3512, 102, 194, 512, 512 }, // ColoredVergilPanel5Inactive
		{ 3, 2852, 498, 2917, 603, 241, 194, 512, 512 }, // ColoredVergilArrow1
		{ 3, 2933, 498, 3027, 583, 300, 223, 512, 512 }, // ColoredVergilArrow2
		{ 3, 3043, 498, 3140, 578, 272, 282, 512, 512 }, // ColoredVergilArrow3
		{ 3, 3156, 498, 3224, 607, 219, 283, 512, 512 }, // ColoredVergilArrow4
		{ 3, 3240, 498, 3353, 569, 201, 224, 512, 512 }, // ColoredVergilArrow5
		{ 3, 3217, 8, 3566, 357, 226, 224, 512, 512 }, // ColoredVergilCenter
		{ 5, 591, 1114, 1237, 1651, 128, 94, 512, 512 }, // ColorlessPanel1Active
		{ 5, 1253, 1114, 1780, 1733, 294, 113, 512, 512 }, // ColorlessPanel2Active
		{ 5, 1796, 1114, 2323, 1670, 268, 246, 512, 512 }, // ColorlessPanel3Active
		{ 5, 2339, 1114, 2945, 1660, 154, 291, 512, 512 }, // ColorlessPanel4Active
		{ 5, 2961, 1114, 3505, 1762, 102, 194, 512, 512 }, // ColorlessPanel5Active
		{ 5, 591, 1778, 1117, 2267, 128, 94, 512, 512 }, // ColorlessPanel1Inactive
		{ 5, 1253, 1778, 1729, 2256, 294, 113, 512, 512 }, // ColorlessPanel2Inactive
		{ 5, 1796, 1778, 2265, 2231, 268, 246, 512, 512 }, // ColorlessPanel3Inactive
		{ 5, 2339, 1778, 2832, 2274, 154, 291, 512, 512 }, // ColorlessPanel4Inactive
		{ 5, 2961, 1778, 3455, 2305, 102, 194, 512, 512 }, // ColorlessPanel5Inactive
		{ 5, 2852, 373, 2917, 478, 241, 194, 512, 512 }, // ColorlessArrow1
		{ 5, 2933, 373, 3027, 458, 300, 223, 512, 512 }, // ColorlessArrow2
		{ 5, 3043, 373, 3140, 453, 272, 282, 512, 512 }, // ColorlessArrow3
		{ 5, 3156, 373, 3224, 482, 219, 283, 512, 512 }, // ColorlessArrow4
		{ 5, 3240, 373, 3353, 444, 201, 224, 512, 512 }, // ColorlessArrow5
		{ 5, 2852, 8, 3201, 357, 226, 224, 512, 512 }, // ColorlessCenter
		{ 1, 64, 64, 576, 576, 0, 0, 512, 512 }, // RebellionAwakenedActive
		{ 1, 704, 64, 1216, 576, 0, 0, 512, 512 }, // RebellionDormantActive
		{ 1, 1344, 64, 1856, 576, 0, 0, 512, 512 }, // CerberusActive
		{ 1, 64, 704, 576, 1216, 0, 0, 512, 512 }, // AgniRudraActive
		{ 1, 704, 704, 1216, 1216, 0, 0, 512, 512 }, // NevanActive
		{ 1, 1344, 704, 1856, 1216, 0, 0, 512, 512 }, // BeowulfActive
		{ 1, 64, 1344, 576, 1856, 0, 0, 512, 512 }, // ForceEdgeActive
		{ 0, 64, 64, 576, 576, 0, 0, 512, 512 }, // EbonyIvoryActive
		{ 0, 704, 64, 1216, 576, 0, 0, 512, 512 }, // ShotgunActive
		{ 0, 1344, 64, 1856, 576, 0, 0, 512, 512 }, // ArtemisActive
		{ 0, 64, 704, 576, 1216, 0, 0, 512, 512 }, // SpiralActive
		{ 0, 704, 704, 1216, 1216, 0, 0, 512, 512 }, // KalinaActive
		{ 1, 704, 1344, 1216, 1856, 0, 0, 512, 512 }, // YamatoActive
		{ 1, 1344, 1344, 1856, 1856, 0, 0, 512, 512 }, // YamatoForceEdgeActive
		{ 4, 591, 1114, 1237, 1651, 128, 94, 512, 512 }, // BetaDantePanel1Active
		{ 4, 1253, 1114, 1780, 1733, 294, 113, 512, 512 }, // BetaDantePanel2Active
		{ 4, 1796, 1114, 2323, 1670, 268, 246, 512, 512 }, // BetaDantePanel3Active
		{ 4, 2339, 1114, 2945, 1660, 154, 291, 512, 512 }, // BetaDantePanel4Active
		{ 4, 2961, 1114, 3505, 1762, 102, 194, 512, 512 }, // BetaDantePanel5Active
		{ 4, 591, 1778, 1117, 2267, 128, 94, 512, 512 }, // BetaDantePanel1Inactive
		{ 4, 1253, 1778, 1729, 2256, 294, 113, 512, 512 }, // BetaDantePanel2Inactive
		{ 4, 1796, 1778, 2265, 2231, 268, 246, 512, 512 }, // BetaDantePanel3Inactive
		{ 4, 2339, 1778, 2832, 2274, 154, 291, 512, 512 }, // BetaDantePanel4Inactive
		{ 4, 2961, 1778, 3455, 2305, 102, 194, 512, 512 }, // BetaDantePanel5Inactive
		{ 4, 2852, 373, 2917, 478, 241, 194, 512, 512 }, // BetaDanteArrow1
		{ 4, 2933, 373, 3027, 458, 300, 223, 512, 512 }, // BetaDanteArrow2
		{ 4, 3043, 373, 3140, 453, 272, 282, 512, 512 }, // BetaDanteArrow3
		{ 4, 3156, 373, 3224, 482, 219, 283, 512, 512 }, // BetaDanteArrow4
		{ 4, 3240, 373, 3353, 444, 201, 224, 512, 512 }, // BetaDanteArrow5
		{ 4, 2852, 8, 3201, 357, 226, 224, 512, 512 }, // BetaDanteCenter
		{ 4, 591, 2321, 1237, 2858, 128, 94, 512, 512 }, // BetaVergilPanel1Active
		{ 4, 1253, 2321, 1780, 2908, 294, 113, 512, 512 }, // BetaVergilPanel2Active
		{ 4, 1796, 2321, 2323, 2877, 268, 246, 512, 512 }, // BetaVergilPanel3Active
		{ 4, 2339, 2321, 2945, 2867, 154, 291, 512, 512 }, // BetaVergilPanel4Active
		{ 4, 2961, 2321, 3505, 2969, 102, 194, 512, 512 }, // BetaVergilPanel5Active
		{ 4, 591, 2985, 1117, 3474, 128, 94, 512, 512 }, // BetaVergilPanel1Inactive
		{ 4, 1253, 2985, 1729, 3463, 294, 113, 512, 512 }, // BetaVergilPanel2Inactive
		{ 4, 1796, 2985, 2265, 3438, 268, 246, 512, 512 }, // BetaVergilPanel3Inactive
		{ 4, 2339, 2985, 2832, 3481, 154, 291, 512, 512 }, // BetaVergilPanel4Inactive
		{ 4, 2961, 2985, 3455, 3512, 102, 194, 512, 512 }, // BetaVergilPanel5Inactive
		{ 4, 2852, 498, 2917, 603, 241, 194, 512, 512 }, // BetaVergilArrow1
		{ 4, 2933, 498, 3027, 583, 300, 223, 512, 512 }, // BetaVergilArrow2
		{ 4, 3043, 498, 3140, 578, 272, 282, 512, 512 }, // BetaVergilArrow3
		{ 4, 3156, 498, 3224, 607, 219, 283, 512, 512 }, // BetaVergilArrow4
		{ 4, 3240, 498, 3353, 569, 201, 224, 512, 512 }, // BetaVergilArrow5
		{ 4, 3217, 8, 3566, 357, 226, 224, 512, 512 }, // BetaVergilCenter
		{ 2, 591, 1114, 1237, 1651, 540, 376, 2000, 2000 }, // Hud2DantePanel1Active
		{ 2, 1253, 1114, 1780, 1733, 1102, 501, 2000, 2000 }, // Hud2DantePanel2Active
		{ 2, 1796, 1114, 2323, 1670, 1108, 982, 2000, 2000 }, // Hud2DantePanel3Active
		{ 2, 2339, 1114, 2945, 1660, 646, 1191, 2000, 2000 }, // Hud2DantePanel4Active
		{ 2, 2961, 1114, 3505, 1762, 315, 769, 2000, 2000 }, // Hud2DantePanel5Active
		{ 2, 591, 1778, 1117, 2267, 597, 424, 2000, 2000 }, // Hud2DantePanel1Inactive
		{ 2, 1253, 1778, 1729, 2256, 1102, 546, 2000, 2000 }, // Hud2DantePanel2Inactive
		{ 2, 1796, 1778, 2265, 2231, 1122, 1034, 2000, 2000 }, // Hud2DantePanel3Inactive
		{ 2, 2339, 1778, 2832, 2274, 694, 1191, 2000, 2000 }, // Hud2DantePanel4Inactive
		{ 2, 2961, 1778, 3455, 2305, 365, 826, 2000, 2000 }, // Hud2DantePanel5Inactive
		{ 2, 591, 2321, 1237, 2858, 540, 376, 2000, 2000 }, // Hud2VergilPanel1Active
		{ 2, 1253, 2321, 1780, 2908, 1102, 501, 2000, 2000 }, // Hud2VergilPanel2Active
		{ 2, 1796, 2321, 2323, 2877, 1108, 982, 2000, 2000 }, // Hud2VergilPanel3Active
		{ 2, 2339, 2321, 2945, 2867, 646, 1191, 2000, 2000 }, // Hud2VergilPanel4Active
		{ 2, 2961, 2321, 3505, 2969, 315, 769, 2000, 2000 }, // Hud2VergilPanel5Active
		{ 2, 591, 2985, 1117, 3474, 597, 424, 2000, 2000 }, // Hud2VergilPanel1Inactive
		{ 2, 1253, 2985, 1729, 3463, 1102, 546, 2000, 2000 }, // Hud2VergilPanel2Inactive
		{ 2, 1796, 2985, 2265, 3438, 1122, 1034, 2000, 2000 }, // Hud2VergilPanel3Inactive
		{ 2, 2339, 2985, 2832, 3481, 694, 1191, 2000, 2000 }, // Hud2VergilPanel4Inactive
		{ 2, 2961, 2985, 3455, 3512, 365, 826, 2000, 2000 }, // Hud2VergilPanel5Inactive
		{ 2, 2852, 373, 2917, 478, 932, 809, 2000, 2000 }, // Hud2DanteArrow1
		{ 2, 2933, 373, 3027, 458, 1126, 886, 2000, 2000 }, // Hud2DanteArrow2
		{ 2, 3043, 373, 3140, 453, 1137, 1102, 2000, 2000 }, // Hud2DanteArrow3
		{ 2, 3156, 373, 3224, 482, 947, 1177, 2000, 2000 }, // Hud2DanteArrow4
		{ 2, 3240, 373, 3353, 444, 770, 1015, 2000, 2000 }, // Hud2DanteArrow5
		{ 2, 2852, 8, 3201, 357, 847, 869, 2000, 2000 }, // Hud2DanteCenter
		{ 2, 2852, 498, 2917, 603, 932, 809, 2000, 2000 }, // Hud2VergilArrow1
		{ 2, 2933, 498, 3027, 583, 1126, 886, 2000, 2000 }, // Hud2VergilArrow2
		{ 2, 3043, 498, 3140, 578, 1137, 1102, 2000, 2000 }, // Hud2VergilArrow3
		{ 2, 3156, 498, 3224, 607, 947, 1177, 2000, 2000 }, // Hud2VergilArrow4
		{ 2, 3240, 498, 3353, 569, 770, 1015, 2000, 2000 }, // Hud2VergilArrow5
		{ 2, 3217, 8, 3566, 357, 847, 869, 2000, 2000 }, // Hud2VergilCenter
		{ 2, 8, 8, 1414, 1098, 560, 737, 2500, 2500 }, // Hud2DanteLargeLens
		{ 2, 1430, 8, 2836, 1098, 560, 737, 2500, 2500 }, // Hud2VergilLargeLens
	}};

	constexpr const Region& Get(SpriteId id)
	{
		return Regions[static_cast<size_t>(id)];
	}

	// Scales the active sprite to approximate the loose inactive art; active alpha is unchanged.
	constexpr float InactiveBrightness(SpriteId id)
	{
		switch (id)
		{
		case SpriteId::RebellionAwakenedActive: return 0.406943f;
		case SpriteId::RebellionDormantActive: return 0.390253f;
		case SpriteId::CerberusActive: return 0.592648f;
		case SpriteId::AgniRudraActive: return 0.567576f;
		case SpriteId::NevanActive: return 0.545485f;
		case SpriteId::BeowulfActive: return 0.556786f;
		case SpriteId::ForceEdgeActive: return 0.445089f;
		case SpriteId::EbonyIvoryActive: return 0.518267f;
		case SpriteId::ShotgunActive: return 0.501527f;
		case SpriteId::ArtemisActive: return 0.526774f;
		case SpriteId::SpiralActive: return 0.623999f;
		case SpriteId::KalinaActive: return 0.534032f;
		case SpriteId::YamatoActive: return 0.613141f;
		case SpriteId::YamatoForceEdgeActive: return 0.564063f;
		default: return 1.0f;
		}
	}
}
