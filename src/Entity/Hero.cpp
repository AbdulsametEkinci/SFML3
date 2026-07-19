#include "Hero.hpp"

#include <SFML/Graphics/Sprite.hpp>

Hero::Hero(const HeroSpawn& spawn, const sf::Texture* texture)
    : m_texture(texture),
      m_textureRect(spawn.textureRect),
      m_scale(spawn.scale),
      m_collisionShape(spawn.collisionShape),
      m_collisionLocalRect(spawn.collisionLocalRect)
{
    m_position = spawn.position;
    currentLevel = spawn.currentLevel;
}

void Hero::update(float)
{
}

void Hero::draw(sf::RenderTarget& target) const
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

sf::FloatRect Hero::getWorldCollisionRect() const
{
    return {
        {m_position.x + m_collisionLocalRect.position.x, m_position.y + m_collisionLocalRect.position.y},
        m_collisionLocalRect.size,
    };
}

CollisionShape Hero::getCollisionShape() const
{
    return m_collisionShape;
}

float Hero::getSortY() const
{
    const sf::FloatRect rect = getWorldCollisionRect();
    return rect.position.y + rect.size.y * 0.5f;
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
