#include "RenderQueue.hpp"

#include "EntityRenderPlanner.hpp"
#include "LevelRenderComposer.hpp"
#include "RampOcclusionComposer.hpp"

namespace Rendering
{
RenderQueue RenderQueueBuilder::build(
    const RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot) const
{
    RenderPlan plan = EntityRenderPlanner{}.build(scene, snapshot);
    RampOcclusionComposer{}.apply(plan);
    return LevelRenderComposer{}.compose(scene, plan);
}
}
