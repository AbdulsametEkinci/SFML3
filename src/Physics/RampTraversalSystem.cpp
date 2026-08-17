#include "RampTraversalSystem.hpp"

RampTraversalSystem::RampTraversalSystem(
    const std::vector<RampGeometry>& ramps)
    : m_stateMachine(ramps),
      m_collisionPolicy(ramps)
{
}

const RampGeometry* RampTraversalSystem::rampForMove(
    const BaseEntity& entity,
    sf::Vector2f candidatePosition) const
{
    return m_stateMachine.rampForMove(entity, candidatePosition);
}

int RampTraversalSystem::collisionLevelForPosition(
    sf::Vector2f entityPivot,
    const RampGeometry& ramp) const
{
    return m_collisionPolicy.collisionLevelForPosition(entityPivot, ramp);
}

int RampTraversalSystem::collisionLevelForEntity(
    const BaseEntity& entity) const
{
    return m_collisionPolicy.collisionLevelForEntity(
        entity,
        m_stateMachine.activeRampForEntity(entity));
}

const RampGeometry* RampTraversalSystem::activeRampForEntity(
    const BaseEntity& entity) const
{
    return m_stateMachine.activeRampForEntity(entity);
}

bool RampTraversalSystem::allowsPosition(
    const BaseEntity& entity,
    sf::Vector2f position,
    const RampGeometry& ramp) const
{
    return m_collisionPolicy.allowsPosition(entity, position, ramp);
}

bool RampTraversalSystem::pushOutOfSides(
    const BaseEntity& entity,
    const RampGeometry& ramp,
    sf::Vector2f& position) const
{
    return m_collisionPolicy.pushOutOfSides(entity, ramp, position);
}

bool RampTraversalSystem::isInsideObstacleOverrideArea(
    const BaseEntity& entity,
    sf::Vector2f position,
    const RampGeometry& ramp) const
{
    return m_collisionPolicy.isInsideObstacleOverrideArea(
        entity,
        position,
        ramp);
}

bool RampTraversalSystem::hitsGroundBarrier(
    const BaseEntity& entity,
    sf::Vector2f position) const
{
    return m_collisionPolicy.hitsGroundBarrier(entity, position);
}

bool RampTraversalSystem::pushOutOfGroundBarriers(
    const BaseEntity& entity,
    sf::Vector2f& position) const
{
    return m_collisionPolicy.pushOutOfGroundBarriers(entity, position);
}

void RampTraversalSystem::positionAccepted(
    BaseEntity& entity,
    sf::Vector2f previousPosition) const
{
    m_stateMachine.positionAccepted(entity, previousPosition);
}
