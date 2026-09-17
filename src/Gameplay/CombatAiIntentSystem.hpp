#pragma once

#include "CombatSpatialPolicy.hpp"
#include "CombatTargetingPolicy.hpp"
#include "GameplayIntent.hpp"
#include "ProjectileSystem.hpp"
#include "../World/GameWorld.hpp"

#include <vector>

class CollisionWorld;

namespace Gameplay
{
// Resolves persistent UnitOrderComponent data into tactical state, combat
// intents, and one NavigationGoalComponent. Route execution belongs solely to
// CombatNavigationSystem.
class CombatAiIntentSystem
{
public:
    void clear();
    void collect(
        World::GameWorld& world,
        const ProjectileSystem& projectiles,
        CollisionWorld& collisionWorld,
        float dt,
        IntentBuffer& outIntents);

private:
    std::vector<EntityId> m_members;
    std::vector<ProjectileThreatSnapshot> m_projectileThreats;
    CombatTargetingPolicy m_targeting;
    CombatSpatialPolicy m_spatial;
};
}
