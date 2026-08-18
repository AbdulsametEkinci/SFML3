#pragma once

#include "Collider.hpp"

#include <vector>

// Target-owned gameplay geometry. Unlike physical colliders, this area does
// not block movement; actions such as attack and interact query it.
struct InteractionArea
{
    std::vector<RectangleCollider> cells;
};
