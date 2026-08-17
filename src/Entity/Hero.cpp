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

void Hero::update(float)
{
}

bool Hero::isMovingUnit() const
{
    return entityProfile(EntityKind::Hero).movingUnit;
}

void Hero::setVelocity(sf::Vector2f velocity)
{
    m_velocity = velocity;
}

sf::Vector2f Hero::getVelocity() const
{
    return m_velocity;
}

float Hero::getSpeed() const
{
    return m_speed;
}
