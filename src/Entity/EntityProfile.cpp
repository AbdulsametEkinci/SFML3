#include "EntityProfile.hpp"

sf::Vector2f attackDirectionVector(
    const AttackProfile& attack,
    const ActionComponent& action)
{
    if (attack.area.sectorCount == 2)
    {
        return action.facing() ==
                       HorizontalFacing::Left
                   ? sf::Vector2f{-1.0f, 0.0f}
                   : sf::Vector2f{1.0f, 0.0f};
    }

    constexpr float diagonal = 0.70710678118f;
    switch (action.direction())
    {
    case FacingDirection::Right:
        return {1.0f, 0.0f};
    case FacingDirection::DownRight:
        return {diagonal, diagonal};
    case FacingDirection::Down:
        return {0.0f, 1.0f};
    case FacingDirection::DownLeft:
        return {-diagonal, diagonal};
    case FacingDirection::Left:
        return {-1.0f, 0.0f};
    case FacingDirection::UpLeft:
        return {-diagonal, -diagonal};
    case FacingDirection::Up:
        return {0.0f, -1.0f};
    case FacingDirection::UpRight:
        return {diagonal, -diagonal};
    default:
        return {1.0f, 0.0f};
    }
}
