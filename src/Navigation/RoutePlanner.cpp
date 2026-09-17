#include "RoutePlanner.hpp"

#include "../Physics/CollisionGeometryQueries.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>

namespace Navigation
{
namespace
{
class AgentObstacleMask
{
public:
    AgentObstacleMask(
        const LevelGrid& grid,
        const CollisionBodyView& agent,
        EntityId destination,
        const std::vector<GridCell>& destinationGoals,
        std::optional<RampId> convoyRamp,
        const std::vector<CollisionBodyView>& bodies,
        const CollisionWorld& collisionWorld)
        : m_grid(grid),
          m_agent(agent),
          m_blocked(
              static_cast<std::size_t>(grid.width * grid.height),
              0)
    {
        if (!agent.collision || !agent.collision->ellipse)
        {
            return;
        }

        m_agentCollider = &*agent.collision->ellipse;
        m_agentRadii = m_agentCollider->size * 0.5f;
        const CollisionBodyView* destinationBody = nullptr;
        for (const CollisionBodyView& obstacle : bodies)
        {
            if (obstacle.id == agent.id ||
                collisionWorld.collisionLevel(obstacle.id) != grid.level || !obstacle.collision)
            {
                continue;
            }

            if (obstacle.id == destination)
            {
                destinationBody = &obstacle;
                continue;
            }

            if (convoyRamp && canShareRampConvoy(agent, obstacle) &&
                (obstacle.activeRampId == convoyRamp ||
                 collisionWorld.overlapsRamp(
                     obstacle,
                     obstacle.position,
                     *convoyRamp)))
            {
                continue;
            }

            markBody(obstacle);
        }

        if (!destinationBody)
        {
            return;
        }

        std::vector<std::uint8_t> blockedByOther;
        blockedByOther.reserve(destinationGoals.size());
        for (const GridCell goal : destinationGoals)
        {
            blockedByOther.push_back(
                m_grid.inside(goal) &&
                m_blocked[m_grid.index(goal)] != 0);
        }

        // The target remains an obstacle everywhere except its authored
        // terminal approach cells. This preserves narrow interaction
        // goals without making the target body transparent to transit.
        markBody(*destinationBody);
        for (std::size_t index = 0;
             index < destinationGoals.size();
             ++index)
        {
            const GridCell goal = destinationGoals[index];
            if (m_grid.inside(goal) && !blockedByOther[index])
            {
                m_blocked[m_grid.index(goal)] = 0;
            }
        }
    }

    [[nodiscard]] bool blocked(GridCell cell) const
    {
        return m_grid.inside(cell) &&
               m_blocked[m_grid.index(cell)] != 0;
    }

private:
    void markBody(const CollisionBodyView& obstacle)
    {
        if (!obstacle.collision)
        {
            return;
        }
        if (obstacle.collision->ellipse)
        {
            markEllipse(obstacle);
        }
        if (obstacle.collision->tileMask)
        {
            for (const RectangleCollider& cell :
                 obstacle.collision->tileMask->cells)
            {
                markRectangle(cell.boundsAt(obstacle.position));
            }
        }
    }

    template <typename OverlapQuery>
    void markCells(
        const sf::FloatRect& pivotBounds,
        const OverlapQuery& overlaps)
    {
        const GridCell first =
            m_grid.worldToCell(pivotBounds.position);
        const GridCell last = m_grid.worldToCell(
            pivotBounds.position + pivotBounds.size);
        for (int y = std::max(first.y - 1, 0);
             y <= std::min(last.y + 1, m_grid.height - 1);
             ++y)
        {
            for (int x = std::max(first.x - 1, 0);
                 x <= std::min(last.x + 1, m_grid.width - 1);
                 ++x)
            {
                const GridCell cell{x, y};
                if (overlaps(m_grid.cellCenter(cell)))
                {
                    m_blocked[m_grid.index(cell)] = 1;
                }
            }
        }
    }

    void markEllipse(const CollisionBodyView& obstacleBody)
    {
        const EllipseCollider& obstacle =
            *obstacleBody.collision->ellipse;
        const sf::Vector2f agentRadii =
            ellipseRadiiAgainst(m_agent, obstacleBody);
        const sf::Vector2f obstacleRadii =
            ellipseRadiiAgainst(obstacleBody, m_agent);
        const sf::Vector2f obstacleCenter =
            obstacle.centerAt(obstacleBody.position);
        const sf::Vector2f combinedRadii =
            agentRadii + obstacleRadii;
        const sf::FloatRect pivotBounds{
            obstacleCenter - combinedRadii -
                m_agentCollider->localCenter,
            combinedRadii * 2.0f,
        };
        markCells(
            pivotBounds,
            [this,
             agentRadii,
             obstacleCenter,
             obstacleRadii](sf::Vector2f pivot)
            {
                return CollisionGeometryQueries::ellipsesOverlap(
                    m_agentCollider->centerAt(pivot),
                    agentRadii,
                    obstacleCenter,
                    obstacleRadii);
            });
    }

    void markRectangle(const sf::FloatRect& obstacle)
    {
        const sf::FloatRect pivotBounds{
            obstacle.position - m_agentRadii -
                m_agentCollider->localCenter,
            obstacle.size + m_agentRadii * 2.0f,
        };
        markCells(
            pivotBounds,
            [this, obstacle](sf::Vector2f pivot)
            {
                return CollisionGeometryQueries::
                    ellipseIntersectsRectangle(
                        m_agentCollider->centerAt(pivot),
                        m_agentRadii,
                        obstacle);
            });
    }

    const LevelGrid& m_grid;
    CollisionBodyView m_agent;
    const EllipseCollider* m_agentCollider = nullptr;
    sf::Vector2f m_agentRadii;
    std::vector<std::uint8_t> m_blocked;
};

bool sameRequest(
    const RouteRequest& left,
    const RouteRequest& right)
{
    return left.destination == right.destination &&
           left.destinationPosition == right.destinationPosition &&
           left.level == right.level &&
           left.goals == right.goals &&
           left.convoyRamp == right.convoyRamp &&
           left.allowsPositionOnlyDestination ==
               right.allowsPositionOnlyDestination;
}
}

struct RoutePlanner::ActiveSearch
{
    EntityId agent;
    RouteRequest request;
    CollisionBodyView body;
    const LevelGrid* grid = nullptr;
    GridCell startCell;
    std::unique_ptr<AgentObstacleMask> obstacles;
    const NavigationSurface* surface = nullptr;
    PathSearchJob job;
    RouteSearchStatus status = RouteSearchStatus::Pending;
    RoutePlan route;
};

namespace
{
bool traversable(
    const RoutePlanner::ActiveSearch& search,
    GridCell cell)
{
    return search.grid && search.obstacles && search.surface &&
           search.grid->inside(cell) &&
           !search.obstacles->blocked(cell) &&
           search.surface->cellWalkable(cell);
}

bool traversableTransition(
    const RoutePlanner::ActiveSearch& search,
    GridCell from,
    GridCell to)
{
    // Static same-level edge validity. Dynamic entities are excluded here
    // because A* already verifies both endpoints via traversable() before
    // calling canTransition(); the static surface makes this a bitmask lookup
    // instead of a per-node collision projection.
    return search.surface &&
           search.surface->edgeValid(from, to);
}

void finishSearch(RoutePlanner::ActiveSearch& search)
{
    if (!search.grid ||
        search.job.status() != PathSearchStatus::Found ||
        !search.job.result().found)
    {
        search.status = RouteSearchStatus::Unreachable;
        search.route = {};
        return;
    }

    const PathResult& path = search.job.result();
    search.route = {};
    search.route.found = true;
    search.route.cost = path.cost;
    search.route.goalCell = path.cells.empty()
                                ? search.startCell
                                : path.cells.back();
    search.route.waypoints.reserve(path.cells.size());
    for (const GridCell cell : path.cells)
    {
        search.route.waypoints.push_back(
            search.grid->cellCenter(cell));
    }
    search.status = RouteSearchStatus::Found;
}
}

const NavigationSurface* NavigationSurfaceCache::obtain(
    const LevelGrid& grid,
    const CollisionBodyView& agentBody,
    const CollisionWorld& collisionWorld)
{
    const EllipseCollider* collider =
        agentBody.collision && agentBody.collision->ellipse
            ? &*agentBody.collision->ellipse
            : nullptr;
    if (!collider)
    {
        return nullptr;
    }

    const auto fbits = [](float value) -> std::uint32_t
    {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        return bits;
    };
    const SurfaceKey key{
        static_cast<std::uint32_t>(grid.level),
        fbits(collider->size.x),
        fbits(collider->size.y),
        fbits(collider->localCenter.x),
        fbits(collider->localCenter.y),
    };

    const auto found = m_surfaces.find(key);
    if (found != m_surfaces.end())
    {
        return &found->second;
    }

    NavigationSurface surface;
    surface.build(grid, agentBody, collisionWorld);
    const auto emplaced = m_surfaces.emplace(key, std::move(surface));
    return &emplaced.first->second;
}

void NavigationSurfaceCache::clear()
{
    m_surfaces.clear();
}

RoutePlanner::RoutePlanner(NavigationSurfaceCache& surfaceCache)
    : m_surfaceCache(surfaceCache)
{
}

RoutePlanner::~RoutePlanner() = default;

void RoutePlanner::setSearchQuantum(std::size_t quantum)
{
    m_searchQuantum = quantum;
}

void RoutePlanner::update(
    const CollisionWorld& collisionWorld,
    std::size_t nodeBudget)
{
    if (m_searches.empty() || nodeBudget == 0)
    {
        return;
    }

    std::size_t searchesWithoutProgress = 0;
    while (nodeBudget > 0 &&
           searchesWithoutProgress < m_searches.size())
    {
        if (m_nextSearch >= m_searches.size())
        {
            m_nextSearch = 0;
        }
        ActiveSearch& search = *m_searches[m_nextSearch];
        m_nextSearch = (m_nextSearch + 1) % m_searches.size();

        if (search.status != RouteSearchStatus::Pending || !search.grid)
        {
            ++searchesWithoutProgress;
            continue;
        }

        const auto canTraverse =
            [&search](GridCell cell)
        {
            return traversable(search, cell);
        };
        const auto canTransition =
            [&search](GridCell from, GridCell to)
        {
            return traversableTransition(search, from, to);
        };
        const PathSearchProgress progress =
            m_pathfinder.advanceSearch(
                search.job,
                *search.grid,
                canTraverse,
                canTransition,
                std::min(m_searchQuantum, nodeBudget));
        if (progress.status != PathSearchStatus::Pending)
        {
            finishSearch(search);
        }

        if (progress.expandedNodes == 0)
        {
            ++searchesWithoutProgress;
            continue;
        }
        searchesWithoutProgress = 0;
        nodeBudget -= std::min(nodeBudget, progress.expandedNodes);
    }
}

RouteSearchResult RoutePlanner::request(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    const RouteRequest& request)
{
    return requestImpl(
        grid,
        collisionWorld,
        agentBody,
        request,
        true);
}

RouteSearchResult RoutePlanner::requestProjected(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& projectedAgentBody,
    const RouteRequest& request)
{
    return requestImpl(
        grid,
        collisionWorld,
        projectedAgentBody,
        request,
        false);
}

RouteSearchResult RoutePlanner::requestImpl(
    const Grid& grid,
    const CollisionWorld& collisionWorld,
    const CollisionBodyView& agentBody,
    const RouteRequest& request,
    bool requireLiveLevel)
{
    const LevelGrid* levelGrid = grid.findLevel(request.level);
    if (!levelGrid || request.goals.empty() ||
        agentBody.level != request.level ||
        (requireLiveLevel &&
         collisionWorld.collisionLevel(agentBody.id) != request.level))
    {
        cancel(agentBody.id);
        return {};
    }

    const GridCell startCell =
        levelGrid->worldToCell(agentBody.position);
    const auto existing = std::find_if(
        m_searches.begin(),
        m_searches.end(),
        [agentBody](const std::unique_ptr<ActiveSearch>& search)
        {
            return search->agent == agentBody.id;
        });
    if (existing != m_searches.end())
    {
        const std::size_t existingIndex =
            static_cast<std::size_t>(
                std::distance(m_searches.begin(), existing));
        if (sameRequest((*existing)->request, request) &&
            (*existing)->startCell == startCell)
        {
            return consumeIfComplete(existingIndex);
        }
        // Recycle the outgoing search's job buffers before replacing it so
        // the large per-cell workspace is reused, not reallocated.
        stashJob(
            agentBody.id.value,
            std::make_unique<PathSearchJob>(
                std::move((*existing)->job)));
        removeSearch(existingIndex);
    }

    auto search = std::make_unique<ActiveSearch>();
    search->agent = agentBody.id;
    search->request = request;
    search->body = agentBody;
    search->grid = levelGrid;
    search->startCell = startCell;
    search->surface = m_surfaceCache.obtain(
        *levelGrid,
        agentBody,
        collisionWorld);
    search->obstacles = std::make_unique<AgentObstacleMask>(
        *levelGrid,
        search->body,
        request.destination,
        request.goals,
        request.convoyRamp,
        collisionWorld.bodies(),
        collisionWorld);
    const auto canTraverse =
        [&search](GridCell cell)
    {
        return traversable(*search, cell);
    };
    const auto pooled = takeJob(agentBody.id.value);
    if (pooled)
    {
        search->job = std::move(*pooled);
        m_pathfinder.begin(
            search->job,
            *levelGrid,
            startCell,
            request.goals,
            canTraverse);
    }
    else
    {
        search->job = m_pathfinder.beginSearch(
            *levelGrid,
            startCell,
            request.goals,
            canTraverse);
    }
    if (search->job.status() != PathSearchStatus::Pending)
    {
        finishSearch(*search);
    }

    m_searches.push_back(std::move(search));
    return consumeIfComplete(m_searches.size() - 1);
}

void RoutePlanner::removeSearch(std::size_t index)
{
    if (index >= m_searches.size())
    {
        return;
    }
    m_searches.erase(m_searches.begin() + index);
    if (m_nextSearch > index)
    {
        --m_nextSearch;
    }
    if (m_searches.empty())
    {
        m_nextSearch = 0;
    }
    else if (m_nextSearch >= m_searches.size())
    {
        m_nextSearch %= m_searches.size();
    }
}

void RoutePlanner::stashJob(
    std::uint32_t agentId,
    std::unique_ptr<PathSearchJob> job)
{
    const auto inOrder = std::find(
        m_jobPoolOrder.begin(),
        m_jobPoolOrder.end(),
        agentId);
    if (inOrder != m_jobPoolOrder.end())
    {
        m_jobPoolOrder.erase(inOrder);
    }
    m_jobPool[agentId] = std::move(job);
    m_jobPoolOrder.push_back(agentId);
    while (m_jobPoolOrder.size() > jobPoolCapacity)
    {
        const std::uint32_t oldest = m_jobPoolOrder.front();
        m_jobPoolOrder.erase(m_jobPoolOrder.begin());
        m_jobPool.erase(oldest);
    }
}

std::unique_ptr<PathSearchJob> RoutePlanner::takeJob(
    std::uint32_t agentId)
{
    const auto found = m_jobPool.find(agentId);
    if (found == m_jobPool.end())
    {
        return nullptr;
    }
    std::unique_ptr<PathSearchJob> job = std::move(found->second);
    m_jobPool.erase(found);
    const auto inOrder = std::find(
        m_jobPoolOrder.begin(),
        m_jobPoolOrder.end(),
        agentId);
    if (inOrder != m_jobPoolOrder.end())
    {
        m_jobPoolOrder.erase(inOrder);
    }
    return job;
}

RouteSearchResult RoutePlanner::consumeIfComplete(std::size_t index)
{
    if (index >= m_searches.size())
    {
        return {};
    }

    ActiveSearch& search = *m_searches[index];
    if (search.status == RouteSearchStatus::Pending)
    {
        return {RouteSearchStatus::Pending, {}};
    }

    RouteSearchResult result{search.status, std::move(search.route)};
    stashJob(
        search.agent.value,
        std::make_unique<PathSearchJob>(std::move(search.job)));
    removeSearch(index);
    return result;
}

void RoutePlanner::cancel(EntityId agent)
{
    const auto found = std::find_if(
        m_searches.begin(),
        m_searches.end(),
        [agent](const std::unique_ptr<ActiveSearch>& search)
        {
            return search->agent == agent;
        });
    if (found == m_searches.end())
    {
        return;
    }

    // Recycle the cancelled search's job buffers for later reuse.
    stashJob(
        agent.value,
        std::make_unique<PathSearchJob>(std::move((*found)->job)));
    const std::size_t index = static_cast<std::size_t>(
        std::distance(m_searches.begin(), found));
    removeSearch(index);
}

void RoutePlanner::clear()
{
    m_searches.clear();
    m_jobPool.clear();
    m_jobPoolOrder.clear();
    m_nextSearch = 0;
}
}
