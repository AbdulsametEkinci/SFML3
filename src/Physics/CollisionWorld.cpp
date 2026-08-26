#include "CollisionWorld.hpp"

#include <algorithm>
#include <utility>

namespace
{
constexpr int maximumProjectionIterations = 4;
}

CollisionWorld::CollisionWorld(
    const TerrainCollisionMap& terrain,
    const std::vector<RampTraversalGeometry>& ramps,
    std::vector<CollisionBodyView> bodies)
    : m_bodies(std::move(bodies)),
      m_rampTraversal(ramps),
      m_terrainCollision(terrain),
      m_entityCollision(m_bodies, m_rampTraversal)
{
}

bool CollisionWorld::canOccupy(
    const CollisionBodyView& body,
    sf::Vector2f position) const
{
    if (!body.collision || !body.collision->ellipse)
    {
        return true;
    }

    if (const RampTraversalGeometry* ramp =
            m_rampTraversal.rampForMove(body, position))
    {
        const int collisionLevel =
            m_rampTraversal.collisionLevelForPosition(position, *ramp);
        const bool insideRampOverrideArea =
            m_rampTraversal.isInsideObstacleOverrideArea(
                body,
                position,
                *ramp);
        return m_rampTraversal.allowsPosition(body, position, *ramp) &&
               m_terrainCollision.allowsAtLevel(
                   body,
                   position,
                   collisionLevel,
                   ramp) &&
               !m_entityCollision.overlapsAtLevel(
                   body,
                   position,
                   collisionLevel,
                   insideRampOverrideArea,
                   ramp);
    }

    return m_terrainCollision.allowsAtLevel(
               body,
               position,
               body.level) &&
           !m_rampTraversal.hitsGroundBarrier(body, position) &&
           !m_entityCollision.overlapsAtLevel(
               body,
               position,
               body.level);
}

CollisionProjection CollisionWorld::projectPosition(
    const CollisionQuery& query) const
{
    const CollisionBodyView& body = query.body;
    CollisionProjection result{
        query.desiredPosition,
        {body.level, body.activeRampId},
        false,
        true,
    };
    if (!body.collision || !body.collision->ellipse)
    {
        return result;
    }

    for (int iteration = 0;
         iteration < maximumProjectionIterations;
         ++iteration)
    {
        bool corrected = false;
        if (const RampTraversalGeometry* ramp =
                m_rampTraversal.rampForMove(body, result.position))
        {
            corrected |= m_rampTraversal.pushOutOfSides(
                body,
                *ramp,
                result.position);
            const int collisionLevel =
                m_rampTraversal.collisionLevelForPosition(
                    result.position,
                    *ramp);
            const bool insideRampOverrideArea =
                m_rampTraversal.isInsideObstacleOverrideArea(
                    body,
                    result.position,
                    *ramp);
            corrected |= m_terrainCollision.pushOutAtLevel(
                body,
                collisionLevel,
                ramp,
                result.position);
            corrected |= m_entityCollision.pushOutAtLevel(
                body,
                collisionLevel,
                insideRampOverrideArea,
                ramp,
                result.position);
        }
        else
        {
            corrected |= m_terrainCollision.pushOutAtLevel(
                body,
                body.level,
                nullptr,
                result.position);
            corrected |= m_rampTraversal.pushOutOfGroundBarriers(
                body,
                result.position);
            corrected |= m_entityCollision.pushOutAtLevel(
                body,
                body.level,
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

    result.valid = canOccupy(body, result.position);
    if (result.valid)
    {
        result.ramp = m_rampTraversal.transitionAfterAccepted(
            body,
            result.position);
    }
    return result;
}

int CollisionWorld::collisionLevel(EntityId entity) const
{
    const CollisionBodyView* body = findBody(entity);
    return body
               ? m_rampTraversal.collisionLevelForBody(*body)
               : -1;
}

void CollisionWorld::updateBody(const CollisionBodyView& body)
{
    const auto found = std::find_if(
        m_bodies.begin(),
        m_bodies.end(),
        [body](const CollisionBodyView& candidate)
        {
            return candidate.id == body.id;
        });
    if (found != m_bodies.end())
    {
        *found = body;
    }
    else if (body.id)
    {
        m_bodies.push_back(body);
    }
}

void CollisionWorld::removeBody(EntityId entity)
{
    m_bodies.erase(
        std::remove_if(
            m_bodies.begin(),
            m_bodies.end(),
            [entity](const CollisionBodyView& body)
            {
                return body.id == entity;
            }),
        m_bodies.end());
}

const CollisionBodyView* CollisionWorld::findBody(EntityId entity) const
{
    const auto found = std::find_if(
        m_bodies.begin(),
        m_bodies.end(),
        [entity](const CollisionBodyView& body)
        {
            return body.id == entity;
        });
    return found != m_bodies.end() ? &*found : nullptr;
}
