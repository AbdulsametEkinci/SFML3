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

LineSegment BaseEntity::getWorldLevelOffset() const
{
    const sf::FloatRect collision = getWorldCollisionRect();
    const float centerX = collision.position.x + collision.size.x * 0.5f;
    return {
        {centerX, collision.position.y},
        {centerX, collision.position.y + collision.size.y},
    };
}
