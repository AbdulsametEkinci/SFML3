#pragma once

#include "Layout.hpp"
#include "UiSkinRegistry.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>

namespace UI
{
struct NineSliceWidget
{
    SkinId skin = SkinId::SpecialPaper;
    LayoutTransform layout;
    std::size_t centerRepeatCountX = 1;
    std::size_t centerRepeatCountY = 1;
    sf::Color tint = sf::Color::White;
};

class NineSliceRenderer
{
public:
    [[nodiscard]] sf::Vector2f measure(
        const NineSliceSkin& skin,
        const NineSliceWidget& widget) const;

    void draw(
        sf::RenderTarget& target,
        const sf::Texture& texture,
        const NineSliceSkin& skin,
        const NineSliceWidget& widget) const;
};
}
