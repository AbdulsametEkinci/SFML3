#include "FacingComponent.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float directionEpsilon = 0.001f;
}

FacingDirection facingDirectionFromVector(sf::Vector2f direction)
{
    constexpr float pi = 3.14159265358979323846f;
    constexpr float sectorSize = pi / 4.0f;
    int sector = static_cast<int>(
        std::lround(std::atan2(direction.y, direction.x) / sectorSize));
    sector = (sector % 8 + 8) % 8;
    return static_cast<FacingDirection>(sector);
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
    m_direction = facingDirectionFromVector(direction);
}

void FacingComponent::faceStable(
    sf::Vector2f direction,
    float hysteresisRadians)
{
    const float directionLength = std::sqrt(
        direction.x * direction.x + direction.y * direction.y);
    if (directionLength <= directionEpsilon)
    {
        return;
    }

    const FacingDirection requested = facingDirectionFromVector(direction);
    if (requested == m_direction)
    {
        return;
    }

    constexpr float pi = 3.14159265358979323846f;
    constexpr float halfSector = pi / 8.0f;
    const sf::Vector2f normalizedDirection = direction / directionLength;
    const sf::Vector2f currentDirection = facingDirectionVector(m_direction);
    const float alignment = std::clamp(
        normalizedDirection.x * currentDirection.x +
            normalizedDirection.y * currentDirection.y,
        -1.0f,
        1.0f);
    const float switchThreshold = halfSector +
        std::max(hysteresisRadians, 0.0f);
    if (std::acos(alignment) <= switchThreshold)
    {
        return;
    }
    face(direction);
}

HorizontalFacing FacingComponent::horizontal() const
{
    return m_horizontal;
}

FacingDirection FacingComponent::direction() const
{
    return m_direction;
}
