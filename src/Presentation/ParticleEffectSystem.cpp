#include "ParticleEffectSystem.hpp"

#include <algorithm>

namespace Presentation
{
void ParticleEffectSystem::reset()
{
    m_active.clear();
}

void ParticleEffectSystem::setEffectDuration(float seconds)
{
    m_effectDuration = std::max(seconds, 0.01f);
}

void ParticleEffectSystem::connect(
    GameplayEventPublisher& publisher)
{
    publisher.subscribeDefeated(
        [this](const Gameplay::EntityDefeatedEvent& event)
        {
            handleDefeated(event);
        });
}

void ParticleEffectSystem::handleDefeated(
    const Gameplay::EntityDefeatedEvent& defeated)
{
    if (!isUnitKind(defeated.targetKind))
    {
        return;
    }

    if (defeated.targetKind == EntityKind::Sheep)
    {
        // Sheep uses a single Dust01 puff only (no Dust02 / overlay / dying
        // unit fade). Trees and gold produce no particles at all.
        m_active.push_back(
            {
                EffectType::Dust01,
                defeated.target,
                defeated.targetKind,
                defeated.position,
                defeated.level,
                0.0f,
                defeated.factionColor,
            });
        return;
    }

    m_active.push_back(
        {
            EffectType::Dust02,
            defeated.target,
            defeated.targetKind,
            defeated.position,
            defeated.level,
            0.0f,
            defeated.factionColor,
        });
    m_active.push_back(
        {
            EffectType::Dust01,
            defeated.target,
            defeated.targetKind,
            defeated.position,
            defeated.level,
            0.0f,
            defeated.factionColor,
        });
    m_active.push_back(
        {
            EffectType::DyingUnit,
            defeated.target,
            defeated.targetKind,
            defeated.position,
            defeated.level,
            0.0f,
            defeated.factionColor,
        });
}

void ParticleEffectSystem::update(float dt)
{
    const float elapsed = std::max(dt, 0.0f);
    for (EffectParticleState& effect : m_active)
    {
        effect.elapsed += elapsed;
    }
    m_active.erase(
        std::remove_if(
            m_active.begin(),
            m_active.end(),
            [this](const EffectParticleState& effect)
            {
                return effect.elapsed >= m_effectDuration ||
                       effect.elapsed < 0.0f;
            }),
        m_active.end());
}

void ParticleEffectSystem::apply(RenderSnapshot& snapshot) const
{
    snapshot.effects = m_active;
}
}
