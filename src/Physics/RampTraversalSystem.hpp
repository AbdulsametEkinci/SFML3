#pragma once

#include "RampCollisionPolicy.hpp"
#include "RampTraversalStateMachine.hpp"

class RampTraversalSystem
{
public:
    explicit RampTraversalSystem(
        const std::vector<RampTraversalGeometry>& ramps);

    [[nodiscard]] const RampTraversalGeometry* rampForMove(
        const CollisionBodyView& body,
        sf::Vector2f candidatePosition) const;
    [[nodiscard]] int collisionLevelForPosition(
        sf::Vector2f entityPivot,
        const RampTraversalGeometry& ramp) const;
    [[nodiscard]] int collisionLevelForBody(
        const CollisionBodyView& body) const;
    [[nodiscard]] const RampTraversalGeometry* activeRampForBody(
        const CollisionBodyView& body) const;
    [[nodiscard]] const RampTraversalGeometry* rampById(
        RampId id) const;
    [[nodiscard]] bool overlapsRamp(
        const CollisionBodyView& body,
        sf::Vector2f position) const;
    [[nodiscard]] bool overlapsRamp(
        const CollisionBodyView& body,
        sf::Vector2f position,
        RampId ramp) const;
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

    [[nodiscard]] RampTransition transitionAfterAccepted(
        const CollisionBodyView& body,
        sf::Vector2f acceptedPosition) const;

private:
    RampTraversalStateMachine m_stateMachine;
    RampCollisionPolicy m_collisionPolicy;
};
