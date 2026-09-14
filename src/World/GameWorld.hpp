#pragma once

#include "Registry.hpp"
#include "TerrainCollisionMap.hpp"
#include "../Entity/EntityAssemblyProfile.hpp"
#include "../Map/MapRuntime.hpp"
#include "../Navigation/NavigationGrid.hpp"

#include <optional>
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
    [[nodiscard]] Registry& registry();
    [[nodiscard]] const Registry& registry() const;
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
        int level,
        std::optional<FactionComponent> faction = std::nullopt);

private:
    MapRuntime m_map;
    TerrainCollisionMap m_terrainCollision;
    Navigation::Grid m_navigationGrid;
    std::vector<EntityAssemblyProfile> m_entityProfiles;
    Registry m_registry;
};
}
