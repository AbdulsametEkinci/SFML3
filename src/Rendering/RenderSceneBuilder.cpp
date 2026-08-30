#include "RenderSceneBuilder.hpp"

#include "EntityAnimationCatalog.hpp"
#include "ResourceVisualCatalog.hpp"
#include "ShorelineFoamBuilder.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <queue>
#include <string>
#include <utility>

namespace
{
const TerrainLevel* findTerrainLevel(const MapRuntime& map, int levelIndex)
{
    const auto found = std::find_if(
        map.levels.begin(),
        map.levels.end(),
        [levelIndex](const TerrainLevel& level) { return level.index == levelIndex; });
    return found != map.levels.end() ? &*found : nullptr;
}

EntityId findEntityId(
    const AuthoredWorldDto& authored,
    const std::string& sourceInstanceId)
{
    const auto found = std::find_if(
        authored.entities.begin(),
        authored.entities.end(),
        [&sourceInstanceId](const AuthoredEntityDto& entity)
        {
            return entity.sourceInstanceId == sourceInstanceId;
        });
    return found != authored.entities.end()
               ? found->spawn.id
               : EntityId{};
}

std::string resolveCatalogAssetPath(
    const AuthoredRenderData& authored,
    const std::string& relativePath)
{
    const std::filesystem::path path(relativePath);
    if (path.empty() || path.is_absolute() || authored.assetRoot.empty())
    {
        return path.lexically_normal().string();
    }

    return (authored.assetRoot / path).lexically_normal().string();
}

void ensureAnimationAsset(
    Rendering::RenderScene& scene,
    const AuthoredRenderData& authored,
    const Rendering::AlternateAnimationAsset* animation)
{
    if (!animation ||
        std::any_of(
            scene.tilesets.begin(),
            scene.tilesets.end(),
            [animation](const Rendering::TilesetAsset& asset)
            {
                return asset.identifier == animation->identifier;
            }))
    {
        return;
    }

    const Rendering::AsepriteAnimationMetadata* metadata =
        Rendering::asepriteAnimationMetadata(animation->animationId);
    if (!metadata)
    {
        return;
    }

    scene.tilesets.push_back(
        {
            animation->tilesetUid,
            animation->identifier,
            resolveCatalogAssetPath(
                authored,
                metadata->exportPath),
            metadata->exportSize,
        });
}

void ensureEntityAnimationAssets(
    EntityKind kind,
    Rendering::RenderScene& scene,
    const AuthoredRenderData& authored)
{
    const Rendering::EntityAnimationDefinition& definition =
        Rendering::entityAnimationDefinition(kind);
    ensureAnimationAsset(scene, authored, definition.idleAsset);
    ensureAnimationAsset(scene, authored, definition.moving);
    ensureAnimationAsset(scene, authored, definition.attacking);
    for (const Rendering::DirectionalAnimationAsset& directional :
         definition.directionalAttacks)
    {
        ensureAnimationAsset(scene, authored, directional.animation);
    }
    for (const Rendering::PawnJobAnimationSetAsset& variant :
         definition.pawnJobVariants)
    {
        ensureAnimationAsset(scene, authored, variant.idle);
        ensureAnimationAsset(scene, authored, variant.moving);
        ensureAnimationAsset(scene, authored, variant.interacting);
    }
}

sf::Vector2i tilesetPixelSize(
    const Rendering::RenderScene& scene,
    int tilesetUid)
{
    const auto found = std::find_if(
        scene.tilesets.begin(),
        scene.tilesets.end(),
        [tilesetUid](const Rendering::TilesetAsset& asset)
        {
            return asset.uid == tilesetUid;
        });
    return found != scene.tilesets.end()
               ? found->pixelSize
               : sf::Vector2i{};
}

Rendering::EntityVisual buildEntityVisual(
    EntityId entityId,
    EntityKind kind,
    int tilesetUid,
    sf::IntRect authoredSourceRect,
    sf::Vector2f authoredDisplaySize,
    sf::Vector2f authoredPivot,
    std::size_t stableOrder,
    Rendering::RenderScene& scene,
    const AuthoredRenderData& authored)
{
    ensureEntityAnimationAssets(kind, scene, authored);
    const Rendering::EntityVisualLayout layout =
        Rendering::buildEntityVisualLayout(
            kind,
            authoredSourceRect,
            authoredDisplaySize,
            authoredPivot,
            tilesetPixelSize(scene, tilesetUid));
    return {
        entityId,
        kind,
        tilesetUid,
        layout.frameSourceRect,
        layout.displaySize,
        layout.pivot,
        layout.partitionRect,
        stableOrder,
        Rendering::buildEntityAnimationVisual(
            kind,
            tilesetUid,
            scene.tilesets),
    };
}

void appendDepletedResourceVisuals(Rendering::RenderScene& scene)
{
    for (const Rendering::EntityVisual& prototype :
         scene.entityPrototypes)
    {
        const Rendering::DepletedResourceVisualDefinition* definition =
            Rendering::depletedResourceVisualDefinition(prototype.kind);
        if (!definition || definition->frameSize.x <= 0 ||
            definition->frameSize.y <= 0)
        {
            continue;
        }

        const bool hasTileset = std::any_of(
            scene.tilesets.begin(),
            scene.tilesets.end(),
            [definition](const Rendering::TilesetAsset& asset)
            {
                return asset.uid == definition->tilesetUid;
            });
        if (!hasTileset)
        {
            scene.tilesets.push_back(
                {
                    definition->tilesetUid,
                    definition->identifier,
                    definition->texturePath,
                    definition->frameSize,
                });
        }

        Rendering::EntityVisual visual;
        visual.kind = prototype.kind;
        visual.tilesetUid = definition->tilesetUid;
        visual.sourceRect = {{0, 0}, definition->frameSize};
        visual.displaySize = {
            static_cast<float>(definition->frameSize.x),
            static_cast<float>(definition->frameSize.y),
        };
        visual.pivot = {
            definition->pivotPixels.x /
                static_cast<float>(definition->frameSize.x),
            definition->pivotPixels.y /
                static_cast<float>(definition->frameSize.y),
        };
        visual.partitionRect = visual.sourceRect;
        visual.stableOrder = prototype.stableOrder;
        visual.animation.idle.tilesetUid = definition->tilesetUid;
        scene.resourceVisuals.push_back(
            {
                prototype.kind,
                ResourceSourceState::Depleted,
                std::move(visual),
            });
    }
}

void appendTiles(
    const AuthoredRenderLayerDto& layer,
    const MapRuntime& map,
    std::size_t& stableOrder,
    std::vector<Rendering::TerrainTileVisual>& outTiles)
{
    const TerrainLevel* terrain =
        findTerrainLevel(map, layer.level);
    for (const AuthoredRenderTileDto& tile : layer.tiles)
    {
        const sf::Vector2f localPosition =
            tile.position - layer.layerOffset;

        bool wall = false;
        if (layer.role == AuthoredRenderLayerRole::Terrain &&
            terrain && terrain->gridSize > 0)
        {
            const int cellX =
                static_cast<int>(localPosition.x) / terrain->gridSize;
            const int cellY =
                static_cast<int>(localPosition.y) / terrain->gridSize;
            if (terrain->inside(cellX, cellY))
            {
                wall = terrain->at(cellX, cellY).role == CellRole::Wall;
            }
        }

        outTiles.push_back(
            {
                layer.level,
                layer.tilesetUid,
                tile.sourceRect,
                tile.position,
                wall,
                stableOrder++,
            });
    }
}

bool adjacent(
    const Rendering::TerrainTileVisual& lhs,
    const Rendering::TerrainTileVisual& rhs)
{
    if (lhs.level != rhs.level)
    {
        return false;
    }

    const float horizontalDistance =
        std::abs(lhs.position.x - rhs.position.x);
    const float verticalDistance =
        std::abs(lhs.position.y - rhs.position.y);
    const float tileWidth = static_cast<float>(lhs.sourceRect.size.x);
    const float tileHeight = static_cast<float>(lhs.sourceRect.size.y);
    return (horizontalDistance == tileWidth && verticalDistance == 0.0f) ||
           (horizontalDistance == 0.0f && verticalDistance == tileHeight);
}

bool containsPoint(
    const Rendering::TerrainTileVisual& tile,
    sf::Vector2f point)
{
    return point.x >= tile.position.x &&
           point.x < tile.position.x + tile.sourceRect.size.x &&
           point.y >= tile.position.y &&
           point.y < tile.position.y + tile.sourceRect.size.y;
}

void buildOnRampTileGroups(
    const std::vector<Rendering::TerrainTileVisual>& tiles,
    const std::vector<Rendering::RenderRampGeometry>& ramps,
    std::vector<Rendering::OnRampTileGroup>& outGroups)
{
    std::vector<bool> visited(tiles.size(), false);
    for (std::size_t start = 0; start < tiles.size(); ++start)
    {
        if (visited[start])
        {
            continue;
        }

        std::vector<Rendering::TerrainTileVisual> connected;
        std::queue<std::size_t> pending;
        pending.push(start);
        visited[start] = true;
        while (!pending.empty())
        {
            const std::size_t current = pending.front();
            pending.pop();
            connected.push_back(tiles[current]);

            for (std::size_t candidate = 0;
                 candidate < tiles.size();
                 ++candidate)
            {
                if (!visited[candidate] &&
                    adjacent(tiles[current], tiles[candidate]))
                {
                    visited[candidate] = true;
                    pending.push(candidate);
                }
            }
        }

        const auto ramp = std::find_if(
            ramps.begin(),
            ramps.end(),
            [&connected](const Rendering::RenderRampGeometry& candidate)
            {
                const sf::Vector2f portalCenter =
                    (candidate.lowerPortal.start +
                     candidate.lowerPortal.end) *
                    0.5f;
                const sf::Vector2f corridorCenter =
                    (candidate.collisionLevelBoundary.start +
                     candidate.collisionLevelBoundary.end) *
                    0.5f;
                const sf::Vector2f entrance =
                    (portalCenter + corridorCenter) * 0.5f;
                return std::any_of(
                    connected.begin(),
                    connected.end(),
                    [candidateLevel = candidate.lowerLevel + 1, entrance](
                        const Rendering::TerrainTileVisual& tile)
                    {
                        return tile.level == candidateLevel &&
                               containsPoint(tile, entrance);
                    });
            });
        if (ramp != ramps.end())
        {
            outGroups.push_back(
                {ramp->id, std::move(connected)});
        }
    }
}

}

namespace Rendering
{
bool RenderSceneBuilder::build(
    const AuthoredWorldDto& authored,
    RenderScene& outScene) const
{
    outScene = {};
    const AuthoredRenderData& render = authored.render;
    const MapRuntime& map = authored.world;
    outScene.ramps.reserve(authored.ramps.size());
    for (const AuthoredRampDto& ramp : authored.ramps)
    {
        outScene.ramps.push_back(
            {
                ramp.id,
                ramp.lowerLevel,
                ramp.direction,
                ramp.renderPivot,
                ramp.upperSide,
                ramp.lowerSide,
                ramp.lowerPortal,
                ramp.upperPortal,
                ramp.collisionLevelBoundary,
                ramp.backBarrier,
                ramp.frontBarrier,
                ramp.renderOcclusionMask,
                ramp.protectedUpperCells,
            });
    }
    if (render.pixelWidth <= 0 || render.pixelHeight <= 0)
    {
        std::cerr << "[RenderSceneBuilder] Invalid authored scene size\n";
        return false;
    }

    outScene.tilesets.reserve(render.tilesets.size());
    for (const AuthoredTilesetDto& tileset : render.tilesets)
    {
        outScene.tilesets.push_back(
            {
                tileset.uid,
                tileset.identifier,
                tileset.resolvedPath,
                tileset.pixelSize,
            });
    }

    outScene.pixelWidth = render.pixelWidth;
    outScene.pixelHeight = render.pixelHeight;

    std::size_t tileOrder = 0;
    std::size_t onRampTileOrder = 0;
    std::vector<TerrainTileVisual> onRampTiles;
    for (const AuthoredRenderLayerDto& layer : render.layers)
    {
        if (layer.tilesetUid < 0)
        {
            continue;
        }

        if (layer.role == AuthoredRenderLayerRole::OnRamp)
        {
            appendTiles(
                layer,
                map,
                onRampTileOrder,
                onRampTiles);
        }
        else if (layer.role ==
                 AuthoredRenderLayerRole::ShorelineFoam)
        {
            std::vector<TerrainTileVisual> generatedFoam =
                ShorelineFoamBuilder{}.build(
                    map,
                    {
                        layer.tilesetUid,
                        layer.tileSize,
                        layer.level,
                        layer.sourceOrigin,
                        layer.layerOffset,
                    },
                    tileOrder);
            outScene.tiles.insert(
                outScene.tiles.end(),
                generatedFoam.begin(),
                generatedFoam.end());
        }
        else
        {
            appendTiles(
                layer,
                map,
                tileOrder,
                outScene.tiles);
        }
    }
    buildOnRampTileGroups(
        onRampTiles,
        outScene.ramps,
        outScene.onRampTileGroups);

    outScene.entityPrototypes.reserve(
        render.entityPrototypes.size());
    std::size_t prototypeOrder = 0;
    for (const AuthoredEntityVisualDto& prototype :
         render.entityPrototypes)
    {
        outScene.entityPrototypes.push_back(
            buildEntityVisual(
                {},
                prototype.kind,
                prototype.tilesetUid,
                prototype.sourceRect,
                prototype.displaySize,
                prototype.pivot,
                prototypeOrder++,
                outScene,
                render));
    }

    appendDepletedResourceVisuals(outScene);

    std::size_t entityOrder = 0;
    for (const AuthoredEntityVisualDto& instance :
         render.entityInstances)
    {
        const EntityId entityId = findEntityId(
            authored,
            instance.sourceInstanceId);
        if (!entityId)
        {
            std::cerr
                << "[RenderSceneBuilder] Entity has no runtime ID\n";
            continue;
        }

        outScene.entities.push_back(
            buildEntityVisual(
                entityId,
                instance.kind,
                instance.tilesetUid,
                instance.sourceRect,
                instance.displaySize,
                instance.pivot,
                entityOrder++,
                outScene,
                render));
    }

    std::cout << "[RenderSceneBuilder] tiles=" << outScene.tiles.size()
              << " prototypes=" << outScene.entityPrototypes.size()
              << " resourceVisuals=" << outScene.resourceVisuals.size()
              << " entities=" << outScene.entities.size()
              << " onRampGroups=" << outScene.onRampTileGroups.size()
              << "\n";
    return !outScene.tiles.empty();
}
}
