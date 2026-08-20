#include "GameWorld.hpp"

#include "../Entity/EntityFactory.hpp"

#include <iostream>
#include <memory>
#include <utility>

namespace World
{
bool GameWorld::initialize(
    MapRuntime map,
    const HeroSpawn& heroSpawn)
{
    m_entities.clear();
    m_map = std::move(map);
    m_terrainCollision.build(m_map);

    std::unique_ptr<Hero> hero = EntityFactory::createHero(heroSpawn);
    if (!hero ||
        !m_entities.add(std::move(hero), heroSpawn.instanceId))
    {
        return false;
    }

    for (const EntitySpawn& spawn : m_map.entitySpawns)
    {
        std::unique_ptr<SceneEntity> entity =
            EntityFactory::createEntity(spawn);
        if (!entity ||
            !m_entities.add(std::move(entity), spawn.instanceId))
        {
            return false;
        }
    }

    std::cout << "[GameWorld] Entities="
              << m_entities.records().size() << "\n";
    return true;
}

const MapRuntime& GameWorld::map() const
{
    return m_map;
}

const TerrainCollisionMap& GameWorld::terrainCollision() const
{
    return m_terrainCollision;
}

EntityRegistry& GameWorld::entities()
{
    return m_entities;
}

const EntityRegistry& GameWorld::entities() const
{
    return m_entities;
}
}
