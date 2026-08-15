#include "WaypointController.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

WaypointController::WaypointController(std::vector<sf::Vector2f> targets, bool loop)
    : m_targets(std::move(targets)),
      m_loop(loop)
{
}

void WaypointController::update(SceneEntity& entity, float dt)
{
    if (m_targets.empty() || dt <= 0.0f || entity.getSpeed() <= 0.0f)
    {
        entity.setVelocity({});
        return;
    }

    float remainingDistance = entity.getSpeed() * dt;
    sf::Vector2f lastDirection;

    while (remainingDistance > 0.0f && !m_targets.empty())
    {
        const sf::Vector2f position = entity.getPosition();
        const sf::Vector2f delta = m_targets[m_nextTarget] - position;
        const float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y);

        if (distance > remainingDistance && distance > 0.0f)
        {
            lastDirection = delta / distance;
            entity.setPosition(position + lastDirection * remainingDistance);
            remainingDistance = 0.0f;
            break;
        }

        entity.setPosition(m_targets[m_nextTarget]);
        remainingDistance = std::max(0.0f, remainingDistance - distance);
        ++m_nextTarget;
        if (m_nextTarget < m_targets.size())
        {
            continue;
        }

        if (!m_loop)
        {
            m_targets.clear();
            break;
        }
        m_nextTarget = 0;
    }

    entity.setVelocity(lastDirection * entity.getSpeed());
}

bool WaypointController::empty() const
{
    return m_targets.empty();
}
