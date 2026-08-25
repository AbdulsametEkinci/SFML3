#include "RenderScene.hpp"

#include <algorithm>

namespace Rendering
{
const EntityVisual* RenderScene::findEntity(EntityId entityId) const
{
    const auto found = std::find_if(
        entities.begin(),
        entities.end(),
        [entityId](const EntityVisual& visual)
        {
            return visual.entityId == entityId;
        });
    return found != entities.end() ? &*found : nullptr;
}

const EntityVisual* RenderScene::resolveEntityVisual(
    EntityId entityId,
    EntityKind fallbackKind,
    std::optional<ResourceSourceState> resourceState) const
{
    if (resourceState == ResourceSourceState::Depleted)
    {
        const auto depleted = std::find_if(
            resourceVisuals.begin(),
            resourceVisuals.end(),
            [fallbackKind](const ResourceEntityVisual& candidate)
            {
                return candidate.kind == fallbackKind &&
                       candidate.state ==
                           ResourceSourceState::Depleted;
            });
        if (depleted != resourceVisuals.end())
        {
            return &depleted->visual;
        }
    }

    if (const EntityVisual* exact = findEntity(entityId))
    {
        return exact;
    }

    const auto prototype = std::find_if(
        entityPrototypes.begin(),
        entityPrototypes.end(),
        [fallbackKind](const EntityVisual& visual)
        {
            return visual.kind == fallbackKind;
        });
    return prototype != entityPrototypes.end() ? &*prototype : nullptr;
}

const RenderRampGeometry* RenderScene::findRamp(RampId rampId) const
{
    const auto found = std::find_if(
        ramps.begin(),
        ramps.end(),
        [rampId](const RenderRampGeometry& ramp)
        {
            return ramp.id == rampId;
        });
    return found != ramps.end() ? &*found : nullptr;
}

const OnRampTileGroup* RenderScene::findOnRampTiles(RampId rampId) const
{
    const auto found = std::find_if(
        onRampTileGroups.begin(),
        onRampTileGroups.end(),
        [rampId](const OnRampTileGroup& group)
        {
            return group.rampId == rampId;
        });
    return found != onRampTileGroups.end() ? &*found : nullptr;
}
}
