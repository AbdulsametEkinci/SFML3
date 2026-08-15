#include "SceneEntity.hpp"

SceneEntity::SceneEntity(const EntitySpawn& spawn)
    : m_identifier(spawn.identifier),
      m_collision(spawn.collisionShape, spawn.collisionLocalRect, {1.0f, 1.0f}),
      m_geometryScale(spawn.geometryScale),
      m_visualLocalOrigin(spawn.visualLocalOrigin),
      m_rampPoints(spawn.rampPoints),
      m_blocksMovement(spawn.blocksMovement)
{
    m_position = spawn.position;
    setCurrentLevel(spawn.currentLevel);
}

void SceneEntity::update(float)
{
}

sf::FloatRect SceneEntity::getWorldCollisionRect() const
{
    return m_collision.worldRect(m_position);
}

CollisionShape SceneEntity::getCollisionShape() const
{
    return m_collision.shape();
}

int SceneEntity::getCurrentLevel() const
{
    return getCollisionLevel();
}

void SceneEntity::setCurrentLevel(int level)
{
    setCollisionLevel(level);
}

bool SceneEntity::blocksMovement() const
{
    return m_blocksMovement;
}

const std::string& SceneEntity::getIdentifier() const
{
    return m_identifier;
}

bool SceneEntity::hasRampPoints() const
{
    return m_rampPoints.has_value();
}

std::optional<RampPointData> SceneEntity::getWorldRampPoints() const
{
    if (!m_rampPoints)
    {
        return std::nullopt;
    }

    const auto toWorld = [this](sf::Vector2f local)
    {
        return sf::Vector2f{
            m_position.x + (m_visualLocalOrigin.x + local.x) * m_geometryScale.x,
            m_position.y + (m_visualLocalOrigin.y + local.y) * m_geometryScale.y,
        };
    };

    RampPointData world = *m_rampPoints;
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
    world.ground.start = toWorld(world.ground.start);
    world.ground.end = toWorld(world.ground.end);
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
