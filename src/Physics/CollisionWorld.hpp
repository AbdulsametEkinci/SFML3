#pragma once

#include "EntityCollisionPolicy.hpp"
#include "TerrainCollisionPolicy.hpp"

#include <vector>

struct CollisionProjection
{
    sf::Vector2f position;
    bool corrected = false;
    bool valid = false;
};

class CollisionWorld
{
public:
    CollisionWorld(
        const TerrainCollisionMap& terrain,
        const std::vector<RampGeometry>& ramps,
        const std::vector<const BaseEntity*>& entities);

    [[nodiscard]] bool canOccupy(
        const BaseEntity& entity,
        sf::Vector2f position) const;
    [[nodiscard]] CollisionProjection projectPosition(
        const BaseEntity& entity,
        sf::Vector2f desiredPosition) const;
    [[nodiscard]] int collisionLevelForEntity(
        const BaseEntity& entity) const;
    void positionAccepted(
        BaseEntity& entity,
        sf::Vector2f previousPosition) const;

private:
    RampTraversalSystem m_rampTraversal;
    TerrainCollisionPolicy m_terrainCollision;
    EntityCollisionPolicy m_entityCollision;
};
