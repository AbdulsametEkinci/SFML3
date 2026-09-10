#include "LevelRenderComposer.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace
{
constexpr float wallCullMargin = 256.0f;

bool isWallNearView(
    const Rendering::TerrainTileVisual& tile,
    const sf::FloatRect& visibleBounds)
{
    const sf::FloatRect expanded{
        visibleBounds.position -
            sf::Vector2f{wallCullMargin, wallCullMargin},
        visibleBounds.size +
            sf::Vector2f{wallCullMargin * 2.0f, wallCullMargin * 2.0f},
    };
    const sf::FloatRect tileBounds{
        tile.position,
        {
            static_cast<float>(tile.sourceRect.size.x),
            static_cast<float>(tile.sourceRect.size.y),
        },
    };
    return expanded.findIntersection(tileBounds).has_value();
}

struct BoundaryItem
{
    enum class Kind
    {
        Entity,
        Wall
    };

    Kind kind = Kind::Entity;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    const Rendering::TerrainTileVisual* wall = nullptr;
    std::vector<Rendering::EntityPartCommand> parts;
    EntityKind entityKind = EntityKind::Unknown;
    const Rendering::RenderRampGeometry* rampMask = nullptr;
    Rendering::RampMaskMode rampMaskMode =
        Rendering::RampMaskMode::None;
    std::optional<Rendering::RampMaskLocalSort> rampMaskLocalSort;
};

void orderMaskedReplaysWithinRamp(
    std::vector<BoundaryItem>& boundary)
{
    struct RampGroup
    {
        RampId rampId;
        std::vector<std::size_t> slots;
    };

    std::vector<RampGroup> groups;
    for (std::size_t index = 0; index < boundary.size(); ++index)
    {
        const BoundaryItem& item = boundary[index];
        if (!item.rampMaskLocalSort)
        {
            continue;
        }

        const RampId rampId = item.rampMaskLocalSort->rampId;
        const auto group = std::find_if(
            groups.begin(),
            groups.end(),
            [rampId](const RampGroup& candidate)
            {
                return candidate.rampId == rampId;
            });
        if (group != groups.end())
        {
            group->slots.push_back(index);
        }
        else
        {
            groups.push_back({rampId, {index}});
        }
    }

    for (const RampGroup& group : groups)
    {
        std::vector<BoundaryItem> items;
        items.reserve(group.slots.size());
        for (const std::size_t slot : group.slots)
        {
            items.push_back(std::move(boundary[slot]));
        }

        std::stable_sort(
            items.begin(),
            items.end(),
            [](const BoundaryItem& lhs, const BoundaryItem& rhs)
            {
                const float lhsPivotY =
                    lhs.rampMaskLocalSort->entityPivotY;
                const float rhsPivotY =
                    rhs.rampMaskLocalSort->entityPivotY;
                if (lhsPivotY != rhsPivotY)
                {
                    return lhsPivotY < rhsPivotY;
                }
                return lhs.stableOrder < rhs.stableOrder;
            });

        for (std::size_t index = 0; index < group.slots.size(); ++index)
        {
            boundary[group.slots[index]] = std::move(items[index]);
        }
    }
}
}

namespace Rendering
{
RenderQueue LevelRenderComposer::compose(
    const RenderScene& scene,
    const RenderPlan& plan,
    const sf::FloatRect& visibleBounds) const
{
    RenderQueue result;
    result.unresolvedActors = plan.unresolvedActors;

    // UI children are already sorted by the planner; pass through directly.
    result.uiChildDraws.reserve(plan.uiChildItems.size());
    for (const PlannedUiChildItem& item : plan.uiChildItems)
    {
        RenderQueue::UiChildDrawItem draw;
        draw.level = item.level;
        draw.sortY = item.sortY;
        draw.stableOrder = item.stableOrder;
        draw.child = item.child;
        draw.context = item.context;
        result.uiChildDraws.push_back(std::move(draw));
    }

    int maximumLevel = 0;
    for (const TerrainTileVisual& tile : scene.tiles)
    {
        maximumLevel = std::max(maximumLevel, tile.level);
    }
    for (const PlannedEntityRenderItem& item : plan.entityItems)
    {
        maximumLevel = std::max(maximumLevel, item.level);
    }

    for (int level = 0; level <= maximumLevel; ++level)
    {
        DrawCommand terrainLayer;
        terrainLayer.kind = DrawCommandKind::TerrainLayer;
        terrainLayer.terrainLevel = level;
        result.commands.push_back(std::move(terrainLayer));

        std::vector<BoundaryItem> boundary;
        for (const PlannedEntityRenderItem& item : plan.entityItems)
        {
            if (item.level != level)
            {
                continue;
            }
            BoundaryItem boundaryItem;
            boundaryItem.kind = BoundaryItem::Kind::Entity;
            boundaryItem.sortY = item.sortY;
            boundaryItem.stableOrder = item.stableOrder;
            boundaryItem.parts = item.parts;
            boundaryItem.entityKind = item.entityKind;
            boundaryItem.rampMask = item.rampMask;
            boundaryItem.rampMaskMode = item.rampMaskMode;
            boundaryItem.rampMaskLocalSort = item.rampMaskLocalSort;
            boundary.push_back(std::move(boundaryItem));
        }

        for (const TerrainTileVisual& tile : scene.tiles)
        {
            if (!tile.wall || tile.level != level + 1 ||
                !isWallNearView(tile, visibleBounds))
            {
                continue;
            }

            const auto attachments = plan.wallAttachments.find(&tile);
            BoundaryItem wallItem;
            wallItem.kind = BoundaryItem::Kind::Wall;
            wallItem.sortY = tile.position.y +
                static_cast<float>(tile.sourceRect.size.y);
            wallItem.stableOrder = tile.stableOrder;
            wallItem.wall = &tile;
            if (attachments != plan.wallAttachments.end())
            {
                wallItem.parts.reserve(attachments->second.size());
                for (const EntityPartCommand& attachment :
                     attachments->second)
                {
                    wallItem.parts.push_back(attachment);
                }
            }
            boundary.push_back(std::move(wallItem));
        }

        std::stable_sort(
            boundary.begin(),
            boundary.end(),
            [](const BoundaryItem& lhs, const BoundaryItem& rhs)
            {
                if (lhs.sortY != rhs.sortY)
                {
                    return lhs.sortY < rhs.sortY;
                }
                if (lhs.kind != rhs.kind)
                {
                    const BoundaryItem& entityItem =
                        lhs.kind == BoundaryItem::Kind::Entity
                            ? lhs
                            : rhs;
                    const bool keepRampBehindWall =
                        isRampKind(entityItem.entityKind);
                    return keepRampBehindWall
                               ? lhs.kind == BoundaryItem::Kind::Entity
                               : lhs.kind == BoundaryItem::Kind::Wall;
                }
                return lhs.stableOrder < rhs.stableOrder;
            });
        orderMaskedReplaysWithinRamp(boundary);
        for (const BoundaryItem& item : boundary)
        {
            result.commands.push_back(
                {
                    item.kind == BoundaryItem::Kind::Wall
                        ? DrawCommandKind::TerrainTile
                        : DrawCommandKind::EntityPart,
                    item.wall,
                    item.parts,
                    item.rampMask,
                    item.rampMaskMode,
                });
        }
    }
    return result;
}
}
