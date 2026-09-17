#pragma once

#include "GameplayEvent.hpp"
#include "../Entity/AttackComponent.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <cstdint>
#include <vector>

class CollisionWorld;

namespace Gameplay
{
struct ProjectileLaunchRequest
{
    ProjectileKind kind = ProjectileKind::Arrow;
    EntityId source;
    EntityId target;
    AttackTargetProfile targetProfile;
    AttackEffectProfile effect;
    sf::Vector2f sourcePosition;
    sf::Vector2f targetPosition;
    float arcHeight = 0.0f;
    float collisionRadius = 0.0f;
    float flightDuration = 0.0f;
    // Release-time source depth. The target profile decides which neighboring
    // depths may supply intercepting bodies; render depth is independent.
    int sourceDepth = 0;
};

// Read-only tactical projection of one live projectile. AI may react to this
// fact, but collision and ProjectileSystem still decide what body is hit.
struct ProjectileThreatSnapshot
{
    std::uint32_t projectileId = 0;
    EntityId source;
    EntityId intendedTarget;
    sf::Vector2f position;
    float remainingFlightTime = 0.0f;
};

// Lightweight gameplay projectile pool. Projectiles are transient combat
// deliveries rather than selectable world entities, so they do not enter the
// entity/component registry or movement collision response.
class ProjectileSystem
{
public:
    void reset();

    [[nodiscard]] std::uint32_t launch(
        const ProjectileLaunchRequest& request);

    void collectThreats(
        std::vector<ProjectileThreatSnapshot>& outThreats) const;

    void update(
        float dt,
        CollisionWorld& collisionWorld,
        EntityRegistry& entities,
        ComponentRegistry& components,
        GameplayEventBuffer& outEvents);

private:
    struct ActiveProjectile
    {
        std::uint32_t id = 0;
        ProjectileLaunchRequest launch;
        float elapsed = 0.0f;
        bool completed = false;
    };

    std::vector<ActiveProjectile> m_active;
    std::uint32_t m_nextId = 1;
};
}
