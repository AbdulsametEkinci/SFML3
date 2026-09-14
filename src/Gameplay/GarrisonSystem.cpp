#include "GarrisonSystem.hpp"

#include "CollisionBodyAdapter.hpp"
#include "../Entity/BuildingComponent.hpp"
#include "../Entity/FactionComponent.hpp"
#include "../Entity/GarrisonComponent.hpp"
#include "../Entity/LevelComponent.hpp"
#include "../Entity/MotionComponent.hpp"
#include "../Entity/TransformComponent.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <optional>
#include <vector>

namespace
{
struct AutomaticSpawnRequest
{
    EntityId host;
    EntityKind occupantKind = EntityKind::Unknown;
    sf::Vector2f position;
    int level = 0;
    std::optional<FactionComponent> faction;
};
}

namespace Gameplay
{
void GarrisonSystem::update(
    World::GameWorld& world,
    CollisionWorld& collisionWorld) const
{
    World::Registry& registry = world.registry();
    ComponentRegistry& components = registry.components();
    std::vector<AutomaticSpawnRequest> pendingSpawns;

    // Gather first: world.spawn() adds Transform/Level components and may
    // reallocate dense pools, so structural work cannot happen inside each().
    components.each<
        GarrisonSlotComponent,
        BuildingComponent,
        TransformComponent,
        LevelComponent>(
        [&](
            EntityId host,
            GarrisonSlotComponent& slot,
            BuildingComponent& building,
            TransformComponent& transform,
            LevelComponent& level)
        {
            if (slot.occupant && !registry.valid(slot.occupant))
            {
                slot.vacate();
            }

            const GarrisonSlotDefinition& definition = slot.definition;
            if (!building.isConstructed() ||
                !definition.spawnWhenConstructed ||
                definition.automaticOccupant == EntityKind::Unknown ||
                slot.automaticSpawnConsumed ||
                !slot.vacant())
            {
                return;
            }

            const FactionComponent* faction =
                components.getFaction(host);
            pendingSpawns.push_back({
                host,
                definition.automaticOccupant,
                transform.position + definition.localOffset,
                level.current + definition.levelDelta,
                faction
                    ? std::optional<FactionComponent>{*faction}
                    : std::nullopt,
            });
        });

    for (const AutomaticSpawnRequest& request : pendingSpawns)
    {
        if (!registry.valid(request.host))
        {
            continue;
        }
        GarrisonSlotComponent* slot =
            registry.tryGet<GarrisonSlotComponent>(request.host);
        if (!slot || !slot->vacant() || slot->automaticSpawnConsumed)
        {
            continue;
        }

        const EntityId occupant = world.spawn(
            request.occupantKind,
            request.position,
            request.level,
            request.faction);
        if (!occupant)
        {
            continue;
        }

        registry.set<GarrisonedComponent>(
            occupant,
            GarrisonedComponent{request.host});
        // Reacquire after spawn because component insertion may have moved a
        // dense pool. The host slot itself is stable for Archer today, but the
        // system stays correct for any future occupant prefab.
        slot = registry.tryGet<GarrisonSlotComponent>(request.host);
        if (!slot)
        {
            (void)registry.destroy(occupant);
            continue;
        }
        slot->occupy(occupant);
        slot->automaticSpawnConsumed = true;
        collisionWorld.updateBody(
            CollisionBodyAdapter::fromEntity(
                occupant,
                components));
    }

    // Attachment is authoritative while occupied: attack may continue, but
    // movement cannot drift the defender away from the climbed point.
    components.each<
        GarrisonedComponent,
        TransformComponent,
        LevelComponent>(
        [&](
            EntityId occupant,
            GarrisonedComponent& attached,
            TransformComponent& occupantTransform,
            LevelComponent& occupantLevel)
        {
            if (!registry.valid(attached.host))
            {
                return;
            }
            const GarrisonSlotComponent* slot =
                components.getGarrisonSlot(attached.host);
            const TransformComponent* hostTransform =
                components.getTransform(attached.host);
            const LevelComponent* hostLevel =
                components.getLevel(attached.host);
            if (!slot || slot->occupant != occupant ||
                !hostTransform || !hostLevel)
            {
                return;
            }

            occupantTransform.position =
                hostTransform->position + slot->definition.localOffset;
            occupantLevel.current =
                hostLevel->current + slot->definition.levelDelta;
            if (MotionComponent* motion = components.getMotion(occupant))
            {
                motion->velocity = {};
            }
            collisionWorld.updateBody(
                CollisionBodyAdapter::fromEntity(
                    occupant,
                    components));
        });
}

void GarrisonSystem::handleDefeated(
    const GameplayEventBuffer& events,
    World::Registry& registry,
    CollisionWorld& collisionWorld,
    World::EntityCommandBuffer& structuralCommands) const
{
    ComponentRegistry& components = registry.components();
    for (const GameplayEvent& event : events)
    {
        const auto* defeated = std::get_if<EntityDefeatedEvent>(&event);
        if (!defeated || !registry.valid(defeated->target))
        {
            continue;
        }

        if (const GarrisonedComponent* attached =
                components.getGarrisoned(defeated->target))
        {
            if (GarrisonSlotComponent* hostSlot =
                    components.getGarrisonSlot(attached->host))
            {
                if (hostSlot->occupant == defeated->target)
                {
                    hostSlot->vacate();
                }
            }
        }

        GarrisonSlotComponent* slot =
            components.getGarrisonSlot(defeated->target);
        if (!slot || !slot->occupant)
        {
            continue;
        }

        const EntityId occupant = slot->occupant;
        slot->vacate();
        if (slot->definition.destroyOccupantWithHost &&
            registry.valid(occupant))
        {
            collisionWorld.removeBody(occupant);
            structuralCommands.destroy(occupant);
        }
    }
}
}
