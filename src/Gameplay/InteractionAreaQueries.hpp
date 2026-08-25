#pragma once

#include "../Entity/FacingComponent.hpp"
#include "../Entity/InteractionArea.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>

namespace InteractionAreaQueries
{
[[nodiscard]] sf::FloatRect cellBoundsAt(
    const InteractionArea& area,
    const RectangleCollider& cell,
    sf::Vector2f entityPosition,
    HorizontalFacing facing);

[[nodiscard]] std::optional<sf::FloatRect> boundsAt(
    const InteractionArea& area,
    sf::Vector2f entityPosition,
    HorizontalFacing facing);

// Reusable by future non-combat interactions such as Hero <-> Castle.
[[nodiscard]] bool overlap(
    const InteractionArea& first,
    sf::Vector2f firstPosition,
    HorizontalFacing firstFacing,
    const InteractionArea& second,
    sf::Vector2f secondPosition,
    HorizontalFacing secondFacing);
}
