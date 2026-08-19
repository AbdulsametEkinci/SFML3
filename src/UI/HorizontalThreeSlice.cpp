#include "HorizontalThreeSlice.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <algorithm>
#include <cmath>

namespace
{
sf::Vector2f pixelSnapped(sf::Vector2f value)
{
    return {std::round(value.x), std::round(value.y)};
}
}

namespace UI
{
sf::Vector2f HorizontalThreeSliceRenderer::measure(
    const HorizontalThreeSliceSkin& skin,
    const HorizontalThreeSliceWidget& widget) const
{
    const float scale = std::max(widget.scale, 0.0f);
    const float sourceWidth =
        static_cast<float>(skin.left.size.x + skin.right.size.x) +
        static_cast<float>(skin.center.size.x) *
            static_cast<float>(widget.centerRepeatCount);
    const int sourceHeight = std::max(
        {skin.left.size.y, skin.center.size.y, skin.right.size.y});
    return {
        sourceWidth * scale,
        static_cast<float>(sourceHeight) * scale,
    };
}

sf::Vector2f HorizontalThreeSliceRenderer::topLeft(
    const HorizontalThreeSliceSkin& skin,
    const HorizontalThreeSliceWidget& widget) const
{
    const sf::Vector2f size = measure(skin, widget);
    return pixelSnapped(
        widget.anchor -
        sf::Vector2f{
            size.x * widget.pivot.x,
            size.y * widget.pivot.y,
        });
}

void HorizontalThreeSliceRenderer::draw(
    sf::RenderTarget& target,
    const sf::Texture& texture,
    const HorizontalThreeSliceSkin& skin,
    const HorizontalThreeSliceWidget& widget) const
{
    if (widget.scale <= 0.0f || widget.centerRepeatCount == 0 ||
        skin.left.size.x <= 0 || skin.center.size.x <= 0 ||
        skin.right.size.x <= 0)
    {
        return;
    }

    sf::Vector2f cursor = topLeft(skin, widget);
    const sf::Vector2f scale{widget.scale, widget.scale};

    const auto drawPatch =
        [&target, &texture, &cursor, scale](const sf::IntRect& source)
    {
        sf::Sprite sprite(texture, source);
        sprite.setPosition(cursor);
        sprite.setScale(scale);
        target.draw(sprite);
        cursor.x += static_cast<float>(source.size.x) * scale.x;
    };

    drawPatch(skin.left);
    for (std::size_t index = 0;
         index < widget.centerRepeatCount;
         ++index)
    {
        drawPatch(skin.center);
    }
    drawPatch(skin.right);
}
}
