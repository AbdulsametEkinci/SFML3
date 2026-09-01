#pragma once

#include "CollisionWorld.hpp"
#include "RampAvailability.hpp"
#include "../World/WorldGeometry.hpp"

// Dynamic ramp congestion classification. Static terrain legality and portal
// connectivity belong to navigation topology/local A*; this evaluator only
// reports runtime entities occupying the approach, corridor, or exit. Keeping
// those concerns separate prevents authored helper/overlay cells around a
// valid portal from being mistaken for a busy ramp.
// Stateless evaluator: probes one agent identity against current collision
// bodies without mutating shared ramp or terrain state.
class RampCorridorEvaluator
{
public:
    [[nodiscard]] RampBlockage evaluate(
        const CollisionWorld& world,
        const CollisionBodyView& agent,
        const RampTraversalGeometry& ramp,
        RampTraversalDirection direction,
        EntityId ignoredOccupant) const;
};
