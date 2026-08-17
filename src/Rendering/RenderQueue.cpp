#include "RenderQueue.hpp"

#include "EntityRenderPlanner.hpp"
#include "LevelRenderComposer.hpp"
#include "RampOcclusionComposer.hpp"

namespace Rendering
{
RenderQueue RenderQueueBuilder::build(
    const RenderScene& scene,
    const std::vector<RenderActor>& actors) const
{
    RenderPlan plan = EntityRenderPlanner{}.build(scene, actors);
    RampOcclusionComposer{}.apply(plan);
    return LevelRenderComposer{}.compose(scene, plan);
}
}
