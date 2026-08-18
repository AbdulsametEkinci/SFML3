#include "Hero.hpp"

#include "EntityProfile.hpp"

#include <utility>

Hero::Hero(const HeroSpawn& spawn)
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
    const EntityProfile& profile = entityProfile(EntityKind::Hero);
    if (profile.defaultCollider)
    {
        setCollider(*profile.defaultCollider);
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
    return entityProfile(EntityKind::Hero).movingUnit;
}

float Hero::getMovementSpeed() const
{
    return m_speed;
}

bool Hero::tryStartAttack(
    std::optional<sf::Vector2f> inputDirection)
{
    const std::optional<AttackProfile>& attack =
        entityProfile(EntityKind::Hero).attack;
    return attack && startAttackAnimation(
                         attack->duration,
                         inputDirection);
}
