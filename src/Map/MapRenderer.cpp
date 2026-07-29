#include "MapRenderer.hpp"

#include "MapDebugRenderer.hpp"
#include "RenderPlanner.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <set>
#include <vector>

namespace
{
struct PreparedRenderSceneEntities
{
    std::vector<const BaseEntity*> packageableSceneEntities;
};

std::set<const BaseEntity*> collectDynamicSceneEntities(
    const std::vector<MapRender::DynamicDrawActor>& dynamicActors)
{
    std::set<const BaseEntity*> dynamicSceneEntitySet;
    for (const MapRender::DynamicDrawActor& actor : dynamicActors)
    {
        if (actor.entity)
        {
            dynamicSceneEntitySet.insert(actor.entity);
        }
    }

    return dynamicSceneEntitySet;
}

PreparedRenderSceneEntities prepareRenderSceneEntities(
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const std::vector<MapRender::DynamicDrawActor>& dynamicActors)
{
    const std::set<const BaseEntity*> dynamicSceneEntitySet = collectDynamicSceneEntities(dynamicActors);

    PreparedRenderSceneEntities prepared;
    prepared.packageableSceneEntities.reserve(sceneEntities.size());
    for (const std::unique_ptr<BaseEntity>& entity : sceneEntities)
    {
        if (!entity || dynamicSceneEntitySet.find(entity.get()) != dynamicSceneEntitySet.end())
        {
            continue;
        }

        prepared.packageableSceneEntities.push_back(entity.get());
    }

    return prepared;
}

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

void drawPackage(
    sf::RenderTarget& target,
    const TextureManager& textures,
    const OccluderGroup& package,
    const MapRender::RenderPlan& plan)
{
    for (const MapRender::PackageDrawCommand& command : plan.packageCommandsFor(package))
    {
        switch (command.kind)
        {
        case MapRender::PackageDrawCommandKind::Tile:
            if (command.tile)
            {
                drawTile(target, textures, *command.tile);
            }
            break;
        case MapRender::PackageDrawCommandKind::SceneEntity:
            if (command.sceneEntity)
            {
                command.sceneEntity->draw(target);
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
    int contextLevel,
    const BaseEntity& focusEntity,
    const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
    const std::vector<MapRender::DynamicDrawActor>& dynamicActors,
    const std::vector<MapRender::TileRenderOverride>& tileOverrides,
    bool debugOverlay) const
{
    const PreparedRenderSceneEntities prepared = prepareRenderSceneEntities(sceneEntities, dynamicActors);

    const MapRender::RenderScene scene{map, prepared.packageableSceneEntities, dynamicActors, tileOverrides, contextLevel};
    const MapRender::RenderPlanner planner;
    const MapRender::RenderPlan plan = planner.build(scene);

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
                drawPackage(target, textures, *command.package, plan);
            }
            break;
        case MapRender::DrawCommandKind::SceneEntity:
            if (command.sceneEntity)
            {
                command.sceneEntity->draw(target);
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
        MapDebugRenderer::draw(target, map, focusEntity, contextLevel, sceneEntities);
    }
}
