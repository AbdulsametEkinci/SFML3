#pragma once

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
    sf::Vector2f anchor;
    sf::Vector2f pivot{0.5f, 0.5f};
    std::size_t centerRepeatCount = 1;
    float scale = 1.0f;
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
