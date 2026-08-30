#pragma once

#include "CollisionBody.hpp"
#include "../World/WorldGeometry.hpp"

#include <vector>

class RampTraversalStateMachine
{
public:
    explicit RampTraversalStateMachine(
        const std::vector<RampTraversalGeometry>& ramps);

    [[nodiscard]] const RampTraversalGeometry* rampForMove(
        const CollisionBodyView& body,
        sf::Vector2f candidatePosition) const;
    [[nodiscard]] const RampTraversalGeometry* activeRampForBody(
        const CollisionBodyView& body) const;
    [[nodiscard]] const RampTraversalGeometry* rampById(
        RampId id) const;
    // Static navigation uses this query to keep ordinary same-level A* paths
    // out of ramp corridors. Entering a ramp is a portal-route decision, not
    // a normal grid-cell transition.
    [[nodiscard]] bool overlapsRamp(
        const CollisionBodyView& body,
        sf::Vector2f position) const;
    // Runtime traversal completion needs a geometric answer for the selected
    // ramp, independent from nearby ramps and from the body's current level.
    [[nodiscard]] bool overlapsRamp(
        const CollisionBodyView& body,
        sf::Vector2f position,
        RampId ramp) const;
    [[nodiscard]] RampTransition transitionAfterAccepted(
        const CollisionBodyView& body,
        sf::Vector2f acceptedPosition) const;

private:
    [[nodiscard]] const RampTraversalGeometry* findEntryRamp(
        const CollisionBodyView& body,
        sf::Vector2f fromPosition,
        sf::Vector2f toPosition) const;

    const std::vector<RampTraversalGeometry>& m_ramps;
};
