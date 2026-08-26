#pragma once

#include "../Entity/HealthComponent.hpp"
#include "../Entity/EntityKind.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/ResourceKind.hpp"
#include "../Entity/ResourceSourceComponent.hpp"
#include "../Entity/WorkerComponent.hpp"

namespace Gameplay
{
struct ResourceSourceProfile
{
    HealthComponentDefinition health;
    ResourceSourceDefinition source;
};

struct ResourceWorkStrategy
{
    PawnJob job = PawnJob::Unassigned;
    ResourceKind targetResource = ResourceKind::Wood;
    float acquisitionRadius = 0.0f;
    float interactionDuration = 0.0f;
    float recoveryDuration = 0.0f;
    float impactTime = 0.0f;
    float damagePerHit = 0.0f;

    [[nodiscard]] bool accepts(ResourceKind resource) const;
    [[nodiscard]] int advanceInteraction(
        WorkerComponent& worker,
        float dt) const;
};

[[nodiscard]] const ResourceSourceProfile* resourceSourceProfile(
    EntityKind kind);
[[nodiscard]] const ResourceWorkStrategy* resourceWorkStrategy(
    PawnJob job);
}
