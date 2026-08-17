#pragma once

#include "RenderQueue.hpp"

#include <map>
#include <string>
#include <vector>

namespace Rendering
{
struct PlannedEntityRenderItem
{
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    std::vector<EntityPartCommand> parts;
    const BaseEntity* owner = nullptr;
    EntityKind entityKind = EntityKind::Unknown;
    const RampGeometry* activeRamp = nullptr;
    const RampGeometry* rampMask = nullptr;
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
    std::vector<std::string> unresolvedActors;
};
}
