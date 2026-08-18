#pragma once

#include "../Entity/BaseEntity.hpp"

#include <vector>

class CollisionWorld;

class AttackResolver
{
public:
    AttackResolver(
        const CollisionWorld& collisionWorld,
        const std::vector<BaseEntity*>& entities);

    void resolve(BaseEntity& attacker) const;

private:
    const CollisionWorld& m_collisionWorld;
    const std::vector<BaseEntity*>& m_entities;
};
