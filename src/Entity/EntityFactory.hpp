#pragma once

#include "Hero.hpp"
#include "SceneEntity.hpp"
#include "../Map/TextureManager.hpp"

#include <memory>

class EntityFactory
{
public:
    [[nodiscard]] static std::unique_ptr<Hero> createHero(
        const HeroSpawn& spawn,
        const TextureManager& textures);

    [[nodiscard]] static std::unique_ptr<SceneEntity> createEntity(
        const EntitySpawn& spawn,
        const TextureManager& textures);
};
