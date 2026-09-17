#include "CollisionBodyAdapter.hpp"

#include "../Physics/CollisionWorld.hpp"

namespace Gameplay::CollisionBodyAdapter
{
namespace
{
constexpr sf::Vector2f combatPeerCollisionSize{10.0f, 10.0f};

std::optional<EllipseCollider> activeGuardCollider(
    EntityId id,
    const ComponentRegistry& components)
{
    const DefenceComponent* defence = components.getDefence(id);
    const ActionComponent* action = components.getAction(id);
    const FacingComponent* facing = components.getFacing(id);
    if (!defence || !defence->profile.collision || !action || !facing ||
        action->state() != ActionState::Defending)
    {
        return std::nullopt;
    }

    const DefenceProfile& profile = defence->profile;
    EllipseCollider guard = profile.collision->shape;
    const sf::Vector2f direction =
        profile.orientation == AreaOrientationPolicy::EightWay
            ? facingDirectionVector(facing->direction())
            : (facing->horizontal() == HorizontalFacing::Left
                   ? sf::Vector2f{-1.0f, 0.0f}
                   : sf::Vector2f{1.0f, 0.0f});
    guard.localCenter +=
        direction * profile.collision->forwardOffset;
    return guard;
}
}

CollisionBodyView fromEntity(
    EntityId id,
    const ComponentRegistry& components)
{
    const TransformComponent* transform = components.getTransform(id);
    const LevelComponent* level = components.getLevel(id);
    const CollisionComponent* collision = components.getCollision(id);
    const MotionComponent* motion = components.getMotion(id);
    const NavigationAgentComponent* navigation =
        components.getNavigationAgent(id);
    const RampTraversalComponent* ramp = components.getRampTraversal(id);
    const FactionComponent* faction = components.getFaction(id);

    return {
        id,
        transform ? transform->position : sf::Vector2f{},
        level ? level->current : 0,
        collision,
        activeGuardCollider(id, components),
        faction
            ? std::optional<int>{static_cast<int>(faction->color)}
            : std::nullopt,
        components.getCombatAi(id)
            ? combatPeerCollisionSize
            : sf::Vector2f{},
        motion && motion->speed > 0.0f,
        navigation
            ? navigation->rampTraffic
            : RampTrafficPolicy::Exclusive,
        ramp ? ramp->activeRampId : std::optional<RampId>{},
        ramp ? ramp->direction
             : std::optional<RampTraversalDirection>{},
    };
}

std::vector<CollisionBodyView> fromRegistry(
    const EntityRegistry& entities,
    const ComponentRegistry& components)
{
    std::vector<CollisionBodyView> bodies;
    bodies.reserve(entities.size());
    components.each<
        TransformComponent,
        LevelComponent,
        CollisionComponent,
        RampTraversalComponent>(
        [&](
            EntityId id,
            const TransformComponent&,
            const LevelComponent&,
            const CollisionComponent&,
            const RampTraversalComponent&)
        {
            bodies.push_back(fromEntity(id, components));
        });
    return bodies;
}

void applyMovement(
    const MovementResolution& resolution,
    ComponentRegistry& components,
    EntityId id)
{
    if (TransformComponent* transform = components.getTransform(id))
    {
        transform->position = resolution.position;
    }
    if (LevelComponent* level = components.getLevel(id))
    {
        level->current = resolution.ramp.level;
    }
    if (RampTraversalComponent* ramp = components.getRampTraversal(id))
    {
        ramp->activeRampId = resolution.ramp.activeRampId;
        ramp->direction = resolution.ramp.direction;
    }
}

void remove(
    EntityId id,
    World::Registry& registry,
    CollisionWorld& collisionWorld)
{
    collisionWorld.removeBody(id);
    (void)registry.destroy(id);
}
}
