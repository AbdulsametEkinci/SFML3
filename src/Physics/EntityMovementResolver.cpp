#include "EntityMovementResolver.hpp"

#include "../Map/TerrainAlgorithms.hpp"
#include "GridCollision.hpp"

EntityMovementResolver::EntityMovementResolver(
    const MapRuntime& map,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    TraversalSystem& traversalSystem)
    : m_map(map), m_sceneEntities(sceneEntities), m_traversalSystem(traversalSystem)
{
}

void EntityMovementResolver::moveDynamicEntity(
    BaseEntity& entity,
    sf::Vector2f velocity,
    float dt,
    const BaseEntity* extraBlocker) const
{
    if (m_traversalSystem.moveIfActive(entity, velocity, dt))
    {
        return;
    }

    if (m_traversalSystem.tryEnter(entity, velocity, dt))
    {
        return;
    }

    if (const CollisionMask* mask = TerrainAlgorithms::findCollisionMask(m_map, entity.getCurrentLevel()))
    {
        moveEntityWithMapCollision(entity, velocity, dt, *mask, extraBlocker);
    }
}

void EntityMovementResolver::moveEntityWithMapCollision(
    BaseEntity& entity,
    sf::Vector2f velocity,
    float dt,
    const CollisionMask& mask,
    const BaseEntity* extraBlocker) const
{
    const sf::Vector2f start = entity.getPosition();

    entity.setPosition({start.x + velocity.x * dt, start.y});
    if (!canOccupyMapCollision(entity, mask, extraBlocker))
    {
        entity.setPosition(start);
    }

    const sf::Vector2f afterX = entity.getPosition();
    entity.setPosition({afterX.x, afterX.y + velocity.y * dt});
    if (!canOccupyMapCollision(entity, mask, extraBlocker))
    {
        entity.setPosition(afterX);
    }
}

bool EntityMovementResolver::canOccupyMapCollision(
    const BaseEntity& entity,
    const CollisionMask& mask,
    const BaseEntity* extraBlocker) const
{
    return GridCollision::canOccupyWorldArea(entity, mask, m_map.gridSize, m_sceneEntities, extraBlocker) &&
           !hitsTraversalGroundBarrier(entity);
}

bool EntityMovementResolver::hitsTraversalGroundBarrier(const BaseEntity& entity) const
{
    return m_traversalSystem.hitsGroundBarrier(entity);
}
