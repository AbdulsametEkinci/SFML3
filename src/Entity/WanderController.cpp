#include "WanderController.hpp"

#include <cmath>

namespace
{
constexpr float pi = 3.14159265358979323846f;
}

WanderController::WanderController(unsigned int seed, Settings settings)
    : m_settings(settings),
      m_random(seed)
{
}

void WanderController::update(SceneEntity& entity, float dt)
{
    m_decisionTimer -= dt;
    if (m_decisionTimer <= 0.0f)
    {
        chooseNextVelocity(entity);
    }

    entity.setVelocity(m_velocity);
}

void WanderController::chooseNextVelocity(SceneEntity& entity)
{
    std::uniform_real_distribution<float> duration(m_settings.minDecisionSeconds, m_settings.maxDecisionSeconds);
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    std::uniform_real_distribution<float> angle(-pi, pi);

    m_decisionTimer = duration(m_random);
    if (chance(m_random) < m_settings.idleChance)
    {
        m_velocity = {};
        return;
    }

    const float value = angle(m_random);
    m_velocity = {
        std::cos(value) * entity.getSpeed(),
        std::sin(value) * entity.getSpeed(),
    };
}
