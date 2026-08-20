#pragma once

#include "ApplicationController.hpp"
#include "../Core/GameManager.hpp"
#include "../Input/SfmlInputAdapter.hpp"
#include "../Rendering/WorldCamera.hpp"
#include "../UI/ScreenUi.hpp"

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>

namespace Application
{
class GameApplication
{
public:
    [[nodiscard]] int run();

private:
    [[nodiscard]] bool initialize();
    void processEvents();
    [[nodiscard]] bool handleUiResult(UI::ScreenUiEventResult result);
    void apply(ApplicationAction action);
    void synchronizeScene(ApplicationState state);
    void update(float dt);
    void render();

    ApplicationController m_controller;
    Input::SfmlInputAdapter m_input;
    GameManager m_game;
    Rendering::WorldCamera m_camera;
    UI::ScreenUi m_screenUi;
    sf::RenderWindow m_window;
    sf::Clock m_clock;
};
}
