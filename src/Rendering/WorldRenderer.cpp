#include "WorldRenderer.hpp"

#include <utility>

namespace Rendering
{
bool WorldRenderer::initialize(RenderScene scene)
{
    m_scene = std::move(scene);
    if (!m_textures.loadRequiredTextures(m_scene))
    {
        return false;
    }

    m_commandExecutor.prepareTerrainBatches(m_scene);
    return true;
}

void WorldRenderer::draw(
    sf::RenderTarget& target,
    const Presentation::RenderSnapshot& snapshot,
    float animationTime) const
{
    const RenderQueue queue = RenderQueueBuilder{}.build(m_scene, snapshot);
    const RampMaskBits rampMaskBits =
        m_rampStencilPass.prepare(target, queue);
    m_commandExecutor.draw(
        target,
        queue,
        m_scene,
        m_textures,
        rampMaskBits,
        animationTime);
}

int WorldRenderer::pixelWidth() const
{
    return m_scene.pixelWidth;
}

int WorldRenderer::pixelHeight() const
{
    return m_scene.pixelHeight;
}

const RenderScene& WorldRenderer::scene() const
{
    return m_scene;
}

RenderScene& WorldRenderer::sceneMut()
{
    return m_scene;
}
}
