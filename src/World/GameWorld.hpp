#pragma once

#include "EntityRegistry.hpp"
#include "TerrainCollisionMap.hpp"
#include "../Map/MapRuntime.hpp"

namespace World
{
// Owns mutable runtime world state. Loading/presentation code may prepare the
// authored inputs, but entity, terrain, and map lifetime belongs here.
class GameWorld
{
public:
    [[nodiscard]] bool initialize(
        MapRuntime map,
        TerrainCollisionMap terrainCollision);

    [[nodiscard]] const MapRuntime& map() const;
    [[nodiscard]] const TerrainCollisionMap& terrainCollision() const;
    [[nodiscard]] EntityRegistry& entities();
    [[nodiscard]] const EntityRegistry& entities() const;
    [[nodiscard]] const EntityPrefabGeometry* prefabGeometry(
        EntityKind kind) const;
    [[nodiscard]] EntityId spawn(
        EntityKind kind,
        sf::Vector2f position,
        int level);

private:
    MapRuntime m_map;
    TerrainCollisionMap m_terrainCollision;
    EntityRegistry m_entities;
};
}
