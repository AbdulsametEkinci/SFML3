#pragma once

#include "../Entity/EntityKind.hpp"
#include "../Entity/DialogueComponent.hpp"
#include "../Entity/FactionComponent.hpp"
#include "../World/EntityId.hpp"
#include "../World/WorldGeometry.hpp"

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
    EntityId id;
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
    int currentLevel = 0;
    std::vector<EntityAreaCell> collisionCells;
    std::vector<EntityAreaCell> interactionCells;
    std::vector<EntityAreaCell> attackRangeCells;
    std::vector<EntityAreaCell> attackableCells;
    std::vector<sf::Vector2f> movementPoints;
    std::vector<DialogueStep> dialogue;
    std::optional<FactionComponent> faction;
};

// LDtk entity definitions act as prefab-authoring data. Their tagged tiles
// are normalized once during loading, then reused by runtime-spawned entities.
struct EntityPrefabGeometry
{
    EntityKind kind = EntityKind::Unknown;
    std::vector<EntityAreaCell> collisionCells;
    std::vector<EntityAreaCell> interactionCells;
    std::vector<EntityAreaCell> attackRangeCells;
    std::vector<EntityAreaCell> attackableCells;
};

struct MapRuntime
{
    int width = 0;
    int height = 0;
    int gridSize = 64;

    std::vector<TerrainLevel> levels;
    std::vector<EntitySpawn> entitySpawns;
    std::vector<EntityPrefabGeometry> entityPrefabGeometries;
    std::vector<RampTraversalGeometry> ramps;
};
