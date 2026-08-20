#pragma once

#include "Layout.hpp"
#include "UiSkinRegistry.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>

namespace UI
{
struct HorizontalThreeSliceWidget
{
    SkinId skin = SkinId::BigBarBase;
    LayoutTransform layout;
    std::size_t centerRepeatCount = 1;
};

class HorizontalThreeSliceRenderer
{
public:
    [[nodiscard]] sf::Vector2f measure(
        const HorizontalThreeSliceSkin& skin,
        const HorizontalThreeSliceWidget& widget) const;
    [[nodiscard]] sf::Vector2f topLeft(
        const HorizontalThreeSliceSkin& skin,
        const HorizontalThreeSliceWidget& widget) const;

    void draw(
        sf::RenderTarget& target,
        const sf::Texture& texture,
        const HorizontalThreeSliceSkin& skin,
        const HorizontalThreeSliceWidget& widget) const;
};
}
