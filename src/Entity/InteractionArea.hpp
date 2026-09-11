#pragma once

#include "AreaOrientationPolicy.hpp"
#include "Collider.hpp"

#include <vector>

// Non-physical gameplay geometry. The owner decides whether an instance is a
// target Interaction_Range or a source Attack_Range; neither blocks movement.
struct InteractionArea
{
    std::vector<RectangleCollider> cells;
    AreaOrientationPolicy orientation = AreaOrientationPolicy::Fixed;
};

// Incoming combat geometry (hurtbox). Kept as a distinct component so work,
// deposit and construction reach can never accidentally enlarge damage reach.
struct DamageAreaComponent
{
    InteractionArea area;
};
