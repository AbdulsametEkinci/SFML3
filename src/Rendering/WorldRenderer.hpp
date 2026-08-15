#pragma once

#include "FrameRenderPlanner.hpp"
#include "PreparedRenderWorld.hpp"
#include "TextureStore.hpp"
#include "WorldDebugRenderer.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <vector>

namespace Rendering
{
class WorldRenderer
{
public:
    [[nodiscard]] bool initialize(
        const MapRuntime& map,
        const LdtkVisualScene& visualScene);

    void draw(
        sf::RenderTarget& target,
        const std::vector<RenderActor>& actors) const;

    void drawDebug(
        sf::RenderTarget& target,
        const std::vector<RenderActor>& actors) const;

    [[nodiscard]] FrameRenderPlan buildPlan(
        const std::vector<RenderActor>& actors) const;

    [[nodiscard]] const TerrainSortLayout& layout() const;
    [[nodiscard]] const TerrainVisualPartition& partition() const;

private:
    TextureStore m_textures;
    PreparedRenderWorld m_world;
    int m_gridSize = 64;
    bool m_initialized = false;
};
}
