#pragma once

#include "NavigationGrid.hpp"

#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

namespace Navigation
{
struct PathResult
{
    bool found = false;
    int cost = 0;
    std::vector<GridCell> cells;
};

enum class PathSearchStatus
{
    Pending,
    Found,
    Unreachable,
};

struct PathSearchProgress
{
    PathSearchStatus status = PathSearchStatus::Unreachable;
    std::size_t expandedNodes = 0;
};

// Owns one resumable A* search. Its implementation is intentionally hidden
// so callers cannot couple gameplay state to the pathfinder's open/closed
// containers.
class PathSearchJob
{
public:
    struct State;

    PathSearchJob();
    ~PathSearchJob();
    PathSearchJob(PathSearchJob&&) noexcept;
    PathSearchJob& operator=(PathSearchJob&&) noexcept;

    PathSearchJob(const PathSearchJob&) = delete;
    PathSearchJob& operator=(const PathSearchJob&) = delete;

    [[nodiscard]] PathSearchStatus status() const;
    [[nodiscard]] const PathResult& result() const;

private:
    explicit PathSearchJob(std::unique_ptr<State> state);

    std::unique_ptr<State> m_state;

    friend class AStarPathfinder;
};

// Pure grid search. World collision is injected as a traversability query,
// so A* does not depend on entities, physics policies, or resource gameplay.
class AStarPathfinder
{
public:
    using TraversabilityQuery = std::function<bool(GridCell)>;
    using TransitionQuery =
        std::function<bool(GridCell from, GridCell to)>;

    [[nodiscard]] PathSearchJob beginSearch(
        const LevelGrid& grid,
        GridCell start,
        const std::vector<GridCell>& goals,
        const TraversabilityQuery& canTraverse) const;

    // Re-seeds an existing job in place, reusing its per-cell buffer capacity
    // so sequential searches allocate only when the grid size changes.
    void begin(
        PathSearchJob& job,
        const LevelGrid& grid,
        GridCell start,
        const std::vector<GridCell>& goals,
        const TraversabilityQuery& canTraverse) const;

    [[nodiscard]] PathSearchProgress advanceSearch(
        PathSearchJob& job,
        const LevelGrid& grid,
        const TraversabilityQuery& canTraverse,
        const TransitionQuery& canTransition,
        std::size_t nodeBudget) const;

private:
    void seed(
        std::unique_ptr<PathSearchJob::State>& state,
        const LevelGrid& grid,
        GridCell start,
        const std::vector<GridCell>& goals,
        const TraversabilityQuery& canTraverse) const;
};
}
