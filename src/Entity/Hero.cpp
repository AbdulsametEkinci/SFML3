#include "Hero.hpp"

#include "EntityProfile.hpp"

Hero::Hero(const HeroSpawn& spawn)
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
    const EntityProfile& profile = entityProfile(EntityKind::Hero);
    if (profile.defaultCollider)
    {
        setCollider(*profile.defaultCollider);
    }
}

void Hero::update(float dt)
{
    updateAnimation(dt);
}

bool Hero::isMovingUnit() const
{
    return entityProfile(EntityKind::Hero).movingUnit;
}

float Hero::getMovementSpeed() const
{
    return m_speed;
}
