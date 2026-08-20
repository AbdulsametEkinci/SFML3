#include "ProgressBar.hpp"

#include <SFML/Graphics/Sprite.hpp>

#include <algorithm>
#include <cmath>

namespace UI
{
void ProgressBarRenderer::draw(
    sf::RenderTarget& target,
    const sf::Texture& baseTexture,
    const HorizontalThreeSliceSkin& baseSkin,
    const sf::Texture& fillTexture,
    const SpriteSkin& fillSkin,
    const ProgressBarWidget& widget) const
{
    const HorizontalThreeSliceWidget baseWidget{
        widget.baseSkin,
        widget.layout,
        widget.baseCenterRepeatCount,
    };
    m_threeSliceRenderer.draw(
        target,
        baseTexture,
        baseSkin,
        baseWidget);

    if (widget.layout.scale <= 0.0f ||
        widget.visibleFillWidth <= 0.0f ||
        fillSkin.sourceRect.size.x <= 0 ||
        fillSkin.sourceRect.size.y <= 0)
    {
        return;
    }

    // Keep the authored (51, 0) relation exact. At 0.5 scale the odd
    // horizontal offset intentionally becomes 25.5 world pixels.
    sf::Vector2f cursor =
        m_threeSliceRenderer.topLeft(baseSkin, baseWidget) +
        widget.fillOffset * widget.layout.scale;
    float remainingWidth = widget.visibleFillWidth;
    const int sourceTileWidth = fillSkin.sourceRect.size.x;
    const sf::Vector2f scale{
        widget.layout.scale,
        widget.layout.scale,
    };
    while (remainingWidth > 0.0f)
    {
        const int sourceWidth = std::min(
            sourceTileWidth,
            static_cast<int>(std::ceil(remainingWidth)));
        sf::IntRect source = fillSkin.sourceRect;
        source.size.x = sourceWidth;

        sf::Sprite sprite(fillTexture, source);
        sprite.setPosition(cursor);
        sprite.setScale(scale);
        target.draw(sprite);

        cursor.x +=
            static_cast<float>(sourceWidth) * widget.layout.scale;
        remainingWidth -= static_cast<float>(sourceWidth);
    }
}
}
