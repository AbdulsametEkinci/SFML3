#include "RenderQueue.hpp"

#include "EntityRenderPlanner.hpp"
#include "LevelRenderComposer.hpp"
#include "RampOcclusionComposer.hpp"

namespace Rendering
{
RenderQueue RenderQueueBuilder::build(
    const RenderScene& scene,
    const EntityRegistry& entities) const
{
    RenderPlan plan = EntityRenderPlanner{}.build(scene, entities);
    RampOcclusionComposer{}.apply(plan);
    return LevelRenderComposer{}.compose(scene, plan);
}
}
