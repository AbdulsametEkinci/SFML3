#include "GameWorld.hpp"

#include "../Entity/EntityFactory.hpp"

#include <iostream>
#include <memory>
#include <utility>

namespace World
{
bool GameWorld::initialize(
    MapRuntime map,
    TerrainCollisionMap terrainCollision)
{
    m_entities.clear();
    m_map = std::move(map);
    m_terrainCollision = std::move(terrainCollision);

    for (const EntitySpawn& spawn : m_map.entitySpawns)
    {
        std::unique_ptr<BaseEntity> entity =
            EntityFactory::createEntity(spawn);
        if (!entity ||
            !m_entities.add(spawn.id, std::move(entity)))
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
