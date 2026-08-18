#include "CollisionWorld.hpp"

namespace
{
constexpr int maximumProjectionIterations = 4;
}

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

CollisionProjection CollisionWorld::projectPosition(
    const BaseEntity& entity,
    sf::Vector2f desiredPosition) const
{
    CollisionProjection result{desiredPosition, false, true};
    if (!entity.getCollider())
    {
        return result;
    }

    for (int iteration = 0;
         iteration < maximumProjectionIterations;
         ++iteration)
    {
        bool corrected = false;
        if (const RampGeometry* ramp =
                m_rampTraversal.rampForMove(entity, result.position))
        {
            corrected |= m_rampTraversal.pushOutOfSides(
                entity,
                *ramp,
                result.position);
            const int collisionLevel =
                m_rampTraversal.collisionLevelForPosition(
                    result.position,
                    *ramp);
            const bool insideRampOverrideArea =
                m_rampTraversal.isInsideObstacleOverrideArea(
                    entity,
                    result.position,
                    *ramp);
            corrected |= m_terrainCollision.pushOutAtLevel(
                entity,
                collisionLevel,
                ramp,
                result.position);
            corrected |= m_entityCollision.pushOutAtLevel(
                entity,
                collisionLevel,
                insideRampOverrideArea,
                ramp,
                result.position);
        }
        else
        {
            corrected |= m_terrainCollision.pushOutAtLevel(
                entity,
                entity.getCurrentLevel(),
                nullptr,
                result.position);
            corrected |= m_rampTraversal.pushOutOfGroundBarriers(
                entity,
                result.position);
            corrected |= m_entityCollision.pushOutAtLevel(
                entity,
                entity.getCurrentLevel(),
                false,
                nullptr,
                result.position);
        }

        result.corrected = result.corrected || corrected;
        if (!corrected)
        {
            break;
        }
    }

    result.valid = canOccupy(entity, result.position);
    return result;
}

int CollisionWorld::collisionLevelForEntity(
    const BaseEntity& entity) const
{
    return m_rampTraversal.collisionLevelForEntity(entity);
}

void CollisionWorld::positionAccepted(
    BaseEntity& entity,
    sf::Vector2f previousPosition) const
{
    m_rampTraversal.positionAccepted(entity, previousPosition);
}
