#include "SceneEntity.hpp"

#include <utility>

SceneEntity::SceneEntity(const EntitySpawn& spawn, std::shared_ptr<const sf::Texture> texture)
    : m_identifier(spawn.identifier),
      m_currentLevel(spawn.currentLevel),
      m_renderer(std::move(texture), spawn.textureRect, spawn.scale),
      m_collision(spawn.collisionShape, spawn.collisionLocalRect, spawn.scale),
      m_standingLocalOffset(spawn.standingPoint - spawn.position)
{
    m_position = spawn.position;
}

void SceneEntity::update(float dt)
{
    if (!m_hasAnimations)
    {
        return;
    }

    const Animation::Clip& clip = activeMovementClip();
    if (!clip.isValid())
    {
        return;
    }

    m_animationPlayer.play(clip);
    m_animationPlayer.update(dt);
    applyAnimationFrame();
}

void SceneEntity::draw(sf::RenderTarget& target) const
{
    m_renderer.draw(target, m_position);
}

sf::FloatRect SceneEntity::getWorldCollisionRect() const
{
    return m_collision.worldRect(m_position);
}

CollisionShape SceneEntity::getCollisionShape() const
{
    return m_collision.shape();
}

float SceneEntity::getSortY() const
{
    return m_position.y + m_standingLocalOffset.y;
}

int SceneEntity::getCurrentLevel() const
{
    return m_currentLevel;
}

const std::string& SceneEntity::getIdentifier() const
{
    return m_identifier;
}

void SceneEntity::setVelocity(sf::Vector2f velocity)
{
    m_velocity = velocity;
}

sf::Vector2f SceneEntity::getVelocity() const
{
    return m_velocity;
}

void SceneEntity::setSpeed(float speed)
{
    m_speed = speed;
}

float SceneEntity::getSpeed() const
{
    return m_speed;
}

void SceneEntity::setAnimations(AnimationSet animations)
{
    m_animations = std::move(animations);
    m_hasAnimations = m_animations.idle.isValid() || m_animations.move.isValid();

    if (m_animations.idle.isValid())
    {
        m_animationPlayer.play(m_animations.idle, true);
        applyAnimationFrame();
    }
}

const Animation::Clip& SceneEntity::activeMovementClip() const
{
    const bool moving = m_velocity.x != 0.0f || m_velocity.y != 0.0f;
    if (moving && m_animations.move.isValid())
    {
        return m_animations.move;
    }

    return m_animations.idle;
}

void SceneEntity::applyAnimationFrame()
{
    m_renderer.setFrame(m_animationPlayer.currentTexture(), m_animationPlayer.currentFrameRect());
}
