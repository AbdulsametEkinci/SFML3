#pragma once

#include "Button.hpp"

#include <SFML/Graphics/Color.hpp>

namespace UI
{
struct ButtonColorPalette
{
    sf::Color idle = sf::Color::White;
    sf::Color hovered{255, 244, 190};
    sf::Color pressed{190, 190, 190};
    sf::Color disabled{255, 255, 255, 100};

    [[nodiscard]] sf::Color color(ButtonState state) const;
};
}
