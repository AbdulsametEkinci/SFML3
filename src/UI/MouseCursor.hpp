#pragma once

#include "UiSkinRegistry.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

namespace UI
{
class MouseCursor
{
public:
    void configure(
        const sf::Texture& texture,
        const MouseCursorSkin& skin);
    void setPosition(sf::Vector2f position);
    void draw(sf::RenderTarget& target) const;

private:
    const sf::Texture* m_texture = nullptr;
    sf::IntRect m_sourceRect;
    sf::Vector2f m_hotspot;
    sf::Vector2f m_position;
};
}
