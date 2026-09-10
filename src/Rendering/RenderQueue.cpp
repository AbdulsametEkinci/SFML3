#include "RenderQueue.hpp"

#include "EntityRenderPlanner.hpp"
#include "LevelRenderComposer.hpp"

namespace Rendering
{
namespace
{
constexpr float renderCullMargin = 256.0f;

bool isNearView(
    sf::Vector2f position,
    const sf::FloatRect& visibleBounds)
{
    return position.x >= visibleBounds.position.x - renderCullMargin &&
           position.x <= visibleBounds.position.x +
                             visibleBounds.size.x + renderCullMargin &&
           position.y >= visibleBounds.position.y - renderCullMargin &&
           position.y <= visibleBounds.position.y +
                             visibleBounds.size.y + renderCullMargin;
}
}

RenderQueue RenderQueueBuilder::build(
    const RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    const sf::FloatRect& visibleBounds) const
{
    Presentation::RenderSnapshot visibleSnapshot;
    visibleSnapshot.entities.reserve(snapshot.entities.size());
    for (const Presentation::RenderEntityState& entity : snapshot.entities)
    {
        if (isNearView(entity.position, visibleBounds))
        {
            visibleSnapshot.entities.push_back(entity);
        }
    }
    visibleSnapshot.effects.reserve(snapshot.effects.size());
    for (const Presentation::EffectParticleState& effect : snapshot.effects)
    {
        if (isNearView(effect.position, visibleBounds))
        {
            visibleSnapshot.effects.push_back(effect);
        }
    }

    RenderPlan plan = EntityRenderPlanner{}.build(scene, visibleSnapshot);
    return LevelRenderComposer{}.compose(scene, plan, visibleBounds);
}
}
