#include "LdtkWorldLoader.hpp"

#include "LdtkPathResolver.hpp"
#include "TerrainAlgorithms.hpp"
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

sf::IntRect readTileRect(const SimpleJson::Value& value)
{
    return {
        {value.get("x").asInt(), value.get("y").asInt()},
        {value.get("w").asInt(), value.get("h").asInt()},
    };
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

CollisionArea collisionAreaForEntity(
    const std::string& identifier,
    const sf::IntRect& entityTileRect,
    sf::Vector2f pivot,
    sf::Vector2f scale)
{
    if (identifier == "Hero")
    {
        // Gameplay position is the LDtk pivot/standing point. Keep the Hero
        // ellipse exactly 48x32 world pixels and centered on that point.
        return {
            CollisionShape::Ellipse,
            {{-24.0f, -16.0f}, {48.0f, 32.0f}},
        };
    }

    // Ramp entities currently retain only their authored point/line data.
    // They have no entity collider until the mechanic is rebuilt.
    if (startsWith(identifier, "Ramp"))
    {
        return {};
    }

    CollisionArea collision;
    if (identifier == "AI_Unit")
    {
        collision = ellipseColliderFromFrameMargins(entityTileRect, {192.0f, 192.0f}, {72.0f, 72.0f, 112.0f, 48.0f});
    }
    else if (identifier == "Sheep")
    {
        collision = ellipseColliderFromFrameMargins(entityTileRect, {128.0f, 128.0f}, {44.0f, 44.0f, 64.0f, 44.0f});
    }
    else if (identifier == "Tree")
    {
        collision = ellipseColliderFromFrameMargins(entityTileRect, {192.0f, 256.0f}, {64.0f, 64.0f, 208.0f, 16.0f});
    }
    else if (identifier == "Castle")
    {
        collision = castleCollider(entityTileRect);
    }
    else
    {
        collision = fallbackEntityCollision(entityTileRect);
    }

    const sf::Vector2f sourcePivot{
        std::round(pivot.x * static_cast<float>(entityTileRect.size.x)),
        std::round(pivot.y * static_cast<float>(entityTileRect.size.y)),
    };
    collision.localRect.position = {
        (collision.localRect.position.x - sourcePivot.x) * scale.x,
        (collision.localRect.position.y - sourcePivot.y) * scale.y,
    };
    collision.localRect.size = {
        collision.localRect.size.x * scale.x,
        collision.localRect.size.y * scale.y,
    };
    return collision;
}

std::optional<RampPointData> makeRampPointData(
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

    return RampPointData{
        LineSegment{upperLeft, upperRight},
        LineSegment{lowerLeft, lowerRight},
        LineSegment{upperLeft, lowerLeft},
        LineSegment{upperRight, lowerRight},
        LineSegment{{0.0f, offsetY}, {width, offsetY}},
        LineSegment{{0.0f, height}, {width, height}},
    };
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

sf::Vector2f readEntityScale(
    const SimpleJson::Value& entity,
    const sf::IntRect& entityRect,
    sf::Vector2f fallback)
{
    if (entityRect.size.x <= 0 || entityRect.size.y <= 0)
    {
        return fallback;
    }

    const int entityWidth = entity.get("width").asInt(entityRect.size.x);
    const int entityHeight = entity.get("height").asInt(entityRect.size.y);
    if (entityWidth == entityRect.size.x && entityHeight == entityRect.size.y)
    {
        return fallback;
    }

    return {
        static_cast<float>(entityWidth) / static_cast<float>(entityRect.size.x),
        static_cast<float>(entityHeight) / static_cast<float>(entityRect.size.y),
    };
}

sf::Vector2f readEntityPivot(const SimpleJson::Value& entity)
{
    return arrayVector2f(entity.get("__pivot"));
}

std::vector<sf::Vector2f> readMoveTargets(
    const SimpleJson::Value& entity,
    int entityLayerGridSize)
{
    std::vector<sf::Vector2f> targets;
    if (entityLayerGridSize <= 0)
    {
        return targets;
    }

    for (const SimpleJson::Value& field : entity.get("fieldInstances").asArray())
    {
        if (field.get("__identifier").asStringOr("") != "MovesTo")
        {
            continue;
        }

        for (const SimpleJson::Value& point : field.get("__value").asArray())
        {
            targets.push_back(
                {
                    static_cast<float>(point.get("cx").asInt() * entityLayerGridSize),
                    static_cast<float>(point.get("cy").asInt() * entityLayerGridSize),
                });
        }
        break;
    }
    return targets;
}

sf::IntRect readEntityTileRect(
    const SimpleJson::Value& entity,
    const std::map<int, sf::IntRect>& entityTileRects)
{
    const int defUid = entity.get("defUid").asInt(-1);
    if (const SimpleJson::Value& tile = entity.get("__tile"); tile.isObject())
    {
        return readTileRect(tile);
    }

    const auto rectFound = entityTileRects.find(defUid);
    return rectFound != entityTileRects.end() ? rectFound->second : sf::IntRect{};
}

bool parseEntitySpawns(const SimpleJson::Value& root, HeroSpawn& outHeroSpawn, MapRuntime& outMap)
{
    const auto entityTileRects = readEntityDefinitionTileRects(root);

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

        const int entityLevel = inferLayerLevelFromStack(layerInstances, layerIndex);
        const int entityLayerGridSize = layerInstance.get("__gridSize").asInt(1);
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
                outHeroSpawn.instanceId = entity.get("iid").asStringOr("");
                outHeroSpawn.currentLevel = entityLevel;
                const sf::IntRect entityRect = readEntityTileRect(entity, entityTileRects);
                const sf::Vector2f entityPivot = readEntityPivot(entity);
                outHeroSpawn.geometryScale =
                    readEntityScale(entity, entityRect, outHeroSpawn.geometryScale);
                const CollisionArea collision = collisionAreaForEntity(
                    identifier,
                    entityRect,
                    entityPivot,
                    outHeroSpawn.geometryScale);
                outHeroSpawn.collisionShape = collision.shape;
                outHeroSpawn.collisionLocalRect = collision.localRect;
                continue;
            }

            EntitySpawn spawn;
            spawn.instanceId = entity.get("iid").asStringOr("");
            spawn.identifier = identifier;
            spawn.position = readEntityPosition(entity);
            spawn.currentLevel = entityLevel;
            spawn.moveTargets = readMoveTargets(entity, entityLayerGridSize);
            const sf::IntRect entityRect = readEntityTileRect(entity, entityTileRects);
            const sf::Vector2f entityPivot = readEntityPivot(entity);
            spawn.geometryScale = readEntityScale(entity, entityRect, spawn.geometryScale);
            spawn.visualLocalOrigin = {
                -entityPivot.x * static_cast<float>(entityRect.size.x),
                -entityPivot.y * static_cast<float>(entityRect.size.y),
            };
            spawn.rampPoints = makeRampPointData(
                spawn.identifier,
                entityRect);
            spawn.blocksMovement = !startsWith(spawn.identifier, "Ramp");
            const CollisionArea collision = collisionAreaForEntity(
                spawn.identifier,
                entityRect,
                entityPivot,
                spawn.geometryScale);
            spawn.collisionShape = collision.shape;
            spawn.collisionLocalRect = collision.localRect;
            outMap.entitySpawns.push_back(std::move(spawn));
        }
    }

    if (heroCount != 1)
    {
        std::cerr << "[LDtk] Expected exactly one Hero entity, found " << heroCount << "\n";
        return false;
    }

    std::cout << "[LDtk] Hero spawn=(" << outHeroSpawn.position.x << ", " << outHeroSpawn.position.y << ")\n";
    std::cout << "[LDtk] Hero collision shape=" << collisionShapeName(outHeroSpawn.collisionShape) << " local rect=("
              << outHeroSpawn.collisionLocalRect.position.x << ", "
              << outHeroSpawn.collisionLocalRect.position.y << ", " << outHeroSpawn.collisionLocalRect.size.x
              << ", " << outHeroSpawn.collisionLocalRect.size.y << ")\n";
    std::cout << "[LDtk] Static entity spawns=" << outMap.entitySpawns.size() << "\n";
    for (const EntitySpawn& spawn : outMap.entitySpawns)
    {
        std::cout << "[LDtk] Entity " << spawn.identifier << " level=" << spawn.currentLevel << " position=("
                  << spawn.position.x << ", " << spawn.position.y << ") collision shape="
                  << collisionShapeName(spawn.collisionShape) << " local rect=("
                  << spawn.collisionLocalRect.position.x << ", " << spawn.collisionLocalRect.position.y << ", "
                  << spawn.collisionLocalRect.size.x << ", " << spawn.collisionLocalRect.size.y << ")"
                  << " rampPoints=" << (spawn.rampPoints ? "yes" : "no")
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
                  << "\n";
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

    return true;
}
