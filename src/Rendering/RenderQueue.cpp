#include "RenderQueue.hpp"

#include "EntityRenderPlanner.hpp"
#include "LevelRenderComposer.hpp"
#include "RampRenderPlanner.hpp"

namespace Rendering
{
RenderQueue RenderQueueBuilder::build(
    const RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot) const
{
    RenderPlan plan = EntityRenderPlanner{}.build(scene, snapshot);
    RampRenderPlanner{}.apply(scene, plan);
    return LevelRenderComposer{}.compose(scene, plan);
}
}
