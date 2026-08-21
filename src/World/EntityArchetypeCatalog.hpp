#pragma once

#include "../Entity/BuildingComponent.hpp"
#include "../Entity/EntityKind.hpp"
#include "../Entity/HealthComponent.hpp"

#include <optional>

namespace World
{
struct EntityArchetypeDefinition
{
    EntityKind kind = EntityKind::Unknown;
    std::optional<HealthComponentDefinition> health;
    std::optional<BuildingComponentDefinition> building;
    bool pawn = false;
};

[[nodiscard]] const EntityArchetypeDefinition&
entityArchetype(EntityKind kind);
}
