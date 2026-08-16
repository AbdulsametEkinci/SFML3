#include "src/Core/GameManager.hpp"
#include "src/Map/LdtkWorldLoader.hpp"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <optional>
#include <string>

namespace
{
sf::Vector2f keyboardInput()
{
    sf::Vector2f input;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
    {
        input.x -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
    {
        input.x += 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))
    {
        input.y -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))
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
        MapRuntime map;
        HeroSpawn heroSpawn;
        return LdtkWorldLoader{}.loadFromFile("Assets/map.ldtk", map, heroSpawn) ? 0 : 1;
    }
    GameManager game;
    if (!game.initialize())
    {
        return 1;
    }

    sf::ContextSettings contextSettings;
    contextSettings.stencilBits = 8;
    sf::RenderWindow window(
        sf::VideoMode({1920, 1080}),
        "SFML3 Level Render",
        sf::Style::Default,
        sf::State::Windowed,
        contextSettings);
    window.setFramerateLimit(120);
    window.setView(
        sf::View(
            sf::FloatRect(
                {0.0f, 0.0f},
                {
                    static_cast<float>(game.scenePixelWidth()),
                    static_cast<float>(game.scenePixelHeight()),
                })));

    sf::Clock clock;
    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            game.handleEvent(*event, window);
        }

        const float dt = std::min(clock.restart().asSeconds(), 0.05f);
        game.update(dt, keyboardInput());

        window.clear(sf::Color(64, 70, 91));
        game.render(window);
        window.display();
    }
    return 0;
}
