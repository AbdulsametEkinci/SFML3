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
    if (!m_session.initialize(std::move(bootstrap.world)))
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
    if (input.toggleDebugPressed)
    {
        m_showDebug = !m_showDebug;
        std::cout << "[GameManager] Debug="
                  << (m_showDebug ? "on" : "off") << "\n";
    }
    m_session.update(dt, input);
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

void GameManager::subscribeSpeech(
    Presentation::GameplayEventPublisher::SpeechHandler handler)
{
    m_presenter.subscribeSpeech(std::move(handler));
}

void GameManager::playUiClick()
{
    m_presenter.playUiClick();
}

bool GameManager::worldPointerPressed(sf::Vector2f position)
{
    if (!m_loaded)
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
    if (!m_loaded)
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
    if (m_loaded)
    {
        m_worldInteraction.pointerMoved(position, m_session);
    }
}

bool GameManager::cancelBuildingPlacement()
{
    return m_loaded &&
           m_worldInteraction.cancelBuildingPlacement(m_session);
}

bool GameManager::isWorldUiInteractive(sf::Vector2f position) const
{
    return m_loaded &&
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
