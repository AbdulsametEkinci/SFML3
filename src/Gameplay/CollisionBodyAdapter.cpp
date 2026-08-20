#include "CollisionBodyAdapter.hpp"

namespace Gameplay::CollisionBodyAdapter
{
CollisionBodyView fromEntity(
    EntityId id,
    const BaseEntity& entity)
{
    return {
        id,
        entity.transform().position,
        entity.level().current,
        &entity.collision(),
        entity.motion() && entity.motion()->speed > 0.0f,
        entity.rampTraversal().activeRampId,
    };
}

std::vector<CollisionBodyView> fromRegistry(
    const EntityRegistry& entities)
{
    std::vector<CollisionBodyView> bodies;
    bodies.reserve(entities.records().size());
    for (const EntityRegistry::Record& record : entities.records())
    {
        if (record.entity)
        {
            bodies.push_back(fromEntity(record.id, *record.entity));
        }
    }
    return bodies;
}

void applyMovement(
    const MovementResolution& resolution,
    BaseEntity& entity)
{
    entity.transform().position = resolution.position;
    entity.level().current = resolution.ramp.level;
    entity.rampTraversal().activeRampId =
        resolution.ramp.activeRampId;
}
}
