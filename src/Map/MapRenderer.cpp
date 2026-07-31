#include "MapRenderer.hpp"

#include "MapDebugRenderer.hpp"
#include "RenderPlanner.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <vector>

namespace
{
void drawTile(sf::RenderTarget& target, const TextureManager& textures, const VisualTile& tile)
{
    std::shared_ptr<const sf::Texture> texture = textures.get(tile.tilesetUid);
    if (!texture)
    {
        return;
    }

    sf::Sprite sprite(*texture, tile.textureRect);
    sprite.setPosition(tile.position);
    target.draw(sprite);
}

void drawOccluder(
    sf::RenderTarget& target,
    const TextureManager& textures,
    const OccluderGroup& group,
    const MapRender::RenderPlan& plan)
{
    for (const VisualTile* tile : plan.tilesFor(group))
    {
        if (tile)
        {
            drawTile(target, textures, *tile);
        }
    }
}
}

void MapRenderer::draw(
    sf::RenderTarget& target,
    const MapRuntime& map,
    const TextureManager& textures,
    int contextLevel,
    const BaseEntity& focusEntity,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const std::vector<MapRender::RenderActor>& renderActors,
    bool debugOverlay) const
{
    const MapRender::RenderScene scene{map, renderActors};
    const MapRender::RenderPlanner planner;
    const MapRender::RenderPlan plan = planner.build(scene);

    for (const VisualTile* tile : plan.backgroundTiles())
    {
        if (tile)
        {
            drawTile(target, textures, *tile);
        }
    }

    for (const MapRender::DrawCommand& command : plan.commands())
    {
        switch (command.kind)
        {
        case MapRender::DrawCommandKind::Occluder:
            if (command.occluder)
            {
                drawOccluder(target, textures, *command.occluder, plan);
            }
            break;
        case MapRender::DrawCommandKind::Tile:
            if (command.tile)
            {
                drawTile(target, textures, *command.tile);
            }
            break;
        case MapRender::DrawCommandKind::Entity:
            if (command.entity)
            {
                command.entity->draw(target);
            }
            break;
        }
    }

    if (debugOverlay)
    {
        MapDebugRenderer::draw(target, map, focusEntity, contextLevel, sceneEntities);
    }
}
