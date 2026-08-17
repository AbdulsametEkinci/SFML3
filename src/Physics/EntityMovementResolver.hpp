#pragma once

#include "CollisionWorld.hpp"

class EntityMovementResolver
{
public:
    explicit EntityMovementResolver(const CollisionWorld& collisionWorld);

    [[nodiscard]] sf::Vector2f move(
        BaseEntity& entity,
        sf::Vector2f velocity,
        float dt) const;

private:
    const CollisionWorld& m_collisionWorld;
};
