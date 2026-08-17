#include "EntityRenderPlanner.hpp"

#include "RampRenderBuilder.hpp"
#include "SpritePartition.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace
{
const RampGeometry* findActiveRamp(
    const Rendering::RenderScene& scene,
    const BaseEntity& entity,
    const std::vector<Rendering::RenderActor>& actors)
{
    if (!entity.getActiveRampId())
    {
        return nullptr;
    }

    const auto actor = std::find_if(
        actors.begin(),
        actors.end(),
        [&entity](const Rendering::RenderActor& candidate)
        {
            return candidate.entity &&
                   candidate.instanceId == *entity.getActiveRampId();
        });
    if (actor == actors.end())
    {
        return nullptr;
    }

    // Ramp geometry exists independently of optional OnRampP1 overlay tiles.
    return scene.findRamp(*entity.getActiveRampId());
}

void appendStandardEntityItems(
    const Rendering::RenderScene& scene,
    const std::vector<Rendering::RenderActor>& actors,
    Rendering::RenderPlan& plan)
{
    for (const Rendering::RenderActor& actor : actors)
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
            actor.entity->getPosition() - pivotPixels;

        const std::optional<std::string>& activeRampId =
            actor.entity->getActiveRampId();
        const RampGeometry* activeRamp =
            findActiveRamp(scene, *actor.entity, actors);
        if (activeRampId)
        {
            std::vector<Rendering::EntityPartCommand> onRampParts;
            onRampParts.push_back(
                {
                    visual->tilesetUid,
                    visual->sourceRect,
                    topLeft,
                    scale,
                });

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
                    actor.entity->getCurrentLevel(),
                    actor.entity->getPosition().y,
                    visual->stableOrder * 2,
                    std::move(onRampParts),
                    actor.entity,
                    activeRamp,
                });
            continue;
        }

        const std::vector<Rendering::SpriteSlice> slices =
            Rendering::EntitySpriteSlicer{}.slice(
                *visual,
                actor.entity->getPosition());
        for (const Rendering::SpriteSlice& slice : slices)
        {
            plan.entityItems.push_back(
                {
                    actor.entity->getCurrentLevel() + slice.levelDelta,
                    slice.sortY,
                    visual->stableOrder * 2 +
                        slice.stableOrderOffset,
                    {
                        {
                            visual->tilesetUid,
                            slice.sourceRect,
                            slice.position,
                            slice.scale,
                        },
                    },
                    actor.entity,
                    nullptr,
                });
        }
    }
}

void appendRampItems(
    const Rendering::RenderScene& scene,
    const std::vector<Rendering::RenderActor>& actors,
    Rendering::RenderPlan& plan)
{
    for (const Rendering::RenderActor& actor : actors)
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
            actor.entity,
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
    const std::vector<RenderActor>& actors) const
{
    RenderPlan result;
    result.entityItems.reserve(actors.size() * 2);
    appendStandardEntityItems(scene, actors, result);
    appendRampItems(scene, actors, result);
    return result;
}
}
