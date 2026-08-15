#pragma once

#include "RenderPlan.hpp"
#include "TerrainSortLayout.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <vector>

namespace Rendering
{
// Draws the gameplay geometry that participates in collision and sorting.
// This renderer never owns or changes gameplay state; it is an F3-only view
// over the same actors and terrain layout used by the frame renderer.
class WorldDebugRenderer
{
public:
    void draw(
        sf::RenderTarget& target,
        const TerrainSortLayout& layout,
        const std::vector<RenderActor>& actors) const;
};
}
