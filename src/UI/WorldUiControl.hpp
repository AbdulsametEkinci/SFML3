#pragma once

#include "UiControl.hpp"
#include "WorldUiAction.hpp"

#include <optional>

namespace UI
{
// A world-entity control: a rectangular interaction region anchored to an
// entity pivot that resolves to a WorldUiAction when clicked. Attached to an
// EntityVisual prefab, the same control serves every instance of that entity
// kind.
//
// DI contract: RenderSceneBuilder constructs the concrete controls and injects
// them into EntityVisual::uiControls (the prefab). Rendering and hit testing
// consume only this abstract interface — adding a new clickable element means
// adding a concrete control + wiring it in the builder, never touching the
// planner/executor/interaction.
class WorldUiControl : public UiControl
{
public:
    // The local rectangle (relative to the owning entity pivot) this control
    // occupies. Concrete controls supply it; bounds() translates it by the
    // instance anchor position.
    [[nodiscard]] virtual sf::FloatRect localBounds() const = 0;

    // The action to produce when this control is activated at the given
    // instance state, or nullopt if not applicable.
    [[nodiscard]] virtual std::optional<WorldUiAction> resolve(
        const UiControlState& state) const = 0;

    bool isEnabled(const UiControlState& state) const override;
    sf::FloatRect bounds(const UiControlState& state) const override;
    bool contains(
        sf::Vector2f point,
        const UiControlState& state) const override;
};
}
