#include "LevelFlowSystem.hpp"

#include <algorithm>

namespace Gameplay
{
void LevelFlowSystem::apply(
    const LevelFlowDefinition& definition,
    LevelProgressState& progress,
    ResourceStockpile& resources,
    GameplayEventBuffer& events) const
{
    // Only consume facts emitted by simulation. Effects may append their own
    // presentation facts to the same frame buffer, but those are outputs and
    // must never be reprocessed as triggers in this pass.
    const std::size_t inputEventCount = events.size();
    for (std::size_t index = 0; index < inputEventCount; ++index)
    {
        const auto* completed =
            std::get_if<DialogueCompletedEvent>(&events[index]);
        if (!completed)
        {
            continue;
        }

        for (const DialogueCompletionRule& rule :
             definition.dialogueCompleted)
        {
            if (rule.speaker != completed->speaker ||
                (rule.once &&
                 progress.completedRules.find(rule.id) !=
                     progress.completedRules.end()))
            {
                continue;
            }

            for (const LevelEffectDefinition& effect : rule.effects)
            {
                switch (effect.kind)
                {
                case LevelEffectKind::GrantResource:
                {
                    const int amount = std::max(effect.amount, 0);
                    resources.deposit(effect.resource, amount);
                    events.emplace_back(ResourceGrantedEvent{
                        effect.resource,
                        amount,
                        rule.id,
                    });
                    break;
                }
                case LevelEffectKind::SetFlag:
                    progress.flags.insert(effect.key);
                    break;
                case LevelEffectKind::UnlockRegion:
                    progress.unlockedRegions.insert(effect.key);
                    break;
                }
            }
            if (rule.once)
            {
                progress.completedRules.insert(rule.id);
            }
        }
    }
}
}
