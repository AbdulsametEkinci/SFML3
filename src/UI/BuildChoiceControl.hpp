#pragma once

#include "WorldUiControl.hpp"
#include "EntityUiProfile.hpp"

namespace UI
{
// One building choice entry in a pawn's building menu. Maps a rectangle
// region to a ChooseBuilding action for the owning pawn. Only enabled while
// the building menu is open (state.showBuildingMenu).
class BuildChoiceControl final : public WorldUiControl
{
public:
    explicit BuildChoiceControl(PawnBuildingChoiceProfile profile);

    std::optional<WorldUiAction> resolve(
        const UiControlState& state) const override;

    sf::FloatRect localBounds() const override;

    bool isEnabled(const UiControlState& state) const override;

private:
    PawnBuildingChoiceProfile m_profile;
};
}
