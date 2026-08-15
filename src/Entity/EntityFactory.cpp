#include "EntityFactory.hpp"

std::unique_ptr<Hero> EntityFactory::createHero(const HeroSpawn& spawn)
{
    return std::make_unique<Hero>(spawn);
}

std::unique_ptr<SceneEntity> EntityFactory::createEntity(const EntitySpawn& spawn)
{
    auto entity = std::make_unique<SceneEntity>(spawn);
    if (spawn.identifier == "Sheep")
    {
        entity->setSpeed(70.0f);
    }
    else if (spawn.identifier == "AI_Unit")
    {
        entity->setSpeed(115.0f);
    }
    return entity;
}
