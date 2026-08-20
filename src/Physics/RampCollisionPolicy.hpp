#pragma once

#include "CollisionBody.hpp"
#include "../World/WorldGeometry.hpp"

#include <vector>

class RampCollisionPolicy
{
public:
    explicit RampCollisionPolicy(
        const std::vector<RampTraversalGeometry>& ramps);

    [[nodiscard]] int collisionLevelForPosition(
        sf::Vector2f entityPivot,
        const RampTraversalGeometry& ramp) const;
    [[nodiscard]] int collisionLevelForBody(
        const CollisionBodyView& body,
        const RampTraversalGeometry* activeRamp) const;
    [[nodiscard]] bool allowsPosition(
        const CollisionBodyView& body,
        sf::Vector2f position,
        const RampTraversalGeometry& ramp) const;
    bool pushOutOfSides(
        const CollisionBodyView& body,
        const RampTraversalGeometry& ramp,
        sf::Vector2f& position) const;
    [[nodiscard]] bool isInsideObstacleOverrideArea(
        const CollisionBodyView& body,
        sf::Vector2f position,
        const RampTraversalGeometry& ramp) const;
    [[nodiscard]] bool hitsGroundBarrier(
        const CollisionBodyView& body,
        sf::Vector2f position) const;
    bool pushOutOfGroundBarriers(
        const CollisionBodyView& body,
        sf::Vector2f& position) const;

private:
    const std::vector<RampTraversalGeometry>& m_ramps;
};
