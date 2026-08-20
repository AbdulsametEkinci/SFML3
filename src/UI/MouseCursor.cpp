#include "MouseCursor.hpp"

#include <SFML/Graphics/Sprite.hpp>

namespace UI
{
void MouseCursor::configure(
    const sf::Texture& texture,
    const MouseCursorSkin& skin)
{
    m_texture = &texture;
    m_sourceRect = skin.sourceRect;
    m_hotspot = skin.hotspot;
}

void MouseCursor::setPosition(sf::Vector2f position)
{
    m_position = position;
}

void MouseCursor::draw(sf::RenderTarget& target) const
{
    if (!m_texture)
    {
        return;
    }

    sf::Sprite sprite(*m_texture, m_sourceRect);
    sprite.setOrigin(m_hotspot);
    sprite.setPosition(m_position);
    target.draw(sprite);
}
}
