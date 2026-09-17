#include "SpeechBanner.hpp"

#include <SFML/Graphics/Text.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <utility>

namespace UI
{
namespace
{
constexpr float openDuration = 0.24f;
constexpr float closeDuration = 0.24f;

float easeOutCubic(float value)
{
    const float inverse = 1.0f - std::clamp(value, 0.0f, 1.0f);
    return 1.0f - inverse * inverse * inverse;
}

float easeInCubic(float value)
{
    const float clamped = std::clamp(value, 0.0f, 1.0f);
    return clamped * clamped * clamped;
}

sf::Color withOpacity(sf::Color color, float opacity)
{
    color.a = static_cast<std::uint8_t>(
        static_cast<float>(color.a) * std::clamp(opacity, 0.0f, 1.0f));
    return color;
}
}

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
    m_nextButton.setVisible(false);
    m_closeButton.setVisible(false);
    m_initialized = true;
    return true;
}

void SpeechBanner::show(DialogueBannerModel model)
{
    const bool startsOpening = !m_visible || m_closing;
    m_text.value = std::move(model.text);
    m_choiceValues = std::move(model.choices);
    m_canAdvance = model.canAdvance;
    m_canClose = model.canClose;
    m_visible = m_initialized && !m_text.value.empty();
    if (m_visible && startsOpening)
    {
        m_transitionProgress = 0.0f;
        m_closing = false;
    }
    m_nextButton.setVisible(m_visible && m_canAdvance);
    m_closeButton.setVisible(m_visible && m_canClose);
    rebuildChoiceControls();
    resizeToContent();
    updateLayout();
}

void SpeechBanner::hide()
{
    if (!m_visible || m_closing)
    {
        return;
    }
    m_transitionProgress = 0.0f;
    m_closing = true;
}

void SpeechBanner::finishHide()
{
    m_visible = false;
    m_canAdvance = false;
    m_canClose = false;
    m_text.value.clear();
    m_choiceValues.clear();
    m_choiceButtons.clear();
    m_choiceTexts.clear();
    m_nextButton.setVisible(false);
    m_closeButton.setVisible(false);
    m_transitionProgress = 1.0f;
    m_closing = false;
}

void SpeechBanner::update(float dt)
{
    if (!m_visible || dt <= 0.0f || m_transitionProgress >= 1.0f)
    {
        return;
    }

    const float duration = m_closing ? closeDuration : openDuration;
    m_transitionProgress = std::min(
        1.0f,
        m_transitionProgress + dt / duration);
    if (m_closing && m_transitionProgress >= 1.0f)
    {
        finishHide();
    }
}

void SpeechBanner::rebuildChoiceControls()
{
    m_choiceButtons.assign(m_choiceValues.size(), Button{});
    m_choiceTexts.clear();
    m_choiceTexts.reserve(m_choiceValues.size());
    for (const std::string& choice : m_choiceValues)
    {
        m_choiceTexts.push_back({
            choice,
            {{{}, {0.5f, 0.5f}, 1.0f}, {760.0f, 44.0f}},
            {28, sf::Color(54, 45, 43), sf::Color(236, 211, 153), 1.0f},
            {12.0f, 4.0f},
        });
    }
}

void SpeechBanner::resizeToContent()
{
    const auto textWidth = [this](
                               const std::string& value,
                               unsigned int characterSize)
    {
        const sf::Text text(m_font, value, characterSize);
        return text.getLocalBounds().size.x;
    };

    float widestContent = textWidth(
        m_text.value, m_text.style.characterSize);
    for (const TextWidget& choice : m_choiceTexts)
    {
        widestContent = std::max(
            widestContent,
            textWidth(choice.value, choice.style.characterSize));
    }

    const float desiredWidth = std::clamp(
        widestContent + 320.0f,
        576.0f,
        1600.0f);
    m_panel.centerRepeatCountX = static_cast<std::size_t>(
        std::clamp(
            std::ceil((desiredWidth - 256.0f) / 64.0f),
            1.0f,
            21.0f));

    const float desiredHeight = m_choiceTexts.empty()
                                    ? 384.0f
                                    : 320.0f + 52.0f *
                                          static_cast<float>(
                                              m_choiceTexts.size());
    m_panel.centerRepeatCountY = static_cast<std::size_t>(
        std::clamp(
            std::ceil((desiredHeight - 256.0f) / 64.0f),
            1.0f,
            10.0f));
}

void SpeechBanner::place(
    sf::Vector2f viewTopLeft,
    sf::Vector2f viewSize)
{
    if (viewSize.x > 0.0f && viewSize.y > 0.0f)
    {
        m_viewTopLeft = viewTopLeft;
        m_viewSize = viewSize;
    }
    updateLayout();
}

void SpeechBanner::updateLayout()
{
    const float panelWidth =
        256.0f + 64.0f *
                     static_cast<float>(m_panel.centerRepeatCountX);
    const float panelHeight =
        256.0f + 64.0f *
                     static_cast<float>(m_panel.centerRepeatCountY);
    const sf::Vector2f anchor{
        m_viewTopLeft.x + m_viewSize.x * 0.5f,
        m_viewTopLeft.y + m_viewSize.y - panelHeight * 0.5f - 16.0f,
    };
    const float panelTop = anchor.y - panelHeight * 0.5f;
    const float panelBottom = anchor.y + panelHeight * 0.5f;
    const float panelRight = anchor.x + panelWidth * 0.5f;

    m_panel.layout.anchor = anchor;
    m_text.layout.size.x = std::max(panelWidth - 300.0f, 1.0f);
    m_text.layout.transform.anchor = m_choiceTexts.empty()
                                         ? anchor + sf::Vector2f{0.0f, -28.0f}
                                         : sf::Vector2f{anchor.x, panelTop + 120.0f};

    const float choiceStartY = panelTop + 190.0f;
    constexpr float choiceSpacing = 52.0f;
    for (std::size_t index = 0; index < m_choiceTexts.size(); ++index)
    {
        const sf::Vector2f choiceAnchor =
            {anchor.x,
             choiceStartY + choiceSpacing *
                                static_cast<float>(index)};
        m_choiceTexts[index].layout.size.x =
            std::max(panelWidth - 300.0f, 1.0f);
        m_choiceTexts[index].layout.transform.anchor = choiceAnchor;
        m_choiceButtons[index].setBounds(
            resolveRect(m_choiceTexts[index].layout));
        m_choiceButtons[index].setVisible(m_visible);
    }

    m_nextText.layout.transform.anchor =
        {panelRight - 112.0f, panelBottom - 104.0f};
    m_nextButton.setBounds(resolveRect(m_nextText.layout));
    m_closeVisual.layout.anchor = {
        panelRight - 96.0f,
        panelTop + 96.0f,
    };
    m_closeButton.setBounds(resolveRect(
        m_closeVisual.layout,
        {64.0f, 64.0f}));
}

void SpeechBanner::updatePointer(sf::Vector2f point)
{
    if (!acceptsInput())
    {
        return;
    }
    for (Button& button : m_choiceButtons)
    {
        button.updatePointer(point);
    }
    m_nextButton.updatePointer(point);
    m_closeButton.updatePointer(point);
}

bool SpeechBanner::pointerPressed(sf::Vector2f point)
{
    if (!acceptsInput())
    {
        return false;
    }
    if (m_closeButton.pointerPressed(point))
    {
        return true;
    }
    for (Button& button : m_choiceButtons)
    {
        if (button.pointerPressed(point))
        {
            return true;
        }
    }
    return m_nextButton.pointerPressed(point);
}

DialogueBannerAction SpeechBanner::pointerReleased(sf::Vector2f point)
{
    if (!acceptsInput())
    {
        return {};
    }
    const ButtonReleaseResult close =
        m_closeButton.pointerReleased(point);
    if (close.consumed)
    {
        return {
            true,
            close.activated ? DialogueBannerActionKind::Close
                            : DialogueBannerActionKind::None,
            std::nullopt,
        };
    }
    for (std::size_t index = 0; index < m_choiceButtons.size(); ++index)
    {
        const ButtonReleaseResult result =
            m_choiceButtons[index].pointerReleased(point);
        if (result.consumed)
        {
            return {
                true,
                result.activated ? DialogueBannerActionKind::Choice
                                 : DialogueBannerActionKind::None,
                result.activated
                    ? std::optional<std::size_t>{index}
                    : std::nullopt,
            };
        }
    }

    const ButtonReleaseResult next = m_nextButton.pointerReleased(point);
    return {
        next.consumed,
        next.activated ? DialogueBannerActionKind::Next
                       : DialogueBannerActionKind::None,
        std::nullopt,
    };
}

bool SpeechBanner::isPointerInteractive() const
{
    if (!acceptsInput())
    {
        return false;
    }
    if (m_nextButton.isHovered() || m_nextButton.isPressed() ||
        m_closeButton.isHovered() || m_closeButton.isPressed())
    {
        return true;
    }
    for (const Button& button : m_choiceButtons)
    {
        if (button.isHovered() || button.isPressed())
        {
            return true;
        }
    }
    return false;
}

bool SpeechBanner::blocksUnderlyingInput() const
{
    return m_visible;
}

bool SpeechBanner::acceptsInput() const
{
    return m_visible && !m_closing && m_transitionProgress >= 1.0f;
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
    const float panelProgress = m_closing
        ? 1.0f - easeInCubic(m_transitionProgress)
        : easeOutCubic(m_transitionProgress);
    const float contentProgress = m_closing
        ? 1.0f - easeInCubic(std::clamp(
              m_transitionProgress / 0.55f,
              0.0f,
              1.0f))
        : std::clamp(
              (m_transitionProgress - 0.45f) / 0.55f,
              0.0f,
              1.0f);
    NineSliceWidget panel = m_panel;
    panel.layout.scale = 0.86f + 0.14f * panelProgress;
    panel.layout.anchor.y += 24.0f * (1.0f - panelProgress);
    panel.tint = withOpacity(sf::Color::White, panelProgress);
    m_panelRenderer.draw(
        target,
        *banner.texture,
        *banner.skin,
        panel);
    TextWidget content = m_text;
    content.style.fillColor = withOpacity(
        content.style.fillColor,
        contentProgress);
    content.style.outlineColor = withOpacity(
        content.style.outlineColor,
        contentProgress);
    m_textRenderer.draw(target, m_font, content);

    for (std::size_t index = 0; index < m_choiceTexts.size(); ++index)
    {
        TextWidget choice = m_choiceTexts[index];
        choice.style.fillColor =
            withOpacity(
                m_buttonColors.color(m_choiceButtons[index].state()),
                contentProgress);
        choice.style.outlineColor = withOpacity(
            choice.style.outlineColor,
            contentProgress);
        m_textRenderer.draw(target, m_font, choice);
    }
    if (m_canAdvance)
    {
        TextWidget next = m_nextText;
        next.style.fillColor =
            withOpacity(
                m_buttonColors.color(m_nextButton.state()),
                contentProgress);
        next.style.outlineColor = withOpacity(
            next.style.outlineColor,
            contentProgress);
        m_textRenderer.draw(target, m_font, next);
    }
    if (m_canClose)
    {
        const SpriteAssetView close = assets.sprite(m_closeVisual.skin);
        if (close)
        {
            SpriteWidget visual = m_closeVisual;
            visual.tint = m_closebuttonColor.color(m_closeButton.state());
            visual.tint = withOpacity(visual.tint, contentProgress);
            m_spriteRenderer.draw(
                target,
                *close.texture,
                *close.skin,
                visual);
        }
    }
}
}
