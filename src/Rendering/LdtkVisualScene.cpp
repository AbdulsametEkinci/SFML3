#include "LdtkVisualScene.hpp"

#include "../Map/LdtkPathResolver.hpp"
#include "../Utility/SimpleJson.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <map>
#include <string>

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
    const auto& array = value.asArray();
    if (array.size() < 2)
    {
        return fallback;
    }
    return {
        static_cast<float>(array[0].asDouble(fallback.x)),
        static_cast<float>(array[1].asDouble(fallback.y)),
    };
}

int inferLayerLevel(
    const SimpleJson::Value::Array& layers,
    std::size_t layerIndex)
{
    for (std::size_t index = layerIndex + 1; index < layers.size(); ++index)
    {
        int level = 0;
        if (parseLevelIndex(layers[index].get("__identifier").asStringOr(""), level))
        {
            return level;
        }
    }

    for (std::size_t index = layerIndex; index > 0; --index)
    {
        int level = 0;
        if (parseLevelIndex(layers[index - 1].get("__identifier").asStringOr(""), level))
        {
            return level;
        }
    }
    return 0;
}

std::map<int, int> readEntityDefinitionTilesets(const SimpleJson::Value& root)
{
    std::map<int, int> result;
    for (const SimpleJson::Value& definition : root.get("defs").get("entities").asArray())
    {
        const SimpleJson::Value& tile = definition.get("tileRect");
        result[definition.get("uid").asInt(-1)] =
            tile.isObject()
                ? tile.get("tilesetUid").asInt(definition.get("tilesetId").asInt(-1))
                : definition.get("tilesetId").asInt(-1);
    }
    return result;
}

sf::IntRect readEntityTextureRect(const SimpleJson::Value& entity)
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

void appendLayerTiles(
    const SimpleJson::Value& layer,
    int level,
    int terrainGridSize,
    std::vector<Rendering::VisualTile>& outTiles,
    std::size_t& stableOrder)
{
    const int tileSize = layer.get("__gridSize").asInt(terrainGridSize);
    const int tilesetUid = layer.get("__tilesetDefUid").asInt(-1);
    const auto append = [&](const SimpleJson::Value& tile)
    {
        const sf::Vector2f position = readVector(tile.get("px"));
        const sf::Vector2f source = readVector(tile.get("src"));
        Rendering::VisualTile visual;
        visual.level = level;
        visual.tilesetUid = tilesetUid;
        visual.position = position;
        visual.textureRect = {
            {static_cast<int>(source.x), static_cast<int>(source.y)},
            {tileSize, tileSize},
        };
        visual.cell = {
            terrainGridSize > 0 ? static_cast<int>(position.x) / terrainGridSize : 0,
            terrainGridSize > 0 ? static_cast<int>(position.y) / terrainGridSize : 0,
        };
        visual.stableOrder = stableOrder++;
        outTiles.push_back(std::move(visual));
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
}

namespace Rendering
{
const EntityVisual* LdtkVisualScene::findEntity(const std::string& instanceId) const
{
    const auto found = std::find_if(
        entities.begin(),
        entities.end(),
        [&instanceId](const EntityVisual& visual)
        {
            return visual.instanceId == instanceId;
        });
    return found != entities.end() ? &*found : nullptr;
}

bool LdtkVisualSceneLoader::loadFromFile(
    const std::string& path,
    LdtkVisualScene& outScene) const
{
    outScene = {};
    const std::filesystem::path ldtkPath =
        LdtkPathResolver::locateReadableFile(std::filesystem::path(path));
    SimpleJson::Value root;
    std::string error;
    if (!SimpleJson::parseFile(ldtkPath, root, error))
    {
        std::cerr << "[VisualLoader] " << error << "\n";
        return false;
    }
    if (root.get("levels").asArray().empty())
    {
        std::cerr << "[VisualLoader] No LDtk levels found\n";
        return false;
    }

    const std::filesystem::path projectRoot = LdtkPathResolver::findProjectRoot(ldtkPath);
    for (const SimpleJson::Value& tileset : root.get("defs").get("tilesets").asArray())
    {
        const std::string relPath = tileset.get("relPath").asStringOr("");
        if (relPath.empty())
        {
            continue;
        }
        outScene.tilesets.push_back(
            {
                tileset.get("uid").asInt(-1),
                tileset.get("identifier").asStringOr(""),
                LdtkPathResolver::resolveAssetPath(ldtkPath, projectRoot, relPath).string(),
            });
    }

    const SimpleJson::Value& level = root.get("levels").asArray().front();
    outScene.pixelWidth = level.get("pxWid").asInt(0);
    outScene.pixelHeight = level.get("pxHei").asInt(0);
    const SimpleJson::Value::Array& layers = level.get("layerInstances").asArray();

    std::map<int, int> gridSizeByLevel;
    for (const SimpleJson::Value& layer : layers)
    {
        int levelIndex = 0;
        if (parseLevelIndex(layer.get("__identifier").asStringOr(""), levelIndex))
        {
            gridSizeByLevel[levelIndex] = layer.get("__gridSize").asInt(64);
        }
    }

    // LDtk exports layer instances from front to back. Drawing visits them in
    // reverse so a supplemental Tiles layer stays above its IntGrid layer.
    std::size_t tileStableOrder = 0;
    for (std::size_t reverseIndex = layers.size(); reverseIndex > 0; --reverseIndex)
    {
        const std::size_t layerIndex = reverseIndex - 1;
        const SimpleJson::Value& layer = layers[layerIndex];
        int levelIndex = 0;
        const bool isTerrain =
            parseLevelIndex(layer.get("__identifier").asStringOr(""), levelIndex);
        if (!isTerrain)
        {
            levelIndex = inferLayerLevel(layers, layerIndex);
        }

        const auto grid = gridSizeByLevel.find(levelIndex);
        const int terrainGridSize = grid != gridSizeByLevel.end() ? grid->second : 64;
        if (isTerrain || layer.get("__type").asStringOr("") == "Tiles")
        {
            appendLayerTiles(
                layer,
                levelIndex,
                terrainGridSize,
                outScene.tiles,
                tileStableOrder);
        }
    }

    std::size_t entityStableOrder = 0;
    const std::map<int, int> entityTilesets = readEntityDefinitionTilesets(root);
    for (std::size_t layerIndex = 0; layerIndex < layers.size(); ++layerIndex)
    {
        const SimpleJson::Value& layer = layers[layerIndex];
        if (layer.get("__type").asStringOr("") != "Entities")
        {
            continue;
        }

        for (const SimpleJson::Value& entity : layer.get("entityInstances").asArray())
        {
            const sf::IntRect textureRect = readEntityTextureRect(entity);
            if (textureRect.size.x <= 0 || textureRect.size.y <= 0)
            {
                continue;
            }

            const SimpleJson::Value& tile = entity.get("__tile");
            const int defUid = entity.get("defUid").asInt(-1);
            const auto fallbackTileset = entityTilesets.find(defUid);
            EntityVisual visual;
            visual.instanceId = entity.get("iid").asStringOr("");
            visual.identifier = entity.get("__identifier").asStringOr("");
            visual.tilesetUid = tile.get("tilesetUid").asInt(
                fallbackTileset != entityTilesets.end() ? fallbackTileset->second : -1);
            visual.textureRect = textureRect;
            visual.displaySize = {
                static_cast<float>(entity.get("width").asInt(textureRect.size.x)),
                static_cast<float>(entity.get("height").asInt(textureRect.size.y)),
            };
            visual.pivot = readVector(entity.get("__pivot"));
            visual.stableOrder = entityStableOrder++;
            outScene.entities.push_back(std::move(visual));
        }
    }

    std::cout << "[VisualLoader] tilesets=" << outScene.tilesets.size()
              << " tiles=" << outScene.tiles.size()
              << " entities=" << outScene.entities.size() << "\n";
    return !outScene.tiles.empty() && !outScene.entities.empty();
}
}
