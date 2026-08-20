#pragma once

#include "HorizontalThreeSlice.hpp"
#include "UiSkinRegistry.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>

namespace UI
{
struct ProgressBarWidget
{
    SkinId baseSkin = SkinId::BigBarBase;
    SkinId fillSkin = SkinId::BigBarFill;
    LayoutTransform layout;
    std::size_t baseCenterRepeatCount = 1;

    // These values are expressed in the base asset's unscaled logical
    // pixel space. Scaling the widget therefore preserves authored layout.
    sf::Vector2f fillOffset;
    float visibleFillWidth = 0.0f;
};

class ProgressBarRenderer
{
public:
    void draw(
        sf::RenderTarget& target,
        const sf::Texture& baseTexture,
        const HorizontalThreeSliceSkin& baseSkin,
        const sf::Texture& fillTexture,
        const SpriteSkin& fillSkin,
        const ProgressBarWidget& widget) const;

private:
    HorizontalThreeSliceRenderer m_threeSliceRenderer;
};
}
