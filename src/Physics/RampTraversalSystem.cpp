#include "RampTraversalSystem.hpp"

RampTraversalSystem::RampTraversalSystem(
    const std::vector<RampTraversalGeometry>& ramps)
    : m_stateMachine(ramps),
      m_collisionPolicy(ramps)
{
}

const RampTraversalGeometry* RampTraversalSystem::rampForMove(
    const CollisionBodyView& body,
    sf::Vector2f candidatePosition) const
{
    return m_stateMachine.rampForMove(body, candidatePosition);
}

int RampTraversalSystem::collisionLevelForPosition(
    sf::Vector2f entityPivot,
    const RampTraversalGeometry& ramp) const
{
    return m_collisionPolicy.collisionLevelForPosition(entityPivot, ramp);
}

int RampTraversalSystem::collisionLevelForBody(
    const CollisionBodyView& body) const
{
    return m_collisionPolicy.collisionLevelForBody(
        body,
        m_stateMachine.activeRampForBody(body));
}

const RampTraversalGeometry* RampTraversalSystem::activeRampForBody(
    const CollisionBodyView& body) const
{
    return m_stateMachine.activeRampForBody(body);
}

const RampTraversalGeometry* RampTraversalSystem::rampById(
    RampId id) const
{
    return m_stateMachine.rampById(id);
}

bool RampTraversalSystem::overlapsRamp(
    const CollisionBodyView& body,
    sf::Vector2f position) const
{
    return m_stateMachine.overlapsRamp(body, position);
}

bool RampTraversalSystem::overlapsRamp(
    const CollisionBodyView& body,
    sf::Vector2f position,
    RampId ramp) const
{
    return m_stateMachine.overlapsRamp(body, position, ramp);
}

bool RampTraversalSystem::allowsPosition(
    const CollisionBodyView& body,
    sf::Vector2f position,
    const RampTraversalGeometry& ramp) const
{
    return m_collisionPolicy.allowsPosition(body, position, ramp);
}

bool RampTraversalSystem::pushOutOfSides(
    const CollisionBodyView& body,
    const RampTraversalGeometry& ramp,
    sf::Vector2f& position) const
{
    return m_collisionPolicy.pushOutOfSides(body, ramp, position);
}

bool RampTraversalSystem::isInsideObstacleOverrideArea(
    const CollisionBodyView& body,
    sf::Vector2f position,
    const RampTraversalGeometry& ramp) const
{
    return m_collisionPolicy.isInsideObstacleOverrideArea(
        body,
        position,
        ramp);
}

bool RampTraversalSystem::hitsGroundBarrier(
    const CollisionBodyView& body,
    sf::Vector2f position) const
{
    return m_collisionPolicy.hitsGroundBarrier(body, position);
}

bool RampTraversalSystem::pushOutOfGroundBarriers(
    const CollisionBodyView& body,
    sf::Vector2f& position) const
{
    return m_collisionPolicy.pushOutOfGroundBarriers(body, position);
}

RampTransition RampTraversalSystem::transitionAfterAccepted(
    const CollisionBodyView& body,
    sf::Vector2f acceptedPosition) const
{
    return m_stateMachine.transitionAfterAccepted(body, acceptedPosition);
}
