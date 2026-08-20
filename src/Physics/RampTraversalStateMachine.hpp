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
