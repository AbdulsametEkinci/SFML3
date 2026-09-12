#include "ActionComponent.hpp"

#include <algorithm>

bool ActionComponent::startAttack(
    float duration,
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

void ActionComponent::update(float dt)
{
    if (m_state == ActionState::None)
    {
        return;
    }

    m_elapsed += std::max(dt, 0.0f);
    if (!m_impactReached &&
        m_elapsed >= m_impactTime)
    {
        m_impactReached = true;
        m_attackImpacted = true;
    }
    if (m_elapsed >= m_duration)
    {
        m_state = ActionState::None;
        m_elapsed = 0.0f;
        m_duration = 0.0f;
        m_impactTime = 0.0f;
        m_attackFinished = true;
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
