#pragma once

#include "Layout.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

#include <string>

namespace UI
{
struct TextStyle
{
    unsigned int characterSize = 32;
    sf::Color fillColor = sf::Color::White;
    sf::Color outlineColor = sf::Color::Transparent;
    float outlineThickness = 0.0f;
};

struct TextWidget
{
    std::string value;
    LayoutBox layout;
    TextStyle style;
    sf::Vector2f padding;
};

class TextRenderer
{
public:
    void draw(
        sf::RenderTarget& target,
        const sf::Font& font,
        const TextWidget& widget) const;
};
}
