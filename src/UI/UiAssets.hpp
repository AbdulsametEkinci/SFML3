#pragma once

#include "UiSkinRegistry.hpp"
#include "UiTextureCache.hpp"

#include <SFML/Graphics/Texture.hpp>

namespace UI
{
template <typename Skin>
struct AssetView
{
    const Skin* skin = nullptr;
    const sf::Texture* texture = nullptr;

    [[nodiscard]] explicit operator bool() const
    {
        return skin && texture;
    }
};

using SpriteAssetView = AssetView<SpriteSkin>;
using ThreeSliceAssetView = AssetView<HorizontalThreeSliceSkin>;
using NineSliceAssetView = AssetView<NineSliceSkin>;
using PlacementCursorAssetView = AssetView<PlacementCursorSkin>;
using MouseCursorAssetView = AssetView<MouseCursorSkin>;

// Owns immutable skin metadata and cached textures. Screens and widgets ask
// for typed assets instead of manually coordinating two separate stores.
class UiAssets
{
public:
    [[nodiscard]] bool loadSprite(SkinId id);
    [[nodiscard]] bool loadThreeSlice(SkinId id);
    [[nodiscard]] bool loadNineSlice(SkinId id);
    [[nodiscard]] bool loadPlacementCursor(SkinId id);
    [[nodiscard]] bool loadMouseCursor(SkinId id);

    [[nodiscard]] SpriteAssetView sprite(SkinId id) const;
    [[nodiscard]] ThreeSliceAssetView threeSlice(SkinId id) const;
    [[nodiscard]] NineSliceAssetView nineSlice(SkinId id) const;
    [[nodiscard]] PlacementCursorAssetView placementCursor(
        SkinId id) const;
    [[nodiscard]] MouseCursorAssetView mouseCursor(SkinId id) const;

private:
    UiSkinRegistry m_skins;
    UiTextureCache m_textures;
};
}
