#pragma once

#include "RampStencilPass.hpp"
#include "RenderCommandExecutor.hpp"
#include "RenderScene.hpp"
#include "WorldTextureStore.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

namespace Rendering
{
class WorldRenderer
{
public:
    [[nodiscard]] bool initialize(RenderScene scene);

    void draw(
        sf::RenderTarget& target,
        const Presentation::RenderSnapshot& snapshot,
        float animationTime) const;

    [[nodiscard]] int pixelWidth() const;
    [[nodiscard]] int pixelHeight() const;
    [[nodiscard]] const RenderScene& scene() const;
    [[nodiscard]] RenderScene& sceneMut();

private:
    RenderScene m_scene;
    WorldTextureStore m_textures;
    RampStencilPass m_rampStencilPass;
    RenderCommandExecutor m_commandExecutor;
};
}
