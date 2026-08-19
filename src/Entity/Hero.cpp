#include "Hero.hpp"

#include "../Prefab/EntityPrefabCatalog.hpp"

#include <utility>

Hero::Hero(const HeroSpawn& spawn)
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
    const Prefabs::EntityPrefab& prefab =
        Prefabs::entityPrefab(EntityKind::Hero);
    if (prefab.physics.defaultCollider)
    {
        setCollider(*prefab.physics.defaultCollider);
    }
    if (prefab.health)
    {
        setHealth(HealthComponent{prefab.health->maximum});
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

void Hero::update(float dt)
{
    updateAnimation(dt);
}

EntityKind Hero::getKind() const
{
    return EntityKind::Hero;
}

bool Hero::isMovingUnit() const
{
    return getMovementSpeed() > 0.0f;
}

float Hero::getMovementSpeed() const
{
    const std::optional<MovementComponentDefinition>& movement =
        Prefabs::entityPrefab(EntityKind::Hero).movement;
    return movement ? movement->speed : 0.0f;
}

bool Hero::tryStartAttack(
    std::optional<sf::Vector2f> inputDirection)
{
    const std::optional<AttackProfile>& attack =
        Prefabs::entityPrefab(EntityKind::Hero).attack;
    return attack && startAttackAnimation(
                         attack->duration,
                         inputDirection);
}
