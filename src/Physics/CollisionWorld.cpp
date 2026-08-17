#include "CollisionWorld.hpp"

CollisionWorld::CollisionWorld(
    const TerrainCollisionMap& terrain,
    const std::vector<RampGeometry>& ramps,
    const std::vector<const BaseEntity*>& entities)
    : m_rampTraversal(ramps),
      m_terrainCollision(terrain),
      m_entityCollision(entities, m_rampTraversal)
{
}

bool CollisionWorld::canOccupy(
    const BaseEntity& entity,
    sf::Vector2f position) const
{
    if (!entity.getCollider())
    {
        return true;
    }

    if (const RampGeometry* ramp =
            m_rampTraversal.rampForMove(entity, position))
    {
        const int collisionLevel =
            m_rampTraversal.collisionLevelForPosition(position, *ramp);
        const bool insideRampOverrideArea =
            m_rampTraversal.isInsideObstacleOverrideArea(
                entity,
                position,
                *ramp);
        return m_rampTraversal.allowsPosition(entity, position, *ramp) &&
               m_terrainCollision.allowsAtLevel(
                   entity,
                   position,
                   collisionLevel,
                   ramp) &&
               !m_entityCollision.overlapsAtLevel(
                   entity,
                   position,
                   collisionLevel,
                   insideRampOverrideArea,
                   ramp);
    }

    return m_terrainCollision.allowsAtLevel(
               entity,
               position,
               entity.getCurrentLevel()) &&
           !m_rampTraversal.hitsGroundBarrier(entity, position) &&
           !m_entityCollision.overlapsAtLevel(
               entity,
               position,
               entity.getCurrentLevel());
}

void CollisionWorld::positionAccepted(
    BaseEntity& entity,
    sf::Vector2f previousPosition) const
{
    m_rampTraversal.positionAccepted(entity, previousPosition);
}
