#pragma once

#include "Button.hpp"
#include "MouseCursor.hpp"
#include "UiSkinRegistry.hpp"
#include "UiTextureCache.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>

namespace UI
{
enum class ScreenUiEventResult
{
    Ignored,
    Consumed,
    QuitRequested,
};

class ScreenUi
{
public:
    [[nodiscard]] bool initialize(sf::RenderWindow& window);

    [[nodiscard]] ScreenUiEventResult handleEvent(
        const sf::Event& event,
        const sf::RenderWindow& window);
    void update(const sf::RenderWindow& window);
    void draw(sf::RenderTarget& target) const;

private:
    [[nodiscard]] static sf::Vector2f uiPosition(
        const sf::RenderWindow& window,
        sf::Vector2i pixelPosition);

    UiSkinRegistry m_skins;
    UiTextureCache m_textures;
    Button m_testButton;
    MouseCursor m_mouseCursor;
    bool m_initialized = false;
};
}
