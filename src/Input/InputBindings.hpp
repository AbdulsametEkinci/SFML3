#pragma once

#include <SFML/Window/Keyboard.hpp>

#include <array>

namespace Input
{
struct MovementBindings
{
    sf::Keyboard::Key left;
    sf::Keyboard::Key right;
    sf::Keyboard::Key up;
    sf::Keyboard::Key down;
};

struct InputBindings
{
    MovementBindings primaryMovement{
        sf::Keyboard::Key::A,
        sf::Keyboard::Key::D,
        sf::Keyboard::Key::W,
        sf::Keyboard::Key::S,
    };
    MovementBindings debugUnitMovement{
        sf::Keyboard::Key::Left,
        sf::Keyboard::Key::Right,
        sf::Keyboard::Key::Up,
        sf::Keyboard::Key::Down,
    };
    MovementBindings archerMovement{
        sf::Keyboard::Key::H,
        sf::Keyboard::Key::K,
        sf::Keyboard::Key::U,
        sf::Keyboard::Key::J,
    };
    sf::Keyboard::Key primaryAttack = sf::Keyboard::Key::F;
    sf::Keyboard::Key primaryDefend = sf::Keyboard::Key::R;
    sf::Keyboard::Key primaryInteract = sf::Keyboard::Key::Space;
    sf::Keyboard::Key debugUnitAttack = sf::Keyboard::Key::L;
    sf::Keyboard::Key debugUnitDefend = sf::Keyboard::Key::P;
    sf::Keyboard::Key archerAttack = sf::Keyboard::Key::O;
    sf::Keyboard::Key toggleDebug = sf::Keyboard::Key::F3;
    sf::Keyboard::Key quit = sf::Keyboard::Key::Escape;
    std::array<sf::Keyboard::Key, 3> primaryLevelOverrides{
        sf::Keyboard::Key::Num1,
        sf::Keyboard::Key::Num2,
        sf::Keyboard::Key::Num3,
    };
    std::array<sf::Keyboard::Key, 3> alternatePrimaryLevelOverrides{
        sf::Keyboard::Key::Numpad1,
        sf::Keyboard::Key::Numpad2,
        sf::Keyboard::Key::Numpad3,
    };
};
}
