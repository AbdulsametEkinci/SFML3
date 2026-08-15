#pragma once

#include "LdtkVisualScene.hpp"
#include "TerrainSortLayout.hpp"

#include "../Entity/BaseEntity.hpp"

#include <cstddef>
#include <map>
#include <vector>

namespace Rendering
{
struct RenderActor
{
    const BaseEntity* entity = nullptr;
    const EntityVisual* visual = nullptr;
    std::size_t stableOrder = 0;
};

enum class EntityRenderPartKind
{
    Upper,
    Lower
};

// A first-class sortable visual. localSortOffset is the lowest point of this
// clipped sprite part; sortPoint is the same offset transformed to world space.
struct EntityRenderPart
{
    RenderActor actor;
    EntityRenderPartKind kind = EntityRenderPartKind::Upper;
    sf::IntRect sourceRect;
    sf::Vector2f drawOffset;
    sf::Vector2f drawPosition;
    sf::Vector2f localSortOffset;
    sf::Vector2f sortPoint;
};

enum class DrawCommandKind
{
    Tile,
    Entity
};

struct DrawCommand
{
    DrawCommandKind kind = DrawCommandKind::Tile;
    const VisualTile* tile = nullptr;
    EntityRenderPart entityPart;
};

struct WallBandVisuals
{
    std::vector<const VisualTile*> wallTiles;
    std::vector<const VisualTile*> intGridTiles;
};

struct TerrainVisualPartition
{
    std::vector<const VisualTile*> baseTiles;
    std::map<WallBandId, WallBandVisuals> tilesByBand;
    std::vector<const VisualTile*> unassignedTiles;
};

struct FrameRenderPlan
{
    std::vector<DrawCommand> commands;
    std::vector<RenderActor> unresolvedActors;
};
}
