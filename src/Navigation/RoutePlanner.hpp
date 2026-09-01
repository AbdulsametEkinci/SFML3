#pragma once

#include "AStarPathfinder.hpp"
#include "NavigationSurface.hpp"
#include "NavigationTypes.hpp"
#include "../Physics/CollisionBody.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace Navigation
{
enum class RouteSearchStatus
{
    Pending,
    Found,
    Unreachable,
};

struct RouteSearchResult
{
    RouteSearchStatus status = RouteSearchStatus::Unreachable;
    RoutePlan route;
};

// Identifies a static navigation surface: one level plus the footprint
// geometry (ellipse size and local center). Kept as raw IEEE-754 bit patterns
// so two equal-valued floats always map to one key without clamping or
// special-casing NaN/signed zero.
struct SurfaceKey
{
    std::uint32_t level = 0;
    std::uint32_t sizeXBits = 0;
    std::uint32_t sizeYBits = 0;
    std::uint32_t centerXBits = 0;
    std::uint32_t centerYBits = 0;

    bool operator==(const SurfaceKey& other) const
    {
        return level == other.level &&
               sizeXBits == other.sizeXBits &&
               sizeYBits == other.sizeYBits &&
               centerXBits == other.centerXBits &&
               centerYBits == other.centerYBits;
    }
};

struct SurfaceKeyHash
{
    [[nodiscard]] std::size_t operator()(
        const SurfaceKey& key) const noexcept
    {
        std::size_t result = 2166136261u;
        const auto mix = [&result](std::uint32_t bits)
        {
            result = (result ^ bits) * 16777619u;
        };
        mix(key.level);
        mix(key.sizeXBits);
        mix(key.sizeYBits);
        mix(key.centerXBits);
        mix(key.centerYBits);
        return result;
    }
};

// Session-owned cache shared by every route-planning queue. Static surfaces
// depend only on authored terrain/ramp topology and the agent footprint, so
// qualification and live movement must not build duplicate copies.
class NavigationSurfaceCache
{
public:
    [[nodiscard]] const NavigationSurface* obtain(
        const LevelGrid& grid,
        const CollisionBodyView& agentBody,
        const CollisionWorld& collisionWorld);

    void clear();

private:
    std::unordered_map<SurfaceKey, NavigationSurface, SurfaceKeyHash>
        m_surfaces;
};

// Owns resumable, single-level A* searches. Target selection stays in
// gameplay; this class only converts one grid path into world waypoints.
class RoutePlanner
{
public:
    struct ActiveSearch;

    explicit RoutePlanner(NavigationSurfaceCache& surfaceCache);
    ~RoutePlanner();

    RoutePlanner(const RoutePlanner&) = delete;
    RoutePlanner& operator=(const RoutePlanner&) = delete;

    void update(
        const CollisionWorld& collisionWorld,
        std::size_t nodeBudget);

    // Runtime-tunable budget of nodes one search may expand per frame before
    // yielding to the next pending search. Defaults to the historical constant.
    void setSearchQuantum(std::size_t quantum);

    [[nodiscard]] RouteSearchResult request(
        const Grid& grid,
        const CollisionWorld& collisionWorld,
        const CollisionBodyView& agentBody,
        const RouteRequest& request);

    // Validates a future same-level leg using the agent's real footprint but
    // a projected anchor/level. The live actor remains excluded from the
    // dynamic obstacle mask by EntityId; no world state is mutated.
    [[nodiscard]] RouteSearchResult requestProjected(
        const Grid& grid,
        const CollisionWorld& collisionWorld,
        const CollisionBodyView& projectedAgentBody,
        const RouteRequest& request);

    void cancel(EntityId agent);
    void clear();

private:
    [[nodiscard]] RouteSearchResult consumeIfComplete(
        std::size_t index);
    // Erases the search at `index` from m_searches and keeps the round-robin
    // cursor (m_nextSearch) valid regardless of position or list emptiness.
    void removeSearch(std::size_t index);
    // Deposits an idle job into the pool, evicting the least-recently-used job
    // when the pool exceeds capacity so it does not grow without bound.
    void stashJob(
        std::uint32_t agentId,
        std::unique_ptr<PathSearchJob> job);
    // Removes and returns the pooled job for `agentId`, or nullptr.
    [[nodiscard]] std::unique_ptr<PathSearchJob> takeJob(
        std::uint32_t agentId);
    [[nodiscard]] RouteSearchResult requestImpl(
        const Grid& grid,
        const CollisionWorld& collisionWorld,
        const CollisionBodyView& agentBody,
        const RouteRequest& request,
        bool requireLiveLevel);

    AStarPathfinder m_pathfinder;
    NavigationSurfaceCache& m_surfaceCache;
    std::vector<std::unique_ptr<ActiveSearch>> m_searches;
    // Idle PathSearchJobs kept per agent (keyed by EntityId::value) so their
    // large per-cell A* buffers are reused (not reallocated) on target change.
    static constexpr std::size_t jobPoolCapacity = 16;
    std::unordered_map<std::uint32_t, std::unique_ptr<PathSearchJob>> m_jobPool;
    // LRU order of m_jobPool keys (front = least recently used) so eviction
    // does not need to scan arbitrary agents.
    std::vector<std::uint32_t> m_jobPoolOrder;
    std::size_t m_nextSearch = 0;
    std::size_t m_searchQuantum = 64;
};
}
