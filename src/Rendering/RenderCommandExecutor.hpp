#pragma once

#include "RampStencilPass.hpp"

namespace Rendering
{
class WorldTextureStore;

class RenderCommandExecutor
{
public:
    void draw(
        sf::RenderTarget& target,
        const RenderQueue& queue,
        const WorldTextureStore& textures,
        const RampMaskBits& rampMaskBits,
        float animationTime) const;
};
}
