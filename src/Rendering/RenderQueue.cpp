#include "RenderQueue.hpp"

#include "EntityRenderPlanner.hpp"
#include "LevelRenderComposer.hpp"

namespace Rendering
{
RenderQueue RenderQueueBuilder::build(
    const RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot) const
{
    RenderPlan plan = EntityRenderPlanner{}.build(scene, snapshot);
    return LevelRenderComposer{}.compose(scene, plan);
}
}
