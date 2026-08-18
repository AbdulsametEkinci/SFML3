#pragma once

#include "../Entity/EntityKind.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

enum class CellRole
{
    Empty,
    Walkable,
    Wall
};

enum class RampDirection
{
    Right,
    Left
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

struct RampGeometry
{
    std::string instanceId;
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
    const RampGeometry& ramp)
{
    const sf::Vector2f portalCenter =
        (ramp.lowerPortal.start + ramp.lowerPortal.end) * 0.5f;
    const sf::Vector2f corridorCenter =
        (ramp.collisionLevelBoundary.start +
         ramp.collisionLevelBoundary.end) *
        0.5f;
    return (portalCenter + corridorCenter) * 0.5f;
}

struct TerrainCell
{
    int rawValue = 0;
    std::string identifier;
    CellRole role = CellRole::Empty;
};

struct TerrainLevel
{
    int index = 0;
    std::string identifier;
    int width = 0;
    int height = 0;
    int gridSize = 64;

    std::vector<TerrainCell> cells;

    [[nodiscard]] bool inside(int x, int y) const
    {
        return x >= 0 && y >= 0 && x < width && y < height;
    }

    [[nodiscard]] TerrainCell& at(int x, int y)
    {
        if (!inside(x, y))
        {
            throw std::out_of_range("TerrainLevel::at");
        }
        return cells[static_cast<std::size_t>(y * width + x)];
    }

    [[nodiscard]] const TerrainCell& at(int x, int y) const
    {
        if (!inside(x, y))
        {
            throw std::out_of_range("TerrainLevel::at");
        }
        return cells[static_cast<std::size_t>(y * width + x)];
    }
};

struct EntityAreaCell
{
    sf::Vector2f localPosition;
    sf::Vector2f size;
};

struct EntitySpawn
{
    std::string instanceId;
    std::string identifier;
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
    int currentLevel = 0;
    std::vector<EntityAreaCell> collisionCells;
    std::vector<EntityAreaCell> interactionCells;
    std::vector<sf::Vector2f> movementPoints;
};

struct MapRuntime
{
    int width = 0;
    int height = 0;
    int gridSize = 64;

    std::vector<TerrainLevel> levels;
    std::vector<EntitySpawn> entitySpawns;
    std::vector<RampGeometry> ramps;
};

struct HeroSpawn
{
    std::string instanceId;
    sf::Vector2f position;
    int currentLevel = 0;
    std::vector<EntityAreaCell> interactionCells;
};
