#include "HorizontalThreeSlice.hpp"

#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
namespace UI
{
sf::Vector2f HorizontalThreeSliceRenderer::measure(
    const HorizontalThreeSliceSkin& skin,
    const HorizontalThreeSliceWidget& widget) const
{
    const float scale = std::max(widget.layout.scale, 0.0f);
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
    const sf::Vector2f logicalSize{
        static_cast<float>(
            skin.left.size.x + skin.right.size.x) +
            static_cast<float>(skin.center.size.x) *
                static_cast<float>(widget.centerRepeatCount),
        static_cast<float>(std::max(
            {skin.left.size.y, skin.center.size.y, skin.right.size.y})),
    };
    return resolveRect(widget.layout, logicalSize).position;
}

void HorizontalThreeSliceRenderer::draw(
    sf::RenderTarget& target,
    const sf::Texture& texture,
    const HorizontalThreeSliceSkin& skin,
    const HorizontalThreeSliceWidget& widget) const
{
    if (widget.layout.scale <= 0.0f ||
        widget.centerRepeatCount == 0 ||
        skin.left.size.x <= 0 || skin.center.size.x <= 0 ||
        skin.right.size.x <= 0)
    {
        return;
    }

    sf::Vector2f cursor = topLeft(skin, widget);
    const sf::Vector2f scale{
        widget.layout.scale,
        widget.layout.scale,
    };
    const std::size_t patchCount = widget.centerRepeatCount + 2;
    sf::VertexArray vertices(
        sf::PrimitiveType::Triangles,
        patchCount * 6);
    std::size_t vertexIndex = 0;

    const auto drawPatch =
        [&vertices, &vertexIndex, &cursor, scale](
            const sf::IntRect& source)
    {
        const sf::Vector2f size{
            static_cast<float>(source.size.x) * scale.x,
            static_cast<float>(source.size.y) * scale.y,
        };
        const sf::Vector2f bottomRight = cursor + size;
        const sf::Vector2f textureTopLeft{
            static_cast<float>(source.position.x),
            static_cast<float>(source.position.y),
        };
        const sf::Vector2f textureBottomRight{
            static_cast<float>(source.position.x + source.size.x),
            static_cast<float>(source.position.y + source.size.y),
        };

        vertices[vertexIndex++] = {
            cursor,
            sf::Color::White,
            textureTopLeft,
        };
        vertices[vertexIndex++] = {
            {cursor.x, bottomRight.y},
            sf::Color::White,
            {textureTopLeft.x, textureBottomRight.y},
        };
        vertices[vertexIndex++] = {
            bottomRight,
            sf::Color::White,
            textureBottomRight,
        };
        vertices[vertexIndex++] = {
            cursor,
            sf::Color::White,
            textureTopLeft,
        };
        vertices[vertexIndex++] = {
            bottomRight,
            sf::Color::White,
            textureBottomRight,
        };
        vertices[vertexIndex++] = {
            {bottomRight.x, cursor.y},
            sf::Color::White,
            {textureBottomRight.x, textureTopLeft.y},
        };
        cursor.x = bottomRight.x;
    };

    drawPatch(skin.left);
    for (std::size_t index = 0;
         index < widget.centerRepeatCount;
         ++index)
    {
        drawPatch(skin.center);
    }
    drawPatch(skin.right);

    target.draw(vertices, sf::RenderStates{&texture});
}
}
