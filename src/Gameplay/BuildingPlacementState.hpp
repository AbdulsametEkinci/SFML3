#pragma once

#include "../Entity/BuildingArchetype.hpp"
#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>

namespace Gameplay
{
inline constexpr int buildingPlacementGridSize = 8;

enum class BuildingPlacementPhase
{
    Inactive,
    ChoosingBuilding,
    Positioning,
};

struct BuildingPlacementState
{
    BuildingPlacementPhase phase = BuildingPlacementPhase::Inactive;
    EntityId builder;
    std::optional<BuildingArchetype> archetype;
    sf::Vector2f worldPosition;
    int level = 0;
    bool placementValid = false;

    [[nodiscard]] bool isPositioning() const
    {
        return phase == BuildingPlacementPhase::Positioning &&
               builder && archetype.has_value();
    }

    void reset()
    {
        *this = {};
    }
};
}
