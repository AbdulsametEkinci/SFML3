#include "UiSkinRegistry.hpp"

namespace UI
{
UiSkinRegistry::UiSkinRegistry()
{
    // BigBar_Base is a patch atlas. The 64 px gaps between these source
    // rectangles are authoring space and must never be sampled.
    m_horizontalThreeSlices.emplace(
        SkinId::BigBarBase,
        HorizontalThreeSliceSkin{
            "Assets/UI Elements/UI Elements/Bars/BigBar_Base.png",
            {{0, 0}, {64, 64}},
            {{128, 0}, {64, 64}},
            {{256, 0}, {64, 64}},
        });
    m_horizontalThreeSlices.emplace(
        SkinId::SmallBarBase,
        HorizontalThreeSliceSkin{
            "Assets/UI Elements/UI Elements/Bars/SmallBar_Base.png",
            {{0, 0}, {64, 64}},
            {{128, 0}, {64, 64}},
            {{256, 0}, {64, 64}},
        });
    m_horizontalThreeSlices.emplace(
        SkinId::BigRibbonBlue,
        HorizontalThreeSliceSkin{
            "Assets/UI Elements/UI Elements/Ribbons/BigRibbons.png",
            {{0, 0}, {128, 128}},
            {{192, 0}, {64, 128}},
            {{320, 0}, {128, 128}},
        });
    m_horizontalThreeSlices.emplace(
        SkinId::SwordBlue,
        HorizontalThreeSliceSkin{
            "Assets/UI Elements/UI Elements/Swords/Swords.png",
            {{0, 0}, {128, 128}},
            {{192, 0}, {64, 128}},
            {{320, 0}, {128, 128}},
        });
    m_horizontalThreeSlices.emplace(
        SkinId::SwordRed,
        HorizontalThreeSliceSkin{
            "Assets/UI Elements/UI Elements/Swords/Swords.png",
            {{0, 128}, {128, 128}},
            {{192, 128}, {64, 128}},
            {{320, 128}, {128, 128}},
        });

    // SpecialPaper is a nine-slice atlas with 64 px authoring gaps between
    // the source patches. The menu repeats these patches instead of scaling
    // them so the pixel-art border stays intact.
    m_nineSlices.emplace(
        SkinId::SpecialPaper,
        NineSliceSkin{
            "Assets/UI Elements/UI Elements/Papers/SpecialPaper.png",
            {{0, 0}, {64, 64}},
            {{128, 0}, {64, 64}},
            {{256, 0}, {64, 64}},
            {{0, 128}, {64, 64}},
            {{128, 128}, {64, 64}},
            {{256, 128}, {64, 64}},
            {{0, 256}, {64, 64}},
            {{128, 256}, {64, 64}},
            {{256, 256}, {64, 64}},
        });

    m_nineSlices.emplace(
        SkinId::Banner,
        NineSliceSkin{
            "Assets/UI Elements/UI Elements/Banners/Banner.png",
            {{0, 0}, {128, 128}},
            {{192, 0}, {64, 128}},
            {{320, 0}, {128, 128}},
            {{0, 192}, {128, 64}},
            {{192, 192}, {64, 64}},
            {{320, 192}, {128, 64}},
            {{0, 320}, {128, 128}},
            {{192, 320}, {64, 128}},
            {{320, 320}, {128, 128}},
        });

    m_sprites.emplace(
        SkinId::BannerSlot,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Banners/Banner_Slots.png",
            {{64, 64}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::BannerSlotMidRight,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Banners/Banner_Slots.png",
            {{128, 64}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::RegularPaperMid,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Papers/RegularPaper.png",
            {{128, 128}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::WoodResourceIcon,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Icons/Icon_02.png",
            {{0, 0}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::MeatResourceIcon,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Icons/Icon_04.png",
            {{0, 0}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::GoldResourceIcon,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Icons/Icon_03.png",
            {{0, 0}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::BigBarFill,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Bars/BigBar_Fill.png",
            {{0, 0}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::SmallBarFill,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Bars/SmallBar_Fill.png",
            {{0, 0}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::AttackOrderIcon,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Icons/Icon_05.png",
            {{0, 0}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::DefenceOrderIcon,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Icons/Icon_06.png",
            {{0, 0}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::WarriorAvatar,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Human Avatars/Avatars_01.png",
            {{0, 0}, {256, 256}},
        });
    m_sprites.emplace(
        SkinId::LancerAvatar,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Human Avatars/Avatars_02.png",
            {{0, 0}, {256, 256}},
        });
    m_sprites.emplace(
        SkinId::ArcherAvatar,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Human Avatars/Avatars_03.png",
            {{0, 0}, {256, 256}},
        });
    m_sprites.emplace(
        SkinId::Icon09,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Icons/Icon_09.png",
            {{0, 0}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::Icon12,
        SpriteSkin{
            "Assets/UI Elements/UI Elements/Icons/Icon_12.png",
            {{0, 0}, {64, 64}},
        });
    m_sprites.emplace(
        SkinId::Tool01,
        SpriteSkin{
            "Assets/Resources/Tools/Tool_01.png",
            {{16, 16}, {32, 32}},
        });
    m_sprites.emplace(
        SkinId::Tool02,
        SpriteSkin{
            "Assets/Resources/Tools/Tool_02.png",
            {{16, 16}, {32, 32}},
        });
    m_sprites.emplace(
        SkinId::Tool03,
        SpriteSkin{
            "Assets/Resources/Tools/Tool_03.png",
            {{16, 16}, {32, 32}},
        });
    m_sprites.emplace(
        SkinId::Tool04,
        SpriteSkin{
            "Assets/Resources/Tools/Tool_04.png",
            {{16, 16}, {32, 32}},
        });

    // Cursor_01 contains transparent atlas padding. The arrow tip begins at
    // (22, 17), so that authored point is the logical mouse hotspot.
    m_mouseCursors.emplace(
        SkinId::Cursor01,
        MouseCursorSkin{
            "Assets/UI Elements/UI Elements/Cursors/Cursor_01.png",
            {{0, 0}, {64, 64}},
            {22.0f, 17.0f},
        });
    m_mouseCursors.emplace(
        SkinId::Cursor02,
        MouseCursorSkin{
            "Assets/UI Elements/UI Elements/Cursors/Cursor_02.png",
            {{0, 0}, {64, 64}},
            {25.0f, 17.0f},
        });
    m_mouseCursors.emplace(
        SkinId::Cursor03,
        MouseCursorSkin{
            "Assets/UI Elements/UI Elements/Cursors/Cursor_03.png",
            {{0, 0}, {64, 64}},
            {25.0f, 17.0f},
        });
    m_mouseCursors.emplace(
        SkinId::AttackOrderIcon,
        MouseCursorSkin{
            "Assets/UI Elements/UI Elements/Icons/Icon_05.png",
            {{0, 0}, {64, 64}},
            {32.0f, 32.0f},
        });
    m_mouseCursors.emplace(
        SkinId::DefenceOrderIcon,
        MouseCursorSkin{
            "Assets/UI Elements/UI Elements/Icons/Icon_06.png",
            {{0, 0}, {64, 64}},
            {32.0f, 32.0f},
        });

    m_placementCursors.emplace(
        SkinId::Cursor04,
        PlacementCursorSkin{
            "Assets/UI Elements/UI Elements/Cursors/Cursor_04.png",
            {{0, 0}, {32, 32}},
            {{96, 0}, {32, 32}},
            {{0, 96}, {32, 32}},
            {{96, 96}, {32, 32}},
        });
}

const HorizontalThreeSliceSkin*
UiSkinRegistry::findHorizontalThreeSlice(SkinId id) const
{
    const auto found = m_horizontalThreeSlices.find(id);
    return found != m_horizontalThreeSlices.end()
               ? &found->second
               : nullptr;
}

const NineSliceSkin* UiSkinRegistry::findNineSlice(SkinId id) const
{
    const auto found = m_nineSlices.find(id);
    return found != m_nineSlices.end()
               ? &found->second
               : nullptr;
}

const SpriteSkin* UiSkinRegistry::findSprite(SkinId id) const
{
    const auto found = m_sprites.find(id);
    return found != m_sprites.end() ? &found->second : nullptr;
}

const MouseCursorSkin* UiSkinRegistry::findMouseCursor(
    SkinId id) const
{
    const auto found = m_mouseCursors.find(id);
    return found != m_mouseCursors.end()
               ? &found->second
               : nullptr;
}

const PlacementCursorSkin* UiSkinRegistry::findPlacementCursor(
    SkinId id) const
{
    const auto found = m_placementCursors.find(id);
    return found != m_placementCursors.end()
               ? &found->second
               : nullptr;
}
}
