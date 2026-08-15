#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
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

// Authoring data only. These lines describe the Ramp sprite in local space;
// they do not participate in collision, movement, level transitions or sort.
struct RampPointData
{
    LineSegment sideA;
    LineSegment sideB;
    LineSegment entrance;
    LineSegment exit;
    LineSegment offset;
    LineSegment ground;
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

struct CollisionMask
{
    int width = 0;
    int height = 0;
    std::vector<bool> walkable;
    std::vector<bool> blocked;
};

struct EntitySpawn
{
    std::string instanceId;
    std::string identifier;
    sf::Vector2f position;
    int currentLevel = 0;
    std::vector<sf::Vector2f> moveTargets;
    sf::Vector2f geometryScale{1.0f, 1.0f};
    sf::Vector2f visualLocalOrigin;
    CollisionShape collisionShape = CollisionShape::Rectangle;
    sf::FloatRect collisionLocalRect{{0.0f, 0.0f}, {0.0f, 0.0f}};
    std::optional<RampPointData> rampPoints;
    bool blocksMovement = true;
};

struct MapRuntime
{
    int width = 0;
    int height = 0;
    int gridSize = 64;

    std::vector<TerrainLevel> levels;
    std::vector<CollisionMask> collisionMasks;
    std::vector<EntitySpawn> entitySpawns;
};

struct HeroSpawn
{
    std::string instanceId;
    sf::Vector2f position;
    int currentLevel = 0;
    sf::Vector2f geometryScale{1.0f, 1.0f};
    CollisionShape collisionShape = CollisionShape::Ellipse;
    sf::FloatRect collisionLocalRect{{-24.0f, -16.0f}, {48.0f, 32.0f}};
};
