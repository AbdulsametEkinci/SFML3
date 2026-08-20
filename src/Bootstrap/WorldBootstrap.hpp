#pragma once

#include "../Map/AuthoredWorldDto.hpp"
#include "../Rendering/RenderScene.hpp"
#include "../World/TerrainCollisionMap.hpp"

namespace Bootstrap
{
struct WorldBootstrapResult
{
    MapRuntime world;
    TerrainCollisionMap terrainCollision;
    Rendering::RenderScene renderScene;
};

class WorldBootstrap
{
public:
    [[nodiscard]] bool build(
        AuthoredWorldDto authored,
        WorldBootstrapResult& outResult) const;
};
}
