#include "FacingComponent.hpp"

#include <cmath>

namespace
{
constexpr float directionEpsilon = 0.001f;

FacingDirection directionFromVector(sf::Vector2f direction)
{
    constexpr float pi = 3.14159265358979323846f;
    constexpr float sectorSize = pi / 4.0f;
    int sector = static_cast<int>(
        std::lround(std::atan2(direction.y, direction.x) / sectorSize));
    sector = (sector % 8 + 8) % 8;
    return static_cast<FacingDirection>(sector);
}
}

sf::Vector2f facingDirectionVector(FacingDirection direction)
{
    constexpr float inverseSqrtTwo = 0.70710678118f;
    switch (direction)
    {
    case FacingDirection::Right:
        return {1.0f, 0.0f};
    case FacingDirection::DownRight:
        return {inverseSqrtTwo, inverseSqrtTwo};
    case FacingDirection::Down:
        return {0.0f, 1.0f};
    case FacingDirection::DownLeft:
        return {-inverseSqrtTwo, inverseSqrtTwo};
    case FacingDirection::Left:
        return {-1.0f, 0.0f};
    case FacingDirection::UpLeft:
        return {-inverseSqrtTwo, -inverseSqrtTwo};
    case FacingDirection::Up:
        return {0.0f, -1.0f};
    case FacingDirection::UpRight:
        return {inverseSqrtTwo, -inverseSqrtTwo};
    default:
        return {1.0f, 0.0f};
    }
}

void FacingComponent::face(sf::Vector2f direction)
{
    const bool hasDirection =
        std::abs(direction.x) > directionEpsilon ||
        std::abs(direction.y) > directionEpsilon;
    if (!hasDirection)
    {
        return;
    }

    if (direction.x < -directionEpsilon)
    {
        m_horizontal = HorizontalFacing::Left;
    }
    else if (direction.x > directionEpsilon)
    {
        m_horizontal = HorizontalFacing::Right;
    }
    m_direction = directionFromVector(direction);
}

HorizontalFacing FacingComponent::horizontal() const
{
    return m_horizontal;
}

FacingDirection FacingComponent::direction() const
{
    return m_direction;
}
