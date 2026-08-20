#include "UiAssets.hpp"

namespace UI
{
namespace
{
template <typename Skin>
AssetView<Skin> view(
    const Skin* skin,
    const UiTextureCache& textures)
{
    return skin
               ? AssetView<Skin>{
                     skin,
                     textures.find(skin->texturePath),
                 }
               : AssetView<Skin>{};
}
}

bool UiAssets::loadSprite(SkinId id)
{
    const SpriteSkin* skin = m_skins.findSprite(id);
    return skin && m_textures.load(skin->texturePath);
}

bool UiAssets::loadThreeSlice(SkinId id)
{
    const HorizontalThreeSliceSkin* skin =
        m_skins.findHorizontalThreeSlice(id);
    return skin && m_textures.load(skin->texturePath);
}

bool UiAssets::loadNineSlice(SkinId id)
{
    const NineSliceSkin* skin = m_skins.findNineSlice(id);
    return skin && m_textures.load(skin->texturePath);
}

bool UiAssets::loadPlacementCursor(SkinId id)
{
    const PlacementCursorSkin* skin =
        m_skins.findPlacementCursor(id);
    return skin && m_textures.load(skin->texturePath);
}

bool UiAssets::loadMouseCursor(SkinId id)
{
    const MouseCursorSkin* skin = m_skins.findMouseCursor(id);
    return skin && m_textures.load(skin->texturePath);
}

SpriteAssetView UiAssets::sprite(SkinId id) const
{
    return view(m_skins.findSprite(id), m_textures);
}

ThreeSliceAssetView UiAssets::threeSlice(SkinId id) const
{
    return view(m_skins.findHorizontalThreeSlice(id), m_textures);
}

NineSliceAssetView UiAssets::nineSlice(SkinId id) const
{
    return view(m_skins.findNineSlice(id), m_textures);
}

PlacementCursorAssetView UiAssets::placementCursor(SkinId id) const
{
    return view(m_skins.findPlacementCursor(id), m_textures);
}

MouseCursorAssetView UiAssets::mouseCursor(SkinId id) const
{
    return view(m_skins.findMouseCursor(id), m_textures);
}
}
