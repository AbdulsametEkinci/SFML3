#include "AttackComponent.hpp"

#include <cmath>

sf::Vector2f attackDirectionVector(
    const AttackProfile& attack,
    const ActionComponent& action)
{
    if (attack.area.orientation ==
        AreaOrientationPolicy::HorizontalTwoWay)
    {
        return action.facing() == HorizontalFacing::Left
                   ? sf::Vector2f{-1.0f, 0.0f}
                   : sf::Vector2f{1.0f, 0.0f};
    }

    if (attack.area.orientation != AreaOrientationPolicy::EightWay)
    {
        return {1.0f, 0.0f};
    }

    constexpr float inverseSqrtTwo = 0.70710678118f;
    switch (action.direction())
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
