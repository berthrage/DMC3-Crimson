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
		{ 3, 8, 3548, 654, 4085, 128, 94, 512, 512 }, // ColoredDantePanel1Active
		{ 3, 568, 2773, 1095, 3392, 294, 113, 512, 512 }, // ColoredDantePanel2Active
		{ 3, 1113, 8, 1640, 564, 268, 246, 512, 512 }, // ColoredDantePanel3Active
		{ 3, 670, 3408, 1276, 3954, 154, 291, 512, 512 }, // ColoredDantePanel4Active
		{ 3, 8, 2220, 552, 2868, 102, 194, 512, 512 }, // ColoredDantePanel5Active
		{ 3, 1230, 2238, 1756, 2727, 128, 94, 512, 512 }, // ColoredDantePanel1Inactive
		{ 3, 1772, 2169, 2248, 2647, 294, 113, 512, 512 }, // ColoredDantePanel2Inactive
		{ 3, 2242, 2663, 2711, 3116, 268, 246, 512, 512 }, // ColoredDantePanel3Inactive
		{ 3, 1740, 1657, 2233, 2153, 154, 291, 512, 512 }, // ColoredDantePanel4Inactive
		{ 3, 1113, 1152, 1607, 1679, 102, 194, 512, 512 }, // ColoredDantePanel5Inactive
		{ 3, 2242, 3132, 2307, 3237, 241, 194, 512, 512 }, // ColoredDanteArrow1
		{ 3, 1113, 1887, 1207, 1972, 300, 223, 512, 512 }, // ColoredDanteArrow2
		{ 3, 1113, 1695, 1210, 1775, 272, 282, 512, 512 }, // ColoredDanteArrow3
		{ 3, 928, 3970, 996, 4079, 219, 283, 512, 512 }, // ColoredDanteArrow4
		{ 3, 670, 3970, 783, 4041, 201, 224, 512, 512 }, // ColoredDanteArrow5
		{ 3, 2327, 3601, 2676, 3950, 226, 224, 512, 512 }, // ColoredDanteCenter
		{ 3, 568, 2220, 1214, 2757, 128, 94, 512, 512 }, // ColoredVergilPanel1Active
		{ 3, 1292, 3335, 1819, 3922, 294, 113, 512, 512 }, // ColoredVergilPanel2Active
		{ 3, 1113, 580, 1640, 1136, 268, 246, 512, 512 }, // ColoredVergilPanel3Active
		{ 3, 1111, 2773, 1717, 3319, 154, 291, 512, 512 }, // ColoredVergilPanel4Active
		{ 3, 8, 2884, 552, 3532, 102, 194, 512, 512 }, // ColoredVergilPanel5Active
		{ 3, 1623, 1152, 2149, 1641, 128, 94, 512, 512 }, // ColoredVergilPanel1Inactive
		{ 3, 1835, 3255, 2311, 3733, 294, 113, 512, 512 }, // ColoredVergilPanel2Inactive
		{ 3, 2327, 3132, 2796, 3585, 268, 246, 512, 512 }, // ColoredVergilPanel3Inactive
		{ 3, 1733, 2743, 2226, 3239, 154, 291, 512, 512 }, // ColoredVergilPanel4Inactive
		{ 3, 1230, 1695, 1724, 2222, 102, 194, 512, 512 }, // ColoredVergilPanel5Inactive
		{ 3, 1096, 3970, 1161, 4075, 241, 194, 512, 512 }, // ColoredVergilArrow1
		{ 3, 1113, 1988, 1207, 2073, 300, 223, 512, 512 }, // ColoredVergilArrow2
		{ 3, 1113, 1791, 1210, 1871, 272, 282, 512, 512 }, // ColoredVergilArrow3
		{ 3, 1012, 3970, 1080, 4079, 219, 283, 512, 512 }, // ColoredVergilArrow4
		{ 3, 799, 3970, 912, 4041, 201, 224, 512, 512 }, // ColoredVergilArrow5
		{ 3, 2692, 3601, 3041, 3950, 226, 224, 512, 512 }, // ColoredVergilCenter
		{ 5, 8, 3548, 654, 4085, 128, 94, 512, 512 }, // ColorlessPanel1Active
		{ 5, 568, 2773, 1095, 3392, 294, 113, 512, 512 }, // ColorlessPanel2Active
		{ 5, 1113, 8, 1640, 564, 268, 246, 512, 512 }, // ColorlessPanel3Active
		{ 5, 670, 3408, 1276, 3954, 154, 291, 512, 512 }, // ColorlessPanel4Active
		{ 5, 8, 2220, 552, 2868, 102, 194, 512, 512 }, // ColorlessPanel5Active
		{ 5, 1230, 2238, 1756, 2727, 128, 94, 512, 512 }, // ColorlessPanel1Inactive
		{ 5, 1772, 2169, 2248, 2647, 294, 113, 512, 512 }, // ColorlessPanel2Inactive
		{ 5, 2242, 2663, 2711, 3116, 268, 246, 512, 512 }, // ColorlessPanel3Inactive
		{ 5, 1740, 1657, 2233, 2153, 154, 291, 512, 512 }, // ColorlessPanel4Inactive
		{ 5, 1113, 1152, 1607, 1679, 102, 194, 512, 512 }, // ColorlessPanel5Inactive
		{ 5, 2242, 3132, 2307, 3237, 241, 194, 512, 512 }, // ColorlessArrow1
		{ 5, 1113, 1887, 1207, 1972, 300, 223, 512, 512 }, // ColorlessArrow2
		{ 5, 1113, 1695, 1210, 1775, 272, 282, 512, 512 }, // ColorlessArrow3
		{ 5, 928, 3970, 996, 4079, 219, 283, 512, 512 }, // ColorlessArrow4
		{ 5, 670, 3970, 783, 4041, 201, 224, 512, 512 }, // ColorlessArrow5
		{ 5, 2327, 3601, 2676, 3950, 226, 224, 512, 512 }, // ColorlessCenter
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
		{ 4, 8, 3548, 654, 4085, 128, 94, 512, 512 }, // BetaDantePanel1Active
		{ 4, 568, 2773, 1095, 3392, 294, 113, 512, 512 }, // BetaDantePanel2Active
		{ 4, 1113, 8, 1640, 564, 268, 246, 512, 512 }, // BetaDantePanel3Active
		{ 4, 670, 3408, 1276, 3954, 154, 291, 512, 512 }, // BetaDantePanel4Active
		{ 4, 8, 2220, 552, 2868, 102, 194, 512, 512 }, // BetaDantePanel5Active
		{ 4, 1230, 2238, 1756, 2727, 128, 94, 512, 512 }, // BetaDantePanel1Inactive
		{ 4, 1772, 2169, 2248, 2647, 294, 113, 512, 512 }, // BetaDantePanel2Inactive
		{ 4, 2242, 2663, 2711, 3116, 268, 246, 512, 512 }, // BetaDantePanel3Inactive
		{ 4, 1740, 1657, 2233, 2153, 154, 291, 512, 512 }, // BetaDantePanel4Inactive
		{ 4, 1113, 1152, 1607, 1679, 102, 194, 512, 512 }, // BetaDantePanel5Inactive
		{ 4, 2242, 3132, 2307, 3237, 241, 194, 512, 512 }, // BetaDanteArrow1
		{ 4, 1113, 1887, 1207, 1972, 300, 223, 512, 512 }, // BetaDanteArrow2
		{ 4, 1113, 1695, 1210, 1775, 272, 282, 512, 512 }, // BetaDanteArrow3
		{ 4, 928, 3970, 996, 4079, 219, 283, 512, 512 }, // BetaDanteArrow4
		{ 4, 670, 3970, 783, 4041, 201, 224, 512, 512 }, // BetaDanteArrow5
		{ 4, 2327, 3601, 2676, 3950, 226, 224, 512, 512 }, // BetaDanteCenter
		{ 4, 568, 2220, 1214, 2757, 128, 94, 512, 512 }, // BetaVergilPanel1Active
		{ 4, 1292, 3335, 1819, 3922, 294, 113, 512, 512 }, // BetaVergilPanel2Active
		{ 4, 1113, 580, 1640, 1136, 268, 246, 512, 512 }, // BetaVergilPanel3Active
		{ 4, 1111, 2773, 1717, 3319, 154, 291, 512, 512 }, // BetaVergilPanel4Active
		{ 4, 8, 2884, 552, 3532, 102, 194, 512, 512 }, // BetaVergilPanel5Active
		{ 4, 1623, 1152, 2149, 1641, 128, 94, 512, 512 }, // BetaVergilPanel1Inactive
		{ 4, 1835, 3255, 2311, 3733, 294, 113, 512, 512 }, // BetaVergilPanel2Inactive
		{ 4, 2327, 3132, 2796, 3585, 268, 246, 512, 512 }, // BetaVergilPanel3Inactive
		{ 4, 1733, 2743, 2226, 3239, 154, 291, 512, 512 }, // BetaVergilPanel4Inactive
		{ 4, 1230, 1695, 1724, 2222, 102, 194, 512, 512 }, // BetaVergilPanel5Inactive
		{ 4, 1096, 3970, 1161, 4075, 241, 194, 512, 512 }, // BetaVergilArrow1
		{ 4, 1113, 1988, 1207, 2073, 300, 223, 512, 512 }, // BetaVergilArrow2
		{ 4, 1113, 1791, 1210, 1871, 272, 282, 512, 512 }, // BetaVergilArrow3
		{ 4, 1012, 3970, 1080, 4079, 219, 283, 512, 512 }, // BetaVergilArrow4
		{ 4, 799, 3970, 912, 4041, 201, 224, 512, 512 }, // BetaVergilArrow5
		{ 4, 2692, 3601, 3041, 3950, 226, 224, 512, 512 }, // BetaVergilCenter
		{ 2, 8, 3548, 654, 4085, 540, 376, 2000, 2000 }, // Hud2DantePanel1Active
		{ 2, 568, 2773, 1095, 3392, 1102, 501, 2000, 2000 }, // Hud2DantePanel2Active
		{ 2, 1113, 8, 1640, 564, 1108, 982, 2000, 2000 }, // Hud2DantePanel3Active
		{ 2, 670, 3408, 1276, 3954, 646, 1191, 2000, 2000 }, // Hud2DantePanel4Active
		{ 2, 8, 2220, 552, 2868, 315, 769, 2000, 2000 }, // Hud2DantePanel5Active
		{ 2, 1230, 2238, 1756, 2727, 597, 424, 2000, 2000 }, // Hud2DantePanel1Inactive
		{ 2, 1772, 2169, 2248, 2647, 1102, 546, 2000, 2000 }, // Hud2DantePanel2Inactive
		{ 2, 2242, 2663, 2711, 3116, 1122, 1034, 2000, 2000 }, // Hud2DantePanel3Inactive
		{ 2, 1740, 1657, 2233, 2153, 694, 1191, 2000, 2000 }, // Hud2DantePanel4Inactive
		{ 2, 1113, 1152, 1607, 1679, 365, 826, 2000, 2000 }, // Hud2DantePanel5Inactive
		{ 2, 568, 2220, 1214, 2757, 540, 376, 2000, 2000 }, // Hud2VergilPanel1Active
		{ 2, 1292, 3335, 1819, 3922, 1102, 501, 2000, 2000 }, // Hud2VergilPanel2Active
		{ 2, 1113, 580, 1640, 1136, 1108, 982, 2000, 2000 }, // Hud2VergilPanel3Active
		{ 2, 1111, 2773, 1717, 3319, 646, 1191, 2000, 2000 }, // Hud2VergilPanel4Active
		{ 2, 8, 2884, 552, 3532, 315, 769, 2000, 2000 }, // Hud2VergilPanel5Active
		{ 2, 1623, 1152, 2149, 1641, 597, 424, 2000, 2000 }, // Hud2VergilPanel1Inactive
		{ 2, 1835, 3255, 2311, 3733, 1102, 546, 2000, 2000 }, // Hud2VergilPanel2Inactive
		{ 2, 2327, 3132, 2796, 3585, 1122, 1034, 2000, 2000 }, // Hud2VergilPanel3Inactive
		{ 2, 1733, 2743, 2226, 3239, 694, 1191, 2000, 2000 }, // Hud2VergilPanel4Inactive
		{ 2, 1230, 1695, 1724, 2222, 365, 826, 2000, 2000 }, // Hud2VergilPanel5Inactive
		{ 2, 2242, 3132, 2307, 3237, 932, 809, 2000, 2000 }, // Hud2DanteArrow1
		{ 2, 1113, 1887, 1207, 1972, 1126, 886, 2000, 2000 }, // Hud2DanteArrow2
		{ 2, 1113, 1695, 1210, 1775, 1137, 1102, 2000, 2000 }, // Hud2DanteArrow3
		{ 2, 928, 3970, 996, 4079, 947, 1177, 2000, 2000 }, // Hud2DanteArrow4
		{ 2, 670, 3970, 783, 4041, 770, 1015, 2000, 2000 }, // Hud2DanteArrow5
		{ 2, 2327, 3601, 2676, 3950, 847, 869, 2000, 2000 }, // Hud2DanteCenter
		{ 2, 1096, 3970, 1161, 4075, 932, 809, 2000, 2000 }, // Hud2VergilArrow1
		{ 2, 1113, 1988, 1207, 2073, 1126, 886, 2000, 2000 }, // Hud2VergilArrow2
		{ 2, 1113, 1791, 1210, 1871, 1137, 1102, 2000, 2000 }, // Hud2VergilArrow3
		{ 2, 1012, 3970, 1080, 4079, 947, 1177, 2000, 2000 }, // Hud2VergilArrow4
		{ 2, 799, 3970, 912, 4041, 770, 1015, 2000, 2000 }, // Hud2VergilArrow5
		{ 2, 2692, 3601, 3041, 3950, 847, 869, 2000, 2000 }, // Hud2VergilCenter
		{ 2, 8, 8, 1097, 1098, 737, 737, 2500, 2500 }, // Hud2DanteLargeLens
		{ 2, 8, 1114, 1097, 2204, 737, 737, 2500, 2500 }, // Hud2VergilLargeLens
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
