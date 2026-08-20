#pragma once

#include "../Map/MapRuntime.hpp"
#include "../World/TerrainCollisionMap.hpp"

namespace Bootstrap
{
class TerrainCollisionBuilder
{
public:
    [[nodiscard]] TerrainCollisionMap build(
        const MapRuntime& map) const;
};
}
