#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Map/MapRuntime.hpp"

#include <vector>

class RampTraversalStateMachine
{
public:
    explicit RampTraversalStateMachine(
        const std::vector<RampGeometry>& ramps);

    [[nodiscard]] const RampGeometry* rampForMove(
        const BaseEntity& entity,
        sf::Vector2f candidatePosition) const;
    [[nodiscard]] const RampGeometry* activeRampForEntity(
        const BaseEntity& entity) const;

    void positionAccepted(
        BaseEntity& entity,
        sf::Vector2f previousPosition) const;

private:
    [[nodiscard]] const RampGeometry* findEntryRamp(
        const BaseEntity& entity,
        sf::Vector2f fromPosition,
        sf::Vector2f toPosition) const;

    const std::vector<RampGeometry>& m_ramps;
};
