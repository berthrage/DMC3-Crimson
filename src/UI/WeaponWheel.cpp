#include "WeaponWheel.hpp"

#include "WeaponWheelAtlasData.hpp"
#include "Sprite.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>

#include "../Core/Core.hpp"

std::vector<Graphics::SpriteDesc> g_SpriteDescs;

struct Transform
{
    glm::vec3 Translation;
    glm::vec3 Rotation;
    glm::vec3 Scale;
};

static constexpr Transform s_MeleeInactiveSlotTransforms[5] =
{
    { // Slot 1
        glm::vec3(-0.142f, 0.416f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(55.120f)),
        glm::vec3(0.244f)
    },
    { // Slot 2
        glm::vec3(0.416f, 0.287f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(-12.919f)),
        glm::vec3(0.227f)
    },
    { // Slot 3
        glm::vec3(0.384f, -0.330f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(27.560f)),
        glm::vec3(0.178f)
    },
    { // Slot 4
        glm::vec3(-0.086f, -0.504f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(80.366f)),
        glm::vec3(0.217f)
    },
    { // Slot 5
        glm::vec3(-0.524f, -0.016f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(23.254f)),
        glm::vec3(0.214f)
    }
};

static constexpr Transform s_RangedActiveSlotTransforms[5] =
{
    { // Slot 1
        glm::vec3(-0.278f, 0.486f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(49.831f)),
        glm::vec3(0.446f)
    },
    { // Slot 2
        glm::vec3(0.522f, 0.293f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(-11.186f)),
        glm::vec3(0.420f)
    },
    { // Slot 3
        glm::vec3(0.472f, -0.344f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(23.390f)),
        glm::vec3(0.388f)
    },
    { // Slot 4
        glm::vec3(-0.122f, -0.540f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(78.486f)),
        glm::vec3(0.391f)
    },
    { // Slot 5
        glm::vec3(-0.594f, 0.012f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(23.254f)),
        glm::vec3(0.359f)
    }
};

static constexpr Transform s_MeleeActiveSlotSwitchVersTransforms[5] =
{
    { // Slot 1
        glm::vec3(-0.278f, 0.546f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(49.831f)),
        glm::vec3(0.446f)
    },
    { // Slot 2
        glm::vec3(0.522f, 0.448f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(-11.186f)),
        glm::vec3(0.420f)
    },
    { // Slot 3
        glm::vec3(0.472f, -0.424f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(23.390f)),
        glm::vec3(0.388f)
    },
    { // Slot 4
        glm::vec3(-0.122f, -0.540f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(78.486f)),
        glm::vec3(0.391f)
    },
    { // Slot 5
        glm::vec3(-0.594f, 0.012f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(23.254f)),
        glm::vec3(0.359f)
    }
};

static constexpr Transform s_MeleeActiveSlotTransforms[5] =
{
    { // Slot 1
        glm::vec3(-0.142f, 0.416f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(49.831f)),
        glm::vec3(0.446f)
    },
    { // Slot 2
        glm::vec3(0.416f, 0.287f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(-11.186f)),
        glm::vec3(0.420f)
    },
    { // Slot 3
        glm::vec3(0.384f, -0.330f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(23.390f)),
        glm::vec3(0.388f)
    },
    { // Slot 4
        glm::vec3(-0.086f, -0.504f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(78.486f)),
        glm::vec3(0.391f)
    },
    { // Slot 5
        glm::vec3(-0.524f, -0.016f, 0.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(23.254f)),
        glm::vec3(0.359f)
    }
};

static constexpr glm::vec3 s_WeaponInactiveSwitchVersRotations[] {
    { // RebellionDormant
        glm::vec3(0.0f, 0.0f, glm::radians(55.120f))
    },
    { // RebellionAwakened
        glm::vec3(0.0f, 0.0f, glm::radians(55.120f))
    },
    { // ForceEdge
        glm::vec3(0.0f, 0.0f, glm::radians(55.120f))
    },
    { // Cerberus
        glm::vec3(0.0f, 0.0f, glm::radians(-12.919f))
    },
    { // AgniRudra
        glm::vec3(0.0f, 0.0f, glm::radians(27.560f))
    },
    { // Nevan
        glm::vec3(0.0f, 0.0f, glm::radians(80.366f))
    },
    { // Beowulf
        glm::vec3(0.0f, 0.0f, glm::radians(23.254f))
    },
    { // Yamato
        glm::vec3(0.0f, 0.0f, glm::radians(55.120f))
    },
    { // ForceEdgeYamato
        glm::vec3(0.0f, 0.0f, glm::radians(27.560f))
    },

    { // EbonyIvory
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Shotgun
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Artemis
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Spiral
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // KalinaAnn
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
};

static constexpr glm::vec3 s_WeaponActiveSwitchVersRotations[] {
    { // RebellionDormant
        glm::vec3(0.0f, 0.0f, glm::radians(49.831f))
    },
    { // RebellionAwakened
        glm::vec3(0.0f, 0.0f, glm::radians(49.831f))
    },
    { // ForceEdge
        glm::vec3(0.0f, 0.0f, glm::radians(49.831f))
    },
    { // Cerberus
        glm::vec3(0.0f, 0.0f, glm::radians(-11.186f))
    },
    { // AgniRudra
        glm::vec3(0.0f, 0.0f, glm::radians(23.390f))
    },
    { // Nevan
        glm::vec3(0.0f, 0.0f, glm::radians(78.486f))
    },
    { // Beowulf
        glm::vec3(0.0f, 0.0f, glm::radians(23.254f))
    },
    { // Yamato
        glm::vec3(0.0f, 0.0f, glm::radians(49.831f))
    },
    { // ForceEdgeYamato
        glm::vec3(0.0f, 0.0f, glm::radians(23.390f))
    },

    { // EbonyIvory
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Shotgun
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Artemis
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Spiral
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // KalinaAnn
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
};

static constexpr glm::vec3 s_WeaponNormalRotations[]{
    { // RebellionDormant
        glm::vec3(0.0f, 0.0f, glm::radians(-22.572f))
    },
    { // RebellionAwakened
        glm::vec3(0.0f, 0.0f, glm::radians(-22.572f))
    },
    { // ForceEdge
        glm::vec3(0.0f, 0.0f, glm::radians(-22.572f))
    },
    { // Cerberus
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // AgniRudra
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Nevan
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Beowulf
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Yamato
        glm::vec3(0.0f, 0.0f, glm::radians(49.831f))
    },
    { // ForceEdgeYamato
        glm::vec3(0.0f, 0.0f, glm::radians(23.390f))
    },

    { // EbonyIvory
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Shotgun
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Artemis
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // Spiral
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
    { // KalinaAnn
        glm::vec3(0.0f, 0.0f, glm::radians(0.0f))
    },
};

static constexpr glm::vec3 s_WeaponNormalInactiveScales[] {
    { // RebellionDormant
        glm::vec3(0.244f)
    },
    { // RebellionAwakened
        glm::vec3(0.244f)
    },
    { // ForceEdge
        glm::vec3(0.244f)
    },
    { // Cerberus
        glm::vec3(0.227f)
    },
    { // AgniRudra
        glm::vec3(0.178f)
    },
    { // Nevan
        glm::vec3(0.217f)
    },
    { // Beowulf
        glm::vec3(0.214f)
    },
    { // Yamato
        glm::vec3(0.244f)
    },
    { // ForceEdgeYamato
        glm::vec3(0.178f)
    },

    { // EbonyIvory
        glm::vec3(0.214f)
    },
    { // Shotgun
        glm::vec3(0.227f)
    },
    { // Artemis
        glm::vec3(0.227f)
    },
    { // Spiral
        glm::vec3(0.217f)
    },
    { // KalinaAnn
        glm::vec3(0.214f)
    },
};

static constexpr glm::vec3 s_WeaponNormalActiveScales[] {
    { // RebellionDormant
        glm::vec3(0.446f)
    },
    { // RebellionAwakened
        glm::vec3(0.446f)
    },
    { // ForceEdge
        glm::vec3(0.446f)
    },
    { // Cerberus
        glm::vec3(0.420f)
    },
    { // AgniRudra
        glm::vec3(0.388f)
    },
    { // Nevan
        glm::vec3(0.391f)
    },
    { // Beowulf
        glm::vec3(0.359f)
    },
    { // Yamato
        glm::vec3(0.446f)
    },
    { // ForceEdgeYamato
        glm::vec3(0.388f)
    },

    { // EbonyIvory
        glm::vec3(0.391f)
    },
    { // Shotgun
        glm::vec3(0.420f)
    },
    { // Artemis
        glm::vec3(0.420f)
    },
    { // Spiral
        glm::vec3(0.391f)
    },
    { // KalinaAnn
        glm::vec3(0.359f)
    },
};

namespace WW
{
    using TextureID = Atlas::SpriteId;

    static constexpr std::array<float, WeaponAngleOffsetCount> s_WeaponAngleOffsetDefaults{
        117.0f, 117.0f, 116.0f
    };

    std::array<float, WeaponAngleOffsetCount>& GetWeaponAngleOffsets()
    {
        static std::array<float, WeaponAngleOffsetCount> s_Offsets = s_WeaponAngleOffsetDefaults;
        return s_Offsets;
    }

    const std::array<float, WeaponAngleOffsetCount>& GetWeaponAngleOffsetDefaults()
    {
        return s_WeaponAngleOffsetDefaults;
    }

    LinearWheelTuning& GetLinearWheelTuning()
    {
        static LinearWheelTuning s_Tuning{};
        return s_Tuning;
    }

    // The rotation tables were tuned on the old sprite shader, which rotated by the inverse angle.
    static glm::vec3 GetWeaponIconRotation(WeaponIDs id)
    {
        return -s_WeaponNormalRotations[(size_t)id]
            + glm::vec3(0.0f, 0.0f, glm::radians(GetWeaponAngleOffset(id)));
    }

    static int ShortestSlotDelta(int oldSlot, int newSlot, int slotCount)
    {
        if (slotCount <= 1)
            return 0;
        if (slotCount == 2)
            return oldSlot == newSlot ? 0 : 1;

        int delta = newSlot - oldSlot;
        const int half = slotCount / 2;
        while (delta > half)
            delta -= slotCount;
        while (delta < -half)
            delta += slotCount;
        return delta;
    }

    void LoadSpriteDescs()
    {
        if (!g_SpriteDescs.empty())
            return;

        g_SpriteDescs.reserve((size_t)TextureID::Size);

        for (size_t i = 0; i < (size_t)TextureID::Size; i++)
        {
            const auto& region = Atlas::Regions[i];
            const float pageSize = (float)Atlas::PageSize;

            Graphics::Rect regionRect = {
                region.left / pageSize,
                region.top / pageSize,
                region.right / pageSize,
                region.bottom / pageSize
            };

            const float sourceWidth  = (float)region.sourceWidth;
            const float sourceHeight = (float)region.sourceHeight;
            Graphics::Rect canvasRect = {
                region.sourceLeft / sourceWidth,
                region.sourceTop / sourceHeight,
                (region.sourceLeft + (region.right - region.left)) / sourceWidth,
                (region.sourceTop + (region.bottom - region.top)) / sourceHeight
            };

            // The large lens has an alpha crop offset; use its full centered canvas.
            if (i == (size_t)TextureID::Hud2DanteLargeLens || i == (size_t)TextureID::Hud2VergilLargeLens)
                canvasRect = { 0.0f, 0.0f, 1.0f, 1.0f };

            g_SpriteDescs.emplace_back(Atlas::PagePaths[region.page], (size_t)region.page, regionRect);
            g_SpriteDescs.back().SetCanvasRect(canvasRect);
        }
    }

    constexpr TextureID GetWeaponTextureID(WeaponIDs id)
    {
        switch (id)
        {
        case WeaponIDs::RebellionDormant:
            return TextureID::RebellionDormantActive;

        case WeaponIDs::RebellionAwakened:
            return TextureID::RebellionAwakenedActive;

        case WeaponIDs::ForceEdge:
            return TextureID::ForceEdgeActive;

        case WeaponIDs::Cerberus:
            return TextureID::CerberusActive;

        case WeaponIDs::AgniRudra:
            return TextureID::AgniRudraActive;

        case WeaponIDs::Nevan:
            return TextureID::NevanActive;

        case WeaponIDs::Beowulf:
            return TextureID::BeowulfActive;

        case WeaponIDs::Yamato:
            return TextureID::YamatoActive;

        case WeaponIDs::ForceEdgeYamato:
            return TextureID::YamatoForceEdgeActive;

        case WeaponIDs::EbonyIvory:
            return TextureID::EbonyIvoryActive;

        case WeaponIDs::Shotgun:
            return TextureID::ShotgunActive;

        case WeaponIDs::Artemis:
            return TextureID::ArtemisActive;

        case WeaponIDs::Spiral:
            return TextureID::SpiralActive;

        case WeaponIDs::KalinaAnn:
            return TextureID::KalinaActive;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetNeutralPanelTextureID(size_t slot, bool activeState)
    {
        switch (slot)
        {
        case 0:
            return activeState ? TextureID::ColorlessPanel1Active : TextureID::ColorlessPanel1Inactive;

        case 1:
            return activeState ? TextureID::ColorlessPanel2Active : TextureID::ColorlessPanel2Inactive;

        case 2:
            return activeState ? TextureID::ColorlessPanel3Active : TextureID::ColorlessPanel3Inactive;

        case 3:
            return activeState ? TextureID::ColorlessPanel4Active : TextureID::ColorlessPanel4Inactive;

        case 4:
            return activeState ? TextureID::ColorlessPanel5Active : TextureID::ColorlessPanel5Inactive;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetDantePanelTextureID(size_t slot, bool activeState)
    {
        switch (slot)
        {
        case 0:
            return activeState ? TextureID::ColoredDantePanel1Active : TextureID::ColoredDantePanel1Inactive;

        case 1:
            return activeState ? TextureID::ColoredDantePanel2Active : TextureID::ColoredDantePanel2Inactive;

        case 2:
            return activeState ? TextureID::ColoredDantePanel3Active : TextureID::ColoredDantePanel3Inactive;

        case 3:
            return activeState ? TextureID::ColoredDantePanel4Active : TextureID::ColoredDantePanel4Inactive;

        case 4:
            return activeState ? TextureID::ColoredDantePanel5Active : TextureID::ColoredDantePanel5Inactive;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetVergilPanelTextureID(size_t slot, bool activeState)
    {
        switch (slot)
        {
        case 0:
            return activeState ? TextureID::ColoredVergilPanel1Active : TextureID::ColoredVergilPanel1Inactive;

        case 1:
            return activeState ? TextureID::ColoredVergilPanel2Active : TextureID::ColoredVergilPanel2Inactive;

        case 2:
            return activeState ? TextureID::ColoredVergilPanel3Active : TextureID::ColoredVergilPanel3Inactive;

        case 3:
            return activeState ? TextureID::ColoredVergilPanel4Active : TextureID::ColoredVergilPanel4Inactive;

        case 4:
            return activeState ? TextureID::ColoredVergilPanel5Active : TextureID::ColoredVergilPanel5Inactive;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetHud2DantePanelTextureID(size_t slot, bool activeState)
    {
        switch (slot)
        {
        case 0: return activeState ? TextureID::Hud2DantePanel1Active : TextureID::Hud2DantePanel1Inactive;
        case 1: return activeState ? TextureID::Hud2DantePanel2Active : TextureID::Hud2DantePanel2Inactive;
        case 2: return activeState ? TextureID::Hud2DantePanel3Active : TextureID::Hud2DantePanel3Inactive;
        case 3: return activeState ? TextureID::Hud2DantePanel4Active : TextureID::Hud2DantePanel4Inactive;
        case 4: return activeState ? TextureID::Hud2DantePanel5Active : TextureID::Hud2DantePanel5Inactive;
        default: return TextureID::Size;
        }
    }

    constexpr TextureID GetHud2VergilPanelTextureID(size_t slot, bool activeState)
    {
        switch (slot)
        {
        case 0: return activeState ? TextureID::Hud2VergilPanel1Active : TextureID::Hud2VergilPanel1Inactive;
        case 1: return activeState ? TextureID::Hud2VergilPanel2Active : TextureID::Hud2VergilPanel2Inactive;
        case 2: return activeState ? TextureID::Hud2VergilPanel3Active : TextureID::Hud2VergilPanel3Inactive;
        case 3: return activeState ? TextureID::Hud2VergilPanel4Active : TextureID::Hud2VergilPanel4Inactive;
        case 4: return activeState ? TextureID::Hud2VergilPanel5Active : TextureID::Hud2VergilPanel5Inactive;
        default: return TextureID::Size;
        }
    }

    constexpr TextureID GetHud2DanteArrowTextureID(size_t slot)
    {
        switch (slot)
        {
        case 0: return TextureID::Hud2DanteArrow1;
        case 1: return TextureID::Hud2DanteArrow2;
        case 2: return TextureID::Hud2DanteArrow3;
        case 3: return TextureID::Hud2DanteArrow4;
        case 4: return TextureID::Hud2DanteArrow5;
        default: return TextureID::Size;
        }
    }

    constexpr TextureID GetHud2VergilArrowTextureID(size_t slot)
    {
        switch (slot)
        {
        case 0: return TextureID::Hud2VergilArrow1;
        case 1: return TextureID::Hud2VergilArrow2;
        case 2: return TextureID::Hud2VergilArrow3;
        case 3: return TextureID::Hud2VergilArrow4;
        case 4: return TextureID::Hud2VergilArrow5;
        default: return TextureID::Size;
        }
    }

    constexpr TextureID GetNeutralArrowTextureID(size_t slot)
    {
        switch (slot)
        {
        case 0:
            return TextureID::ColorlessArrow1;

        case 1:
            return TextureID::ColorlessArrow2;

        case 2:
            return TextureID::ColorlessArrow3;

        case 3:
            return TextureID::ColorlessArrow4;

        case 4:
            return TextureID::ColorlessArrow5;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetDanteArrowTextureID(size_t slot)
    {
        switch (slot)
        {
        case 0:
            return TextureID::ColoredDanteArrow1;

        case 1:
            return TextureID::ColoredDanteArrow2;

        case 2:
            return TextureID::ColoredDanteArrow3;

        case 3:
            return TextureID::ColoredDanteArrow4;

        case 4:
            return TextureID::ColoredDanteArrow5;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetVergilArrowTextureID(size_t slot)
    {
        switch (slot)
        {
        case 0:
            return TextureID::ColoredVergilArrow1;

        case 1:
            return TextureID::ColoredVergilArrow2;

        case 2:
            return TextureID::ColoredVergilArrow3;

        case 3:
            return TextureID::ColoredVergilArrow4;

        case 4:
            return TextureID::ColoredVergilArrow5;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetBetaDantePanelTextureID(size_t slot, bool activeState)
    {
        switch (slot)
        {
        case 0:
            return activeState ? TextureID::BetaDantePanel1Active : TextureID::BetaDantePanel1Inactive;

        case 1:
            return activeState ? TextureID::BetaDantePanel2Active : TextureID::BetaDantePanel2Inactive;

        case 2:
            return activeState ? TextureID::BetaDantePanel3Active : TextureID::BetaDantePanel3Inactive;

        case 3:
            return activeState ? TextureID::BetaDantePanel4Active : TextureID::BetaDantePanel4Inactive;

        case 4:
            return activeState ? TextureID::BetaDantePanel5Active : TextureID::BetaDantePanel5Inactive;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetBetaVergilPanelTextureID(size_t slot, bool activeState)
    {
        switch (slot)
        {
        case 0:
            return activeState ? TextureID::BetaVergilPanel1Active : TextureID::BetaVergilPanel1Inactive;

        case 1:
            return activeState ? TextureID::BetaVergilPanel2Active : TextureID::BetaVergilPanel2Inactive;

        case 2:
            return activeState ? TextureID::BetaVergilPanel3Active : TextureID::BetaVergilPanel3Inactive;

        case 3:
            return activeState ? TextureID::BetaVergilPanel4Active : TextureID::BetaVergilPanel4Inactive;

        case 4:
            return activeState ? TextureID::BetaVergilPanel5Active : TextureID::BetaVergilPanel5Inactive;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetBetaDanteArrowTextureID(size_t slot)
    {
        switch (slot)
        {
        case 0:
            return TextureID::BetaDanteArrow1;

        case 1:
            return TextureID::BetaDanteArrow2;

        case 2:
            return TextureID::BetaDanteArrow3;

        case 3:
            return TextureID::BetaDanteArrow4;

        case 4:
            return TextureID::BetaDanteArrow5;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetBetaVergilArrowTextureID(size_t slot)
    {
        switch (slot)
        {
        case 0:
            return TextureID::BetaVergilArrow1;

        case 1:
            return TextureID::BetaVergilArrow2;

        case 2:
            return TextureID::BetaVergilArrow3;

        case 3:
            return TextureID::BetaVergilArrow4;

        case 4:
            return TextureID::BetaVergilArrow5;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetPanelTextureID(WheelThemes theme, size_t panelSlot, bool activeState)
    {
        switch (theme)
        {
        case WheelThemes::Neutral:
            return GetNeutralPanelTextureID(panelSlot, activeState);

        case WheelThemes::Dante:
            return GetDantePanelTextureID(panelSlot, activeState);

        case WheelThemes::Vergil:
            return GetVergilPanelTextureID(panelSlot, activeState);

        case WheelThemes::BetaDante:
            return GetBetaDantePanelTextureID(panelSlot, activeState);

        case WheelThemes::BetaVergil:
            return GetBetaVergilPanelTextureID(panelSlot, activeState);

        case WheelThemes::Hud2Dante:
            return GetHud2DantePanelTextureID(panelSlot, activeState);

        case WheelThemes::Hud2Vergil:
            return GetHud2VergilPanelTextureID(panelSlot, activeState);

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetArrowTextureID(WheelThemes theme, size_t panelSlot)
    {
        switch (theme)
        {
        case WheelThemes::Neutral:
            return GetNeutralArrowTextureID(panelSlot);

        case WheelThemes::Dante:
            return GetDanteArrowTextureID(panelSlot);

        case WheelThemes::Vergil:
            return GetVergilArrowTextureID(panelSlot);

        case WheelThemes::BetaDante:
            return GetBetaDanteArrowTextureID(panelSlot);

        case WheelThemes::BetaVergil:
            return GetBetaVergilArrowTextureID(panelSlot);

        case WheelThemes::Hud2Dante:
            return GetHud2DanteArrowTextureID(panelSlot);

        case WheelThemes::Hud2Vergil:
            return GetHud2VergilArrowTextureID(panelSlot);

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr TextureID GetCenterTextureID(WheelThemes theme)
    {
        switch (theme)
        {
        case WheelThemes::Neutral:
            return TextureID::ColorlessCenter;

        case WheelThemes::Dante:
            return TextureID::ColoredDanteCenter;

        case WheelThemes::Vergil:
            return TextureID::ColoredVergilCenter;

        case WheelThemes::BetaDante:
            return TextureID::BetaDanteCenter;

        case WheelThemes::BetaVergil:
            return TextureID::BetaVergilCenter;

        case WheelThemes::Hud2Dante:
            return TextureID::Hud2DanteCenter;

        case WheelThemes::Hud2Vergil:
            return TextureID::Hud2VergilCenter;

        default:
            return TextureID::Size;
        }

        return TextureID::Size;
    }

    constexpr std::vector<size_t> GetSpriteIDs(WheelThemes themeID, const std::vector<WeaponIDs>& weaponIDs)
    {
        std::vector<size_t> spriteIds;

        spriteIds.reserve(weaponIDs.size() * 6);

        // Order matters here, back to front
        {
            spriteIds.push_back((size_t)GetCenterTextureID(themeID)); // 1st: The center piece

            for (size_t i = 0; i < weaponIDs.size(); i++)
            {
                if (i > 4)
                    break;

                spriteIds.push_back((size_t)GetArrowTextureID(themeID, i)); // 2nd: The arrows
            }

            for (size_t i = 0; i < weaponIDs.size(); i++)
            {
                if (i > 4)
                    break;

                spriteIds.push_back((size_t)GetPanelTextureID(themeID, i, false)); // 3rd: The inactive panels
            }

            for (size_t i = 0; i < weaponIDs.size(); i++)
            {
                if (i > 4)
                    break;

                spriteIds.push_back((size_t)GetPanelTextureID(themeID, i, true)); // 4th: The active panels
            }

            for (size_t i = 0; i < weaponIDs.size(); i++)
            {
                if (i > 4)
                    break;

                spriteIds.push_back((size_t)GetWeaponTextureID(weaponIDs[i])); // 5th: The inactive weapons
            }

            for (size_t i = 0; i < weaponIDs.size(); i++)
            {
                if (i > 4)
                    break;

                spriteIds.push_back((size_t)GetWeaponTextureID(weaponIDs[i])); // 6th: The active weapons
            }

            for (size_t i = 0; i < weaponIDs.size(); i++)
            {
                if (i > 4)
                    break;

                spriteIds.push_back((size_t)GetWeaponTextureID(weaponIDs[i])); // 7th: The active weapon animation duplicates
            }
        }

        return spriteIds;
    }

    std::shared_ptr<Graphics::Texture2DArrayD3D11> WeaponWheel::s_pTextureArray = {};

    void WeaponWheel::PreloadTextures(ID3D11Device* pD3D11Device)
    {
        if (g_SpriteDescs.empty()) {
            LoadSpriteDescs();
            Log("[WeaponWheel] Loaded %zu atlas sprite descriptors", g_SpriteDescs.size());
        }

        if (!s_pTextureArray) {
            if (!pD3D11Device) {
                Log("[WeaponWheel] Cannot load atlas pages, null device");
                return;
            }

            const auto loadStart = std::chrono::steady_clock::now();
            std::vector<std::string> paths;
            paths.reserve(Atlas::PagePaths.size());

            for (const char* pagePath : Atlas::PagePaths)
                paths.emplace_back(pagePath);

            auto pTextureArray = std::make_shared<Graphics::Texture2DArrayD3D11>(paths, pD3D11Device, 4);
            if (!pTextureArray->IsValid()) {
                const std::string& errorMsg = pTextureArray->GetLastErrorMsg();
                if (errorMsg.empty())
                    Log("[WeaponWheel] Failed to load %zu atlas pages", paths.size());
                else
                    Log("[WeaponWheel] Failed to load %zu atlas pages: %s", paths.size(), errorMsg.c_str());
                return;
            }

            if (pTextureArray->GetWidth() != Atlas::PageSize || pTextureArray->GetHeight() != Atlas::PageSize) {
                Log("[WeaponWheel] Atlas page size mismatch: got %dx%d, expected %dx%d",
                    pTextureArray->GetWidth(), pTextureArray->GetHeight(), Atlas::PageSize, Atlas::PageSize);
                return;
            }

            s_pTextureArray = std::move(pTextureArray);
            const auto loadMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - loadStart).count();
            Log("[WeaponWheel] Texture array created with %zu textures in %.2f ms", paths.size(), loadMs);
        }
    }

    WeaponWheel::WeaponWheel(
        ID3D11Device* pD3D11Device,
        ID3D11DeviceContext* pD3D11DeviceContext,
        UINT width,
        UINT height,
        std::vector<WeaponIDs> weapons,
        WheelThemes themeID)
        : m_pD3D11Device(pD3D11Device), m_pD3D11DeviceContext(pD3D11DeviceContext), m_Width(width), m_Height(height),
        m_Weapons(weapons), m_ThemeID(themeID)
    {
        PreloadTextures(pD3D11Device);

        m_SpriteIndices.UpdateSprites(m_ThemeID, m_Weapons);

        m_pSpriteBatch = std::make_unique<Graphics::BatchedSprites>(
            m_pD3D11Device,
            m_Width,
            m_Height,
            g_SpriteDescs,
            s_pTextureArray,
            m_SpriteIndices.GetSpriteIds()
        );

        Log("[WeaponWheel] Weapon wheel initialized with theme %d", (int)m_ThemeID);

        SetWeaponsTranslations();
        InitializeAnimations();

        using RatioFlags = Graphics::BatchedSprites::RatioFlags;

        m_pSpriteBatch->SetRatioFlags((int)RatioFlags::FitToVP);
    }

    WeaponWheel::~WeaponWheel()
    {}

    void WeaponWheel::MatchTargetSize(UINT width, UINT height)
    {
        if (m_Width == width && m_Height == height)
            return;

        m_Width  = width;
        m_Height = height;

        if (m_pSpriteBatch && m_pD3D11Device)
            m_pSpriteBatch->Resize(m_pD3D11Device, width, height);
    }

    void WeaponWheel::SetWeapons(std::vector<WeaponIDs> weapons)
    {
        //An empty wheel has no sprites to animate, bail before touching the sprite arrays.
        if (weapons.empty())
            return;

        if (m_LinearEnabled && weapons == m_Weapons)
            return;

        m_PreviousWeapons = m_Weapons;
        m_Weapons = weapons;

        //The list can shrink (loadout swap, Vergil's 3 weapons), don't leave the cursor past the end.
        if (m_CurrentActiveSlot >= m_Weapons.size())
            m_CurrentActiveSlot = 0;
        if (m_PreviousActiveSlot >= m_Weapons.size())
            m_PreviousActiveSlot = 0;

        ResetLinearScroll(true);
        m_SpriteIndices.UpdateSprites(m_ThemeID, m_Weapons, m_LinearEnabled, m_LinearVergil);

        m_pSpriteBatch->ChangeSprites(m_pD3D11Device, g_SpriteDescs, m_SpriteIndices.GetSpriteIds(), s_pTextureArray);

        SetWeaponsTranslations();

        //bool shouldUnhide = unhideWheel && !IsVisible();
        //
        //if (shouldUnhide)
        //    m_AnimData.ResetHidingAnimations();

        m_AnimData.ResetHidingAnimations();

        UpdateCurrentWheelVisibility(SpriteUpdateModes::FullyVisible);
    }

    void WeaponWheel::SetWheelTheme(WheelThemes themeID)
    {
        if (m_LinearEnabled && themeID == m_ThemeID)
            return;

        m_ThemeID = themeID;

        //Log("[WeaponWheel] Theme changed to %d", (int)themeID);

        m_SpriteIndices.UpdateSprites(m_ThemeID, m_Weapons, m_LinearEnabled, m_LinearVergil);

        m_pSpriteBatch->ChangeSprites(m_pD3D11Device, g_SpriteDescs, m_SpriteIndices.GetSpriteIds(), s_pTextureArray);

        SetWeaponsTranslations();

        //bool shouldUnhide = unhideWheel && !IsVisible();
        //
        //if (shouldUnhide)
        //    m_AnimData.ResetHidingAnimations();

        m_AnimData.ResetHidingAnimations();

        UpdateCurrentWheelVisibility(SpriteUpdateModes::FullyVisible);
    }

    void WeaponWheel::SetActiveSlot(size_t slot)
    {
        const size_t newSlot = (slot < m_Weapons.size()) ? slot : 0;
        m_LinearInitialSnapPending = false;

        if (m_LinearEnabled) {
            if (m_LinearSnapScroll) {
                m_LinearSnapScroll = false;
                m_PreviousActiveSlot = m_CurrentActiveSlot;
                m_CurrentActiveSlot = newSlot;
                m_LinearScrollResidual = 0.0f;
                m_LinearScrollFrom = 0.0f;
                m_LinearScrollEaseMs = s_LinearScrollEaseMs;
            } else {
                if (newSlot == m_CurrentActiveSlot)
                    return;

                const size_t oldSlot = m_CurrentActiveSlot;
                m_PreviousActiveSlot = oldSlot;
                m_CurrentActiveSlot = newSlot;

                const int n = (int)m_Weapons.size();
                if (n > 1) {
                    const int slotDelta = ShortestSlotDelta((int)oldSlot, (int)newSlot, n);
                    m_LinearScrollFrom = m_LinearScrollResidual = m_LinearScrollResidual - (float)slotDelta;
                    m_LinearScrollEaseMs = 0.0f;
                } else {
                    m_LinearScrollFrom = m_LinearScrollResidual = 0.0f;
                    m_LinearScrollEaseMs = s_LinearScrollEaseMs;
                }
            }

            m_AnimData.ResetHidingAnimations();
            m_AnimData.ResetSwitchingAnimations();
            UpdateCurrentWheelVisibility(SpriteUpdateModes::FullyVisible);
            return;
        }

        m_LinearSnapScroll = false;
        m_PreviousActiveSlot = m_CurrentActiveSlot;
        m_CurrentActiveSlot = newSlot;

        //bool shouldUnhide = unhideWheel && !IsVisible();
        //
        //if (shouldUnhide)
        //    m_AnimData.ResetHidingAnimations();

        m_AnimData.ResetHidingAnimations();
        m_AnimData.ResetSwitchingAnimations();

        UpdateCurrentWheelVisibility(SpriteUpdateModes::FullyVisible);
    }

    void WeaponWheel::ToggleAlwaysVisible(std::optional<bool> hide)
    {
        if (hide.has_value())
            m_AlwaysVisible = *hide;
        else
            m_AlwaysVisible = !m_AlwaysVisible;

        // Unhide the wheel
        if (m_AlwaysVisible == true)
        {
            // Reset the hiding animation state so fade-out can trigger again after forced visibility.
            m_AnimData.ResetHidingAnimations();

            for (size_t i = 0; i < m_Weapons.size(); i++)
            {
                // Inactive slots opacity
                if (i != m_CurrentActiveSlot)
                {
                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetInactiveWeaponIdx(i), 1.0f);
                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetInactivePanelIdx(i), 1.0f);
                }
            }

            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(m_CurrentActiveSlot), 1.0f);
            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActivePanelIdx(m_CurrentActiveSlot), 1.0f);
            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), 1.0f);

            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetCenterPieceIdx(), 1.0f);
        }
    }

	void WeaponWheel::ToggleAnalogSwitchingUI(std::optional<bool> state, bool instant) {
		// If given a state, will set it, if not toggles the mode
		m_AnalogSwitching = state.value_or(!m_AnalogSwitching);
		if (instant && !m_AnalogSwitching)
			m_LinearOpenMs = s_LinearOpenDurMs;

		// Make sure the wheel is not invisible when toggling on
		if (m_AnalogSwitching) {
			if (instant) {
				// Skip the fade-in animation and show instantly
				m_AnimData.ResetASUnhidingAnimations(false);
				UpdateCurrentWheelVisibility(SpriteUpdateModes::FullyVisible);

				// Instantly show the analog arrows at their target opacity
				for (size_t i = 0; i < m_Weapons.size(); i++) {
					if (i != m_CurrentActiveSlot) {
						m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), s_AnalogArrowsOpacity);
					}
				}

				m_AnimData.ResetHidingAnimations(false);
			} else {
				// Use fade-in animation as before
				m_AnimData.ResetASUnhidingAnimations();
				m_AnimData.ResetHidingAnimations(false);
			}
		} else {
			// Fade out behavior remains the same regardless of instant parameter
			m_AnimData.ResetASHidingAnimations();
			m_AnimData.ResetHidingAnimations();

			m_AnimData.ResetASUnhidingAnimations(false);
		}
	}

    bool WeaponWheel::IsVisible()
    {
        // If the timer for the hiding is already hit
        bool hidingTimeoutHit = m_AnimData.HideTimerMs > GetFadeDelayMs();

        return !hidingTimeoutHit || m_AlwaysVisible || m_AnalogSwitching;
    }

    void WeaponWheel::UpdateSwitchButtonHeldEnough(bool isButtonDown, double ms) {
		if (isButtonDown) {
			if (!m_wasButtonDown) {
				// Button just pressed, start timer
				m_buttonPressStartTime = std::chrono::steady_clock::now();
				m_wasButtonDown = true;
				m_heldLongEnough = ms <= 0.0;
			} else {
				// Check if button has been held long enough
				if (!m_heldLongEnough) {
					auto currentTime = std::chrono::steady_clock::now();
					auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - m_buttonPressStartTime);
					if (elapsed.count() >= ms) {
						m_heldLongEnough = true;
					}
				}
			}
		} else {
			// Button not pressed, reset timer
			m_wasButtonDown = false;
			m_heldLongEnough = false;
		}
    }

    void WeaponWheel::OnUpdate(double ts)
    {
        // Hiding animations

        const bool shouldKeepVisible = m_AnalogSwitching || m_AlwaysVisible;
        const bool canFade = !shouldKeepVisible && m_AnimData.HideTimerMs >= GetFadeDelayMs();

        if (canFade && !m_AnimData.WheelFadeOut.AlreadyTriggeredFlag)
        {
            m_AnimData.WheelFadeOut.RunFlag = true;
            m_AnimData.WheelFadeOut.AlreadyTriggeredFlag = true;
        }

        if (canFade && !m_AnimData.ArrowFadeOut.AlreadyTriggeredFlag)
        {
            m_AnimData.ArrowFadeOut.RunFlag = true;
            m_AnimData.ArrowFadeOut.AlreadyTriggeredFlag = true;
        }

        if (canFade && !m_AnimData.ActiveWeaponFadeOut.AlreadyTriggeredFlag)
        {
            m_AnimData.ActiveWeaponFadeOut.RunFlag = true;
            m_AnimData.ActiveWeaponFadeOut.AlreadyTriggeredFlag = true;
        }

        // -----------------

        // Switching Animations

        if (!m_AnimData.WeaponSwitchScaleUp.AlreadyTriggeredFlag)
        {
            m_AnimData.WeaponSwitchScaleUp.RunFlag = true;
            m_AnimData.WeaponSwitchScaleUp.AlreadyTriggeredFlag = true;
        }

        if (!m_AnimData.WeaponSwitchBrightness.AlreadyTriggeredFlag)
        {
            m_AnimData.WeaponSwitchBrightness.RunFlag = false;
            m_AnimData.WeaponSwitchBrightness.AlreadyTriggeredFlag = true;
        }

        if (!m_AnimData.ArrowBrightness.AlreadyTriggeredFlag)
        {
            m_AnimData.ArrowBrightness.RunFlag = true;
            m_AnimData.ArrowBrightness.AlreadyTriggeredFlag = true;
        }

        // -----------------

        // Analog switching unhiding animations

        if (m_AnalogSwitching && !m_AnimData.AnalogArrowsFadeIn.AlreadyTriggeredFlag)
        {
            m_AnimData.AnalogArrowsFadeIn.RunFlag = true;
            m_AnimData.AnalogArrowsFadeIn.AlreadyTriggeredFlag = true;
        }

        // -----------------

        // Analog switching hiding animations

        if (!m_AnalogSwitching && !m_AnimData.AnalogArrowsFadeOut.AlreadyTriggeredFlag)
        {
            m_AnimData.AnalogArrowsFadeOut.RunFlag = true;
            m_AnimData.AnalogArrowsFadeOut.AlreadyTriggeredFlag = true;
        }

        // -----------------

        const double fadeDurationMs = m_LinearEnabled ? GetLinearWheelTuning().fadeDurationMs : 0.0;
        const bool instantFade = m_LinearEnabled && fadeDurationMs <= 0.0;
        const double linearFadeStep = m_LinearEnabled && fadeDurationMs > 0.0
            ? ts * (s_WheelFadeoutDur / fadeDurationMs)
            : ts;
        auto updateFade = [&](AnimState& state)
        {
            if (!state.RunFlag)
                return;

            state.pAnimation->OnUpdate(instantFade ? state.pAnimation->GetDurationMs() : linearFadeStep);
        };

        updateFade(m_AnimData.WheelFadeOut);
        updateFade(m_AnimData.ArrowFadeOut);

        if (m_AnimData.ArrowBrightness.RunFlag)
            m_AnimData.ArrowBrightness.pAnimation->OnUpdate(ts);

        updateFade(m_AnimData.ActiveWeaponFadeOut);

        if (m_AnimData.WeaponSwitchScaleUp.RunFlag)
            m_AnimData.WeaponSwitchScaleUp.pAnimation->OnUpdate(ts);

        if (m_AnimData.WeaponSwitchBrightness.RunFlag)
            m_AnimData.WeaponSwitchBrightness.pAnimation->OnUpdate(ts);

        if (m_AnimData.AnalogArrowsFadeIn.RunFlag)
            m_AnimData.AnalogArrowsFadeIn.pAnimation->OnUpdate(ts);

        if (m_AnimData.AnalogArrowsFadeOut.RunFlag)
            m_AnimData.AnalogArrowsFadeOut.pAnimation->OnUpdate(ts);

        const float linearStep = (float)ts;
        const float linearTarget = m_AnalogSwitching ? 0.0f : s_LinearOpenDurMs;
        if (m_LinearOpenMs < linearTarget)
            m_LinearOpenMs = (std::min)(linearTarget, m_LinearOpenMs + linearStep);
        else if (m_LinearOpenMs > linearTarget)
            m_LinearOpenMs = (std::max)(linearTarget, m_LinearOpenMs - linearStep);

        if (m_LinearSnapScroll) {
            m_LinearSnapScroll = false;
        } else if (m_LinearScrollEaseMs < s_LinearScrollEaseMs) {
            m_LinearScrollEaseMs = (std::min)(s_LinearScrollEaseMs, m_LinearScrollEaseMs + linearStep);
            const float t = m_LinearScrollEaseMs / s_LinearScrollEaseMs;
            const float eased = t * t * (3.0f - 2.0f * t);
            m_LinearScrollResidual = m_LinearScrollFrom * (1.0f - eased);
        }

        // Update timers
        m_AnimData.AdvanceTimers(ts);
        if (m_LinearEnabled && shouldKeepVisible)
            m_AnimData.HideTimerMs = 0.0;
    }

    float WeaponWheel::GetLinearBaseOpacity()
    {
        if (m_Weapons.empty())
            return 0.0f;

        float opacity = m_pSpriteBatch->GetOpacity(m_SpriteIndices.GetCenterPieceIdx());
        if (m_CurrentActiveSlot < m_Weapons.size() && m_CurrentActiveSlot <= 4)
            opacity = (std::min)(opacity, m_pSpriteBatch->GetOpacity(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot)));
        return std::clamp(opacity, 0.0f, 1.0f);
    }

    WeaponWheel::DisplayLayout WeaponWheel::GetDisplayLayout(float stripOffsetX, float stripSizeMultiplier) const
    {
        if (!m_LinearEnabled)
            return {};

        const auto& tuning = GetLinearWheelTuning();
        const float size = tuning.sizePercent / 100.0f * stripSizeMultiplier;
        const float offsetY = tuning.offsetYPercent / 100.0f;
        float maxItemOffsetX = 0.0f;
        float maxItemOffsetY = 0.0f;
        for (const auto& offset : tuning.itemOffsetsPercent) {
            maxItemOffsetX = (std::max)(maxItemOffsetX, std::abs(offset[0]) / 100.0f);
            maxItemOffsetY = (std::max)(maxItemOffsetY, std::abs(offset[1]) / 100.0f);
        }

        const float minX = (std::min)(-0.5f, stripOffsetX - size * (1.0f + maxItemOffsetX) * 0.5f);
        const float maxX = (std::max)(0.5f, stripOffsetX + size * (1.0f + maxItemOffsetX) * 0.5f);
        const float minY = (std::min)(-0.5f, offsetY - size * (1.0f + maxItemOffsetY) * 0.5f);
        const float maxY = (std::max)(0.5f, offsetY + size * (1.0f + maxItemOffsetY) * 0.5f);

        DisplayLayout layout{};
        layout.scale = (std::max)(maxX - minX, maxY - minY);
        layout.centerOffset = { (minX + maxX) * 0.5f, (minY + maxY) * 0.5f };
        return layout;
    }

    double WeaponWheel::GetFadeDelayMs() const
    {
        if (!m_LinearEnabled)
            return s_FadeDelay;

        return GetLinearWheelTuning().fadeDelayMs;
    }

    bool WeaponWheel::OnDraw(float stripOffsetX, float stripSizeMultiplier)
    {
        if (!m_LinearEnabled) {
            UpdateRadialIconRotations();
            return m_pSpriteBatch->Draw(m_pD3D11DeviceContext);
        }

        const size_t radialCount = m_SpriteIndices.GetRadialCount();
        const size_t spriteCount = m_SpriteIndices.GetSpriteCount();
        const size_t stripCount = spriteCount > radialCount ? spriteCount - radialCount : 0;

        const float progress = std::clamp(m_LinearOpenMs / s_LinearOpenDurMs, 0.0f, 1.0f);
        const float linearT = progress * progress * (3.0f - 2.0f * progress);
        const float radialT = 1.0f - linearT;

        const float stripOpacity = linearT * GetLinearBaseOpacity();
        const float radialOpacity = radialT;
        const auto& tuning = GetLinearWheelTuning();
        const DisplayLayout layout = GetDisplayLayout(stripOffsetX, stripSizeMultiplier);
        const float layoutScale = layout.scale;
        const float sizeMultiplier = tuning.sizePercent / 100.0f * stripSizeMultiplier;
        const float offsetY = tuning.offsetYPercent / 100.0f;
        // Strip layout is in base wheel footprints; radial cancels the shared layout so it stays in place.
        const float radialScale = (s_LinearRadialMinScale + (1.0f - s_LinearRadialMinScale) * radialT) / layoutScale;
        const float radialAngle = s_LinearRadialSpinRad * linearT;
        const float stripScale = (s_LinearStripMinScale + (1.0f - s_LinearStripMinScale) * linearT) * sizeMultiplier / layoutScale;
        const glm::vec2 radialTranslation(
            2.0f * (0.0f - layout.centerOffset.x) / layoutScale,
            -2.0f * (0.0f - layout.centerOffset.y) / layoutScale);
        const glm::vec2 stripTranslation(
            2.0f * (stripOffsetX - layout.centerOffset.x) / layoutScale,
            -2.0f * (offsetY - layout.centerOffset.y) / layoutScale);

        bool stripDrawn = false;
        bool drewAny = false;
        bool result = true;

        if (stripCount > 0 && stripOpacity > 0.0001f) {
            UpdateLinearSprites();
            result = m_pSpriteBatch->DrawRange(m_pD3D11DeviceContext, true, radialCount, stripCount,
                stripScale, 0.0f, stripOpacity, stripTranslation);
            stripDrawn = true;
            drewAny = true;
            if (!result)
                return false;
        }

        if (radialCount > 0 && radialOpacity > 0.0001f) {
            UpdateRadialIconRotations();
            result = m_pSpriteBatch->DrawRange(m_pD3D11DeviceContext, !stripDrawn, 0, radialCount,
                radialScale, radialAngle, radialOpacity, radialTranslation);
            drewAny = true;
        }

        if (!drewAny) {
            m_pSpriteBatch->Clear(m_pD3D11DeviceContext);
            return true;
        }

        return result;
    }

    void WeaponWheel::SetLinearMode(bool enabled, bool vergilLens, bool ranged)
    {
        m_LinearRanged = ranged;
        if (!m_LinearEnabled && !enabled) {
            m_LinearVergil = vergilLens;
            m_LinearSnapScroll = false;
            return;
        }

        if (m_LinearEnabled == enabled && m_LinearVergil == vergilLens)
            return;

        const bool firstActivation = enabled && !m_LinearEnabled;
        m_LinearEnabled = enabled;
        m_LinearVergil = vergilLens;

        if (firstActivation) {
            const bool snapPending = m_LinearInitialSnapPending || m_LinearSnapScroll;
            m_LinearInitialSnapPending = false;
            m_LinearOpenMs = m_AnalogSwitching ? 0.0f : s_LinearOpenDurMs;
            if (snapPending)
                ResetLinearScroll(true);
            else
                m_LinearSnapScroll = false;
        }

        if (!m_pSpriteBatch)
            return;

        const bool wasVisible = !m_Weapons.empty()
            && m_pSpriteBatch->GetOpacity(m_SpriteIndices.GetCenterPieceIdx()) > 0.001f;

        m_SpriteIndices.UpdateSprites(m_ThemeID, m_Weapons, m_LinearEnabled, m_LinearVergil);
        m_pSpriteBatch->ChangeSprites(m_pD3D11Device, g_SpriteDescs, m_SpriteIndices.GetSpriteIds(), s_pTextureArray);
        SetWeaponsTranslations();

        if (wasVisible) {
            m_AnimData.ResetHidingAnimations();
            UpdateCurrentWheelVisibility(SpriteUpdateModes::FullyVisible);
        } else {
            UpdateCurrentWheelVisibility(SpriteUpdateModes::FullyHide);
        }
    }

    void WeaponWheel::ResetLinearScroll(bool snapNextSlot)
    {
        m_LinearScrollFrom = 0.0f;
        m_LinearScrollResidual = 0.0f;
        m_LinearScrollEaseMs = s_LinearScrollEaseMs;
        m_LinearSnapScroll = snapNextSlot;
    }

    void WeaponWheel::UpdateLinearSprites()
    {
        const auto& slots = m_SpriteIndices.GetLinearSlots();
        const size_t n = slots.size();
        if (n == 0)
            return;

        static constexpr float kAnchorX[] = { -1.30f, -0.75f, -0.20f, 0.36f, 0.77f, 1.18f };
        static constexpr float kAnchorY[] = { 0.03f, 0.0f, -0.03f, 0.02f, 0.07f, 0.12f };
        static constexpr float kAnchorRadius[] = { 0.08f, 0.175f, 0.32f, 0.175f, 0.125f, 0.09f };
        static constexpr float kAnchorBrightness[] = { 0.30f, 0.65f, 1.0f, 0.65f, 0.45f, 0.30f };

        const float scroll = (float)m_CurrentActiveSlot + m_LinearScrollResidual;
        const float maxRest = n > 1 ? (float)(std::min)((size_t)2, n - 2) : 0.0f;

        for (size_t i = 0; i < n; i++) {
            const WeaponIDs weapon = m_Weapons[i];
            const glm::vec3 rotation = GetWeaponIconRotation(weapon);

            float baseRel = 0.0f;
            if (n > 1) {
                const float period = (float)n;
                baseRel = (float)i - scroll;
                while (baseRel < -2.0f)
                    baseRel += period;
                while (baseRel >= period - 2.0f)
                    baseRel -= period;
            }

            for (size_t copy = 0; copy < 2; copy++) {
                const size_t lensIdx = slots[i].Lens[copy];
                const size_t iconIdx = slots[i].Icon[copy];

                float rel = baseRel + (float)copy * (float)n;
                float fade = 0.0f;

                if (n == 1) {
                    rel = 0.0f;
                    fade = copy == 0 ? 1.0f : 0.0f;
                } else if (rel > -2.0f && rel < maxRest + 1.0f) {
                    if (rel < -1.0f)
                        fade = rel + 2.0f;
                    else if (rel > maxRest)
                        fade = (maxRest + 1.0f) - rel;
                    else
                        fade = 1.0f;
                }

                if (fade <= 0.0f) {
                    m_pSpriteBatch->SetTransform(lensIdx, glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(0.0f));
                    m_pSpriteBatch->SetOpacity(lensIdx, 0.0f);
                    m_pSpriteBatch->SetTransform(iconIdx, glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(0.0f));
                    m_pSpriteBatch->SetOpacity(iconIdx, 0.0f);
                    continue;
                }

                const float clampedRel = std::clamp(rel, -2.0f, 3.0f);
                const int anchor = std::clamp((int)std::floor(clampedRel) + 2, 0, 4);
                const float frac = std::clamp(clampedRel - (float)(anchor - 2), 0.0f, 1.0f);
                auto sample = [&](const float* values) {
                    return values[anchor] + (values[anchor + 1] - values[anchor]) * frac;
                };

                const auto& tuning = GetLinearWheelTuning();
                const float itemSpacing = tuning.itemSpacingPercent / 100.0f;
                const auto& offsetFrom = tuning.itemOffsetsPercent[std::clamp(anchor - 1, 0, 3)];
                const auto& offsetTo = tuning.itemOffsetsPercent[std::clamp(anchor, 0, 3)];
                const float offsetX = (offsetFrom[0] + (offsetTo[0] - offsetFrom[0]) * frac) / 100.0f;
                const float offsetY = (offsetFrom[1] + (offsetTo[1] - offsetFrom[1]) * frac) / 100.0f;
                const float x = (kAnchorX[2] + (sample(kAnchorX) - kAnchorX[2]) * itemSpacing + offsetX) * (m_LinearRanged ? -1.0f : 1.0f);
                const float y = sample(kAnchorY) + offsetY;
                const float radius = sample(kAnchorRadius);
                const float brightness = sample(kAnchorBrightness);
                const glm::vec3 pos(x, y, 0.0f);
                const float selectedWeight = std::clamp(1.0f - std::abs(rel), 0.0f, 1.0f);
                const float lensSize = 1.0f + (GetLinearWheelTuning().lensSizePercent / 100.0f - 1.0f) * selectedWeight;
                const float lensScale = radius * lensSize;

                const bool mirrorLens = m_LinearRanged != GetLinearWheelTuning().flipLens;
                m_pSpriteBatch->SetTransform(lensIdx, pos, glm::vec3(0.0f), glm::vec3(mirrorLens ? -lensScale : lensScale, lensScale, lensScale));
                m_pSpriteBatch->SetOpacity(lensIdx, fade);
                m_pSpriteBatch->SetBrightness(lensIdx, brightness);

                m_pSpriteBatch->SetTransform(iconIdx, pos, rotation, glm::vec3(radius * s_LinearWeaponScaleFactor));
                m_pSpriteBatch->SetOpacity(iconIdx, fade);
                m_pSpriteBatch->SetBrightness(iconIdx, brightness);
            }
        }
    }

    void WeaponWheel::UpdateRadialIconRotations()
    {
        for (size_t i = 0; i < m_Weapons.size(); i++) {
            const glm::vec3 rotation = GetWeaponIconRotation(m_Weapons[i]);
            const size_t indices[] = {
                m_SpriteIndices.GetInactiveWeaponIdx(i),
                m_SpriteIndices.GetActiveWeaponIdx(i),
                m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(i),
            };
            for (size_t idx : indices) {
                if (m_pSpriteBatch->GetRotation(idx) != rotation)
                    m_pSpriteBatch->RotateTo(idx, rotation);
            }
        }
    }

    ID3D11ShaderResourceView* WeaponWheel::GetSRV()
    {
        return m_pSpriteBatch->GetRTSRV();
    }

    const std::string& WeaponWheel::GetLastRenderingErrorMsg()
    {
        return m_pSpriteBatch->GetLastErrorMsg();
    }

    HRESULT WeaponWheel::GetLastRenderingErrorCode()
    {
        return m_pSpriteBatch->GetLastErrorCode();
    }

    void WeaponWheel::InitializeAnimations()
    {
        // The animation descriptions are set here

        // Wheel fading out animation
        {
            m_AnimData.WheelFadeOut.pAnimation =
                std::make_unique<GenericAnimation>(s_WheelFadeoutDur, &m_AnimData.WheelFadeOut);

            // Before the animation starts
            m_AnimData.WheelFadeOut.pAnimation->SetOnStart([this](GenericAnimation* pAnim)
                {
                    // Ensure the state is set to normal
                    UpdateCurrentWheelVisibility(SpriteUpdateModes::FullyVisible);
                });

            // On update
            m_AnimData.WheelFadeOut.pAnimation->SetOnUpdate([this](GenericAnimation* pAnim)
                {
                    const auto progress = pAnim->GetProgressNormalized();

                    for (size_t i = 0; i < m_Weapons.size(); i++)
                    {
                        // Inactive slots opacity
                        if (i != m_CurrentActiveSlot)
                        {
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetInactiveWeaponIdx(i), 1.0f - progress);
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetInactivePanelIdx(i), 1.0f - progress);
                        }
                        else // Active slots opacity
                        {
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), 1.0f - progress);
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActivePanelIdx(i), 1.0f - progress);
                        }
                    }

                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetCenterPieceIdx(), 1.0f - progress);
                });

            // After the animation ends
            m_AnimData.WheelFadeOut.pAnimation->SetOnEnd([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;
                });

            // When reset
            m_AnimData.WheelFadeOut.pAnimation->SetOnReset([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    UpdateCurrentWheelVisibility(SpriteUpdateModes::FullyVisible);
                });
        }

        // Selection arrow fading out animation
        {
            m_AnimData.ArrowFadeOut.pAnimation =
                std::make_unique<GenericAnimation>(s_ArrowFadeAnimDur, &m_AnimData.ArrowFadeOut);

            // Before the animation starts
            m_AnimData.ArrowFadeOut.pAnimation->SetOnStart([this](GenericAnimation* pAnim)
                {
                    // Ensure the state is set to normal
                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(m_CurrentActiveSlot), 1.0f);
                });

            // On update
            m_AnimData.ArrowFadeOut.pAnimation->SetOnUpdate([this](GenericAnimation* pAnim)
                {
                    const auto progress = pAnim->GetProgressNormalized();

                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(m_CurrentActiveSlot), 1.0f - progress);
                });

            // After the animation ends
            m_AnimData.ArrowFadeOut.pAnimation->SetOnEnd([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(m_CurrentActiveSlot), 0.0f);
                });

            // When reset
            m_AnimData.ArrowFadeOut.pAnimation->SetOnReset([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(m_CurrentActiveSlot), 1.0f);
                });
        }

        // Selection arrow brightness animation when switching weapons
        {
            m_AnimData.ArrowBrightness.pAnimation =
                std::make_unique<GenericAnimation>(s_SwitchBrightnessAnimDur, &m_AnimData.ArrowBrightness);

            // Before the animation starts
            m_AnimData.ArrowBrightness.pAnimation->SetOnStart([this](GenericAnimation* pAnim)
                {
                    // Ensure the active weapon is at normal brightness
                    m_pSpriteBatch->SetBrightness(m_SpriteIndices.GetArrowIdx(m_CurrentActiveSlot), 1.0f);
                });

            // On update
            m_AnimData.ArrowBrightness.pAnimation->SetOnUpdate([this](GenericAnimation* pAnim)
                {
                    const auto progress = pAnim->GetProgressNormalized();

                    m_pSpriteBatch->SetBrightness(m_SpriteIndices.GetArrowIdx(m_CurrentActiveSlot), progress * 5.18f);
                });

            // After the animation ends
            m_AnimData.ArrowBrightness.pAnimation->SetOnEnd([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    m_pSpriteBatch->SetBrightness(m_SpriteIndices.GetArrowIdx(m_CurrentActiveSlot), 1.0f);
                });

            // When reset
            m_AnimData.ArrowBrightness.pAnimation->SetOnReset([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    m_pSpriteBatch->SetBrightness(m_SpriteIndices.GetArrowIdx(m_CurrentActiveSlot), 1.0f);
                    UpdateCurrentWheelVisibility(SpriteUpdateModes::FullyVisible);
                });
        }

        // Active weapon sprite fading out animation
        {
            m_AnimData.ActiveWeaponFadeOut.pAnimation =
                std::make_unique<GenericAnimation>(s_ActiveWeaponFadeoutDur, &m_AnimData.ActiveWeaponFadeOut);

            // Before the animation starts
            m_AnimData.ActiveWeaponFadeOut.pAnimation->SetOnStart([this](GenericAnimation* pAnim)
                {
                    // Ensure the active weapon is at full opacity
                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), 1.0f);
                });

            // On update
            m_AnimData.ActiveWeaponFadeOut.pAnimation->SetOnUpdate([this](GenericAnimation* pAnim)
                {
                    const auto progress = pAnim->GetProgressNormalized();

                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), 1.0f - progress);
                });

            // After the animation ends
            m_AnimData.ActiveWeaponFadeOut.pAnimation->SetOnEnd([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;
                });

            // When reset
            m_AnimData.ActiveWeaponFadeOut.pAnimation->SetOnReset([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), 1.0f);
                });
        }

        // Weapon sprite brightness animation when switching to weapon
        {
            m_AnimData.WeaponSwitchBrightness.pAnimation =
                std::make_unique<GenericAnimation>(s_SwitchBrightnessAnimDur, &m_AnimData.WeaponSwitchBrightness);

            // Before the animation starts
            m_AnimData.WeaponSwitchBrightness.pAnimation->SetOnStart([this](GenericAnimation* pAnim)
                {
                    // Ensure the active weapon is at normal brightness
                    m_pSpriteBatch->SetBrightness(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), 1.0f);
                });

            // On update
            m_AnimData.WeaponSwitchBrightness.pAnimation->SetOnUpdate([this](GenericAnimation* pAnim)
                {
                    const auto progress = pAnim->GetProgressNormalized();

                    m_pSpriteBatch->SetBrightness(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), progress * 3.18f);
                });

            // After the animation ends
            m_AnimData.WeaponSwitchBrightness.pAnimation->SetOnEnd([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    m_pSpriteBatch->SetBrightness(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), 1.0f);
                });

            // When reset
            m_AnimData.WeaponSwitchBrightness.pAnimation->SetOnReset([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    m_pSpriteBatch->SetBrightness(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), 1.0f);
                });
        }

        // Weapon scale animation when switching to weapon
        {
            m_AnimData.WeaponSwitchScaleUp.pAnimation =
                std::make_unique<GenericAnimation>(s_SwitchScaleAnimDur, &m_AnimData.WeaponSwitchScaleUp);

            // Before the animation starts
            m_AnimData.WeaponSwitchScaleUp.pAnimation->SetOnStart([this](GenericAnimation* pAnim)
                {
                    m_pSpriteBatch->SetOpacity(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), 0.0f);

                    m_pSpriteBatch->SetBrightness(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), 1.0f);

                    m_pSpriteBatch->ScaleTo(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), glm::vec3(1.0f));
                });

            // On update
            m_AnimData.WeaponSwitchScaleUp.pAnimation->SetOnUpdate([this](GenericAnimation* pAnim)
                {
                    const auto progress = pAnim->GetProgressNormalized();

                    m_pSpriteBatch->SetOpacity(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), progress * 0.9f);

                    m_pSpriteBatch->SetBrightness(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), progress * 3.18f);

                    m_pSpriteBatch->ScaleTo(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot),
                        s_MeleeActiveSlotTransforms[m_CurrentActiveSlot].Scale * float(progress) * 1.5f);
                });

            // After the animation ends
            m_AnimData.WeaponSwitchScaleUp.pAnimation->SetOnEnd([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    m_pSpriteBatch->SetOpacity(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), 0.0f);

                    m_pSpriteBatch->SetBrightness(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), 1.0f);

                    m_pSpriteBatch->ScaleTo(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), glm::vec3(0.5));
                });

            // When reset
            m_AnimData.WeaponSwitchScaleUp.pAnimation->SetOnReset([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    m_pSpriteBatch->SetOpacity(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), 0.0f);

                    m_pSpriteBatch->SetBrightness(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), 1.0f);

                    m_pSpriteBatch->ScaleTo(
                        m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), glm::vec3(1.0f));
                });
        }

        // Analog weapon selection arrow fading in animation
        {
            m_AnimData.AnalogArrowsFadeIn.pAnimation =
                std::make_unique<GenericAnimation>(s_AnalogArrowFadInAnimDur, &m_AnimData.AnalogArrowsFadeIn);

            // Before the animation starts
            m_AnimData.AnalogArrowsFadeIn.pAnimation->SetOnStart([this](GenericAnimation* pAnim)
                {
                    // Ensure the state is set to normal
                    for (size_t i = 0; i < m_Weapons.size(); i++) {
                        if (i != m_CurrentActiveSlot) {
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), 0.05f);
                        }
                    }
                });

            // On update
            m_AnimData.AnalogArrowsFadeIn.pAnimation->SetOnUpdate([this](GenericAnimation* pAnim)
                {
                    const auto progress = pAnim->GetProgressNormalized();

                    for (size_t i = 0; i < m_Weapons.size(); i++) {
                        if (i != m_CurrentActiveSlot) {
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), std::min(0.0f + float(progress), s_AnalogArrowsOpacity));
                        }
                    }
                });

            // After the animation ends
            m_AnimData.AnalogArrowsFadeIn.pAnimation->SetOnEnd([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    for (size_t i = 0; i < m_Weapons.size(); i++) {
                        if (i != m_CurrentActiveSlot) {
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), s_AnalogArrowsOpacity);
                        }
                    }
                });

            // When reset
            m_AnimData.AnalogArrowsFadeIn.pAnimation->SetOnReset([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    for (size_t i = 0; i < m_Weapons.size(); i++) {
                        if (i != m_CurrentActiveSlot) {
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), s_AnalogArrowsOpacity);
                        }
                    }
                });
        }

        // Analog weapon selection arrow fading out animation
        {
            m_AnimData.AnalogArrowsFadeOut.pAnimation =
                std::make_unique<GenericAnimation>(s_ArrowFadeAnimDur, &m_AnimData.AnalogArrowsFadeOut);

            // Before the animation starts
            m_AnimData.AnalogArrowsFadeOut.pAnimation->SetOnStart([this](GenericAnimation* pAnim)
                {
                    // Ensure the state is set to normal
                    for (size_t i = 0; i < m_Weapons.size(); i++) {
                        if (i != m_CurrentActiveSlot) {
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), s_AnalogArrowsOpacity);
                        }
                    }
                });

            // On update
            m_AnimData.AnalogArrowsFadeOut.pAnimation->SetOnUpdate([this](GenericAnimation* pAnim)
                {
                    const auto progress = pAnim->GetProgressNormalized();

                    for (size_t i = 0; i < m_Weapons.size(); i++) {
                        if (i != m_CurrentActiveSlot) {
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), s_AnalogArrowsOpacity - s_AnalogArrowsOpacity * float(progress));
                        }
                    }
                });

            // After the animation ends
            m_AnimData.AnalogArrowsFadeOut.pAnimation->SetOnEnd([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    for (size_t i = 0; i < m_Weapons.size(); i++) {
                        if (i != m_CurrentActiveSlot) {
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), 0.0f);
                        }
                    }
                });

            // When reset
            m_AnimData.AnalogArrowsFadeOut.pAnimation->SetOnReset([this](GenericAnimation* pAnim)
                {
                    AnimState* pAnimState = reinterpret_cast<AnimState*>(pAnim->GetCustomDataPointer());

                    pAnimState->RunFlag = false;

                    for (size_t i = 0; i < m_Weapons.size(); i++) {
                        if (i != m_CurrentActiveSlot) {
                            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), s_AnalogArrowsOpacity);
                        }
                    }
                });
        }
    }

    void WeaponWheel::SetWeaponsTranslations()
    {
        for (size_t i = 0; i < m_Weapons.size(); i++)
        {
            const glm::vec3 rotation = GetWeaponIconRotation(m_Weapons[i]);

            // Set the transformation for the inactive weapon sprites
            m_pSpriteBatch->SetTransform(
                m_SpriteIndices.GetInactiveWeaponIdx(i),
                s_MeleeInactiveSlotTransforms[i].Translation,
                rotation,
                s_WeaponNormalInactiveScales[(size_t)m_Weapons[i]]
            );

            m_pSpriteBatch->SetBrightness(
                m_SpriteIndices.GetInactiveWeaponIdx(i),
                Atlas::InactiveBrightness(GetWeaponTextureID(m_Weapons[i]))
            );

            // Set the transformation for the active weapon sprites
            m_pSpriteBatch->SetTransform(
                m_SpriteIndices.GetActiveWeaponIdx(i),
                s_MeleeActiveSlotTransforms[i].Translation,
                rotation,
                s_WeaponNormalActiveScales[(size_t)m_Weapons[i]]
            );

            // Set the transformation for the duplicated weapon sprites
            m_pSpriteBatch->SetTransform(
                m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(i),
                s_MeleeActiveSlotTransforms[i].Translation,
                rotation,
                s_WeaponNormalActiveScales[(size_t)m_Weapons[i]]
            );

            // Hide the duplicated weapon sprites by default
            m_pSpriteBatch->SetOpacity(
                m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(i),
                0.0f
            );
        }
    }

    void WeaponWheel::SetInactiveOpacity(float opacity)
    {
        for (size_t i = 0; i < m_Weapons.size(); i++)
        {
            if (i != m_CurrentActiveSlot)
                m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetInactiveWeaponIdx(i), opacity);
        }
    }

    void WeaponWheel::SetActiveWeaponOpacity(float opacity)
    {
        if (m_CurrentActiveSlot > 4) // 5 slots is max
            return;

        m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), opacity);
    }

    void WeaponWheel::UpdateCurrentWheelVisibility(SpriteUpdateModes mode)
    {
        if (m_Weapons.empty() || m_CurrentActiveSlot >= m_Weapons.size())
            return;

        // Before changing anything do this so if needed old state gets backed up

        // Center piece
        float centerPieceOpacity = 0.0f;

        // Current active slot
        float activePanelOpacity = 0.0f;
        float activeWeaponOpacity = 0.0f;
        float activeArrowVisibility = 0.0f;

        switch (mode)
        {
        //case SpriteUpdateModes::KeepVisibility:
        //{
        //    centerPieceOpacity = m_pSpriteBatch->GetOpacity((size_t)GetCenterTextureID(m_ThemeID));
        //
        //    activePanelOpacity = m_pSpriteBatch->GetOpacity((size_t)GetPanelTextureID(m_ThemeID, m_PreviousActiveSlot, true));
        //    activeWeaponOpacity = m_pSpriteBatch->GetOpacity((size_t)GetWeaponTextureID(m_PreviousWeapons[m_PreviousActiveSlot]));
        //    activeArrowVisibility = m_pSpriteBatch->GetOpacity((size_t)GetArrowTextureID(m_ThemeID, m_PreviousActiveSlot));
        //} break;

        case SpriteUpdateModes::FullyVisible:
        {
            centerPieceOpacity = 1.0f;

            activePanelOpacity = 1.0f;
            activeWeaponOpacity = 1.0f;
            activeArrowVisibility = 1.0f;
        } break;

        case SpriteUpdateModes::FullyHide:
        {
            centerPieceOpacity = 0.0f;

            activePanelOpacity = 0.0f;
            activeWeaponOpacity = 0.0f;
            activeArrowVisibility = 0.0f;
        } break;

        default:
            break;
        }

        // Set the state to thee normal non active state
        for (size_t i = 0; i < m_Weapons.size(); i++) {
            float inactiveWeaponOpacity = 0.0f;
            float inactivePanelOpacity = 0.0f;

            switch (mode)
            {
                //case SpriteUpdateModes::KeepVisibility:
                //{
                //    if (i != m_PreviousActiveSlot)
                //    {
                //        inactiveWeaponOpacity = m_pSpriteBatch->GetOpacity((size_t)GetWeaponTextureID(m_PreviousWeapons[i]));
                //        inactivePanelOpacity = m_pSpriteBatch->GetOpacity((size_t)GetPanelTextureID(m_ThemeID, i, false));
                //    }
                //    else
                //    {
                //        inactiveWeaponOpacity = m_pSpriteBatch->GetOpacity((size_t)GetWeaponTextureID(m_PreviousWeapons[i]));
                //        inactivePanelOpacity = m_pSpriteBatch->GetOpacity((size_t)GetPanelTextureID(m_ThemeID, i, true));
                //    }
                //} break;

                case SpriteUpdateModes::FullyVisible:
                {
                    inactiveWeaponOpacity = 1.0f;
                    inactivePanelOpacity = 1.0f;
                } break;

                case SpriteUpdateModes::FullyHide:
                {
                    inactiveWeaponOpacity = 0.0f;
                    inactivePanelOpacity = 0.0f;
                } break;

                default:
                    break;
            }

            // Set inactive texture opacities
            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetInactiveWeaponIdx(i), inactiveWeaponOpacity);
            m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetInactivePanelIdx(i), inactivePanelOpacity);

            // Hide all active textures that aren't related to the current active slot
            if (i != m_CurrentActiveSlot)
            {
                m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActivePanelIdx(i), 0.0f);
                m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActiveWeaponIdx(i), 0.0f);
                m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(i), 0.0f);
                m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), 0.0f);
            }
        }

        // Set the opacity of the current slot's active weapon and panel to the opacity of the previous active slot
        m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActivePanelIdx(m_CurrentActiveSlot), activePanelOpacity);
        m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), activeWeaponOpacity);

        // Set the center piece opacity
        m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetCenterPieceIdx(), centerPieceOpacity);

        // Hide the inactive weapon texture, inactive panel texture and duplicate weapon texture for the current active slot
        m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetInactiveWeaponIdx(m_CurrentActiveSlot), 0.0f);
        m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetInactivePanelIdx(m_CurrentActiveSlot), 0.0f);
        m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActiveWeaponAnimationDupeIdx(m_CurrentActiveSlot), 0.0f);

        m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(m_CurrentActiveSlot), activeArrowVisibility);
        m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActivePanelIdx(m_CurrentActiveSlot), activePanelOpacity);
        m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetActiveWeaponIdx(m_CurrentActiveSlot), activeWeaponOpacity);

        // If in analog switching mode, make sure the other arrows are semi-visible
        if (m_AnalogSwitching)
        {
            for (size_t i = 0; i < m_Weapons.size(); i++)
            {
                if (i != m_CurrentActiveSlot)
                    m_pSpriteBatch->SetOpacity(m_SpriteIndices.GetArrowIdx(i), 0.55f);
            }
        }

        // Consume the old trackers
        m_PreviousActiveSlot = m_CurrentActiveSlot;
        m_PreviousWeapons = m_Weapons;
    }

    void WeaponWheel::SpriteIndices::UpdateSprites(WheelThemes themeId, const std::vector<WeaponIDs>& weaponIds,
        bool linearEnabled, bool vergilLens)
    {
        m_SpriteIds.clear();
        m_LinearSlots.clear();
        m_SpriteIds.reserve(weaponIds.size() * 6 + (linearEnabled ? weaponIds.size() * 4 : 0));

        // Add the needed sprite ids to the list and store the index of the id for each one
        {
            // Order matters here, back to front

            // 1st: The center piece
            {
                m_CenterPieceIdx = m_SpriteIds.size();
                m_SpriteIds.push_back((size_t)GetCenterTextureID(themeId));
            }

            // 2nd: The arrows
            {
                m_ArrowsIdx.clear();
                m_ArrowsIdx.reserve(weaponIds.size());
                for (size_t i = 0; i < weaponIds.size(); i++)
                {
                    if (i > 4)
                        break;

                    m_ArrowsIdx.push_back(m_SpriteIds.size());
                    m_SpriteIds.push_back((size_t)GetArrowTextureID(themeId, i));
                }
            }

            // 3rd: The inactive panels
            {
                m_InactivePanelsIdx.clear();
                m_InactivePanelsIdx.reserve(weaponIds.size());
                for (size_t i = 0; i < weaponIds.size(); i++)
                {
                    if (i > 4)
                        break;

                    m_InactivePanelsIdx.push_back(m_SpriteIds.size());
                    m_SpriteIds.push_back((size_t)GetPanelTextureID(themeId, i, false));
                }
            }

            // 4th: The active panels
            {
                m_ActivePanelsIdx.clear();
                m_ActivePanelsIdx.reserve(weaponIds.size());
                for (size_t i = 0; i < weaponIds.size(); i++)
                {
                    if (i > 4)
                        break;

                    m_ActivePanelsIdx.push_back(m_SpriteIds.size());
                    m_SpriteIds.push_back((size_t)GetPanelTextureID(themeId, i, true));
                }
            }

            // 5th: The inactive weapons
            {
                m_InactiveWeaponsIdx.clear();
                m_InactiveWeaponsIdx.reserve(weaponIds.size());
                for (size_t i = 0; i < weaponIds.size(); i++)
                {
                    if (i > 4)
                        break;

                    m_InactiveWeaponsIdx.push_back(m_SpriteIds.size());
                    m_SpriteIds.push_back((size_t)GetWeaponTextureID(weaponIds[i]));
                }
            }

            // 6th: The active weapons
            {
                m_ActiveWeaponsIdx.clear();
                m_ActiveWeaponsIdx.reserve(weaponIds.size());
                for (size_t i = 0; i < weaponIds.size(); i++)
                {
                    if (i > 4)
                        break;

                    m_ActiveWeaponsIdx.push_back(m_SpriteIds.size());
                    m_SpriteIds.push_back((size_t)GetWeaponTextureID(weaponIds[i]));
                }
            }

            // 7th: The active weapon animation duplicates
            {
                m_ActiveWeaponAnimationDupesIdx.clear();
                m_ActiveWeaponAnimationDupesIdx.reserve(weaponIds.size());
                for (size_t i = 0; i < weaponIds.size(); i++)
                {
                    if (i > 4)
                        break;

                    m_ActiveWeaponAnimationDupesIdx.push_back(m_SpriteIds.size());
                    m_SpriteIds.push_back((size_t)GetWeaponTextureID(weaponIds[i]));
                }
            }
        }

        m_RadialCount = m_SpriteIds.size();

        if (linearEnabled) {
            const size_t lensId = (size_t)(vergilLens ? TextureID::Hud2VergilLargeLens : TextureID::Hud2DanteLargeLens);
            m_LinearSlots.reserve(weaponIds.size());
            for (size_t i = 0; i < weaponIds.size(); i++) {
                if (i > 4)
                    break;

                LinearSlotIndices slot{};
                slot.Lens[0] = m_SpriteIds.size();
                m_SpriteIds.push_back(lensId);
                slot.Icon[0] = m_SpriteIds.size();
                m_SpriteIds.push_back((size_t)GetWeaponTextureID(weaponIds[i]));
                slot.Lens[1] = m_SpriteIds.size();
                m_SpriteIds.push_back(lensId);
                slot.Icon[1] = m_SpriteIds.size();
                m_SpriteIds.push_back((size_t)GetWeaponTextureID(weaponIds[i]));
                m_LinearSlots.push_back(slot);
            }
        }
    }
}
