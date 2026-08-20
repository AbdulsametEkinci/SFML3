#include "ButtonVisual.hpp"

namespace UI
{
sf::Color ButtonColorPalette::color(ButtonState state) const
{
    switch (state)
    {
    case ButtonState::Hovered:
        return hovered;
    case ButtonState::Pressed:
        return pressed;
    case ButtonState::Disabled:
        return disabled;
    case ButtonState::Idle:
    default:
        return idle;
    }
}
}
