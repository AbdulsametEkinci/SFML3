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
    const sf::Vector2f start = entity.getPosition();
    const EntitySpatialState startSpatialState = entity.getSpatialState();
    if (m_traversalSystem.moveIfActive(entity, velocity, dt))
    {
        if (!canOccupyActiveTraversalCollision(entity, extraBlocker))
        {
            entity.setPosition(start);
        }
        return;
    }

    if (m_traversalSystem.tryEnter(entity, velocity, dt))
    {
        if (!canOccupyActiveTraversalCollision(entity, extraBlocker))
        {
            entity.setPosition(start);
            m_traversalSystem.cancel(entity);
            entity.setCurrentLevel(startSpatialState.collisionLevel);
            entity.setRenderLevel(startSpatialState.renderLevel);
            entity.spatialState().mode = startSpatialState.mode;
            entity.spatialState().activeRampId = startSpatialState.activeRampId;
            entity.spatialState().transitionPhase = startSpatialState.transitionPhase;
        }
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

bool EntityMovementResolver::canOccupyActiveTraversalCollision(
    const BaseEntity& entity,
    const BaseEntity* extraBlocker) const
{
    const RampSurface* activeRamp = m_traversalSystem.activeRampSurface(entity);
    if (!activeRamp)
    {
        return true;
    }

    std::vector<GridPos> ignoredCells = activeRamp->rampCells;
    ignoredCells.insert(ignoredCells.end(), activeRamp->lowerPortalCells.begin(), activeRamp->lowerPortalCells.end());
    ignoredCells.insert(ignoredCells.end(), activeRamp->upperPortalCells.begin(), activeRamp->upperPortalCells.end());

    const CollisionMask* lowerMask = TerrainAlgorithms::findCollisionMask(m_map, activeRamp->lowerLevel);
    const CollisionMask* upperMask = TerrainAlgorithms::findCollisionMask(m_map, activeRamp->upperLevel);
    if (lowerMask &&
        GridCollision::areaHitsBlockedCells(
            entity.getWorldCollisionRect(),
            entity.getCollisionShape(),
            *lowerMask,
            m_map.gridSize,
            ignoredCells,
            upperMask))
    {
        return false;
    }

    if (upperMask &&
        GridCollision::areaHitsBlockedCells(
            entity.getWorldCollisionRect(),
            entity.getCollisionShape(),
            *upperMask,
            m_map.gridSize,
            ignoredCells,
            lowerMask))
    {
        return false;
    }

    return !GridCollision::overlapsSceneEntity(entity, m_sceneEntities, extraBlocker);
}

bool EntityMovementResolver::hitsTraversalGroundBarrier(const BaseEntity& entity) const
{
    return m_traversalSystem.hitsGroundBarrier(entity);
}
