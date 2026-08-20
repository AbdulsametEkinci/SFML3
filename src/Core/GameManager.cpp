#include "GameManager.hpp"

#include "../Map/LdtkWorldLoader.hpp"

#include <iostream>
#include <optional>
#include <utility>

bool GameManager::initialize()
{
    m_loaded = false;
    m_animationTime = 0.0f;
    LdtkProjectSource projectSource;
    if (!LdtkProjectLoader{}.loadFromFile(
            "Assets/map.ldtk",
            projectSource))
    {
        return false;
    }

    MapRuntime map;
    HeroSpawn heroSpawn;
    if (!LdtkWorldLoader{}.build(projectSource, map, heroSpawn))
    {
        return false;
    }

    Rendering::RenderScene renderScene;
    if (!Rendering::RenderSceneBuilder{}.build(
            projectSource,
            map,
            renderScene))
    {
        return false;
    }
    if (!m_session.initialize(std::move(map), heroSpawn))
    {
        return false;
    }
    if (!m_renderer.initialize(std::move(renderScene)))
    {
        return false;
    }
    if (!m_worldUiRenderer.initialize())
    {
        return false;
    }

    m_loaded = true;
    return true;
}

void GameManager::update(float dt, const Input::InputSnapshot& input)
{
    if (!m_loaded || dt <= 0.0f)
    {
        return;
    }

    if (input.toggleDebugPressed)
    {
        m_showDebug = !m_showDebug;
        std::cout << "[GameManager] Debug="
                  << (m_showDebug ? "on" : "off") << "\n";
    }
    m_animationTime += dt;
    m_session.update(dt, input);
}

void GameManager::render(sf::RenderTarget& target) const
{
    if (m_loaded)
    {
        const World::GameWorld& world = m_session.world();
        m_renderer.draw(target, world.entities(), m_animationTime);
        m_worldUiRenderer.draw(target, world.entities());
        if (m_showDebug)
        {
            m_debugRenderer.draw(target, world.map(), world.entities());
        }
    }
}

int GameManager::scenePixelWidth() const
{
    return m_renderer.pixelWidth() > 0
               ? m_renderer.pixelWidth()
               : m_session.world().map().width *
                     m_session.world().map().gridSize;
}

int GameManager::scenePixelHeight() const
{
    return m_renderer.pixelHeight() > 0
               ? m_renderer.pixelHeight()
               : m_session.world().map().height *
                     m_session.world().map().gridSize;
}

sf::Vector2f GameManager::cameraFocusPosition() const
{
    if (const std::optional<sf::Vector2f> position =
            m_session.controlledPosition(Gameplay::ControlSlot::Primary))
    {
        return *position;
    }
    return {
        static_cast<float>(scenePixelWidth()) * 0.5f,
        static_cast<float>(scenePixelHeight()) * 0.5f,
    };
}
