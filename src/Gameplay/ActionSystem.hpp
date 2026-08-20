#pragma once

#include "AttackResolver.hpp"
#include "GameplayIntent.hpp"
#include "../Map/MapRuntime.hpp"
#include "../World/EntityRegistry.hpp"

class CollisionWorld;

namespace Gameplay
{
// Applies discrete state-changing intents. Its public methods make action
// priority visible in SimulationPipeline instead of hiding it in variant
// passes.
class ActionSystem
{
public:
    ActionSystem(
        const CollisionWorld& collisionWorld,
        EntityRegistry& entities,
        const MapRuntime& map);

    void applyLevelOverrides(const IntentBuffer& intents) const;
    void startAttacks(const IntentBuffer& intents) const;
    void completeBuildings(const IntentBuffer& intents) const;

private:
    void apply(const LevelOverrideIntent& intent) const;
    void apply(const AttackIntent& intent) const;
    void apply(const BuildIntent& intent) const;

    EntityRegistry& m_entities;
    const MapRuntime& m_map;
    AttackResolver m_attackResolver;
};
}
