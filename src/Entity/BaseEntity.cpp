#include "BaseEntity.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
float easeOutCubic(float progress)
{
    const float inverse = 1.0f - std::clamp(progress, 0.0f, 1.0f);
    return 1.0f - inverse * inverse * inverse;
}
}

EntityKind BaseEntity::getKind() const
{
    return EntityKind::Unknown;
}

bool BaseEntity::isMovingUnit() const
{
    return false;
}

float BaseEntity::getMovementSpeed() const
{
    return 0.0f;
}

bool BaseEntity::tryStartAttack(std::optional<sf::Vector2f>)
{
    return false;
}

bool BaseEntity::canAcceptMovementInput() const
{
    return isMovingUnit() &&
           !hasKnockback() &&
           m_animationPlayback.actionState() ==
               Animation::ActionState::None;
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

const std::optional<InteractionArea>&
BaseEntity::getInteractionArea() const
{
    return m_interactionArea;
}

const std::optional<HealthComponent>& BaseEntity::getHealth() const
{
    return m_health;
}

const std::optional<BuildingComponent>& BaseEntity::getBuilding() const
{
    return m_building;
}

void BaseEntity::completeConstruction()
{
    if (m_building)
    {
        m_building->completeConstruction();
    }
}

const std::optional<std::string>& BaseEntity::getActiveRampId() const
{
    return m_activeRampId;
}

void BaseEntity::setActiveRampId(std::optional<std::string> rampId)
{
    m_activeRampId = std::move(rampId);
}

void BaseEntity::setVelocity(sf::Vector2f velocity)
{
    m_velocity = velocity;
    m_animationPlayback.face(velocity);
}

sf::Vector2f BaseEntity::getVelocity() const
{
    return m_velocity;
}

const Animation::Playback& BaseEntity::getAnimationPlayback() const
{
    return m_animationPlayback;
}

void BaseEntity::setCollider(EllipseCollider collider)
{
    m_collider = collider;
}

void BaseEntity::setTileMaskCollider(TileMaskCollider collider)
{
    m_tileMaskCollider = std::move(collider);
}

void BaseEntity::setInteractionArea(InteractionArea area)
{
    m_interactionArea = std::move(area);
}

void BaseEntity::setHealth(HealthComponent health)
{
    m_health = std::move(health);
}

void BaseEntity::setBuilding(BuildingComponent building)
{
    m_building = std::move(building);
}

void BaseEntity::updateAnimation(float dt)
{
    m_animationPlayback.update(dt, m_velocity);
}

bool BaseEntity::startAttackAnimation(
    float duration,
    std::optional<sf::Vector2f> inputDirection)
{
    if (!m_animationPlayback.startAttack(duration, inputDirection))
    {
        return false;
    }

    // Authored locomotion stops as part of entering the attack state. This
    // does not suppress external motion such as knockback.
    m_velocity = {};
    return true;
}

void BaseEntity::beginKnockback(
    sf::Vector2f displacement,
    float duration)
{
    constexpr float minimumDistanceSquared = 0.0001f;
    const float distanceSquared =
        displacement.x * displacement.x +
        displacement.y * displacement.y;
    if (duration <= 0.0f || distanceSquared <= minimumDistanceSquared)
    {
        return;
    }
    m_knockback = KnockbackMotion{displacement, duration, 0.0f};
}

bool BaseEntity::hasKnockback() const
{
    return m_knockback.has_value();
}

sf::Vector2f BaseEntity::nextKnockbackDisplacement(float dt) const
{
    if (!m_knockback || dt <= 0.0f || m_knockback->duration <= 0.0f)
    {
        return {};
    }

    const float previousProgress = easeOutCubic(
        m_knockback->elapsed / m_knockback->duration);
    const float nextProgress = easeOutCubic(
        (m_knockback->elapsed + dt) / m_knockback->duration);
    return m_knockback->displacement *
           (nextProgress - previousProgress);
}

void BaseEntity::advanceKnockback(float dt)
{
    if (!m_knockback)
    {
        return;
    }
    m_knockback->elapsed += std::max(dt, 0.0f);
    if (m_knockback->elapsed >= m_knockback->duration)
    {
        m_knockback.reset();
    }
}
