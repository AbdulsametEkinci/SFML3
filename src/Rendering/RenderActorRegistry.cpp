#include "RenderActorRegistry.hpp"

namespace Rendering
{
void RenderActorRegistry::clear()
{
    m_actors.clear();
}

bool RenderActorRegistry::bind(
    BaseEntity& entity,
    const LdtkVisualScene& visualScene,
    const std::string& instanceId)
{
    const EntityVisual* visual = visualScene.findEntity(instanceId);
    if (!visual)
    {
        return false;
    }

    m_actors.push_back({&entity, visual, visual->stableOrder});
    return true;
}

const std::vector<RenderActor>& RenderActorRegistry::actors() const
{
    return m_actors;
}

std::size_t RenderActorRegistry::size() const
{
    return m_actors.size();
}
}
