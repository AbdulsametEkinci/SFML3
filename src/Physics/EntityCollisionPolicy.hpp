#pragma once

#include "CollisionBody.hpp"
#include "RampTraversalSystem.hpp"

#include <vector>

class EntityCollisionPolicy
{
public:
    EntityCollisionPolicy(
        const std::vector<CollisionBodyView>& bodies,
        const RampTraversalSystem& rampTraversal);

    [[nodiscard]] bool overlapsAtLevel(
        const CollisionBodyView& body,
        sf::Vector2f position,
        int level,
        bool rampOverridesObstacles = false,
        const RampTraversalGeometry* movementRamp = nullptr) const;
    bool pushOutAtLevel(
        const CollisionBodyView& body,
        int level,
        bool rampOverridesObstacles,
        const RampTraversalGeometry* movementRamp,
        sf::Vector2f& position) const;

private:
    const std::vector<CollisionBodyView>& m_bodies;
    const RampTraversalSystem& m_rampTraversal;
};
