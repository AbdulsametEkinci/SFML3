#pragma once

#include "../Entity/HealthComponent.hpp"
#include "../Entity/EntityKind.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/ResourceKind.hpp"
#include "../Entity/ResourceSourceComponent.hpp"
#include "../Entity/WorkerComponent.hpp"

#include <array>
#include <optional>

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

struct ResourceWorkCatalog
{
    std::array<std::optional<ResourceWorkStrategy>, 5> strategies;
    WorkCycleProfile constructionCycle{0.3f, 0.0f, 0.0f};
    float retryDelay = 0.5f;
    float targetRecheckDelay = 0.75f;
    float minimumRetargetSaving = 512.0f;
    float retargetCostRatio = 0.85f;

    void set(ResourceWorkStrategy strategy);
    [[nodiscard]] const ResourceWorkStrategy* find(PawnJob job) const;
};
}
