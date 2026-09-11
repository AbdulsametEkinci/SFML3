#pragma once

#include "ApplicationController.hpp"
#include "../Core/GameManager.hpp"
#include "../Input/SfmlInputAdapter.hpp"
#include "../Rendering/WorldCamera.hpp"
#include "../UI/ScreenUi.hpp"

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>

#include <filesystem>

namespace Application
{
class GameApplication
{
public:
    explicit GameApplication(std::filesystem::path mapPath);

    [[nodiscard]] int run();

private:
    [[nodiscard]] bool initialize();
    void processEvents();
    [[nodiscard]] bool handleUiResult(UI::ScreenUiEventResult result);
    [[nodiscard]] bool handleWorldUiEvent(const sf::Event& event);
    void apply(ApplicationAction action);
    void synchronizeScene(ApplicationState state);
    void update(float dt);
    void render();
    [[nodiscard]] sf::Vector2f worldPosition(
        sf::Vector2i pixelPosition) const;

    ApplicationController m_controller;
    Input::SfmlInputAdapter m_input;
    GameManager m_game;
    Rendering::WorldCamera m_camera;
    UI::ScreenUi m_screenUi;
    sf::RenderWindow m_window;
    sf::Clock m_clock;
    float m_presentationTime = 0.0f;
    std::filesystem::path m_mapPath;
    EntityId m_dialogueActor;
    EntityId m_dialogueSpeaker;
};
}
