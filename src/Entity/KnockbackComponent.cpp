#include "KnockbackComponent.hpp"

#include <algorithm>

namespace
{
float easeOutCubic(float progress)
{
    const float inverse = 1.0f - std::clamp(progress, 0.0f, 1.0f);
    return 1.0f - inverse * inverse * inverse;
}
}

KnockbackComponent::KnockbackComponent(
    sf::Vector2f displacement,
    float duration)
    : m_displacement(displacement),
      m_duration(std::max(duration, 0.0f))
{
}

bool KnockbackComponent::active() const
{
    return m_duration > 0.0f && m_elapsed < m_duration;
}

sf::Vector2f KnockbackComponent::nextDisplacement(float dt) const
{
    if (!active() || dt <= 0.0f)
    {
        return {};
    }

    const float previousProgress =
        easeOutCubic(m_elapsed / m_duration);
    const float nextProgress =
        easeOutCubic((m_elapsed + dt) / m_duration);
    return m_displacement * (nextProgress - previousProgress);
}

void KnockbackComponent::advance(float dt)
{
    m_elapsed += std::max(dt, 0.0f);
}
