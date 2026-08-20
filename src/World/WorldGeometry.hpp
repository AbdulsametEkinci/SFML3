#pragma once

#include "RampId.hpp"

#include <SFML/System/Vector2.hpp>

enum class RampDirection
{
    Right,
    Left,
};

struct LineSegment
{
    sf::Vector2f start;
    sf::Vector2f end;
};

struct GridCell
{
    int x = 0;
    int y = 0;
};

inline bool operator==(const GridCell& lhs, const GridCell& rhs)
{
    return lhs.x == rhs.x && lhs.y == rhs.y;
}

struct RampTraversalGeometry
{
    RampId id;
    int lowerLevel = 0;
    RampDirection direction = RampDirection::Right;
    LineSegment upperSide;
    LineSegment lowerSide;
    LineSegment lowerPortal;
    LineSegment upperPortal;
    LineSegment collisionLevelBoundary;
    LineSegment backBarrier;
    LineSegment frontBarrier;
};
