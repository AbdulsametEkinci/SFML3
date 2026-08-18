#include "InteractionAreaQueries.hpp"

#include <algorithm>

namespace
{
bool rectanglesOverlap(
    const sf::FloatRect& first,
    const sf::FloatRect& second)
{
    return first.position.x < second.position.x + second.size.x &&
           first.position.x + first.size.x > second.position.x &&
           first.position.y < second.position.y + second.size.y &&
           first.position.y + first.size.y > second.position.y;
}
}

namespace InteractionAreaQueries
{
std::optional<sf::FloatRect> boundsAt(
    const InteractionArea& area,
    sf::Vector2f entityPosition)
{
    if (area.cells.empty())
    {
        return std::nullopt;
    }

    sf::FloatRect bounds = area.cells.front().boundsAt(entityPosition);
    float left = bounds.position.x;
    float top = bounds.position.y;
    float right = left + bounds.size.x;
    float bottom = top + bounds.size.y;
    for (std::size_t index = 1; index < area.cells.size(); ++index)
    {
        const sf::FloatRect cell =
            area.cells[index].boundsAt(entityPosition);
        left = std::min(left, cell.position.x);
        top = std::min(top, cell.position.y);
        right = std::max(right, cell.position.x + cell.size.x);
        bottom = std::max(bottom, cell.position.y + cell.size.y);
    }
    return sf::FloatRect{{left, top}, {right - left, bottom - top}};
}

bool overlap(
    const InteractionArea& first,
    sf::Vector2f firstPosition,
    const InteractionArea& second,
    sf::Vector2f secondPosition)
{
    for (const RectangleCollider& firstCell : first.cells)
    {
        const sf::FloatRect firstBounds =
            firstCell.boundsAt(firstPosition);
        for (const RectangleCollider& secondCell : second.cells)
        {
            if (rectanglesOverlap(
                    firstBounds,
                    secondCell.boundsAt(secondPosition)))
            {
                return true;
            }
        }
    }
    return false;
}
}
