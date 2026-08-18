#include "SpritePartition.hpp"

#include <algorithm>
#include <cmath>

namespace
{
const Rendering::SpritePartitionProfile defaultProfile{
    {
        {
            Rendering::SpriteSliceEdge::Bottom,
            80,
            0,
            Rendering::SpriteSortAnchor::EntityPivot,
            0,
        },
        {
            Rendering::SpriteSliceEdge::Remaining,
            0,
            1,
            Rendering::SpriteSortAnchor::SliceBottom,
            1,
        },
    },
};

const Rendering::SpritePartitionProfile tree7Profile{
    {
        {
            Rendering::SpriteSliceEdge::Bottom,
            88,
            0,
            Rendering::SpriteSortAnchor::EntityPivot,
            0,
        },
        {
            Rendering::SpriteSliceEdge::Remaining,
            0,
            1,
            Rendering::SpriteSortAnchor::SliceBottom,
            1,
        },
        {
            Rendering::SpriteSliceEdge::Top,
            80,
            2,
            Rendering::SpriteSortAnchor::SliceBottom,
            1,
        },
    },
};

const Rendering::SpritePartitionProfile castleProfile{
    {
        {
            Rendering::SpriteSliceEdge::Bottom,
            128,
            0,
            Rendering::SpriteSortAnchor::EntityPivot,
            0,
        },
        {
            Rendering::SpriteSliceEdge::Remaining,
            0,
            1,
            Rendering::SpriteSortAnchor::SliceBottom,
            1,
        },
    },
};

struct ResolvedSlice
{
    int top = 0;
    int height = 0;
};
}

namespace Rendering
{
const SpritePartitionProfile& spritePartitionProfile(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Tree7:
        return tree7Profile;
    case EntityKind::Castle:
        return castleProfile;
    default:
        return defaultProfile;
    }
}

std::vector<SpriteSlice> EntitySpriteSlicer::slice(
    const EntityVisual& visual,
    sf::IntRect frameSourceRect,
    sf::Vector2f entityPosition) const
{
    std::vector<SpriteSlice> result;
    if (frameSourceRect.size.x <= 0 ||
        frameSourceRect.size.y <= 0 ||
        visual.displaySize.x <= 0.0f ||
        visual.displaySize.y <= 0.0f)
    {
        return result;
    }

    const SpritePartitionProfile& profile =
        spritePartitionProfile(visual.kind);
    std::vector<ResolvedSlice> resolved(profile.rules.size());
    const int frameHeight = frameSourceRect.size.y;
    const int contentTop = std::clamp(
        visual.partitionRect.position.y,
        0,
        frameHeight);
    const int contentBottom = std::clamp(
        visual.partitionRect.position.y +
            visual.partitionRect.size.y,
        contentTop,
        frameHeight);
    int topCursor = contentTop;
    int bottomCursor = contentBottom;

    for (std::size_t index = 0; index < profile.rules.size(); ++index)
    {
        const SpriteSliceRule& rule = profile.rules[index];
        if (rule.edge == SpriteSliceEdge::Remaining)
        {
            continue;
        }

        const int available = std::max(0, bottomCursor - topCursor);
        const int height = std::clamp(rule.height, 0, available);
        if (rule.edge == SpriteSliceEdge::Bottom)
        {
            bottomCursor -= height;
            resolved[index] = {bottomCursor, height};
        }
        else
        {
            resolved[index] = {topCursor, height};
            topCursor += height;
        }
    }

    for (std::size_t index = 0; index < profile.rules.size(); ++index)
    {
        if (profile.rules[index].edge != SpriteSliceEdge::Remaining)
        {
            continue;
        }

        const int height = std::max(0, bottomCursor - topCursor);
        resolved[index] = {topCursor, height};
        topCursor += height;
    }

    // LDtk may expose only a tight editor selection inside a larger
    // animation frame. Use that selection to choose the semantic split,
    // then attach the frame's transparent padding to the outer slices so
    // every pixel of the real PNG frame is still rendered exactly once.
    std::size_t topmost = resolved.size();
    std::size_t bottommost = resolved.size();
    int smallestTop = frameHeight;
    int largestBottom = 0;
    for (std::size_t index = 0; index < resolved.size(); ++index)
    {
        if (resolved[index].height <= 0)
        {
            continue;
        }
        if (resolved[index].top < smallestTop)
        {
            smallestTop = resolved[index].top;
            topmost = index;
        }
        const int bottom =
            resolved[index].top + resolved[index].height;
        if (bottom > largestBottom)
        {
            largestBottom = bottom;
            bottommost = index;
        }
    }
    if (topmost != resolved.size())
    {
        resolved[topmost].top = 0;
        resolved[topmost].height += smallestTop;
    }
    if (bottommost != resolved.size())
    {
        resolved[bottommost].height +=
            frameHeight - largestBottom;
    }

    const sf::Vector2f scale{
        visual.displaySize.x /
            static_cast<float>(frameSourceRect.size.x),
        visual.displaySize.y /
            static_cast<float>(frameSourceRect.size.y),
    };
    const sf::Vector2f pivotPixels{
        std::round(visual.pivot.x * visual.displaySize.x),
        std::round(visual.pivot.y * visual.displaySize.y),
    };
    const sf::Vector2f topLeft = entityPosition - pivotPixels;

    result.reserve(profile.rules.size());
    for (std::size_t index = 0; index < profile.rules.size(); ++index)
    {
        const ResolvedSlice range = resolved[index];
        if (range.height <= 0)
        {
            continue;
        }

        const SpriteSliceRule& rule = profile.rules[index];
        result.push_back(
            {
                {
                    {
                        frameSourceRect.position.x,
                        frameSourceRect.position.y + range.top,
                    },
                    {frameSourceRect.size.x, range.height},
                },
                {
                    topLeft.x,
                    topLeft.y + static_cast<float>(range.top) * scale.y,
                },
                scale,
                rule.levelDelta,
                rule.sortAnchor == SpriteSortAnchor::EntityPivot
                    ? entityPosition.y
                    : topLeft.y +
                          static_cast<float>(range.top + range.height) *
                              scale.y,
                rule.stableOrderOffset,
            });
    }
    return result;
}
}
