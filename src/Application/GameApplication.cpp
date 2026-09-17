#include "GameApplication.hpp"

#include "../Gameplay/GameplayEvent.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Window/ContextSettings.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <SFML/Window/WindowEnums.hpp>

#include <algorithm>
#include <array>
#include <iostream>
#include <optional>
#include <utility>

namespace
{
constexpr unsigned int windowWidth = 1600;
constexpr unsigned int windowHeight = 900;
}

namespace Application
{
GameApplication::GameApplication(std::filesystem::path mapPath)
    : m_mapPath(std::move(mapPath))
{
}

int GameApplication::run()
{
    if (!initialize())
    {
        return 1;
    }

    while (m_window.isOpen())
    {
        processEvents();
        if (!m_window.isOpen())
        {
            break;
        }

        const float dt = std::min(m_clock.restart().asSeconds(), 0.05f);
        update(dt);
        render();
    }
    return 0;
}

bool GameApplication::initialize()
{
    if (!m_game.initialize(m_mapPath))
    {
        return false;
    }

    sf::ContextSettings contextSettings;
    contextSettings.stencilBits = 8;
    m_window.create(
        sf::VideoMode({windowWidth, windowHeight}),
        "SFML3 Level Render",
        sf::Style::Default,
        sf::State::Windowed,
        contextSettings);

    m_camera.setWorldBounds(
        {
            {0.0f, 0.0f},
            {
                static_cast<float>(m_game.scenePixelWidth()),
                static_cast<float>(m_game.scenePixelHeight()),
            },
        });
    m_camera.snapTo(m_game.cameraTarget().position);
    m_camera.fitToWindow(m_window.getSize());
    m_window.setView(m_camera.view());

    if (!m_screenUi.initialize(m_window))
    {
        std::cerr << "[GameApplication] Screen UI could not be initialized; "
                     "the native cursor will remain active\n";
    }
    synchronizeScene(m_controller.state());
    m_game.subscribeDeposited(
        [this](const Gameplay::ResourceDepositedEvent&)
        {
            const Gameplay::ResourceStockpile& stockpile =
                m_game.resourceStockpileDirect();
            m_screenUi.setResourceModel(
                {stockpile.amount(ResourceKind::Wood),
                 stockpile.amount(ResourceKind::Meat),
                 stockpile.amount(ResourceKind::Gold)});
        });
    m_game.subscribeDialogue(
        [this](const Gameplay::DialoguePresentedEvent& event)
        {
            m_dialogueActor = event.actor;
            m_dialogueSpeaker = event.speaker;
            m_screenUi.showDialogue(
                {event.text,
                 event.choices,
                 event.canAdvance,
                 event.canClose});
        });
    m_game.subscribeResourceGranted(
        [this](const Gameplay::ResourceGrantedEvent&)
        {
            const Gameplay::ResourceStockpile& stockpile =
                m_game.resourceStockpileDirect();
            m_screenUi.setResourceModel(
                {stockpile.amount(ResourceKind::Wood),
                 stockpile.amount(ResourceKind::Meat),
                 stockpile.amount(ResourceKind::Gold)});
        });
    m_game.subscribeDialogueClosed(
        [this](const Gameplay::DialogueClosedEvent& event)
        {
            if (event.actor == m_dialogueActor &&
                event.speaker == m_dialogueSpeaker)
            {
                m_screenUi.hideDialogue();
                m_dialogueActor = {};
                m_dialogueSpeaker = {};
            }
        });
    m_game.subscribeDialogueCompleted(
        [this](const Gameplay::DialogueCompletedEvent& event)
        {
            if (event.actor == m_dialogueActor &&
                event.speaker == m_dialogueSpeaker)
            {
                m_screenUi.hideDialogue();
                m_dialogueActor = {};
                m_dialogueSpeaker = {};
            }
        });
    m_clock.restart();
    return true;
}

void GameApplication::processEvents()
{
    while (const std::optional event = m_window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            apply(ApplicationAction::Quit);
            continue;
        }

        const UI::ScreenUiEventResult uiResult =
            m_screenUi.handleEvent(
                *event,
                m_window,
                m_input.additiveSelectionHeld());
        if (event->is<sf::Event::MouseButtonPressed>() &&
            uiResult.action == UI::ScreenUiEventAction::Consumed)
        {
            m_game.playUiClick();
        }
        if (handleUiResult(uiResult))
        {
            continue;
        }

        if (m_controller.state() == ApplicationState::Gameplay &&
            handleWorldUiEvent(*event))
        {
            continue;
        }

        if (m_controller.state() == ApplicationState::Gameplay &&
            m_input.handleEvent(*event) ==
                Input::InputEventResult::QuitRequested)
        {
            apply(ApplicationAction::Quit);
        }
    }
}

bool GameApplication::handleWorldUiEvent(const sf::Event& event)
{
    if (const auto* pressed =
            event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (pressed->button == sf::Mouse::Button::Right)
        {
            bool handled = m_game.cancelBuildingPlacement();
            if (!handled)
            {
                handled = m_game.clearArmySelection();
            }
            if (handled) m_game.playUiClick();
            return handled;
        }
        if (pressed->button != sf::Mouse::Button::Left)
        {
            return false;
        }
        const bool handled = m_game.worldPointerPressed(
            worldPosition(pressed->position));
        if (handled) m_game.playUiClick();
        return handled;
    }
    if (const auto* released =
            event.getIf<sf::Event::MouseButtonReleased>())
    {
        return released->button == sf::Mouse::Button::Left &&
               m_game.worldPointerReleased(
                   worldPosition(released->position));
    }
    return false;
}

bool GameApplication::handleUiResult(UI::ScreenUiEventResult result)
{
    switch (result.action)
    {
    case UI::ScreenUiEventAction::PlayRequested:
        apply(ApplicationAction::Play);
        return true;
    case UI::ScreenUiEventAction::ReturnToMainMenuRequested:
        apply(ApplicationAction::ReturnToMainMenu);
        return true;
    case UI::ScreenUiEventAction::QuitRequested:
        apply(ApplicationAction::Quit);
        return true;
    case UI::ScreenUiEventAction::DialogueNextRequested:
        if (m_dialogueActor && m_dialogueSpeaker)
        {
            m_game.advanceDialogue(m_dialogueActor, m_dialogueSpeaker);
        }
        return true;
    case UI::ScreenUiEventAction::DialogueChoiceRequested:
        if (m_dialogueActor && m_dialogueSpeaker && result.choiceIndex)
        {
            m_game.selectDialogueChoice(
                m_dialogueActor,
                m_dialogueSpeaker,
                *result.choiceIndex);
        }
        return true;
    case UI::ScreenUiEventAction::DialogueCloseRequested:
        if (m_dialogueActor && m_dialogueSpeaker)
        {
            m_game.closeDialogue(m_dialogueActor, m_dialogueSpeaker);
        }
        return true;
    case UI::ScreenUiEventAction::ArmySelectionRequested:
        if (result.armySelection)
        {
            m_game.selectArmyUnits(
                result.armySelection->entity,
                result.armySelection->additive,
                result.armySelection->allOfKind);
        }
        return result.armySelection.has_value();
    case UI::ScreenUiEventAction::Consumed:
        return true;
    case UI::ScreenUiEventAction::Ignored:
        return false;
    }
    return false;
}

void GameApplication::apply(ApplicationAction action)
{
    const ApplicationTransition transition =
        m_controller.dispatch(action);
    if (transition.quitRequested)
    {
        m_window.close();
        return;
    }
    if (transition.stateChanged)
    {
        m_game.cancelWorldPointer();
        synchronizeScene(transition.state);
        m_input.reset();
        m_clock.restart();
    }
}

sf::Vector2f GameApplication::worldPosition(
    sf::Vector2i pixelPosition) const
{
    return m_window.mapPixelToCoords(pixelPosition, m_camera.view());
}

void GameApplication::synchronizeScene(ApplicationState state)
{
    if (state == ApplicationState::Gameplay)
    {
        m_screenUi.setScene(UI::ScreenUiScene::Gameplay);
        m_camera.snapTo(m_game.cameraTarget().position);
        const Gameplay::ResourceStockpile& stockpile =
            m_game.resourceStockpileDirect();
        m_screenUi.setResourceModel(
            {stockpile.amount(ResourceKind::Wood),
             stockpile.amount(ResourceKind::Meat),
             stockpile.amount(ResourceKind::Gold)});
        return;
    }
    m_screenUi.setScene(UI::ScreenUiScene::MainMenu);
    m_dialogueActor = {};
    m_dialogueSpeaker = {};
}

void GameApplication::update(float dt)
{
    bool worldPointerInteractive = false;
    if (m_controller.state() == ApplicationState::Gameplay)
    {
        m_presentationTime += dt;
        const sf::Vector2f mouseWorld =
            worldPosition(sf::Mouse::getPosition(m_window));
        m_game.worldPointerMoved(mouseWorld);
        m_game.update(dt, m_input.captureSnapshot());

        std::vector<UI::ArmyRosterItemModel> roster;
        roster.reserve(m_game.armyRoster().size());
        for (const Presentation::ArmyRosterEntryState& unit :
             m_game.armyRoster())
        {
            roster.push_back({unit.entity, unit.kind, unit.selected});
        }
        m_screenUi.setArmyRoster(std::move(roster));
        switch (m_game.commandCursorAt(mouseWorld))
        {
        case WorldCommandCursorMode::Attack:
            m_screenUi.setCommandCursor(UI::CommandCursorMode::Attack);
            break;
        case WorldCommandCursorMode::Defence:
            m_screenUi.setCommandCursor(UI::CommandCursorMode::Defence);
            break;
        case WorldCommandCursorMode::MoveAllowed:
            m_screenUi.setCommandCursor(UI::CommandCursorMode::MoveAllowed);
            break;
        case WorldCommandCursorMode::MoveBlocked:
            m_screenUi.setCommandCursor(UI::CommandCursorMode::MoveBlocked);
            break;
        default:
            m_screenUi.setCommandCursor(UI::CommandCursorMode::None);
            break;
        }

        // Presentation follows gameplay, matching a Unity LateUpdate camera.
        m_camera.update(m_game.cameraTarget().position, dt);
        m_camera.fitToWindow(m_window.getSize());
        worldPointerInteractive =
            m_game.isWorldUiInteractive(mouseWorld);
    }
    m_screenUi.setWorldPointerInteractive(worldPointerInteractive);
    m_screenUi.update(m_window, dt);
}

void GameApplication::render()
{
    m_window.clear(sf::Color(64, 70, 91));
    if (m_controller.state() == ApplicationState::Gameplay)
    {
        m_window.setView(m_camera.view());
        m_game.render(m_window, m_presentationTime);
    }

    m_window.setView(m_screenUi.view());
    m_screenUi.draw(m_window);
    m_window.display();
}
}
