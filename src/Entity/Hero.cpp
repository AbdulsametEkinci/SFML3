#include "Hero.hpp"

#include "../Prefab/EntityPrefabCatalog.hpp"

#include <utility>

Hero::Hero(const HeroSpawn& spawn)
    : BaseEntity(EntityKind::Hero)
{
    transform().position = spawn.position;
    level().current = spawn.currentLevel;
    const Prefabs::EntityPrefab& prefab =
        Prefabs::entityPrefab(EntityKind::Hero);
    if (prefab.physics.defaultCollider)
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
