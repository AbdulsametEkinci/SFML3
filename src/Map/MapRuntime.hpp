#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

enum class CellRole
{
    Empty,
    Walkable,
    Wall
};

enum class CollisionShape
{
    Rectangle,
    Ellipse
};

using RampId = std::uint32_t;
using RenderAnchorId = std::uint64_t;

enum class LocomotionMode
{
    Ground,
    Ramp
};

enum class TransitionPhase
{
    None,
    Entering,
    Traversing,
    Exiting
};

struct GridPos
{
    int x = 0;
    int y = 0;
};

struct LineSegment
{
    sf::Vector2f start;
    sf::Vector2f end;
};

struct Portal
{
    sf::Vector2f a;
    sf::Vector2f b;
    sf::Vector2f inwardNormal;
};

struct TraversalSurface
{
    LineSegment sideA;
    LineSegment sideB;
    LineSegment entrance;
    LineSegment exit;
    LineSegment offset;
    LineSegment levelOffset;
    LineSegment ground;
    sf::FloatRect bounds;
};

struct RampSurface
{
    RampId id = 0;
    int lowerLevel = 0;
    int upperLevel = 0;

    Portal lowerPortal;
    Portal upperPortal;
    std::vector<GridPos> rampCells;
    std::vector<GridPos> lowerPortalCells;
    std::vector<GridPos> upperPortalCells;
    LineSegment leftBoundary;
    LineSegment rightBoundary;

    sf::Vector2f longitudinalAxis;
    sf::Vector2f lateralAxis;
    sf::FloatRect broadPhaseBounds;

    float length = 0.0f;
    float halfWidth = 0.0f;
    float portalSkin = 1.0f;
    float exitHysteresis = 2.0f;

    std::optional<RenderAnchorId> foregroundAnchor;
};

struct EntitySpatialState
{
    LocomotionMode mode = LocomotionMode::Ground;
    int collisionLevel = 0;
    int renderLevel = 0;
    std::optional<RampId> activeRampId;
    TransitionPhase transitionPhase = TransitionPhase::None;
};

inline bool operator==(const GridPos& lhs, const GridPos& rhs)
{
    return lhs.x == rhs.x && lhs.y == rhs.y;
}

struct TerrainCell
{
    int rawValue = 0;
    std::string identifier;
    CellRole role = CellRole::Empty;
};

struct VisualTile
{
    int levelIndex = 0;
    int tilesetUid = -1;
    sf::Vector2f position;
    sf::IntRect textureRect;
    GridPos cell;
    std::size_t stableOrder = 0;
    std::optional<RampId> traversalRampId;
};

struct TerrainLevel
{
    int index = 0;
    std::string identifier;
    int width = 0;
    int height = 0;
    int gridSize = 64;
    int tilesetUid = -1;

    std::vector<TerrainCell> cells;
    std::vector<VisualTile> visualTiles;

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

struct CollisionMask
{
    int width = 0;
    int height = 0;
    std::vector<bool> walkable;
    std::vector<bool> blocked;
};

struct OccluderGroup
{
    int targetLevel = 0;
    int sourceLevel = 0;
    std::vector<GridPos> wallCells;
    std::vector<GridPos> visualCells;
    std::vector<const VisualTile*> visualTiles;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
};

struct TilesetDef
{
    int uid = -1;
    std::string identifier;
    std::string relPath;
    std::string resolvedPath;
    int tileGridSize = 0;
    int width = 0;
    int height = 0;
    int columns = 0;
};

struct EntitySpawn
{
    std::string identifier;
    sf::Vector2f position;
    sf::Vector2f standingPoint;
    int currentLevel = 0;
    int tilesetUid = -1;
    sf::IntRect textureRect;
    sf::Vector2f scale{1.0f, 1.0f};
    CollisionShape collisionShape = CollisionShape::Rectangle;
    sf::FloatRect collisionLocalRect{{0.0f, 0.0f}, {0.0f, 0.0f}};
    std::optional<TraversalSurface> traversalSurface;
    std::optional<RampId> rampId;
    bool blocksMovement = true;
};

struct MapRuntime
{
    int width = 0;
    int height = 0;
    int gridSize = 64;

    std::vector<TilesetDef> tilesets;
    std::vector<TerrainLevel> levels;
    std::vector<CollisionMask> collisionMasks;
    std::vector<OccluderGroup> occluderGroups;
    std::vector<RampSurface> rampSurfaces;
    std::vector<EntitySpawn> entitySpawns;
};

struct HeroSpawn
{
    sf::Vector2f position;
    sf::Vector2f standingPoint;
    int currentLevel = 0;
    int tilesetUid = -1;
    sf::IntRect textureRect;
    sf::Vector2f scale{1.0f, 1.0f};
    CollisionShape collisionShape = CollisionShape::Rectangle;
    sf::FloatRect collisionLocalRect{{32.0f, 64.0f}, {32.0f, 20.0f}};
};
