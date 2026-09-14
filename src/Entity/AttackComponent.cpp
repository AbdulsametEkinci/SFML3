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

    return facingDirectionVector(action.direction());
}
