#include "src/Core/GameManager.hpp"
#include "src/Map/LdtkWorldLoader.hpp"
#include "src/UI/ScreenUi.hpp"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <iostream>
#include <optional>
#include <string>

namespace
{
constexpr unsigned int windowWidth = 1280;
constexpr unsigned int windowHeight = 720;

sf::Vector2f heroKeyboardInput()
{
    sf::Vector2f input;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
    {
        input.x -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
    {
        input.x += 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))
    {
        input.y -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))
    {
        input.y += 1.0f;
    }
    return input;
}

sf::Vector2f lancerKeyboardInput()
{
    sf::Vector2f input;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
    {
        input.x -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
    {
        input.x += 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))
    {
        input.y -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))
    {
        input.y += 1.0f;
    }
    return input;
}
}

int main(int argc, char** argv)
{
    const std::string command = argc > 1 ? argv[1] : "";
    if (command == "--validate-map")
    {
        LdtkProjectSource projectSource;
        MapRuntime map;
        HeroSpawn heroSpawn;
        if (!LdtkProjectLoader{}.loadFromFile(
                "Assets/map.ldtk",
                projectSource))
        {
            return 1;
        }
        return LdtkWorldLoader{}.build(
                   projectSource,
                   map,
                   heroSpawn)
                   ? 0
                   : 1;
    }
    GameManager game;
    if (!game.initialize())
    {
        return 1;
    }

    sf::ContextSettings contextSettings;
    contextSettings.stencilBits = 8;
    sf::RenderWindow window(
        sf::VideoMode({windowWidth, windowHeight}),
        "SFML3 Level Render",
        sf::Style::Default,
        sf::State::Windowed,
        contextSettings);
    // window.setFramerateLimit(144);
    const sf::View worldView(
        sf::FloatRect(
            {0.0f, 0.0f},
            {
                static_cast<float>(game.scenePixelWidth()),
                static_cast<float>(game.scenePixelHeight()),
            }));

    UI::ScreenUi screenUi;
    if (!screenUi.initialize(window))
    {
        std::cerr << "[main] Screen UI could not be initialized; "
                     "the native cursor will remain active\n";
    }

    sf::Clock clock;
    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            const UI::ScreenUiEventResult uiResult =
                screenUi.handleEvent(*event, window);
            if (uiResult == UI::ScreenUiEventResult::QuitRequested)
            {
                window.close();
                continue;
            }
            if (uiResult == UI::ScreenUiEventResult::Consumed)
            {
                continue;
            }

            game.handleEvent(*event, window);
        }

        if (!window.isOpen())
        {
            break;
        }

        const float dt = std::min(clock.restart().asSeconds(), 0.05f);
        game.update(dt, heroKeyboardInput(), lancerKeyboardInput());

        screenUi.update(window);

        window.clear(sf::Color(64, 70, 91));
        window.setView(worldView);
        game.render(window);

        window.setView(window.getDefaultView());
        screenUi.draw(window);

        window.display();
    }
    return 0;
}
