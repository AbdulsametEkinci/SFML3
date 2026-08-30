#pragma once

#include "NavigationGrid.hpp"
#include "NavigationTypes.hpp"
#include "RoutePlanner.hpp"

#include "../Physics/CollisionBody.hpp"
#include "../Physics/CollisionWorld.hpp"

namespace Navigation
{
// Builds one bounded portal candidate selected by Grid, then validates its
// future same-level legs from the target side with the shared resumable A*.
// The current actor-to-first-ramp leg remains NavigationSystem's live path.
class HierarchicalRoutePlanner
{
public:
    explicit HierarchicalRoutePlanner(RoutePlanner& routePlanner);

    void setGrid(const Grid& grid);

    [[nodiscard]] RouteCandidate buildCandidate(
        const RouteAnchor& start,
        const RouteRequest& request,
        const RampRoute& rampRoute,
        const CollisionBodyView& agentBody) const;

    [[nodiscard]] RouteSearchStatus validateNextLeg(
        RouteCandidate& candidate,
        const CollisionWorld& collisionWorld,
        const CollisionBodyView& agentBody,
        const RouteRequest& destinationRequest) const;

    [[nodiscard]] bool isCandidateReady(
        const RouteCandidate& candidate) const;

private:
    [[nodiscard]] LocalRouteLeg makeLocalLeg(
        int level,
        sf::Vector2f startPosition,
        const std::vector<GridCell>& goals,
        std::optional<RampId> rejectionRamp,
        RampBlockedZone rejectionZone) const;

    [[nodiscard]] RampRouteLeg makeRampLeg(
        const RampLink& ramp,
        RampEndpointSide entranceSide) const;

    const Grid* m_grid = nullptr;
    RoutePlanner& m_routePlanner;
};
}
