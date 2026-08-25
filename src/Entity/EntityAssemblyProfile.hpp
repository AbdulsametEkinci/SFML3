#pragma once

#include "AttackComponent.hpp"
#include "BuildingComponent.hpp"
#include "Collider.hpp"
#include "EntityKind.hpp"
#include "HealthComponent.hpp"

#include <optional>

// Complete component recipe for one entity kind. The Entity layer owns this
// value type, while Bootstrap decides how gameplay, physics, and authored
// defaults are combined into concrete profiles.
struct EntityAssemblyProfile
{
    EntityKind kind = EntityKind::Unknown;
    std::optional<float> movementSpeed;
    std::optional<AttackProfile> attack;
    std::optional<HealthComponentDefinition> health;
    std::optional<BuildingComponentDefinition> building;
    std::optional<EllipseCollider> defaultEllipse;
    bool pawn = false;
};
