#include "Hero.hpp"

#include <utility>

Hero::Hero(const HeroSpawn& spawn, std::shared_ptr<const sf::Texture> texture)
    : m_renderer(std::move(texture), spawn.textureRect, spawn.scale),
      m_collision(spawn.collisionShape, spawn.collisionLocalRect, {1.0f, 1.0f})
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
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
    m_renderer.draw(target, m_position);
}

sf::FloatRect Hero::getWorldVisualRect() const
{
    return m_renderer.worldBounds(m_position);
}

sf::FloatRect Hero::getWorldCollisionRect() const
{
    return m_collision.worldRect(m_position);
}

CollisionShape Hero::getCollisionShape() const
{
    return m_collision.shape();
}

float Hero::getSortY() const
{
    const sf::FloatRect rect = getWorldCollisionRect();
    return rect.position.y + rect.size.y * 0.5f;
}

int Hero::getCurrentLevel() const
{
    return getCollisionLevel();
}

void Hero::setCurrentLevel(int level)
{
    setCollisionLevel(level);
    setRenderLevel(level);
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

    m_renderer.setFrame(std::move(texture), m_animationPlayer.currentFrameRect());
}
