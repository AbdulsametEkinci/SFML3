#include "RenderQueue.hpp"

#include "RampRenderBuilder.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace
{
constexpr int entityBasePartHeight = 80;
constexpr int castleBasePartHeight = 128;

int basePartHeightFor(const Rendering::EntityVisual& visual)
{
    return visual.identifier == "Castle"
               ? castleBasePartHeight
               : entityBasePartHeight;
}

enum class EntityPartKind
{
    Base,
    Upper,
    Composite
};

struct EntityRenderItem
{
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    std::vector<Rendering::EntityPartCommand> parts;
    const BaseEntity* owner = nullptr;
    int ownerLevel = 0;
    EntityPartKind partKind = EntityPartKind::Composite;
    std::optional<float> activeRampPivotY;
};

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
    const BaseEntity* owner = nullptr;
    int ownerLevel = 0;
    EntityPartKind partKind = EntityPartKind::Composite;
    std::optional<float> activeRampPivotY;
};

std::optional<float> findActiveRampPivotY(
    const BaseEntity& entity,
    const std::vector<Rendering::RenderActor>& actors)
{
    if (!entity.getActiveRampId())
    {
        return std::nullopt;
    }

    const auto ramp = std::find_if(
        actors.begin(),
        actors.end(),
        [&entity](const Rendering::RenderActor& actor)
        {
            return actor.entity &&
                   actor.instanceId == *entity.getActiveRampId();
        });
    return ramp != actors.end()
               ? std::optional<float>{ramp->entity->getPosition().y}
               : std::nullopt;
}

bool normalEntityLess(
    const BoundaryItem& lhs,
    const BoundaryItem& rhs)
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
                   item.owner && item.activeRampPivotY &&
                   item.partKind != EntityPartKind::Composite;
        });
    if (activeFound == boundary.end())
    {
        return;
    }

    const BaseEntity* activeOwner = activeFound->owner;
    const int activeLevel = activeFound->ownerLevel;
    const EntityPartKind activePartKind = activeFound->partKind;
    const float rampPivotY = *activeFound->activeRampPivotY;

    std::vector<std::size_t> participantSlots;
    std::vector<BoundaryItem> normalSide;
    std::vector<BoundaryItem> belowRampPivot;
    for (std::size_t index = 0; index < boundary.size(); ++index)
    {
        const BoundaryItem& item = boundary[index];
        if (item.kind != BoundaryItem::Kind::Entity || !item.owner ||
            item.ownerLevel != activeLevel ||
            item.partKind != activePartKind)
        {
            continue;
        }

        participantSlots.push_back(index);
        if (item.owner != activeOwner &&
            item.owner->getPosition().y > rampPivotY)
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

void appendStandardEntityParts(
    const Rendering::RenderScene& scene,
    const std::vector<Rendering::RenderActor>& actors,
    std::vector<EntityRenderItem>& outItems,
    std::vector<std::string>& unresolvedActors)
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
            unresolvedActors.push_back(actor.instanceId);
            continue;
        }
        if (visual->identifier == "Ramp")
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
        const std::optional<float> rampPivotY =
            findActiveRampPivotY(*actor.entity, actors);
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
            outItems.push_back(
                {
                    actor.entity->getCurrentLevel(),
                    actor.entity->getPosition().y,
                    visual->stableOrder * 2,
                    std::move(onRampParts),
                    actor.entity,
                    actor.entity->getCurrentLevel(),
                    EntityPartKind::Base,
                    rampPivotY,
                });
            continue;
        }

        const int p1Height =
            std::min(
                basePartHeightFor(*visual),
                visual->sourceRect.size.y);
        const int p2Height = visual->sourceRect.size.y - p1Height;

        if (p1Height > 0)
        {
            std::vector<Rendering::EntityPartCommand> p1Parts;
            p1Parts.push_back(
                {
                    visual->tilesetUid,
                    {
                        {
                            visual->sourceRect.position.x,
                            visual->sourceRect.position.y + p2Height,
                        },
                        {visual->sourceRect.size.x, p1Height},
                    },
                    {
                        topLeft.x,
                        topLeft.y +
                            static_cast<float>(p2Height) * scale.y,
                    },
                    scale,
                });

            outItems.push_back(
                {
                    actor.entity->getCurrentLevel(),
                    actor.entity->getPosition().y,
                    visual->stableOrder * 2,
                    std::move(p1Parts),
                    actor.entity,
                    actor.entity->getCurrentLevel(),
                    EntityPartKind::Base,
                    std::nullopt,
                });
        }

        if (p2Height > 0)
        {
            outItems.push_back(
                {
                    actor.entity->getCurrentLevel() + 1,
                    topLeft.y + static_cast<float>(p2Height) * scale.y,
                    visual->stableOrder * 2 + 1,
                    {
                        {
                            visual->tilesetUid,
                            {
                                visual->sourceRect.position,
                                {visual->sourceRect.size.x, p2Height},
                            },
                            topLeft,
                            scale,
                        },
                    },
                    actor.entity,
                    actor.entity->getCurrentLevel(),
                    EntityPartKind::Upper,
                    std::nullopt,
                });
        }
    }
}

void appendRamps(
    const Rendering::RenderScene& scene,
    const std::vector<Rendering::RenderActor>& actors,
    std::vector<EntityRenderItem>& outItems,
    std::map<
        const Rendering::TerrainTileVisual*,
        std::vector<Rendering::EntityPartCommand>>& wallAttachments,
    std::vector<std::string>& unresolvedActors)
{
    for (const Rendering::RenderActor& actor : actors)
    {
        if (!actor.entity)
        {
            continue;
        }

        const Rendering::EntityVisual* visual =
            scene.findEntity(actor.instanceId);
        if (!visual || visual->identifier != "Ramp")
        {
            continue;
        }

        const std::optional<Rendering::RampRenderDescription> ramp =
            Rendering::RampRenderBuilder{}.build(scene, actor, *visual);
        if (!ramp)
        {
            unresolvedActors.push_back(actor.instanceId);
            continue;
        }

        outItems.push_back(
            {
                ramp->baseLevel,
                ramp->sortY,
                ramp->stableOrder,
                ramp->bodyParts,
                actor.entity,
                actor.entity->getCurrentLevel(),
                EntityPartKind::Composite,
                std::nullopt,
            });
        if (ramp->upperWall && ramp->upperWallPart)
        {
            wallAttachments[ramp->upperWall].push_back(
                *ramp->upperWallPart);
        }
    }
}
}

namespace Rendering
{
RenderQueue RenderQueueBuilder::build(
    const RenderScene& scene,
    const std::vector<RenderActor>& actors) const
{
    RenderQueue result;
    std::vector<EntityRenderItem> items;
    items.reserve(actors.size() * 2);
    appendStandardEntityParts(
        scene,
        actors,
        items,
        result.unresolvedActors);

    std::map<
        const TerrainTileVisual*,
        std::vector<EntityPartCommand>>
        wallAttachments;
    appendRamps(
        scene,
        actors,
        items,
        wallAttachments,
        result.unresolvedActors);

    int maximumLevel = 0;
    for (const TerrainTileVisual& tile : scene.tiles)
    {
        maximumLevel = std::max(maximumLevel, tile.level);
    }
    for (const EntityRenderItem& item : items)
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
        for (const EntityRenderItem& item : items)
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
                    item.ownerLevel,
                    item.partKind,
                    item.activeRampPivotY,
                });
        }

        for (const TerrainTileVisual& tile : scene.tiles)
        {
            if (!tile.wall || tile.level != level + 1)
            {
                continue;
            }

            const auto attachments = wallAttachments.find(&tile);
            boundary.push_back(
                {
                    BoundaryItem::Kind::Wall,
                    tile.position.y +
                        static_cast<float>(tile.sourceRect.size.y),
                    tile.stableOrder,
                    &tile,
                    attachments != wallAttachments.end()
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
                    return lhs.kind == BoundaryItem::Kind::Entity;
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
                });
        }
    }
    return result;
}
}
