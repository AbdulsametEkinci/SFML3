#pragma once

#include "UiSkinRegistry.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

namespace UI
{
struct PlacementCursorWidget
{
    sf::Vector2f entityPivot;
    sf::FloatRect footprintFromEntityPivot;
    float heightFromFootprintBottom = 96.0f;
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
