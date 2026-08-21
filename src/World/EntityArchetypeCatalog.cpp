#include "EntityArchetypeCatalog.hpp"

#include <array>
#include <cstddef>

namespace
{
const std::array<World::EntityArchetypeDefinition, 19> archetypes{{
    {EntityKind::Unknown},
    {
        EntityKind::Hero,
        HealthComponentDefinition{100.0f},
    },
    {EntityKind::Warrior},
    {EntityKind::Lancer},
    {EntityKind::Sheep},
    {EntityKind::Tree},
    {EntityKind::Tree2},
    {EntityKind::Tree4},
    {EntityKind::Tree7},
    {EntityKind::Bushe1},
    {EntityKind::Bushe2},
    {EntityKind::Bushe3},
    {EntityKind::Bushe4},
    {
        EntityKind::Castle,
        HealthComponentDefinition{100.0f},
        BuildingComponentDefinition{
            // Castle pivot is local (160, 160). The placement footprint spans
            // local x=[0, 320] and y=[160, 224].
            {{-160.0f, 0.0f}, {320.0f, 64.0f}},
            64.0f,
            0.3f,
            true,
        },
    },
    {
        EntityKind::Barrack,
        HealthComponentDefinition{100.0f},
        BuildingComponentDefinition{
            // Barrack pivot is local (96, 160).
            {{-96.0f, 0.0f}, {192.0f, 64.0f}},
            64.0f,
            0.3f,
            true,
        },
    },
    {EntityKind::RampRight},
    {EntityKind::RampLeft},
    {EntityKind::Pawn, std::nullopt, std::nullopt, true},
    {
        EntityKind::House,
        HealthComponentDefinition{100.0f},
        BuildingComponentDefinition{
            {{-64.0f, 0.0f}, {128.0f, 64.0f}},
            64.0f,
            0.3f,
            true,
        },
    },
}};
}

namespace World
{
const EntityArchetypeDefinition& entityArchetype(EntityKind kind)
{
    const std::size_t index = static_cast<std::size_t>(kind);
    return index < archetypes.size() ? archetypes[index] : archetypes[0];
}
}
