#include "WorldBootstrap.hpp"

#include "TerrainCollisionBuilder.hpp"
#include "../Content/GameCatalog.hpp"
#include "../Content/LevelCatalog.hpp"
#include "../Rendering/RenderSceneBuilder.hpp"

#include <cstdint>
#include <iostream>
#include <utility>

namespace Bootstrap
{
bool WorldBootstrap::build(
    AuthoredWorldDto authored,
    const Content::GameCatalog& catalog,
    const Content::AuthoredLevelFlowDefinition& levelFlow,
    WorldBootstrapResult& outResult) const
{
    outResult = {};
    outResult.resourceWork = catalog.resourceWork;
    std::uint32_t nextEntityId = 1;
    for (AuthoredEntityDto& entity : authored.entities)
    {
        entity.spawn.id = EntityId{nextEntityId++};
        authored.world.entitySpawns.push_back(entity.spawn);
    }
    std::uint32_t nextRampId = 1;
    for (AuthoredRampDto& ramp : authored.ramps)
    {
        ramp.id = RampId{nextRampId++};
        authored.world.ramps.push_back(
            {
                ramp.id,
                ramp.lowerLevel,
                ramp.direction,
                ramp.upperSide,
                ramp.lowerSide,
                ramp.lowerPortal,
                ramp.upperPortal,
                ramp.collisionLevelBoundary,
                ramp.backBarrier,
                ramp.frontBarrier,
            });
    }

    std::string levelFlowError;
    if (!Content::resolveLevelFlow(
            levelFlow,
            authored,
            outResult.levelFlow,
            levelFlowError))
    {
        std::cerr << levelFlowError << "\n";
        return false;
    }

    if (!Rendering::RenderSceneBuilder{}.build(
            authored,
            catalog,
            outResult.renderScene))
    {
        return false;
    }

    TerrainCollisionMap terrainCollision =
        TerrainCollisionBuilder{}.build(authored.world);
    std::vector<EntityAssemblyProfile> entityProfiles =
        catalog.assemblyProfiles();
    return outResult.world.initialize(
        std::move(authored.world),
        std::move(terrainCollision),
        std::move(entityProfiles));
}
}
