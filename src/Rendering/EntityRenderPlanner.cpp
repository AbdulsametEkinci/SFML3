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
    sf::Color color)
{
    if (flipHorizontally)
    {
        position.x +=
            static_cast<float>(sourceRect.size.x) * scale.x;
        scale.x = -scale.x;
    }
    return {tilesetUid, sourceRect, position, scale, color};
}

sf::Color entityColor(const BaseEntity& entity)
{
    const std::optional<BuildingComponent>& building =
        entity.building();
    if (!building || building->isConstructed())
    {
        return sf::Color::White;
    }

    const auto alpha = static_cast<std::uint8_t>(std::lround(
        building->previewOpacity() * 255.0f));
    return sf::Color{255, 255, 255, alpha};
}

const RampGeometry* findActiveRamp(
    const Rendering::RenderScene& scene,
    const BaseEntity& entity,
    const EntityRegistry& entities)
{
    if (!entity.rampTraversal().activeRampId)
    {
        return nullptr;
    }

    const auto& records = entities.records();
    const auto actor = std::find_if(
        records.begin(),
        records.end(),
        [&entity](const EntityRegistry::Record& candidate)
        {
            return candidate.entity &&
                   candidate.instanceId ==
                       *entity.rampTraversal().activeRampId;
        });
    if (actor == records.end())
    {
        return nullptr;
    }

    // Ramp geometry exists independently of optional OnRampP1 overlay tiles.
    return scene.findRamp(*entity.rampTraversal().activeRampId);
}

void appendStandardEntityItems(
    const Rendering::RenderScene& scene,
    const EntityRegistry& entities,
    Rendering::RenderPlan& plan)
{
    for (const EntityRegistry::Record& actor : entities.records())
    {
        if (!actor.entity)
        {
            continue;
        }

        const Rendering::EntityVisual* visual =
            scene.findEntity(actor.instanceId);
        if (!visual || visual->sourceRect.size.x <= 0 ||
            visual->sourceRect.size.y <= 0 ||
            visual->displaySize.x <= 0.0f ||
            visual->displaySize.y <= 0.0f)
        {
            plan.unresolvedActors.push_back(actor.instanceId);
            continue;
        }
        if (isRampKind(visual->kind))
        {
            continue;
        }

        const Rendering::SampledEntityFrame frame =
            Rendering::EntityAnimationSampler{}.sample(
                *visual,
                actor.entity->animation(),
                actor.entity->facing(),
                actor.entity->action());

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
            actor.entity->transform().position - pivotPixels;
        const sf::Color color = entityColor(*actor.entity);

        const std::optional<std::string>& activeRampId =
            actor.entity->rampTraversal().activeRampId;
        const RampGeometry* activeRamp =
            findActiveRamp(scene, *actor.entity, entities);
        if (activeRampId)
        {
            std::vector<Rendering::EntityPartCommand> onRampParts;
            onRampParts.push_back(
                makeEntityPart(
                    frame.tilesetUid,
                    frame.sourceRect,
                    topLeft,
                    scale,
                    frame.flipHorizontally,
                    color));

            const Rendering::OnRampTileGroup* overlay =
                scene.findOnRampTiles(*activeRampId);
            if (overlay)
            {
                for (const Rendering::TerrainTileVisual& tile :
                     overlay->tiles)
                {
                    onRampParts.push_back(
                        {
                            tile.tilesetUid,
                            tile.sourceRect,
                            tile.position,
                            {1.0f, 1.0f},
                        });
                }
            }

            // A Ramp rider is one atomic P1 item. Its entire sprite uses the
            // gameplay level and pivot offset of P1, and OnRampP1 is drawn
            // immediately above it without another item entering between.
            plan.entityItems.push_back(
                {
                    actor.entity->level().current,
                    actor.entity->transform().position.y,
                    visual->stableOrder * 2,
                    std::move(onRampParts),
                    actor.entity.get(),
                    visual->kind,
                    activeRamp,
                });
            continue;
        }

        const std::vector<Rendering::SpriteSlice> slices =
            Rendering::EntitySpriteSlicer{}.slice(
                *visual,
                frame.sourceRect,
                actor.entity->transform().position);
        for (const Rendering::SpriteSlice& slice : slices)
        {
            plan.entityItems.push_back(
                {
                    actor.entity->level().current + slice.levelDelta,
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
                            color),
                    },
                    actor.entity.get(),
                    visual->kind,
                    nullptr,
                });
        }
    }
}

void appendRampItems(
    const Rendering::RenderScene& scene,
    const EntityRegistry& entities,
    Rendering::RenderPlan& plan)
{
    for (const EntityRegistry::Record& actor : entities.records())
    {
        if (!actor.entity)
        {
            continue;
        }

        const Rendering::EntityVisual* visual =
            scene.findEntity(actor.instanceId);
        if (!visual || !isRampKind(visual->kind))
        {
            continue;
        }

        const std::optional<Rendering::RampRenderDescription> ramp =
            Rendering::RampRenderBuilder{}.build(scene, actor, *visual);
        if (!ramp)
        {
            plan.unresolvedActors.push_back(actor.instanceId);
            continue;
        }

        Rendering::PlannedEntityRenderItem rampItem{
            ramp->baseLevel,
            ramp->sortY,
            ramp->stableOrder,
            ramp->bodyParts,
            actor.entity.get(),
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
    const EntityRegistry& entities) const
{
    RenderPlan result;
    result.entityItems.reserve(entities.records().size() * 2);
    appendStandardEntityItems(scene, entities, result);
    appendRampItems(scene, entities, result);
    return result;
}
}
