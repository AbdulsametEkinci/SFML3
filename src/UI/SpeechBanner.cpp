#include "SpeechBanner.hpp"

#include <filesystem>
#include <iostream>
#include <utility>

namespace UI
{
bool SpeechBanner::initialize(UiAssets& assets)
{
    m_initialized = false;
    if (!assets.loadNineSlice(SkinId::Banner) ||
        !assets.loadSprite(SkinId::Icon09))
    {
        std::cerr << "[SpeechBanner] Banner skin is missing\n";
        return false;
    }
    if (!m_font.openFromFile(std::filesystem::path(
            "Assets/UI Elements/Fonts/MedievalSharp/"
            "MedievalSharp-Regular.ttf")))
    {
        std::cerr << "[SpeechBanner] MedievalSharp font is missing\n";
        return false;
    }
    m_closeButton.setVisible(false);
    m_initialized = true;
    return true;
}

void SpeechBanner::show(std::string text)
{
    m_text.value = std::move(text);
    m_visible = m_initialized && !m_text.value.empty();
    m_closeButton.setVisible(m_visible);
}

void SpeechBanner::hide()
{
    m_visible = false;
    m_closeButton.setVisible(false);
    m_text.value.clear();
}

void SpeechBanner::place(
    sf::Vector2f viewTopLeft,
    sf::Vector2f viewSize)
{
    const sf::Vector2f anchor{
        viewTopLeft.x + viewSize.x * 0.5f,
        viewTopLeft.y + viewSize.y - 184.0f,
    };
    m_panel.layout.anchor = anchor;
    m_text.layout.transform.anchor = anchor;
    m_closeVisual.layout.anchor = anchor + sf::Vector2f{432.0f, -96.0f};
    m_closeButton.setBounds(resolveRect(
        m_closeVisual.layout,
        {64.0f, 64.0f}));
}

void SpeechBanner::updatePointer(sf::Vector2f point)
{
    m_closeButton.updatePointer(point);
}

bool SpeechBanner::pointerPressed(sf::Vector2f point)
{
    return m_closeButton.pointerPressed(point);
}

ButtonReleaseResult SpeechBanner::pointerReleased(sf::Vector2f point)
{
    const ButtonReleaseResult result =
        m_closeButton.pointerReleased(point);
    if (result.activated)
    {
        hide();
    }
    return result;
}

bool SpeechBanner::isPointerInteractive() const
{
    return m_closeButton.isHovered() || m_closeButton.isPressed();
}

void SpeechBanner::draw(
    sf::RenderTarget& target,
    const UiAssets& assets) const
{
    if (!m_initialized || !m_visible)
    {
        return;
    }

    const NineSliceAssetView banner = assets.nineSlice(m_panel.skin);
    if (!banner)
    {
        return;
    }
    m_panelRenderer.draw(
        target,
        *banner.texture,
        *banner.skin,
        m_panel);
    m_textRenderer.draw(target, m_font, m_text);

    const SpriteAssetView close = assets.sprite(m_closeVisual.skin);
    if (close)
    {
        SpriteWidget visual = m_closeVisual;
        visual.tint = m_buttonColors.color(m_closeButton.state());
        m_spriteRenderer.draw(
            target,
            *close.texture,
            *close.skin,
            visual);
    }
}
}
