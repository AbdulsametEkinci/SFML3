#include "EntityFactory.hpp"

#include <utility>

namespace
{
std::optional<InteractionArea> makeInteractionArea(
    const std::vector<EntityAreaCell>& cells,
    AreaOrientationPolicy orientation)
{
    if (cells.empty())
    {
        return std::nullopt;
    }

    InteractionArea area;
    area.orientation = orientation;
    area.cells.reserve(cells.size());
    for (const EntityAreaCell& cell : cells)
    {
        area.cells.push_back({cell.localPosition, cell.size});
    }
    return area;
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
    if (profile.resourceSource)
    {
        entity.resourceSource().emplace(*profile.resourceSource);
    }
    if (profile.worker)
    {
        entity.worker().emplace();
    }
    if (profile.navigationAgent)
    {
        entity.navigationAgent().emplace();
    }
    if (profile.agentOrders)
    {
        entity.orders().emplace();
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

    entity->interaction() = makeInteractionArea(
        spawn.interactionCells,
        profile.interactionAreaOrientation);
    entity->attackRange() =
        makeInteractionArea(
            spawn.attackRangeCells,
            profile.attackRangeOrientation);
    return entity;
}
