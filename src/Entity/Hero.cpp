#include "Hero.hpp"

Hero::Hero(const HeroSpawn& spawn)
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
    setCollider({{48.0f, 32.0f}, {}});
}

void Hero::update(float)
{
}

bool Hero::isMovingUnit() const
{
    return true;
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
