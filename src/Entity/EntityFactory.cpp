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
    EntityId id,
    const EntityAssemblyProfile& profile,
    World::Registry& registry)
{
    if (profile.movementSpeed)
    {
        registry.set<MotionComponent>(
            id, MotionComponent{*profile.movementSpeed});
    }
    if (profile.attack)
    {
        AttackComponent value;
        value.profile = *profile.attack;
        registry.set<AttackComponent>(id, value);
    }
    if (profile.damageReceiver)
    {
        registry.set<DamageReceiverComponent>(
            id, DamageReceiverComponent{*profile.damageReceiver});
    }
    if (profile.defence)
    {
        registry.set<DefenceComponent>(
            id, DefenceComponent{*profile.defence});
    }
    if (profile.health)
    {
        registry.set<HealthComponent>(
            id, HealthComponent{profile.health->maximum});
    }
    if (profile.building)
    {
        registry.set<BuildingComponent>(
            id, BuildingComponent{*profile.building});
    }
    if (profile.pawn)
    {
        registry.set<PawnComponent>(id, PawnComponent{});
    }
    if (profile.resourceSource)
    {
        registry.set<ResourceSourceComponent>(
            id, ResourceSourceComponent{*profile.resourceSource});
    }
    if (profile.worker)
    {
        registry.set<WorkerComponent>(id, WorkerComponent{});
    }
    if (profile.combatAi)
    {
        registry.set<CombatAiComponent>(id, CombatAiComponent{});
    }
    if (profile.workerInventoryCapacity)
    {
        registry.set<WorkerInventoryComponent>(
            id,
            WorkerInventoryComponent{
                *profile.workerInventoryCapacity});
    }
    if (profile.navigationAgent)
    {
        NavigationAgentComponent agent;
        agent.rampTraffic = profile.rampTraffic;
        registry.set<NavigationAgentComponent>(
            id, std::move(agent));
    }
    if (profile.agentOrders)
    {
        registry.set<OrderComponent>(id, OrderComponent{});
    }
    if (profile.garrisonSlot)
    {
        registry.set<GarrisonSlotComponent>(
            id,
            GarrisonSlotComponent{*profile.garrisonSlot});
    }
}
}

bool EntityFactory::createEntity(
    EntityId id,
    const EntitySpawn& spawn,
    const EntityAssemblyProfile& profile,
    World::Registry& registry)
{
    if (spawn.kind != profile.kind)
    {
        return false;
    }

    TransformComponent transform;
    transform.position = spawn.position;
    registry.set<TransformComponent>(id, transform);

    LevelComponent level;
    level.current = spawn.currentLevel;
    registry.set<LevelComponent>(id, level);

    registry.set<CollisionComponent>(id, CollisionComponent{});
    registry.set<ActionComponent>(id, ActionComponent{});
    registry.set<RampTraversalComponent>(id, RampTraversalComponent{});
    registry.set<FacingComponent>(id, FacingComponent{});
    registry.set<Animation::Playback>(id, Animation::Playback{});

    if (spawn.faction)
    {
        registry.set<FactionComponent>(id, *spawn.faction);
    }

    applyProfile(id, profile, registry);

    if (profile.interactRange)
    {
        registry.set<InteractRangeComponent>(
            id, InteractRangeComponent{*profile.interactRange});
    }

    if (!spawn.dialogue.empty())
    {
        registry.set<DialogueComponent>(
            id, DialogueComponent{spawn.dialogue});
    }

    if (!spawn.collisionCells.empty())
    {
        TileMaskCollider collider;
        collider.cells.reserve(spawn.collisionCells.size());
        for (const EntityAreaCell& cell : spawn.collisionCells)
        {
            collider.cells.push_back({cell.localPosition, cell.size});
        }
        CollisionComponent collision;
        collision.tileMask = std::move(collider);
        registry.set<CollisionComponent>(id, std::move(collision));
    }
    else if (profile.defaultEllipse)
    {
        CollisionComponent collision;
        collision.ellipse = *profile.defaultEllipse;
        registry.set<CollisionComponent>(id, std::move(collision));
    }

    std::optional<InteractionArea> interactionArea =
        makeInteractionArea(
            spawn.interactionCells,
            profile.interactionAreaOrientation);
    std::optional<InteractionArea> damageArea =
        makeInteractionArea(
            spawn.attackableCells,
            profile.damageAreaOrientation);

    // Attackable_Range is an explicit building hurtbox. Unit combat uses the
    // existing Interaction_Range directly and therefore needs no duplicate
    // component.
    if (damageArea)
    {
        registry.set<DamageAreaComponent>(
            id, DamageAreaComponent{std::move(*damageArea)});
    }
    if (interactionArea)
    {
        registry.set<InteractionArea>(id, std::move(*interactionArea));
    }
    if (std::optional<InteractionArea> area =
            makeInteractionArea(
                spawn.attackRangeCells,
                profile.attackRangeOrientation))
    {
        registry.set<AttackRangeComponent>(
            id, AttackRangeComponent{std::move(*area)});
    }
    return true;
}
