#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

#include <memory>

class SpriteRenderer
{
public:
    SpriteRenderer(
        std::shared_ptr<const sf::Texture> texture,
        sf::IntRect textureRect,
        sf::Vector2f scale);

    void draw(sf::RenderTarget& target, sf::Vector2f position) const;
    void setFrame(std::shared_ptr<const sf::Texture> texture, sf::IntRect textureRect);
    [[nodiscard]] sf::FloatRect worldBounds(sf::Vector2f position) const;

private:
    [[nodiscard]] sf::Vector2f currentVisualSize() const;
    [[nodiscard]] sf::Vector2f drawPosition(sf::Vector2f position) const;

    std::shared_ptr<const sf::Texture> m_texture;
    sf::IntRect m_textureRect;
    sf::Vector2f m_scale{1.0f, 1.0f};
    sf::Vector2f m_spawnVisualSize;
};
