#pragma once

#include "WorldUiControl.hpp"
#include "EntityUiProfile.hpp"

namespace UI
{
// One tool slot in a pawn's tool palette. Maps a rectangle region to an
// AssignPawnJob action for the owning pawn. Only enabled while the pawn's tool
// palette is open (state.showPawnTools).
class ToolSlotControl final : public WorldUiControl
{
public:
    explicit ToolSlotControl(PawnToolSlotProfile profile);

    std::optional<WorldUiAction> resolve(
        const UiControlState& state) const override;

    sf::FloatRect localBounds() const override;

    bool isEnabled(const UiControlState& state) const override;

private:
    PawnToolSlotProfile m_profile;
};
}
