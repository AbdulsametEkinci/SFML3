#include "LdtkWorldLoader.hpp"

#include "LdtkPathResolver.hpp"
#include "TerrainAlgorithms.hpp"
#include "TraversalGeometry.hpp"
#include "../Utility/SimpleJson.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <iostream>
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

struct CollisionMargins
{
    float left = 0.0f;
    float right = 0.0f;
    float top = 0.0f;
    float bottom = 0.0f;
};

struct SupplementalTileRef
{
    int levelIndex = 0;
    std::size_t stableOrder = 0;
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

float vectorLength(sf::Vector2f value)
{
    return std::sqrt(value.x * value.x + value.y * value.y);
}

sf::Vector2f normalizeOrZero(sf::Vector2f value)
{
    const float length = vectorLength(value);
    if (length <= 0.0f)
    {
        return {};
    }

    return {value.x / length, value.y / length};
}

sf::Vector2f segmentMidpoint(const LineSegment& segment)
{
    return {
        (segment.start.x + segment.end.x) * 0.5f,
        (segment.start.y + segment.end.y) * 0.5f,
    };
}

GridPos cellAtPoint(sf::Vector2f point, int gridSize)
{
    if (gridSize <= 0)
    {
        return {};
    }

    return {
        static_cast<int>(std::floor(point.x / static_cast<float>(gridSize))),
        static_cast<int>(std::floor(point.y / static_cast<float>(gridSize))),
    };
}

void appendUniqueCell(std::vector<GridPos>& cells, GridPos cell)
{
    const auto found = std::find(cells.begin(), cells.end(), cell);
    if (found == cells.end())
    {
        cells.push_back(cell);
    }
}

void appendCellsCoveredByRect(std::vector<GridPos>& cells, const sf::FloatRect& rect, int gridSize)
{
    if (gridSize <= 0 || rect.size.x <= 0.0f || rect.size.y <= 0.0f)
    {
        return;
    }

    const float right = rect.position.x + rect.size.x - 0.001f;
    const float bottom = rect.position.y + rect.size.y - 0.001f;
    const int leftCell = static_cast<int>(std::floor(rect.position.x / static_cast<float>(gridSize)));
    const int rightCell = static_cast<int>(std::floor(right / static_cast<float>(gridSize)));
    const int topCell = static_cast<int>(std::floor(rect.position.y / static_cast<float>(gridSize)));
    const int bottomCell = static_cast<int>(std::floor(bottom / static_cast<float>(gridSize)));

    for (int y = topCell; y <= bottomCell; ++y)
    {
        for (int x = leftCell; x <= rightCell; ++x)
        {
            appendUniqueCell(cells, {x, y});
        }
    }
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

CollisionArea fallbackEntityCollision(const sf::IntRect& tileRect)
{
    const float width = static_cast<float>(tileRect.size.x);
    const float height = static_cast<float>(tileRect.size.y);
    return {CollisionShape::Rectangle, {{width * 0.35f, height * 0.75f}, {width * 0.3f, height * 0.18f}}};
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

CollisionArea ellipseColliderFromFrameMargins(
    const sf::IntRect& entityTileRect,
    sf::Vector2f frameSize,
    CollisionMargins margins)
{
    const sf::Vector2f spawnVisualSize{
        static_cast<float>(entityTileRect.size.x),
        static_cast<float>(entityTileRect.size.y),
    };
    const sf::Vector2f centeredFrameOffset{
        (frameSize.x - spawnVisualSize.x) * 0.5f,
        (frameSize.y - spawnVisualSize.y) * 0.5f,
    };

    return {
        CollisionShape::Ellipse,
        {
            {margins.left - centeredFrameOffset.x, margins.top - centeredFrameOffset.y},
            {frameSize.x - margins.left - margins.right, frameSize.y - margins.top - margins.bottom},
        },
    };
}

CollisionArea fullRectCollider(const sf::IntRect& entityTileRect)
{
    return {
        CollisionShape::Rectangle,
        {
            {0.0f, 0.0f},
            {static_cast<float>(entityTileRect.size.x), static_cast<float>(entityTileRect.size.y)},
        },
    };
}

CollisionArea ellipseColliderFromCenterAndRadii(sf::Vector2f localCenter, sf::Vector2f radii)
{
    return {
        CollisionShape::Ellipse,
        {
            {localCenter.x - radii.x, localCenter.y - radii.y},
            {radii.x * 2.0f, radii.y * 2.0f},
        },
    };
}

CollisionArea ellipseColliderFromBottomOffsetAndRadii(
    const sf::IntRect& entityTileRect,
    sf::Vector2f bottomOffset,
    sf::Vector2f radii)
{
    const float height = static_cast<float>(entityTileRect.size.y);
    return ellipseColliderFromCenterAndRadii({bottomOffset.x, height - bottomOffset.y}, radii);
}

CollisionArea castleCollider(const sf::IntRect& entityTileRect)
{
    constexpr float centerX = 160.0f;
    constexpr float bottomOffsetY = 64.0f;
    constexpr float radiusX = 144.0f;
    constexpr float radiusY = 64.0f;
    return ellipseColliderFromBottomOffsetAndRadii(entityTileRect, {centerX, bottomOffsetY}, {radiusX, radiusY});
}

CollisionArea collisionAreaForEntity(const std::string& identifier, const sf::IntRect& entityTileRect)
{
    if (identifier == "Hero" || identifier == "AI_Unit")
    {
        return ellipseColliderFromFrameMargins(entityTileRect, {192.0f, 192.0f}, {72.0f, 72.0f, 112.0f, 48.0f});
    }

    if (identifier == "Sheep")
    {
        return ellipseColliderFromFrameMargins(entityTileRect, {128.0f, 128.0f}, {44.0f, 44.0f, 64.0f, 44.0f});
    }

    if (identifier == "Tree")
    {
        return ellipseColliderFromFrameMargins(entityTileRect, {192.0f, 256.0f}, {64.0f, 64.0f, 208.0f, 16.0f});
    }

    if (identifier == "Castle")
    {
        return castleCollider(entityTileRect);
    }

    if (identifier == "Ramp" || identifier == "RampOut")
    {
        return fullRectCollider(entityTileRect);
    }

    return fallbackEntityCollision(entityTileRect);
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
    const sf::Vector2f levelOffsetCenter{width * 0.5f, offsetY};
    const float levelOffsetHalfHeight = edgeSpacing * 0.5f;
    const LineSegment levelOffset{
        {levelOffsetCenter.x, levelOffsetCenter.y - levelOffsetHalfHeight},
        {levelOffsetCenter.x, levelOffsetCenter.y + levelOffsetHalfHeight},
    };

    return TraversalSurface{
        LineSegment{upperRight, upperLeft},
        LineSegment{lowerRight, lowerLeft},
        LineSegment{upperLeft, lowerLeft},
        LineSegment{upperRight, lowerRight},
        LineSegment{{0.0f, offsetY}, {width, offsetY}},
        levelOffset,
        LineSegment{{0.0f, height}, {width, height}},
        sf::FloatRect{{0.0f, 0.0f}, {width, height}},
    };
}

TraversalSurface toWorldTraversalSurface(
    const TraversalSurface& local,
    sf::Vector2f position,
    sf::Vector2f scale)
{
    const auto toWorld = [position, scale](sf::Vector2f localPoint)
    {
        return sf::Vector2f{
            position.x + localPoint.x * scale.x,
            position.y + localPoint.y * scale.y,
        };
    };

    TraversalSurface world = local;
    world.sideA.start = toWorld(world.sideA.start);
    world.sideA.end = toWorld(world.sideA.end);
    world.sideB.start = toWorld(world.sideB.start);
    world.sideB.end = toWorld(world.sideB.end);
    world.entrance.start = toWorld(world.entrance.start);
    world.entrance.end = toWorld(world.entrance.end);
    world.exit.start = toWorld(world.exit.start);
    world.exit.end = toWorld(world.exit.end);
    world.offset.start = toWorld(world.offset.start);
    world.offset.end = toWorld(world.offset.end);
    world.levelOffset.start = toWorld(world.levelOffset.start);
    world.levelOffset.end = toWorld(world.levelOffset.end);
    world.ground.start = toWorld(world.ground.start);
    world.ground.end = toWorld(world.ground.end);
    world.bounds.position = toWorld(world.bounds.position);
    world.bounds.size = {world.bounds.size.x * scale.x, world.bounds.size.y * scale.y};
    return world;
}

Portal portalToward(const LineSegment& segment, sf::Vector2f interiorReference)
{
    const sf::Vector2f midpoint = segmentMidpoint(segment);
    return {
        segment.start,
        segment.end,
        normalizeOrZero({interiorReference.x - midpoint.x, interiorReference.y - midpoint.y}),
    };
}

RampSurface makeRampSurface(
    RampId id,
    int lowerLevel,
    const TraversalSurface& localSurface,
    sf::Vector2f position,
    sf::Vector2f scale,
    int gridSize)
{
    const TraversalSurface world = toWorldTraversalSurface(localSurface, position, scale);
    const sf::Vector2f lowerCenter = segmentMidpoint(world.entrance);
    const sf::Vector2f upperCenter = segmentMidpoint(world.exit);
    const sf::Vector2f longitudinal = normalizeOrZero({upperCenter.x - lowerCenter.x, upperCenter.y - lowerCenter.y});
    const sf::Vector2f lateral = normalizeOrZero({-longitudinal.y, longitudinal.x});
    const Portal lowerPortal = portalToward(world.entrance, upperCenter);
    const Portal upperPortal = portalToward(world.exit, lowerCenter);

    RampSurface ramp;
    ramp.id = id;
    ramp.lowerLevel = lowerLevel;
    ramp.upperLevel = lowerLevel + 1;
    ramp.lowerPortal = lowerPortal;
    ramp.upperPortal = upperPortal;
    ramp.leftBoundary = world.sideA;
    ramp.rightBoundary = world.sideB;
    ramp.longitudinalAxis = longitudinal;
    ramp.lateralAxis = lateral;
    ramp.broadPhaseBounds = world.bounds;
    appendCellsCoveredByRect(ramp.rampCells, ramp.broadPhaseBounds, gridSize);
    ramp.length = vectorLength({upperCenter.x - lowerCenter.x, upperCenter.y - lowerCenter.y});
    ramp.halfWidth = std::max(vectorLength({world.entrance.end.x - world.entrance.start.x, world.entrance.end.y - world.entrance.start.y}),
                              vectorLength({world.exit.end.x - world.exit.start.x, world.exit.end.y - world.exit.start.y})) *
                     0.5f;

    const float portalCellSampleDistance = static_cast<float>(gridSize) * 0.5f;
    const sf::Vector2f lowerLandingNormal{-lowerPortal.inwardNormal.x, -lowerPortal.inwardNormal.y};
    const sf::Vector2f upperLandingNormal{-upperPortal.inwardNormal.x, -upperPortal.inwardNormal.y};
    appendUniqueCell(
        ramp.lowerPortalCells,
        cellAtPoint(lowerPortal.a + lowerLandingNormal * portalCellSampleDistance, gridSize));
    appendUniqueCell(
        ramp.lowerPortalCells,
        cellAtPoint(lowerPortal.b + lowerLandingNormal * portalCellSampleDistance, gridSize));
    appendUniqueCell(
        ramp.upperPortalCells,
        cellAtPoint(upperPortal.a + upperLandingNormal * portalCellSampleDistance, gridSize));
    appendUniqueCell(
        ramp.upperPortalCells,
        cellAtPoint(upperPortal.b + upperLandingNormal * portalCellSampleDistance, gridSize));
    return ramp;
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
        tileset.resolvedPath = LdtkPathResolver::resolveAssetPath(ldtkPath, projectRoot, tileset.relPath).string();
        tilesets.push_back(std::move(tileset));
    }

    return tilesets;
}

int inferLayerLevelFromStack(const SimpleJson::Value::Array& layerInstances, std::size_t layerIndex);

void appendVisualTileFromLayerTile(
    TerrainLevel& level,
    const SimpleJson::Value& tile,
    int tilesetUid,
    int tileSize,
    std::size_t& stableOrder)
{
    const sf::Vector2f px = arrayVector2f(tile.get("px"));
    const int srcX = arrayInt(tile.get("src"), 0);
    const int srcY = arrayInt(tile.get("src"), 1);
    const int visualTileSize = tileSize > 0 ? tileSize : level.gridSize;

    VisualTile visual;
    visual.levelIndex = level.index;
    visual.tilesetUid = tilesetUid;
    visual.position = px;
    visual.textureRect = {{srcX, srcY}, {visualTileSize, visualTileSize}};
    visual.cell = {
        level.gridSize > 0 ? static_cast<int>(px.x) / level.gridSize : 0,
        level.gridSize > 0 ? static_cast<int>(px.y) / level.gridSize : 0,
    };
    visual.stableOrder = stableOrder++;
    level.visualTiles.push_back(visual);
}

bool parseTerrainInstances(
    const SimpleJson::Value& root,
    const std::map<int, LayerDefInfo>& defsByIndex,
    MapRuntime& outMap,
    std::vector<SupplementalTileRef>& supplementalTiles)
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
            appendVisualTileFromLayerTile(
                level,
                tile,
                layerInstance.get("__tilesetDefUid").asInt(level.tilesetUid),
                level.gridSize,
                stableOrder);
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

    const SimpleJson::Value::Array& layerInstances = levelJson.get("layerInstances").asArray();
    for (std::size_t layerIndex = 0; layerIndex < layerInstances.size(); ++layerIndex)
    {
        const SimpleJson::Value& layerInstance = layerInstances[layerIndex];
        const std::string layerType = layerInstance.get("__type").asStringOr(layerInstance.get("type").asStringOr(""));
        if (layerType != "Tiles")
        {
            continue;
        }

        const int targetLevelIndex = inferLayerLevelFromStack(layerInstances, layerIndex);
        TerrainLevel* targetLevel = TerrainAlgorithms::findLevel(outMap, targetLevelIndex);
        if (!targetLevel)
        {
            continue;
        }

        const int tileSize = layerInstance.get("__gridSize").asInt(targetLevel->gridSize);
        const int tilesetUid = layerInstance.get("__tilesetDefUid").asInt(targetLevel->tilesetUid);
        for (const SimpleJson::Value& tile : layerInstance.get("gridTiles").asArray())
        {
            supplementalTiles.push_back({targetLevelIndex, stableOrder});
            appendVisualTileFromLayerTile(*targetLevel, tile, tilesetUid, tileSize, stableOrder);
        }
    }

    return !outMap.levels.empty();
}

bool marksUpperPortal(const VisualTile& tile, const RampSurface& ramp)
{
    if (tile.levelIndex != ramp.upperLevel)
    {
        return false;
    }

    return std::any_of(
        ramp.upperPortalCells.begin(),
        ramp.upperPortalCells.end(),
        [&tile](const GridPos& portalCell)
        {
            return tile.cell.x == portalCell.x &&
                   (tile.cell.y == portalCell.y || tile.cell.y + 1 == portalCell.y);
        });
}

float squaredDistanceToUpperPortal(const VisualTile& tile, const RampSurface& ramp, int gridSize)
{
    const sf::Vector2f tileCenter{
        tile.position.x + static_cast<float>(gridSize) * 0.5f,
        tile.position.y + static_cast<float>(gridSize) * 0.5f,
    };
    const sf::Vector2f portalCenter{
        (ramp.upperPortal.a.x + ramp.upperPortal.b.x) * 0.5f,
        (ramp.upperPortal.a.y + ramp.upperPortal.b.y) * 0.5f,
    };
    const float dx = tileCenter.x - portalCenter.x;
    const float dy = tileCenter.y - portalCenter.y;
    return dx * dx + dy * dy;
}

void assignTraversalRampIds(
    MapRuntime& map,
    const std::vector<SupplementalTileRef>& supplementalTiles)
{
    std::size_t assignedTileCount = 0;
    for (const SupplementalTileRef& tileRef : supplementalTiles)
    {
        TerrainLevel* level = TerrainAlgorithms::findLevel(map, tileRef.levelIndex);
        if (!level)
        {
            continue;
        }

        const auto marker = std::find_if(
            level->visualTiles.begin(),
            level->visualTiles.end(),
            [&tileRef](const VisualTile& tile)
            {
                return tile.stableOrder == tileRef.stableOrder;
            });
        if (marker == level->visualTiles.end())
        {
            continue;
        }

        const RampSurface* owner = nullptr;
        float bestDistance = 0.0f;
        for (const RampSurface& ramp : map.rampSurfaces)
        {
            if (!marksUpperPortal(*marker, ramp))
            {
                continue;
            }

            const float distance = squaredDistanceToUpperPortal(*marker, ramp, map.gridSize);
            if (!owner || distance < bestDistance)
            {
                owner = &ramp;
                bestDistance = distance;
            }
        }
        if (!owner)
        {
            continue;
        }

        for (VisualTile& tile : level->visualTiles)
        {
            if (tile.cell == marker->cell)
            {
                if (!tile.traversalRampId || *tile.traversalRampId != owner->id)
                {
                    ++assignedTileCount;
                }
                tile.traversalRampId = owner->id;
            }
        }
    }

    std::cout << "[LDtk] Traversal portal visual tiles=" << assignedTileCount << "\n";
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
    RampId nextRampId = 1;
    const SimpleJson::Value& levelJson = root.get("levels").asArray().front();
    const SimpleJson::Value::Array& layerInstances = levelJson.get("layerInstances").asArray();

    for (std::size_t layerIndex = 0; layerIndex < layerInstances.size(); ++layerIndex)
    {
        const SimpleJson::Value& layerInstance = layerInstances[layerIndex];
        if (layerInstance.get("__type").asString() != "Entities" || !layerInstance.get("entityInstances").isArray())
        {
            continue;
        }

        const int entityLevel = inferLayerLevelFromStack(layerInstances, layerIndex);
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
                const CollisionArea collision = collisionAreaForEntity(identifier, outHeroSpawn.textureRect);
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
            spawn.blocksMovement = !spawn.traversalSurface.has_value() && spawn.identifier != "RampOut";
            if (spawn.traversalSurface)
            {
                spawn.rampId = nextRampId++;
                outMap.rampSurfaces.push_back(
                    makeRampSurface(
                        *spawn.rampId,
                        spawn.currentLevel,
                        *spawn.traversalSurface,
                        spawn.position,
                        spawn.scale,
                        outMap.gridSize));
            }
            const CollisionArea collision = collisionAreaForEntity(spawn.identifier, spawn.textureRect);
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
                  << " rampId=" << (spawn.rampId ? std::to_string(*spawn.rampId) : "none")
                  << " traversal=" << (spawn.traversalSurface ? "yes" : "no")
                  << " blocksMovement=" << (spawn.blocksMovement ? "yes" : "no") << "\n";
    }
    std::cout << "[LDtk] Ramp surfaces=" << outMap.rampSurfaces.size() << "\n";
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

    const std::filesystem::path ldtkPath = LdtkPathResolver::locateReadableFile(std::filesystem::path(path));
    SimpleJson::Value root;
    std::string error;
    if (!SimpleJson::parseFile(ldtkPath, root, error))
    {
        std::cerr << "[LDtk] " << error << "\n";
        return false;
    }

    const std::filesystem::path projectRoot = LdtkPathResolver::findProjectRoot(ldtkPath);
    outMap.tilesets = readTilesets(root, ldtkPath, projectRoot);

    const std::map<int, LayerDefInfo> defsByIndex = readLayerDefs(root);
    if (defsByIndex.empty())
    {
        std::cerr << "[LDtk] No Level_N IntGrid layer definitions found\n";
        return false;
    }

    std::vector<SupplementalTileRef> supplementalTiles;
    if (!parseTerrainInstances(root, defsByIndex, outMap, supplementalTiles))
    {
        std::cerr << "[LDtk] No Level_N layer instances found\n";
        return false;
    }

    printLevelDebug(outMap);

    if (!parseEntitySpawns(root, outHeroSpawn, outMap))
    {
        return false;
    }

    assignTraversalRampIds(outMap, supplementalTiles);

    TerrainAlgorithms::buildCollisionMasks(outMap);
    TerrainAlgorithms::buildOccluderGroups(outMap);

    return true;
}
