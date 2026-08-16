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

class TerrainCollisionMap
{
public:
    void build(const MapRuntime& map);

    [[nodiscard]] const TerrainCollisionGrid* findLevel(int level) const;

private:
    std::vector<TerrainCollisionGrid> m_levels;
};
