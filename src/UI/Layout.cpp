#include "Layout.hpp"

#include <algorithm>
#include <cmath>

namespace UI
{
sf::Vector2f resolvedSize(
    const LayoutTransform& transform,
    sf::Vector2f logicalSize)
{
    const float scale = std::max(transform.scale, 0.0f);
    return {
        std::max(logicalSize.x, 0.0f) * scale,
        std::max(logicalSize.y, 0.0f) * scale,
    };
}

sf::FloatRect resolveRect(
    const LayoutTransform& transform,
    sf::Vector2f logicalSize)
{
    const sf::Vector2f size = resolvedSize(transform, logicalSize);
    return {
        {
            std::round(
                transform.anchor.x - size.x * transform.pivot.x),
            std::round(
                transform.anchor.y - size.y * transform.pivot.y),
        },
        size,
    };
}

sf::FloatRect resolveRect(const LayoutBox& box)
{
    return resolveRect(box.transform, box.size);
}

LayoutTransform translated(
    LayoutTransform transform,
    sf::Vector2f offset)
{
    transform.anchor += offset;
    return transform;
}
}
