#include "Hero.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <utility>

Hero::Hero(const HeroSpawn& spawn, std::shared_ptr<const sf::Texture> texture)
    : m_texture(std::move(texture)),
      m_textureRect(spawn.textureRect),
      m_scale(spawn.scale),
      m_spawnVisualSize(
          {
              static_cast<float>(spawn.textureRect.size.x) * spawn.scale.x,
              static_cast<float>(spawn.textureRect.size.y) * spawn.scale.y,
          }),
      m_collisionShape(spawn.collisionShape),
      m_collisionLocalRect(spawn.collisionLocalRect)
{
    m_position = spawn.position;
    currentLevel = spawn.currentLevel;
}

void Hero::update(float dt)
{
    const Animation::Clip& clip = activeMovementClip();
    if (!clip.isValid())
    {
        return;
    }

    m_animationPlayer.play(clip);
    m_animationPlayer.update(dt);
    applyAnimationFrame();
}

void Hero::draw(sf::RenderTarget& target) const
{
    if (!m_texture)
    {
        return;
    }

    sf::Sprite sprite(*m_texture, m_textureRect);
    sprite.setScale(m_scale);
    sprite.setPosition(drawPosition());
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

int Hero::getCurrentLevel() const
{
    return currentLevel;
}

void Hero::setCurrentLevel(int level)
{
    currentLevel = level;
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

void Hero::setAnimations(AnimationSet animations)
{
    m_animations = std::move(animations);

    if (m_animations.idle.isValid())
    {
        m_animationPlayer.play(m_animations.idle, true);
        applyAnimationFrame();
    }
}

const Animation::Clip& Hero::activeMovementClip() const
{
    const bool moving = m_velocity.x != 0.0f || m_velocity.y != 0.0f;
    if (moving && m_animations.run.isValid())
    {
        return m_animations.run;
    }

    return m_animations.idle;
}

void Hero::applyAnimationFrame()
{
    std::shared_ptr<const sf::Texture> texture = m_animationPlayer.currentTexture();
    if (!texture)
    {
        return;
    }

    m_texture = std::move(texture);
    m_textureRect = m_animationPlayer.currentFrameRect();
}

sf::Vector2f Hero::drawPosition() const
{
    const sf::Vector2f currentSize{
        static_cast<float>(m_textureRect.size.x) * m_scale.x,
        static_cast<float>(m_textureRect.size.y) * m_scale.y,
    };

    return {
        m_position.x - (currentSize.x - m_spawnVisualSize.x) * 0.5f,
        m_position.y - (currentSize.y - m_spawnVisualSize.y) * 0.5f,
    };
}
