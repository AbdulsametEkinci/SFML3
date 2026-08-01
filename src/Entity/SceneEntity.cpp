#include "SceneEntity.hpp"

#include <utility>

SceneEntity::SceneEntity(const EntitySpawn& spawn, std::shared_ptr<const sf::Texture> texture)
    : m_identifier(spawn.identifier),
      m_renderer(std::move(texture), spawn.textureRect, spawn.scale),
      m_collision(spawn.collisionShape, spawn.collisionLocalRect, spawn.scale),
      m_scale(spawn.scale),
      m_standingLocalOffset(spawn.standingPoint - spawn.position),
      m_traversalSurface(spawn.traversalSurface),
      m_rampId(spawn.rampId),
      m_blocksMovement(spawn.blocksMovement)
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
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

sf::FloatRect SceneEntity::getWorldVisualRect() const
{
    return m_renderer.worldBounds(m_position);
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
    return getCollisionLevel();
}

void SceneEntity::setCurrentLevel(int level)
{
    setCollisionLevel(level);
    setRenderLevel(level);
}

bool SceneEntity::blocksMovement() const
{
    return m_blocksMovement;
}

const std::string& SceneEntity::getIdentifier() const
{
    return m_identifier;
}

std::optional<RampId> SceneEntity::getRampId() const
{
    return m_rampId;
}

bool SceneEntity::hasTraversalSurface() const
{
    return m_traversalSurface.has_value();
}

std::optional<TraversalSurface> SceneEntity::getWorldTraversalSurface() const
{
    if (!m_traversalSurface)
    {
        return std::nullopt;
    }

    const auto toWorld = [this](sf::Vector2f local)
    {
        return sf::Vector2f{
            m_position.x + local.x * m_scale.x,
            m_position.y + local.y * m_scale.y,
        };
    };

    TraversalSurface world = *m_traversalSurface;
    world.sideA.start = toWorld(world.sideA.start);
    world.sideA.end = toWorld(world.sideA.end);
    world.sideB.start = toWorld(world.sideB.start);
    world.sideB.end = toWorld(world.sideB.end);
    world.entrance.start = toWorld(world.entrance.start);
    world.entrance.end = toWorld(world.entrance.end);
    world.exit.start = toWorld(world.exit.start);
    world.exit.end = toWorld(world.exit.end);
    world.offset.start = toWorld(world.offset.start);
    world.offset.end = toWorld(world.offset.end);
    world.levelOffset.start = toWorld(world.levelOffset.start);
    world.levelOffset.end = toWorld(world.levelOffset.end);
    world.ground.start = toWorld(world.ground.start);
    world.ground.end = toWorld(world.ground.end);
    world.bounds.position = toWorld(world.bounds.position);
    world.bounds.size = {world.bounds.size.x * m_scale.x, world.bounds.size.y * m_scale.y};
    return world;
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
