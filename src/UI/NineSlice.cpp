#include "NineSlice.hpp"

#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/VertexArray.hpp>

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
    const std::size_t patchCount =
        (widget.centerRepeatCountX + 2) *
        (widget.centerRepeatCountY + 2);
    sf::VertexArray vertices(
        sf::PrimitiveType::Triangles,
        patchCount * 6);
    std::size_t vertexIndex = 0;

    const auto drawRow =
        [&vertices, &vertexIndex, &widget, scale](
            sf::Vector2f position,
            const sf::IntRect& left,
            const sf::IntRect& center,
            const sf::IntRect& right)
    {
        const auto drawPatch =
            [&vertices, &vertexIndex, &position, scale](
                const sf::IntRect& source)
        {
            const sf::Vector2f size{
                static_cast<float>(source.size.x) * scale.x,
                static_cast<float>(source.size.y) * scale.y,
            };
            const sf::Vector2f bottomRight = position + size;
            const sf::Vector2f textureTopLeft{
                static_cast<float>(source.position.x),
                static_cast<float>(source.position.y),
            };
            const sf::Vector2f textureBottomRight{
                static_cast<float>(
                    source.position.x + source.size.x),
                static_cast<float>(
                    source.position.y + source.size.y),
            };

            vertices[vertexIndex++] = {
                position,
                sf::Color::White,
                textureTopLeft,
            };
            vertices[vertexIndex++] = {
                {position.x, bottomRight.y},
                sf::Color::White,
                {textureTopLeft.x, textureBottomRight.y},
            };
            vertices[vertexIndex++] = {
                bottomRight,
                sf::Color::White,
                textureBottomRight,
            };
            vertices[vertexIndex++] = {
                position,
                sf::Color::White,
                textureTopLeft,
            };
            vertices[vertexIndex++] = {
                bottomRight,
                sf::Color::White,
                textureBottomRight,
            };
            vertices[vertexIndex++] = {
                {bottomRight.x, position.y},
                sf::Color::White,
                {textureBottomRight.x, textureTopLeft.y},
            };
            position.x = bottomRight.x;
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

    target.draw(vertices, sf::RenderStates{&texture});
}
}
