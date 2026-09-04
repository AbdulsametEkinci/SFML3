#include "SelectionControl.hpp"

namespace UI
{
SelectionControl::SelectionControl(sf::FloatRect selectionBounds)
    : m_selectionBounds(selectionBounds)
{
}

std::optional<WorldUiAction> SelectionControl::resolve(
    const UiControlState& state) const
{
    return WorldUiAction{
        WorldUiActionKind::SelectEntity,
        state.entityId,
        PawnJob::Unassigned,
        BuildingArchetype::House,
    };
}

sf::FloatRect SelectionControl::localBounds() const
{
    return m_selectionBounds;
}

bool SelectionControl::isEnabled(const UiControlState& state) const
{
    return state.pawnJob.has_value();
}
}
