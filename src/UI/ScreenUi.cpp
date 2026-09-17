#include "ScreenUi.hpp"

#include <SFML/Window/Mouse.hpp>

#include <iostream>
#include <utility>

namespace UI
{
bool ScreenUi::initialize(sf::RenderWindow& window)
{
    m_initialized = false;

    if (!m_assets.loadMouseCursor(SkinId::Cursor01) ||
        !m_assets.loadMouseCursor(SkinId::Cursor02) ||
        !m_assets.loadMouseCursor(SkinId::Cursor03) ||
        !m_assets.loadMouseCursor(SkinId::AttackOrderIcon) ||
        !m_assets.loadMouseCursor(SkinId::DefenceOrderIcon) ||
        !m_assets.loadSprite(SkinId::Icon09))
    {
        std::cerr << "[ScreenUi] Required asset is missing\n";
        return false;
    }

    const MouseCursorAssetView cursor =
        m_assets.mouseCursor(SkinId::Cursor01);
    if (!cursor)
    {
        return false;
    }

    m_mouseCursor.configure(*cursor.texture, *cursor.skin);
    m_gameplayCloseVisual = {
        SkinId::Icon09,
        {{}, {1.0f, 0.0f}, 1.0f},
        sf::Color::White,
    };
    if (!m_mainMenu.initialize(m_assets))
    {
        return false;
    }
    if (!m_resourceHud.initialize(m_assets))
    {
        return false;
    }
    if (!m_armyRosterHud.initialize(m_assets))
    {
        return false;
    }
    if (!m_speechBanner.initialize(m_assets))
    {
        return false;
    }

    window.setMouseCursorVisible(false);
    m_initialized = true;
    update(window);
    return true;
}

void ScreenUi::setScene(ScreenUiScene scene)
{
    m_scene = scene;
    m_worldPointerInteractive = false;
    if (scene != ScreenUiScene::Gameplay)
    {
        m_speechBanner.hide();
    }
}

void ScreenUi::setWorldPointerInteractive(bool interactive)
{
    m_worldPointerInteractive = interactive;
}

void ScreenUi::setResourceModel(ResourceHudModel model)
{
    m_resourceHud.setModel(model);
}

void ScreenUi::setArmyRoster(std::vector<ArmyRosterItemModel> model)
{
    m_armyRosterHud.setModel(std::move(model));
}

void ScreenUi::setCommandCursor(CommandCursorMode mode)
{
    m_commandCursorMode = mode;
}

void ScreenUi::showDialogue(DialogueBannerModel model)
{
    if (m_scene == ScreenUiScene::Gameplay)
    {
        m_speechBanner.show(std::move(model));
    }
}

void ScreenUi::hideDialogue()
{
    m_speechBanner.hide();
}

ScreenUiEventResult ScreenUi::handleEvent(
    const sf::Event& event,
    const sf::RenderWindow& window,
    bool additiveSelection)
{
    if (!m_initialized)
    {
        return {ScreenUiEventAction::Ignored};
    }

    if (const auto* pressed =
            event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (pressed->button != sf::Mouse::Button::Left)
        {
            return {ScreenUiEventAction::Ignored};
        }

        const sf::Vector2f point =
            uiPosition(window, pressed->position);
        const bool dialogueModal =
            m_speechBanner.blocksUnderlyingInput();
        bool consumed = false;
        if (m_scene == ScreenUiScene::MainMenu)
        {
            consumed = m_mainMenu.pointerPressed(point);
        }
        else if (dialogueModal)
        {
            (void)m_speechBanner.pointerPressed(point);
            consumed = true;
        }
        else
        {
            consumed = m_armyRosterHud.pointerPressed(point) ||
                       m_gameplayCloseButton.pointerPressed(point);
        }
        return consumed
                   ? ScreenUiEventResult{ScreenUiEventAction::Consumed}
                   : ScreenUiEventResult{ScreenUiEventAction::Ignored};
    }

    if (const auto* released =
            event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (released->button != sf::Mouse::Button::Left)
        {
            return {ScreenUiEventAction::Ignored};
        }

        const sf::Vector2f point =
            uiPosition(window, released->position);
        if (m_scene == ScreenUiScene::MainMenu)
        {
            const MainMenuEventResult result =
                m_mainMenu.pointerReleased(point);
            if (result.action == MainMenuAction::PlayRequested)
            {
                return {ScreenUiEventAction::PlayRequested};
            }
            if (result.action == MainMenuAction::QuitRequested)
            {
                return {ScreenUiEventAction::QuitRequested};
            }
            return result.consumed
                       ? ScreenUiEventResult{ScreenUiEventAction::Consumed}
                       : ScreenUiEventResult{ScreenUiEventAction::Ignored};
        }

        const DialogueBannerAction dialogueAction =
            m_speechBanner.pointerReleased(point);
        if (dialogueAction.consumed)
        {
            if (dialogueAction.kind == DialogueBannerActionKind::Next)
            {
                return {ScreenUiEventAction::DialogueNextRequested};
            }
            if (dialogueAction.kind == DialogueBannerActionKind::Choice)
            {
                return {
                    ScreenUiEventAction::DialogueChoiceRequested,
                    dialogueAction.choiceIndex,
                };
            }
            if (dialogueAction.kind == DialogueBannerActionKind::Close)
            {
                return {ScreenUiEventAction::DialogueCloseRequested};
            }
            return {ScreenUiEventAction::Consumed};
        }
        if (m_speechBanner.blocksUnderlyingInput())
        {
            return {ScreenUiEventAction::Consumed};
        }

        const ArmyRosterHudAction armyAction =
            m_armyRosterHud.pointerReleased(point, additiveSelection);
        if (armyAction.consumed)
        {
            return armyAction.selection.entity
                       ? ScreenUiEventResult{
                             ScreenUiEventAction::ArmySelectionRequested,
                             std::nullopt,
                             armyAction.selection}
                       : ScreenUiEventResult{
                             ScreenUiEventAction::Consumed};
        }

        const ButtonReleaseResult result =
            m_gameplayCloseButton.pointerReleased(point);
        if (result.activated)
        {
            return {ScreenUiEventAction::ReturnToMainMenuRequested};
        }
        return result.consumed
                   ? ScreenUiEventResult{ScreenUiEventAction::Consumed}
                   : ScreenUiEventResult{ScreenUiEventAction::Ignored};
    }

    return {ScreenUiEventAction::Ignored};
}

void ScreenUi::update(const sf::RenderWindow& window, float dt)
{
    if (!m_initialized)
    {
        return;
    }

    fitToWindow(window.getSize());
    m_speechBanner.update(dt);
    const sf::Vector2f viewTopLeft =
        m_view.getCenter() - m_view.getSize() * 0.5f;
    m_resourceHud.setViewTopLeft(viewTopLeft);
    m_armyRosterHud.place(viewTopLeft, m_view.getSize());
    m_speechBanner.place(viewTopLeft, m_view.getSize());
    constexpr float padding = 8.0f;
    m_gameplayCloseVisual.layout.anchor = {
        viewTopLeft.x + m_view.getSize().x - padding,
        viewTopLeft.y + padding,
    };
    const SpriteAssetView close =
        m_assets.sprite(m_gameplayCloseVisual.skin);
    if (close)
    {
        m_gameplayCloseButton.setBounds(resolveRect(
            m_gameplayCloseVisual.layout,
            {
                static_cast<float>(close.skin->sourceRect.size.x),
                static_cast<float>(close.skin->sourceRect.size.y),
            }));
    }

    const sf::Vector2f pointer =
        uiPosition(window, sf::Mouse::getPosition(window));
    if (m_scene == ScreenUiScene::MainMenu)
    {
        m_mainMenu.updatePointer(pointer);
    }
    else
    {
        m_speechBanner.updatePointer(pointer);
        if (!m_speechBanner.blocksUnderlyingInput())
        {
            m_armyRosterHud.updatePointer(pointer);
            m_gameplayCloseButton.updatePointer(pointer);
        }
    }

    const bool screenControlInteractive =
        m_scene == ScreenUiScene::MainMenu
            ? m_mainMenu.isPointerInteractive()
            : m_speechBanner.blocksUnderlyingInput()
                  ? m_speechBanner.isPointerInteractive()
                  : m_gameplayCloseButton.isHovered() ||
                        m_gameplayCloseButton.isPressed() ||
                        m_armyRosterHud.isPointerInteractive();
    const bool interactive =
        screenControlInteractive || m_worldPointerInteractive;
    SkinId cursorSkin = interactive
                            ? SkinId::Cursor02
                            : SkinId::Cursor01;
    // A contextual order cursor owns a valid world target, but ordinary UI
    // buttons keep their regular hover cursor.
    if (!screenControlInteractive &&
        m_scene == ScreenUiScene::Gameplay &&
        !m_speechBanner.blocksUnderlyingInput())
    {
        if (m_commandCursorMode == CommandCursorMode::Attack)
        {
            cursorSkin = SkinId::AttackOrderIcon;
        }
        else if (m_commandCursorMode == CommandCursorMode::Defence)
        {
            cursorSkin = SkinId::DefenceOrderIcon;
        }
        else if (m_commandCursorMode == CommandCursorMode::MoveAllowed)
        {
            cursorSkin = SkinId::Cursor02;
        }
        else if (m_commandCursorMode == CommandCursorMode::MoveBlocked)
        {
            cursorSkin = SkinId::Cursor03;
        }
    }
    if (cursorSkin != m_activeCursorSkin)
    {
        const MouseCursorAssetView cursor =
            m_assets.mouseCursor(cursorSkin);
        if (cursor)
        {
            m_mouseCursor.configure(*cursor.texture, *cursor.skin);
            m_activeCursorSkin = cursorSkin;
        }
    }
    m_mouseCursor.setPosition(pointer);
}

void ScreenUi::draw(sf::RenderTarget& target) const
{
    if (!m_initialized)
    {
        return;
    }

    if (m_scene == ScreenUiScene::MainMenu)
    {
        m_mainMenu.draw(target, m_assets);
    }
    else
    {
        m_resourceHud.draw(target, m_assets);
        m_armyRosterHud.draw(target, m_assets);
        m_speechBanner.draw(target, m_assets);

        const SpriteAssetView close =
            m_assets.sprite(m_gameplayCloseVisual.skin);
        if (close)
        {
            SpriteWidget visual = m_gameplayCloseVisual;
            visual.tint =
                m_buttonColors.color(m_gameplayCloseButton.state());
            m_spriteRenderer.draw(
                target,
                *close.texture,
                *close.skin,
                visual);
        }
    }
    m_mouseCursor.draw(target);
}

sf::Vector2f ScreenUi::uiPosition(
    const sf::RenderWindow& window,
    sf::Vector2i pixelPosition) const
{
    return window.mapPixelToCoords(
        pixelPosition,
        m_view);
}

void ScreenUi::fitToWindow(sf::Vector2u windowSize)
{
    if (windowSize.x == 0 || windowSize.y == 0)
    {
        return;
    }

    constexpr float logicalAspect = 1920.0f / 1080.0f;
    const float windowAspect =
        static_cast<float>(windowSize.x) /
        static_cast<float>(windowSize.y);
    sf::FloatRect viewport{{0.0f, 0.0f}, {1.0f, 1.0f}};
    if (windowAspect > logicalAspect)
    {
        viewport.size.x = logicalAspect / windowAspect;
        viewport.position.x = (1.0f - viewport.size.x) * 0.5f;
    }
    else if (windowAspect < logicalAspect)
    {
        viewport.size.y = windowAspect / logicalAspect;
        viewport.position.y = (1.0f - viewport.size.y) * 0.5f;
    }
    m_view.setViewport(viewport);
}

const sf::View& ScreenUi::view() const
{
    return m_view;
}
}
