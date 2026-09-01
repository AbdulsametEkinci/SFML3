#include "EntityRenderPlanner.hpp"

#include "EntityAnimationCatalog.hpp"
#include "RampRenderBuilder.hpp"
#include "SpritePartition.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>

namespace
{
Rendering::EntityPartCommand makeEntityPart(
    int tilesetUid,
    sf::IntRect sourceRect,
    sf::Vector2f position,
    sf::Vector2f scale,
    bool flipHorizontally,
    sf::Color color,
    sf::Vector2f entityPivot,
    const Presentation::VisualTransform& visualTransform)
{
    const sf::Vector2f relative = position - entityPivot;
    position = entityPivot + visualTransform.offset +
               sf::Vector2f{
                   relative.x * visualTransform.scale.x,
                   relative.y * visualTransform.scale.y,
               };
    scale = {
        scale.x * visualTransform.scale.x,
        scale.y * visualTransform.scale.y,
    };
    if (flipHorizontally)
    {
        position.x +=
            static_cast<float>(sourceRect.size.x) * scale.x;
        scale.x = -scale.x;
    }
    return {
        tilesetUid,
        sourceRect,
        position,
        scale,
        color,
        visualTransform.rotationDegrees,
        entityPivot + visualTransform.offset,
    };
}

sf::FloatRect orderingBounds(
    sf::Vector2f position,
    sf::IntRect sourceRect,
    sf::Vector2f scale)
{
    const sf::Vector2f opposite{
        position.x + static_cast<float>(sourceRect.size.x) * scale.x,
        position.y + static_cast<float>(sourceRect.size.y) * scale.y,
    };
    const sf::Vector2f topLeft{
        std::min(position.x, opposite.x),
        std::min(position.y, opposite.y),
    };
    const sf::Vector2f bottomRight{
        std::max(position.x, opposite.x),
        std::max(position.y, opposite.y),
    };
    return {topLeft, bottomRight - topLeft};
}

sf::Color entityColor(
    const Presentation::RenderEntityState& entity)
{
    const float opacity = std::clamp(entity.opacity, 0.0f, 1.0f);
    const auto alpha = static_cast<std::uint8_t>(std::lround(
        opacity * static_cast<float>(entity.tint.a)));
    return {
        entity.tint.r,
        entity.tint.g,
        entity.tint.b,
        alpha,
    };
}

const Rendering::RenderRampGeometry* findActiveRamp(
    const Rendering::RenderScene& scene,
    const Presentation::RenderEntityState& entity)
{
    if (!entity.activeRampId)
    {
        return nullptr;
    }

    // Ramp geometry exists independently of optional OnRampP1 overlay tiles.
    return scene.findRamp(*entity.activeRampId);
}

void appendStandardEntityItems(
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    Rendering::RenderPlan& plan)
{
    for (const Presentation::RenderEntityState& actor : snapshot.entities)
    {
        const Rendering::EntityVisual* visual =
            scene.resolveEntityVisual(
                actor.id,
                actor.kind,
                actor.resourceState);
        if (!visual || visual->sourceRect.size.x <= 0 ||
            visual->sourceRect.size.y <= 0 ||
            visual->displaySize.x <= 0.0f ||
            visual->displaySize.y <= 0.0f)
        {
            plan.unresolvedActors.push_back(actor.id);
            continue;
        }
        if (isRampKind(visual->kind))
        {
            continue;
        }

        const Rendering::SampledEntityFrame frame =
            Rendering::EntityAnimationSampler{}.sample(
                *visual,
                actor.animation);

        const sf::Vector2f scale{
            visual->displaySize.x /
                static_cast<float>(visual->sourceRect.size.x),
            visual->displaySize.y /
                static_cast<float>(visual->sourceRect.size.y),
        };
        const sf::Vector2f pivotPixels{
            std::round(visual->pivot.x * visual->displaySize.x),
            std::round(visual->pivot.y * visual->displaySize.y),
        };
        const sf::Vector2f topLeft =
            actor.position - pivotPixels;
        const sf::Color color = entityColor(actor);

        const std::optional<RampId>& activeRampId =
            actor.activeRampId;
        const Rendering::RenderRampGeometry* activeRamp =
            findActiveRamp(scene, actor);
        if (activeRampId)
        {
            const int rampRenderLevel =
                activeRamp
                    ? activeRamp->lowerLevel + 1
                    : actor.level;
            std::vector<Rendering::EntityPartCommand> riderParts;
            riderParts.push_back(
                makeEntityPart(
                    frame.tilesetUid,
                    frame.sourceRect,
                    topLeft,
                    scale,
                    frame.flipHorizontally,
                    color,
                    actor.position,
                    actor.visualTransform));

            // Keep the rider on the Ramp's upper render plane and fixed
            // depth anchor until traversal ends. OnRampP1 is a separate,
            // Ramp-owned overlay so unrelated entities retain their own
            // partition ordering.
            Rendering::PlannedEntityRenderItem riderItem{
                rampRenderLevel,
                activeRamp
                    ? activeRamp->renderPivot.y
                    : actor.position.y,
                visual->stableOrder * 2,
                std::move(riderParts),
                actor.id,
                actor.position,
                actor.level,
                visual->kind,
                activeRamp,
            };
            riderItem.orderingBounds = orderingBounds(
                topLeft,
                frame.sourceRect,
                scale);
            plan.entityItems.push_back(std::move(riderItem));
            continue;
        }

        const std::vector<Rendering::SpriteSlice> slices =
            Rendering::EntitySpriteSlicer{}.slice(
                *visual,
                frame.sourceRect,
                actor.position);
        for (const Rendering::SpriteSlice& slice : slices)
        {
            const Presentation::VisualTransform visualTransform =
                slice.visualTransformPolicy ==
                        Rendering::SpriteVisualTransformPolicy::
                            InheritEntityTransform
                    ? actor.visualTransform
                    : Presentation::VisualTransform{};
            Rendering::PlannedEntityRenderItem sliceItem{
                actor.level + slice.levelDelta,
                slice.sortY,
                visual->stableOrder * 2 +
                    slice.stableOrderOffset,
                {
                    makeEntityPart(
                        frame.tilesetUid,
                        slice.sourceRect,
                        slice.position,
                        slice.scale,
                        frame.flipHorizontally,
                        color,
                        actor.position,
                        visualTransform),
                },
                actor.id,
                actor.position,
                actor.level,
                visual->kind,
                nullptr,
            };
            sliceItem.orderingBounds = orderingBounds(
                slice.position,
                slice.sourceRect,
                slice.scale);
            plan.entityItems.push_back(std::move(sliceItem));
        }
    }
}

void appendRampItems(
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    Rendering::RenderPlan& plan)
{
    for (const Presentation::RenderEntityState& actor : snapshot.entities)
    {
        const Rendering::EntityVisual* visual =
            scene.resolveEntityVisual(
                actor.id,
                actor.kind,
                actor.resourceState);
        if (!visual || !isRampKind(visual->kind))
        {
            continue;
        }

        const std::optional<Rendering::RampRenderDescription> ramp =
            Rendering::RampRenderBuilder{}.build(scene, actor, *visual);
        if (!ramp)
        {
            plan.unresolvedActors.push_back(actor.id);
            continue;
        }

        Rendering::PlannedEntityRenderItem rampItem{
            ramp->baseLevel,
            ramp->sortY,
            ramp->stableOrder,
            ramp->bodyParts,
            actor.id,
            actor.position,
            actor.level,
            visual->kind,
            nullptr,
        };
        rampItem.rampMaskEligible = false;
        plan.entityItems.push_back(std::move(rampItem));
        if (ramp->upperWall && ramp->upperWallPart)
        {
            plan.wallAttachments[ramp->upperWall].push_back(
                *ramp->upperWallPart);
        }
    }
}
}

namespace Rendering
{
RenderPlan EntityRenderPlanner::build(
    const RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot) const
{
    RenderPlan result;
    result.entityItems.reserve(snapshot.entities.size() * 2);
    appendStandardEntityItems(scene, snapshot, result);
    appendRampItems(scene, snapshot, result);
    return result;
}
}
