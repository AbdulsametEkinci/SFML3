#pragma once

#include "RenderQueue.hpp"

#include <map>
#include <optional>
#include <vector>

namespace Rendering
{
struct RampMaskLocalSort
{
    RampId rampId;
    float entityPivotY = 0.0f;
};

struct PlannedEntityRenderItem
{
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    std::vector<EntityPartCommand> parts;
    EntityKind entityKind = EntityKind::Unknown;
    const RenderRampGeometry* rampMask = nullptr;
    RampMaskMode rampMaskMode = RampMaskMode::None;
    std::optional<RampMaskLocalSort> rampMaskLocalSort;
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
