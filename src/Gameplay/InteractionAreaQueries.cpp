#include "InteractionAreaQueries.hpp"

#include "../Physics/CollisionGeometryQueries.hpp"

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
sf::FloatRect cellBoundsAt(
    const InteractionArea& area,
    const RectangleCollider& cell,
    sf::Vector2f entityPosition,
    HorizontalFacing facing)
{
    sf::Vector2f localPosition = cell.localPosition;
    if (area.orientation == AreaOrientationPolicy::MirrorHorizontal &&
        facing == HorizontalFacing::Left)
    {
        // Entity position is the authored pivot. Mirror the complete cell
        // around that origin rather than changing the stored local mask.
        localPosition.x = -localPosition.x - cell.size.x;
    }
    return {entityPosition + localPosition, cell.size};
}

std::optional<sf::FloatRect> boundsAt(
    const InteractionArea& area,
    sf::Vector2f entityPosition,
    HorizontalFacing facing)
{
    if (area.cells.empty())
    {
        return std::nullopt;
    }

    sf::FloatRect bounds = cellBoundsAt(
        area,
        area.cells.front(),
        entityPosition,
        facing);
    float left = bounds.position.x;
    float top = bounds.position.y;
    float right = left + bounds.size.x;
    float bottom = top + bounds.size.y;
    for (std::size_t index = 1; index < area.cells.size(); ++index)
    {
        const sf::FloatRect cell = cellBoundsAt(
            area,
            area.cells[index],
            entityPosition,
            facing);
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
    HorizontalFacing firstFacing,
    const InteractionArea& second,
    sf::Vector2f secondPosition,
    HorizontalFacing secondFacing)
{
    for (const RectangleCollider& firstCell : first.cells)
    {
        const sf::FloatRect firstBounds = cellBoundsAt(
            first,
            firstCell,
            firstPosition,
            firstFacing);
        for (const RectangleCollider& secondCell : second.cells)
        {
            if (rectanglesOverlap(
                    firstBounds,
                    cellBoundsAt(
                        second,
                        secondCell,
                        secondPosition,
                        secondFacing)))
            {
                return true;
            }
        }
    }
    return false;
}

bool overlap(
    const EllipseCollider& actorRange,
    sf::Vector2f actorPosition,
    const InteractionArea& targetArea,
    sf::Vector2f targetPosition,
    HorizontalFacing targetFacing)
{
    const sf::Vector2f center = actorRange.centerAt(actorPosition);
    const sf::Vector2f radii = actorRange.size * 0.5f;
    return std::any_of(
        targetArea.cells.begin(),
        targetArea.cells.end(),
        [&](const RectangleCollider& targetCell)
        {
            return CollisionGeometryQueries::ellipseIntersectsRectangle(
                center,
                radii,
                cellBoundsAt(
                    targetArea,
                    targetCell,
                    targetPosition,
                    targetFacing));
        });
}
}
