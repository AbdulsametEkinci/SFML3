#pragma once

#include "RenderQueue.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <map>

namespace Rendering
{
using RampMaskBits =
    std::map<const RenderRampGeometry*, unsigned int>;

class RampStencilPass
{
public:
    [[nodiscard]] RampMaskBits prepare(
        sf::RenderTarget& target,
        const RenderQueue& queue,
        const RenderScene& scene) const;
};
}
