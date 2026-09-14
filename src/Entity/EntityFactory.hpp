#pragma once

#include "EntityAssemblyProfile.hpp"
#include "../Map/MapRuntime.hpp"
#include "../World/Registry.hpp"

class EntityFactory
{
public:
    // Materializes components for an already-created entity. Registry guards
    // the lifetime boundary, while this factory owns prefab composition only.
    [[nodiscard]] static bool createEntity(
        EntityId id,
        const EntitySpawn& spawn,
        const EntityAssemblyProfile& profile,
        World::Registry& registry);
};
