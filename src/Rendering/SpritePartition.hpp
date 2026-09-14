#pragma once

#include "RenderScene.hpp"
#include "SpritePartitionProfile.hpp"

#include <cstddef>
#include <vector>

namespace Rendering
{
struct SpriteSlice
{
    sf::IntRect sourceRect;
    sf::Vector2f position;
    sf::Vector2f scale{1.0f, 1.0f};
    int levelDelta = 0;
    float sortY = 0.0f;
    std::size_t stableOrderOffset = 0;
    SpriteVisualTransformPolicy visualTransformPolicy =
        SpriteVisualTransformPolicy::InheritEntityTransform;
};

class EntitySpriteSlicer
{
public:
    [[nodiscard]] std::vector<SpriteSlice> slice(
        const EntityVisual& visual,
        sf::IntRect frameSourceRect,
        sf::Vector2f entityPosition) const;
};
}
