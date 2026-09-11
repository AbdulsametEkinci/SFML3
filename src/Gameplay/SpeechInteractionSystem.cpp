#include "SpeechInteractionSystem.hpp"

#include "InteractionAreaQueries.hpp"

#include <limits>

namespace Gameplay
{
void SpeechInteractionSystem::apply(
    const IntentBuffer& intents,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    GameplayEventBuffer& outEvents) const
{
    for (const Intent& value : intents)
    {
        const auto* intent = std::get_if<InteractIntent>(&value);
        if (!intent || !entities.contains(intent->actor))
        {
            continue;
        }

        const TransformComponent* actorTransform =
            components.getTransform(intent->actor);
        const LevelComponent* actorLevel =
            components.getLevel(intent->actor);
        const InteractRangeComponent* actorRange =
            components.getInteractRange(intent->actor);
        if (!actorTransform || !actorLevel || !actorRange)
        {
            continue;
        }

        EntityId closest;
        float closestDistanceSquared =
            std::numeric_limits<float>::max();
        for (const EntityId target : entities.ids())
        {
            if (target == intent->actor || !components.getSpeech(target))
            {
                continue;
            }

            const TransformComponent* targetTransform =
                components.getTransform(target);
            const LevelComponent* targetLevel =
                components.getLevel(target);
            const FacingComponent* targetFacing =
                components.getFacing(target);
            const InteractionArea* targetArea =
                components.getInteraction(target);
            if (!targetTransform || !targetLevel || !targetFacing ||
                !targetArea || targetLevel->current != actorLevel->current)
            {
                continue;
            }
            if (!InteractionAreaQueries::overlap(
                    actorRange->area,
                    actorTransform->position,
                    *targetArea,
                    targetTransform->position,
                    targetFacing->horizontal()))
            {
                continue;
            }

            const sf::Vector2f delta =
                targetTransform->position - actorTransform->position;
            const float distanceSquared =
                delta.x * delta.x + delta.y * delta.y;
            if (!closest || distanceSquared < closestDistanceSquared)
            {
                closest = target;
                closestDistanceSquared = distanceSquared;
            }
        }

        if (closest)
        {
            outEvents.emplace_back(SpeechPresentedEvent{
                intent->actor,
                closest,
                components.getSpeech(closest)->text,
            });
        }
    }
}
}
