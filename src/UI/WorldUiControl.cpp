#include "WorldUiControl.hpp"

namespace UI
{
bool WorldUiControl::isEnabled(const UiControlState&) const
{
    return true;
}

sf::FloatRect WorldUiControl::bounds(
    const UiControlState& state) const
{
    const sf::FloatRect local = localBounds();
    return {
        state.anchorPosition + local.position,
        local.size,
    };
}

bool WorldUiControl::contains(
    sf::Vector2f point,
    const UiControlState& state) const
{
    return isEnabled(state) && bounds(state).contains(point);
}
}
