#include "ScreenUi.hpp"

#include <SFML/Window/Mouse.hpp>

#include <iostream>

namespace UI
{
bool ScreenUi::initialize(sf::RenderWindow& window)
{
    m_initialized = false;

    const MouseCursorSkin* cursorSkin =
        m_skins.findMouseCursor(SkinId::Cursor01);
    const SpriteSkin* buttonSkin =
        m_skins.findSprite(SkinId::Icon09);
    if (!cursorSkin || !buttonSkin)
    {
        std::cerr << "[ScreenUi] Required skin is missing\n";
        return false;
    }
    if (!m_textures.load(cursorSkin->texturePath) ||
        !m_textures.load(buttonSkin->texturePath))
    {
        return false;
    }

    const sf::Texture* cursorTexture =
        m_textures.find(cursorSkin->texturePath);
    const sf::Texture* buttonTexture =
        m_textures.find(buttonSkin->texturePath);
    if (!cursorTexture || !buttonTexture)
    {
        return false;
    }

    m_mouseCursor.configure(*cursorTexture, *cursorSkin);
    m_testButton.configure(*buttonTexture, *buttonSkin);
    m_testButton.setPivot({1.0f, 0.0f});
    m_testButton.setScale(1.0f);

    window.setMouseCursorVisible(false);
    m_initialized = true;
    update(window);
    return true;
}

ScreenUiEventResult ScreenUi::handleEvent(
    const sf::Event& event,
    const sf::RenderWindow& window)
{
    if (!m_initialized)
    {
        return ScreenUiEventResult::Ignored;
    }

    if (const auto* pressed =
            event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (pressed->button != sf::Mouse::Button::Left)
        {
            return ScreenUiEventResult::Ignored;
        }

        return m_testButton.pointerPressed(
                   uiPosition(window, pressed->position))
                   ? ScreenUiEventResult::Consumed
                   : ScreenUiEventResult::Ignored;
    }

    if (const auto* released =
            event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (released->button != sf::Mouse::Button::Left)
        {
            return ScreenUiEventResult::Ignored;
        }

        const ButtonReleaseResult result =
            m_testButton.pointerReleased(
                uiPosition(window, released->position));
        if (result.activated)
        {
            return ScreenUiEventResult::QuitRequested;
        }
        return result.consumed
                   ? ScreenUiEventResult::Consumed
                   : ScreenUiEventResult::Ignored;
    }

    return ScreenUiEventResult::Ignored;
}

void ScreenUi::update(const sf::RenderWindow& window)
{
    if (!m_initialized)
    {
        return;
    }

    const sf::View& view = window.getDefaultView();
    const sf::Vector2f viewTopLeft =
        view.getCenter() - view.getSize() * 0.5f;
    constexpr float padding = 8.0f;
    m_testButton.setAnchor({
        viewTopLeft.x + view.getSize().x - padding,
        viewTopLeft.y + padding,
    });

    const sf::Vector2f pointer =
        uiPosition(window, sf::Mouse::getPosition(window));
    m_testButton.updatePointer(pointer);
    m_mouseCursor.setPosition(pointer);
}

void ScreenUi::draw(sf::RenderTarget& target) const
{
    if (!m_initialized)
    {
        return;
    }

    m_testButton.draw(target);
    m_mouseCursor.draw(target);
}

sf::Vector2f ScreenUi::uiPosition(
    const sf::RenderWindow& window,
    sf::Vector2i pixelPosition)
{
    return window.mapPixelToCoords(
        pixelPosition,
        window.getDefaultView());
}
}
