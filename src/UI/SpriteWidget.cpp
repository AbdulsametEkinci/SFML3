#include "SpriteWidget.hpp"

#include <SFML/Graphics/Sprite.hpp>

namespace UI
{
sf::Vector2f SpriteWidgetRenderer::measure(
    const SpriteSkin& skin,
    const SpriteWidget& widget) const
{
    return resolvedSize(
        widget.layout,
        {
            static_cast<float>(skin.sourceRect.size.x),
            static_cast<float>(skin.sourceRect.size.y),
        });
}

void SpriteWidgetRenderer::draw(
    sf::RenderTarget& target,
    const sf::Texture& texture,
    const SpriteSkin& skin,
    const SpriteWidget& widget) const
{
    if (widget.layout.scale <= 0.0f)
    {
        return;
    }

    const sf::FloatRect bounds = resolveRect(
        widget.layout,
        {
            static_cast<float>(skin.sourceRect.size.x),
            static_cast<float>(skin.sourceRect.size.y),
        });

    sf::Sprite sprite(texture, skin.sourceRect);
    sprite.setPosition(bounds.position);
    sprite.setScale({widget.layout.scale, widget.layout.scale});
    sprite.setColor(widget.tint);
    target.draw(sprite);
}
}
