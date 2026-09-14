#include "ActionComponent.hpp"

#include <algorithm>

bool ActionComponent::startAttack(
    float duration,
    float minimumInterval,
    float impactFraction,
    HorizontalFacing facing,
    FacingDirection direction,
    int variantCount,
    std::optional<EntityId> target)
{
    if (duration <= 0.0f || m_state != ActionState::None)
    {
        return false;
    }

    m_state = ActionState::Attacking;
    m_elapsed = 0.0f;
    m_duration = duration;
    m_attackIntervalRemaining = std::max(minimumInterval, 0.0f);
    m_impactTime = duration * std::max(0.0f, std::min(1.0f, impactFraction));
    m_attackImpacted = false;
    m_impactReached = false;
    m_attackFinished = false;
    m_facing = facing;
    m_direction = direction;
    m_attackVariant = m_attackCount % std::max(1, variantCount);
    m_attackTarget = target;
    ++m_attackCount;
    return true;
}

bool ActionComponent::startDefence(
    HorizontalFacing facing,
    FacingDirection direction)
{
    if (m_state != ActionState::None)
    {
        return false;
    }

    m_state = ActionState::Defending;
    m_elapsed = 0.0f;
    m_duration = 0.0f;
    m_impactTime = 0.0f;
    m_attackImpacted = false;
    m_impactReached = false;
    m_attackFinished = false;
    m_facing = facing;
    m_direction = direction;
    m_attackTarget.reset();
    return true;
}

void ActionComponent::updateDefenceFacing(
    HorizontalFacing facing,
    FacingDirection direction)
{
    if (m_state != ActionState::Defending)
    {
        return;
    }
    m_facing = facing;
    m_direction = direction;
}

void ActionComponent::stopDefence()
{
    if (m_state != ActionState::Defending)
    {
        return;
    }
    m_state = ActionState::None;
    m_elapsed = 0.0f;
}

void ActionComponent::update(float dt)
{
    const float elapsedStep = std::max(dt, 0.0f);
    m_attackIntervalRemaining = std::max(
        m_attackIntervalRemaining - elapsedStep,
        0.0f);
    if (m_state == ActionState::None)
    {
        return;
    }

    m_elapsed += elapsedStep;
    if (m_state == ActionState::Defending)
    {
        return;
    }
    if (m_state == ActionState::Attacking &&
        !m_impactReached &&
        m_elapsed >= m_impactTime)
    {
        m_impactReached = true;
        m_attackImpacted = true;
    }
    if (m_elapsed >= m_duration)
    {
        const ActionState completed = m_state;
        m_state = ActionState::None;
        m_elapsed = 0.0f;
        m_duration = 0.0f;
        m_impactTime = 0.0f;
        m_attackFinished = completed == ActionState::Attacking;
    }
}

bool ActionComponent::consumeAttackImpact()
{
    const bool impacted = m_attackImpacted;
    m_attackImpacted = false;
    return impacted;
}

bool ActionComponent::consumeAttackFinished()
{
    const bool finished = m_attackFinished;
    m_attackFinished = false;
    if (finished)
    {
        m_attackTarget.reset();
    }
    return finished;
}

ActionState ActionComponent::state() const
{
    return m_state;
}

float ActionComponent::elapsed() const
{
    return m_elapsed;
}

HorizontalFacing ActionComponent::facing() const
{
    return m_facing;
}

FacingDirection ActionComponent::direction() const
{
    return m_direction;
}

std::optional<EntityId> ActionComponent::attackTarget() const
{
    return m_attackTarget;
}

int ActionComponent::attackVariant() const
{
    return m_attackVariant;
}
