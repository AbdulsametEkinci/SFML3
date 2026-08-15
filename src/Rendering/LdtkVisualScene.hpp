#pragma once

#include "../Map/MapRuntime.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace Rendering
{
struct VisualTileset
{
    int uid = -1;
    std::string identifier;
    std::string resolvedPath;
};

struct VisualTile
{
    int level = 0;
    int tilesetUid = -1;
    sf::Vector2f position;
    sf::IntRect textureRect;
    GridPos cell;
    std::size_t stableOrder = 0;
};

struct EntityVisual
{
    std::string instanceId;
    std::string identifier;
    int tilesetUid = -1;
    sf::IntRect textureRect;
    sf::Vector2f displaySize;
    sf::Vector2f pivot;
    std::size_t stableOrder = 0;
};

struct LdtkVisualScene
{
    int pixelWidth = 0;
    int pixelHeight = 0;
    std::vector<VisualTileset> tilesets;
    std::vector<VisualTile> tiles;
    std::vector<EntityVisual> entities;

    [[nodiscard]] const EntityVisual* findEntity(const std::string& instanceId) const;
};

class LdtkVisualSceneLoader
{
public:
    [[nodiscard]] bool loadFromFile(const std::string& path, LdtkVisualScene& outScene) const;
};
}
