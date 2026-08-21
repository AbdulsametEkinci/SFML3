#include "PawnJobSystem.hpp"

namespace Gameplay
{
void PawnJobSystem::apply(
    const IntentBuffer& intents,
    EntityRegistry& entities,
    SelectionState& selection) const
{
    for (const Intent& intent : intents)
    {
        const auto* assignment =
            std::get_if<AssignPawnJobIntent>(&intent);
        if (!assignment ||
            assignment->pawn != selection.selectedEntity)
        {
            continue;
        }

        BaseEntity* entity = entities.find(assignment->pawn);
        if (entity && entity->pawn())
        {
            entity->pawn()->job = assignment->job;
            selection.pawnToolPaletteOpen = false;
        }
    }
}
}
