#pragma once

#include "Button.hpp"
#include "ButtonVisual.hpp"
#include "MainMenuScreen.hpp"
#include "MouseCursor.hpp"
#include "ResourceHud.hpp"
#include "SpriteWidget.hpp"
#include "SpeechBanner.hpp"
#include "UiAssets.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/Event.hpp>

namespace UI
{
enum class ScreenUiScene
{
    MainMenu,
    Gameplay,
};

enum class ScreenUiEventAction
{
    Ignored,
    Consumed,
    PlayRequested,
    ReturnToMainMenuRequested,
    QuitRequested,
    DialogueNextRequested,
    DialogueChoiceRequested,
    DialogueCloseRequested,
};

struct ScreenUiEventResult
{
    ScreenUiEventAction action = ScreenUiEventAction::Ignored;
    std::optional<std::size_t> choiceIndex;
};

class ScreenUi
{
public:
    [[nodiscard]] bool initialize(sf::RenderWindow& window);
    void setScene(ScreenUiScene scene);
    void setWorldPointerInteractive(bool interactive);
    void setResourceModel(ResourceHudModel model);
    void showDialogue(DialogueBannerModel model);
    void hideDialogue();

    [[nodiscard]] ScreenUiEventResult handleEvent(
        const sf::Event& event,
        const sf::RenderWindow& window);
    void update(const sf::RenderWindow& window, float dt = 0.0f);
    void draw(sf::RenderTarget& target) const;
    [[nodiscard]] const sf::View& view() const;

private:
    [[nodiscard]] sf::Vector2f uiPosition(
        const sf::RenderWindow& window,
        sf::Vector2i pixelPosition) const;
    void fitToWindow(sf::Vector2u windowSize);

    UiAssets m_assets;
    MainMenuScreen m_mainMenu;
    ResourceHud m_resourceHud;
    SpeechBanner m_speechBanner;
    Button m_gameplayCloseButton;
    SpriteWidget m_gameplayCloseVisual;
    SpriteWidgetRenderer m_spriteRenderer;
    ButtonColorPalette m_buttonColors;
    MouseCursor m_mouseCursor;
    SkinId m_activeCursorSkin = SkinId::Cursor01;
    sf::View m_view{
        sf::FloatRect({0.0f, 0.0f}, {1920.0f, 1080.0f})};
    ScreenUiScene m_scene = ScreenUiScene::MainMenu;
    bool m_worldPointerInteractive = false;
    bool m_initialized = false;
};
}
