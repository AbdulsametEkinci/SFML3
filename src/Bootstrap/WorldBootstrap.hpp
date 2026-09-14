#pragma once

#include "../Map/AuthoredWorldDto.hpp"
#include "../Rendering/RenderScene.hpp"
#include "../World/GameWorld.hpp"
#include "../Gameplay/ResourceProfileCatalog.hpp"
#include "../Gameplay/LevelFlowDefinition.hpp"

namespace Content
{
struct AuthoredLevelFlowDefinition;
}

namespace Content
{
class GameCatalog;
}

namespace Bootstrap
{
struct WorldBootstrapResult
{
    World::GameWorld world;
    Rendering::RenderScene renderScene;
    Gameplay::ResourceWorkCatalog resourceWork;
    Gameplay::LevelFlowDefinition levelFlow;
};

class WorldBootstrap
{
public:
    [[nodiscard]] bool build(
        AuthoredWorldDto authored,
        const Content::GameCatalog& catalog,
        const Content::AuthoredLevelFlowDefinition& levelFlow,
        WorldBootstrapResult& outResult) const;
};
}
