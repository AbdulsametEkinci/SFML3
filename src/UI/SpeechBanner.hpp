#pragma once

#include "Button.hpp"
#include "ButtonVisual.hpp"
#include "NineSlice.hpp"
#include "SpriteWidget.hpp"
#include "Text.hpp"
#include "UiAssets.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace UI
{
struct DialogueBannerModel
{
    std::string text;
    std::vector<std::string> choices;
    bool canAdvance = true;
    bool canClose = false;
};

enum class DialogueBannerActionKind
{
    None,
    Next,
    Choice,
    Close,
};

struct DialogueBannerAction
{
    bool consumed = false;
    DialogueBannerActionKind kind = DialogueBannerActionKind::None;
    std::optional<std::size_t> choiceIndex;
};

// Composite screen-space prefab: one batched nine-slice image, content text,
// dynamic choice buttons and a bottom-right Next button.
class SpeechBanner
{
public:
    [[nodiscard]] bool initialize(UiAssets& assets);
    void show(DialogueBannerModel model);
    void hide();
    void update(float dt);
    void place(sf::Vector2f viewTopLeft, sf::Vector2f viewSize);
    void updatePointer(sf::Vector2f point);
    [[nodiscard]] bool pointerPressed(sf::Vector2f point);
    [[nodiscard]] DialogueBannerAction pointerReleased(sf::Vector2f point);
    [[nodiscard]] bool isPointerInteractive() const;
    [[nodiscard]] bool blocksUnderlyingInput() const;
    void draw(sf::RenderTarget& target, const UiAssets& assets) const;

private:
    void rebuildChoiceControls();
    void resizeToContent();
    void updateLayout();
    [[nodiscard]] bool acceptsInput() const;
    void finishHide();

    NineSliceWidget m_panel{
        SkinId::Banner,
        {{}, {0.5f, 0.5f}, 1.0f},
        5,
        2,
    };
    TextWidget m_text{
        "",
        {{{}, {0.5f, 0.5f}, 1.0f}, {720.0f, 72.0f}},
        {34, sf::Color(54, 45, 43), sf::Color(236, 211, 153), 1.0f},
        {16.0f, 8.0f},
    };
    TextWidget m_nextText{
        "Next",
        {{{}, {0.5f, 0.5f}, 1.0f}, {128.0f, 48.0f}},
        {30, sf::Color(54, 45, 43), sf::Color(236, 211, 153), 1.0f},
        {8.0f, 4.0f},
    };
    SpriteWidget m_closeVisual{
        SkinId::Icon09,
        {{}, {0.5f, 0.5f}, 1.0f},
        sf::Color::White,
    };
    std::vector<std::string> m_choiceValues;
    std::vector<Button> m_choiceButtons;
    std::vector<TextWidget> m_choiceTexts;
    Button m_nextButton;
    Button m_closeButton;
    ButtonColorPalette m_closebuttonColor{};
    ButtonColorPalette m_buttonColors{
        sf::Color(54, 45, 43),
        sf::Color(154, 88, 32),
        sf::Color(103, 65, 42),
        sf::Color(110, 100, 90, 140),
    };
    NineSliceRenderer m_panelRenderer;
    SpriteWidgetRenderer m_spriteRenderer;
    TextRenderer m_textRenderer;
    sf::Font m_font;
    sf::Vector2f m_viewTopLeft;
    sf::Vector2f m_viewSize{1920.0f, 1080.0f};
    bool m_canAdvance = false;
    bool m_canClose = false;
    bool m_visible = false;
    bool m_initialized = false;
    float m_transitionProgress = 1.0f;
    bool m_closing = false;
};
}
