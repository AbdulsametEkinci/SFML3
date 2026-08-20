#include "SceneEntity.hpp"

#include "../Prefab/EntityPrefabCatalog.hpp"

#include <utility>

SceneEntity::SceneEntity(const EntitySpawn& spawn)
    : BaseEntity(spawn.kind)
{
    transform().position = spawn.position;
    level().current = spawn.currentLevel;
    const Prefabs::EntityPrefab& prefab =
        Prefabs::entityPrefab(spawn.kind);
    if (!spawn.collisionCells.empty())
    {
        TileMaskCollider collider;
        collider.cells.reserve(spawn.collisionCells.size());
        for (const EntityAreaCell& cell : spawn.collisionCells)
        {
            collider.cells.push_back(
                {cell.localPosition, cell.size});
        }
        collision().tileMask = std::move(collider);
    }
    else if (prefab.physics.defaultCollider)
    {
        collision().ellipse = *prefab.physics.defaultCollider;
    }
    if (prefab.movement)
    {
        motion().emplace(prefab.movement->speed);
    }
    if (prefab.attack)
    {
        attack() = AttackComponent{*prefab.attack};
    }
    if (prefab.health)
    {
        health().emplace(prefab.health->maximum);
    }
    if (prefab.building)
    {
        building().emplace(*prefab.building);
    }
    if (!spawn.interactionCells.empty())
    {
        InteractionArea area;
        area.cells.reserve(spawn.interactionCells.size());
        for (const EntityAreaCell& cell : spawn.interactionCells)
        {
            area.cells.push_back({cell.localPosition, cell.size});
        }
        interaction() = std::move(area);
    }
}
