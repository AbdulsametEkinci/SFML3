#include "GameWorld.hpp"

#include "../Entity/EntityFactory.hpp"

#include <algorithm>
#include <iostream>
#include <utility>

namespace World
{
bool GameWorld::initialize(
    MapRuntime map,
    TerrainCollisionMap terrainCollision,
    std::vector<EntityAssemblyProfile> entityProfiles)
{
    m_entities.clear();
    m_components.clear();
    m_map = std::move(map);
    m_terrainCollision = std::move(terrainCollision);
    m_navigationGrid = Navigation::Grid{
        m_terrainCollision,
        m_map.ramps};
    m_entityProfiles = std::move(entityProfiles);

    for (const EntitySpawn& spawn : m_map.entitySpawns)
    {
        const EntityAssemblyProfile* profile = entityProfile(spawn.kind);
        if (!profile)
        {
            return false;
        }
        const EntityId id = m_entities.add(spawn.id, spawn.kind);
        if (!id ||
            !EntityFactory::createEntity(
                id, spawn, *profile, m_components))
        {
            return false;
        }
    }

    std::cout << "[GameWorld] Entities="
              << m_entities.size() << "\n";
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

const Navigation::Grid& GameWorld::navigationGrid() const
{
    return m_navigationGrid;
}

EntityRegistry& GameWorld::entities()
{
    return m_entities;
}

const EntityRegistry& GameWorld::entities() const
{
    return m_entities;
}

ComponentRegistry& GameWorld::components()
{
    return m_components;
}

const ComponentRegistry& GameWorld::components() const
{
    return m_components;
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

const EntityAssemblyProfile* GameWorld::entityProfile(
    EntityKind kind) const
{
    const auto found = std::find_if(
        m_entityProfiles.begin(),
        m_entityProfiles.end(),
        [kind](const EntityAssemblyProfile& profile)
        {
            return profile.kind == kind;
        });
    return found != m_entityProfiles.end() ? &*found : nullptr;
}

EntityId GameWorld::spawn(
    EntityKind kind,
    sf::Vector2f position,
    int level)
{
    const EntityAssemblyProfile* profile = entityProfile(kind);
    if (!profile)
    {
        return {};
    }

    EntitySpawn spawn;
    spawn.kind = kind;
    spawn.position = position;
    spawn.currentLevel = level;
    if (const EntityPrefabGeometry* geometry = prefabGeometry(kind))
    {
        spawn.collisionCells = geometry->collisionCells;
        spawn.interactionCells = geometry->interactionCells;
        spawn.attackRangeCells = geometry->attackRangeCells;
        spawn.attackableCells = geometry->attackableCells;
    }
    const EntityId id = m_entities.add(kind);
    if (!id ||
        !EntityFactory::createEntity(
            id, spawn, *profile, m_components))
    {
        (void)m_entities.remove(id);
        return {};
    }
    return id;
}
}
