#include "StaticEntity.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <utility>

namespace
{
sf::FloatRect scaledRect(const sf::FloatRect& rect, sf::Vector2f scale)
{
    return {
        {rect.position.x * scale.x, rect.position.y * scale.y},
        {rect.size.x * scale.x, rect.size.y * scale.y},
    };
}
}

StaticEntity::StaticEntity(const EntitySpawn& spawn, std::shared_ptr<const sf::Texture> texture)
    : m_identifier(spawn.identifier),
      m_currentLevel(spawn.currentLevel),
      m_texture(std::move(texture)),
      m_textureRect(spawn.textureRect),
      m_scale(spawn.scale),
      m_standingLocalOffset(spawn.standingPoint - spawn.position),
      m_collisionShape(spawn.collisionShape),
      m_collisionLocalRect(scaledRect(spawn.collisionLocalRect, spawn.scale))
{
    m_position = spawn.position;
}

void StaticEntity::update(float)
{
}

void StaticEntity::draw(sf::RenderTarget& target) const
{
    if (!m_texture)
    {
        return;
    }

    sf::Sprite sprite(*m_texture, m_textureRect);
    sprite.setScale(m_scale);
    sprite.setPosition(m_position);
    target.draw(sprite);
}

sf::FloatRect StaticEntity::getWorldCollisionRect() const
{
    return {
        {m_position.x + m_collisionLocalRect.position.x, m_position.y + m_collisionLocalRect.position.y},
        m_collisionLocalRect.size,
    };
}

CollisionShape StaticEntity::getCollisionShape() const
{
    return m_collisionShape;
}

float StaticEntity::getSortY() const
{
    return m_position.y + m_standingLocalOffset.y;
}

int StaticEntity::getCurrentLevel() const
{
    return m_currentLevel;
}

const std::string& StaticEntity::getIdentifier() const
{
    return m_identifier;
}
