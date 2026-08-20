#pragma once

#include "CollisionWorld.hpp"

class EntityMovementResolver
{
public:
    explicit EntityMovementResolver(CollisionWorld& collisionWorld);

    [[nodiscard]] MovementResolution move(
        CollisionBodyView body,
        sf::Vector2f velocity,
        float dt) const;

private:
    CollisionWorld& m_collisionWorld;
};
