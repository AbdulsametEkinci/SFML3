#include "SelectionSystem.hpp"

namespace Gameplay
{
void SelectionSystem::apply(
    const IntentBuffer& intents,
    const EntityRegistry& entities,
    SelectionState& selection) const
{
    for (const Intent& intent : intents)
    {
        const auto* select = std::get_if<SelectEntityIntent>(&intent);
        if (!select)
        {
            continue;
        }

        const BaseEntity* entity = entities.find(select->entity);
        if (entity && entity->pawn())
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
