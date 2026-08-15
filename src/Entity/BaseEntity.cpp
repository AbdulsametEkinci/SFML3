#include "BaseEntity.hpp"

sf::Vector2f BaseEntity::getPosition() const
{
    return m_position;
}

void BaseEntity::setPosition(sf::Vector2f position)
{
    m_position = position;
}

int BaseEntity::getCollisionLevel() const
{
    return m_collisionLevel;
}

void BaseEntity::setCollisionLevel(int level)
{
    m_collisionLevel = level;
}
