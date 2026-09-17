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
    rebuildIndex();
}

bool CollisionWorld::canOccupy(
    const CollisionBodyView& body,
    sf::Vector2f position) const
{
    if (!body.collision || !body.collision->ellipse)
    {
        return true;
    }

    CollisionBodyView tempBody = body;
    tempBody.position = position;

    if (const RampTraversalGeometry* ramp =
            m_rampTraversal.rampForMove(body, position))
    {
        const int collisionLevel =
            m_rampTraversal.collisionLevelForPosition(position, *ramp);
        const bool insideRampOverrideArea =
            m_rampTraversal.isInsideObstacleOverrideArea(
                tempBody,
                position,
                *ramp);
        return m_rampTraversal.allowsPosition(tempBody, position, *ramp) &&
                m_terrainCollision.allowsAtLevel(
                    tempBody,
                    position,
                    collisionLevel,
                    ramp) &&
                !m_entityCollision.overlapsAtLevel(
                    tempBody,
                    position,
                    collisionLevel,
                    insideRampOverrideArea,
                    ramp);
    }
    else
    {
        // Not moving onto a ramp
        const int levelToUse = m_rampTraversal.collisionLevelForBody(tempBody);
        return m_terrainCollision.allowsAtLevel(
                    tempBody,
                    position,
                    levelToUse) &&
                !m_rampTraversal.hitsGroundBarrier(tempBody, position) &&
                !m_entityCollision.overlapsAtLevel(
                    tempBody,
                    position,
                    levelToUse);
    }
}

CollisionProjection CollisionWorld::projectPosition(
    const CollisionQuery& query) const
{
    const CollisionBodyView& body = query.body;
    CollisionProjection result{
        query.desiredPosition,
        {body.level, body.activeRampId, body.rampDirection},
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

bool CollisionWorld::allowsPosition(
    const CollisionBodyView& body,
    sf::Vector2f position) const
{
    return canOccupy(body, position);
}

bool CollisionWorld::allowsTerrainPosition(
    const CollisionBodyView& body,
    sf::Vector2f position,
    int level) const
{
    CollisionBodyView probe = body;
    probe.position = position;
    probe.level = level;
    return m_terrainCollision.allowsAtLevel(
        probe,
        position,
        level);
}

bool CollisionWorld::allowsNavigationTransition(
    const CollisionBodyView& body,
    sf::Vector2f position,
    int level) const
{
    CollisionBodyView probe = body;
    probe.level = level;
    probe.activeRampId.reset();
    probe.rampDirection.reset();
    if (m_rampTraversal.hitsGroundBarrier(probe, position))
    {
        return false;
    }
    return !m_rampTraversal.overlapsRamp(probe, position);
}

const std::vector<CollisionBodyView>& CollisionWorld::bodies() const
{
    return m_bodies;
}

int CollisionWorld::collisionLevel(EntityId entity) const
{
    const CollisionBodyView* body = findBody(entity);
    return body
               ? m_rampTraversal.collisionLevelForBody(*body)
               : -1;
}

const RampTraversalGeometry* CollisionWorld::rampById(RampId id) const
{
    return m_rampTraversal.rampById(id);
}

bool CollisionWorld::overlapsRamp(
    const CollisionBodyView& body,
    sf::Vector2f position,
    RampId ramp) const
{
    return m_rampTraversal.overlapsRamp(body, position, ramp);
}

void CollisionWorld::updateBody(const CollisionBodyView& body)
{
    const auto found = m_bodyIndex.find(body.id.value);
    if (found != m_bodyIndex.end())
    {
        m_bodies[found->second] = body;
    }
    else if (body.id)
    {
        m_bodyIndex[body.id.value] = m_bodies.size();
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
    rebuildIndex();
}

const CollisionBodyView* CollisionWorld::findBody(EntityId entity) const
{
    const auto found = m_bodyIndex.find(entity.value);
    if (found == m_bodyIndex.end())
    {
        return nullptr;
    }
    const std::size_t index = found->second;
    return index < m_bodies.size() ? &m_bodies[index] : nullptr;
}

void CollisionWorld::rebuildIndex()
{
    m_bodyIndex.clear();
    m_bodyIndex.reserve(m_bodies.size());
    for (std::size_t index = 0; index < m_bodies.size(); ++index)
    {
        m_bodyIndex[m_bodies[index].id.value] = index;
    }
}
