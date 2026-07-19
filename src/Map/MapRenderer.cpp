#include "MapRenderer.hpp"

#include "MapDebugRenderer.hpp"
#include "RenderPlan.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <vector>

namespace
{
void drawTile(sf::RenderTarget& target, const TextureManager& textures, const VisualTile& tile)
{
    const sf::Texture* texture = textures.get(tile.tilesetUid);
    if (!texture)
    {
        return;
    }

    sf::Sprite sprite(*texture, tile.textureRect);
    sprite.setPosition(tile.position);
    target.draw(sprite);
}

void drawPackage(
    sf::RenderTarget& target,
    const TextureManager& textures,
    const OccluderGroup& package,
    const MapRender::RenderPlan& plan,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities)
{
    for (const MapRender::PackageDrawCommand& command : plan.packageCommandsFor(package, staticEntities))
    {
        switch (command.kind)
        {
        case MapRender::PackageDrawCommandKind::Tile:
            if (command.tile)
            {
                drawTile(target, textures, *command.tile);
            }
            break;
        case MapRender::PackageDrawCommandKind::StaticEntity:
            if (command.staticEntity)
            {
                command.staticEntity->draw(target);
            }
            break;
        }
    }
}
}

void MapRenderer::draw(
    sf::RenderTarget& target,
    const MapRuntime& map,
    const TextureManager& textures,
    const Hero& hero,
    const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
    bool debugOverlay) const
{
    const std::vector<MapRender::DynamicDrawActor> dynamicActors = {
        {&hero, hero.currentLevel, hero.getSortY(), 0},
    };
    const MapRender::RenderPlan plan =
        MapRender::RenderPlan::build(map, staticEntities, dynamicActors, hero.currentLevel);

    for (const TerrainLevel& level : map.levels)
    {
        for (const VisualTile& tile : level.visualTiles)
        {
            if (plan.ownsTile(tile))
            {
                continue;
            }

            drawTile(target, textures, tile);
        }
    }

    for (const MapRender::DrawCommand& command : plan.commands())
    {
        switch (command.kind)
        {
        case MapRender::DrawCommandKind::Package:
            if (command.package)
            {
                drawPackage(target, textures, *command.package, plan, staticEntities);
            }
            break;
        case MapRender::DrawCommandKind::StaticEntity:
            if (command.staticEntity)
            {
                command.staticEntity->draw(target);
            }
            break;
        case MapRender::DrawCommandKind::DynamicEntity:
            if (command.dynamicEntity)
            {
                command.dynamicEntity->draw(target);
            }
            break;
        }
    }

    if (debugOverlay)
    {
        MapDebugRenderer::draw(target, map, hero, staticEntities);
    }
}
