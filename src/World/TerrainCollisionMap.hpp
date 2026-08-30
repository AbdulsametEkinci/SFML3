#pragma once

#include "../Map/MapRuntime.hpp"

#include <cstddef>
#include <vector>

struct TerrainCollisionGrid
{
    int level = 0;
    int width = 0;
    int height = 0;
    int gridSize = 64;
    std::vector<bool> walkable;

    [[nodiscard]] bool inside(int x, int y) const;
    [[nodiscard]] bool isWalkable(int x, int y) const;
};

// Spatial world data derived once from authored terrain. Physics policies
// query it, but it contains no collision-response algorithm.
class TerrainCollisionMap
{
public:
    TerrainCollisionMap() = default;
    explicit TerrainCollisionMap(
        std::vector<TerrainCollisionGrid> levels);

    [[nodiscard]] const TerrainCollisionGrid* findLevel(int level) const;
    [[nodiscard]] const std::vector<TerrainCollisionGrid>& levels() const;

private:
    std::vector<TerrainCollisionGrid> m_levels;
};
