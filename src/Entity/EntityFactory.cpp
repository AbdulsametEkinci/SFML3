#include "EntityFactory.hpp"

#include "../Gameplay/CombatProfileCatalog.hpp"
#include "../Gameplay/MovementProfileCatalog.hpp"
#include "../Physics/CollisionProfileCatalog.hpp"
#include "../World/EntityArchetypeCatalog.hpp"

#include <utility>

namespace
{
void applyCatalogDefaults(BaseEntity& entity, EntityKind kind)
{
    if (const Gameplay::MovementProfile* movement =
            Gameplay::movementProfile(kind))
    {
        entity.motion().emplace(movement->speed);
    }
    if (const AttackProfile* combat = Gameplay::combatProfile(kind))
    {
        entity.attack() = AttackComponent{*combat};
    }

    const World::EntityArchetypeDefinition& archetype =
        World::entityArchetype(kind);
    if (archetype.health)
    {
        entity.health().emplace(archetype.health->maximum);
    }
    if (archetype.building)
    {
        entity.building().emplace(*archetype.building);
    }
    if (archetype.pawn)
    {
        entity.pawn().emplace();
    }
}

void applyDefaultCollider(BaseEntity& entity, EntityKind kind)
{
    if (const Physics::CollisionProfile* collider =
            Physics::collisionProfile(kind))
    {
        entity.collision().ellipse = collider->ellipse;
    }
}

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
}

std::unique_ptr<BaseEntity> EntityFactory::createEntity(
    const EntitySpawn& spawn)
{
    auto entity = std::make_unique<BaseEntity>(spawn.kind);
    entity->transform().position = spawn.position;
    entity->level().current = spawn.currentLevel;
    applyCatalogDefaults(*entity, spawn.kind);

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
    else
    {
        applyDefaultCollider(*entity, spawn.kind);
    }
    applyInteractionArea(*entity, spawn);
    return entity;
}
