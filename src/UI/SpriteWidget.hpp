#pragma once

#include "Layout.hpp"
#include "UiSkinRegistry.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

namespace UI
{
struct SpriteWidget
{
    SkinId skin = SkinId::Icon09;
    LayoutTransform layout;
    sf::Color tint = sf::Color::White;
};

class SpriteWidgetRenderer
{
public:
    [[nodiscard]] sf::Vector2f measure(
        const SpriteSkin& skin,
        const SpriteWidget& widget) const;

    void draw(
        sf::RenderTarget& target,
        const sf::Texture& texture,
        const SpriteSkin& skin,
        const SpriteWidget& widget) const;
};
}
