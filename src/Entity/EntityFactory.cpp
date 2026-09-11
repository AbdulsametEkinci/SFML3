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
    ComponentRegistry& registry)
{
    if (profile.movementSpeed)
    {
        registry.setMotion(id, MotionComponent{*profile.movementSpeed});
    }
    if (profile.attack)
    {
        AttackComponent value;
        value.profile = *profile.attack;
        registry.setAttack(id, value);
    }
    if (profile.health)
    {
        registry.setHealth(id, HealthComponent{profile.health->maximum});
    }
    if (profile.building)
    {
        registry.setBuilding(id, BuildingComponent{*profile.building});
    }
    if (profile.pawn)
    {
        registry.setPawn(id, PawnComponent{});
    }
    if (profile.resourceSource)
    {
        registry.setResourceSource(
            id, ResourceSourceComponent{*profile.resourceSource});
    }
    if (profile.worker)
    {
        registry.setWorker(id, WorkerComponent{});
    }
    if (profile.workerInventory)
    {
        registry.setWorkerInventory(id, WorkerInventoryComponent{});
    }
    if (profile.navigationAgent)
    {
        registry.setNavigationAgent(id, NavigationAgentComponent{});
    }
    if (profile.agentOrders)
    {
        registry.setOrder(id, OrderComponent{});
    }
}
}

bool EntityFactory::createEntity(
    EntityId id,
    const EntitySpawn& spawn,
    const EntityAssemblyProfile& profile,
    ComponentRegistry& registry)
{
    if (spawn.kind != profile.kind)
    {
        return false;
    }

    TransformComponent transform;
    transform.position = spawn.position;
    registry.setTransform(id, transform);

    LevelComponent level;
    level.current = spawn.currentLevel;
    registry.setLevel(id, level);

    registry.setCollision(id, CollisionComponent{});
    registry.setAction(id, ActionComponent{});
    registry.setRampTraversal(id, RampTraversalComponent{});
    registry.setFacing(id, FacingComponent{});
    registry.setAnimation(id, Animation::Playback{});

    applyProfile(id, profile, registry);

    if (profile.interactRange)
    {
        registry.setInteractRange(
            id, InteractRangeComponent{*profile.interactRange});
    }

    if (!spawn.dialogue.empty())
    {
        registry.setDialogue(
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
        registry.setCollision(id, std::move(collision));
    }
    else if (profile.defaultEllipse)
    {
        CollisionComponent collision;
        collision.ellipse = *profile.defaultEllipse;
        registry.setCollision(id, std::move(collision));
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
        registry.setDamageArea(
            id, DamageAreaComponent{std::move(*damageArea)});
    }
    if (interactionArea)
    {
        registry.setInteraction(id, std::move(*interactionArea));
    }
    if (std::optional<InteractionArea> area =
            makeInteractionArea(
                spawn.attackRangeCells,
                profile.attackRangeOrientation))
    {
        registry.setAttackRange(id, std::move(*area));
    }
    return true;
}
