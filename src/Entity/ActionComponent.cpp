#include "ActionComponent.hpp"

#include <algorithm>

bool ActionComponent::startAttack(
    float duration,
    HorizontalFacing facing,
    FacingDirection direction)
{
    if (duration <= 0.0f || m_state != ActionState::None)
    {
        return false;
    }

    m_state = ActionState::Attacking;
    m_elapsed = 0.0f;
    m_duration = duration;
    m_facing = facing;
    m_direction = direction;
    return true;
}

void ActionComponent::update(float dt)
{
    if (m_state == ActionState::None)
    {
        return;
    }

    m_elapsed += std::max(dt, 0.0f);
    if (m_elapsed >= m_duration)
    {
        m_state = ActionState::None;
        m_elapsed = 0.0f;
        m_duration = 0.0f;
    }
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
