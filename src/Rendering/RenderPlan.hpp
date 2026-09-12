#pragma once

#include "RenderQueue.hpp"

#include <map>
#include <memory>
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
    std::vector<sf::Vertex> solidTriangles;
};

// A UI child drawn immediately after its parent entity's sprite parts,
// in the same depth layer. The child pointer is non-owning; ownership
// stays with EntityVisual::uiChildren.
struct PlannedUiChildItem
{
    int level = 0;
    float sortY = 0.0f;
    std::size_t stableOrder = 0;
    const UI::EntityUiChild* child = nullptr;
    UI::EntityUiChildContext context;
};

using WallAttachmentMap = std::map<
    const TerrainTileVisual*,
    std::vector<EntityPartCommand>>;

struct RenderPlan
{
    std::vector<PlannedEntityRenderItem> entityItems;
    std::vector<PlannedUiChildItem> uiChildItems;
    WallAttachmentMap wallAttachments;
    std::vector<EntityId> unresolvedActors;
};
}
