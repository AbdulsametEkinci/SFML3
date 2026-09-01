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
    EntityKind entityKind = EntityKind::Unknown;
    const Rendering::RenderRampGeometry* rampMask = nullptr;
    Rendering::RampMaskMode rampMaskMode =
        Rendering::RampMaskMode::None;
    const Rendering::RenderRampGeometry* rampOrderGroup = nullptr;
    Rendering::RampRenderBand rampRenderBand =
        Rendering::RampRenderBand::BehindRiders;
};

struct RampOrderSlots
{
    const Rendering::RenderRampGeometry* ramp = nullptr;
    bool hasRider = false;
    std::vector<std::size_t> slots;
};

bool normalEntityLess(const BoundaryItem& lhs, const BoundaryItem& rhs)
{
    if (lhs.sortY != rhs.sortY)
    {
        return lhs.sortY < rhs.sortY;
    }
    return lhs.stableOrder < rhs.stableOrder;
}

RampOrderSlots* findSlots(
    std::vector<RampOrderSlots>& groups,
    const Rendering::RenderRampGeometry* ramp)
{
    const auto found = std::find_if(
        groups.begin(),
        groups.end(),
        [ramp](const RampOrderSlots& group)
        {
            return group.ramp == ramp;
        });
    return found != groups.end() ? &*found : nullptr;
}

void applyPreparedRampOrder(std::vector<BoundaryItem>& boundary)
{
    // RampRenderPlanner owns membership and depth policy. This pass only
    // applies its typed order bands to disjoint slots in the normal boundary.
    std::vector<RampOrderSlots> groups;
    for (std::size_t index = 0; index < boundary.size(); ++index)
    {
        const BoundaryItem& item = boundary[index];
        if (!item.rampOrderGroup)
        {
            continue;
        }

        RampOrderSlots* group = findSlots(
            groups,
            item.rampOrderGroup);
        if (!group)
        {
            groups.push_back({item.rampOrderGroup});
            group = &groups.back();
        }
        group->slots.push_back(index);
        group->hasRider = group->hasRider ||
            item.rampRenderBand == Rendering::RampRenderBand::Riders;
    }

    std::stable_sort(
        groups.begin(),
        groups.end(),
        [](const RampOrderSlots& lhs, const RampOrderSlots& rhs)
        {
            return lhs.ramp->id.value < rhs.ramp->id.value;
        });

    for (RampOrderSlots& group : groups)
    {
        if (!group.hasRider)
        {
            continue;
        }

        std::sort(group.slots.begin(), group.slots.end());
        std::vector<BoundaryItem> ordered;
        ordered.reserve(group.slots.size());
        for (const std::size_t slot : group.slots)
        {
            ordered.push_back(boundary[slot]);
        }

        std::stable_sort(
            ordered.begin(),
            ordered.end(),
            [](const BoundaryItem& lhs, const BoundaryItem& rhs)
            {
                if (lhs.rampRenderBand != rhs.rampRenderBand)
                {
                    return lhs.rampRenderBand < rhs.rampRenderBand;
                }
                if (lhs.rampRenderBand ==
                        Rendering::RampRenderBand::Riders &&
                    lhs.ownerPosition.y != rhs.ownerPosition.y)
                {
                    return lhs.ownerPosition.y < rhs.ownerPosition.y;
                }
                return normalEntityLess(lhs, rhs);
            });

        for (std::size_t index = 0;
             index < group.slots.size(); ++index)
        {
            boundary[group.slots[index]] =
                std::move(ordered[index]);
        }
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
                    item.entityKind,
                    item.rampMask,
                    item.rampMaskMode,
                    item.rampOrderGroup,
                    item.rampRenderBand,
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
        applyPreparedRampOrder(boundary);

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
