#pragma once

#include "RenderQueue.hpp"

#include <map>
#include <vector>

namespace Rendering
{
struct PlannedEntityRenderItem
{
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    std::vector<EntityPartCommand> parts;
    EntityId owner;
    sf::Vector2f ownerPosition;
    int ownerLevel = 0;
    EntityKind entityKind = EntityKind::Unknown;
    const RenderRampGeometry* activeRamp = nullptr;
    const RenderRampGeometry* rampMask = nullptr;
    RampMaskMode rampMaskMode = RampMaskMode::None;
    bool rampMaskEligible = true;
};

using WallAttachmentMap = std::map<
    const TerrainTileVisual*,
    std::vector<EntityPartCommand>>;

struct RenderPlan
{
    std::vector<PlannedEntityRenderItem> entityItems;
    WallAttachmentMap wallAttachments;
    std::vector<EntityId> unresolvedActors;
};
}
