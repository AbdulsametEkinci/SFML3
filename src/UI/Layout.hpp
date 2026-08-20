#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace UI
{
// Placement is shared by every visual element. Content renderers determine
// their natural size; layout only resolves that size around an anchor.
struct LayoutTransform
{
    sf::Vector2f anchor;
    sf::Vector2f pivot{0.5f, 0.5f};
    float scale = 1.0f;
};

// Elements such as text and hit targets have an authored logical size in
// addition to their common transform.
struct LayoutBox
{
    LayoutTransform transform;
    sf::Vector2f size;
};

[[nodiscard]] sf::Vector2f resolvedSize(
    const LayoutTransform& transform,
    sf::Vector2f logicalSize);
[[nodiscard]] sf::FloatRect resolveRect(
    const LayoutTransform& transform,
    sf::Vector2f logicalSize);
[[nodiscard]] sf::FloatRect resolveRect(const LayoutBox& box);
[[nodiscard]] LayoutTransform translated(
    LayoutTransform transform,
    sf::Vector2f offset);
}
