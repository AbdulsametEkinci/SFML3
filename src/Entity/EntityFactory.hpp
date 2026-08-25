#pragma once

#include "BaseEntity.hpp"
#include "EntityAssemblyProfile.hpp"
#include "../Map/MapRuntime.hpp"

#include <memory>

class EntityFactory
{
public:
    [[nodiscard]] static std::unique_ptr<BaseEntity> createEntity(
        const EntitySpawn& spawn,
        const EntityAssemblyProfile& profile);
};
