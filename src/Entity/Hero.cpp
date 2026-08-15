#include "Hero.hpp"

Hero::Hero(const HeroSpawn& spawn)
    : m_collision(spawn.collisionShape, spawn.collisionLocalRect, {1.0f, 1.0f})
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
}

void Hero::update(float)
{
}

sf::FloatRect Hero::getWorldCollisionRect() const
{
    return m_collision.worldRect(m_position);
}

CollisionShape Hero::getCollisionShape() const
{
    return m_collision.shape();
}

int Hero::getCurrentLevel() const
{
    return getCollisionLevel();
}

void Hero::setCurrentLevel(int level)
{
    setCollisionLevel(level);
}

bool Hero::blocksMovement() const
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
