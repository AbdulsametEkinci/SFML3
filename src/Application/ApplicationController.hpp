#pragma once

#include "ApplicationState.hpp"

namespace Application
{
enum class ApplicationAction
{
    Play,
    ReturnToMainMenu,
    Quit,
};

struct ApplicationTransition
{
    ApplicationState state = ApplicationState::MainMenu;
    bool stateChanged = false;
    bool quitRequested = false;
};

// Owns application-flow policy without depending on SFML or UI widgets.
class ApplicationController
{
public:
    [[nodiscard]] ApplicationState state() const;
    [[nodiscard]] ApplicationTransition dispatch(ApplicationAction action);

private:
    ApplicationState m_state = ApplicationState::MainMenu;
};
}
