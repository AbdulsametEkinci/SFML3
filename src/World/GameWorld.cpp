#include "GameWorld.hpp"

#include "../Entity/EntityFactory.hpp"

#include <algorithm>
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

const EntityPrefabGeometry* GameWorld::prefabGeometry(
    EntityKind kind) const
{
    const auto found = std::find_if(
        m_map.entityPrefabGeometries.begin(),
        m_map.entityPrefabGeometries.end(),
        [kind](const EntityPrefabGeometry& geometry)
        {
            return geometry.kind == kind;
        });
    return found != m_map.entityPrefabGeometries.end()
               ? &*found
               : nullptr;
}

EntityId GameWorld::spawn(
    EntityKind kind,
    sf::Vector2f position,
    int level)
{
    EntitySpawn spawn;
    spawn.kind = kind;
    spawn.position = position;
    spawn.currentLevel = level;
    if (const EntityPrefabGeometry* geometry = prefabGeometry(kind))
    {
        spawn.collisionCells = geometry->collisionCells;
        spawn.interactionCells = geometry->interactionCells;
    }
    return m_entities.add(EntityFactory::createEntity(spawn));
}
}
