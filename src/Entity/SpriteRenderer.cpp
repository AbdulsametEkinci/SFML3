#include "SpriteRenderer.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <utility>

SpriteRenderer::SpriteRenderer(
    std::shared_ptr<const sf::Texture> texture,
    sf::IntRect textureRect,
    sf::Vector2f scale)
    : m_texture(std::move(texture)),
      m_textureRect(textureRect),
      m_scale(scale),
      m_spawnVisualSize(
          {
              static_cast<float>(textureRect.size.x) * scale.x,
              static_cast<float>(textureRect.size.y) * scale.y,
          })
{
}

void SpriteRenderer::draw(sf::RenderTarget& target, sf::Vector2f position) const
{
    if (!m_texture)
    {
        return;
    }

    sf::Sprite sprite(*m_texture, m_textureRect);
    sprite.setScale(m_scale);
    sprite.setPosition(drawPosition(position));
    target.draw(sprite);
}

void SpriteRenderer::setFrame(std::shared_ptr<const sf::Texture> texture, sf::IntRect textureRect)
{
    if (texture)
    {
        m_texture = std::move(texture);
    }

    m_textureRect = textureRect;
}

sf::FloatRect SpriteRenderer::worldBounds(sf::Vector2f position) const
{
    return {drawPosition(position), currentVisualSize()};
}

sf::Vector2f SpriteRenderer::currentVisualSize() const
{
    return {
        static_cast<float>(m_textureRect.size.x) * m_scale.x,
        static_cast<float>(m_textureRect.size.y) * m_scale.y,
    };
}

sf::Vector2f SpriteRenderer::drawPosition(sf::Vector2f position) const
{
    const sf::Vector2f currentSize = currentVisualSize();
    return {
        position.x - (currentSize.x - m_spawnVisualSize.x) * 0.5f,
        position.y - (currentSize.y - m_spawnVisualSize.y) * 0.5f,
    };
}
