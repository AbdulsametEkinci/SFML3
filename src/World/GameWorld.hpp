#pragma once

#include "ComponentRegistry.hpp"
#include "EntityRegistry.hpp"
#include "TerrainCollisionMap.hpp"
#include "../Entity/EntityAssemblyProfile.hpp"
#include "../Map/MapRuntime.hpp"
#include "../Navigation/NavigationGrid.hpp"

#include <vector>

namespace World
{
// Owns mutable runtime world state. Loading/presentation code may prepare the
// authored inputs, but entity, terrain, and map lifetime belongs here.
class GameWorld
{
public:
    [[nodiscard]] bool initialize(
        MapRuntime map,
        TerrainCollisionMap terrainCollision,
        std::vector<EntityAssemblyProfile> entityProfiles);

    [[nodiscard]] const MapRuntime& map() const;
    [[nodiscard]] const TerrainCollisionMap& terrainCollision() const;
    [[nodiscard]] const Navigation::Grid& navigationGrid() const;
    [[nodiscard]] EntityRegistry& entities();
    [[nodiscard]] const EntityRegistry& entities() const;
    [[nodiscard]] ComponentRegistry& components();
    [[nodiscard]] const ComponentRegistry& components() const;
    [[nodiscard]] const EntityPrefabGeometry* prefabGeometry(
        EntityKind kind) const;
    [[nodiscard]] const EntityAssemblyProfile* entityProfile(
        EntityKind kind) const;
    [[nodiscard]] EntityId spawn(
        EntityKind kind,
        sf::Vector2f position,
        int level);

private:
    MapRuntime m_map;
    TerrainCollisionMap m_terrainCollision;
    Navigation::Grid m_navigationGrid;
    std::vector<EntityAssemblyProfile> m_entityProfiles;
    EntityRegistry m_entities;
    ComponentRegistry m_components;
};
}
