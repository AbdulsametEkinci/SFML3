#include "NavigationGrid.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_set>

namespace Navigation
{
namespace
{
constexpr float blockedRampCostAddend = 1000000.0f;

float distanceSquared(sf::Vector2f first, sf::Vector2f second)
{
    const sf::Vector2f delta = second - first;
    return delta.x * delta.x + delta.y * delta.y;
}

float distance(sf::Vector2f first, sf::Vector2f second)
{
    return std::sqrt(distanceSquared(first, second));
}

float dot(sf::Vector2f first, sf::Vector2f second)
{
    return first.x * second.x + first.y * second.y;
}

sf::Vector2f normalized(sf::Vector2f value)
{
    const float length = std::sqrt(dot(value, value));
    return length > 0.001f ? value / length : sf::Vector2f{};
}

sf::Vector2f midpoint(const LineSegment& line)
{
    return (line.start + line.end) * 0.5f;
}

// Congestion weight for reaching a ramp once. `overrides` only ever demote a
// ramp (very large addend); they never remove it from the graph, so a blocked
// ramp stays the fallback when nothing else connects the target.
float rampCongestionCost(
    const std::vector<RampCostOverride>& overrides,
    RampId ramp)
{
    const auto found = std::find_if(
        overrides.begin(),
        overrides.end(),
        [ramp](const RampCostOverride& override)
        {
            return override.id == ramp;
        });
    return found == overrides.end() ? 0.0f : blockedRampCostAddend;
}

struct RampQueueNode
{
    float cost = 0.0f;
    std::size_t state = 0;
};

struct HigherRampCost
{
    bool operator()(
        const RampQueueNode& left,
        const RampQueueNode& right) const
    {
        return left.cost > right.cost;
    }
};

RampEndpoint makeEndpoint(
    const LevelGrid& level,
    const LineSegment& portal,
    sf::Vector2f outward)
{
    RampEndpoint result;
    result.level = level.level;
    result.portalCenter = midpoint(portal);
    outward = normalized(outward);
    result.outwardDirection = outward;
    const sf::Vector2f portalEdge = portal.end - portal.start;
    result.outwardNormal = normalized(
        {-portalEdge.y, portalEdge.x});
    if (dot(result.outwardNormal, outward) < 0.0f)
    {
        result.outwardNormal = -result.outwardNormal;
    }

    constexpr float maximumApproachDistance =
        static_cast<float>(cellSize) * 8.0f;
    constexpr float maximumLateralDistance =
        static_cast<float>(cellSize);
    constexpr float maximumLateralDistanceSquared =
        maximumLateralDistance * maximumLateralDistance;
    for (int y = 0; y < level.height; ++y)
    {
        for (int x = 0; x < level.width; ++x)
        {
            const GridCell cell{x, y};
            if (!level.isTerrainWalkable(cell))
            {
                continue;
            }

            const sf::Vector2f center = level.cellCenter(cell);
            const sf::Vector2f delta =
                center - result.portalCenter;
            const float outwardDistance = dot(delta, outward);
            const sf::Vector2f lateral =
                delta - outward * outwardDistance;
            if (outwardDistance <= 0.0f ||
                outwardDistance > maximumApproachDistance ||
                dot(lateral, lateral) >
                    maximumLateralDistanceSquared)
            {
                continue;
            }
            result.approachCells.push_back(cell);
        }
    }

    std::sort(
        result.approachCells.begin(),
        result.approachCells.end(),
        [&level, &result](GridCell left, GridCell right)
        {
            return distanceSquared(
                       level.cellCenter(left),
                       result.portalCenter) <
                   distanceSquared(
                       level.cellCenter(right),
                       result.portalCenter);
        });
    if (!result.approachCells.empty())
    {
        result.exitPosition = level.cellCenter(
            result.approachCells.front());
    }
    else
    {
        result.exitPosition =
            result.portalCenter + outward * maximumApproachDistance;
    }

    for (const GridCell cell : result.approachCells)
    {
        const int component = level.terrainComponent(cell);
        if (component >= 0 &&
            std::find(
                result.terrainComponents.begin(),
                result.terrainComponents.end(),
                component) == result.terrainComponents.end())
        {
            result.terrainComponents.push_back(component);
        }
    }
    return result;
}

bool containsComponent(
    const std::vector<int>& components,
    int component)
{
    return component >= 0 &&
           std::find(
               components.begin(),
               components.end(),
               component) != components.end();
}

bool sharesComponent(
    const std::vector<int>& first,
    const std::vector<int>& second)
{
    return std::any_of(
        first.begin(),
        first.end(),
        [&second](int component)
        {
            return containsComponent(second, component);
        });
}

RampRoute findSameLevelRampDetour(
    const std::vector<RampLink>& ramps,
    const RouteAnchor& start,
    int targetLevel,
    const LevelGrid& targetGrid,
    const std::vector<GridCell>& targetGoals,
    int startComponent,
    const std::vector<int>& targetComponents,
    const std::vector<RampCostOverride>& rampCostOverrides)
{
    RampRoute result;
    const std::size_t endpointCount = ramps.size() * 2;
    if (endpointCount == 0)
    {
        return result;
    }

    const auto endpointAt = [&ramps](std::size_t node)
        -> const RampEndpoint&
    {
        const RampLink& ramp = ramps[node / 2];
        return node % 2 == 0 ? ramp.lower : ramp.upper;
    };
    const auto distanceToGoals =
        [&targetGrid, &targetGoals](sf::Vector2f position)
    {
        float nearest = std::numeric_limits<float>::max();
        for (const GridCell goal : targetGoals)
        {
            nearest = std::min(
                nearest,
                distance(position, targetGrid.cellCenter(goal)));
        }
        return nearest;
    };

    // Each state remembers the first ramp used. Returning through that same
    // ramp is forbidden: it would put the agent back at its starting portal
    // and create the climb/descend loop that this detour is meant to avoid.
    const std::size_t stateCount = ramps.size() * endpointCount;
    const float unreachable = std::numeric_limits<float>::max();
    std::vector<float> costs(stateCount, unreachable);
    std::vector<int> previous(stateCount, -1);
    std::vector<bool> visited(stateCount, false);
    std::vector<std::size_t> initialEntrances(
        ramps.size(),
        endpointCount);
    std::priority_queue<
        RampQueueNode,
        std::vector<RampQueueNode>,
        HigherRampCost> pending;

for (std::size_t firstRamp = 0;
         firstRamp < ramps.size();
         ++firstRamp)
    {
        for (std::size_t side = 0; side < 2; ++side)
        {
            const std::size_t entranceNode = firstRamp * 2 + side;
            const RampEndpoint& entrance = endpointAt(entranceNode);
            if (entrance.level != start.level ||
                !containsComponent(
                    entrance.terrainComponents,
                    startComponent))
            {
                continue;
            }

            const std::size_t exitNode =
                firstRamp * 2 + (side == 0 ? 1 : 0);
            const std::size_t state =
                firstRamp * endpointCount + exitNode;
            const float candidateCost =
                distance(start.position, entrance.exitPosition) +
                rampCongestionCost(
                    rampCostOverrides,
                    ramps[firstRamp].id) +
                distance(
                    entrance.exitPosition,
                    endpointAt(exitNode).exitPosition);
            if (candidateCost < costs[state])
            {
                costs[state] = candidateCost;
                initialEntrances[firstRamp] = entranceNode;
                pending.push({candidateCost, state});
            }
        }
    }

    float bestGoalCost = unreachable;
    std::size_t bestGoalState = stateCount;
    while (!pending.empty())
    {
        const RampQueueNode current = pending.top();
        pending.pop();
        const std::size_t currentState = current.state;
        const float currentCost = current.cost;
        if (visited[currentState] ||
            currentCost > costs[currentState])
        {
            continue;
        }
        if (currentCost >= bestGoalCost)
        {
            break;
        }
        visited[currentState] = true;

        const std::size_t firstRamp =
            currentState / endpointCount;
        const std::size_t currentNode =
            currentState % endpointCount;
        const RampEndpoint& currentEndpoint =
            endpointAt(currentNode);
        if (currentEndpoint.level == targetLevel &&
            sharesComponent(
                currentEndpoint.terrainComponents,
                targetComponents))
        {
            const float candidateGoalCost = currentCost +
                distanceToGoals(currentEndpoint.exitPosition);
            if (candidateGoalCost < bestGoalCost)
            {
                bestGoalCost = candidateGoalCost;
                bestGoalState = currentState;
            }
        }

for (std::size_t neighborNode = 0;
             neighborNode < endpointCount;
             ++neighborNode)
        {
            if (neighborNode == currentNode)
            {
                continue;
            }
            const RampEndpoint& neighborEndpoint =
                endpointAt(neighborNode);
            const bool sameRamp =
                currentNode / 2 == neighborNode / 2;
            const bool connectedOnLevel =
                currentEndpoint.level == neighborEndpoint.level &&
                sharesComponent(
                    currentEndpoint.terrainComponents,
                    neighborEndpoint.terrainComponents);
            if ((!sameRamp && !connectedOnLevel) ||
                (sameRamp && currentNode / 2 == firstRamp))
            {
                continue;
            }

            const std::size_t neighborState =
                firstRamp * endpointCount + neighborNode;
            if (visited[neighborState])
            {
                continue;
            }
            const float candidateCost = currentCost + distance(
                currentEndpoint.exitPosition,
                neighborEndpoint.exitPosition) +
                (sameRamp
                     ? 0.0f
                     : rampCongestionCost(
                           rampCostOverrides,
                           ramps[neighborNode / 2].id));
            if (candidateCost < costs[neighborState])
            {
                costs[neighborState] = candidateCost;
                previous[neighborState] =
                    static_cast<int>(currentState);
                pending.push({candidateCost, neighborState});
            }
        }
    }

    if (bestGoalState == stateCount)
    {
        return result;
    }

    const std::size_t firstRamp = bestGoalState / endpointCount;
    std::vector<std::size_t> nodePath;
    for (int state = static_cast<int>(bestGoalState);
         state >= 0;
         state = previous[static_cast<std::size_t>(state)])
    {
        nodePath.push_back(
            static_cast<std::size_t>(state) % endpointCount);
    }
    std::reverse(nodePath.begin(), nodePath.end());
    nodePath.insert(nodePath.begin(), initialEntrances[firstRamp]);
    for (std::size_t index = 1; index < nodePath.size(); ++index)
    {
        const std::size_t from = nodePath[index - 1];
        const std::size_t to = nodePath[index];
        if (from / 2 == to / 2 && from % 2 != to % 2)
        {
            result.steps.push_back(
                {
                    ramps[from / 2].id,
                    from % 2 == 0
                        ? RampEndpointSide::Lower
                        : RampEndpointSide::Upper,
                });
        }
    }
    if (result.steps.size() < 2)
    {
        result.steps.clear();
        return result;
    }
    result.found = true;
    result.estimatedCost = bestGoalCost;
    return result;
}
}

bool LevelGrid::inside(GridCell cell) const
{
    return cell.x >= 0 && cell.y >= 0 &&
           cell.x < width && cell.y < height;
}

bool LevelGrid::isTerrainWalkable(GridCell cell) const
{
    return inside(cell) &&
           index(cell) < terrainWalkable.size() &&
           terrainWalkable[index(cell)];
}

int LevelGrid::terrainComponent(GridCell cell) const
{
    if (!isTerrainWalkable(cell))
    {
        return -1;
    }
    const std::size_t cellIndex = index(cell);
    return cellIndex < terrainComponents.size()
               ? terrainComponents[cellIndex]
               : -1;
}

bool LevelGrid::hasConnectedGoal(
    GridCell start,
    const std::vector<GridCell>& goals) const
{
    const int startComponent = terrainComponent(start);
    if (startComponent < 0)
    {
        return false;
    }
    return std::any_of(
        goals.begin(),
        goals.end(),
        [this, startComponent](GridCell goal)
        {
            return terrainComponent(goal) == startComponent;
        });
}

std::size_t LevelGrid::index(GridCell cell) const
{
    return static_cast<std::size_t>(cell.y * width + cell.x);
}

GridCell LevelGrid::cellFromIndex(std::size_t value) const
{
    if (width <= 0)
    {
        return {};
    }
    return {
        static_cast<int>(value % static_cast<std::size_t>(width)),
        static_cast<int>(value / static_cast<std::size_t>(width)),
    };
}

GridCell LevelGrid::worldToCell(sf::Vector2f position) const
{
    return {
        static_cast<int>(std::floor(position.x / cellSize)),
        static_cast<int>(std::floor(position.y / cellSize)),
    };
}

sf::Vector2f LevelGrid::cellCenter(GridCell cell) const
{
    constexpr float halfCell = static_cast<float>(cellSize) * 0.5f;
    return {
        static_cast<float>(cell.x * cellSize) + halfCell,
        static_cast<float>(cell.y * cellSize) + halfCell,
    };
}

Grid::Grid(
    const TerrainCollisionMap& terrain,
    const std::vector<RampTraversalGeometry>& ramps)
{
    m_levels.reserve(terrain.levels().size());
    for (const TerrainCollisionGrid& source : terrain.levels())
    {
        if (source.width <= 0 || source.height <= 0 ||
            source.gridSize <= 0)
        {
            continue;
        }

        LevelGrid level;
        level.level = source.level;
        level.width =
            (source.width * source.gridSize + cellSize - 1) / cellSize;
        level.height =
            (source.height * source.gridSize + cellSize - 1) / cellSize;
        level.terrainWalkable.resize(
            static_cast<std::size_t>(level.width * level.height),
            false);

        for (int y = 0; y < level.height; ++y)
        {
            for (int x = 0; x < level.width; ++x)
            {
                const GridCell cell{x, y};
                const sf::Vector2f center = level.cellCenter(cell);
                const int terrainX = static_cast<int>(std::floor(
                    center.x / source.gridSize));
                const int terrainY = static_cast<int>(std::floor(
                    center.y / source.gridSize));
                level.terrainWalkable[level.index(cell)] =
                    source.isWalkable(terrainX, terrainY);
            }
        }

        // Static connectivity is calculated once. A disconnected target can
        // then be rejected before query-time collider checks make A* scan an
        // entire 8 px level in one frame.
        level.terrainComponents.resize(
            level.terrainWalkable.size(),
            -1);
        constexpr std::array<GridCell, 4> neighbors{
            GridCell{1, 0},
            GridCell{-1, 0},
            GridCell{0, 1},
            GridCell{0, -1},
        };
        int nextComponent = 0;
        std::queue<GridCell> pending;
        for (int y = 0; y < level.height; ++y)
        {
            for (int x = 0; x < level.width; ++x)
            {
                const GridCell seed{x, y};
                const std::size_t seedIndex = level.index(seed);
                if (!level.terrainWalkable[seedIndex] ||
                    level.terrainComponents[seedIndex] >= 0)
                {
                    continue;
                }

                level.terrainComponents[seedIndex] = nextComponent;
                pending.push(seed);
                while (!pending.empty())
                {
                    const GridCell current = pending.front();
                    pending.pop();
                    for (const GridCell offset : neighbors)
                    {
                        const GridCell neighbor{
                            current.x + offset.x,
                            current.y + offset.y,
                        };
                        if (!level.isTerrainWalkable(neighbor))
                        {
                            continue;
                        }
                        const std::size_t neighborIndex =
                            level.index(neighbor);
                        if (level.terrainComponents[neighborIndex] >= 0)
                        {
                            continue;
                        }
                        level.terrainComponents[neighborIndex] =
                            nextComponent;
                        pending.push(neighbor);
                    }
                }
                ++nextComponent;
            }
        }
        m_levels.push_back(std::move(level));
    }

    m_ramps.reserve(ramps.size());
    for (const RampTraversalGeometry& ramp : ramps)
    {
        const LevelGrid* lowerLevel = findLevel(ramp.lowerLevel);
        const LevelGrid* upperLevel = findLevel(ramp.lowerLevel + 1);
        if (!lowerLevel || !upperLevel)
        {
            continue;
        }

        const sf::Vector2f lowerCenter = midpoint(ramp.lowerPortal);
        const sf::Vector2f upperCenter = midpoint(ramp.upperPortal);
        const sf::Vector2f travel = normalized(
            upperCenter - lowerCenter);
        if (travel == sf::Vector2f{})
        {
            continue;
        }

        RampLink link;
        link.id = ramp.id;
        link.lower = makeEndpoint(
            *lowerLevel,
            ramp.lowerPortal,
            -travel);
        link.upper = makeEndpoint(
            *upperLevel,
            ramp.upperPortal,
            travel);
        if (!link.lower.approachCells.empty() &&
            !link.upper.approachCells.empty())
        {
            m_ramps.push_back(std::move(link));
        }
    }
}

const LevelGrid* Grid::findLevel(int level) const
{
    const auto found = std::find_if(
        m_levels.begin(),
        m_levels.end(),
        [level](const LevelGrid& candidate)
        {
            return candidate.level == level;
        });
    return found != m_levels.end() ? &*found : nullptr;
}

const RampLink* Grid::findRamp(RampId ramp) const
{
    const auto found = std::find_if(
        m_ramps.begin(),
        m_ramps.end(),
        [ramp](const RampLink& link)
        {
            return link.id == ramp;
        });
    return found != m_ramps.end() ? &*found : nullptr;
}

const std::vector<RampLink>& Grid::ramps() const
{
    return m_ramps;
}

RouteAnchor Grid::routeAnchor(
    sf::Vector2f position,
    int effectiveLevel,
    std::optional<RampId> activeRamp) const
{
    RouteAnchor result;
    result.level = effectiveLevel;
    result.position = position;
    if (activeRamp)
    {
        if (const RampLink* ramp = findRamp(*activeRamp))
        {
            const RampEndpoint& endpoint =
                effectiveLevel == ramp->lower.level
                    ? ramp->upper
                    : ramp->lower;
            result.level = endpoint.level;
            result.position = endpoint.exitPosition;
        }
    }
    if (const LevelGrid* level = findLevel(result.level))
    {
        result.cell = level->worldToCell(result.position);
    }
    return result;
}

RampRoute Grid::findRampRoute(
    const RouteAnchor& start,
    int targetLevel,
    const std::vector<GridCell>& targetGoals,
    const std::vector<RampCostOverride>& rampCostOverrides,
    RampRoutePolicy policy) const
{
    RampRoute result;
    const LevelGrid* startGrid = findLevel(start.level);
    const LevelGrid* targetGrid = findLevel(targetLevel);
    if (!startGrid || !targetGrid || targetGoals.empty())
    {
        return result;
    }

    const int startComponent = startGrid->terrainComponent(start.cell);
    std::vector<int> targetComponents;
    for (const GridCell goal : targetGoals)
    {
        const int component = targetGrid->terrainComponent(goal);
        if (component >= 0 &&
            std::find(
                targetComponents.begin(),
                targetComponents.end(),
                component) == targetComponents.end())
        {
            targetComponents.push_back(component);
        }
    }
    if (startComponent < 0 || targetComponents.empty())
    {
        return result;
    }

    const auto distanceToGoals =
        [targetGrid, &targetGoals](sf::Vector2f position)
    {
        float nearest = std::numeric_limits<float>::max();
        for (const GridCell goal : targetGoals)
        {
            nearest = std::min(
                nearest,
                distance(position, targetGrid->cellCenter(goal)));
        }
        return nearest;
    };
    if (start.level == targetLevel &&
        policy == RampRoutePolicy::AllowDirect &&
        containsComponent(targetComponents, startComponent))
    {
        result.found = true;
        result.estimatedCost = distanceToGoals(start.position);
        return result;
    }

if (start.level == targetLevel &&
        policy == RampRoutePolicy::RequireTraversal)
    {
        return findSameLevelRampDetour(
            m_ramps,
            start,
            targetLevel,
            *targetGrid,
            targetGoals,
            startComponent,
            targetComponents,
            rampCostOverrides);
    }

    const std::size_t nodeCount = m_ramps.size() * 2;
    if (nodeCount == 0)
    {
        return result;
    }
const auto endpointAt = [this](std::size_t node)
        -> const RampEndpoint&
    {
        const RampLink& ramp = m_ramps[node / 2];
        return node % 2 == 0 ? ramp.lower : ramp.upper;
    };

    const float unreachable = std::numeric_limits<float>::max();
    std::vector<float> costs(nodeCount, unreachable);
    std::vector<int> previous(nodeCount, -1);
    std::vector<bool> visited(nodeCount, false);
for (std::size_t node = 0; node < nodeCount; ++node)
    {
        const RampEndpoint& endpoint = endpointAt(node);
        if (endpoint.level == start.level &&
            containsComponent(
                endpoint.terrainComponents,
                startComponent))
        {
            costs[node] =
                distance(
                    start.position,
                    endpoint.exitPosition) +
                rampCongestionCost(
                    rampCostOverrides,
                    m_ramps[node / 2].id);
        }
    }

    float bestGoalCost = unreachable;
    int bestGoalNode = -1;
    for (std::size_t iteration = 0;
         iteration < nodeCount;
         ++iteration)
    {
        std::size_t current = nodeCount;
        float currentCost = unreachable;
        for (std::size_t node = 0; node < nodeCount; ++node)
        {
            if (!visited[node] && costs[node] < currentCost)
            {
                current = node;
                currentCost = costs[node];
            }
        }
        if (current == nodeCount || currentCost >= bestGoalCost)
        {
            break;
        }
        visited[current] = true;

        const RampEndpoint& currentEndpoint = endpointAt(current);
        if (currentEndpoint.level == targetLevel &&
            sharesComponent(
                currentEndpoint.terrainComponents,
                targetComponents))
        {
            const float candidateGoalCost = currentCost +
                distanceToGoals(currentEndpoint.exitPosition);
            if (candidateGoalCost < bestGoalCost)
            {
                bestGoalCost = candidateGoalCost;
                bestGoalNode = static_cast<int>(current);
            }
        }

for (std::size_t neighbor = 0;
             neighbor < nodeCount;
             ++neighbor)
        {
            if (neighbor == current || visited[neighbor])
            {
                continue;
            }
            const RampEndpoint& neighborEndpoint =
                endpointAt(neighbor);
            const bool sameRamp =
                current / 2 == neighbor / 2;
            const bool connectedOnLevel =
                currentEndpoint.level == neighborEndpoint.level &&
                sharesComponent(
                    currentEndpoint.terrainComponents,
                    neighborEndpoint.terrainComponents);
            if (!sameRamp && !connectedOnLevel)
            {
                continue;
            }

            const float candidateCost = currentCost + distance(
                currentEndpoint.exitPosition,
                neighborEndpoint.exitPosition) +
                (sameRamp
                     ? 0.0f
                     : rampCongestionCost(
                           rampCostOverrides,
                           m_ramps[neighbor / 2].id));
            if (candidateCost < costs[neighbor])
            {
                costs[neighbor] = candidateCost;
                previous[neighbor] = static_cast<int>(current);
            }
        }
    }

    if (bestGoalNode < 0)
    {
        return result;
    }

    std::vector<int> nodePath;
    for (int node = bestGoalNode;
         node >= 0;
         node = previous[static_cast<std::size_t>(node)])
    {
        nodePath.push_back(node);
    }
    std::reverse(nodePath.begin(), nodePath.end());
    for (std::size_t index = 1; index < nodePath.size(); ++index)
    {
        const std::size_t from =
            static_cast<std::size_t>(nodePath[index - 1]);
        const std::size_t to =
            static_cast<std::size_t>(nodePath[index]);
        if (from / 2 == to / 2 && from % 2 != to % 2)
        {
            result.steps.push_back(
                {
                    m_ramps[from / 2].id,
                    from % 2 == 0
                        ? RampEndpointSide::Lower
                        : RampEndpointSide::Upper,
                });
        }
    }
    result.found = true;
    result.estimatedCost = bestGoalCost;
    return result;
}

}
