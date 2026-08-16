#pragma once

#include "CollisionWorld.hpp"

enum class MovementCollisionResponse
{
    Slide,
    Stop
};

class EntityMovementResolver
{
public:
    explicit EntityMovementResolver(const CollisionWorld& collisionWorld);

    void move(
        BaseEntity& entity,
        sf::Vector2f velocity,
        float dt,
        MovementCollisionResponse response =
            MovementCollisionResponse::Slide) const;

private:
    const CollisionWorld& m_collisionWorld;
};
