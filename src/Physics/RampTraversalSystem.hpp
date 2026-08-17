#pragma once

#include "RampCollisionPolicy.hpp"
#include "RampTraversalStateMachine.hpp"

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

    void positionAccepted(
        BaseEntity& entity,
        sf::Vector2f previousPosition) const;

private:
    RampTraversalStateMachine m_stateMachine;
    RampCollisionPolicy m_collisionPolicy;
};
