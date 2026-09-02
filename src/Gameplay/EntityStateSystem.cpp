#include "EntityStateSystem.hpp"

namespace Gameplay
{
void EntityStateSystem::update(
    EntityRegistry& entities,
    ComponentRegistry& components,
    float dt) const
{
    for (const EntityId& id : entities.ids())
    {
        Animation::Playback* animation = components.getAnimation(id);
        if (!animation)
        {
            continue;
        }
        const sf::Vector2f velocity =
            components.getMotion(id)
                ? components.getMotion(id)->velocity
                : sf::Vector2f{};
        animation->update(dt, velocity);
        if (ActionComponent* action = components.getAction(id))
        {
            action->update(dt);
        }
    }
}
}
