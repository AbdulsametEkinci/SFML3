#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace UI
{
enum class ButtonState
{
    Idle,
    Hovered,
    Pressed,
    Disabled,
};

struct ButtonReleaseResult
{
    bool consumed = false;
    bool activated = false;
};

class Button
{
public:
    void setBounds(sf::FloatRect bounds);
    void setVisible(bool visible);
    void setEnabled(bool enabled);

    [[nodiscard]] bool isVisible() const;
    [[nodiscard]] bool isEnabled() const;
    [[nodiscard]] bool isHovered() const;
    [[nodiscard]] bool isPressed() const;
    [[nodiscard]] ButtonState state() const;
    [[nodiscard]] bool contains(sf::Vector2f point) const;

    void updatePointer(sf::Vector2f point);
    [[nodiscard]] bool pointerPressed(sf::Vector2f point);
    [[nodiscard]] ButtonReleaseResult pointerReleased(sf::Vector2f point);

private:
    sf::FloatRect m_bounds;
    ButtonState m_state = ButtonState::Idle;
    bool m_visible = true;
    bool m_enabled = true;
    bool m_pointerCaptured = false;
};
}
