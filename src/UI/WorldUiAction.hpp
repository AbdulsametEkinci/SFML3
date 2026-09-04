#pragma once

#include "../Entity/PawnComponent.hpp"
#include "../Entity/BuildingArchetype.hpp"
#include "../World/EntityId.hpp"

#include <optional>

namespace UI
{
enum class WorldUiActionKind
{
    SelectEntity,
    AssignPawnJob,
    ChooseBuilding,
};

// A confirmed world-UI interaction translated into a gameplay intent. Produced
// by a concrete WorldUiControl and enqueued by WorldInteractionController.
struct WorldUiAction
{
    WorldUiActionKind kind = WorldUiActionKind::SelectEntity;
    EntityId entity;
    PawnJob pawnJob = PawnJob::Unassigned;
    BuildingArchetype buildingArchetype = BuildingArchetype::House;
};

[[nodiscard]] inline bool operator==(
    const WorldUiAction& lhs,
    const WorldUiAction& rhs)
{
    return lhs.kind == rhs.kind &&
           lhs.entity == rhs.entity &&
           lhs.pawnJob == rhs.pawnJob &&
           lhs.buildingArchetype == rhs.buildingArchetype;
}

struct WorldUiReleaseResult
{
    bool consumed = false;
    std::optional<WorldUiAction> action;
};
}
