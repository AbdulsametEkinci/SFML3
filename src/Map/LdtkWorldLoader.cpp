#include "LdtkWorldLoader.hpp"

#include "TerrainAlgorithms.hpp"
#include "TraversalGeometry.hpp"
#include "../Utility/SimpleJson.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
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
    int tilesetUid = -1;
    std::map<int, RawCellInfo> rawValues;
};

struct CollisionArea
{
    CollisionShape shape = CollisionShape::Rectangle;
    sf::FloatRect localRect;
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

int arrayInt(const SimpleJson::Value& value, std::size_t index, int fallback = 0)
{
    const auto& array = value.asArray();
    return index < array.size() ? array[index].asInt(fallback) : fallback;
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

sf::IntRect readTileRect(const SimpleJson::Value& value)
{
    return {
        {value.get("x").asInt(), value.get("y").asInt()},
        {value.get("w").asInt(), value.get("h").asInt()},
    };
}

int readTileTilesetUid(const SimpleJson::Value& value, int fallback = -1)
{
    return value.get("tilesetUid").asInt(fallback);
}

bool pathExists(const std::filesystem::path& path)
{
    std::error_code error;
    return std::filesystem::exists(path, error);
}

std::filesystem::path findProjectRoot(std::filesystem::path start)
{
    std::error_code error;
    start = std::filesystem::absolute(start, error);
    if (error)
    {
        return {};
    }

    if (std::filesystem::is_regular_file(start, error))
    {
        start = start.parent_path();
    }

    while (!start.empty())
    {
        if (pathExists(start / "SFML3.vcxproj"))
        {
            return start;
        }

        const std::filesystem::path parent = start.parent_path();
        if (parent == start)
        {
            break;
        }
        start = parent;
    }

    return {};
}

std::filesystem::path locateReadableFile(const std::filesystem::path& requested)
{
    const std::filesystem::path projectRoot = findProjectRoot(std::filesystem::current_path());
    if (!projectRoot.empty() && !requested.is_absolute())
    {
        const std::filesystem::path fromProjectRoot = projectRoot / requested;
        if (pathExists(fromProjectRoot))
        {
            return fromProjectRoot;
        }
    }

    if (pathExists(requested))
    {
        return requested;
    }

    const std::filesystem::path fromCwd = std::filesystem::current_path() / requested;
    if (pathExists(fromCwd))
    {
        return fromCwd;
    }

    return requested;
}

std::filesystem::path resolveAssetPath(
    const std::filesystem::path& ldtkPath,
    const std::filesystem::path& projectRoot,
    const std::string& relPath)
{
    if (relPath.empty())
    {
        return {};
    }

    std::vector<std::filesystem::path> candidates;
    const std::filesystem::path raw(relPath);
    if (raw.is_absolute())
    {
        candidates.push_back(raw);
    }
    else
    {
        candidates.push_back(ldtkPath.parent_path() / raw);
        candidates.push_back(std::filesystem::current_path() / raw);
    }

    std::string normalized = relPath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    const std::string marker = "Assets/";
    const std::size_t assetsPos = normalized.find(marker);
    if (assetsPos != std::string::npos)
    {
        const std::filesystem::path assetsSuffix(normalized.substr(assetsPos));
        if (!projectRoot.empty())
        {
            candidates.push_back(projectRoot / assetsSuffix);
        }
        candidates.push_back(std::filesystem::current_path() / assetsSuffix);
    }

    for (const std::filesystem::path& candidate : candidates)
    {
        const std::filesystem::path clean = candidate.lexically_normal();
        if (pathExists(clean))
        {
            return clean;
        }
    }

    return candidates.empty() ? std::filesystem::path{} : candidates.front().lexically_normal();
}

std::map<int, sf::IntRect> readEntityDefinitionTileRects(const SimpleJson::Value& root)
{
    std::map<int, sf::IntRect> rects;
    for (const SimpleJson::Value& entityDef : root.get("defs").get("entities").asArray())
    {
        const int uid = entityDef.get("uid").asInt(-1);
        const SimpleJson::Value& tileRect = entityDef.get("tileRect");
        if (uid >= 0 && tileRect.isObject())
        {
            rects[uid] = readTileRect(tileRect);
        }
    }
    return rects;
}

std::map<int, int> readEntityDefinitionTilesets(const SimpleJson::Value& root)
{
    std::map<int, int> tilesets;
    for (const SimpleJson::Value& entityDef : root.get("defs").get("entities").asArray())
    {
        const int uid = entityDef.get("uid").asInt(-1);
        if (uid < 0)
        {
            continue;
        }

        int tilesetUid = entityDef.get("tilesetId").asInt(-1);
        if (const SimpleJson::Value& tileRect = entityDef.get("tileRect"); tileRect.isObject())
        {
            tilesetUid = readTileTilesetUid(tileRect, tilesetUid);
        }
        tilesets[uid] = tilesetUid;
    }
    return tilesets;
}

CollisionArea fallbackHeroCollision()
{
    return {CollisionShape::Rectangle, {{32.0f, 64.0f}, {32.0f, 20.0f}}};
}

CollisionArea fallbackEntityCollision(const sf::IntRect& tileRect)
{
    const float width = static_cast<float>(tileRect.size.x);
    const float height = static_cast<float>(tileRect.size.y);
    return {CollisionShape::Rectangle, {{width * 0.35f, height * 0.75f}, {width * 0.3f, height * 0.18f}}};
}

CollisionShape collisionShapeFromTagName(const std::string& tagName)
{
    if (contains(tagName, "elliptic") || contains(tagName, "ellipse") || contains(tagName, "oval"))
    {
        return CollisionShape::Ellipse;
    }

    return CollisionShape::Rectangle;
}

const char* collisionShapeName(CollisionShape shape)
{
    switch (shape)
    {
    case CollisionShape::Rectangle:
        return "rectangle";
    case CollisionShape::Ellipse:
        return "ellipse";
    }

    return "unknown";
}

CollisionArea parseCollisionArea(
    const SimpleJson::Value& root,
    int tilesetUid,
    const sf::IntRect& entityTileRect,
    CollisionArea fallback)
{
    for (const SimpleJson::Value& tileset : root.get("defs").get("tilesets").asArray())
    {
        if (tileset.get("uid").asInt(-1) != tilesetUid)
        {
            continue;
        }

        const int tileSize = tileset.get("tileGridSize").asInt(0);
        int columns = tileset.get("__cWid").asInt(0);
        if (columns <= 0 && tileSize > 0)
        {
            columns = tileset.get("pxWid").asInt(0) / tileSize;
        }
        if (tileSize <= 0 || columns <= 0)
        {
            break;
        }

        int minX = std::numeric_limits<int>::max();
        int minY = std::numeric_limits<int>::max();
        int maxX = std::numeric_limits<int>::lowest();
        int maxY = std::numeric_limits<int>::lowest();
        CollisionShape shape = fallback.shape;
        bool foundTaggedTile = false;

        for (const SimpleJson::Value& enumTag : tileset.get("enumTags").asArray())
        {
            const std::string tagName = toLower(enumTag.get("enumValueId").asString());
            if (!contains(tagName, "collision"))
            {
                continue;
            }

            for (const SimpleJson::Value& tileIdValue : enumTag.get("tileIds").asArray())
            {
                const int tileId = tileIdValue.asInt(-1);
                if (tileId < 0)
                {
                    continue;
                }

                const int tileX = (tileId % columns) * tileSize;
                const int tileY = (tileId / columns) * tileSize;
                const int tileRight = tileX + tileSize;
                const int tileBottom = tileY + tileSize;

                const int entityLeft = entityTileRect.position.x;
                const int entityTop = entityTileRect.position.y;
                const int entityRight = entityTileRect.position.x + entityTileRect.size.x;
                const int entityBottom = entityTileRect.position.y + entityTileRect.size.y;

                const int left = std::max(tileX, entityLeft);
                const int top = std::max(tileY, entityTop);
                const int right = std::min(tileRight, entityRight);
                const int bottom = std::min(tileBottom, entityBottom);
                if (left >= right || top >= bottom)
                {
                    continue;
                }

                if (!foundTaggedTile)
                {
                    shape = collisionShapeFromTagName(tagName);
                    foundTaggedTile = true;
                }

                minX = std::min(minX, left - entityLeft);
                minY = std::min(minY, top - entityTop);
                maxX = std::max(maxX, right - entityLeft);
                maxY = std::max(maxY, bottom - entityTop);
            }
        }

        if (minX < maxX && minY < maxY)
        {
            return {
                shape,
                {
                    {static_cast<float>(minX), static_cast<float>(minY)},
                    {static_cast<float>(maxX - minX), static_cast<float>(maxY - minY)},
                },
            };
        }

        break;
    }

    return fallback;
}

std::optional<TraversalSurface> makeTraversalSurface(
    const std::string& identifier,
    const sf::IntRect& entityTileRect)
{
    if (identifier != "Ramp" || entityTileRect.size.x <= 0 || entityTileRect.size.y <= 0)
    {
        return std::nullopt;
    }

    constexpr float rampEdgeSpacing = 64.0f;
    const float width = static_cast<float>(entityTileRect.size.x);
    const float height = static_cast<float>(entityTileRect.size.y);
    const float edgeSpacing = std::min(rampEdgeSpacing, height);
    const float offsetY = height - edgeSpacing;

    const sf::Vector2f upperRight{width, 0.0f};
    const sf::Vector2f lowerRight{width, edgeSpacing};
    const sf::Vector2f lowerLeft{0.0f, height};
    const sf::Vector2f upperLeft{0.0f, offsetY};

    return TraversalSurface{
        LineSegment{upperRight, upperLeft},
        LineSegment{lowerRight, lowerLeft},
        LineSegment{upperLeft, lowerLeft},
        LineSegment{upperRight, lowerRight},
        LineSegment{{0.0f, offsetY}, {width, offsetY}},
        LineSegment{{0.0f, height}, {width, height}},
        sf::FloatRect{{0.0f, 0.0f}, {width, height}},
    };
}

CollisionArea parseHeroCollisionArea(const SimpleJson::Value& root, int tilesetUid, const sf::IntRect& heroTileRect)
{
    return parseCollisionArea(root, tilesetUid, heroTileRect, fallbackHeroCollision());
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
        def.tilesetUid = layerDef.get("tilesetDefUid").asInt(-1);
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

std::vector<TilesetDef> readTilesets(
    const SimpleJson::Value& root,
    const std::filesystem::path& ldtkPath,
    const std::filesystem::path& projectRoot)
{
    std::vector<TilesetDef> tilesets;

    for (const SimpleJson::Value& tilesetJson : root.get("defs").get("tilesets").asArray())
    {
        TilesetDef tileset;
        tileset.uid = tilesetJson.get("uid").asInt(-1);
        tileset.identifier = tilesetJson.get("identifier").asString();
        tileset.relPath = tilesetJson.get("relPath").asString();
        tileset.tileGridSize = tilesetJson.get("tileGridSize").asInt(0);
        tileset.width = tilesetJson.get("pxWid").asInt(0);
        tileset.height = tilesetJson.get("pxHei").asInt(0);
        tileset.columns = tilesetJson.get("__cWid").asInt(0);
        if (tileset.columns <= 0 && tileset.tileGridSize > 0)
        {
            tileset.columns = tileset.width / tileset.tileGridSize;
        }
        tileset.resolvedPath = resolveAssetPath(ldtkPath, projectRoot, tileset.relPath).string();
        tilesets.push_back(std::move(tileset));
    }

    return tilesets;
}

bool parseTerrainInstances(
    const SimpleJson::Value& root,
    const std::map<int, LayerDefInfo>& defsByIndex,
    MapRuntime& outMap)
{
    std::size_t stableOrder = 0;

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
        level.tilesetUid = layerInstance.get("__tilesetDefUid").asInt(def.tilesetUid);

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

        for (const SimpleJson::Value& tile : layerInstance.get("autoLayerTiles").asArray())
        {
            const sf::Vector2f px = arrayVector2f(tile.get("px"));
            const int srcX = arrayInt(tile.get("src"), 0);
            const int srcY = arrayInt(tile.get("src"), 1);

            VisualTile visual;
            visual.levelIndex = level.index;
            visual.tilesetUid = layerInstance.get("__tilesetDefUid").asInt(level.tilesetUid);
            visual.position = px;
            visual.textureRect = {{srcX, srcY}, {level.gridSize, level.gridSize}};
            visual.cell = {
                level.gridSize > 0 ? static_cast<int>(px.x) / level.gridSize : 0,
                level.gridSize > 0 ? static_cast<int>(px.y) / level.gridSize : 0,
            };
            visual.stableOrder = stableOrder++;
            level.visualTiles.push_back(visual);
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

int inferEntityLayerLevelFromStack(const SimpleJson::Value::Array& layerInstances, std::size_t layerIndex)
{
    // LDtk exports layer instances from front to back, so the gameplay level for
    // an entity layer is the first Level_N layer behind it in the exported stack.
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

sf::Vector2f readEntityPivot(const SimpleJson::Value& entity)
{
    return arrayVector2f(entity.get("__pivot"), {0.0f, 0.0f});
}

sf::Vector2f visualSize(const sf::IntRect& textureRect, sf::Vector2f scale)
{
    return {
        static_cast<float>(textureRect.size.x) * scale.x,
        static_cast<float>(textureRect.size.y) * scale.y,
    };
}

sf::Vector2f collisionCenter(sf::Vector2f position, const sf::FloatRect& localRect, sf::Vector2f scale)
{
    return {
        position.x + (localRect.position.x + localRect.size.x * 0.5f) * scale.x,
        position.y + (localRect.position.y + localRect.size.y * 0.5f) * scale.y,
    };
}

sf::Vector2f topLeftFromStandingPoint(
    const SimpleJson::Value& entity,
    sf::Vector2f standingPoint,
    const sf::IntRect& textureRect,
    sf::Vector2f scale)
{
    const sf::Vector2f pivot = readEntityPivot(entity);
    const sf::Vector2f size = visualSize(textureRect, scale);
    return {
        standingPoint.x - pivot.x * size.x,
        standingPoint.y - pivot.y * size.y,
    };
}

int resolveEntityLevelAtStandingPoint(const MapRuntime& map, sf::Vector2f standingPoint, int fallbackLevel)
{
    int resolvedLevel = fallbackLevel;
    bool foundWalkable = false;

    for (const TerrainLevel& level : map.levels)
    {
        if (level.gridSize <= 0)
        {
            continue;
        }

        const int cellX = static_cast<int>(std::floor(standingPoint.x / static_cast<float>(level.gridSize)));
        const int cellY = static_cast<int>(std::floor(standingPoint.y / static_cast<float>(level.gridSize)));
        if (!level.inside(cellX, cellY))
        {
            continue;
        }

        if (TerrainAlgorithms::isWalkable(level.at(cellX, cellY)))
        {
            resolvedLevel = level.index;
            foundWalkable = true;
        }
    }

    return foundWalkable ? resolvedLevel : fallbackLevel;
}

sf::Vector2f readEntityScale(
    const SimpleJson::Value& entity,
    const sf::IntRect& textureRect,
    sf::Vector2f fallback)
{
    if (textureRect.size.x <= 0 || textureRect.size.y <= 0)
    {
        return fallback;
    }

    const int entityWidth = entity.get("width").asInt(textureRect.size.x);
    const int entityHeight = entity.get("height").asInt(textureRect.size.y);
    if (entityWidth == textureRect.size.x && entityHeight == textureRect.size.y)
    {
        return fallback;
    }

    return {
        static_cast<float>(entityWidth) / static_cast<float>(textureRect.size.x),
        static_cast<float>(entityHeight) / static_cast<float>(textureRect.size.y),
    };
}

void readEntityVisual(
    const SimpleJson::Value& entity,
    const std::map<int, sf::IntRect>& entityTileRects,
    const std::map<int, int>& entityTilesets,
    sf::IntRect& outTextureRect,
    int& outTilesetUid)
{
    const int defUid = entity.get("defUid").asInt(-1);
    if (const SimpleJson::Value& tile = entity.get("__tile"); tile.isObject())
    {
        outTextureRect = readTileRect(tile);
        outTilesetUid = readTileTilesetUid(tile, -1);
        return;
    }

    const auto rectFound = entityTileRects.find(defUid);
    if (rectFound != entityTileRects.end())
    {
        outTextureRect = rectFound->second;
    }

    const auto tilesetFound = entityTilesets.find(defUid);
    if (tilesetFound != entityTilesets.end())
    {
        outTilesetUid = tilesetFound->second;
    }
}

bool parseEntitySpawns(const SimpleJson::Value& root, HeroSpawn& outHeroSpawn, MapRuntime& outMap)
{
    const auto entityTileRects = readEntityDefinitionTileRects(root);
    const auto entityTilesets = readEntityDefinitionTilesets(root);

    if (root.get("levels").asArray().empty())
    {
        return false;
    }

    int heroCount = 0;
    const SimpleJson::Value& levelJson = root.get("levels").asArray().front();
    const SimpleJson::Value::Array& layerInstances = levelJson.get("layerInstances").asArray();

    for (std::size_t layerIndex = 0; layerIndex < layerInstances.size(); ++layerIndex)
    {
        const SimpleJson::Value& layerInstance = layerInstances[layerIndex];
        if (layerInstance.get("__type").asString() != "Entities" || !layerInstance.get("entityInstances").isArray())
        {
            continue;
        }

        const int entityLevel = inferEntityLayerLevelFromStack(layerInstances, layerIndex);
        const std::string entityLayerIdentifier = layerInstance.get("__identifier").asString();
        std::cout << "[LDtk] Entity layer " << entityLayerIdentifier << " assigned to Level_" << entityLevel << "\n";
        for (const SimpleJson::Value& entity : layerInstance.get("entityInstances").asArray())
        {
            const std::string identifier = entity.get("__identifier").asString();
            if (identifier == "Hero")
            {
                ++heroCount;
                if (heroCount > 1)
                {
                    continue;
                }

                outHeroSpawn.position = readEntityPosition(entity);
                outHeroSpawn.currentLevel = entityLevel;
                readEntityVisual(
                    entity,
                    entityTileRects,
                    entityTilesets,
                    outHeroSpawn.textureRect,
                    outHeroSpawn.tilesetUid);
                outHeroSpawn.scale = readEntityScale(entity, outHeroSpawn.textureRect, outHeroSpawn.scale);
                const CollisionArea collision =
                    parseHeroCollisionArea(root, outHeroSpawn.tilesetUid, outHeroSpawn.textureRect);
                outHeroSpawn.collisionShape = collision.shape;
                outHeroSpawn.collisionLocalRect = collision.localRect;
                outHeroSpawn.standingPoint =
                    collisionCenter(outHeroSpawn.position, outHeroSpawn.collisionLocalRect, {1.0f, 1.0f});
                continue;
            }

            EntitySpawn spawn;
            spawn.identifier = identifier;
            spawn.position = readEntityPosition(entity);
            spawn.currentLevel = entityLevel;
            readEntityVisual(entity, entityTileRects, entityTilesets, spawn.textureRect, spawn.tilesetUid);
            spawn.scale = readEntityScale(entity, spawn.textureRect, spawn.scale);
            spawn.traversalSurface = makeTraversalSurface(spawn.identifier, spawn.textureRect);
            spawn.blocksMovement = !spawn.traversalSurface.has_value();
            const CollisionArea collision = parseCollisionArea(
                root,
                spawn.tilesetUid,
                spawn.textureRect,
                fallbackEntityCollision(spawn.textureRect));
            spawn.collisionShape = collision.shape;
            spawn.collisionLocalRect = collision.localRect;
            spawn.standingPoint = collisionCenter(spawn.position, spawn.collisionLocalRect, spawn.scale);
            if (spawn.traversalSurface)
            {
                const sf::Vector2f offsetMidpoint = TraversalGeometry::midpoint(spawn.traversalSurface->offset);
                spawn.standingPoint = {
                    spawn.position.x + offsetMidpoint.x * spawn.scale.x,
                    spawn.position.y + offsetMidpoint.y * spawn.scale.y,
                };
            }
            outMap.entitySpawns.push_back(std::move(spawn));
        }
    }

    if (heroCount != 1)
    {
        std::cerr << "[LDtk] Expected exactly one Hero entity, found " << heroCount << "\n";
        return false;
    }

    std::cout << "[LDtk] Hero spawn=(" << outHeroSpawn.position.x << ", " << outHeroSpawn.position.y
              << ") tileset=" << outHeroSpawn.tilesetUid << "\n";
    std::cout << "[LDtk] Hero collision shape=" << collisionShapeName(outHeroSpawn.collisionShape) << " local rect=("
              << outHeroSpawn.collisionLocalRect.position.x << ", "
              << outHeroSpawn.collisionLocalRect.position.y << ", " << outHeroSpawn.collisionLocalRect.size.x
              << ", " << outHeroSpawn.collisionLocalRect.size.y << ")\n";
    std::cout << "[LDtk] Static entity spawns=" << outMap.entitySpawns.size() << "\n";
    for (const EntitySpawn& spawn : outMap.entitySpawns)
    {
        std::cout << "[LDtk] Entity " << spawn.identifier << " level=" << spawn.currentLevel << " position=("
                  << spawn.position.x << ", " << spawn.position.y << ") tileset=" << spawn.tilesetUid
                  << " collision shape=" << collisionShapeName(spawn.collisionShape) << " local rect=("
                  << spawn.collisionLocalRect.position.x << ", " << spawn.collisionLocalRect.position.y << ", "
                  << spawn.collisionLocalRect.size.x << ", " << spawn.collisionLocalRect.size.y << ")"
                  << " traversal=" << (spawn.traversalSurface ? "yes" : "no")
                  << " blocksMovement=" << (spawn.blocksMovement ? "yes" : "no") << "\n";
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
            [](const TerrainCell& cell) { return TerrainAlgorithms::isWalkable(cell); });
        const std::size_t wallCount = std::count_if(
            level.cells.begin(),
            level.cells.end(),
            [](const TerrainCell& cell) { return TerrainAlgorithms::isWall(cell); });

        std::cout << "[LDtk] " << level.identifier << ": width=" << level.width << " height=" << level.height
                  << " gridSize=" << level.gridSize << " walkable=" << walkableCount << " walls=" << wallCount
                  << " visualTiles=" << level.visualTiles.size() << "\n";
    }
}
}

bool LdtkWorldLoader::loadFromFile(const std::string& path, MapRuntime& outMap, HeroSpawn& outHeroSpawn)
{
    outMap = MapRuntime{};
    outHeroSpawn = HeroSpawn{};

    const std::filesystem::path ldtkPath = locateReadableFile(std::filesystem::path(path));
    SimpleJson::Value root;
    std::string error;
    if (!SimpleJson::parseFile(ldtkPath, root, error))
    {
        std::cerr << "[LDtk] " << error << "\n";
        return false;
    }

    const std::filesystem::path projectRoot = findProjectRoot(ldtkPath);
    outMap.tilesets = readTilesets(root, ldtkPath, projectRoot);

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

    if (!parseEntitySpawns(root, outHeroSpawn, outMap))
    {
        return false;
    }

    TerrainAlgorithms::buildCollisionMasks(outMap);
    TerrainAlgorithms::buildOccluderGroups(outMap);

    return true;
}
