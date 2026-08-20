#pragma once

#include "RenderScene.hpp"
#include "../Map/MapRuntime.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <vector>

namespace Rendering
{
struct ShorelineFoamPattern
{
    int tilesetUid = -1;
    int tileSize = 0;
    int renderLevel = 0;
    sf::Vector2i sourceOrigin;
    sf::Vector2f layerOffset;
};

enum class ShorelineEdgeKind
{
    Ground,
    WallGroup
};

struct ShorelineEdgeCell
{
    GridCell cell;
    ShorelineEdgeKind kind = ShorelineEdgeKind::Ground;
};

class ShorelineFoamBuilder
{
public:
    [[nodiscard]] std::vector<ShorelineEdgeCell> findEdgeCells(
        const MapRuntime& map) const;
    [[nodiscard]] std::vector<TerrainTileVisual> build(
        const MapRuntime& map,
        const ShorelineFoamPattern& pattern,
        std::size_t& stableOrder) const;
};
}
