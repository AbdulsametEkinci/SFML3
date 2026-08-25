#include "EntityFactory.hpp"

#include <utility>

namespace
{
template <typename TSpawn>
void applyInteractionArea(BaseEntity& entity, const TSpawn& spawn)
{
    if (spawn.interactionCells.empty())
    {
        return;
    }

    InteractionArea area;
    area.cells.reserve(spawn.interactionCells.size());
    for (const EntityAreaCell& cell : spawn.interactionCells)
    {
        area.cells.push_back({cell.localPosition, cell.size});
    }
    entity.interaction() = std::move(area);
}

void applyProfile(
    BaseEntity& entity,
    const EntityAssemblyProfile& profile)
{
    if (profile.movementSpeed)
    {
        entity.motion().emplace(*profile.movementSpeed);
    }
    if (profile.attack)
    {
        entity.attack() = AttackComponent{*profile.attack};
    }
    if (profile.health)
    {
        entity.health().emplace(profile.health->maximum);
    }
    if (profile.building)
    {
        entity.building().emplace(*profile.building);
    }
    if (profile.pawn)
    {
        entity.pawn().emplace();
    }
}
}

std::unique_ptr<BaseEntity> EntityFactory::createEntity(
    const EntitySpawn& spawn,
    const EntityAssemblyProfile& profile)
{
    if (spawn.kind != profile.kind)
    {
        return nullptr;
    }

    auto entity = std::make_unique<BaseEntity>(spawn.kind);
    entity->transform().position = spawn.position;
    entity->level().current = spawn.currentLevel;
    applyProfile(*entity, profile);

    if (!spawn.collisionCells.empty())
    {
        TileMaskCollider collider;
        collider.cells.reserve(spawn.collisionCells.size());
        for (const EntityAreaCell& cell : spawn.collisionCells)
        {
            collider.cells.push_back({cell.localPosition, cell.size});
        }
        entity->collision().tileMask = std::move(collider);
    }
    else if (profile.defaultEllipse)
    {
        entity->collision().ellipse = *profile.defaultEllipse;
    }

    applyInteractionArea(*entity, spawn);
    return entity;
}
