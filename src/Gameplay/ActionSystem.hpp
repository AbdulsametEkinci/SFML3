#pragma once

#include "AttackResolver.hpp"
#include "GameplayEvent.hpp"
#include "GameplayIntent.hpp"
#include "ProjectileSystem.hpp"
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
        const MapRuntime& map,
        ProjectileSystem& projectiles);

    void applyLevelOverrides(const IntentBuffer& intents) const;
    void startAttacks(
        const IntentBuffer& intents,
        GameplayEventBuffer& outEvents);

    // Resolves damage, knockback and feedback once at the impact marker.
    void resolveAttackImpacts(GameplayEventBuffer& outEvents);

    // Consumes action completion notifications without applying another hit.
    void finishAttacks();

private:
    void apply(const LevelOverrideIntent& intent) const;
    void apply(
        const AttackIntent& intent,
        GameplayEventBuffer& outEvents);

    CollisionWorld& m_collisionWorld;
    EntityRegistry& m_entities;
    ComponentRegistry& m_components;
    const MapRuntime& m_map;
    ProjectileSystem& m_projectiles;
    AttackResolver m_attackResolver;
};
}
