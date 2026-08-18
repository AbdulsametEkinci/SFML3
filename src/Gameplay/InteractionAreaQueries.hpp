#pragma once

#include "../Entity/InteractionArea.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>

namespace InteractionAreaQueries
{
[[nodiscard]] std::optional<sf::FloatRect> boundsAt(
    const InteractionArea& area,
    sf::Vector2f entityPosition);

// Reusable by future non-combat interactions such as Hero <-> Castle.
[[nodiscard]] bool overlap(
    const InteractionArea& first,
    sf::Vector2f firstPosition,
    const InteractionArea& second,
    sf::Vector2f secondPosition);
}
