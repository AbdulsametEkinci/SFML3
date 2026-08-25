#pragma once

#include "../Entity/HealthComponent.hpp"
#include "../Entity/EntityKind.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/ResourceKind.hpp"
#include "../Entity/ResourceSourceComponent.hpp"

namespace Gameplay
{
struct ResourceSourceProfile
{
    HealthComponentDefinition health;
    ResourceSourceDefinition source;
};

struct WorkProfile
{
    PawnJob job = PawnJob::Unassigned;
    ResourceKind targetResource = ResourceKind::Wood;
    float acquisitionRadius = 0.0f;
    float hitInterval = 0.0f;
    float damagePerHit = 0.0f;
};

[[nodiscard]] const ResourceSourceProfile* resourceSourceProfile(
    EntityKind kind);
[[nodiscard]] const WorkProfile* workProfile(PawnJob job);
}
