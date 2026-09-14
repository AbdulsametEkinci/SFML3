#include "EntityStateSystem.hpp"

namespace Gameplay
{
void EntityStateSystem::update(
    EntityRegistry& entities,
    ComponentRegistry& components,
    float dt,
    GameplayEventBuffer& outEvents) const
{
    components.each<Animation::Playback, TransformComponent>(
        [&](
            EntityId id,
            Animation::Playback& animation,
            TransformComponent& transform)
        {
        const sf::Vector2f velocity =
            components.getMotion(id)
                ? components.getMotion(id)->velocity
                : sf::Vector2f{};
        animation.update(dt, velocity);
        if (ActionComponent* action = components.getAction(id))
        {
            action->update(dt);
        }

        // The walk-animation clock owns the foot-strike cadence; drain its
        // footstep latch here into an explicit presentation cue. Audio no
        // longer re-derives steps from raw timers.
        if (animation.consumeFootstep())
        {
            outEvents.emplace_back(
                FootstepCue{
                    id,
                    entities.kind(id),
                    transform.position,
                });
        }
        });
}
}
