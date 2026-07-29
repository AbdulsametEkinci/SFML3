#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"
#include "TraversalSystem.hpp"

#include <memory>
#include <vector>

class EntityMovementResolver
{
public:
    EntityMovementResolver(
        const MapRuntime& map,
        const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
        TraversalSystem& traversalSystem);

    void moveDynamicEntity(
        BaseEntity& entity,
        sf::Vector2f velocity,
        float dt,
        const BaseEntity* extraBlocker = nullptr) const;

private:
    void moveEntityWithMapCollision(
        BaseEntity& entity,
        sf::Vector2f velocity,
        float dt,
        const CollisionMask& mask,
        const BaseEntity* extraBlocker = nullptr) const;
    [[nodiscard]] bool canOccupyMapCollision(
        const BaseEntity& entity,
        const CollisionMask& mask,
        const BaseEntity* extraBlocker) const;
    [[nodiscard]] bool canOccupyActiveTraversalCollision(
        const BaseEntity& entity,
        const BaseEntity* extraBlocker) const;
    [[nodiscard]] bool hitsTraversalGroundBarrier(const BaseEntity& entity) const;

    const MapRuntime& m_map;
    const std::vector<std::unique_ptr<BaseEntity>>& m_sceneEntities;
    TraversalSystem& m_traversalSystem;
};
