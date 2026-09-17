#include "UnitOrderSystem.hpp"

#include "MoveFormationPolicy.hpp"

#include "../Entity/CombatAiComponent.hpp"
#include "../Entity/CombatSpatialSlotComponent.hpp"
#include "../Entity/FactionComponent.hpp"
#include "../Entity/GarrisonComponent.hpp"
#include "../Entity/HealthComponent.hpp"
#include "../Entity/LevelComponent.hpp"
#include "../Entity/NavigationGoalComponent.hpp"
#include "../Entity/TransformComponent.hpp"
#include "../Entity/SteeringRequestComponent.hpp"
#include "../Entity/SteeringStateComponent.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace Gameplay
{
namespace
{
constexpr float blueAutonomousEngagementRadius = 560.0f;
constexpr float redAutonomousEngagementRadius = 420.0f;

struct RolePlacement
{
    std::size_t index = 0;
    std::size_t count = 1;
};

struct GuardFormationGroup
{
    EntityId target;
    EntityKind role = EntityKind::Unknown;
    std::vector<EntityId> members;
};

bool alive(EntityId entity, const ComponentRegistry& components)
{
    const HealthComponent* health = components.getHealth(entity);
    return health && !health->depleted();
}

bool targetIsValid(
    UnitOrderKind order,
    EntityId actor,
    EntityId target,
    const EntityRegistry& entities,
    const ComponentRegistry& components)
{
    if (!entities.contains(actor) || !entities.contains(target) ||
        actor == target || !alive(actor, components) ||
        !alive(target, components))
    {
        return false;
    }
    const FactionComponent* actorFaction = components.getFaction(actor);
    const FactionComponent* targetFaction = components.getFaction(target);
    if (!actorFaction || !targetFaction)
    {
        return false;
    }
    if (order == UnitOrderKind::AttackTarget)
    {
        return actorFaction->color != targetFaction->color;
    }
    const EntityKind targetKind = entities.kind(target);
    return actorFaction->color == targetFaction->color &&
           (targetKind == EntityKind::Hero || isBuildingKind(targetKind));
}

bool activeCombatUnit(
    EntityId actor,
    const EntityRegistry& entities,
    const ComponentRegistry& components)
{
    return entities.contains(actor) &&
           isArmyUnitKind(entities.kind(actor)) &&
           components.getCombatAi(actor) &&
           components.getNavigationAgent(actor) &&
           components.getTransform(actor) &&
           components.getLevel(actor) &&
           components.getFaction(actor) &&
           !components.getGarrisoned(actor) &&
           alive(actor, components);
}

float autonomousEngagementRadius(
    EntityId actor,
    const ComponentRegistry& components)
{
    const FactionComponent* faction = components.getFaction(actor);
    return faction && faction->color == PlayerColor::Red
               ? redAutonomousEngagementRadius
               : blueAutonomousEngagementRadius;
}

void resetOrderHandoffs(
    EntityId actor,
    ComponentRegistry& components)
{
    // Replacing a strategic order invalidates every downstream locomotion
    // hand-off. Combat policy will publish the new goal this frame.
    components.set<NavigationGoalComponent>(
        actor,
        NavigationGoalComponent{});
    components.set<CombatSpatialSlotComponent>(
        actor,
        CombatSpatialSlotComponent{});
    components.set<SteeringRequestComponent>(
        actor,
        SteeringRequestComponent{});
    components.set<SteeringStateComponent>(
        actor,
        SteeringStateComponent{});
}

RolePlacement rolePlacement(
    EntityId actor,
    const std::vector<EntityId>& actors,
    const EntityRegistry& entities)
{
    const EntityKind role = entities.kind(actor);
    RolePlacement result;
    result.count = 0;
    for (EntityId candidate : actors)
    {
        if (entities.kind(candidate) != role)
        {
            continue;
        }
        if (candidate.value < actor.value)
        {
            ++result.index;
        }
        ++result.count;
    }
    result.count = std::max<std::size_t>(result.count, 1);
    return result;
}

void refreshGuardRolePlacements(World::GameWorld& world)
{
    EntityRegistry& entities = world.entities();
    ComponentRegistry& components = world.components();
    std::vector<GuardFormationGroup> groups;
    components.each<CombatAiComponent, UnitOrderComponent>(
        [&](EntityId actor,
            const CombatAiComponent&,
            const UnitOrderComponent& order)
        {
        if (!activeCombatUnit(actor, entities, components) ||
            order.kind != UnitOrderKind::GuardTarget ||
            !targetIsValid(
                order.kind,
                actor,
                order.target,
                entities,
                components))
        {
            return;
        }
        const EntityKind role = entities.kind(actor);
        auto group = std::find_if(
            groups.begin(),
            groups.end(),
            [&](const GuardFormationGroup& candidate)
            {
                return candidate.target == order.target &&
                       candidate.role == role;
            });
        if (group == groups.end())
        {
            groups.push_back({order.target, role, {actor}});
        }
        else
        {
            group->members.push_back(actor);
        }
        });

    for (GuardFormationGroup& group : groups)
    {
        std::sort(
            group.members.begin(),
            group.members.end(),
            [](EntityId left, EntityId right)
            {
                return left.value < right.value;
            });
        for (std::size_t index = 0;
             index < group.members.size();
             ++index)
        {
            UnitOrderComponent* order =
                components.getUnitOrder(group.members[index]);
            if (!order)
            {
                continue;
            }
            order->roleSlotIndex = index;
            order->roleSlotCount = group.members.size();
        }
    }
}
}

void UnitOrderSystem::clear()
{
    m_nextOrderId = 1;
}

void UnitOrderSystem::apply(
    const IntentBuffer& intents,
    World::GameWorld& world)
{
    EntityRegistry& entities = world.entities();
    ComponentRegistry& components = world.components();
    for (const Intent& value : intents)
    {
        if (const auto* move =
                std::get_if<IssueUnitMoveOrderIntent>(&value))
        {
            const Navigation::LevelGrid* destinationGrid =
                world.navigationGrid().findLevel(move->destinationLevel);
            if (!destinationGrid ||
                !destinationGrid->isTerrainWalkable(
                    destinationGrid->worldToCell(move->destination)))
            {
                continue;
            }

            std::vector<EntityId> actors;
            actors.reserve(move->actors.size());
            for (EntityId actor : move->actors)
            {
                if (std::find(actors.begin(), actors.end(), actor) ==
                        actors.end() &&
                    activeCombatUnit(actor, entities, components))
                {
                    actors.push_back(actor);
                }
            }
            std::sort(
                actors.begin(),
                actors.end(),
                [](EntityId left, EntityId right)
                {
                    return left.value < right.value;
                });
            const std::vector<MoveFormationAssignment> formation =
                MoveFormationPolicy::assign(
                    actors,
                    move->destination,
                    entities,
                    components);
            if (formation.empty())
            {
                continue;
            }

            const std::uint64_t orderId = m_nextOrderId++;
            for (std::size_t index = 0; index < actors.size(); ++index)
            {
                const EntityId actor = actors[index];
                const auto assignment = std::find_if(
                    formation.begin(),
                    formation.end(),
                    [actor](const MoveFormationAssignment& candidate)
                    {
                        return candidate.actor == actor;
                    });
                if (assignment == formation.end())
                {
                    continue;
                }
                const RolePlacement placement = rolePlacement(
                    actor,
                    actors,
                    entities);
                UnitOrderComponent order{
                    orderId,
                    UnitOrderKind::MoveToPosition,
                    {},
                    move->destination,
                    move->destinationLevel,
                    placement.index,
                    placement.count,
                    std::nullopt,
                    UnitOrderTargetPolicy::Explicit,
                };
                order.moveDestinationPosition = move->destination;
                order.moveDestinationLevel = move->destinationLevel;
                order.moveFormationPosition = assignment->position;
                order.assignedMovePosition = assignment->position;
                components.set<UnitOrderComponent>(actor, order);
                resetOrderHandoffs(actor, components);
            }
            continue;
        }

        const auto* command = std::get_if<IssueUnitOrderIntent>(&value);
        if (!command || !command->target ||
            command->order == UnitOrderKind::MoveToPosition)
        {
            continue;
        }

        std::vector<EntityId> actors;
        actors.reserve(command->actors.size());
        for (EntityId actor : command->actors)
        {
            if (std::find(actors.begin(), actors.end(), actor) != actors.end() ||
                !entities.contains(actor) ||
                !isArmyUnitKind(entities.kind(actor)) ||
                !components.getCombatAi(actor) ||
                components.getGarrisoned(actor) ||
                !targetIsValid(
                    command->order,
                    actor,
                    command->target,
                    entities,
                    components))
            {
                continue;
            }
            actors.push_back(actor);
        }
        if (actors.empty())
        {
            continue;
        }

        std::sort(
            actors.begin(),
            actors.end(),
            [](EntityId left, EntityId right)
            {
                return left.value < right.value;
            });
        const TransformComponent* targetTransform =
            components.getTransform(command->target);
        const LevelComponent* targetLevel =
            components.getLevel(command->target);
        if (!targetTransform || !targetLevel)
        {
            continue;
        }

        const std::uint64_t orderId = m_nextOrderId++;
        for (EntityId actor : actors)
        {
            const RolePlacement placement = rolePlacement(
                actor,
                actors,
                entities);
            components.set<UnitOrderComponent>(
                actor,
                UnitOrderComponent{
                    orderId,
                    command->order,
                    command->target,
                    targetTransform->position,
                    targetLevel->current,
                    placement.index,
                    placement.count,
                    command->engagementRadius,
                    command->targetPolicy,
                });
            resetOrderHandoffs(actor, components);
        }
    }
}

void UnitOrderSystem::maintainAutonomousDefaults(
    World::GameWorld& world)
{
    EntityRegistry& entities = world.entities();
    ComponentRegistry& components = world.components();

    // Arrival completes the explicit ground order. UnitOrderSystem remains
    // the sole owner of strategic order ids and restores normal autonomous
    // combat without teaching navigation about combat policy.
    std::vector<std::uint64_t> completedMoveOrders;
    components.each<CombatAiComponent, UnitOrderComponent>(
        [&](EntityId actor,
            const CombatAiComponent&,
            const UnitOrderComponent& order)
        {
        const NavigationGoalComponent* goal =
            components.getNavigationGoal(actor);
        if (activeCombatUnit(actor, entities, components) &&
            order.kind == UnitOrderKind::MoveToPosition && goal &&
            goal->ownerOrderId == order.orderId &&
            goal->kind == NavigationGoalKind::MoveOrder &&
            goal->status == NavigationGoalStatus::Arrived &&
            std::find(
                completedMoveOrders.begin(),
                completedMoveOrders.end(),
                order.orderId) == completedMoveOrders.end())
        {
            completedMoveOrders.push_back(order.orderId);
        }
        });
    for (std::uint64_t completedOrderId : completedMoveOrders)
    {
        std::vector<EntityId> arrivedMembers;
        components.each<CombatAiComponent, UnitOrderComponent>(
            [&](EntityId actor,
                const CombatAiComponent&,
                const UnitOrderComponent& order)
            {
            const NavigationGoalComponent* goal =
                components.getNavigationGoal(actor);
            if (order.orderId == completedOrderId &&
                order.kind == UnitOrderKind::MoveToPosition && goal &&
                goal->status == NavigationGoalStatus::Arrived &&
                activeCombatUnit(actor, entities, components))
            {
                arrivedMembers.push_back(actor);
            }
            });
        assignAutonomousOrder(std::move(arrivedMembers), world);
    }

    std::vector<EntityId> blueWithoutOrder;
    std::vector<EntityId> redWithoutOrder;
    for (EntityId actor : entities.ids())
    {
        if (!activeCombatUnit(actor, entities, components) ||
            components.getUnitOrder(actor))
        {
            continue;
        }
        const FactionComponent& faction = *components.getFaction(actor);
        (faction.color == PlayerColor::Red
             ? redWithoutOrder
             : blueWithoutOrder).push_back(actor);
    }
    assignAutonomousOrder(std::move(blueWithoutOrder), world);
    assignAutonomousOrder(std::move(redWithoutOrder), world);

    // Preserve group identity when a protected entity disappears: every
    // surviving member of that Guard order returns to the default Attack
    // behavior together instead of silently becoming an anchorless Guard.
    std::vector<std::uint64_t> expiredGuardOrders;
    components.each<CombatAiComponent, UnitOrderComponent>(
        [&](EntityId actor,
            const CombatAiComponent&,
            const UnitOrderComponent& order)
        {
        if (!activeCombatUnit(actor, entities, components) ||
            order.kind != UnitOrderKind::GuardTarget ||
            (order.target && entities.contains(order.target) &&
             alive(order.target, components)))
        {
            return;
        }
        if (std::find(
                expiredGuardOrders.begin(),
                expiredGuardOrders.end(),
                order.orderId) == expiredGuardOrders.end())
        {
            expiredGuardOrders.push_back(order.orderId);
        }
        });

    for (const std::uint64_t expiredOrderId : expiredGuardOrders)
    {
        std::vector<EntityId> members;
        components.each<CombatAiComponent, UnitOrderComponent>(
            [&](EntityId actor,
                const CombatAiComponent&,
                const UnitOrderComponent& order)
            {
            if (order.orderId == expiredOrderId &&
                activeCombatUnit(actor, entities, components))
            {
                members.push_back(actor);
            }
            });
        assignAutonomousOrder(std::move(members), world);
    }
    refreshGuardRolePlacements(world);
}

void UnitOrderSystem::assignAutonomousOrder(
    std::vector<EntityId> actors,
    World::GameWorld& world)
{
    if (actors.empty())
    {
        return;
    }
    EntityRegistry& entities = world.entities();
    ComponentRegistry& components = world.components();
    std::sort(
        actors.begin(),
        actors.end(),
        [](EntityId left, EntityId right)
        {
            return left.value < right.value;
        });
    const std::uint64_t orderId = m_nextOrderId++;
    for (EntityId actor : actors)
    {
        const RolePlacement placement = rolePlacement(
            actor,
            actors,
            entities);
        const TransformComponent& transform =
            *components.getTransform(actor);
        const LevelComponent& level = *components.getLevel(actor);
        components.set<UnitOrderComponent>(
            actor,
            UnitOrderComponent{
                orderId,
                UnitOrderKind::AttackTarget,
                {},
                transform.position,
                level.current,
                placement.index,
                placement.count,
                autonomousEngagementRadius(actor, components),
                UnitOrderTargetPolicy::Autonomous,
            });
        resetOrderHandoffs(actor, components);
    }
}
}
