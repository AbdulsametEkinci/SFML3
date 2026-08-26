#pragma once

#include "RenderScene.hpp"

#include <cstddef>
#include <vector>

namespace Rendering
{
enum class SpriteSliceEdge
{
    Bottom,
    Top,
    Remaining
};

enum class SpriteSortAnchor
{
    EntityPivot,
    SliceBottom
};

enum class SpriteVisualTransformPolicy
{
    InheritEntityTransform,
    IgnoreEntityTransform
};

struct SpriteSliceRule
{
    SpriteSliceEdge edge = SpriteSliceEdge::Remaining;
    int height = 0;
    int levelDelta = 0;
    SpriteSortAnchor sortAnchor = SpriteSortAnchor::SliceBottom;
    std::size_t stableOrderOffset = 0;
    SpriteVisualTransformPolicy visualTransformPolicy =
        SpriteVisualTransformPolicy::InheritEntityTransform;
};

struct SpritePartitionProfile
{
    std::vector<SpriteSliceRule> rules;
};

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

[[nodiscard]] const SpritePartitionProfile& spritePartitionProfile(
    EntityKind kind);

class EntitySpriteSlicer
{
public:
    [[nodiscard]] std::vector<SpriteSlice> slice(
        const EntityVisual& visual,
        sf::IntRect frameSourceRect,
        sf::Vector2f entityPosition) const;
};
}
