#include "ApplicationController.hpp"

namespace Application
{
ApplicationState ApplicationController::state() const
{
    return m_state;
}

ApplicationTransition ApplicationController::dispatch(
    ApplicationAction action)
{
    ApplicationTransition transition;
    transition.state = m_state;

    if (action == ApplicationAction::Quit)
    {
        transition.quitRequested = true;
        return transition;
    }

    const ApplicationState requestedState =
        action == ApplicationAction::Play
            ? ApplicationState::Gameplay
            : ApplicationState::MainMenu;
    if (requestedState != m_state)
    {
        m_state = requestedState;
        transition.state = m_state;
        transition.stateChanged = true;
    }
    return transition;
}
}
