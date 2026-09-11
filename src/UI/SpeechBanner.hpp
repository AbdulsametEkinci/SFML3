#pragma once

#include "Button.hpp"
#include "ButtonVisual.hpp"
#include "NineSlice.hpp"
#include "SpriteWidget.hpp"
#include "Text.hpp"
#include "UiAssets.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

#include <string>

namespace UI
{
// Screen-space presentation for authored speech. The nine-slice renderer
// batches every panel patch into one vertex-array draw call.
class SpeechBanner
{
public:
    [[nodiscard]] bool initialize(UiAssets& assets);
    void show(std::string text);
    void hide();
    void place(sf::Vector2f viewTopLeft, sf::Vector2f viewSize);
    void updatePointer(sf::Vector2f point);
    [[nodiscard]] bool pointerPressed(sf::Vector2f point);
    [[nodiscard]] ButtonReleaseResult pointerReleased(sf::Vector2f point);
    [[nodiscard]] bool isPointerInteractive() const;
    void draw(sf::RenderTarget& target, const UiAssets& assets) const;

private:
    NineSliceWidget m_panel{
        SkinId::Banner,
        {{}, {0.5f, 0.5f}, 1.0f},
        12,
        1,
    };
    TextWidget m_text{
        "",
        {{{}, {0.5f, 0.5f}, 1.0f}, {720.0f, 96.0f}},
        {34, sf::Color(54, 45, 43), sf::Color(236, 211, 153), 1.0f},
        {16.0f, 8.0f},
    };
    SpriteWidget m_closeVisual{
        SkinId::Icon09,
        {{}, {0.5f, 0.5f}, 1.0f},
        sf::Color::White,
    };
    Button m_closeButton;
    ButtonColorPalette m_buttonColors;
    NineSliceRenderer m_panelRenderer;
    SpriteWidgetRenderer m_spriteRenderer;
    TextRenderer m_textRenderer;
    sf::Font m_font;
    bool m_visible = false;
    bool m_initialized = false;
};
}
