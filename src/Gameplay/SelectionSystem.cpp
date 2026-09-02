#include "SelectionSystem.hpp"

namespace Gameplay
{
void SelectionSystem::apply(
    const IntentBuffer& intents,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    SelectionState& selection) const
{
    for (const Intent& intent : intents)
    {
        const auto* select = std::get_if<SelectEntityIntent>(&intent);
        if (!select)
        {
            continue;
        }

        if (entities.contains(select->entity) &&
            components.getPawn(select->entity))
        {
            selection.selectedEntity = select->entity;
            selection.pawnToolPaletteOpen = true;
        }
        else
        {
            selection = {};
        }
    }
}
}
