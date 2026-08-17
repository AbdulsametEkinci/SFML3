#include "SceneEntity.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

SceneEntity::SceneEntity(const EntitySpawn& spawn)
    : m_identifier(spawn.identifier),
      m_movementPoints(spawn.movementPoints)
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
    if (!spawn.collisionCells.empty())
    {
        TileMaskCollider collider;
        collider.cells.reserve(spawn.collisionCells.size());
        for (const EntityCollisionCell& cell : spawn.collisionCells)
        {
            collider.cells.push_back(
                {cell.localPosition, cell.size});
        }
        setTileMaskCollider(std::move(collider));
    }
    else if (m_identifier == "Tree" || m_identifier == "Tree7")
    {
        setCollider({{64.0f, 40.0f}, {}});
    }
    else if (m_identifier == "Sheep")
    {
        setCollider({{48.0f, 32.0f}, {}});
    }
    else if (m_identifier == "AI_Unit")
    {
        setCollider({{48.0f, 32.0f}, {}});
    }
}

void SceneEntity::update(float)
{
}

bool SceneEntity::isMovingUnit() const
{
    return m_identifier == "AI_Unit" || m_identifier == "Sheep";
}

const std::string& SceneEntity::getIdentifier() const
{
    return m_identifier;
}

float SceneEntity::getMovementSpeed() const
{
    return m_routeSpeed;
}

sf::Vector2f SceneEntity::routeVelocity(float dt)
{
    constexpr float arrivalTolerance = 0.5f;
    if (dt <= 0.0f || m_movementPoints.empty())
    {
        return {};
    }

    for (std::size_t attempts = 0;
         attempts < m_movementPoints.size();
         ++attempts)
    {
        const sf::Vector2f delta =
            m_movementPoints[m_nextMovementPoint] - m_position;
        const float distance =
            std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (distance > arrivalTolerance)
        {
            const float requestedDistance =
                std::min(m_routeSpeed * dt, distance);
            return delta * (requestedDistance / distance / dt);
        }

        m_nextMovementPoint =
            (m_nextMovementPoint + 1) % m_movementPoints.size();
    }
    return {};
}
