#include "BaseEntity.hpp"

sf::Vector2f BaseEntity::getPosition() const
{
    return m_position;
}

void BaseEntity::setPosition(sf::Vector2f position)
{
    m_position = position;
}

const EntitySpatialState& BaseEntity::getSpatialState() const
{
    return m_spatialState;
}

EntitySpatialState& BaseEntity::spatialState()
{
    return m_spatialState;
}

int BaseEntity::getCollisionLevel() const
{
    return m_spatialState.collisionLevel;
}

int BaseEntity::getRenderLevel() const
{
    return m_spatialState.renderLevel;
}

void BaseEntity::setCollisionLevel(int level)
{
    m_spatialState.collisionLevel = level;
}

void BaseEntity::setRenderLevel(int level)
{
    m_spatialState.renderLevel = level;
}
