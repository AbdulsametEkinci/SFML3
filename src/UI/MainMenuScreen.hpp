#pragma once

#include "Button.hpp"
#include "ButtonVisual.hpp"
#include "HorizontalThreeSlice.hpp"
#include "NineSlice.hpp"
#include "SpriteWidget.hpp"
#include "Text.hpp"
#include "UiAssets.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

namespace UI
{
enum class MainMenuAction
{
    None,
    PlayRequested,
    QuitRequested,
};

struct MainMenuEventResult
{
    bool consumed = false;
    MainMenuAction action = MainMenuAction::None;
};

class MainMenuScreen
{
public:
    [[nodiscard]] bool initialize(
        UiAssets& assets);

    void updatePointer(sf::Vector2f point);
    [[nodiscard]] bool isPointerInteractive() const;
    [[nodiscard]] bool pointerPressed(sf::Vector2f point);
    [[nodiscard]] MainMenuEventResult pointerReleased(sf::Vector2f point);

    void draw(
        sf::RenderTarget& target,
        const UiAssets& assets) const;

private:
    sf::Font m_font;
    Button m_playButton;
    Button m_closeButton;
    Button m_musicButton;
    NineSliceRenderer m_nineSliceRenderer;
    HorizontalThreeSliceRenderer m_threeSliceRenderer;
    SpriteWidgetRenderer m_spriteRenderer;
    TextRenderer m_textRenderer;
    ButtonColorPalette m_buttonColors;
    bool m_initialized = false;
};
}
