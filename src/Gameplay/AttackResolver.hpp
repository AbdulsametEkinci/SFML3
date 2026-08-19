#pragma once

#include "../Entity/EntityRegistry.hpp"

#include <vector>

class CollisionWorld;

class AttackResolver
{
public:
    AttackResolver(
        const CollisionWorld& collisionWorld,
        const EntityRegistry& entities);

    void resolve(BaseEntity& attacker) const;

private:
    const CollisionWorld& m_collisionWorld;
    const EntityRegistry& m_entities;
};
