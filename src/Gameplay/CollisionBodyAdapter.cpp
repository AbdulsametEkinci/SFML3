#include "CollisionBodyAdapter.hpp"

#include "../Physics/CollisionWorld.hpp"

namespace Gameplay::CollisionBodyAdapter
{
CollisionBodyView fromEntity(
    EntityId id,
    const ComponentRegistry& components)
{
    const TransformComponent* transform = components.getTransform(id);
    const LevelComponent* level = components.getLevel(id);
    const CollisionComponent* collision = components.getCollision(id);
    const MotionComponent* motion = components.getMotion(id);
    const RampTraversalComponent* ramp = components.getRampTraversal(id);

    return {
        id,
        transform ? transform->position : sf::Vector2f{},
        level ? level->current : 0,
        collision,
        motion && motion->speed > 0.0f,
        ramp ? ramp->activeRampId : std::optional<RampId>{},
    };
}

std::vector<CollisionBodyView> fromRegistry(
    const EntityRegistry& entities,
    const ComponentRegistry& components)
{
    std::vector<CollisionBodyView> bodies;
    const std::vector<EntityId>& order = entities.ids();
    bodies.reserve(order.size());
    for (const EntityId& id : order)
    {
        if (components.getCollision(id))
        {
            bodies.push_back(fromEntity(id, components));
        }
    }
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
    }
}

void remove(
    EntityId id,
    EntityRegistry& entities,
    ComponentRegistry& components,
    CollisionWorld& collisionWorld)
{
    collisionWorld.removeBody(id);
    components.remove(id);
    (void)entities.remove(id);
}
}
