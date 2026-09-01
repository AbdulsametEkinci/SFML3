#include "RampRenderPlanner.hpp"

#include <SFML/Graphics/Transform.hpp>
#include <SFML/System/Angle.hpp>

#include <algorithm>
#include <iterator>
#include <limits>
#include <utility>
#include <vector>

namespace
{
struct RampRenderContext
{
    const Rendering::RenderRampGeometry* ramp = nullptr;
    float frontRiderY = 0.0f;
    float frontRiderSortY = 0.0f;
    std::size_t frontRiderStableOrder = 0;
    float lowerReplayThreshold = 0.0f;
    bool hasRider = false;
    bool hasOverlay = false;
    sf::FloatRect influenceBounds;
    sf::FloatRect maskBounds;
};

RampRenderContext* findContext(
    std::vector<RampRenderContext>& contexts,
    const Rendering::RenderRampGeometry* ramp)
{
    const auto found = std::find_if(
        contexts.begin(),
        contexts.end(),
        [ramp](const RampRenderContext& context)
        {
            return context.ramp == ramp;
        });
    return found != contexts.end() ? &*found : nullptr;
}

const RampRenderContext* findContext(
    const std::vector<RampRenderContext>& contexts,
    const Rendering::RenderRampGeometry* ramp)
{
    const auto found = std::find_if(
        contexts.begin(),
        contexts.end(),
        [ramp](const RampRenderContext& context)
        {
            return context.ramp == ramp;
        });
    return found != contexts.end() ? &*found : nullptr;
}

void extendBounds(sf::FloatRect& bounds, const sf::FloatRect& addition)
{
    if (addition.size.x <= 0.0f || addition.size.y <= 0.0f)
    {
        return;
    }
    if (bounds.size.x <= 0.0f || bounds.size.y <= 0.0f)
    {
        bounds = addition;
        return;
    }

    const float left = std::min(
        bounds.position.x,
        addition.position.x);
    const float top = std::min(
        bounds.position.y,
        addition.position.y);
    const float right = std::max(
        bounds.position.x + bounds.size.x,
        addition.position.x + addition.size.x);
    const float bottom = std::max(
        bounds.position.y + bounds.size.y,
        addition.position.y + addition.size.y);
    bounds = {{left, top}, {right - left, bottom - top}};
}

sf::FloatRect polygonBounds(
    const std::vector<sf::Vector2f>& polygon)
{
    if (polygon.empty())
    {
        return {};
    }

    float left = polygon.front().x;
    float right = left;
    float top = polygon.front().y;
    float bottom = top;
    for (const sf::Vector2f point : polygon)
    {
        left = std::min(left, point.x);
        right = std::max(right, point.x);
        top = std::min(top, point.y);
        bottom = std::max(bottom, point.y);
    }
    return {{left, top}, {right - left, bottom - top}};
}

sf::FloatRect partBounds(
    const Rendering::EntityPartCommand& part)
{
    const sf::Vector2f opposite{
        part.position.x +
            static_cast<float>(part.sourceRect.size.x) * part.scale.x,
        part.position.y +
            static_cast<float>(part.sourceRect.size.y) * part.scale.y,
    };
    const sf::Vector2f topLeft{
        std::min(part.position.x, opposite.x),
        std::min(part.position.y, opposite.y),
    };
    const sf::Vector2f bottomRight{
        std::max(part.position.x, opposite.x),
        std::max(part.position.y, opposite.y),
    };
    const sf::FloatRect bounds{topLeft, bottomRight - topLeft};
    if (part.rotationDegrees == 0.0f)
    {
        return bounds;
    }

    sf::Transform rotation;
    rotation.rotate(
        sf::degrees(part.rotationDegrees),
        part.rotationPivot);
    return rotation.transformRect(bounds);
}

bool itemTouchesBounds(
    const Rendering::PlannedEntityRenderItem& item,
    const sf::FloatRect& bounds)
{
    return std::any_of(
        item.parts.begin(),
        item.parts.end(),
        [&bounds](const Rendering::EntityPartCommand& part)
        {
            return partBounds(part).findIntersection(bounds).has_value();
        });
}

bool ownerTouchesBounds(
    const std::vector<Rendering::PlannedEntityRenderItem>& items,
    std::size_t itemCount,
    EntityId owner,
    const sf::FloatRect& bounds)
{
    for (std::size_t index = 0; index < itemCount; ++index)
    {
        const Rendering::PlannedEntityRenderItem& item = items[index];
        if (item.owner == owner && item.rampMaskEligible &&
            !item.rampMask && itemTouchesBounds(item, bounds))
        {
            return true;
        }
    }
    return false;
}

std::vector<RampRenderContext> buildContexts(
    const Rendering::RenderScene& scene,
    const Rendering::RenderPlan& plan)
{
    std::vector<RampRenderContext> contexts;
    for (const Rendering::PlannedEntityRenderItem& item :
         plan.entityItems)
    {
        if (!item.owner || !item.activeRamp)
        {
            continue;
        }

        RampRenderContext* context = findContext(
            contexts,
            item.activeRamp);
        if (!context)
        {
            contexts.push_back({item.activeRamp});
            context = &contexts.back();
        }

        if (!context->hasRider ||
            item.ownerPosition.y > context->frontRiderY ||
            (item.ownerPosition.y == context->frontRiderY &&
             item.stableOrder > context->frontRiderStableOrder))
        {
            context->frontRiderY = item.ownerPosition.y;
            context->frontRiderSortY = item.sortY;
            context->frontRiderStableOrder = item.stableOrder;
        }
        context->hasRider = true;
    }

    std::stable_sort(
        contexts.begin(),
        contexts.end(),
        [](const RampRenderContext& lhs,
           const RampRenderContext& rhs)
        {
            return lhs.ramp->id.value < rhs.ramp->id.value;
        });

    for (RampRenderContext& context : contexts)
    {
        context.maskBounds = polygonBounds(
            context.ramp->renderOcclusionMask);
        context.influenceBounds = context.maskBounds;
        context.lowerReplayThreshold = std::max(
            context.frontRiderY,
            context.ramp->renderPivot.y);

        const Rendering::OnRampTileGroup* overlay =
            scene.findOnRampTiles(context.ramp->id);
        if (!overlay || overlay->tiles.empty())
        {
            continue;
        }

        context.hasOverlay = true;
        context.influenceBounds = {};
        for (const Rendering::TerrainTileVisual& tile : overlay->tiles)
        {
            extendBounds(
                context.influenceBounds,
                {
                    tile.position,
                    {
                        static_cast<float>(tile.sourceRect.size.x),
                        static_cast<float>(tile.sourceRect.size.y),
                    },
                });
        }
    }
    return contexts;
}

void appendMaskedReplays(
    std::vector<Rendering::PlannedEntityRenderItem>& items,
    const std::vector<RampRenderContext>& contexts)
{
    const std::size_t originalCount = items.size();
    std::vector<EntityId> processedOwners;
    std::vector<Rendering::PlannedEntityRenderItem> replays;

    for (std::size_t baseIndex = 0;
         baseIndex < originalCount; ++baseIndex)
    {
        Rendering::PlannedEntityRenderItem& base = items[baseIndex];
        if (!base.owner || base.activeRamp ||
            !base.rampMaskEligible || base.rampMask ||
            base.level != base.ownerLevel ||
            std::find(
                processedOwners.begin(),
                processedOwners.end(),
                base.owner) != processedOwners.end())
        {
            continue;
        }
        processedOwners.push_back(base.owner);

        const RampRenderContext* selected = nullptr;
        float selectedDistance = std::numeric_limits<float>::max();
        for (const RampRenderContext& context : contexts)
        {
            if (base.ownerLevel != context.ramp->lowerLevel ||
                base.ownerPosition.y <= context.lowerReplayThreshold ||
                context.maskBounds.size.x <= 0.0f ||
                context.maskBounds.size.y <= 0.0f ||
                !ownerTouchesBounds(
                    items,
                    originalCount,
                    base.owner,
                    context.maskBounds))
            {
                continue;
            }

            const sf::Vector2f delta =
                base.ownerPosition - context.ramp->renderPivot;
            const float distance =
                delta.x * delta.x + delta.y * delta.y;
            if (distance < selectedDistance)
            {
                selected = &context;
                selectedDistance = distance;
            }
        }
        if (!selected)
        {
            continue;
        }

        std::vector<std::size_t> maskedIndices;
        std::vector<Rendering::EntityPartCommand> maskedParts;
        for (std::size_t index = 0; index < originalCount; ++index)
        {
            Rendering::PlannedEntityRenderItem& item = items[index];
            if (item.owner != base.owner || !item.rampMaskEligible ||
                item.rampMask)
            {
                continue;
            }

            bool itemTouchesMask = false;
            for (const Rendering::EntityPartCommand& part : item.parts)
            {
                if (partBounds(part).findIntersection(
                        selected->maskBounds))
                {
                    maskedParts.push_back(part);
                    itemTouchesMask = true;
                }
            }
            if (itemTouchesMask)
            {
                maskedIndices.push_back(index);
            }
        }
        if (maskedParts.empty())
        {
            continue;
        }

        Rendering::PlannedEntityRenderItem replay = base;
        replay.level = selected->ramp->lowerLevel + 1;
        replay.sortY = base.ownerPosition.y;
        replay.parts = std::move(maskedParts);
        replay.activeRamp = nullptr;
        replay.rampMask = selected->ramp;
        replay.rampMaskMode = Rendering::RampMaskMode::Inside;
        replay.rampMaskEligible = false;
        replay.rampOrderGroup = selected->ramp;
        replays.push_back(std::move(replay));

        for (const std::size_t index : maskedIndices)
        {
            items[index].rampMask = selected->ramp;
            items[index].rampMaskMode =
                Rendering::RampMaskMode::Outside;
        }
    }

    items.insert(
        items.end(),
        std::make_move_iterator(replays.begin()),
        std::make_move_iterator(replays.end()));
}

void appendOverlayItems(
    const Rendering::RenderScene& scene,
    const std::vector<RampRenderContext>& contexts,
    std::vector<Rendering::PlannedEntityRenderItem>& items)
{
    for (const RampRenderContext& context : contexts)
    {
        if (!context.hasOverlay)
        {
            continue;
        }

        const Rendering::OnRampTileGroup* overlay =
            scene.findOnRampTiles(context.ramp->id);
        if (!overlay || overlay->tiles.empty())
        {
            continue;
        }

        Rendering::PlannedEntityRenderItem item;
        item.level = context.ramp->lowerLevel + 1;
        item.sortY = context.ramp->renderPivot.y;
        item.stableOrder = overlay->tiles.front().stableOrder;
        item.ownerPosition = context.ramp->renderPivot;
        item.ownerLevel = item.level;
        item.rampMaskEligible = false;
        item.orderingBounds = context.influenceBounds;
        item.rampOrderGroup = context.ramp;
        item.rampRenderBand =
            Rendering::RampRenderBand::OverlayPlane;
        item.parts.reserve(overlay->tiles.size());
        for (const Rendering::TerrainTileVisual& tile : overlay->tiles)
        {
            item.parts.push_back(
                {
                    tile.tilesetUid,
                    tile.sourceRect,
                    tile.position,
                    {1.0f, 1.0f},
                });
        }
        items.push_back(std::move(item));
    }
}

void assignOrderGroups(
    std::vector<Rendering::PlannedEntityRenderItem>& items,
    const std::vector<RampRenderContext>& contexts)
{
    for (Rendering::PlannedEntityRenderItem& item : items)
    {
        if (item.rampOrderGroup)
        {
            continue;
        }
        if (item.activeRamp)
        {
            if (findContext(contexts, item.activeRamp))
            {
                item.rampOrderGroup = item.activeRamp;
            }
            continue;
        }
        if (isRampKind(item.entityKind))
        {
            continue;
        }
        if (item.rampMask)
        {
            const RampRenderContext* context = findContext(
                contexts,
                item.rampMask);
            if (context &&
                item.level == context->ramp->lowerLevel + 1)
            {
                item.rampOrderGroup = item.rampMask;
            }
            continue;
        }
        if (!item.owner)
        {
            continue;
        }

        const RampRenderContext* selected = nullptr;
        float selectedDistance = std::numeric_limits<float>::max();
        for (const RampRenderContext& context : contexts)
        {
            const int upperLevel = context.ramp->lowerLevel + 1;
            if (item.level != upperLevel ||
                (item.ownerLevel != context.ramp->lowerLevel &&
                 item.ownerLevel != upperLevel) ||
                !item.orderingBounds.findIntersection(
                    context.influenceBounds))
            {
                continue;
            }

            const sf::Vector2f delta =
                item.ownerPosition - context.ramp->renderPivot;
            const float distance =
                delta.x * delta.x + delta.y * delta.y;
            if (distance < selectedDistance)
            {
                selected = &context;
                selectedDistance = distance;
            }
        }
        if (selected)
        {
            item.rampOrderGroup = selected->ramp;
        }
    }
}

bool sortsBeforeFrontRider(
    const Rendering::PlannedEntityRenderItem& item,
    const RampRenderContext& context)
{
    if (item.sortY != context.frontRiderSortY)
    {
        return item.sortY < context.frontRiderSortY;
    }
    return item.stableOrder < context.frontRiderStableOrder;
}

void classifyOrderBands(
    std::vector<Rendering::PlannedEntityRenderItem>& items,
    const std::vector<RampRenderContext>& contexts)
{
    for (Rendering::PlannedEntityRenderItem& item : items)
    {
        if (!item.rampOrderGroup ||
            item.rampRenderBand ==
                Rendering::RampRenderBand::OverlayPlane)
        {
            continue;
        }

        const RampRenderContext* context = findContext(
            contexts,
            item.rampOrderGroup);
        if (!context)
        {
            item.rampOrderGroup = nullptr;
            continue;
        }
        if (item.activeRamp == context->ramp)
        {
            item.rampRenderBand =
                Rendering::RampRenderBand::Riders;
            continue;
        }

        const bool upperLevelBelowPivot =
            item.level == context->ramp->lowerLevel + 1 &&
            item.sortY > context->ramp->renderPivot.y;
        if (upperLevelBelowPivot)
        {
            item.rampRenderBand = context->hasOverlay
                                      ? Rendering::RampRenderBand::Foreground
                                      : Rendering::RampRenderBand::OverlayPlane;
            continue;
        }
        if (sortsBeforeFrontRider(item, *context))
        {
            item.rampRenderBand =
                Rendering::RampRenderBand::BehindRiders;
            continue;
        }
        if (!context->hasOverlay ||
            item.ownerLevel == context->ramp->lowerLevel)
        {
            item.rampRenderBand =
                Rendering::RampRenderBand::BeforeOverlay;
            continue;
        }
        item.rampRenderBand =
            Rendering::RampRenderBand::AfterOverlay;
    }
}
}

namespace Rendering
{
void RampRenderPlanner::apply(
    const RenderScene& scene,
    RenderPlan& plan) const
{
    const std::vector<RampRenderContext> contexts =
        buildContexts(scene, plan);
    if (contexts.empty())
    {
        return;
    }

    appendMaskedReplays(plan.entityItems, contexts);
    appendOverlayItems(scene, contexts, plan.entityItems);
    assignOrderGroups(plan.entityItems, contexts);
    classifyOrderBands(plan.entityItems, contexts);
}
}
