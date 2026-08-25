#pragma once

#include "../Map/AuthoredWorldDto.hpp"
#include "../Rendering/RenderScene.hpp"
#include "../World/GameWorld.hpp"

namespace Bootstrap
{
struct WorldBootstrapResult
{
    World::GameWorld world;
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
