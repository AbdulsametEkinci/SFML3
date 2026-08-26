#include "RampOcclusionComposer.hpp"

#include <SFML/Graphics/Transform.hpp>
#include <SFML/System/Angle.hpp>

#include <algorithm>
#include <iterator>
#include <utility>
#include <vector>

namespace
{
sf::FloatRect maskBounds(const Rendering::RenderRampGeometry& ramp)
{
    if (ramp.renderOcclusionMask.empty())
    {
        return {};
    }

    float left = ramp.renderOcclusionMask.front().x;
    float right = left;
    float top = ramp.renderOcclusionMask.front().y;
    float bottom = top;
    for (const sf::Vector2f point : ramp.renderOcclusionMask)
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

std::vector<Rendering::EntityPartCommand> partsInsideMaskBounds(
    const Rendering::PlannedEntityRenderItem& item,
    const sf::FloatRect& bounds)
{
    std::vector<Rendering::EntityPartCommand> result;
    for (const Rendering::EntityPartCommand& part : item.parts)
    {
        if (partBounds(part).findIntersection(bounds))
        {
            result.push_back(part);
        }
    }
    return result;
}

void appendMaskedReplays(
    std::vector<Rendering::PlannedEntityRenderItem>& items)
{
    const std::size_t originalCount = items.size();
    std::vector<std::size_t> riderIndices;
    for (std::size_t index = 0; index < originalCount; ++index)
    {
        if (items[index].owner && items[index].activeRamp)
        {
            riderIndices.push_back(index);
        }
    }

    std::vector<Rendering::PlannedEntityRenderItem> replays;
    for (const std::size_t riderIndex : riderIndices)
    {
        const Rendering::PlannedEntityRenderItem& rider =
            items[riderIndex];
        const Rendering::RenderRampGeometry& ramp = *rider.activeRamp;
        for (std::size_t index = 0; index < originalCount; ++index)
        {
            Rendering::PlannedEntityRenderItem& basePart = items[index];
            if (!basePart.owner || basePart.owner == rider.owner ||
                !basePart.rampMaskEligible || basePart.rampMask ||
                basePart.ownerLevel != ramp.lowerLevel ||
                basePart.level != ramp.lowerLevel ||
                basePart.ownerPosition.y <=
                    ramp.renderPivot.y ||
                basePart.ownerPosition.y <=
                    rider.ownerPosition.y)
            {
                continue;
            }

            const sf::FloatRect bounds = maskBounds(ramp);
            std::vector<std::size_t> maskedItemIndices;
            std::vector<Rendering::EntityPartCommand> maskedParts;
            for (std::size_t partIndex = 0;
                 partIndex < originalCount;
                 ++partIndex)
            {
                Rendering::PlannedEntityRenderItem& entityPart =
                    items[partIndex];
                if (entityPart.owner != basePart.owner ||
                    !entityPart.rampMaskEligible || entityPart.rampMask)
                {
                    continue;
                }

                std::vector<Rendering::EntityPartCommand> insideParts =
                    partsInsideMaskBounds(entityPart, bounds);
                if (insideParts.empty())
                {
                    continue;
                }

                maskedItemIndices.push_back(partIndex);
                maskedParts.insert(
                    maskedParts.end(),
                    std::make_move_iterator(insideParts.begin()),
                    std::make_move_iterator(insideParts.end()));
            }
            if (maskedParts.empty())
            {
                continue;
            }

            // All pixels of this entity that touch the Ramp mask become one
            // atomic replay. Geometry stays unchanged; only its render-plane
            // sort pivot becomes the entity's original P1 pivot.
            Rendering::PlannedEntityRenderItem replay = basePart;
            replay.level = ramp.lowerLevel + 1;
            replay.sortY = basePart.ownerPosition.y;
            replay.parts = std::move(maskedParts);
            replay.activeRamp = nullptr;
            replay.rampMask = &ramp;
            replay.rampMaskMode = Rendering::RampMaskMode::Inside;
            replays.push_back(std::move(replay));

            for (const std::size_t maskedIndex : maskedItemIndices)
            {
                items[maskedIndex].rampMask = &ramp;
                items[maskedIndex].rampMaskMode =
                    Rendering::RampMaskMode::Outside;
            }
        }
    }

    items.insert(
        items.end(),
        std::make_move_iterator(replays.begin()),
        std::make_move_iterator(replays.end()));
}
}

namespace Rendering
{
void RampOcclusionComposer::apply(RenderPlan& plan) const
{
    appendMaskedReplays(plan.entityItems);
}
}
