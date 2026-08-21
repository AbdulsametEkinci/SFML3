#pragma once

#include "EntityKind.hpp"

enum class BuildingArchetype
{
    House,
    Castle,
    Barrack,
};

[[nodiscard]] inline EntityKind buildingEntityKind(
    BuildingArchetype archetype)
{
    switch (archetype)
    {
    case BuildingArchetype::House:
        return EntityKind::House;
    case BuildingArchetype::Castle:
        return EntityKind::Castle;
    case BuildingArchetype::Barrack:
        return EntityKind::Barrack;
    }
    return EntityKind::Unknown;
}
