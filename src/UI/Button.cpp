#include "Button.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <algorithm>

namespace UI
{
void Button::configure(
    const sf::Texture& texture,
    const SpriteSkin& skin)
{
    m_texture = &texture;
    m_sourceRect = skin.sourceRect;
}

void Button::setAnchor(sf::Vector2f anchor)
{
    m_anchor = anchor;
}

void Button::setPivot(sf::Vector2f pivot)
{
    m_pivot = {
        std::clamp(pivot.x, 0.0f, 1.0f),
        std::clamp(pivot.y, 0.0f, 1.0f),
    };
}

void Button::setScale(float scale)
{
    m_scale = std::max(scale, 0.0f);
}

void Button::setVisible(bool visible)
{
    m_visible = visible;
    if (!m_visible)
    {
        m_pointerCaptured = false;
        m_visualState = VisualState::Idle;
    }
}

void Button::setEnabled(bool enabled)
{
    m_enabled = enabled;
    m_pointerCaptured = false;
    m_visualState = m_enabled
                        ? VisualState::Idle
                        : VisualState::Disabled;
}

bool Button::isVisible() const
{
    return m_visible;
}

bool Button::contains(sf::Vector2f point) const
{
    return m_visible && m_enabled && m_texture &&
           bounds().contains(point);
}

void Button::updatePointer(sf::Vector2f point)
{
    if (!m_visible || !m_enabled)
    {
        return;
    }

    if (m_pointerCaptured)
    {
        m_visualState = contains(point)
                            ? VisualState::Pressed
                            : VisualState::Idle;
        return;
    }

    m_visualState = contains(point)
                        ? VisualState::Hovered
                        : VisualState::Idle;
}

bool Button::pointerPressed(sf::Vector2f point)
{
    if (!contains(point))
    {
        return false;
    }

    m_pointerCaptured = true;
    m_visualState = VisualState::Pressed;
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
    m_visualState = activated
                        ? VisualState::Hovered
                        : VisualState::Idle;
    return {true, activated};
}

void Button::draw(sf::RenderTarget& target) const
{
    if (!m_visible || !m_texture)
    {
        return;
    }

    sf::Sprite sprite(*m_texture, m_sourceRect);
    sprite.setPosition(bounds().position);
    sprite.setScale({m_scale, m_scale});
    sprite.setColor(color());
    target.draw(sprite);
}

sf::FloatRect Button::bounds() const
{
    const sf::Vector2f size{
        static_cast<float>(m_sourceRect.size.x) * m_scale,
        static_cast<float>(m_sourceRect.size.y) * m_scale,
    };
    return {
        m_anchor - sf::Vector2f{
                       size.x * m_pivot.x,
                       size.y * m_pivot.y,
                   },
        size,
    };
}

sf::Color Button::color() const
{
    switch (m_visualState)
    {
    case VisualState::Hovered:
        return sf::Color(255, 244, 190);
    case VisualState::Pressed:
        return sf::Color(190, 190, 190);
    case VisualState::Disabled:
        return sf::Color(255, 255, 255, 100);
    case VisualState::Idle:
    default:
        return sf::Color::White;
    }
}
}
