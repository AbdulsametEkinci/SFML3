#pragma once

#include "EntityCollisionPolicy.hpp"
#include "TerrainCollisionPolicy.hpp"

#include <vector>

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
    void positionAccepted(
        BaseEntity& entity,
        sf::Vector2f previousPosition) const;

private:
    RampTraversalSystem m_rampTraversal;
    TerrainCollisionPolicy m_terrainCollision;
    EntityCollisionPolicy m_entityCollision;
};
