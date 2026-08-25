#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Entity/ResourceKind.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
class ResourceTargetQuery
{
public:
    [[nodiscard]] EntityId findNearest(
        EntityId workerId,
        const BaseEntity& worker,
        ResourceKind resource,
        float acquisitionRadius,
        const EntityRegistry& entities,
        const CollisionWorld& collisionWorld) const;

    [[nodiscard]] bool isEligible(
        EntityId workerId,
        const BaseEntity& worker,
        EntityId targetId,
        const BaseEntity& target,
        ResourceKind resource,
        float acquisitionRadius,
        const CollisionWorld& collisionWorld) const;

    [[nodiscard]] bool attackRangeOverlaps(
        EntityId workerId,
        const BaseEntity& worker,
        EntityId targetId,
        const BaseEntity& target,
        const CollisionWorld& collisionWorld) const;
};
}
