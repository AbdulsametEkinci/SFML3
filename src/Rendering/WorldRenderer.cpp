#include "WorldRenderer.hpp"

#include "SfmlDrawExecutor.hpp"

#include <iostream>

namespace Rendering
{
bool WorldRenderer::initialize(
    const MapRuntime& map,
    const LdtkVisualScene& visualScene)
{
    m_initialized = false;
    if (!m_textures.loadRequired(visualScene))
    {
        return false;
    }

    m_world = PreparedRenderWorldBuilder{}.build(map, visualScene);
    m_gridSize = map.gridSize;

    if (!m_world.terrain.unsupportedCells.empty() ||
        !m_world.terrain.unattachedBands.empty())
    {
        std::cerr << "[WorldRenderer] Invalid terrain layout: unsupportedCells="
                  << m_world.terrain.unsupportedCells.size()
                  << " unattachedBands=" << m_world.terrain.unattachedBands.size() << "\n";
        return false;
    }
    if (!m_world.visuals.unassignedTiles.empty())
    {
        std::cerr << "[WorldRenderer] Unassigned visual tiles="
                  << m_world.visuals.unassignedTiles.size() << "\n";
        return false;
    }

    std::cout << "[WorldRenderer] baseTiles=" << m_world.visuals.baseTiles.size()
              << " wallBands=" << m_world.terrain.wallBands.size() << "\n";
    for (const WallBand& band : m_world.terrain.wallBands)
    {
        std::cout << "[WallBand] w[" << band.id << "] level=" << band.sourceLevel
                  << " row=" << band.wallRow
                  << " offsetY=" << band.boundary.y
                  << " walls=" << band.wallCells.size()
                  << " intGrids=" << band.intGridCells.size() << "\n";
    }
    m_initialized = true;
    return true;
}

void WorldRenderer::draw(
    sf::RenderTarget& target,
    const std::vector<RenderActor>& actors) const
{
    if (!m_initialized)
    {
        return;
    }

    SfmlDrawExecutor{}.execute(target, buildPlan(actors), m_textures);
}

void WorldRenderer::drawDebug(
    sf::RenderTarget& target,
    const std::vector<RenderActor>& actors) const
{
    if (!m_initialized)
    {
        return;
    }

    WorldDebugRenderer{}.draw(target, m_world.terrain, actors);
}

FrameRenderPlan WorldRenderer::buildPlan(
    const std::vector<RenderActor>& actors) const
{
    if (!m_initialized)
    {
        return {};
    }
    return FrameRenderPlanner{}.build(
        m_world.terrain,
        m_world.visuals,
        actors,
        m_gridSize);
}

const TerrainSortLayout& WorldRenderer::layout() const
{
    return m_world.terrain;
}

const TerrainVisualPartition& WorldRenderer::partition() const
{
    return m_world.visuals;
}
}
