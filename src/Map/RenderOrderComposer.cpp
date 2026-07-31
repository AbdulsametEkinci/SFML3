#include "RenderOrderComposer.hpp"

#include "EntityRenderBandResolver.hpp"

#include <algorithm>
#include <cstddef>

namespace
{
struct BandedActor
{
    const MapRender::RenderActor* actor = nullptr;
    std::size_t stableOrder = 0;
};

bool actorDrawsBefore(const BandedActor& lhs, const BandedActor& rhs)
{
    if (lhs.actor->sortY != rhs.actor->sortY)
    {
        return lhs.actor->sortY < rhs.actor->sortY;
    }
    if (lhs.actor->level != rhs.actor->level)
    {
        return lhs.actor->level < rhs.actor->level;
    }
    return lhs.stableOrder < rhs.stableOrder;
}
}

namespace MapRender
{
std::vector<DrawCommand> RenderOrderComposer::compose(
    const std::vector<const OccluderGroup*>& orderedPackages,
    const std::vector<RenderActor>& actors) const
{
    std::vector<std::vector<BandedActor>> actorBands(orderedPackages.size() + 1);
    const EntityRenderBandResolver bandResolver;

    for (std::size_t index = 0; index < actors.size(); ++index)
    {
        const RenderActor& actor = actors[index];
        if (!actor.entity)
        {
            continue;
        }

        const std::size_t band = bandResolver.resolve(actor, orderedPackages);
        actorBands[band].push_back({&actor, index});
    }

    for (std::vector<BandedActor>& band : actorBands)
    {
        std::stable_sort(band.begin(), band.end(), actorDrawsBefore);
    }

    std::vector<DrawCommand> commands;
    commands.reserve(orderedPackages.size() + actors.size());

    for (std::size_t bandIndex = 0; bandIndex < actorBands.size(); ++bandIndex)
    {
        for (const BandedActor& actor : actorBands[bandIndex])
        {
            DrawCommand command;
            command.kind = DrawCommandKind::Entity;
            command.entity = actor.actor->entity;
            commands.push_back(command);
        }

        if (bandIndex < orderedPackages.size())
        {
            DrawCommand command;
            command.kind = DrawCommandKind::Occluder;
            command.occluder = orderedPackages[bandIndex];
            commands.push_back(command);
        }
    }

    return commands;
}
}
