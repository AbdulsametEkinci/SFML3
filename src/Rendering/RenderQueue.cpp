#include "RenderQueue.hpp"

#include "RampRenderBuilder.hpp"
#include "../Map/LdtkEntitySemantics.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace
{
constexpr int entityBasePartHeight = 80;
constexpr int castleBasePartHeight = 128;
constexpr int tree7BasePartHeight = 88;
constexpr int tree7TopPartHeight = 80;

int basePartHeightFor(const Rendering::EntityVisual& visual)
{
    if (visual.identifier == "Castle")
    {
        return castleBasePartHeight;
    }
    if (visual.identifier == "Tree7")
    {
        return tree7BasePartHeight;
    }
    return entityBasePartHeight;
}

struct EntityRenderItem
{
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    std::vector<Rendering::EntityPartCommand> parts;
    const BaseEntity* owner = nullptr;
    const RampGeometry* activeRamp = nullptr;
    const RampGeometry* rampMask = nullptr;
    Rendering::RampMaskMode rampMaskMode =
        Rendering::RampMaskMode::None;
    bool rampMaskEligible = true;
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
    const RampGeometry* activeRamp = nullptr;
    const RampGeometry* rampMask = nullptr;
    Rendering::RampMaskMode rampMaskMode =
        Rendering::RampMaskMode::None;
};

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
        [&entity](const Rendering::RenderActor& actor)
        {
            return actor.entity &&
                   actor.instanceId == *entity.getActiveRampId();
        });
    if (actor == actors.end())
    {
        return nullptr;
    }

    // Ramp geometry exists independently of optional OnRampP1 overlay tiles.
    return scene.findRamp(*entity.getActiveRampId());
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
                   item.owner && item.activeRamp;
        });
    if (activeFound == boundary.end())
    {
        return;
    }

    const BaseEntity* activeOwner = activeFound->owner;
    const float rampBoundaryY =
        activeFound->activeRamp->renderPivot.y;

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
            item.owner->getPosition().y > rampBoundaryY)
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

sf::FloatRect maskBounds(const RampGeometry& ramp)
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
    return {topLeft, bottomRight - topLeft};
}

std::vector<Rendering::EntityPartCommand> partsInsideMaskBounds(
    const EntityRenderItem& item,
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

void appendRampMaskedReplays(std::vector<EntityRenderItem>& items)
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

    std::vector<EntityRenderItem> replays;
    for (const std::size_t riderIndex : riderIndices)
    {
        const EntityRenderItem& rider = items[riderIndex];
        const RampGeometry& ramp = *rider.activeRamp;
        for (std::size_t index = 0; index < originalCount; ++index)
        {
            EntityRenderItem& basePart = items[index];
            if (!basePart.owner || basePart.owner == rider.owner ||
                !basePart.rampMaskEligible ||
                basePart.rampMask ||
                basePart.owner->getCurrentLevel() != ramp.lowerLevel ||
                basePart.level != ramp.lowerLevel ||
                basePart.owner->getPosition().y <= ramp.renderPivot.y || basePart.owner->getPosition().y <= rider.owner->getPosition().y )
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
                EntityRenderItem& entityPart = items[partIndex];
                if (entityPart.owner != basePart.owner ||
                    !entityPart.rampMaskEligible ||
                    entityPart.rampMask)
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
            EntityRenderItem replay = basePart;
            replay.level = ramp.lowerLevel + 1;
            replay.sortY = basePart.owner->getPosition().y;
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
        if (LdtkEntitySemantics::isRamp(visual->identifier))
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
            outItems.push_back(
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

        const int p1Height =
            std::min(
                basePartHeightFor(*visual),
                visual->sourceRect.size.y);
        const int upperHeight = visual->sourceRect.size.y - p1Height;
        const int p3Height =
            visual->identifier == "Tree7"
                ? std::min(tree7TopPartHeight, upperHeight)
                : 0;
        const int p2Height = upperHeight - p3Height;

        if (p1Height > 0)
        {
            std::vector<Rendering::EntityPartCommand> p1Parts;
            p1Parts.push_back(
                {
                    visual->tilesetUid,
                    {
                        {
                            visual->sourceRect.position.x,
                            visual->sourceRect.position.y +
                                p3Height + p2Height,
                        },
                        {visual->sourceRect.size.x, p1Height},
                    },
                    {
                        topLeft.x,
                        topLeft.y +
                            static_cast<float>(p3Height + p2Height) *
                                scale.y,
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
                    nullptr,
                });
        }

        if (p2Height > 0)
        {
            outItems.push_back(
                {
                    actor.entity->getCurrentLevel() + 1,
                    topLeft.y +
                        static_cast<float>(p3Height + p2Height) *
                            scale.y,
                    visual->stableOrder * 2 + 1,
                    {
                        {
                            visual->tilesetUid,
                            {
                                {
                                    visual->sourceRect.position.x,
                                    visual->sourceRect.position.y +
                                        p3Height,
                                },
                                {visual->sourceRect.size.x, p2Height},
                            },
                            {
                                topLeft.x,
                                topLeft.y +
                                    static_cast<float>(p3Height) *
                                        scale.y,
                            },
                            scale,
                        },
                    },
                    actor.entity,
                    nullptr,
                });
        }

        if (p3Height > 0)
        {
            outItems.push_back(
                {
                    actor.entity->getCurrentLevel() + 2,
                    topLeft.y +
                        static_cast<float>(p3Height) * scale.y,
                    visual->stableOrder * 2 + 1,
                    {
                        {
                            visual->tilesetUid,
                            {
                                visual->sourceRect.position,
                                {visual->sourceRect.size.x, p3Height},
                            },
                            topLeft,
                            scale,
                        },
                    },
                    actor.entity,
                    nullptr,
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
        if (!visual ||
            !LdtkEntitySemantics::isRamp(visual->identifier))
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

        EntityRenderItem rampItem{
            ramp->baseLevel,
            ramp->sortY,
            ramp->stableOrder,
            ramp->bodyParts,
            actor.entity,
            nullptr,
        };
        rampItem.rampMaskEligible = false;
        outItems.push_back(std::move(rampItem));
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
    appendRampMaskedReplays(items);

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
                    item.rampMask,
                    item.rampMaskMode,
                });
        }
    }
    return result;
}
}
