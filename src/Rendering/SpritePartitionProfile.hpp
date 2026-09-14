#pragma once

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
}
