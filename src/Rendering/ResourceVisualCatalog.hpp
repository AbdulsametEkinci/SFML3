#pragma once

#include "../Entity/EntityKind.hpp"

#include <SFML/System/Vector2.hpp>

namespace Rendering
{
struct DepletedResourceVisualDefinition
{
    EntityKind kind = EntityKind::Unknown;
    int tilesetUid = -1;
    const char* identifier = "";
    const char* texturePath = "";
    sf::Vector2i frameSize;
    sf::Vector2f pivotPixels;
};

[[nodiscard]] const DepletedResourceVisualDefinition*
depletedResourceVisualDefinition(EntityKind kind);
}
