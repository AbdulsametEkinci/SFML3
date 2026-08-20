#pragma once

#include "UiSkinRegistry.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

namespace UI
{
struct ButtonReleaseResult
{
    bool consumed = false;
    bool activated = false;
};

class Button
{
public:
    void configure(
        const sf::Texture& texture,
        const SpriteSkin& skin);

    void setAnchor(sf::Vector2f anchor);
    void setPivot(sf::Vector2f pivot);
    void setScale(float scale);
    void setVisible(bool visible);
    void setEnabled(bool enabled);

    [[nodiscard]] bool isVisible() const;
    [[nodiscard]] bool contains(sf::Vector2f point) const;

    void updatePointer(sf::Vector2f point);
    [[nodiscard]] bool pointerPressed(sf::Vector2f point);
    [[nodiscard]] ButtonReleaseResult pointerReleased(sf::Vector2f point);

    void draw(sf::RenderTarget& target) const;

private:
    enum class VisualState
    {
        Idle,
        Hovered,
        Pressed,
        Disabled,
    };

    [[nodiscard]] sf::FloatRect bounds() const;
    [[nodiscard]] sf::Color color() const;

    const sf::Texture* m_texture = nullptr;
    sf::IntRect m_sourceRect;
    sf::Vector2f m_anchor;
    sf::Vector2f m_pivot{0.5f, 0.5f};
    float m_scale = 1.0f;
    VisualState m_visualState = VisualState::Idle;
    bool m_visible = true;
    bool m_enabled = true;
    bool m_pointerCaptured = false;
};
}
