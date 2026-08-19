#pragma once

#include "RampTraversalSystem.hpp"
#include "../Entity/EntityRegistry.hpp"

#include <vector>

class EntityCollisionPolicy
{
public:
    EntityCollisionPolicy(
        const EntityRegistry& entities,
        const RampTraversalSystem& rampTraversal);

    [[nodiscard]] bool overlapsAtLevel(
        const BaseEntity& entity,
        sf::Vector2f position,
        int level,
        bool rampOverridesObstacles = false,
        const RampGeometry* movementRamp = nullptr) const;
    bool pushOutAtLevel(
        const BaseEntity& entity,
        int level,
        bool rampOverridesObstacles,
        const RampGeometry* movementRamp,
        sf::Vector2f& position) const;

private:
    const EntityRegistry& m_entities;
    const RampTraversalSystem& m_rampTraversal;
};
