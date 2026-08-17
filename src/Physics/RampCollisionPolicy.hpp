#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

#include <vector>

class RampCollisionPolicy
{
public:
    explicit RampCollisionPolicy(const std::vector<RampGeometry>& ramps);

    [[nodiscard]] int collisionLevelForPosition(
        sf::Vector2f entityPivot,
        const RampGeometry& ramp) const;
    [[nodiscard]] int collisionLevelForEntity(
        const BaseEntity& entity,
        const RampGeometry* activeRamp) const;
    [[nodiscard]] bool allowsPosition(
        const BaseEntity& entity,
        sf::Vector2f position,
        const RampGeometry& ramp) const;
    bool pushOutOfSides(
        const BaseEntity& entity,
        const RampGeometry& ramp,
        sf::Vector2f& position) const;
    [[nodiscard]] bool isInsideObstacleOverrideArea(
        const BaseEntity& entity,
        sf::Vector2f position,
        const RampGeometry& ramp) const;
    [[nodiscard]] bool hitsGroundBarrier(
        const BaseEntity& entity,
        sf::Vector2f position) const;
    bool pushOutOfGroundBarriers(
        const BaseEntity& entity,
        sf::Vector2f& position) const;

private:
    const std::vector<RampGeometry>& m_ramps;
};
