#pragma once

#include "../Entity/EntityKind.hpp"

#include <SFML/System/Vector2.hpp>

#include <string>

namespace Rendering
{
struct DepletedResourceVisualDefinition
{
    EntityKind kind = EntityKind::Unknown;
    int tilesetUid = -1;
    std::string identifier;
    std::string texturePath;
    sf::Vector2i frameSize;
    sf::Vector2f pivotPixels;
};

}
