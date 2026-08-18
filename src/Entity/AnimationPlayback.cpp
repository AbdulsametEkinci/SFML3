#include "AnimationPlayback.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float movementEpsilon = 0.001f;

Animation::FacingDirection directionFromVelocity(sf::Vector2f velocity)
{
    constexpr float pi = 3.14159265358979323846f;
    constexpr float sectorSize = pi / 4.0f;
    int sector = static_cast<int>(
        std::lround(std::atan2(velocity.y, velocity.x) / sectorSize));
    sector = (sector % 8 + 8) % 8;
    return static_cast<Animation::FacingDirection>(sector);
}
}

namespace Animation
{
void Playback::update(float dt, sf::Vector2f velocity)
{
    const float elapsed = std::max(dt, 0.0f);
    const bool moving =
        std::abs(velocity.x) > movementEpsilon ||
        std::abs(velocity.y) > movementEpsilon;
    const MotionState nextState =
        moving ? MotionState::Moving : MotionState::Idle;
    if (nextState != m_motionState)
    {
        m_motionState = nextState;
        m_stateElapsed = 0.0f;
    }
    else
    {
        m_stateElapsed += elapsed;
    }

    face(velocity);

    if (m_actionState != ActionState::None)
    {
        m_actionElapsed += elapsed;
        if (m_actionElapsed >= m_actionDuration)
        {
            m_actionState = ActionState::None;
            m_actionElapsed = 0.0f;
            m_actionDuration = 0.0f;
        }
    }
}

void Playback::face(sf::Vector2f direction)
{
    const bool hasDirection =
        std::abs(direction.x) > movementEpsilon ||
        std::abs(direction.y) > movementEpsilon;
    if (direction.x < -movementEpsilon)
    {
        m_facing = HorizontalFacing::Left;
    }
    else if (direction.x > movementEpsilon)
    {
        m_facing = HorizontalFacing::Right;
    }
    if (hasDirection)
    {
        m_direction = directionFromVelocity(direction);
    }
}

bool Playback::startAttack(
    float duration,
    std::optional<sf::Vector2f> inputDirection)
{
    if (duration <= 0.0f || m_actionState != ActionState::None)
    {
        return false;
    }

    const bool hasInputDirection =
        inputDirection &&
        (std::abs(inputDirection->x) > movementEpsilon ||
         std::abs(inputDirection->y) > movementEpsilon);
    if (hasInputDirection)
    {
        face(*inputDirection);
    }

    m_actionState = ActionState::Attacking;
    m_actionElapsed = 0.0f;
    m_actionDuration = duration;
    m_actionFacing = m_facing;
    m_actionDirection = hasInputDirection
                            ? directionFromVelocity(*inputDirection)
                            : (m_facing == HorizontalFacing::Left
                                   ? FacingDirection::Left
                                   : FacingDirection::Right);
    return true;
}

MotionState Playback::motionState() const
{
    return m_motionState;
}

HorizontalFacing Playback::facing() const
{
    return m_facing;
}

FacingDirection Playback::direction() const
{
    return m_direction;
}

float Playback::stateElapsed() const
{
    return m_stateElapsed;
}

ActionState Playback::actionState() const
{
    return m_actionState;
}

float Playback::actionElapsed() const
{
    return m_actionElapsed;
}

HorizontalFacing Playback::actionFacing() const
{
    return m_actionFacing;
}

FacingDirection Playback::actionDirection() const
{
    return m_actionDirection;
}
}
