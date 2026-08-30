#pragma once

enum class RampBlockedZone
{
    None,
    Entrance,
    Corridor,
    Exit,
};

enum class RampTraversalDirection
{
    LowerToUpper,
    UpperToLower,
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
