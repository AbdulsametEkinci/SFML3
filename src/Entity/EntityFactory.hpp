#pragma once

#include "EntityAssemblyProfile.hpp"
#include "../Map/MapRuntime.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityId.hpp"

class EntityFactory
{
public:
    // Materializes all components for `id` into `registry` from the spawn and
    // profile. Entity identity/kind is owned by EntityRegistry and set by the
    // caller before this call; this factory does not write it.
    [[nodiscard]] static bool createEntity(
        EntityId id,
        const EntitySpawn& spawn,
        const EntityAssemblyProfile& profile,
        ComponentRegistry& registry);
};
