#pragma once

#include "WorldUiControl.hpp"

#include <SFML/Graphics/Rect.hpp>

namespace UI
{
// The tappable selection region around a selectable pawn. Produces a
// SelectEntity action for the owning pawn. Only enabled for pawns that carry
// a tool palette (i.e. actual units) and that currently hold a job.
class SelectionControl final : public WorldUiControl
{
public:
    explicit SelectionControl(sf::FloatRect selectionBounds);

    std::optional<WorldUiAction> resolve(
        const UiControlState& state) const override;

    sf::FloatRect localBounds() const override;

    bool isEnabled(const UiControlState& state) const override;

private:
    sf::FloatRect m_selectionBounds;
};
}
