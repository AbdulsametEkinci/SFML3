#pragma once

#include <optional>

enum class PlayerColor : int
{
    Blue = 0,
    Red = 1,
};

[[nodiscard]] inline std::optional<PlayerColor> playerColorFromInt(int value)
{
    switch (value)
    {
    case 0:
        return PlayerColor::Blue;
    case 1:
        return PlayerColor::Red;
    default:
        return std::nullopt;
    }
}

struct FactionComponent
{
    PlayerColor color = PlayerColor::Blue;
};
