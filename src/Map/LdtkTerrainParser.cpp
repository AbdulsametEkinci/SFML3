#include "LdtkTerrainParser.hpp"

#include "MapParseShared.hpp"
#include "MapRuntime.hpp"

#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <utility>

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

CellRole classifyCell(
    int rawValue,
    const std::string& rawIdentifier,
    const std::string& groupName)
{
    if (rawValue == 0)
    {
        return CellRole::Empty;
    }

    const std::string lowerIdentifier = MapParse::toLower(rawIdentifier);
    const std::string lowerGroup = MapParse::toLower(groupName);

    if (lowerGroup == "walls" || MapParse::startsWith(lowerIdentifier, "wall"))
    {
        return CellRole::Wall;
    }

    if (MapParse::contains(lowerIdentifier, "ground"))
    {
        return CellRole::Walkable;
    }

    return CellRole::Empty;
}

std::map<int, LayerDefInfo> readLayerDefs(const SimpleJson::Value& root)
{
    std::map<int, LayerDefInfo> defsByIndex;

    for (const SimpleJson::Value& layerDef :
         root.get("defs").get("layers").asArray())
    {
        const std::string type = layerDef.get("type").asStringOr(
            layerDef.get("__type").asStringOr(""));
        const std::string identifier = layerDef.get("identifier").asString();

        int levelIndex = 0;
        if (type != "IntGrid" ||
            !MapParse::parseLevelIndex(identifier, levelIndex))
        {
            continue;
        }

        std::map<int, std::string> groupNames;
        for (const SimpleJson::Value& group :
             layerDef.get("intGridValuesGroups").asArray())
        {
            groupNames[group.get("uid").asInt(-1)] =
                group.get("identifier").asString();
        }

        LayerDefInfo def;
        def.uid = layerDef.get("uid").asInt(-1);
        def.index = levelIndex;
        def.identifier = identifier;
        def.gridSize = layerDef.get("gridSize").asInt(64);
        def.rawValues[0] = {"", CellRole::Empty};

        for (const SimpleJson::Value& value :
             layerDef.get("intGridValues").asArray())
        {
            const int raw = value.get("value").asInt(0);
            const std::string rawIdentifier =
                value.get("identifier").asString();
            const int groupUid = value.get("groupUid").asInt(-1);
            const auto groupFound = groupNames.find(groupUid);
            const std::string groupName =
                groupFound != groupNames.end() ? groupFound->second : "";
            def.rawValues[raw] = {
                rawIdentifier,
                classifyCell(raw, rawIdentifier, groupName),
            };
        }

        defsByIndex[levelIndex] = std::move(def);
    }

    return defsByIndex;
}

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

    const SimpleJson::Value& levelJson =
        root.get("levels").asArray().front();
    for (const SimpleJson::Value& layerInstance :
         levelJson.get("layerInstances").asArray())
    {
        const std::string identifier =
            layerInstance.get("__identifier").asString();
        int levelIndex = 0;
        if (!MapParse::parseLevelIndex(identifier, levelIndex))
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
        level.gridSize =
            layerInstance.get("__gridSize").asInt(def.gridSize);

        const int cellCount = level.width * level.height;
        level.cells.reserve(static_cast<std::size_t>(cellCount));
        const auto& csv = layerInstance.get("intGridCsv").asArray();
        for (int i = 0; i < cellCount; ++i)
        {
            const int raw = i < static_cast<int>(csv.size())
                                ? csv[static_cast<std::size_t>(i)].asInt(0)
                                : 0;
            const auto infoFound = def.rawValues.find(raw);
            const RawCellInfo info =
                infoFound != def.rawValues.end()
                    ? infoFound->second
                    : RawCellInfo{
                          "value_" + std::to_string(raw),
                          CellRole::Empty,
                      };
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
        [](const TerrainLevel& lhs, const TerrainLevel& rhs)
        {
            return lhs.index < rhs.index;
        });

    return !outMap.levels.empty();
}

void printLevelDebug(const MapRuntime& map)
{
    for (const TerrainLevel& level : map.levels)
    {
        const std::size_t walkableCount = std::count_if(
            level.cells.begin(),
            level.cells.end(),
            [](const TerrainCell& cell)
            {
                return cell.role == CellRole::Walkable;
            });
        const std::size_t wallCount = std::count_if(
            level.cells.begin(),
            level.cells.end(),
            [](const TerrainCell& cell)
            {
                return cell.role == CellRole::Wall;
            });

        std::cout << "[LDtk] " << level.identifier
                  << ": width=" << level.width
                  << " height=" << level.height
                  << " gridSize=" << level.gridSize
                  << " walkable=" << walkableCount
                  << " walls=" << wallCount << "\n";
    }
}
}

bool LdtkTerrainParser::parse(
    const SimpleJson::Value& root,
    MapRuntime& outMap) const
{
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
    return true;
}
