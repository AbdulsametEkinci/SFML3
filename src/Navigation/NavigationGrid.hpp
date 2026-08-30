#pragma once

#include "NavigationTypes.hpp"
#include "../World/TerrainCollisionMap.hpp"
#include "../World/WorldGeometry.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <vector>

namespace Navigation
{
inline constexpr int cellSize = 8;

struct LevelGrid
{
    int level = 0;
    int width = 0;
    int height = 0;
    std::vector<bool> terrainWalkable;
    std::vector<int> terrainComponents;

    [[nodiscard]] bool inside(GridCell cell) const;
    [[nodiscard]] bool isTerrainWalkable(GridCell cell) const;
    [[nodiscard]] int terrainComponent(GridCell cell) const;
    [[nodiscard]] bool hasConnectedGoal(
        GridCell start,
        const std::vector<GridCell>& goals) const;
    [[nodiscard]] std::size_t index(GridCell cell) const;
    [[nodiscard]] GridCell cellFromIndex(std::size_t index) const;
    [[nodiscard]] GridCell worldToCell(sf::Vector2f position) const;
    [[nodiscard]] sf::Vector2f cellCenter(GridCell cell) const;
};

struct RampEndpoint
{
    int level = 0;
    sf::Vector2f portalCenter;
    sf::Vector2f outwardDirection;
    sf::Vector2f outwardNormal;
    sf::Vector2f exitPosition;
    std::vector<GridCell> approachCells;
    std::vector<int> terrainComponents;
};

struct RampLink
{
    RampId id;
    RampEndpoint lower;
    RampEndpoint upper;
};

// Immutable 8px terrain and ramp-portal topology. Its graph query only
// chooses statically connected level/ramp chains; exact paths and dynamic
// entity/building occupancy remain query-time RoutePlanner concerns.
class Grid
{
public:
    Grid() = default;
    Grid(
        const TerrainCollisionMap& terrain,
        const std::vector<RampTraversalGeometry>& ramps);

[[nodiscard]] const LevelGrid* findLevel(int level) const;
    [[nodiscard]] const RampLink* findRamp(RampId ramp) const;
    // Live ramp set (id + authored endpoints) used by congestion probes and
    // route-stage orchestration. Geometry lives in physics.
    [[nodiscard]] const std::vector<RampLink>& ramps() const;
    [[nodiscard]] RouteAnchor routeAnchor(
        sf::Vector2f position,
        int effectiveLevel,
        std::optional<RampId> activeRamp) const;
    [[nodiscard]] RampRoute findRampRoute(
        const RouteAnchor& start,
        int targetLevel,
        const std::vector<GridCell>& targetGoals,
        const std::vector<RampCostOverride>& rampCostOverrides = {},
        RampRoutePolicy policy =
            RampRoutePolicy::AllowDirect) const;

private:
    std::vector<LevelGrid> m_levels;
    std::vector<RampLink> m_ramps;
};
}
