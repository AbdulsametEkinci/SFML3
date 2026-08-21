#pragma once

#include "UiSkinRegistry.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

#include <array>

namespace UI
{
struct PlacementCursorWidget
{
    // top-left, top-right, bottom-left, bottom-right. Every marker uses its
    // own lower-left pixel as the common anchor contract.
    std::array<sf::Vector2f, 4> anchors;
    sf::Color color = sf::Color::White;
};

class PlacementCursorRenderer
{
public:
    void draw(
        sf::RenderTarget& target,
        const sf::Texture& texture,
        const PlacementCursorSkin& skin,
        const PlacementCursorWidget& widget) const;
};
}
