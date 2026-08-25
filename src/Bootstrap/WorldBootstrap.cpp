#include "WorldBootstrap.hpp"

#include "EntityAssemblyCatalog.hpp"
#include "TerrainCollisionBuilder.hpp"
#include "../Rendering/RenderSceneBuilder.hpp"

#include <cstdint>
#include <utility>

namespace Bootstrap
{
bool WorldBootstrap::build(
    AuthoredWorldDto authored,
    WorldBootstrapResult& outResult) const
{
    outResult = {};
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

    if (!Rendering::RenderSceneBuilder{}.build(
            authored,
            outResult.renderScene))
    {
        return false;
    }

    TerrainCollisionMap terrainCollision =
        TerrainCollisionBuilder{}.build(authored.world);
    std::vector<EntityAssemblyProfile> entityProfiles =
        EntityAssemblyCatalog{}.build();
    return outResult.world.initialize(
        std::move(authored.world),
        std::move(terrainCollision),
        std::move(entityProfiles));
}
}
