#pragma once

#include "RenderPlan.hpp"
#include "TextureStore.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

namespace Rendering
{
class SfmlDrawExecutor
{
public:
    void execute(
        sf::RenderTarget& target,
        const FrameRenderPlan& plan,
        const TextureStore& textures) const;

private:
    void drawTile(
        sf::RenderTarget& target,
        const VisualTile& tile,
        const TextureStore& textures) const;
    void drawEntityPart(
        sf::RenderTarget& target,
        const EntityRenderPart& part,
        const TextureStore& textures) const;
};
}
