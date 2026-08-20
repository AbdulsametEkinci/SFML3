#include "Text.hpp"

#include <SFML/Graphics/Text.hpp>

#include <algorithm>

namespace UI
{
void TextRenderer::draw(
    sf::RenderTarget& target,
    const sf::Font& font,
    const TextWidget& widget) const
{
    if (widget.value.empty() || widget.style.characterSize == 0 ||
        widget.layout.size.x <= 0.0f ||
        widget.layout.size.y <= 0.0f ||
        widget.layout.transform.scale <= 0.0f)
    {
        return;
    }

    sf::Text text(font, widget.value, widget.style.characterSize);
    text.setFillColor(widget.style.fillColor);
    text.setOutlineColor(widget.style.outlineColor);
    text.setOutlineThickness(widget.style.outlineThickness);

    const sf::FloatRect localBounds = text.getLocalBounds();
    const sf::Vector2f available{
        std::max(widget.layout.size.x - widget.padding.x * 2.0f, 1.0f),
        std::max(widget.layout.size.y - widget.padding.y * 2.0f, 1.0f),
    };
    const float horizontalFit = localBounds.size.x > 0.0f
                                    ? available.x / localBounds.size.x
                                    : 1.0f;
    const float verticalFit = localBounds.size.y > 0.0f
                                  ? available.y / localBounds.size.y
                                  : 1.0f;
    const float contentScale = std::min({
        1.0f,
        horizontalFit,
        verticalFit,
    });
    const float finalScale =
        widget.layout.transform.scale * contentScale;
    text.setScale({finalScale, finalScale});
    text.setOrigin(
        localBounds.position + localBounds.size * 0.5f);

    const sf::FloatRect bounds = resolveRect(widget.layout);
    text.setPosition(bounds.position + bounds.size * 0.5f);
    target.draw(text);
}
}
