#include "MoveOrderExecutionSystem.hpp"

#include "../Entity/ActionComponent.hpp"
#include "../Entity/CombatAiComponent.hpp"
#include "../Entity/DefenceComponent.hpp"
#include "../Entity/NavigationGoalComponent.hpp"
#include "../Entity/UnitOrderComponent.hpp"
#include "../Navigation/NavigationGrid.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

namespace Gameplay
{
namespace
{
constexpr float moveArrivalRadius = 12.0f;
constexpr float moveArrivalSlowdownDistance = 44.0f;
constexpr std::size_t maximumRouteStartsPerFrame = 4;

constexpr std::array<GridCell, 17> fallbackOffsets{
    GridCell{0, 0},
    GridCell{-1, 0}, GridCell{1, 0},
    GridCell{0, -1}, GridCell{0, 1},
    GridCell{-1, -1}, GridCell{1, -1},
    GridCell{-1, 1}, GridCell{1, 1},
    GridCell{-2, 0}, GridCell{2, 0},
    GridCell{0, -2}, GridCell{0, 2},
    GridCell{-2, -1}, GridCell{2, -1},
    GridCell{-2, 1}, GridCell{2, 1},
};

bool selectFallback(
    UnitOrderComponent& order,
    const Navigation::LevelGrid& grid)
{
    const std::size_t candidateCount = fallbackOffsets.size() * 2U;
    while (order.moveFallbackIndex < candidateCount)
    {
        const std::size_t candidateIndex = order.moveFallbackIndex;
        const bool usesFormation =
            candidateIndex < fallbackOffsets.size();
        const GridCell origin = grid.worldToCell(
            usesFormation
                ? order.moveFormationPosition
                : order.moveDestinationPosition);
        const GridCell offset = fallbackOffsets[
            usesFormation
                ? candidateIndex
                : candidateIndex - fallbackOffsets.size()];
        const GridCell candidate{
            origin.x + offset.x,
            origin.y + offset.y,
        };
        if (grid.inside(candidate) && grid.isTerrainWalkable(candidate))
        {
            order.assignedMovePosition = grid.cellCenter(candidate);
            return true;
        }
        ++order.moveFallbackIndex;
    }
    return false;
}

void requestMoveGoal(
    EntityId actor,
    const UnitOrderComponent& order,
    ComponentRegistry& components)
{
    NavigationGoalComponent* existing =
        components.getNavigationGoal(actor);
    if (!existing)
    {
        existing = &components.set<NavigationGoalComponent>(
            actor,
            NavigationGoalComponent{});
    }
    NavigationGoalComponent& goal = *existing;
    const bool semanticChange =
        !goal.active || goal.ownerOrderId != order.orderId ||
        goal.kind != NavigationGoalKind::MoveOrder ||
        goal.level != order.moveDestinationLevel ||
        goal.position != order.assignedMovePosition;
    if (semanticChange)
    {
        ++goal.revision;
        goal.status = NavigationGoalStatus::Pending;
        goal.observesProgress = false;
    }
    goal.ownerOrderId = order.orderId;
    goal.kind = NavigationGoalKind::MoveOrder;
    goal.destination = {};
    goal.position = order.assignedMovePosition;
    goal.level = order.moveDestinationLevel;
    goal.arrivalRadius = moveArrivalRadius;
    goal.arrivalRadii = {};
    goal.trackingCellStride = 1;
    goal.arrivalSlowdownDistance = moveArrivalSlowdownDistance;
    goal.speedMultiplier = 1.0f;
    goal.active = true;
}
}

void MoveOrderExecutionSystem::resolve(
    World::GameWorld& world,
    IntentBuffer& outIntents) const
{
    ComponentRegistry& components = world.components();
    const Navigation::Grid& navigation = world.navigationGrid();
    std::size_t routeStarts = 0;
    components.each<CombatAiComponent, UnitOrderComponent>(
        [&](EntityId actor,
            CombatAiComponent& ai,
            UnitOrderComponent& order)
        {
        if (order.kind != UnitOrderKind::MoveToPosition)
        {
            return;
        }

        const ActionComponent* action = components.getAction(actor);
        if (components.getDefence(actor) && action &&
            action->state() == ActionState::Defending)
        {
            outIntents.emplace_back(
                SetDefenceIntent{actor, false, std::nullopt});
        }
        ai.mode = CombatTacticalMode::ApproachTarget;

        NavigationGoalComponent* goal =
            components.getNavigationGoal(actor);
        if (goal && goal->ownerOrderId == order.orderId &&
            goal->kind == NavigationGoalKind::MoveOrder &&
            goal->status == NavigationGoalStatus::Arrived)
        {
            return;
        }

        const Navigation::LevelGrid* targetGrid =
            navigation.findLevel(order.moveDestinationLevel);
        if (!targetGrid)
        {
            if (!goal)
            {
                goal = &components.set<NavigationGoalComponent>(
                    actor,
                    NavigationGoalComponent{});
            }
            goal->ownerOrderId = order.orderId;
            goal->kind = NavigationGoalKind::MoveOrder;
            goal->status = NavigationGoalStatus::Arrived;
            goal->active = false;
            return;
        }

        const bool needsInitialPlacement = !goal ||
            goal->ownerOrderId != order.orderId ||
            goal->kind != NavigationGoalKind::MoveOrder;
        const bool needsFallback = goal &&
            goal->ownerOrderId == order.orderId &&
            goal->kind == NavigationGoalKind::MoveOrder &&
            goal->status == NavigationGoalStatus::Unreachable;
        if (needsInitialPlacement || needsFallback)
        {
            if (routeStarts >= maximumRouteStartsPerFrame)
            {
                return;
            }
            if (needsFallback)
            {
                ++order.moveFallbackIndex;
            }
            if (!selectFallback(order, *targetGrid))
            {
                goal = components.getNavigationGoal(actor);
                if (goal)
                {
                    goal->status = NavigationGoalStatus::Arrived;
                    goal->active = false;
                }
                return;
            }
            ++routeStarts;
        }
        requestMoveGoal(actor, order, components);
        });
}
}
