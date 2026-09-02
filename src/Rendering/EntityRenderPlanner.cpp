#include "EntityRenderPlanner.hpp"

#include "EntityAnimationCatalog.hpp"
#include "RampRenderBuilder.hpp"
#include "SpritePartition.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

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

const Rendering::RenderRampGeometry* activeRenderRamp(
    const Rendering::RenderScene& scene,
    const Presentation::RenderEntityState& entity)
{
    if (!entity.activeRampId)
    {
        return nullptr;
    }

    return scene.findRamp(*entity.activeRampId);
}

struct PreparedEntityPart
{
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    Rendering::EntityPartCommand part;
};

sf::FloatRect entityPartsBounds(
    const std::vector<PreparedEntityPart>& parts,
    bool& valid)
{
    valid = false;
    sf::Vector2f minimum;
    sf::Vector2f maximum;
    for (const PreparedEntityPart& prepared : parts)
    {
        const Rendering::EntityPartCommand& part = prepared.part;
        const sf::Vector2f opposite =
            part.position +
            sf::Vector2f{
                static_cast<float>(part.sourceRect.size.x) * part.scale.x,
                static_cast<float>(part.sourceRect.size.y) * part.scale.y,
            };
        const sf::Vector2f partMinimum{
            std::min(part.position.x, opposite.x),
            std::min(part.position.y, opposite.y),
        };
        const sf::Vector2f partMaximum{
            std::max(part.position.x, opposite.x),
            std::max(part.position.y, opposite.y),
        };
        if (!valid)
        {
            minimum = partMinimum;
            maximum = partMaximum;
            valid = true;
            continue;
        }
        minimum.x = std::min(minimum.x, partMinimum.x);
        minimum.y = std::min(minimum.y, partMinimum.y);
        maximum.x = std::max(maximum.x, partMaximum.x);
        maximum.y = std::max(maximum.y, partMaximum.y);
    }
    return valid ? sf::FloatRect{minimum, maximum - minimum}
                 : sf::FloatRect{};
}

bool entityIntersectsPromotionMask(
    const sf::FloatRect& entityBounds,
    bool hasEntityBounds,
    const sf::FloatRect& mask)
{
    return hasEntityBounds && mask.size.x > 0.0f && mask.size.y > 0.0f &&
           entityBounds.findIntersection(mask).has_value();
}

const Rendering::RenderRampGeometry* findPromotionRamp(
    const Rendering::RenderScene& scene,
    const Presentation::RenderEntityState& actor,
    const Rendering::RenderRampGeometry* activeRamp,
    int baseLevel,
    const sf::FloatRect& entityBounds,
    bool hasEntityBounds)
{
    if (isRampKind(actor.kind))
    {
        return nullptr;
    }

    if (activeRamp)
    {
        if (baseLevel == activeRamp->lowerLevel &&
            entityIntersectsPromotionMask(
                entityBounds,
                hasEntityBounds,
                activeRamp->upperLevelPromotionMask))
        {
            return activeRamp;
        }
    }

    const Rendering::RenderRampGeometry* best = nullptr;
    float bestDistanceSquared = 0.0f;
    for (const Rendering::RenderRampGeometry& ramp : scene.ramps)
    {
        // Screen Y grows downward. Only lower-plane entities whose pivot is
        // below the Ramp pivot may contribute pixels to this mask.
        if (baseLevel != ramp.lowerLevel ||
            actor.position.y <= ramp.renderPivot.y ||
            !entityIntersectsPromotionMask(
                entityBounds,
                hasEntityBounds,
                ramp.upperLevelPromotionMask))
        {
            continue;
        }

        const sf::Vector2f distance =
            actor.position - ramp.renderPivot;
        const float distanceSquared =
            distance.x * distance.x + distance.y * distance.y;
        if (!best || distanceSquared < bestDistanceSquared)
        {
            best = &ramp;
            bestDistanceSquared = distanceSquared;
        }
    }
    return best;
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

        const sf::Color color = entityColor(actor);
        const Rendering::RenderRampGeometry* activeRamp =
            activeRenderRamp(scene, actor);
        const int baseLevel = activeRamp
                                  ? activeRamp->lowerLevel
                                  : actor.level;

        const std::vector<Rendering::SpriteSlice> slices =
            Rendering::EntitySpriteSlicer{}.slice(
                *visual,
                frame.sourceRect,
                actor.position);
        std::vector<PreparedEntityPart> preparedParts;
        preparedParts.reserve(slices.size());
        for (const Rendering::SpriteSlice& slice : slices)
        {
            const Presentation::VisualTransform visualTransform =
                slice.visualTransformPolicy ==
                        Rendering::SpriteVisualTransformPolicy::
                            InheritEntityTransform
                    ? actor.visualTransform
                    : Presentation::VisualTransform{};
            const int sliceLevel = baseLevel + slice.levelDelta;
            preparedParts.push_back(
                {
                    sliceLevel,
                    slice.sortY,
                    visual->stableOrder * 2 +
                        slice.stableOrderOffset,
                    makeEntityPart(
                        frame.tilesetUid,
                        slice.sourceRect,
                        slice.position,
                        slice.scale,
                        frame.flipHorizontally,
                        color,
                        actor.position,
                        visualTransform),
                });
        }

        bool hasEntityBounds = false;
        const sf::FloatRect entityBounds =
            entityPartsBounds(preparedParts, hasEntityBounds);
        const Rendering::RenderRampGeometry* promotionRamp =
            findPromotionRamp(
                scene,
                actor,
                activeRamp,
                baseLevel,
                entityBounds,
                hasEntityBounds);
        if (promotionRamp)
        {
            const float maskPivotY =
                promotionRamp->upperLevelPromotionMask.position.y +
                promotionRamp->upperLevelPromotionMask.size.y;
            const float promotedSortY =
                std::min(maskPivotY, actor.position.y);
            for (PreparedEntityPart& prepared : preparedParts)
            {
                // Preserve the partition's ordinary level and pivot order.
                // Stencil clipping removes only the pixels inside the mask.
                Rendering::PlannedEntityRenderItem outsideItem{
                    prepared.level,
                    prepared.sortY,
                    prepared.stableOrder,
                    {prepared.part},
                    visual->kind,
                };
                outsideItem.rampMask = promotionRamp;
                outsideItem.rampMaskMode =
                    Rendering::RampMaskMode::Outside;
                plan.entityItems.push_back(std::move(outsideItem));

                // Replay only this part's masked pixels on the destination
                // level. No other portion of the entity changes depth.
                Rendering::PlannedEntityRenderItem insideItem{
                    promotionRamp->lowerLevel + 1,
                    promotedSortY,
                    prepared.stableOrder,
                    {std::move(prepared.part)},
                    visual->kind,
                };
                insideItem.rampMask = promotionRamp;
                insideItem.rampMaskMode =
                    Rendering::RampMaskMode::Inside;
                insideItem.rampMaskLocalSort =
                    Rendering::RampMaskLocalSort{
                        promotionRamp->id,
                        actor.position.y,
                    };
                plan.entityItems.push_back(std::move(insideItem));
            }
            continue;
        }

        for (PreparedEntityPart& prepared : preparedParts)
        {
            Rendering::PlannedEntityRenderItem sliceItem{
                prepared.level,
                prepared.sortY,
                prepared.stableOrder,
                {std::move(prepared.part)},
                visual->kind,
            };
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
            visual->kind,
        };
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
