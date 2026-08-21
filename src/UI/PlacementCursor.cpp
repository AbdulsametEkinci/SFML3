#include "PlacementCursor.hpp"

#include <SFML/Graphics/Sprite.hpp>

namespace UI
{

void PlacementCursorRenderer::draw(
    sf::RenderTarget& target,
    const sf::Texture& texture,
    const PlacementCursorSkin& skin,
    const PlacementCursorWidget& widget) const
{
    sf::Sprite topLeft(texture, skin.topLeft);
    sf::Sprite topRight(texture, skin.topRight);
    sf::Sprite bottomLeft(texture, skin.bottomLeft);
    sf::Sprite bottomRight(texture, skin.bottomRight);

    const auto anchorLowerLeft = [](
        sf::Sprite& sprite,
        sf::Vector2f position)
    {
        const sf::FloatRect bounds = sprite.getLocalBounds();
        sprite.setOrigin(
            {bounds.position.x, bounds.position.y + bounds.size.y});
        sprite.setPosition(position);
    };
    anchorLowerLeft(topLeft, widget.anchors[0]);
    anchorLowerLeft(topRight, widget.anchors[1]);
    anchorLowerLeft(bottomLeft, widget.anchors[2]);
    anchorLowerLeft(bottomRight, widget.anchors[3]);
    topLeft.setColor(widget.color);
    topRight.setColor(widget.color);
    bottomLeft.setColor(widget.color);
    bottomRight.setColor(widget.color);

    target.draw(topLeft);
    target.draw(topRight);
    target.draw(bottomLeft);
    target.draw(bottomRight);
}

}
