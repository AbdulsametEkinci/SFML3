#include "EntityFactory.hpp"

std::unique_ptr<Hero> EntityFactory::createHero(const HeroSpawn& spawn)
{
    return std::make_unique<Hero>(spawn);
}

std::unique_ptr<SceneEntity> EntityFactory::createEntity(const EntitySpawn& spawn)
{
    return std::make_unique<SceneEntity>(spawn);
}
