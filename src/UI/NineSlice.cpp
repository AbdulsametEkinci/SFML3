#include "NineSlice.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <algorithm>
namespace UI
{
sf::Vector2f NineSliceRenderer::measure(
    const NineSliceSkin& skin,
    const NineSliceWidget& widget) const
{
    const float scale = std::max(widget.layout.scale, 0.0f);
    const float width = static_cast<float>(
        skin.topLeft.size.x +
        skin.top.size.x *
            static_cast<int>(widget.centerRepeatCountX) +
        skin.topRight.size.x);
    const float height = static_cast<float>(
        skin.topLeft.size.y +
        skin.left.size.y *
            static_cast<int>(widget.centerRepeatCountY) +
        skin.bottomLeft.size.y);
    return {width * scale, height * scale};
}

void NineSliceRenderer::draw(
    sf::RenderTarget& target,
    const sf::Texture& texture,
    const NineSliceSkin& skin,
    const NineSliceWidget& widget) const
{
    if (widget.layout.scale <= 0.0f ||
        widget.centerRepeatCountX == 0 ||
        widget.centerRepeatCountY == 0)
    {
        return;
    }

    const float logicalWidth = static_cast<float>(
        skin.topLeft.size.x +
        skin.top.size.x *
            static_cast<int>(widget.centerRepeatCountX) +
        skin.topRight.size.x);
    const float logicalHeight = static_cast<float>(
        skin.topLeft.size.y +
        skin.left.size.y *
            static_cast<int>(widget.centerRepeatCountY) +
        skin.bottomLeft.size.y);
    const sf::Vector2f topLeft = resolveRect(
        widget.layout,
        {logicalWidth, logicalHeight}).position;
    const sf::Vector2f scale{
        widget.layout.scale,
        widget.layout.scale,
    };

    const auto drawRow =
        [&target, &texture, &widget, scale](
            sf::Vector2f position,
            const sf::IntRect& left,
            const sf::IntRect& center,
            const sf::IntRect& right)
    {
        const auto drawPatch =
            [&target, &texture, &position, scale](
                const sf::IntRect& source)
        {
            sf::Sprite sprite(texture, source);
            sprite.setPosition(position);
            sprite.setScale(scale);
            target.draw(sprite);
            position.x += static_cast<float>(source.size.x) * scale.x;
        };

        drawPatch(left);
        for (std::size_t column = 0;
             column < widget.centerRepeatCountX;
             ++column)
        {
            drawPatch(center);
        }
        drawPatch(right);
    };

    sf::Vector2f rowPosition = topLeft;
    drawRow(
        rowPosition,
        skin.topLeft,
        skin.top,
        skin.topRight);
    rowPosition.y +=
        static_cast<float>(skin.topLeft.size.y) * scale.y;

    for (std::size_t row = 0;
         row < widget.centerRepeatCountY;
         ++row)
    {
        drawRow(
            rowPosition,
            skin.left,
            skin.center,
            skin.right);
        rowPosition.y +=
            static_cast<float>(skin.left.size.y) * scale.y;
    }

    drawRow(
        rowPosition,
        skin.bottomLeft,
        skin.bottom,
        skin.bottomRight);
}
}
