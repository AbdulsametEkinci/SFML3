#pragma once

#include "RoutePlanner.hpp"
#include "HierarchicalRoutePlanner.hpp"
#include "../Entity/NavigationAgentComponent.hpp"
#include "../Physics/CollisionBody.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../Physics/RampCorridorEvaluator.hpp"

#include <optional>

namespace Navigation
{
    // Bridges generic A* with the current physics snapshot and owns path
    // following math. It does not choose gameplay targets or interaction goals.
    class System
    {
    public:
        System();

        void beginFrame(const CollisionWorld& collisionWorld);

        // Runtime-tunable max nodes spread across all searches per frame. Defaults
        // to the historical constant used to bound pathfinding frame cost.
        void setPathfindingNodesPerFrame(std::size_t nodes);

        [[nodiscard]] RouteSearchStatus plan(
            const Grid& grid,
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            const RouteRequest& request,
            NavigationAgentComponent& agent,
            float dt);

        [[nodiscard]] bool settleActiveRamp(
            const Grid& grid,
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            NavigationAgentComponent& agent,
            float dt);

        [[nodiscard]] RouteSearchStatus planRampApproach(
            const Grid& grid,
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            const RouteRequest& request,
            NavigationAgentComponent& agent,
            RampRoute rampRoute);

        [[nodiscard]] RouteSearchStatus planLocal(
            const Grid& grid,
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            const RouteRequest& request,
            NavigationAgentComponent& agent,
            float* outWorldCost = nullptr);

        void transitionRouteStage(
            EntityId agentId,
            NavigationAgentComponent& agent,
            NavigationRouteStage stage);

        void beginRampTraversal(
            const CollisionBodyView& agentBody,
            const RampLink& ramp,
            bool exitUpper,
            NavigationAgentComponent& agent);

        [[nodiscard]] sf::Vector2f movementDirection(
            NavigationAgentComponent& agent,
            sf::Vector2f position,
            float movementSpeed,
            float dt) const;

        [[nodiscard]] bool nextWaypointIsTraversable(
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            const NavigationAgentComponent& agent) const;

        void cancel(EntityId agent);
        void clear();

        // Helper to check if normal target A* is allowed based on ramp state.
        // Normal target A* is allowed when:
        //   - No physics overlap with any ramp (!agentBody.activeRampId)
        //   - No footprint overlap with selected ramp
        //   (per the fundamental invariant in DYNAMIC_MULTI_LEVEL_PATHFINDING_REFACTOR_PLAN.md)
        [[nodiscard]] bool isNormalTargetAllowed(
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            const NavigationAgentComponent& agent) const;

    private:
        [[nodiscard]] bool prepareDestination(
            const Grid& grid,
            const CollisionBodyView& agentBody,
            const RouteRequest& request,
            NavigationAgentComponent& agent);
        [[nodiscard]] RouteSearchStatus continueActiveRamp(
            const Grid& grid,
            const CollisionBodyView& agentBody,
            int effectiveLevel,
            NavigationAgentComponent& agent,
            float dt);
        [[nodiscard]] std::optional<RouteSearchStatus>
        continueRampTransition(
            const Grid& grid,
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            NavigationAgentComponent& agent,
            float dt);
        [[nodiscard]] RampRoute selectRampRoute(
            const Grid& grid,
            const RouteAnchor& start,
            const RouteRequest& request,
            sf::Vector2f agentPosition,
            NavigationAgentComponent& agent) const;
        [[nodiscard]] std::optional<RouteSearchStatus>
        planDirectDestinationOrChooseDetour(
            const Grid& grid,
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            const RouteRequest& request,
            const RouteAnchor& start,
            NavigationAgentComponent& agent,
            RampRoute& rampRoute);
        [[nodiscard]] std::optional<RouteSearchStatus>
        validateRampRouteCandidate(
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            const RouteRequest& request,
            const RouteAnchor& start,
            const RampRoute& rampRoute,
            NavigationAgentComponent& agent);
        void refreshRampOverrides(
            const Grid& grid,
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            NavigationAgentComponent& agent);
        [[nodiscard]] bool recoverStrandedRampContact(
            const Grid& grid,
            const CollisionWorld& collisionWorld,
            const CollisionBodyView& agentBody,
            int effectiveLevel,
            NavigationAgentComponent& agent);

        [[nodiscard]] const RampLink* ensureActiveRampCommitted(
            const Grid& grid,
            const CollisionBodyView& agentBody,
            int effectiveLevel,
            NavigationAgentComponent& agent);

        RoutePlanner m_routePlanner;
        HierarchicalRoutePlanner m_hierarchicalPlanner;
        RampCorridorEvaluator m_rampEvaluator;
        std::size_t m_pathfindingNodesPerFrame = 256;
    };
}
