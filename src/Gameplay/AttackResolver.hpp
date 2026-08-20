#pragma once

#include "../World/EntityRegistry.hpp"

#include <vector>

class CollisionWorld;

class AttackResolver
{
public:
    AttackResolver(
        const CollisionWorld& collisionWorld,
        const EntityRegistry& entities);

    void resolve(EntityId attackerId, BaseEntity& attacker) const;

private:
    const CollisionWorld& m_collisionWorld;
    const EntityRegistry& m_entities;
};
