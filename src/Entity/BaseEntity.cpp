#include "BaseEntity.hpp"

#include <utility>

bool BaseEntity::isMovingUnit() const
{
    return false;
}

sf::Vector2f BaseEntity::getPosition() const
{
    return m_position;
}

void BaseEntity::setPosition(sf::Vector2f position)
{
    m_position = position;
}

int BaseEntity::getCurrentLevel() const
{
    return m_currentLevel;
}

void BaseEntity::setCurrentLevel(int level)
{
    m_currentLevel = level;
}

const std::optional<EllipseCollider>& BaseEntity::getCollider() const
{
    return m_collider;
}

const std::optional<TileMaskCollider>&
BaseEntity::getTileMaskCollider() const
{
    return m_tileMaskCollider;
}

const std::optional<std::string>& BaseEntity::getActiveRampId() const
{
    return m_activeRampId;
}

void BaseEntity::setActiveRampId(std::optional<std::string> rampId)
{
    m_activeRampId = std::move(rampId);
}

void BaseEntity::setCollider(EllipseCollider collider)
{
    m_collider = collider;
}

void BaseEntity::setTileMaskCollider(TileMaskCollider collider)
{
    m_tileMaskCollider = std::move(collider);
}
