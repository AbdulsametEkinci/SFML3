#pragma once

#include "Hero.hpp"
#include "StaticEntity.hpp"
#include "../Map/TextureManager.hpp"

#include <memory>

class EntityFactory
{
public:
    [[nodiscard]] static std::unique_ptr<Hero> createHero(
        const HeroSpawn& spawn,
        const TextureManager& textures);

    [[nodiscard]] static std::unique_ptr<StaticEntity> createStaticEntity(
        const EntitySpawn& spawn,
        const TextureManager& textures);
};
