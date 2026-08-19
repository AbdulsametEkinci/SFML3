#include "SceneEntity.hpp"

#include "../Prefab/EntityPrefabCatalog.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

SceneEntity::SceneEntity(const EntitySpawn& spawn)
    : m_kind(spawn.kind),
      m_movementPoints(spawn.movementPoints)
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
    const Prefabs::EntityPrefab& prefab =
        Prefabs::entityPrefab(m_kind);
    if (!spawn.collisionCells.empty())
    {
        TileMaskCollider collider;
        collider.cells.reserve(spawn.collisionCells.size());
        for (const EntityAreaCell& cell : spawn.collisionCells)
        {
            collider.cells.push_back(
                {cell.localPosition, cell.size});
        }
        setTileMaskCollider(std::move(collider));
    }
    else if (prefab.physics.defaultCollider)
    {
        setCollider(*prefab.physics.defaultCollider);
    }
    if (prefab.health)
    {
        setHealth(HealthComponent{prefab.health->maximum});
    }
    if (prefab.building)
    {
        setBuilding(BuildingComponent{*prefab.building});
    }
    if (!spawn.interactionCells.empty())
    {
        InteractionArea area;
        area.cells.reserve(spawn.interactionCells.size());
        for (const EntityAreaCell& cell : spawn.interactionCells)
        {
            area.cells.push_back({cell.localPosition, cell.size});
        }
        setInteractionArea(std::move(area));
    }
}

void SceneEntity::update(float dt)
{
    updateAnimation(dt);
}

bool SceneEntity::isMovingUnit() const
{
    return getMovementSpeed() > 0.0f;
}

EntityKind SceneEntity::getKind() const
{
    return m_kind;
}

float SceneEntity::getMovementSpeed() const
{
    const std::optional<MovementComponentDefinition>& movement =
        Prefabs::entityPrefab(m_kind).movement;
    return movement ? movement->speed : 0.0f;
}

bool SceneEntity::tryStartAttack(
    std::optional<sf::Vector2f> inputDirection)
{
    const std::optional<AttackProfile>& attack =
        Prefabs::entityPrefab(m_kind).attack;
    return attack && startAttackAnimation(
                         attack->duration,
                         inputDirection);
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
                std::min(getMovementSpeed() * dt, distance);
            return delta * (requestedDistance / distance / dt);
        }

        m_nextMovementPoint =
            (m_nextMovementPoint + 1) % m_movementPoints.size();
    }
    return {};
}
