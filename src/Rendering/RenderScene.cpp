#include "RenderScene.hpp"
#include "RenderSceneBuilder.hpp"

#include "EntityAnimationCatalog.hpp"
#include "ShorelineFoamBuilder.hpp"

#include "../Map/LdtkEntitySemantics.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <map>
#include <queue>
#include <string>
#include <utility>

namespace
{
bool parseLevelIndex(const std::string& identifier, int& outIndex)
{
    constexpr const char* prefix = "Level_";
    if (identifier.rfind(prefix, 0) != 0 || identifier.size() <= 6)
    {
        return false;
    }

    const std::string suffix = identifier.substr(6);
    if (!std::all_of(
            suffix.begin(),
            suffix.end(),
            [](unsigned char value) { return std::isdigit(value) != 0; }))
    {
        return false;
    }

    outIndex = std::stoi(suffix);
    return true;
}

sf::Vector2f readVector(const SimpleJson::Value& value, sf::Vector2f fallback = {})
{
    const auto& values = value.asArray();
    if (values.size() < 2)
    {
        return fallback;
    }

    return {
        static_cast<float>(values[0].asDouble(fallback.x)),
        static_cast<float>(values[1].asDouble(fallback.y)),
    };
}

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

int inferLayerLevel(
    const SimpleJson::Value::Array& layers,
    std::size_t layerIndex)
{
    for (std::size_t index = layerIndex + 1; index < layers.size(); ++index)
    {
        int level = 0;
        if (parseLevelIndex(
                layers[index].get("__identifier").asStringOr(""),
                level))
        {
            return level;
        }
    }

    for (std::size_t index = layerIndex; index > 0; --index)
    {
        int level = 0;
        if (parseLevelIndex(
                layers[index - 1].get("__identifier").asStringOr(""),
                level))
        {
            return level;
        }
    }
    return 0;
}

std::map<int, int> readEntityDefinitionTilesets(const SimpleJson::Value& root)
{
    std::map<int, int> result;
    for (const SimpleJson::Value& definition :
         root.get("defs").get("entities").asArray())
    {
        const SimpleJson::Value& tile = definition.get("tileRect");
        result[definition.get("uid").asInt(-1)] =
            tile.isObject()
                ? tile.get("tilesetUid").asInt(
                      definition.get("tilesetId").asInt(-1))
                : definition.get("tilesetId").asInt(-1);
    }
    return result;
}

sf::IntRect readEntitySourceRect(const SimpleJson::Value& entity)
{
    const SimpleJson::Value& tile = entity.get("__tile");
    if (!tile.isObject())
    {
        return {};
    }

    return {
        {tile.get("x").asInt(), tile.get("y").asInt()},
        {tile.get("w").asInt(), tile.get("h").asInt()},
    };
}

void appendTiles(
    const SimpleJson::Value& layer,
    int levelIndex,
    bool terrainLayer,
    sf::Vector2f layerOffset,
    const MapRuntime& map,
    std::size_t& stableOrder,
    std::vector<Rendering::TerrainTileVisual>& outTiles)
{
    const int tileSize = layer.get("__gridSize").asInt(map.gridSize);
    const int tilesetUid = layer.get("__tilesetDefUid").asInt(-1);
    const TerrainLevel* terrain = findTerrainLevel(map, levelIndex);

    const auto append = [&](const SimpleJson::Value& tile)
    {
        const sf::Vector2f localPosition = readVector(tile.get("px"));
        const sf::Vector2f source = readVector(tile.get("src"));
        const sf::Vector2f worldPosition = localPosition + layerOffset;

        bool wall = false;
        if (terrainLayer && terrain && terrain->gridSize > 0)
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
                levelIndex,
                tilesetUid,
                {
                    {static_cast<int>(source.x), static_cast<int>(source.y)},
                    {tileSize, tileSize},
                },
                worldPosition,
                wall,
                stableOrder++,
            });
    };

    for (const SimpleJson::Value& tile : layer.get("autoLayerTiles").asArray())
    {
        append(tile);
    }
    for (const SimpleJson::Value& tile : layer.get("gridTiles").asArray())
    {
        append(tile);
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
int animationFrameIndex(
    const AnimationClipVisual& clip,
    float elapsed)
{
    if (clip.frameCount <= 1 || clip.frameStride <= 0)
    {
        return 0;
    }

    const float nonNegativeElapsed = std::max(elapsed, 0.0f);
    if (clip.frameDurations.size() >=
        static_cast<std::size_t>(clip.frameCount))
    {
        float totalDuration = 0.0f;
        for (int frame = 0; frame < clip.frameCount; ++frame)
        {
            totalDuration += std::max(
                clip.frameDurations[frame],
                0.0f);
        }
        if (totalDuration <= 0.0f)
        {
            return 0;
        }

        float cursor = std::fmod(nonNegativeElapsed, totalDuration);
        for (int frame = 0; frame < clip.frameCount; ++frame)
        {
            cursor -= std::max(clip.frameDurations[frame], 0.0f);
            if (cursor < 0.0f)
            {
                return frame;
            }
        }
        return clip.frameCount - 1;
    }

    if (clip.secondsPerFrame <= 0.0f)
    {
        return 0;
    }
    return static_cast<int>(std::floor(
               nonNegativeElapsed / clip.secondsPerFrame)) %
           clip.frameCount;
}

sf::IntRect animationSourceRect(
    sf::IntRect baseSourceRect,
    const AnimationClipVisual& clip,
    float elapsed)
{
    baseSourceRect.position.x +=
        animationFrameIndex(clip, elapsed) * clip.frameStride;
    return baseSourceRect;
}

AnimationClipVisual asepriteAnimationClip(
    AsepriteAnimationId id,
    int tilesetUid)
{
    const AsepriteAnimationMetadata* metadata =
        asepriteAnimationMetadata(id);
    if (!metadata)
    {
        return {tilesetUid};
    }

    AnimationClipVisual clip{
        tilesetUid,
        metadata->frameCount > 1 ? metadata->frameWidth : 0,
        metadata->frameCount,
    };
    const bool uniformTiming =
        !metadata->frameDurations.empty() &&
        std::all_of(
            metadata->frameDurations.begin() + 1,
            metadata->frameDurations.end(),
            [first = metadata->frameDurations.front()](float duration)
            {
                return duration == first;
            });
    if (uniformTiming)
    {
        clip.secondsPerFrame = metadata->frameDurations.front();
    }
    else
    {
        clip.frameDurations = metadata->frameDurations;
    }
    return clip;
}

const EntityVisual* RenderScene::findEntity(EntityId entityId) const
{
    const auto found = std::find_if(
        entities.begin(),
        entities.end(),
        [entityId](const EntityVisual& visual)
        {
            return visual.entityId == entityId;
        });
    return found != entities.end() ? &*found : nullptr;
}

const EntityVisual* RenderScene::resolveEntityVisual(
    EntityId entityId,
    EntityKind fallbackKind) const
{
    if (const EntityVisual* exact = findEntity(entityId))
    {
        return exact;
    }

    const auto prototype = std::find_if(
        entities.begin(),
        entities.end(),
        [fallbackKind](const EntityVisual& visual)
        {
            return visual.kind == fallbackKind;
        });
    return prototype != entities.end() ? &*prototype : nullptr;
}

const RenderRampGeometry* RenderScene::findRamp(
    RampId rampId) const
{
    const auto found = std::find_if(
        ramps.begin(),
        ramps.end(),
        [rampId](const RenderRampGeometry& ramp)
        {
            return ramp.id == rampId;
        });
    return found != ramps.end() ? &*found : nullptr;
}

const OnRampTileGroup* RenderScene::findOnRampTiles(
    RampId rampId) const
{
    const auto found = std::find_if(
        onRampTileGroups.begin(),
        onRampTileGroups.end(),
        [rampId](const OnRampTileGroup& group)
        {
            return group.rampId == rampId;
        });
    return found != onRampTileGroups.end() ? &*found : nullptr;
}

bool RenderSceneBuilder::build(
    const AuthoredWorldDto& authored,
    RenderScene& outScene) const
{
    outScene = {};
    const LdtkProjectSource& source = authored.project;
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
    const SimpleJson::Value& root = source.root();
    if (root.get("levels").asArray().empty())
    {
        std::cerr << "[RenderSceneBuilder] No LDtk level found\n";
        return false;
    }

    for (const SimpleJson::Value& tileset :
         root.get("defs").get("tilesets").asArray())
    {
        const std::string relativePath =
            tileset.get("relPath").asStringOr("");
        if (relativePath.empty())
        {
            continue;
        }

        outScene.tilesets.push_back(
            {
                tileset.get("uid").asInt(-1),
                tileset.get("identifier").asStringOr(""),
                source.resolveAssetPath(relativePath).string(),
                {
                    tileset.get("pxWid").asInt(0),
                    tileset.get("pxHei").asInt(0),
                },
            });
    }

    const SimpleJson::Value& level = root.get("levels").asArray().front();
    outScene.pixelWidth = level.get("pxWid").asInt(map.width * map.gridSize);
    outScene.pixelHeight =
        level.get("pxHei").asInt(map.height * map.gridSize);
    const sf::Vector2f levelOffset{
        static_cast<float>(level.get("worldX").asInt(0)),
        static_cast<float>(level.get("worldY").asInt(0)),
    };
    const SimpleJson::Value::Array& layers =
        level.get("layerInstances").asArray();

    std::size_t tileOrder = 0;
    std::size_t onRampTileOrder = 0;
    std::vector<TerrainTileVisual> onRampTiles;
    for (std::size_t reverseIndex = layers.size(); reverseIndex > 0; --reverseIndex)
    {
        const std::size_t layerIndex = reverseIndex - 1;
        const SimpleJson::Value& layer = layers[layerIndex];
        const bool onRampLayer =
            layer.get("__identifier").asStringOr("") == "OnRampP1";
        const bool foamLayer =
            layer.get("__identifier").asStringOr("") == "Foam";
        int levelIndex = 0;
        const bool terrainLayer = parseLevelIndex(
            layer.get("__identifier").asStringOr(""),
            levelIndex);
        if (!terrainLayer)
        {
            levelIndex = inferLayerLevel(layers, layerIndex);
        }

        if (layer.get("__tilesetDefUid").asInt(-1) < 0)
        {
            continue;
        }

        const sf::Vector2f layerOffset =
            levelOffset +
            sf::Vector2f{
                static_cast<float>(
                    layer.get("__pxTotalOffsetX").asInt(0)),
                static_cast<float>(
                    layer.get("__pxTotalOffsetY").asInt(0)),
            };
        if (onRampLayer)
        {
            appendTiles(
                layer,
                levelIndex,
                false,
                layerOffset,
                map,
                onRampTileOrder,
                onRampTiles);
        }
        else if (foamLayer)
        {
            std::vector<TerrainTileVisual> generatedFoam =
                ShorelineFoamBuilder{}.build(
                    map,
                    {
                        layer.get("__tilesetDefUid").asInt(-1),
                        layer.get("__gridSize").asInt(map.gridSize),
                        levelIndex,
                        {0, 0},
                        layerOffset,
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
                levelIndex,
                terrainLayer,
                layerOffset,
                map,
                tileOrder,
                outScene.tiles);
        }
    }
    buildOnRampTileGroups(
        onRampTiles,
        outScene.ramps,
        outScene.onRampTileGroups);

    const std::map<int, int> entityTilesets =
        readEntityDefinitionTilesets(root);
    std::size_t entityOrder = 0;
    for (const SimpleJson::Value& layer : layers)
    {
        for (const SimpleJson::Value& entity :
             layer.get("entityInstances").asArray())
        {
            const EntityKind kind =
                LdtkEntitySemantics::kindFromIdentifier(
                    entity.get("__identifier").asStringOr(""));
            if (kind == EntityKind::Unknown)
            {
                continue;
            }

            const sf::IntRect sourceRect = readEntitySourceRect(entity);
            if (sourceRect.size.x <= 0 || sourceRect.size.y <= 0)
            {
                continue;
            }

            const int definitionUid = entity.get("defUid").asInt(-1);
            const auto fallback = entityTilesets.find(definitionUid);
            const SimpleJson::Value& tile = entity.get("__tile");
            const EntityId entityId = findEntityId(
                authored,
                entity.get("iid").asStringOr(""));
            if (!entityId)
            {
                std::cerr << "[RenderSceneBuilder] Entity has no runtime ID\n";
                continue;
            }
            const int tilesetUid = tile.get("tilesetUid").asInt(
                fallback != entityTilesets.end()
                    ? fallback->second
                    : -1);
            const auto tileset = std::find_if(
                outScene.tilesets.begin(),
                outScene.tilesets.end(),
                [tilesetUid](const TilesetAsset& asset)
                {
                    return asset.uid == tilesetUid;
                });
            const sf::Vector2i textureSize =
                tileset != outScene.tilesets.end()
                    ? tileset->pixelSize
                    : sf::Vector2i{};
            const EntityAnimationDefinition& animationDefinition =
                entityAnimationDefinition(kind);
            const auto ensureAnimationAsset =
                [&outScene, &source](
                    const AlternateAnimationAsset* animation)
            {
                if (!animation ||
                    std::any_of(
                        outScene.tilesets.begin(),
                        outScene.tilesets.end(),
                        [animation](const TilesetAsset& asset)
                        {
                            return asset.identifier ==
                                   animation->identifier;
                        }))
                {
                    return;
                }

                const AsepriteAnimationMetadata* metadata =
                    asepriteAnimationMetadata(animation->animationId);
                if (!metadata)
                {
                    return;
                }

                outScene.tilesets.push_back(
                    {
                        animation->tilesetUid,
                        animation->identifier,
                        source.resolveAssetPath(metadata->exportPath).string(),
                        metadata->exportSize,
                    });
            };
            ensureAnimationAsset(animationDefinition.moving);
            ensureAnimationAsset(animationDefinition.attacking);
            for (const DirectionalAnimationAsset& directional :
                 animationDefinition.directionalAttacks)
            {
                ensureAnimationAsset(directional.animation);
            }
            for (const PawnJobAnimationAsset& variant :
                 animationDefinition.pawnIdleVariants)
            {
                ensureAnimationAsset(variant.animation);
            }

            const sf::Vector2f authoredDisplaySize{
                static_cast<float>(
                    entity.get("width").asInt(sourceRect.size.x)),
                static_cast<float>(
                    entity.get("height").asInt(sourceRect.size.y)),
            };
            const sf::Vector2f authoredPivot =
                readVector(entity.get("__pivot"));
            const EntityVisualLayout layout = buildEntityVisualLayout(
                kind,
                sourceRect,
                authoredDisplaySize,
                authoredPivot,
                textureSize);

            outScene.entities.push_back(
                {
                    entityId,
                    kind,
                    tilesetUid,
                    layout.frameSourceRect,
                    layout.displaySize,
                    layout.pivot,
                    layout.partitionRect,
                    entityOrder++,
                    buildEntityAnimationVisual(
                        kind,
                        tilesetUid,
                        outScene.tilesets),
                });
        }
    }

    std::cout << "[RenderSceneBuilder] tiles=" << outScene.tiles.size()
              << " entities=" << outScene.entities.size()
              << " onRampGroups=" << outScene.onRampTileGroups.size()
              << "\n";
    return !outScene.tiles.empty() && !outScene.entities.empty();
}
}
