#pragma once

#include "Hero.hpp"
#include "SceneEntity.hpp"

#include <memory>

class EntityFactory
{
public:
    [[nodiscard]] static std::unique_ptr<Hero> createHero(const HeroSpawn& spawn);

    [[nodiscard]] static std::unique_ptr<SceneEntity> createEntity(const EntitySpawn& spawn);
};
