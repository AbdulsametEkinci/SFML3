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
}

const HorizontalThreeSliceSkin*
UiSkinRegistry::findHorizontalThreeSlice(SkinId id) const
{
    const auto found = m_horizontalThreeSlices.find(id);
    return found != m_horizontalThreeSlices.end()
               ? &found->second
               : nullptr;
}

const SpriteSkin* UiSkinRegistry::findSprite(SkinId id) const
{
    const auto found = m_sprites.find(id);
    return found != m_sprites.end() ? &found->second : nullptr;
}
}
