#include "LdtkWorldLoader.hpp"

#include "LdtkEntitySemantics.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace
{
struct RawCellInfo
{
    std::string identifier;
    CellRole role = CellRole::Empty;
};

struct LayerDefInfo
{
    int uid = -1;
    int index = 0;
    std::string identifier;
    int gridSize = 64;
    std::map<int, RawCellInfo> rawValues;
};

struct TilesetTagInfo
{
    int gridSize = 0;
    int columns = 0;
    int spacing = 0;
    int padding = 0;
    std::set<int> tileIds;
};

std::string toLower(std::string value)
{
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

bool startsWith(const std::string& value, const std::string& prefix)
{
    return value.size() >= prefix.size() && std::equal(prefix.begin(), prefix.end(), value.begin());
}

bool contains(const std::string& value, const std::string& needle)
{
    return value.find(needle) != std::string::npos;
}

bool parseLevelIndex(const std::string& identifier, int& outIndex)
{
    constexpr const char* prefix = "Level_";
    if (!startsWith(identifier, prefix))
    {
        return false;
    }

    const std::string suffix = identifier.substr(std::char_traits<char>::length(prefix));
    if (suffix.empty())
    {
        return false;
    }

    for (char c : suffix)
    {
        if (!std::isdigit(static_cast<unsigned char>(c)))
        {
            return false;
        }
    }

    outIndex = std::stoi(suffix);
    return true;
}

CellRole classifyCell(int rawValue, const std::string& identifier, const std::string& groupName)
{
    if (rawValue == 0)
    {
        return CellRole::Empty;
    }

    const std::string lowerIdentifier = toLower(identifier);
    const std::string lowerGroup = toLower(groupName);

    if (lowerGroup == "walls" || startsWith(lowerIdentifier, "wall"))
    {
        return CellRole::Wall;
    }

    if (contains(lowerIdentifier, "ground"))
    {
        return CellRole::Walkable;
    }

    return CellRole::Empty;
}

sf::Vector2f arrayVector2f(const SimpleJson::Value& value, sf::Vector2f fallback = {})
{
    const auto& array = value.asArray();
    if (array.size() < 2)
    {
        return fallback;
    }
    return {static_cast<float>(array[0].asDouble(fallback.x)), static_cast<float>(array[1].asDouble(fallback.y))};
}

std::map<int, TilesetTagInfo> readTaggedTilesets(
    const SimpleJson::Value& root,
    const std::string& enumValueId)
{
    std::map<int, TilesetTagInfo> result;
    for (const SimpleJson::Value& tileset :
         root.get("defs").get("tilesets").asArray())
    {
        const int gridSize = tileset.get("tileGridSize").asInt(0);
        const int columns = tileset.get("__cWid").asInt(0);
        if (gridSize <= 0 || columns <= 0)
        {
            continue;
        }

        TilesetTagInfo info;
        info.gridSize = gridSize;
        info.columns = columns;
        info.spacing = tileset.get("spacing").asInt(0);
        info.padding = tileset.get("padding").asInt(0);
        for (const SimpleJson::Value& tag :
             tileset.get("enumTags").asArray())
        {
            if (tag.get("enumValueId").asStringOr("") != enumValueId)
            {
                continue;
            }
            for (const SimpleJson::Value& tileId :
                 tag.get("tileIds").asArray())
            {
                info.tileIds.insert(tileId.asInt(-1));
            }
        }

        if (!info.tileIds.empty())
        {
            result[tileset.get("uid").asInt(-1)] = std::move(info);
        }
    }
    return result;
}

std::vector<EntityAreaCell> readAreaCells(
    const SimpleJson::Value& tile,
    sf::Vector2f displaySize,
    sf::Vector2f pivot,
    const std::map<int, TilesetTagInfo>& taggedTilesets)
{
    std::vector<EntityAreaCell> result;
    if (!tile.isObject())
    {
        return result;
    }

    const auto taggedTileset = taggedTilesets.find(
        tile.get("tilesetUid").asInt(-1));
    if (taggedTileset == taggedTilesets.end())
    {
        return result;
    }

    const int sourceX = tile.get("x").asInt(0);
    const int sourceY = tile.get("y").asInt(0);
    const int sourceWidth = tile.get("w").asInt(0);
    const int sourceHeight = tile.get("h").asInt(0);
    if (sourceWidth <= 0 || sourceHeight <= 0)
    {
        return result;
    }

    const sf::Vector2f scale{
        displaySize.x / static_cast<float>(sourceWidth),
        displaySize.y / static_cast<float>(sourceHeight),
    };
    const sf::Vector2f pivotPixels{
        std::round(pivot.x * displaySize.x),
        std::round(pivot.y * displaySize.y),
    };

    const TilesetTagInfo& info = taggedTileset->second;
    result.reserve(info.tileIds.size());
    for (const int tileId : info.tileIds)
    {
        if (tileId < 0)
        {
            continue;
        }
        const int column = tileId % info.columns;
        const int row = tileId / info.columns;
        const int tileX =
            info.padding + column * (info.gridSize + info.spacing);
        const int tileY =
            info.padding + row * (info.gridSize + info.spacing);
        if (tileX < sourceX || tileY < sourceY ||
            tileX + info.gridSize > sourceX + sourceWidth ||
            tileY + info.gridSize > sourceY + sourceHeight)
        {
            continue;
        }

        result.push_back(
            {
                {
                    static_cast<float>(tileX - sourceX) * scale.x -
                        pivotPixels.x,
                    static_cast<float>(tileY - sourceY) * scale.y -
                        pivotPixels.y,
                },
                {
                    static_cast<float>(info.gridSize) * scale.x,
                    static_cast<float>(info.gridSize) * scale.y,
                },
            });
    }
    return result;
}

std::vector<EntityAreaCell> readEntityAreaCells(
    const SimpleJson::Value& entity,
    const std::map<int, TilesetTagInfo>& taggedTilesets)
{
    const SimpleJson::Value& tile = entity.get("__tile");
    return readAreaCells(
        tile,
        {
            static_cast<float>(
                entity.get("width").asInt(tile.get("w").asInt(0))),
            static_cast<float>(
                entity.get("height").asInt(tile.get("h").asInt(0))),
        },
        arrayVector2f(entity.get("__pivot")),
        taggedTilesets);
}

std::vector<EntityAreaCell> readEntityDefinitionAreaCells(
    const SimpleJson::Value& definition,
    const std::map<int, TilesetTagInfo>& taggedTilesets)
{
    const SimpleJson::Value& tile = definition.get("tileRect");
    return readAreaCells(
        tile,
        {
            static_cast<float>(
                definition.get("width").asInt(tile.get("w").asInt(0))),
            static_cast<float>(
                definition.get("height").asInt(tile.get("h").asInt(0))),
        },
        {
            static_cast<float>(definition.get("pivotX").asDouble(0.0)),
            static_cast<float>(definition.get("pivotY").asDouble(0.0)),
        },
        taggedTilesets);
}

void readEntityPrefabGeometries(
    const SimpleJson::Value& root,
    const std::map<int, TilesetTagInfo>& collisionTilesets,
    const std::map<int, TilesetTagInfo>& interactionTilesets,
    const std::map<int, TilesetTagInfo>& attackRangeTilesets,
    MapRuntime& outMap)
{
    for (const SimpleJson::Value& definition :
         root.get("defs").get("entities").asArray())
    {
        const EntityKind kind = LdtkEntitySemantics::kindFromIdentifier(
            definition.get("identifier").asStringOr(""));
        if (kind == EntityKind::Unknown)
        {
            continue;
        }

        EntityPrefabGeometry geometry;
        geometry.kind = kind;
        geometry.collisionCells = readEntityDefinitionAreaCells(
            definition,
            collisionTilesets);
        geometry.interactionCells = readEntityDefinitionAreaCells(
            definition,
            interactionTilesets);
        geometry.attackRangeCells = readEntityDefinitionAreaCells(
            definition,
            attackRangeTilesets);
        outMap.entityPrefabGeometries.push_back(std::move(geometry));
    }
}

std::vector<sf::Vector2f> readEntityPointField(
    const SimpleJson::Value& entity,
    const std::string& identifier,
    int gridSize,
    sf::Vector2f layerOrigin)
{
    std::vector<sf::Vector2f> result;
    if (gridSize <= 0)
    {
        return result;
    }

    for (const SimpleJson::Value& field :
         entity.get("fieldInstances").asArray())
    {
        if (field.get("__identifier").asStringOr("") != identifier)
        {
            continue;
        }

        const float halfGrid = static_cast<float>(gridSize) * 0.5f;
        for (const SimpleJson::Value& point :
             field.get("__value").asArray())
        {
            result.push_back(
                layerOrigin + sf::Vector2f{
                    static_cast<float>(point.get("cx").asInt(0) *
                                       gridSize) +
                        halfGrid,
                    static_cast<float>(point.get("cy").asInt(0) *
                                       gridSize) +
                        halfGrid,
                });
        }
        break;
    }
    return result;
}

sf::Vector2f readEntityPosition(const SimpleJson::Value& entity);

AuthoredRampDto makeRampGeometry(
    const SimpleJson::Value& entity,
    int lowerLevel,
    EntityKind kind)
{
    const sf::Vector2f position = readEntityPosition(entity);
    const sf::Vector2f size{
        static_cast<float>(entity.get("width").asInt(0)),
        static_cast<float>(entity.get("height").asInt(0)),
    };
    const sf::Vector2f pivot = arrayVector2f(entity.get("__pivot"));
    const sf::Vector2f topLeft = position - sf::Vector2f{
        std::round(pivot.x * size.x),
        std::round(pivot.y * size.y),
    };
    const RampDirection direction =
        isLeftRampKind(kind)
            ? RampDirection::Left
            : RampDirection::Right;

    const auto toWorld = [topLeft, size, direction](sf::Vector2f local)
    {
        if (direction == RampDirection::Left)
        {
            local.x = size.x - local.x;
        }
        return topLeft + local;
    };
    const float middleY = size.y * 0.5f;

    AuthoredRampDto result;
    result.sourceInstanceId = entity.get("iid").asStringOr("");
    result.lowerLevel = lowerLevel;
    result.direction = direction;
    result.renderPivot = position;
    result.upperSide = {
        toWorld({0.0f, middleY}),
        toWorld({size.x, 0.0f}),
    };
    result.lowerSide = {
        toWorld({0.0f, size.y}),
        toWorld({size.x, middleY}),
    };
    result.lowerPortal = {
        result.upperSide.start,
        result.lowerSide.start,
    };
    result.upperPortal = {
        result.upperSide.end,
        result.lowerSide.end,
    };
    result.collisionLevelBoundary = {
        toWorld({size.x * 0.5f, 0.0f}),
        toWorld({size.x * 0.5f, size.y}),
    };
    result.backBarrier = {
        toWorld({0.0f, middleY}),
        toWorld({size.x, middleY}),
    };
    result.frontBarrier = {
        toWorld({0.0f, size.y}),
        toWorld({size.x, size.y}),
    };

    // The render mask is a 2x2-grid square centered vertically on the Ramp
    // pivot with the forward-bottom corner cut away. Entity pixels inside
    // this polygon can later be replayed in the Ramp's upper render plane.
    // Keep the mask in world space so rendering and F3 share one geometry.
    const float maskUnit = middleY;
    const sf::Vector2f maskOffset =
        direction == RampDirection::Left
            ? sf::Vector2f{maskUnit, 0.0f}
            : sf::Vector2f{};
    const auto maskPoint =
        [position, direction, maskOffset](sf::Vector2f local)
    {
        if (direction == RampDirection::Left)
        {
            local.x = -local.x;
        }
        return position + maskOffset + local;
    };
    result.renderOcclusionMask = {
        maskPoint({-maskUnit, -maskUnit}),
        maskPoint({maskUnit, -maskUnit}),
        maskPoint({maskUnit, 0.0f}),
        maskPoint({0.0f, maskUnit}),
        maskPoint({-maskUnit, maskUnit}),
    };
    return result;
}

std::map<int, LayerDefInfo> readLayerDefs(const SimpleJson::Value& root)
{
    std::map<int, LayerDefInfo> defsByIndex;

    for (const SimpleJson::Value& layerDef : root.get("defs").get("layers").asArray())
    {
        const std::string type = layerDef.get("type").asStringOr(layerDef.get("__type").asStringOr(""));
        const std::string identifier = layerDef.get("identifier").asString();

        int levelIndex = 0;
        if (type != "IntGrid" || !parseLevelIndex(identifier, levelIndex))
        {
            continue;
        }

        std::map<int, std::string> groupNames;
        for (const SimpleJson::Value& group : layerDef.get("intGridValuesGroups").asArray())
        {
            groupNames[group.get("uid").asInt(-1)] = group.get("identifier").asString();
        }

        LayerDefInfo def;
        def.uid = layerDef.get("uid").asInt(-1);
        def.index = levelIndex;
        def.identifier = identifier;
        def.gridSize = layerDef.get("gridSize").asInt(64);
        def.rawValues[0] = {"", CellRole::Empty};

        for (const SimpleJson::Value& value : layerDef.get("intGridValues").asArray())
        {
            const int raw = value.get("value").asInt(0);
            const std::string rawIdentifier = value.get("identifier").asString();
            const int groupUid = value.get("groupUid").asInt(-1);
            const auto groupFound = groupNames.find(groupUid);
            const std::string groupName = groupFound != groupNames.end() ? groupFound->second : "";
            def.rawValues[raw] = {rawIdentifier, classifyCell(raw, rawIdentifier, groupName)};
        }

        defsByIndex[levelIndex] = std::move(def);
    }

    return defsByIndex;
}

int inferLayerLevelFromStack(const SimpleJson::Value::Array& layerInstances, std::size_t layerIndex);

bool parseTerrainInstances(
    const SimpleJson::Value& root,
    const std::map<int, LayerDefInfo>& defsByIndex,
    MapRuntime& outMap)
{
    if (root.get("levels").asArray().empty())
    {
        std::cerr << "[LDtk] No levels found in project\n";
        return false;
    }

    const SimpleJson::Value& levelJson = root.get("levels").asArray().front();
    for (const SimpleJson::Value& layerInstance : levelJson.get("layerInstances").asArray())
    {
        const std::string identifier = layerInstance.get("__identifier").asString();
        int levelIndex = 0;
        if (!parseLevelIndex(identifier, levelIndex))
        {
            continue;
        }

        const auto defFound = defsByIndex.find(levelIndex);
        if (defFound == defsByIndex.end())
        {
            continue;
        }
        const LayerDefInfo& def = defFound->second;

        TerrainLevel level;
        level.index = levelIndex;
        level.identifier = identifier;
        level.width = layerInstance.get("__cWid").asInt(0);
        level.height = layerInstance.get("__cHei").asInt(0);
        level.gridSize = layerInstance.get("__gridSize").asInt(def.gridSize);

        const int cellCount = level.width * level.height;
        level.cells.reserve(static_cast<std::size_t>(cellCount));
        const auto& csv = layerInstance.get("intGridCsv").asArray();
        for (int i = 0; i < cellCount; ++i)
        {
            const int raw = i < static_cast<int>(csv.size()) ? csv[static_cast<std::size_t>(i)].asInt(0) : 0;
            const auto infoFound = def.rawValues.find(raw);
            const RawCellInfo info = infoFound != def.rawValues.end()
                                         ? infoFound->second
                                         : RawCellInfo{"value_" + std::to_string(raw), CellRole::Empty};
            level.cells.push_back({raw, info.identifier, info.role});
        }

        if (outMap.levels.empty())
        {
            outMap.width = level.width;
            outMap.height = level.height;
            outMap.gridSize = level.gridSize;
        }

        outMap.levels.push_back(std::move(level));
    }

    std::sort(
        outMap.levels.begin(),
        outMap.levels.end(),
        [](const TerrainLevel& lhs, const TerrainLevel& rhs) { return lhs.index < rhs.index; });

    return !outMap.levels.empty();
}

int inferLayerLevelFromStack(const SimpleJson::Value::Array& layerInstances, std::size_t layerIndex)
{
    // LDtk exports layer instances from front to back, so the gameplay level for
    // a non-terrain layer is the first Level_N layer behind it in the exported stack.
    for (std::size_t i = layerIndex + 1; i < layerInstances.size(); ++i)
    {
        int levelIndex = 0;
        if (parseLevelIndex(layerInstances[i].get("__identifier").asString(), levelIndex))
        {
            return levelIndex;
        }
    }

    for (std::size_t i = layerIndex; i > 0; --i)
    {
        int levelIndex = 0;
        if (parseLevelIndex(layerInstances[i - 1].get("__identifier").asString(), levelIndex))
        {
            return levelIndex;
        }
    }

    return 0;
}

sf::Vector2f readEntityPosition(const SimpleJson::Value& entity)
{
    return entity.contains("__worldX") && entity.contains("__worldY")
               ? sf::Vector2f{
                     static_cast<float>(entity.get("__worldX").asDouble()),
                     static_cast<float>(entity.get("__worldY").asDouble())}
               : arrayVector2f(entity.get("px"));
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
        const sf::Vector2f source = arrayVector2f(tile.get("src"));
        outLayer.tiles.push_back(
            {
                {
                    {
                        static_cast<int>(source.x),
                        static_cast<int>(source.y),
                    },
                    {outLayer.tileSize, outLayer.tileSize},
                },
                layerOffset + arrayVector2f(tile.get("px")),
            });
    };

    for (const SimpleJson::Value& tile :
         layer.get("autoLayerTiles").asArray())
    {
        append(tile);
    }
    for (const SimpleJson::Value& tile :
         layer.get("gridTiles").asArray())
    {
        append(tile);
    }
}

bool parseAuthoredRenderData(
    const LdtkProjectSource& source,
    const SimpleJson::Value& root,
    const MapRuntime& map,
    AuthoredRenderData& outRender)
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
        const bool terrainLayer =
            parseLevelIndex(identifier, levelIndex);
        if (!terrainLayer)
        {
            levelIndex = inferLayerLevelFromStack(layers, layerIndex);
        }

        AuthoredRenderLayerDto authoredLayer;
        authoredLayer.role = terrainLayer
                                 ? AuthoredRenderLayerRole::Terrain
                             : identifier == "OnRampP1"
                                 ? AuthoredRenderLayerRole::OnRamp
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
        if (authoredLayer.role !=
            AuthoredRenderLayerRole::ShorelineFoam)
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
                    arrayVector2f(entity.get("__pivot")),
                });
        }
    }

    return true;
}

void assignOnRampProtectedCells(
    const SimpleJson::Value& root,
    const MapRuntime& map,
    std::vector<AuthoredRampDto>& ramps)
{
    if (root.get("levels").asArray().empty() || map.gridSize <= 0)
    {
        return;
    }

    const SimpleJson::Value& level = root.get("levels").asArray().front();
    const sf::Vector2f levelOffset{
        static_cast<float>(level.get("worldX").asInt(0)),
        static_cast<float>(level.get("worldY").asInt(0)),
    };
    std::vector<GridCell> authoredCells;
    for (const SimpleJson::Value& layer :
         level.get("layerInstances").asArray())
    {
        if (layer.get("__identifier").asStringOr("") != "OnRampP1")
        {
            continue;
        }

        const sf::Vector2f layerOffset = levelOffset + sf::Vector2f{
            static_cast<float>(layer.get("__pxTotalOffsetX").asInt(0)),
            static_cast<float>(layer.get("__pxTotalOffsetY").asInt(0)),
        };
        const auto appendCell = [&](const SimpleJson::Value& tile)
        {
            const sf::Vector2f world =
                layerOffset + arrayVector2f(tile.get("px"));
            const GridCell cell{
                static_cast<int>(std::floor(world.x / map.gridSize)),
                static_cast<int>(std::floor(world.y / map.gridSize)),
            };
            if (std::find(
                    authoredCells.begin(),
                    authoredCells.end(),
                    cell) == authoredCells.end())
            {
                authoredCells.push_back(cell);
            }
        };
        for (const SimpleJson::Value& tile :
             layer.get("autoLayerTiles").asArray())
        {
            appendCell(tile);
        }
        for (const SimpleJson::Value& tile :
             layer.get("gridTiles").asArray())
        {
            appendCell(tile);
        }
    }

    const auto adjacent = [](GridCell lhs, GridCell rhs)
    {
        return std::abs(lhs.x - rhs.x) + std::abs(lhs.y - rhs.y) == 1;
    };
    for (AuthoredRampDto& ramp : ramps)
    {
        const sf::Vector2f entrance =
            rampLowerPortalInteriorPoint(ramp);
        const GridCell seed{
            static_cast<int>(std::floor(entrance.x / map.gridSize)),
            static_cast<int>(std::floor(entrance.y / map.gridSize)),
        };
        const auto seedFound = std::find(
            authoredCells.begin(),
            authoredCells.end(),
            seed);
        if (seedFound == authoredCells.end())
        {
            continue;
        }

        std::vector<bool> visited(authoredCells.size(), false);
        std::queue<std::size_t> pending;
        const std::size_t seedIndex = static_cast<std::size_t>(
            std::distance(authoredCells.begin(), seedFound));
        pending.push(seedIndex);
        visited[seedIndex] = true;
        while (!pending.empty())
        {
            const std::size_t current = pending.front();
            pending.pop();
            ramp.protectedUpperCells.push_back(authoredCells[current]);

            for (std::size_t candidate = 0;
                 candidate < authoredCells.size();
                 ++candidate)
            {
                if (!visited[candidate] &&
                    adjacent(authoredCells[current], authoredCells[candidate]))
                {
                    visited[candidate] = true;
                    pending.push(candidate);
                }
            }
        }
    }
}

bool parseEntitySpawns(
    const SimpleJson::Value& root,
    const std::map<int, TilesetTagInfo>& collisionTilesets,
    const std::map<int, TilesetTagInfo>& interactionTilesets,
    const std::map<int, TilesetTagInfo>& attackRangeTilesets,
    std::vector<AuthoredEntityDto>& outEntities,
    std::vector<AuthoredRampDto>& outRamps)
{
    if (root.get("levels").asArray().empty())
    {
        return false;
    }

    int heroCount = 0;
    const SimpleJson::Value& levelJson = root.get("levels").asArray().front();
    const sf::Vector2f levelOrigin{
        static_cast<float>(levelJson.get("worldX").asInt(0)),
        static_cast<float>(levelJson.get("worldY").asInt(0)),
    };
    const SimpleJson::Value::Array& layerInstances = levelJson.get("layerInstances").asArray();

    for (std::size_t layerIndex = 0; layerIndex < layerInstances.size(); ++layerIndex)
    {
        const SimpleJson::Value& layerInstance = layerInstances[layerIndex];
        if (!layerInstance.get("entityInstances").isArray() ||
            layerInstance.get("entityInstances").asArray().empty())
        {
            continue;
        }

        const int entityLevel = inferLayerLevelFromStack(layerInstances, layerIndex);
        const std::string entityLayerIdentifier = layerInstance.get("__identifier").asString();
        const int entityGridSize = layerInstance.get("__gridSize").asInt(8);
        const sf::Vector2f layerOrigin =
            levelOrigin + sf::Vector2f{
                static_cast<float>(
                    layerInstance.get("__pxTotalOffsetX").asInt(0)),
                static_cast<float>(
                    layerInstance.get("__pxTotalOffsetY").asInt(0)),
            };
        std::cout << "[LDtk] Entity layer " << entityLayerIdentifier << " assigned to Level_" << entityLevel << "\n";
        for (const SimpleJson::Value& entity : layerInstance.get("entityInstances").asArray())
        {
            const std::string identifier = entity.get("__identifier").asString();
            const EntityKind kind =
                LdtkEntitySemantics::kindFromIdentifier(identifier);
            // LDtk can also contain visual reference entities used to author
            // runtime UI layouts. Only identifiers with explicit gameplay
            // semantics become world entities.
            if (kind == EntityKind::Unknown)
            {
                continue;
            }
            if (kind == EntityKind::Hero)
            {
                ++heroCount;
                if (heroCount > 1)
                {
                    continue;
                }
            }

            AuthoredEntityDto authoredEntity;
            authoredEntity.sourceInstanceId =
                entity.get("iid").asStringOr("");
            authoredEntity.identifier = identifier;
            EntitySpawn& spawn = authoredEntity.spawn;
            spawn.kind = kind;
            spawn.position = readEntityPosition(entity);
            spawn.currentLevel = entityLevel;
            spawn.collisionCells =
                readEntityAreaCells(entity, collisionTilesets);
            spawn.interactionCells =
                readEntityAreaCells(entity, interactionTilesets);
            spawn.attackRangeCells =
                readEntityAreaCells(entity, attackRangeTilesets);
            spawn.movementPoints = readEntityPointField(
                entity,
                "Point",
                entityGridSize,
                layerOrigin);
            if (isRampKind(kind))
            {
                outRamps.push_back(
                    makeRampGeometry(entity, entityLevel, kind));
            }
            outEntities.push_back(std::move(authoredEntity));
        }
    }

    if (heroCount != 1)
    {
        std::cerr << "[LDtk] Expected exactly one Hero entity, found " << heroCount << "\n";
        return false;
    }

    const auto hero = std::find_if(
        outEntities.begin(),
        outEntities.end(),
        [](const AuthoredEntityDto& authored)
        {
            return authored.spawn.kind == EntityKind::Hero;
        });
    if (hero != outEntities.end())
    {
        std::cout << "[LDtk] Hero spawn=(" << hero->spawn.position.x
                  << ", " << hero->spawn.position.y << ")\n";
    }
    std::cout << "[LDtk] Entity spawns=" << outEntities.size()
              << "\n";
    std::cout << "[LDtk] Ramp geometries=" << outRamps.size() << "\n";
    for (const AuthoredEntityDto& authored : outEntities)
    {
        const EntitySpawn& spawn = authored.spawn;
        std::cout << "[LDtk] Entity " << authored.identifier
                  << " level=" << spawn.currentLevel << " position=("
                  << spawn.position.x << ", " << spawn.position.y
                  << ") collisionCells=" << spawn.collisionCells.size()
                  << " interactionCells=" << spawn.interactionCells.size()
                  << " attackRangeCells=" << spawn.attackRangeCells.size()
                  << " movementPoints=" << spawn.movementPoints.size()
                  << "\n";
    }
    return true;
}

void printLevelDebug(const MapRuntime& map)
{
    for (const TerrainLevel& level : map.levels)
    {
        const std::size_t walkableCount = std::count_if(
            level.cells.begin(),
            level.cells.end(),
            [](const TerrainCell& cell) { return cell.role == CellRole::Walkable; });
        const std::size_t wallCount = std::count_if(
            level.cells.begin(),
            level.cells.end(),
            [](const TerrainCell& cell) { return cell.role == CellRole::Wall; });

        std::cout << "[LDtk] " << level.identifier << ": width=" << level.width << " height=" << level.height
                  << " gridSize=" << level.gridSize << " walkable=" << walkableCount << " walls=" << wallCount
                  << "\n";
    }
}
}

bool LdtkWorldLoader::build(
    const LdtkProjectSource& source,
    AuthoredWorldDto& outWorld) const
{
    outWorld = {};
    MapRuntime& outMap = outWorld.world;
    const SimpleJson::Value& root = source.root();

    const std::map<int, LayerDefInfo> defsByIndex = readLayerDefs(root);
    if (defsByIndex.empty())
    {
        std::cerr << "[LDtk] No Level_N IntGrid layer definitions found\n";
        return false;
    }

    if (!parseTerrainInstances(root, defsByIndex, outMap))
    {
        std::cerr << "[LDtk] No Level_N layer instances found\n";
        return false;
    }

    printLevelDebug(outMap);

    const std::map<int, TilesetTagInfo> collisionTilesets =
        readTaggedTilesets(root, "Collision");
    const std::map<int, TilesetTagInfo> interactionTilesets =
        readTaggedTilesets(root, "Interaction_Range");
    const std::map<int, TilesetTagInfo> attackRangeTilesets =
        readTaggedTilesets(root, "Attack_Range");
    readEntityPrefabGeometries(
        root,
        collisionTilesets,
        interactionTilesets,
        attackRangeTilesets,
        outMap);

    if (!parseAuthoredRenderData(
            source,
            root,
            outMap,
            outWorld.render))
    {
        return false;
    }

    if (!parseEntitySpawns(
            root,
            collisionTilesets,
            interactionTilesets,
            attackRangeTilesets,
            outWorld.entities,
            outWorld.ramps))
    {
        return false;
    }

    assignOnRampProtectedCells(root, outMap, outWorld.ramps);

    return true;
}
