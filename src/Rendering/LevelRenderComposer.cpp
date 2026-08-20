#include "LevelRenderComposer.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace
{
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
    EntityId owner;
    sf::Vector2f ownerPosition;
    int ownerLevel = 0;
    EntityKind entityKind = EntityKind::Unknown;
    const Rendering::RenderRampGeometry* activeRamp = nullptr;
    const Rendering::RenderRampGeometry* rampMask = nullptr;
    Rendering::RampMaskMode rampMaskMode =
        Rendering::RampMaskMode::None;
};

bool normalEntityLess(const BoundaryItem& lhs, const BoundaryItem& rhs)
{
    if (lhs.sortY != rhs.sortY)
    {
        return lhs.sortY < rhs.sortY;
    }
    return lhs.stableOrder < rhs.stableOrder;
}

void applyRampEntityPolicy(std::vector<BoundaryItem>& boundary)
{
    const auto activeFound = std::find_if(
        boundary.begin(),
        boundary.end(),
        [](const BoundaryItem& item)
        {
            return item.kind == BoundaryItem::Kind::Entity &&
                   item.owner && item.activeRamp;
        });
    if (activeFound == boundary.end())
    {
        return;
    }

    const EntityId activeOwner = activeFound->owner;
    const float rampBoundaryY = activeFound->activeRamp->renderPivot.y;

    std::vector<std::size_t> participantSlots;
    std::vector<BoundaryItem> normalSide;
    std::vector<BoundaryItem> belowRampPivot;
    for (std::size_t index = 0; index < boundary.size(); ++index)
    {
        const BoundaryItem& item = boundary[index];
        if (item.kind != BoundaryItem::Kind::Entity || !item.owner)
        {
            continue;
        }

        participantSlots.push_back(index);
        if (item.owner != activeOwner &&
            item.ownerPosition.y > rampBoundaryY)
        {
            belowRampPivot.push_back(item);
        }
        else
        {
            normalSide.push_back(item);
        }
    }

    if (belowRampPivot.empty())
    {
        return;
    }

    std::stable_sort(
        normalSide.begin(),
        normalSide.end(),
        normalEntityLess);
    std::stable_sort(
        belowRampPivot.begin(),
        belowRampPivot.end(),
        normalEntityLess);
    normalSide.insert(
        normalSide.end(),
        belowRampPivot.begin(),
        belowRampPivot.end());

    for (std::size_t index = 0; index < participantSlots.size(); ++index)
    {
        boundary[participantSlots[index]] = std::move(normalSide[index]);
    }
}
}

namespace Rendering
{
RenderQueue LevelRenderComposer::compose(
    const RenderScene& scene,
    const RenderPlan& plan) const
{
    RenderQueue result;
    result.unresolvedActors = plan.unresolvedActors;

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
        for (const TerrainTileVisual& tile : scene.tiles)
        {
            if (tile.level != level || (level > 0 && tile.wall))
            {
                continue;
            }
            result.commands.push_back(
                {DrawCommandKind::TerrainTile, &tile, {}});
        }

        std::vector<BoundaryItem> boundary;
        for (const PlannedEntityRenderItem& item : plan.entityItems)
        {
            if (item.level != level)
            {
                continue;
            }
            boundary.push_back(
                {
                    BoundaryItem::Kind::Entity,
                    item.sortY,
                    item.stableOrder,
                    nullptr,
                    item.parts,
                    item.owner,
                    item.ownerPosition,
                    item.ownerLevel,
                    item.entityKind,
                    item.activeRamp,
                    item.rampMask,
                    item.rampMaskMode,
                });
        }

        for (const TerrainTileVisual& tile : scene.tiles)
        {
            if (!tile.wall || tile.level != level + 1)
            {
                continue;
            }

            const auto attachments = plan.wallAttachments.find(&tile);
            boundary.push_back(
                {
                    BoundaryItem::Kind::Wall,
                    tile.position.y +
                        static_cast<float>(tile.sourceRect.size.y),
                    tile.stableOrder,
                    &tile,
                    attachments != plan.wallAttachments.end()
                        ? attachments->second
                        : std::vector<EntityPartCommand>{},
                    {},
                    {},
                    0,
                    EntityKind::Unknown,
                });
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
        applyRampEntityPolicy(boundary);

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
