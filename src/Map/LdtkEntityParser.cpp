#include "LdtkEntityParser.hpp"

#include "AuthoredWorldDto.hpp"
#include "LdtkEntitySemantics.hpp"
#include "MapRuntime.hpp"

#include <cmath>
#include <iostream>
#include <set>

namespace
{
struct TilesetTagInfo
{
    int gridSize = 0;
    int columns = 0;
    int spacing = 0;
    int padding = 0;
    std::set<int> tileIds;
};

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
        MapParse::arrayVector2f(entity.get("__pivot")),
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
    const std::map<int, TilesetTagInfo>& attackableTilesets,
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
        geometry.attackableCells = readEntityDefinitionAreaCells(
            definition,
            attackableTilesets);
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

std::vector<std::string> readStringArray(
    const SimpleJson::Value& value)
{
    std::vector<std::string> result;
    for (const SimpleJson::Value& entry : value.asArray())
    {
        if (entry.isString() && !entry.asString().empty())
        {
            result.push_back(entry.asString());
        }
    }
    return result;
}

std::vector<DialogueStep> readDialogueSteps(
    const SimpleJson::Value& entity)
{
    std::vector<DialogueStep> result;
    for (const SimpleJson::Value& field :
         entity.get("fieldInstances").asArray())
    {
        const std::string identifier =
            field.get("__identifier").asStringOr("");
        std::vector<std::string> values =
            readStringArray(field.get("__value"));
        if (identifier == "Speech")
        {
            if (!values.empty())
            {
                result.emplace_back(
                    DialogueSpeechStep{std::move(values)});
            }
            continue;
        }
        if (identifier.rfind("Question", 0) != 0)
        {
            continue;
        }
        if (values.size() < 3 || values.size() % 2 == 0)
        {
            std::cerr << "[LDtk] Invalid dialogue field "
                      << entity.get("__identifier").asStringOr("Unknown")
                      << "." << identifier
                      << ": expected 1 + 2N non-empty strings\n";
            continue;
        }

        const std::size_t optionCount = (values.size() - 1) / 2;
        DialogueQuestionStep question;
        question.question = std::move(values[0]);
        question.options.reserve(optionCount);
        for (std::size_t option = 0; option < optionCount; ++option)
        {
            question.options.push_back({
                std::move(values[1 + option]),
                std::move(values[1 + optionCount + option]),
            });
        }
        result.emplace_back(std::move(question));
    }
    return result;
}

PlayerColor readPlayerColor(const SimpleJson::Value& entity)
{
    for (const SimpleJson::Value& field :
         entity.get("fieldInstances").asArray())
    {
        if (field.get("__identifier").asStringOr("") != "Color")
        {
            continue;
        }

        const int authored = field.get("__value").asInt(0);
        if (const std::optional<PlayerColor> color =
                playerColorFromInt(authored))
        {
            return *color;
        }
        std::cerr << "[LDtk] Unsupported Color=" << authored
                  << " on "
                  << entity.get("__identifier").asStringOr("Unknown")
                  << "; using Blue\n";
        break;
    }
    return PlayerColor::Blue;
}

sf::Vector2f readEntityPosition(const SimpleJson::Value& entity)
{
    return entity.contains("__worldX") && entity.contains("__worldY")
               ? sf::Vector2f{
                     static_cast<float>(entity.get("__worldX").asDouble()),
                     static_cast<float>(entity.get("__worldY").asDouble())}
               : MapParse::arrayVector2f(entity.get("px"));
}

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
    const sf::Vector2f pivot = MapParse::arrayVector2f(entity.get("__pivot"));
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

    return result;
}

bool parseEntitySpawns(
    const SimpleJson::Value& root,
    const std::map<int, TilesetTagInfo>& collisionTilesets,
    const std::map<int, TilesetTagInfo>& interactionTilesets,
    const std::map<int, TilesetTagInfo>& attackRangeTilesets,
    const std::map<int, TilesetTagInfo>& attackableTilesets,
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

        const int entityLevel = MapParse::inferLayerLevelFromStack(layerInstances, layerIndex);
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
            spawn.attackableCells =
                readEntityAreaCells(entity, attackableTilesets);
            spawn.movementPoints = readEntityPointField(
                entity,
                "Point",
                entityGridSize,
                layerOrigin);
            spawn.dialogue = readDialogueSteps(entity);
            if (isFactionEntityKind(kind))
            {
                spawn.faction = FactionComponent{
                    readPlayerColor(entity)};
            }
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
                  << " attackableCells=" << spawn.attackableCells.size()
                  << " movementPoints=" << spawn.movementPoints.size()
                  << " dialogueSteps=" << spawn.dialogue.size()
                  << "\n";
    }
    return true;
}
}

bool LdtkEntityParser::parse(
    const SimpleJson::Value& root,
    MapRuntime& outMap,
    std::vector<AuthoredEntityDto>& outEntities,
    std::vector<AuthoredRampDto>& outRamps) const
{
    const std::map<int, TilesetTagInfo> collisionTilesets =
        readTaggedTilesets(root, "Collision");
    const std::map<int, TilesetTagInfo> interactionTilesets =
        readTaggedTilesets(root, "Interaction_Range");
    const std::map<int, TilesetTagInfo> attackRangeTilesets =
        readTaggedTilesets(root, "Attack_Range");
    const std::map<int, TilesetTagInfo> attackableTilesets =
        readTaggedTilesets(root, "Attackable_Range");
    readEntityPrefabGeometries(
        root,
        collisionTilesets,
        interactionTilesets,
        attackRangeTilesets,
        attackableTilesets,
        outMap);

    return parseEntitySpawns(
        root,
        collisionTilesets,
        interactionTilesets,
        attackRangeTilesets,
        attackableTilesets,
        outEntities,
        outRamps);
}
