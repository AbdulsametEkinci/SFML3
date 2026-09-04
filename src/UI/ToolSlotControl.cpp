#include "ToolSlotControl.hpp"

namespace UI
{
ToolSlotControl::ToolSlotControl(PawnToolSlotProfile profile)
    : m_profile(std::move(profile))
{
}

std::optional<WorldUiAction> ToolSlotControl::resolve(
    const UiControlState& state) const
{
    return WorldUiAction{
        WorldUiActionKind::AssignPawnJob,
        state.entityId,
        m_profile.job,
        BuildingArchetype::House,
    };
}

sf::FloatRect ToolSlotControl::localBounds() const
{
    return m_profile.clickableBoundsFromEntityPivot;
}

bool ToolSlotControl::isEnabled(const UiControlState& state) const
{
    return state.showPawnTools;
}
}
