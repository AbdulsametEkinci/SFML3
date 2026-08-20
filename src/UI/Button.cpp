#include "Button.hpp"

namespace UI
{
void Button::setBounds(sf::FloatRect bounds)
{
    m_bounds = bounds;
}

void Button::setVisible(bool visible)
{
    m_visible = visible;
    if (!m_visible)
    {
        m_pointerCaptured = false;
        m_state = ButtonState::Idle;
    }
}

void Button::setEnabled(bool enabled)
{
    m_enabled = enabled;
    m_pointerCaptured = false;
    m_state = m_enabled
                  ? ButtonState::Idle
                  : ButtonState::Disabled;
}

bool Button::isVisible() const
{
    return m_visible;
}

bool Button::isEnabled() const
{
    return m_enabled;
}

bool Button::isHovered() const
{
    return m_state == ButtonState::Hovered;
}

bool Button::isPressed() const
{
    return m_state == ButtonState::Pressed;
}

ButtonState Button::state() const
{
    return m_state;
}

bool Button::contains(sf::Vector2f point) const
{
    return m_visible && m_enabled &&
           m_bounds.size.x > 0.0f && m_bounds.size.y > 0.0f &&
           m_bounds.contains(point);
}

void Button::updatePointer(sf::Vector2f point)
{
    if (!m_visible || !m_enabled)
    {
        return;
    }

    if (m_pointerCaptured)
    {
        m_state = contains(point)
                      ? ButtonState::Pressed
                      : ButtonState::Idle;
        return;
    }

    m_state = contains(point)
                  ? ButtonState::Hovered
                  : ButtonState::Idle;
}

bool Button::pointerPressed(sf::Vector2f point)
{
    if (!contains(point))
    {
        return false;
    }

    m_pointerCaptured = true;
    m_state = ButtonState::Pressed;
    return true;
}

ButtonReleaseResult Button::pointerReleased(sf::Vector2f point)
{
    if (!m_pointerCaptured)
    {
        return {};
    }

    const bool activated = contains(point);
    m_pointerCaptured = false;
    m_state = activated
                  ? ButtonState::Hovered
                  : ButtonState::Idle;
    return {true, activated};
}
}
