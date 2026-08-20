#pragma once

#include "LdtkProjectSource.hpp"
#include "MapRuntime.hpp"

#include <string>
#include <utility>
#include <vector>

struct AuthoredEntityDto
{
    std::string sourceInstanceId;
    std::string identifier;
    EntitySpawn spawn;
};

struct AuthoredRampDto
{
    RampId id;
    std::string sourceInstanceId;
    int lowerLevel = 0;
    RampDirection direction = RampDirection::Right;
    sf::Vector2f renderPivot;
    LineSegment upperSide;
    LineSegment lowerSide;
    LineSegment lowerPortal;
    LineSegment upperPortal;
    LineSegment collisionLevelBoundary;
    LineSegment backBarrier;
    LineSegment frontBarrier;
    std::vector<sf::Vector2f> renderOcclusionMask;
    std::vector<GridCell> protectedUpperCells;
};

[[nodiscard]] inline sf::Vector2f rampLowerPortalInteriorPoint(
    const AuthoredRampDto& ramp)
{
    const sf::Vector2f portalCenter =
        (ramp.lowerPortal.start + ramp.lowerPortal.end) * 0.5f;
    const sf::Vector2f corridorCenter =
        (ramp.collisionLevelBoundary.start +
         ramp.collisionLevelBoundary.end) *
        0.5f;
    return (portalCenter + corridorCenter) * 0.5f;
}

// Complete output of the LDtk adapter. Raw project data remains available only
// during bootstrap so rendering definitions can be translated without
// leaking LDtk objects into the runtime world.
struct AuthoredWorldDto
{
    LdtkProjectSource project;
    MapRuntime world;
    std::vector<AuthoredEntityDto> entities;
    std::vector<AuthoredRampDto> ramps;
};
