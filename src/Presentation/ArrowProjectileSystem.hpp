#pragma once

#include "GameplayEventPublisher.hpp"
#include "WorldSnapshot.hpp"

#include <vector>

namespace Presentation
{
// Arrow view-model. Gameplay owns target acquisition, travel timing, hit
// validation, and damage; this system only visualizes launch/impact facts.
class ArrowProjectileSystem
{
public:
    void reset();
    void connect(GameplayEventPublisher& publisher);
    void update(float dt);
    void apply(RenderSnapshot& snapshot) const;

private:
    struct ActiveArrow
    {
        std::uint32_t projectileId = 0;
        sf::Vector2f startCenter;
        sf::Vector2f targetCenter;
        sf::Vector2f impactPosition;
        sf::Vector2f impactDirection;
        float arcHeight = 0.0f;
        float flightDuration = 0.0f;
        float flightElapsed = 0.0f;
        float impactElapsed = 0.0f;
        float impactProgress = 1.0f;
        int renderLevel = 0;
        bool impacted = false;
    };

    void handleLaunched(const Gameplay::ProjectileLaunchedEvent& event);
    void handleImpacted(const Gameplay::ProjectileImpactedEvent& event);

    std::vector<ActiveArrow> m_active;
};
}
