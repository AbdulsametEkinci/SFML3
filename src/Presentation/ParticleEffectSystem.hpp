#pragma once

#include "GameplayEventPublisher.hpp"
#include "WorldSnapshot.hpp"
#include "../Gameplay/GameplayEvent.hpp"

#include <vector>

namespace Presentation
{
// Presentation-only read-model effect spawner: watches confirmed defeat
// events of unit kinds and produces id-less particle effects (a dust puff)
// that are drawn in RenderSnapshot::effects. It never mutates gameplay.
class ParticleEffectSystem
{
public:
    void reset();
    void setEffectDuration(float seconds);
    // Subscribes this read-model to the defeat events it reacts to.
    void connect(GameplayEventPublisher& publisher);
    void update(float dt);
    void apply(RenderSnapshot& snapshot) const;

private:
    void handleDefeated(const Gameplay::EntityDefeatedEvent& event);

    std::vector<EffectParticleState> m_active;
    float m_effectDuration = 1.0f;
};
}
