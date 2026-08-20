#include "PlacementCursor.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <algorithm>

namespace UI
{

void PlacementCursorRenderer::draw(
    sf::RenderTarget& target,
    const sf::Texture& texture,
    const PlacementCursorSkin& skin,
    const PlacementCursorWidget& widget) const
{
    const sf::Vector2f footprintTopLeft =
        widget.entityPivot + widget.footprintFromEntityPivot.position;

    const float leftX = footprintTopLeft.x;
    const float rightX =
        footprintTopLeft.x + widget.footprintFromEntityPivot.size.x;

    const float bottomY =
        footprintTopLeft.y + widget.footprintFromEntityPivot.size.y;

    const float topY =
        bottomY - std::max(widget.heightFromFootprintBottom, 0.0f);

    // Top-left
    sf::Sprite topLeft(texture, skin.topLeft);
    topLeft.setOrigin({0.0f, 0.0f});
    topLeft.setPosition({leftX, topY});

    // Top-right
    sf::Sprite topRight(texture, skin.topRight);
    topRight.setOrigin({
        static_cast<float>(skin.topRight.size.x),
        0.0f
    });
    topRight.setPosition({rightX, topY});

    // Bottom-left
    sf::Sprite bottomLeft(texture, skin.bottomLeft);
    bottomLeft.setOrigin({
        0.0f,
        static_cast<float>(skin.bottomLeft.size.y)
    });
    bottomLeft.setPosition({leftX, bottomY});

    // Bottom-right
    sf::Sprite bottomRight(texture, skin.bottomRight);
    bottomRight.setOrigin({
        static_cast<float>(skin.bottomRight.size.x),
        static_cast<float>(skin.bottomRight.size.y)
    });
    bottomRight.setPosition({rightX, bottomY});

    target.draw(topLeft);
    target.draw(topRight);
    target.draw(bottomLeft);
    target.draw(bottomRight);
}

}
