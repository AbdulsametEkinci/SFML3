#include "EntityProfile.hpp"

sf::Vector2f attackDirectionVector(
    const AttackProfile& attack,
    const Animation::Playback& playback)
{
    if (attack.area.sectorCount == 2)
    {
        return playback.actionFacing() ==
                       Animation::HorizontalFacing::Left
                   ? sf::Vector2f{-1.0f, 0.0f}
                   : sf::Vector2f{1.0f, 0.0f};
    }

    constexpr float diagonal = 0.70710678118f;
    switch (playback.actionDirection())
    {
    case Animation::FacingDirection::Right:
        return {1.0f, 0.0f};
    case Animation::FacingDirection::DownRight:
        return {diagonal, diagonal};
    case Animation::FacingDirection::Down:
        return {0.0f, 1.0f};
    case Animation::FacingDirection::DownLeft:
        return {-diagonal, diagonal};
    case Animation::FacingDirection::Left:
        return {-1.0f, 0.0f};
    case Animation::FacingDirection::UpLeft:
        return {-diagonal, -diagonal};
    case Animation::FacingDirection::Up:
        return {0.0f, -1.0f};
    case Animation::FacingDirection::UpRight:
        return {diagonal, -diagonal};
    default:
        return {1.0f, 0.0f};
    }
}
