#pragma once

#include "Collider.hpp"

#include <optional>

struct CollisionComponent
{
    std::optional<EllipseCollider> ellipse;
    std::optional<TileMaskCollider> tileMask;
};
