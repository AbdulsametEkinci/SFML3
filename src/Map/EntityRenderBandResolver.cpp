#include "EntityRenderBandResolver.hpp"

namespace MapRender
{
std::size_t EntityRenderBandResolver::resolve(
    const RenderActor& actor,
    const std::vector<const OccluderGroup*>& orderedPackages) const
{
    std::size_t band = 0;

    for (std::size_t index = 0; index < orderedPackages.size(); ++index)
    {
        const OccluderGroup& package = *orderedPackages[index];
        const bool isSupportingTerrain = package.sourceLevel <= actor.level;
        const bool passesNextLevelOffset =
            package.sourceLevel == actor.level + 1 && package.sortY <= actor.sortY;

        if (!isSupportingTerrain && !passesNextLevelOffset)
        {
            break;
        }

        band = index + 1;
    }

    return band;
}
}
