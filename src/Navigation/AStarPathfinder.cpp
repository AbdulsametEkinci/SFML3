#include "AStarPathfinder.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <limits>
#include <queue>

namespace
{
constexpr int orthogonalCost = 10;
constexpr int diagonalCost = 14;
// Last-resort guard for dynamic obstacle layouts. Static disconnections are
// rejected before the open set is created; failed automatic searches are
// throttled by the navigation agent before they may be retried.
constexpr std::size_t maximumExpandedNodes = 50000;

struct OpenNode
{
    int estimatedTotalCost = 0;
    int pathCost = 0;
    std::size_t index = 0;
};

struct HigherCost
{
    bool operator()(const OpenNode& left, const OpenNode& right) const
    {
        if (left.estimatedTotalCost != right.estimatedTotalCost)
        {
            return left.estimatedTotalCost > right.estimatedTotalCost;
        }
        return left.pathCost > right.pathCost;
    }
};

int octileDistance(GridCell from, GridCell to)
{
    const int dx = std::abs(from.x - to.x);
    const int dy = std::abs(from.y - to.y);
    const int diagonal = std::min(dx, dy);
    const int straight = std::max(dx, dy) - diagonal;
    return diagonal * diagonalCost + straight * orthogonalCost;
}

struct GoalBounds
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

GoalBounds boundsOf(const std::vector<GridCell>& goals)
{
    GoalBounds result{
        goals.front().x,
        goals.front().y,
        goals.front().x,
        goals.front().y,
    };
    for (const GridCell goal : goals)
    {
        result.left = std::min(result.left, goal.x);
        result.top = std::min(result.top, goal.y);
        result.right = std::max(result.right, goal.x);
        result.bottom = std::max(result.bottom, goal.y);
    }
    return result;
}

int distanceToGoalBounds(GridCell cell, const GoalBounds& bounds)
{
    const GridCell nearest{
        std::clamp(cell.x, bounds.left, bounds.right),
        std::clamp(cell.y, bounds.top, bounds.bottom),
    };
    return octileDistance(cell, nearest);
}
}

namespace Navigation
{
struct PathSearchJob::State
{
    PathSearchStatus status = PathSearchStatus::Unreachable;
    PathResult result;
    std::size_t cellCount = 0;
    std::size_t startIndex = 0;
    std::size_t reached = 0;
    std::size_t expandedNodes = 0;
    GoalBounds goalBounds;
    std::vector<bool> goalMask;
    std::vector<std::int8_t> traversable;
    std::vector<int> pathCost;
    std::vector<std::size_t> cameFrom;
    std::vector<bool> closed;
    std::priority_queue<
        OpenNode,
        std::vector<OpenNode>,
        HigherCost> open;
};

namespace
{
constexpr std::int8_t unknownTraversal = -1;

bool isTraversable(
    PathSearchJob::State& state,
    const LevelGrid& grid,
    GridCell cell,
    const AStarPathfinder::TraversabilityQuery& canTraverse)
{
    if (!grid.inside(cell) || !grid.isTerrainWalkable(cell))
    {
        return false;
    }
    const std::size_t index = grid.index(cell);
    if (state.traversable[index] == unknownTraversal)
    {
        state.traversable[index] = canTraverse(cell) ? 1 : 0;
    }
    return state.traversable[index] == 1;
}

void finishFound(
    PathSearchJob::State& state,
    const LevelGrid& grid)
{
    state.status = PathSearchStatus::Found;
    state.result.found = true;
    state.result.cost = state.pathCost[state.reached];
    while (state.reached != state.startIndex)
    {
        state.result.cells.push_back(
            grid.cellFromIndex(state.reached));
        state.reached = state.cameFrom[state.reached];
        // Sentinel: a dangling back-pointer would walk past the start.
        assert(state.reached < state.cellCount);
        if (state.reached == state.cellCount)
        {
            state.status = PathSearchStatus::Unreachable;
            state.result = {};
            return;
        }
    }
    std::reverse(
        state.result.cells.begin(),
        state.result.cells.end());
}
}

PathSearchJob::PathSearchJob()
    : m_state(std::make_unique<State>())
{
}

PathSearchJob::PathSearchJob(std::unique_ptr<State> state)
    : m_state(std::move(state))
{
}

PathSearchJob::~PathSearchJob() = default;
PathSearchJob::PathSearchJob(PathSearchJob&&) noexcept = default;
PathSearchJob& PathSearchJob::operator=(PathSearchJob&&) noexcept = default;

PathSearchStatus PathSearchJob::status() const
{
    return m_state
               ? m_state->status
               : PathSearchStatus::Unreachable;
}

const PathResult& PathSearchJob::result() const
{
    static const PathResult empty;
    return m_state ? m_state->result : empty;
}

PathSearchJob AStarPathfinder::beginSearch(
    const LevelGrid& grid,
    GridCell start,
    const std::vector<GridCell>& requestedGoals,
    const TraversabilityQuery& canTraverse) const
{
    auto job = PathSearchJob(std::make_unique<PathSearchJob::State>());
    seed(job.m_state, grid, start, requestedGoals, canTraverse);
    return job;
}

void AStarPathfinder::begin(
    PathSearchJob& job,
    const LevelGrid& grid,
    GridCell start,
    const std::vector<GridCell>& requestedGoals,
    const TraversabilityQuery& canTraverse) const
{
    // Re-seed a previously used job in place so its large per-cell buffers
    // keep their capacity across sequential searches (workspace reuse). Only
    // a grid-size change forces a new allocation.
    if (!job.m_state)
    {
        job.m_state = std::make_unique<PathSearchJob::State>();
    }
    seed(job.m_state, grid, start, requestedGoals, canTraverse);
}

void AStarPathfinder::seed(
    std::unique_ptr<PathSearchJob::State>& state,
    const LevelGrid& grid,
    GridCell start,
    const std::vector<GridCell>& requestedGoals,
    const TraversabilityQuery& canTraverse) const
{
    if (!grid.inside(start) || requestedGoals.empty() || !canTraverse)
    {
        state->status = PathSearchStatus::Unreachable;
        state->result = {};
        return;
    }

    const std::size_t cellCount =
        static_cast<std::size_t>(grid.width * grid.height);
    state->cellCount = cellCount;
    state->reached = cellCount;
    state->expandedNodes = 0;
    state->result = {};
    state->goalMask.assign(cellCount, false);
    state->traversable.assign(cellCount, unknownTraversal);
    state->startIndex = grid.index(start);
    state->traversable[state->startIndex] = 1;

    std::vector<GridCell> goals;
    goals.reserve(requestedGoals.size());
    for (const GridCell goal : requestedGoals)
    {
        // A terrain-walkable goal can still be occupied by an entity or be
        // invalid for this agent footprint. Reject it before A* starts; an
        // unreachable occupied goal must not force a full-level search.
        if (!isTraversable(*state, grid, goal, canTraverse))
        {
            continue;
        }
        const std::size_t goalIndex = grid.index(goal);
        if (!state->goalMask[goalIndex])
        {
            state->goalMask[goalIndex] = true;
            goals.push_back(goal);
        }
    }
    if (goals.empty())
    {
        state->status = PathSearchStatus::Unreachable;
        state->result = {};
        return;
    }

    if (!grid.hasConnectedGoal(start, goals))
    {
        state->status = PathSearchStatus::Unreachable;
        state->result = {};
        return;
    }

    state->goalBounds = boundsOf(goals);

    if (state->goalMask[state->startIndex])
    {
        state->status = PathSearchStatus::Found;
        state->result.found = true;
        return;
    }

    constexpr int unreachable = std::numeric_limits<int>::max();
    state->pathCost.assign(cellCount, unreachable);
    state->cameFrom.assign(cellCount, cellCount);
    state->closed.assign(cellCount, false);
    state->pathCost[state->startIndex] = 0;
    state->open = std::priority_queue<
        OpenNode,
        std::vector<OpenNode>,
        HigherCost>();
    state->open.push(
        {
            distanceToGoalBounds(start, state->goalBounds),
            0,
            state->startIndex,
        });
    state->status = PathSearchStatus::Pending;
}

PathSearchProgress AStarPathfinder::advanceSearch(
    PathSearchJob& job,
    const LevelGrid& grid,
    const TraversabilityQuery& canTraverse,
    const TransitionQuery& canTransition,
    std::size_t nodeBudget) const
{
    if (!job.m_state || !canTraverse || !canTransition ||
        nodeBudget == 0 ||
        job.m_state->status != PathSearchStatus::Pending)
    {
        return {job.status(), 0};
    }

    PathSearchJob::State& state = *job.m_state;

    constexpr std::array<GridCell, 8> offsets{
        GridCell{1, 0},
        GridCell{-1, 0},
        GridCell{0, 1},
        GridCell{0, -1},
        GridCell{1, 1},
        GridCell{1, -1},
        GridCell{-1, 1},
        GridCell{-1, -1},
    };

    std::size_t expandedThisCall = 0;
    while (!state.open.empty() && expandedThisCall < nodeBudget)
    {
        const OpenNode current = state.open.top();
        state.open.pop();
        if (state.closed[current.index] ||
            current.pathCost != state.pathCost[current.index])
        {
            continue;
        }
        state.closed[current.index] = true;
        ++state.expandedNodes;
        ++expandedThisCall;
        if (state.expandedNodes > maximumExpandedNodes)
        {
            state.status = PathSearchStatus::Unreachable;
            state.result = {};
            break;
        }
        if (state.goalMask[current.index])
        {
            state.reached = current.index;
            finishFound(state, grid);
            break;
        }

        const GridCell currentCell = grid.cellFromIndex(current.index);
        for (const GridCell offset : offsets)
        {
            const GridCell neighbor{
                currentCell.x + offset.x,
                currentCell.y + offset.y,
            };
            if (!isTraversable(state, grid, neighbor, canTraverse))
            {
                continue;
            }
            if (!canTransition(currentCell, neighbor))
            {
                continue;
            }
            const bool diagonal = offset.x != 0 && offset.y != 0;
            if (diagonal &&
                (!isTraversable(
                     state,
                     grid,
                     {currentCell.x + offset.x, currentCell.y},
                     canTraverse) ||
                 !isTraversable(
                     state,
                     grid,
                     {currentCell.x, currentCell.y + offset.y},
                     canTraverse) ||
                 !canTransition(
                     currentCell,
                     {currentCell.x + offset.x, currentCell.y}) ||
                 !canTransition(
                     currentCell,
                     {currentCell.x, currentCell.y + offset.y})))
            {
                continue;
            }

            const std::size_t neighborIndex = grid.index(neighbor);
            if (state.closed[neighborIndex])
            {
                continue;
            }
            const int candidateCost =
                state.pathCost[current.index] +
                (diagonal ? diagonalCost : orthogonalCost);
            if (candidateCost >= state.pathCost[neighborIndex])
            {
                continue;
            }

            state.pathCost[neighborIndex] = candidateCost;
            state.cameFrom[neighborIndex] = current.index;
            state.open.push(
                {
                    candidateCost +
                        distanceToGoalBounds(
                            neighbor,
                            state.goalBounds),
                    candidateCost,
                    neighborIndex,
                });
        }
    }

    if (state.status == PathSearchStatus::Pending &&
        state.open.empty())
    {
        state.status = PathSearchStatus::Unreachable;
        state.result = {};
    }
    return {state.status, expandedThisCall};
}
}
