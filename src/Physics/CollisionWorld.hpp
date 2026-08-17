#pragma once

#include "RampTraversalSystem.hpp"
#include "TerrainCollisionMap.hpp"
#include "../Entity/BaseEntity.hpp"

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
    [[nodiscard]] bool isInsideWalkableArea(
        const BaseEntity& entity,
        sf::Vector2f position) const;
    [[nodiscard]] bool isInsideRampTerrain(
        const BaseEntity& entity,
        sf::Vector2f position,
        const RampGeometry& ramp,
        int collisionLevel) const;
    [[nodiscard]] bool overlapsEntity(
        const BaseEntity& entity,
        sf::Vector2f position,
        int level,
        bool rampOverridesObstacles = false,
        const RampGeometry* movementRamp = nullptr) const;

    const TerrainCollisionMap& m_terrain;
    RampTraversalSystem m_rampTraversal;
    const std::vector<const BaseEntity*>& m_entities;
};
