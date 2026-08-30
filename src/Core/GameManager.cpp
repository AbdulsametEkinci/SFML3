#include "GameManager.hpp"

#include "../Bootstrap/WorldBootstrap.hpp"
#include "../Map/LdtkWorldLoader.hpp"

#include <iostream>
#include <utility>

bool GameManager::initialize(const std::filesystem::path& mapPath)
{
    m_loaded = false;
    m_presentation.reset();
    m_worldInteraction.reset();
    if (!initializeRuntime(mapPath))
    {
        return false;
    }

    m_loaded = true;
    m_presentation.rebuild(m_session);
    return true;
}

bool GameManager::initializeRuntime(
    const std::filesystem::path& mapPath)
{
    LdtkProjectSource projectSource;
    if (!LdtkProjectLoader{}.loadFromFile(
            mapPath.string(),
            projectSource))
    {
        return false;
    }

    AuthoredWorldDto authored;
    if (!LdtkWorldLoader{}.build(
            projectSource,
            authored))
    {
        return false;
    }

    Bootstrap::WorldBootstrapResult bootstrap;
    if (!Bootstrap::WorldBootstrap{}.build(
            std::move(authored),
            bootstrap))
    {
        return false;
    }
    if (!m_session.initialize(std::move(bootstrap.world)))
    {
        return false;
    }
    if (!m_presentation.initialize(
            std::move(bootstrap.renderScene)))
    {
        return false;
    }
    return true;
}

void GameManager::update(float dt, const Input::InputSnapshot& input)
{
    if (!m_loaded || dt <= 0.0f)
    {
        return;
    }

    updateSession(dt, input);
    m_presentation.update(dt, m_session);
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
    m_presentation.draw(
        target,
        presentationTime,
        m_session.world(),
        m_showDebug);
}

int GameManager::scenePixelWidth() const
{
    return m_presentation.scenePixelWidth(m_session.world());
}

int GameManager::scenePixelHeight() const
{
    return m_presentation.scenePixelHeight(m_session.world());
}

const Presentation::CameraTarget& GameManager::cameraTarget() const
{
    return m_presentation.snapshot().camera;
}

const Presentation::ResourceStockpileState&
GameManager::resourceStockpile() const
{
    return m_presentation.snapshot().resources;
}

bool GameManager::worldPointerPressed(sf::Vector2f position)
{
    if (!m_loaded)
    {
        return false;
    }
    return m_worldInteraction.pointerPressed(
        position,
        m_presentation.snapshot().worldUi,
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
        m_presentation.snapshot().worldUi,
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
               m_presentation.snapshot().worldUi,
               m_session);
}

void GameManager::cancelWorldPointer()
{
    m_worldInteraction.cancel(m_session);
}
