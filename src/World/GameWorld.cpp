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
    m_registry.clear();
    m_map = std::move(map);
    m_terrainCollision = std::move(terrainCollision);
    m_navigationGrid = Navigation::Grid{
        m_terrainCollision,
        m_map.ramps};
    m_entityProfiles = std::move(entityProfiles);
    m_registry.reserve(m_map.entitySpawns.size());

    for (const EntitySpawn& spawn : m_map.entitySpawns)
    {
        const EntityAssemblyProfile* profile = entityProfile(spawn.kind);
        if (!profile)
        {
            return false;
        }
        const EntityId id = m_registry.create(spawn.id, spawn.kind);
        if (!id ||
            !EntityFactory::createEntity(
                id, spawn, *profile, m_registry))
        {
            (void)m_registry.destroy(id);
            return false;
        }
    }

    std::cout << "[GameWorld] Entities="
              << m_registry.size() << "\n";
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

Registry& GameWorld::registry()
{
    return m_registry;
}

const Registry& GameWorld::registry() const
{
    return m_registry;
}

EntityRegistry& GameWorld::entities()
{
    return m_registry.entities();
}

const EntityRegistry& GameWorld::entities() const
{
    return m_registry.entities();
}

ComponentRegistry& GameWorld::components()
{
    return m_registry.components();
}

const ComponentRegistry& GameWorld::components() const
{
    return m_registry.components();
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
    int level,
    std::optional<FactionComponent> faction)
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
    spawn.faction = std::move(faction);
    if (!spawn.faction && isFactionEntityKind(kind))
    {
        spawn.faction = FactionComponent{};
    }
    if (const EntityPrefabGeometry* geometry = prefabGeometry(kind))
    {
        spawn.collisionCells = geometry->collisionCells;
        spawn.interactionCells = geometry->interactionCells;
        spawn.attackRangeCells = geometry->attackRangeCells;
        spawn.attackableCells = geometry->attackableCells;
    }
    const EntityId id = m_registry.create(kind);
    if (!id ||
        !EntityFactory::createEntity(
            id, spawn, *profile, m_registry))
    {
        (void)m_registry.destroy(id);
        return {};
    }
    return id;
}
}
