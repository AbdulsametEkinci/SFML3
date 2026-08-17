#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

#include <vector>

class RampTraversalSystem
{
public:
    explicit RampTraversalSystem(const std::vector<RampGeometry>& ramps);

    [[nodiscard]] const RampGeometry* rampForMove(
        const BaseEntity& entity,
        sf::Vector2f candidatePosition) const;
    [[nodiscard]] int collisionLevelForPosition(
        sf::Vector2f entityPivot,
        const RampGeometry& ramp) const;
    [[nodiscard]] int collisionLevelForEntity(
        const BaseEntity& entity) const;
    [[nodiscard]] const RampGeometry* activeRampForEntity(
        const BaseEntity& entity) const;
    [[nodiscard]] bool allowsPosition(
        const BaseEntity& entity,
        sf::Vector2f position,
        const RampGeometry& ramp) const;
    [[nodiscard]] bool isInsideObstacleOverrideArea(
        const BaseEntity& entity,
        sf::Vector2f position,
        const RampGeometry& ramp) const;
    [[nodiscard]] bool hitsGroundBarrier(
        const BaseEntity& entity,
        sf::Vector2f position) const;

    void positionAccepted(
        BaseEntity& entity,
        sf::Vector2f previousPosition) const;

private:
    [[nodiscard]] const RampGeometry* findActiveRamp(
        const BaseEntity& entity) const;
    [[nodiscard]] const RampGeometry* findEntryRamp(
        const BaseEntity& entity,
        sf::Vector2f fromPosition,
        sf::Vector2f toPosition) const;

    const std::vector<RampGeometry>& m_ramps;
};
