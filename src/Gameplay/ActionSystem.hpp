#pragma once

#include "AttackResolver.hpp"
#include "GameplayEvent.hpp"
#include "GameplayIntent.hpp"
#include "../Map/MapRuntime.hpp"
#include "../World/ComponentRegistry.hpp"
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
        CollisionWorld& collisionWorld,
        EntityRegistry& entities,
        ComponentRegistry& components,
        const MapRuntime& map);

    void applyLevelOverrides(const IntentBuffer& intents) const;
    void startAttacks(
        const IntentBuffer& intents,
        GameplayEventBuffer& outEvents);

    // Emits AttackImpactEvent for attacks whose blow connected mid-swing
    // (visual feedback only, no damage).
    void resolveAttackImpacts(GameplayEventBuffer& outEvents);

    // Applies the effects of attacks whose animation finished this frame
    // (the "AnimationFinished" -> combat step). Returns nothing; effects are
    // written into outEvents by the resolver.
    void resolveFinishedAttacks(GameplayEventBuffer& outEvents);

private:
    void apply(const LevelOverrideIntent& intent) const;
    void apply(
        const AttackIntent& intent,
        GameplayEventBuffer& outEvents);

    CollisionWorld& m_collisionWorld;
    EntityRegistry& m_entities;
    ComponentRegistry& m_components;
    const MapRuntime& m_map;
    AttackResolver m_attackResolver;
};
}
