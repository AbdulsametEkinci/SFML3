#include "PawnJobSystem.hpp"

#include "WorkerOrderState.hpp"

namespace Gameplay
{
void PawnJobSystem::apply(
    const IntentBuffer& intents,
    EntityRegistry& entities,
    ComponentRegistry& components,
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

        if (entities.contains(assignment->pawn) &&
            components.getPawn(assignment->pawn))
        {
            if (components.getPawn(assignment->pawn)->job !=
                    assignment->job &&
                components.getWorker(assignment->pawn))
            {
                resetWorkerOrderState(
                    assignment->pawn,
                    components,
                    WorkerNavigationReset::Preserve);
            }
            components.getPawn(assignment->pawn)->job = assignment->job;
            selection.pawnToolPaletteOpen = false;
        }
    }
}
}
