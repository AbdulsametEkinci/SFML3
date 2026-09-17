#pragma once

#include "../World/RampTraversalDirection.hpp"

enum class RampBlockedZone
{
    None,
    Entrance,
    Corridor,
    Exit,
};

struct RampBlockage
{
    RampBlockedZone zone = RampBlockedZone::None;
    float traversableFraction = 1.0f;

    [[nodiscard]] bool blocked() const
    {
        return zone != RampBlockedZone::None;
    }
};
