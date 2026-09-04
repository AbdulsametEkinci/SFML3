#include "BuildChoiceControl.hpp"

namespace UI
{
BuildChoiceControl::BuildChoiceControl(PawnBuildingChoiceProfile profile)
    : m_profile(std::move(profile))
{
}

std::optional<WorldUiAction> BuildChoiceControl::resolve(
    const UiControlState& state) const
{
    return WorldUiAction{
        WorldUiActionKind::ChooseBuilding,
        state.entityId,
        PawnJob::Unassigned,
        m_profile.archetype,
    };
}

sf::FloatRect BuildChoiceControl::localBounds() const
{
    return m_profile.clickableBoundsFromEntityPivot;
}

bool BuildChoiceControl::isEnabled(const UiControlState& state) const
{
    return state.showBuildingMenu;
}
}
