#include "CollisionGeometryQueries.hpp"

#include <algorithm>

namespace CollisionGeometryQueries
{
bool ellipseIntersectsRectangle(
    sf::Vector2f center,
    sf::Vector2f radii,
    const sf::FloatRect& rectangle)
{
    const float closestX = std::clamp(
        center.x,
        rectangle.position.x,
        rectangle.position.x + rectangle.size.x);
    const float closestY = std::clamp(
        center.y,
        rectangle.position.y,
        rectangle.position.y + rectangle.size.y);

    const float normalizedX = (center.x - closestX) / radii.x;
    const float normalizedY = (center.y - closestY) / radii.y;
    return normalizedX * normalizedX + normalizedY * normalizedY <
           1.0f - contactEpsilon;
}

bool ellipsesOverlap(
    sf::Vector2f firstCenter,
    sf::Vector2f firstRadii,
    sf::Vector2f secondCenter,
    sf::Vector2f secondRadii)
{
    const sf::Vector2f combinedRadii = firstRadii + secondRadii;
    const sf::Vector2f delta = firstCenter - secondCenter;
    const float normalizedX = delta.x / combinedRadii.x;
    const float normalizedY = delta.y / combinedRadii.y;
    return normalizedX * normalizedX + normalizedY * normalizedY <
           1.0f - contactEpsilon;
}
}
