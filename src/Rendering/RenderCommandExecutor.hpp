#pragma once

#include "RampStencilPass.hpp"

#include <SFML/Graphics/Vertex.hpp>
#include <SFML/Graphics/VertexBuffer.hpp>

#include <vector>

namespace Rendering
{
class WorldTextureStore;

class RenderCommandExecutor
{
public:
    void prepareTerrainBatches(const RenderScene& scene);

    void draw(
        sf::RenderTarget& target,
        const RenderQueue& queue,
        const RenderScene& scene,
        const WorldTextureStore& textures,
        const RampMaskBits& rampMaskBits,
        const sf::FloatRect& visibleBounds,
        float animationTime) const;

private:
    struct TerrainBatch
    {
        int level = 0;
        int tilesetUid = -1;
        sf::FloatRect worldBounds;
        std::vector<const TerrainTileVisual*> tiles;
        std::vector<sf::Vertex> vertices;
        std::vector<sf::IntRect> sampledSourceRects;
        bool animated = false;
        bool vertexBufferReady = false;
        sf::VertexBuffer vertexBuffer;
    };

    static void appendTerrainTile(
        TerrainBatch& batch,
        const TerrainTileVisual& tile);
    static void updateTerrainTextureCoordinates(
        TerrainBatch& batch,
        std::size_t tileIndex,
        const sf::IntRect& sourceRect);
    void drawTerrainBatch(
        sf::RenderTarget& target,
        TerrainBatch& batch,
        const WorldTextureStore& textures,
        float animationTime) const;

    mutable std::vector<TerrainBatch> m_terrainBatches;
};
}
