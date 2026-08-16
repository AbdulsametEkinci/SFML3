#pragma once

#include "CollisionWorld.hpp"

class EntityMovementResolver
{
public:
    explicit EntityMovementResolver(const CollisionWorld& collisionWorld);

    void move(
        BaseEntity& entity,
        sf::Vector2f velocity,
        float dt) const;

private:
    const CollisionWorld& m_collisionWorld;
};
