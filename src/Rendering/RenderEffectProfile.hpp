#pragma once

#include <SFML/System/Vector2.hpp>

#include <string>

namespace Rendering
{
struct DustEffectDefinition
{
    int tilesetUid = -1;
    std::string identifier;
    std::string texturePath;
    sf::Vector2i frameSize;
    sf::Vector2f displaySize;
    sf::Vector2f anchorPivot;
    int frameCount = 1;
    float secondsPerFrame = 0.0f;
};
}
