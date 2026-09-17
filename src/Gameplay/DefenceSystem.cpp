#include "DefenceSystem.hpp"

namespace Gameplay
{
void DefenceSystem::apply(
    const IntentBuffer& intents,
    const EntityRegistry& entities,
    ComponentRegistry& components,
    DefenceTransitionBuffer& outTransitions) const
{
    for (const Intent& intent : intents)
    {
        const auto* requested =
            std::get_if<SetDefenceIntent>(&intent);
        if (!requested || !entities.contains(requested->actor) ||
            !components.getDefence(requested->actor))
        {
            continue;
        }

        ActionComponent* action = components.getAction(requested->actor);
        FacingComponent* facing = components.getFacing(requested->actor);
        if (!action || !facing)
        {
            continue;
        }
        const bool wasDefending =
            action->state() == ActionState::Defending;

        if (!requested->active)
        {
            action->stopDefence();
            if (wasDefending)
            {
                outTransitions.push_back(
                    {requested->actor, DefenceTransitionKind::Stopped});
            }
            continue;
        }

        if (requested->direction)
        {
            if (components.getCombatAi(requested->actor))
            {
                facing->faceStable(*requested->direction);
            }
            else
            {
                facing->face(*requested->direction);
            }
        }
        if (action->state() == ActionState::None)
        {
            (void)action->startDefence(
                facing->horizontal(), facing->direction());
        }
        else
        {
            action->updateDefenceFacing(
                facing->horizontal(), facing->direction());
        }

        if (action->state() == ActionState::Defending)
        {
            if (!wasDefending)
            {
                outTransitions.push_back(
                    {requested->actor, DefenceTransitionKind::Started});
            }
            if (MotionComponent* motion =
                    components.getMotion(requested->actor))
            {
                motion->velocity = {};
            }
        }
    }
}
}
