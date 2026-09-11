#pragma once

#include "Collider.hpp"

// Outgoing, direction-independent reach used to initiate entity interactions.
// The target contributes its authored InteractionArea; this component belongs
// only to the actor that is trying to interact.
struct InteractRangeComponent
{
    EllipseCollider area;
};
