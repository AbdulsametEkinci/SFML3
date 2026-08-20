#pragma once

#include "BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

class SceneEntity : public BaseEntity
{
public:
    explicit SceneEntity(const EntitySpawn& spawn);
};
