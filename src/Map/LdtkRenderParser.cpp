#include "LdtkRenderParser.hpp"

#include "LdtkEntitySemantics.hpp"
#include "LdtkProjectSource.hpp"
#include "MapRuntime.hpp"
#include "AuthoredRenderData.hpp"

#include <iostream>

namespace
{
sf::Vector2f renderArrayVector2f(
    const SimpleJson::Value& value,
    sf::Vector2f fallback = {})
{
    return MapParse::arrayVector2f(value, fallback);
}

sf::IntRect readTileSourceRect(const SimpleJson::Value& tile)
{
    if (!tile.isObject())
    {
        return {};
    }

    return {
        {tile.get("x").asInt(), tile.get("y").asInt()},
        {tile.get("w").asInt(), tile.get("h").asInt()},
    };
}

std::map<int, int> readEntityDefinitionTilesets(
    const SimpleJson::Value& root)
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

void appendAuthoredRenderTiles(
    const SimpleJson::Value& layer,
    sf::Vector2f layerOffset,
    AuthoredRenderLayerDto& outLayer)
{
    const auto append = [&](const SimpleJson::Value& tile)
    {
        const sf::Vector2f source = renderArrayVector2f(tile.get("src"));
        outLayer.tiles.push_back(
            {
                {
                    {
                        static_cast<int>(source.x),
                        static_cast<int>(source.y),
                    },
                    {outLayer.tileSize, outLayer.tileSize},
                },
                layerOffset + renderArrayVector2f(tile.get("px")),
            });
    };

    for (const SimpleJson::Value& tile :
         layer.get("autoLayerTiles").asArray())
    {
        append(tile);
    }
    for (const SimpleJson::Value& tile : layer.get("gridTiles").asArray())
    {
        append(tile);
    }
}
}

bool LdtkRenderParser::parse(
    const LdtkProjectSource& source,
    const SimpleJson::Value& root,
    const MapRuntime& map,
    AuthoredRenderData& outRender) const
{
    outRender = {};
    if (root.get("levels").asArray().empty())
    {
        std::cerr << "[LDtk] No level available for render authoring\n";
        return false;
    }

    outRender.assetRoot = source.projectRoot();
    for (const SimpleJson::Value& tileset :
         root.get("defs").get("tilesets").asArray())
    {
        const std::string relativePath =
            tileset.get("relPath").asStringOr("");
        if (relativePath.empty())
        {
            continue;
        }

        outRender.tilesets.push_back(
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

    const SimpleJson::Value& level =
        root.get("levels").asArray().front();
    outRender.pixelWidth =
        level.get("pxWid").asInt(map.width * map.gridSize);
    outRender.pixelHeight =
        level.get("pxHei").asInt(map.height * map.gridSize);
    const sf::Vector2f levelOffset{
        static_cast<float>(level.get("worldX").asInt(0)),
        static_cast<float>(level.get("worldY").asInt(0)),
    };
    const SimpleJson::Value::Array& layers =
        level.get("layerInstances").asArray();

    outRender.layers.reserve(layers.size());
    for (std::size_t reverseIndex = layers.size();
         reverseIndex > 0;
         --reverseIndex)
    {
        const std::size_t layerIndex = reverseIndex - 1;
        const SimpleJson::Value& layer = layers[layerIndex];
        const int tilesetUid =
            layer.get("__tilesetDefUid").asInt(-1);
        if (tilesetUid < 0)
        {
            continue;
        }

        const std::string identifier =
            layer.get("__identifier").asStringOr("");
        int levelIndex = 0;
        const bool terrainLayer = MapParse::parseLevelIndex(
            identifier, levelIndex);
        if (!terrainLayer)
        {
            levelIndex = MapParse::inferLayerLevelFromStack(
                layers, layerIndex);
        }

        AuthoredRenderLayerDto authoredLayer;
        authoredLayer.role = terrainLayer
                                 ? AuthoredRenderLayerRole::Terrain
                                 : identifier == "Foam"
                                       ? AuthoredRenderLayerRole::ShorelineFoam
                                       : AuthoredRenderLayerRole::Tiles;
        authoredLayer.level = levelIndex;
        authoredLayer.tilesetUid = tilesetUid;
        authoredLayer.tileSize =
            layer.get("__gridSize").asInt(map.gridSize);
        authoredLayer.layerOffset =
            levelOffset +
            sf::Vector2f{
                static_cast<float>(
                    layer.get("__pxTotalOffsetX").asInt(0)),
                static_cast<float>(
                    layer.get("__pxTotalOffsetY").asInt(0)),
            };
        if (authoredLayer.role != AuthoredRenderLayerRole::ShorelineFoam)
        {
            appendAuthoredRenderTiles(
                layer,
                authoredLayer.layerOffset,
                authoredLayer);
        }
        outRender.layers.push_back(std::move(authoredLayer));
    }

    const SimpleJson::Value::Array& entityDefinitions =
        root.get("defs").get("entities").asArray();
    outRender.entityPrototypes.reserve(entityDefinitions.size());
    for (const SimpleJson::Value& definition : entityDefinitions)
    {
        const EntityKind kind =
            LdtkEntitySemantics::kindFromIdentifier(
                definition.get("identifier").asStringOr(""));
        if (kind == EntityKind::Unknown)
        {
            continue;
        }

        const SimpleJson::Value& tile = definition.get("tileRect");
        const sf::IntRect sourceRect = readTileSourceRect(tile);
        if (sourceRect.size.x <= 0 || sourceRect.size.y <= 0)
        {
            continue;
        }

        outRender.entityPrototypes.push_back(
            {
                {},
                kind,
                tile.get("tilesetUid").asInt(
                    definition.get("tilesetId").asInt(-1)),
                sourceRect,
                {
                    static_cast<float>(
                        definition.get("width").asInt(
                            sourceRect.size.x)),
                    static_cast<float>(
                        definition.get("height").asInt(
                            sourceRect.size.y)),
                },
                {
                    static_cast<float>(
                        definition.get("pivotX").asDouble(0.0)),
                    static_cast<float>(
                        definition.get("pivotY").asDouble(0.0)),
                },
            });
    }

    const std::map<int, int> entityTilesets =
        readEntityDefinitionTilesets(root);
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

            const SimpleJson::Value& tile = entity.get("__tile");
            const sf::IntRect sourceRect = readTileSourceRect(tile);
            if (sourceRect.size.x <= 0 || sourceRect.size.y <= 0)
            {
                continue;
            }

            const int definitionUid = entity.get("defUid").asInt(-1);
            const auto fallback = entityTilesets.find(definitionUid);
            outRender.entityInstances.push_back(
                {
                    entity.get("iid").asStringOr(""),
                    kind,
                    tile.get("tilesetUid").asInt(
                        fallback != entityTilesets.end()
                            ? fallback->second
                            : -1),
                    sourceRect,
                    {
                        static_cast<float>(
                            entity.get("width").asInt(
                                sourceRect.size.x)),
                        static_cast<float>(
                            entity.get("height").asInt(
                                sourceRect.size.y)),
                    },
                    MapParse::arrayVector2f(entity.get("__pivot")),
                });
        }
    }

    return true;
}
