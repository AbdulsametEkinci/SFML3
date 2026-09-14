#include "EntityRenderPlanner.hpp"

#include "AnimationSampling.hpp"
#include "DustEffectCatalog.hpp"
#include "EntityAnimationCatalog.hpp"
#include "RampRenderBuilder.hpp"
#include "SpritePartition.hpp"
#include "../UI/EntityUiChild.hpp"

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
    const Presentation::VisualTransform& visualTransform,
    std::optional<Rendering::EntityPartCommand::VerticalReveal>
        verticalReveal)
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
        verticalReveal,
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

std::optional<float> resolveHostedRenderPivot(
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    const Presentation::RenderEntityState& actor)
{
    if (!actor.renderPivotHost)
    {
        return std::nullopt;
    }

    const auto host = std::find_if(
        snapshot.entities.begin(),
        snapshot.entities.end(),
        [&actor](const Presentation::RenderEntityState& candidate)
        {
            return candidate.id == *actor.renderPivotHost;
        });
    if (host == snapshot.entities.end())
    {
        return std::nullopt;
    }

    const Rendering::EntityVisual* hostVisual =
        scene.resolveEntityVisual(
            host->id,
            host->kind,
            host->resourceState);
    if (!hostVisual)
    {
        return std::nullopt;
    }

    const Rendering::SampledEntityFrame hostFrame =
        Rendering::EntityAnimationSampler{}.sample(
            *hostVisual,
            host->animation);
    const std::vector<Rendering::SpriteSlice> hostSlices =
        Rendering::EntitySpriteSlicer{}.slice(
            *hostVisual,
            hostFrame.sourceRect,
            host->position);

    const auto matchingSlice = std::find_if(
        hostSlices.begin(),
        hostSlices.end(),
        [&actor, &host](const Rendering::SpriteSlice& slice)
        {
            return host->level + slice.levelDelta == actor.level;
        });
    return matchingSlice != hostSlices.end()
               ? std::optional<float>{matchingSlice->sortY}
               : std::nullopt;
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
        std::optional<Rendering::EntityPartCommand::VerticalReveal>
            verticalReveal;
        if (actor.constructionProgress)
        {
            verticalReveal = Rendering::EntityPartCommand::VerticalReveal{
                frame.sourceRect.position.y +
                    visual->partitionRect.position.y,
                frame.sourceRect.position.y +
                    visual->partitionRect.position.y +
                    visual->partitionRect.size.y,
                *actor.constructionProgress,
                actor.constructionGhostOpacity,
            };
        }
        const Rendering::RenderRampGeometry* activeRamp =
            activeRenderRamp(scene, actor);
        const int baseLevel = activeRamp
                                  ? activeRamp->lowerLevel
                                  : actor.level;
        const std::optional<float> hostedRenderPivot =
            resolveHostedRenderPivot(scene, snapshot, actor);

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
                    hostedRenderPivot.value_or(slice.sortY),
                    visual->stableOrder * 2 +
                        slice.stableOrderOffset,
                    makeEntityPart(
                        scene.resolveFactionTileset(
                            frame.tilesetUid,
                            actor.factionColor),
                        slice.sourceRect,
                        slice.position,
                        slice.scale,
                        frame.flipHorizontally,
                        color,
                        actor.position,
                        visualTransform,
                        verticalReveal),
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

namespace
{
// Draws a single dust puff, always at full opacity, for the given visual /
// definition and the anchor position of that puff. sampleElapsed is the
// animation clock to sample from.
void appendDustPuff(
    const Rendering::RenderScene& scene,
    const Presentation::EffectParticleState& effect,
    const sf::Vector2f& anchorPosition,
    float sampleElapsed,
    const Rendering::EntityVisual& dust,
    const Rendering::DustEffectDefinition& definition,
    Rendering::RenderPlan& plan)
{
    if (dust.sourceRect.size.x <= 0 || dust.sourceRect.size.y <= 0)
    {
        return;
    }
    const Rendering::EntityVisual* source =
        scene.resolveEntityVisual(
            effect.sourceId,
            effect.sourceKind);

    const float frameSizeX =
        static_cast<float>(definition.frameSize.x);
    const float frameSizeY =
        static_cast<float>(definition.frameSize.y);
    // Authored on-screen footprint (96x96), not scaled to the source unit.
    // Centered on the unit's visual body so it appears over it.
    const sf::Vector2f dustDisplaySize = definition.displaySize;
    const sf::Vector2f sourceDisplaySize =
        (source && source->displaySize.x > 0.0f &&
         source->displaySize.y > 0.0f)
            ? source->displaySize
            : sf::Vector2f{frameSizeX, frameSizeY};
    const sf::Vector2f sourcePivot =
        source ? source->pivot : definition.anchorPivot;
    const float unitCenterX =
        anchorPosition.x +
        sourceDisplaySize.x * (0.5f - sourcePivot.x);
    const float unitCenterY =
        anchorPosition.y +
        sourceDisplaySize.y * (0.5f - sourcePivot.y);
    const sf::Vector2f topLeft{
        unitCenterX - dustDisplaySize.x * 0.5f,
        unitCenterY - dustDisplaySize.y * 0.5f,
    };
    const sf::Vector2f scale{
        dustDisplaySize.x / frameSizeX,
        dustDisplaySize.y / frameSizeY,
    };

    const sf::IntRect frame = Rendering::animationSourceRect(
        dust.sourceRect,
        dust.animation.idle,
        sampleElapsed);

    Rendering::EntityPartCommand part;
    part.tilesetUid = dust.tilesetUid;
    part.sourceRect = frame;
    part.position = topLeft;
    part.scale = scale;
    part.color = sf::Color::White;
    part.rotationPivot = topLeft;

    Rendering::PlannedEntityRenderItem item{
        effect.level,
        effect.position.y,
        dust.stableOrder,
        {std::move(part)},
        effect.sourceKind,
    };
    plan.entityItems.push_back(std::move(item));
}
}

void appendEffectItems(
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    Rendering::RenderPlan& plan)
{
    const Rendering::EntityVisual* mainDust = scene.findDustVisual();
    const Rendering::EntityVisual* overlayDust =
        scene.findDustOverlayVisual();
    const Rendering::DustEffectDefinition* mainDefinition =
        scene.dustDefinitions.empty()
            ? nullptr
            : &scene.dustDefinitions.front();
    const Rendering::DustEffectDefinition* overlayDefinition =
        scene.dustDefinitions.size() < 2
            ? nullptr
            : &scene.dustDefinitions[1];

    for (const Presentation::EffectParticleState& effect :
         snapshot.effects)
    {
        // The defeated entity was removed from the world, but its immutable
        // render visual is still in the scene and provides the footprint and
        // pivot for both the dying ghost and the dust anchors.
        const Rendering::EntityVisual* source =
            scene.resolveEntityVisual(
                effect.sourceId,
                effect.sourceKind);

        if (effect.type == Presentation::EffectType::DyingUnit)
        {
            if (!source || source->sourceRect.size.x <= 0 ||
                source->sourceRect.size.y <= 0 ||
                source->displaySize.x <= 0.0f ||
                source->displaySize.y <= 0.0f)
            {
                continue;
            }

            if (scene.dyingUnitFadeTime <= 0.0f ||
                effect.elapsed >= scene.dyingUnitFadeTime)
            {
                // Fully transparent for the last 0.4 s of the timeline.
                continue;
            }

            const float normalize = std::clamp(
                effect.elapsed / scene.dyingUnitFadeTime,
                0.0f,
                1.0f);
            const auto alpha = static_cast<std::uint8_t>(std::lround(
                255.0f * (1.0f - normalize)));
            if (alpha == 0)
            {
                continue;
            }

            const sf::Vector2f scale{
                source->displaySize.x /
                    static_cast<float>(source->sourceRect.size.x),
                source->displaySize.y /
                    static_cast<float>(source->sourceRect.size.y),
            };
            // Anchored at the unit pivot exactly like the live entity.
            const sf::Vector2f topLeft{
                effect.position.x -
                    source->displaySize.x * source->pivot.x,
                effect.position.y -
                    source->displaySize.y * source->pivot.y,
            };

            Rendering::EntityPartCommand part;
            part.tilesetUid = scene.resolveFactionTileset(
                source->tilesetUid,
                effect.factionColor);
            part.sourceRect = source->sourceRect;
            part.position = topLeft;
            part.scale = scale;
            part.color = sf::Color{255, 255, 255, alpha};
            part.rotationPivot = topLeft;

            Rendering::PlannedEntityRenderItem item{
                effect.level,
                effect.position.y,
                source->stableOrder,
                {std::move(part)},
                effect.sourceKind,
            };
            plan.entityItems.push_back(std::move(item));
            continue;
        }

        if (effect.type == Presentation::EffectType::Dust02 &&
            mainDust && mainDefinition)
        {
            appendDustPuff(
                scene,
                effect,
                effect.position,
                effect.elapsed,
                *mainDust,
                *mainDefinition,
                plan);
            continue;
        }

        if (effect.type == Presentation::EffectType::Dust01 &&
            overlayDust && overlayDefinition)
        {
            // Both puffs start together. The overlay (8 frames) ends at 0.8 s;
            // only Dust02 (10 frames) continues to 1.0 s.
            const float overlayDuration =
                static_cast<float>(overlayDefinition->frameCount) *
                overlayDefinition->secondsPerFrame;
            if (effect.elapsed >= overlayDuration)
            {
                continue;
            }
            // Dust01 is an overlay only when a matching Dust02 (main puff)
            // is also present (unit kinds). A standalone Dust01 (Sheep) is a
            // centered puff, so no overlay offset is applied.
            const bool hasMainPuff = std::any_of(
                snapshot.effects.begin(),
                snapshot.effects.end(),
                [&effect](const Presentation::EffectParticleState& other)
                {
                    return other.type ==
                               Presentation::EffectType::Dust02 &&
                           other.sourceId == effect.sourceId;
                });
            const sf::Vector2f anchor =
                hasMainPuff
                    ? effect.position + scene.dustOverlayOffset
                    : effect.position;
            appendDustPuff(
                scene,
                effect,
                anchor,
                effect.elapsed,
                *overlayDust,
                *overlayDefinition,
                plan);
        }
    }
}
}

std::vector<sf::Vertex> buildTrailTriangles(
    const Presentation::TrailRibbonState& ribbon)
{
    if (ribbon.points.size() < 2)
    {
        return {};
    }

    std::vector<sf::Vector2f> normals(ribbon.points.size());
    for (std::size_t index = 0; index < ribbon.points.size(); ++index)
    {
        const sf::Vector2f tangent =
            index == 0
                ? ribbon.points[1].position - ribbon.points[0].position
                : index + 1 == ribbon.points.size()
                    ? ribbon.points[index].position -
                          ribbon.points[index - 1].position
                    : ribbon.points[index + 1].position -
                          ribbon.points[index - 1].position;
        const float length = std::sqrt(
            tangent.x * tangent.x + tangent.y * tangent.y);
        if (length > 0.0f)
        {
            normals[index] = {-tangent.y / length, tangent.x / length};
        }
    }

    std::vector<sf::Vertex> vertices;
    vertices.reserve((ribbon.points.size() - 1) * 6);
    for (std::size_t index = 0;
         index + 1 < ribbon.points.size();
         ++index)
    {
        const Presentation::TrailPointState& start = ribbon.points[index];
        const Presentation::TrailPointState& end = ribbon.points[index + 1];
        const sf::Vector2f startOffset =
            normals[index] * (start.width * 0.5f);
        const sf::Vector2f endOffset =
            normals[index + 1] * (end.width * 0.5f);
        const sf::Vertex startLeft{start.position + startOffset, start.color};
        const sf::Vertex startRight{start.position - startOffset, start.color};
        const sf::Vertex endLeft{end.position + endOffset, end.color};
        const sf::Vertex endRight{end.position - endOffset, end.color};

        vertices.push_back(startLeft);
        vertices.push_back(startRight);
        vertices.push_back(endLeft);
        vertices.push_back(endLeft);
        vertices.push_back(startRight);
        vertices.push_back(endRight);
    }
    return vertices;
}

void appendTrailItems(
    const Presentation::RenderSnapshot& snapshot,
    Rendering::RenderPlan& plan)
{
    for (const Presentation::TrailRibbonState& ribbon : snapshot.trails)
    {
        std::vector<sf::Vertex> triangles = buildTrailTriangles(ribbon);
        if (triangles.empty())
        {
            continue;
        }

        Rendering::PlannedEntityRenderItem item;
        item.level = ribbon.level;
        item.sortY = ribbon.sortY;
        item.solidTriangles = std::move(triangles);
        plan.entityItems.push_back(std::move(item));
    }
}

void appendArrowItems(
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    Rendering::RenderPlan& plan)
{
    if (!scene.arrowProjectile)
    {
        return;
    }
    const Rendering::ProjectileVisual& visual = *scene.arrowProjectile;
    for (const Presentation::RenderSnapshot::ArrowProjectileState& arrow :
         snapshot.arrows)
    {
        Rendering::EntityPartCommand part;
        part.tilesetUid = visual.tilesetUid;
        part.sourceRect = visual.sourceRect;
        // Occlude up to 24 source pixels over the short insertion phase. The
        // projectile system advances the shaft by the matching world-space
        // distance, keeping the visible ground-contact point stationary.
        const int embeddedPixels = static_cast<int>(std::lround(
            24.0f * std::clamp(arrow.embedProgress, 0.0f, 1.0f)));
        part.sourceRect.size.x =
            std::max(0, part.sourceRect.size.x - embeddedPixels);
        part.position = arrow.position;
        part.scale = {
            visual.displaySize.x /
                static_cast<float>(visual.sourceRect.size.x),
            visual.displaySize.y /
                static_cast<float>(visual.sourceRect.size.y),
        };
        part.rotationDegrees = arrow.rotationDegrees;
        part.color.a = static_cast<std::uint8_t>(std::lround(
            255.0f * std::clamp(arrow.opacity, 0.0f, 1.0f)));
        // Placement still uses the authored top-left release point, while
        // rotation follows velocity around the 64x64 Arrow canvas centre.
        // This prevents the shaft from swinging around a transparent corner.
        part.rotationPivot = arrow.position + visual.displaySize * 0.5f;

        plan.entityItems.push_back(
            {
                arrow.level,
                arrow.sortY,
                visual.stableOrder,
                {std::move(part)},
                EntityKind::Archer,
            });
    }
}

void appendUiChildItems(
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    Rendering::RenderPlan& plan)
{
    for (const Presentation::RenderEntityState& actor :
         snapshot.entities)
    {
        const Rendering::EntityVisual* visual =
            scene.resolveEntityVisual(
                actor.id,
                actor.kind,
                actor.resourceState);
        if (!visual || visual->uiChildren.empty())
        {
            continue;
        }

        UI::EntityUiChildContext ctx;
        ctx.position = actor.position;
        ctx.normalizedHealth = actor.normalizedHealth;
        ctx.isUnconstructedBuilding = actor.isUnconstructedBuilding;
        ctx.showPawnTools = actor.showPawnTools;
        ctx.showBuildingMenu = actor.showBuildingMenu;
        ctx.pawnJob = actor.animation.pawnJob;

        for (const auto& child : visual->uiChildren)
        {
            Rendering::PlannedUiChildItem item;
            item.level = actor.level;
            item.sortY = actor.position.y;
            item.stableOrder = visual->stableOrder * 2 + 1;
            item.child = child.get();
            item.context = ctx;
            plan.uiChildItems.push_back(std::move(item));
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
    appendEffectItems(scene, snapshot, result);
    appendTrailItems(snapshot, result);
    appendArrowItems(scene, snapshot, result);
    appendUiChildItems(scene, snapshot, result);
    return result;
}
}
