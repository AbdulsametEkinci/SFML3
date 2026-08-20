#include "src/Core/ApplicationState.hpp"
#include "src/Core/GameManager.hpp"
#include "src/Map/LdtkWorldLoader.hpp"
#include "src/Rendering/WorldCamera.hpp"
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
    Rendering::WorldCamera camera;
    camera.setWorldBounds(
        {
            {0.0f, 0.0f},
            {
                static_cast<float>(game.scenePixelWidth()),
                static_cast<float>(game.scenePixelHeight()),
            },
        });
    camera.snapTo(game.cameraFocusPosition());
    camera.fitToWindow(window.getSize());
    window.setView(camera.view());

    UI::ScreenUi screenUi;
    if (!screenUi.initialize(window))
    {
        std::cerr << "[main] Screen UI could not be initialized; "
                     "the native cursor will remain active\n";
    }
    ApplicationState applicationState = ApplicationState::MainMenu;
    screenUi.setScene(UI::ScreenUiScene::MainMenu);

    sf::Clock clock;
    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
                continue;
            }

            const UI::ScreenUiEventResult uiResult =
                screenUi.handleEvent(*event, window);
            if (uiResult == UI::ScreenUiEventResult::PlayRequested)
            {
                applicationState = ApplicationState::Gameplay;
                screenUi.setScene(UI::ScreenUiScene::Gameplay);
                camera.snapTo(game.cameraFocusPosition());
                clock.restart();
                continue;
            }
            if (uiResult ==
                UI::ScreenUiEventResult::ReturnToMainMenuRequested)
            {
                applicationState = ApplicationState::MainMenu;
                screenUi.setScene(UI::ScreenUiScene::MainMenu);
                clock.restart();
                continue;
            }
            if (uiResult == UI::ScreenUiEventResult::QuitRequested)
            {
                window.close();
                continue;
            }
            if (uiResult == UI::ScreenUiEventResult::Consumed)
            {
                continue;
            }

            if (applicationState == ApplicationState::Gameplay)
            {
                game.handleEvent(*event, window);
            }
        }

        if (!window.isOpen())
        {
            break;
        }

        const float dt = std::min(clock.restart().asSeconds(), 0.05f);
        if (applicationState == ApplicationState::Gameplay)
        {
            game.update(dt, heroKeyboardInput(), lancerKeyboardInput());

            // Presentation follows gameplay, matching a Unity LateUpdate camera.
            camera.update(game.cameraFocusPosition(), dt);
            camera.fitToWindow(window.getSize());
        }
        screenUi.update(window);

        window.clear(sf::Color(64, 70, 91));
        if (applicationState == ApplicationState::Gameplay)
        {
            window.setView(camera.view());
            game.render(window);
        }

        window.setView(screenUi.view());
        screenUi.draw(window);

        window.display();
    }
    return 0;
}
