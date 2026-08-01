#include "src/Core/GameManager.hpp"
#include "src/Map/LdtkWorldLoader.hpp"
#include "tests/RenderPlannerTests.hpp"
#include "tests/TraversalSystemTests.hpp"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <optional>
#include <string>

int main(int argc, char** argv)
{
    if (argc > 1 && std::string(argv[1]) == "--validate-map")
    {
        MapRuntime map;
        HeroSpawn heroSpawn;
        LdtkWorldLoader loader;
        return loader.loadFromFile("Assets/map.ldtk", map, heroSpawn) ? 0 : 1;
    }

    if (argc > 1 && std::string(argv[1]) == "--validate-runtime")
    {
        GameManager game;
        if (!game.initialize())
        {
            return 1;
        }

        sf::RenderTexture validationTarget({1920, 1080});
        validationTarget.clear(sf::Color(64, 70, 91));
        game.render(validationTarget);
        validationTarget.display();
        return 0;
    }

    if (argc > 1 && std::string(argv[1]) == "--validate-render")
    {
        return runRenderPlannerTests() ? 0 : 1;
    }

    if (argc > 1 && std::string(argv[1]) == "--validate-traversal")
    {
        return runTraversalSystemTests() ? 0 : 1;
    }

    sf::RenderWindow window(sf::VideoMode({1920, 1080}), "LDtk IntGrid Runtime");
    window.setFramerateLimit(240);

    GameManager game;
    if (!game.initialize())
    {
        return 1;
    }

    sf::Clock clock;
    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            game.handleEvent(*event, window);
        }

        const float dt = std::min(clock.restart().asSeconds(), 0.05f);
        game.update(dt);

        window.clear(sf::Color(64, 70, 91));
        game.render(window);
        window.display();
    }

    return 0;
}
