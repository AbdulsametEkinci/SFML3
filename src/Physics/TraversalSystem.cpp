#include "TraversalSystem.hpp"

#include "../Map/TraversalGeometry.hpp"

#include <cmath>
#include <optional>

namespace
{
sf::Vector2f collisionCenter(const BaseEntity& entity)
{
    const sf::FloatRect collision = entity.getWorldCollisionRect();
    return {
        collision.position.x + collision.size.x * 0.5f,
        collision.position.y + collision.size.y * 0.5f,
    };
}

sf::FloatRect translatedCollision(const BaseEntity& entity, sf::Vector2f displacement)
{
    sf::FloatRect collision = entity.getWorldCollisionRect();
    collision.position += displacement;
    return collision;
}

bool rectsOverlap(const sf::FloatRect& lhs, const sf::FloatRect& rhs)
{
    return lhs.position.x < rhs.position.x + rhs.size.x && lhs.position.x + lhs.size.x > rhs.position.x &&
           lhs.position.y < rhs.position.y + rhs.size.y && lhs.position.y + lhs.size.y > rhs.position.y;
}

float signedDepthTowardInterior(
    const LineSegment& boundary,
    sf::Vector2f interiorReference,
    sf::Vector2f point)
{
    const float referenceSide = TraversalGeometry::sideOf(boundary, interiorReference);
    const float direction = referenceSide >= 0.0f ? 1.0f : -1.0f;
    return TraversalGeometry::sideOf(boundary, point) * direction;
}

bool movesTowardInterior(
    const LineSegment& boundary,
    sf::Vector2f interiorReference,
    sf::Vector2f currentPoint,
    sf::Vector2f candidatePoint)
{
    constexpr float movementEpsilon = 0.001f;
    return signedDepthTowardInterior(boundary, interiorReference, candidatePoint) >
           signedDepthTowardInterior(boundary, interiorReference, currentPoint) + movementEpsilon;
}

bool pointIsBelowOffset(const TraversalSurface& surface, sf::Vector2f point)
{
    constexpr float tolerance = 0.001f;
    return TraversalGeometry::sideOf(surface.offset, point) >= -tolerance;
}

bool pointIsAboveOffset(const TraversalSurface& surface, sf::Vector2f point)
{
    constexpr float tolerance = 0.001f;
    return TraversalGeometry::sideOf(surface.offset, point) < -tolerance;
}

bool outsideThrough(const LineSegment& boundary, sf::Vector2f interiorReference, sf::Vector2f point)
{
    constexpr float tolerance = 0.5f;
    return signedDepthTowardInterior(boundary, interiorReference, point) < -tolerance;
}

bool collisionHitsSideWall(
    const sf::FloatRect& collision,
    CollisionShape shape,
    const TraversalSurface& surface)
{
    return TraversalGeometry::overlaps(collision, shape, surface.sideA) ||
           TraversalGeometry::overlaps(collision, shape, surface.sideB);
}
}

void TraversalSystem::clear()
{
    m_surfaces.clear();
    m_active.clear();
}

void TraversalSystem::registerSurface(SceneEntity& entity)
{
    if (entity.hasTraversalSurface())
    {
        m_surfaces.push_back(&entity);
    }
}

void TraversalSystem::cancel(BaseEntity& entity)
{
    m_active.erase(&entity);
}

bool TraversalSystem::moveIfActive(BaseEntity& entity, sf::Vector2f velocity, float dt)
{
    const auto active = m_active.find(&entity);
    if (active == m_active.end())
    {
        return false;
    }

    if (active->second.anchor)
    {
        if (const std::optional<TraversalSurface> surface = active->second.anchor->getWorldTraversalSurface())
        {
            moveOnSurface(entity, velocity, dt, *surface);
            updateExit(entity, active->second);
            return true;
        }
    }

    m_active.erase(active);
    return false;
}

bool TraversalSystem::tryEnter(BaseEntity& entity, sf::Vector2f velocity, float dt)
{
    const SceneEntity* entry = findEntry(entity, velocity, dt);
    if (!entry)
    {
        return false;
    }

    ActiveTraversal& traversal = m_active[&entity];
    traversal.anchor = entry;
    traversal.entryLevel = entity.getCurrentLevel();

    entity.setCurrentLevel(entry->getCurrentLevel());
    if (const std::optional<TraversalSurface> surface = entry->getWorldTraversalSurface())
    {
        moveOnSurface(entity, velocity, dt, *surface);
        updateExit(entity, traversal);
    }

    return true;
}

bool TraversalSystem::hitsGroundBarrier(const BaseEntity& entity) const
{
    for (const SceneEntity* surfaceEntity : m_surfaces)
    {
        if (!surfaceEntity || entity.getCurrentLevel() != surfaceEntity->getCurrentLevel())
        {
            continue;
        }

        const std::optional<TraversalSurface> surface = surfaceEntity->getWorldTraversalSurface();
        if (!surface || !rectsOverlap(entity.getWorldCollisionRect(), surface->bounds))
        {
            continue;
        }

        if (TraversalGeometry::overlaps(entity.getWorldCollisionRect(), entity.getCollisionShape(), surface->offset) ||
            TraversalGeometry::overlaps(entity.getWorldCollisionRect(), entity.getCollisionShape(), surface->ground))
        {
            return true;
        }
    }

    return false;
}

const BaseEntity* TraversalSystem::renderAfterAnchor(const BaseEntity& actor) const
{
    const auto active = m_active.find(&actor);
    if (active == m_active.end() || !active->second.anchor)
    {
        return nullptr;
    }

    return active->second.anchor;
}

const SceneEntity* TraversalSystem::findEntry(
    const BaseEntity& entity,
    sf::Vector2f velocity,
    float dt) const
{
    if (velocity.x == 0.0f && velocity.y == 0.0f)
    {
        return nullptr;
    }

    const sf::Vector2f currentCenter = collisionCenter(entity);
    const sf::Vector2f displacement{velocity.x * dt, velocity.y * dt};
    const sf::FloatRect candidateCollision = translatedCollision(entity, displacement);
    const sf::Vector2f candidateCenter{
        candidateCollision.position.x + candidateCollision.size.x * 0.5f,
        candidateCollision.position.y + candidateCollision.size.y * 0.5f,
    };

    for (const SceneEntity* surfaceEntity : m_surfaces)
    {
        if (!surfaceEntity)
        {
            continue;
        }

        const std::optional<TraversalSurface> surface = surfaceEntity->getWorldTraversalSurface();
        if (!surface || !rectsOverlap(candidateCollision, surface->bounds))
        {
            continue;
        }

        if (!TraversalGeometry::overlaps(candidateCollision, entity.getCollisionShape(), *surface))
        {
            continue;
        }

        const int lowerLevel = surfaceEntity->getCurrentLevel();
        if (entity.getCurrentLevel() == lowerLevel)
        {
            if (!pointIsBelowOffset(*surface, candidateCenter))
            {
                continue;
            }

            const bool touchesEntrance =
                TraversalGeometry::overlaps(candidateCollision, entity.getCollisionShape(), surface->entrance);
            const bool crossesEntrance =
                outsideThrough(surface->entrance, TraversalGeometry::midpoint(surface->exit), currentCenter) &&
                !outsideThrough(surface->entrance, TraversalGeometry::midpoint(surface->exit), candidateCenter);
            if ((touchesEntrance || crossesEntrance) &&
                movesTowardInterior(surface->entrance, TraversalGeometry::midpoint(surface->exit), currentCenter, candidateCenter))
            {
                return surfaceEntity;
            }
        }
        else if (entity.getCurrentLevel() == lowerLevel + 1)
        {
            if (!pointIsAboveOffset(*surface, candidateCenter))
            {
                continue;
            }

            const bool touchesExit =
                TraversalGeometry::overlaps(candidateCollision, entity.getCollisionShape(), surface->exit);
            const bool crossesExit =
                outsideThrough(surface->exit, TraversalGeometry::midpoint(surface->entrance), currentCenter) &&
                !outsideThrough(surface->exit, TraversalGeometry::midpoint(surface->entrance), candidateCenter);
            if ((touchesExit || crossesExit) &&
                movesTowardInterior(surface->exit, TraversalGeometry::midpoint(surface->entrance), currentCenter, candidateCenter))
            {
                return surfaceEntity;
            }
        }
    }

    return nullptr;
}

void TraversalSystem::moveOnSurface(
    BaseEntity& entity,
    sf::Vector2f velocity,
    float dt,
    const TraversalSurface& surface) const
{
    const auto canOccupyTraversal = [&entity, &surface]()
    {
        return !collisionHitsSideWall(entity.getWorldCollisionRect(), entity.getCollisionShape(), surface);
    };

    const sf::Vector2f start = entity.getPosition();

    entity.setPosition({start.x + velocity.x * dt, start.y});
    if (!canOccupyTraversal())
    {
        entity.setPosition(start);
    }

    const sf::Vector2f afterX = entity.getPosition();
    entity.setPosition({afterX.x, afterX.y + velocity.y * dt});
    if (!canOccupyTraversal())
    {
        entity.setPosition(afterX);
    }
}

void TraversalSystem::updateExit(BaseEntity& entity, ActiveTraversal& traversal)
{
    if (!traversal.anchor)
    {
        m_active.erase(&entity);
        return;
    }

    const std::optional<TraversalSurface> surface = traversal.anchor->getWorldTraversalSurface();
    if (!surface)
    {
        m_active.erase(&entity);
        return;
    }

    const int lowerLevel = traversal.anchor->getCurrentLevel();
    const sf::Vector2f center = collisionCenter(entity);
    const bool overlapsSurface =
        TraversalGeometry::overlaps(entity.getWorldCollisionRect(), entity.getCollisionShape(), *surface);
    entity.setCurrentLevel(lowerLevel);

    if (overlapsSurface)
    {
        return;
    }

    const int upperLevel = lowerLevel + 1;
    if (outsideThrough(surface->exit, TraversalGeometry::midpoint(surface->entrance), center))
    {
        entity.setCurrentLevel(upperLevel);
        m_active.erase(&entity);
        return;
    }

    if (outsideThrough(surface->entrance, TraversalGeometry::midpoint(surface->exit), center))
    {
        entity.setCurrentLevel(lowerLevel);
        m_active.erase(&entity);
        return;
    }

    entity.setCurrentLevel(traversal.entryLevel);
    m_active.erase(&entity);
}
