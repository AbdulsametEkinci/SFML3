#include "GameManager.hpp"

#include "../Bootstrap/WorldBootstrap.hpp"

#include <iostream>
#include <utility>

bool GameManager::initialize(const std::filesystem::path& mapPath)
{
    m_loaded = false;
    m_presenter.reset();
    m_worldInteraction.reset();

    Bootstrap::WorldBootstrapResult bootstrap;
    if (!m_loader.loadWorld(mapPath, bootstrap))
    {
        return false;
    }
    if (!m_session.initialize(
            std::move(bootstrap.world),
            std::move(bootstrap.resourceWork),
            std::move(bootstrap.levelFlow)))
    {
        return false;
    }
    if (!m_presenter.initialize(std::move(bootstrap.renderScene)))
    {
        return false;
    }

    m_loaded = true;
    m_presenter.rebuild(m_session);
    return true;
}

void GameManager::update(float dt, const Input::InputSnapshot& input)
{
    if (!m_loaded || dt <= 0.0f)
    {
        return;
    }

    updateSession(dt, input);
    m_presenter.update(dt, m_session);
}

void GameManager::updateSession(
    float dt,
    const Input::InputSnapshot& input)
{
    const bool dialogueWasActive = m_session.isDialogueActive();
    if (input.toggleDebugPressed)
    {
        m_showDebug = !m_showDebug;
        std::cout << "[GameManager] Debug="
                  << (m_showDebug ? "on" : "off") << "\n";
    }
    m_session.update(dt, input);
    if (!dialogueWasActive && m_session.isDialogueActive())
    {
        // Drop a half-finished world click as the modal opens. Placement is
        // gameplay state, so it remains frozen and can resume afterwards.
        m_worldInteraction.reset();
    }
}

void GameManager::render(
    sf::RenderTarget& target,
    float presentationTime) const
{
    if (!m_loaded)
    {
        return;
    }
    m_presenter.draw(
        target,
        presentationTime,
        m_session.world(),
        m_showDebug);
}

int GameManager::scenePixelWidth() const
{
    return m_presenter.scenePixelWidth(m_session.world());
}

int GameManager::scenePixelHeight() const
{
    return m_presenter.scenePixelHeight(m_session.world());
}

const Presentation::CameraTarget& GameManager::cameraTarget() const
{
    return m_presenter.snapshot().camera;
}

const Presentation::ResourceStockpileState&
GameManager::resourceStockpile() const
{
    return m_presenter.snapshot().resources;
}

const Gameplay::ResourceStockpile&
GameManager::resourceStockpileDirect() const
{
    return m_session.resources();
}

void GameManager::subscribeDeposited(
    Presentation::GameplayEventPublisher::DepositedHandler handler)
{
    m_presenter.subscribeDeposited(std::move(handler));
}

void GameManager::subscribeResourceGranted(
    Presentation::GameplayEventPublisher::ResourceGrantedHandler handler)
{
    m_presenter.subscribeResourceGranted(std::move(handler));
}

void GameManager::subscribeDialogue(
    Presentation::GameplayEventPublisher::DialogueHandler handler)
{
    m_presenter.subscribeDialogue(std::move(handler));
}

void GameManager::subscribeDialogueCompleted(
    Presentation::GameplayEventPublisher::DialogueCompletedHandler handler)
{
    m_presenter.subscribeDialogueCompleted(std::move(handler));
}

void GameManager::subscribeDialogueClosed(
    Presentation::GameplayEventPublisher::DialogueClosedHandler handler)
{
    m_presenter.subscribeDialogueClosed(std::move(handler));
}

void GameManager::advanceDialogue(EntityId actor, EntityId speaker)
{
    m_session.enqueue(Gameplay::AdvanceDialogueIntent{actor, speaker});
}

void GameManager::selectDialogueChoice(
    EntityId actor,
    EntityId speaker,
    std::size_t choiceIndex)
{
    m_session.enqueue(Gameplay::SelectDialogueChoiceIntent{
        actor,
        speaker,
        choiceIndex,
    });
}

void GameManager::closeDialogue(EntityId actor, EntityId speaker)
{
    m_session.enqueue(Gameplay::CloseDialogueIntent{actor, speaker});
}

void GameManager::selectArmyUnits(
    EntityId exemplar,
    bool additive,
    bool allOfKind)
{
    const Gameplay::ArmySelectionOperation operation = allOfKind
        ? (additive
               ? Gameplay::ArmySelectionOperation::AddKind
               : Gameplay::ArmySelectionOperation::ReplaceKind)
        : (additive
               ? Gameplay::ArmySelectionOperation::Toggle
               : Gameplay::ArmySelectionOperation::Replace);
    m_session.enqueue(
        Gameplay::SelectArmyUnitsIntent{exemplar, operation});
}

const std::vector<Presentation::ArmyRosterEntryState>&
GameManager::armyRoster() const
{
    return m_presenter.snapshot().armyRoster;
}

WorldCommandCursorMode GameManager::commandCursorAt(
    sf::Vector2f position) const
{
    if (!m_loaded || m_session.isDialogueActive())
    {
        return WorldCommandCursorMode::None;
    }
    return m_worldInteraction.commandCursorAt(position, m_session);
}

void GameManager::playUiClick()
{
    m_presenter.playUiClick();
}

bool GameManager::worldPointerPressed(sf::Vector2f position)
{
    if (!m_loaded || m_session.isDialogueActive())
    {
        return false;
    }
    return m_worldInteraction.pointerPressed(
        position,
        m_presenter.scene(),
        m_presenter.snapshot().render,
        m_session);
}

bool GameManager::worldPointerReleased(sf::Vector2f position)
{
    if (!m_loaded || m_session.isDialogueActive())
    {
        return false;
    }

    return m_worldInteraction.pointerReleased(
        position,
        m_presenter.scene(),
        m_presenter.snapshot().render,
        m_session);
}

void GameManager::worldPointerMoved(sf::Vector2f position)
{
    if (m_loaded && !m_session.isDialogueActive())
    {
        m_worldInteraction.pointerMoved(position, m_session);
    }
}

bool GameManager::cancelBuildingPlacement()
{
    return m_loaded && !m_session.isDialogueActive() &&
           m_worldInteraction.cancelBuildingPlacement(m_session);
}

bool GameManager::clearArmySelection()
{
    return m_loaded && !m_session.isDialogueActive() &&
           m_worldInteraction.clearArmySelection(m_session);
}

bool GameManager::isWorldUiInteractive(sf::Vector2f position) const
{
    return m_loaded &&
           !m_session.isDialogueActive() &&
           m_worldInteraction.isInteractiveAt(
               position,
               m_presenter.scene(),
               m_presenter.snapshot().render,
               m_session);
}

void GameManager::cancelWorldPointer()
{
    m_worldInteraction.cancel(m_session);
}
