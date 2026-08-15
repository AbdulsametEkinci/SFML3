#include "GameManager.hpp"

#include "../Entity/EntityFactory.hpp"
#include "../Map/LdtkWorldLoader.hpp"
#include "../Physics/EntityMovementResolver.hpp"

#include <SFML/Window/Keyboard.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>

bool GameManager::initialize()
{
    m_loaded = false;
    m_showDebugGeometry = false;
    HeroSpawn heroSpawn;
    if (!LdtkWorldLoader{}.loadFromFile("Assets/map.ldtk", m_map, heroSpawn))
    {
        return false;
    }
    if (!Rendering::LdtkVisualSceneLoader{}.loadFromFile(
            "Assets/map.ldtk",
            m_visualScene))
    {
        return false;
    }
    if (!m_renderer.initialize(m_map, m_visualScene))
    {
        return false;
    }

    m_hero = EntityFactory::createHero(heroSpawn);
    if (!m_hero)
    {
        return false;
    }

    m_renderActors.clear();
    if (!m_renderActors.bind(*m_hero, m_visualScene, heroSpawn.instanceId))
    {
        std::cerr << "[GameManager] Hero visual not found for iid="
                  << heroSpawn.instanceId << "\n";
        return false;
    }

    m_sceneEntities.clear();
    m_waypointEntities.clear();
    for (const EntitySpawn& spawn : m_map.entitySpawns)
    {
        std::unique_ptr<SceneEntity> entity = EntityFactory::createEntity(spawn);
        if (!entity)
        {
            return false;
        }

        if (!m_renderActors.bind(
                *entity,
                m_visualScene,
                spawn.instanceId))
        {
            std::cerr << "[GameManager] Entity visual not found for iid="
                      << spawn.instanceId << "\n";
            return false;
        }

        SceneEntity* sceneEntity = entity.get();
        if (spawn.identifier == "Sheep" && !spawn.moveTargets.empty())
        {
            m_waypointEntities.push_back(
                {sceneEntity, WaypointController(spawn.moveTargets)});
            std::cout << "[GameManager] Sheep waypoint count="
                      << spawn.moveTargets.size() << "\n";
        }

        m_sceneEntities.push_back(std::move(entity));
    }

    const Rendering::FrameRenderPlan initialPlan =
        m_renderer.buildPlan(m_renderActors.actors());
    if (!initialPlan.unresolvedActors.empty())
    {
        std::cerr << "[GameManager] Unresolved render actors="
                  << initialPlan.unresolvedActors.size() << "\n";
        return false;
    }

    std::cout << "[GameManager] Draw commands=" << initialPlan.commands.size() << "\n";
    std::cout << "[GameManager] Collision=on\n";
    std::cout << "[GameManager] Controls: WASD/arrows move, F3 debug geometry, 1/2/3 set Hero level, Esc exits\n";
    m_loaded = true;
    return true;
}

void GameManager::handleEvent(const sf::Event& event, sf::RenderWindow& window)
{
    if (event.is<sf::Event::Closed>())
    {
        window.close();
        return;
    }

    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key)
    {
        return;
    }

    if (key->code == sf::Keyboard::Key::Escape)
    {
        window.close();
    }
    else if (key->code == sf::Keyboard::Key::F3)
    {
        m_showDebugGeometry = !m_showDebugGeometry;
        std::cout << "[GameManager] Debug geometry="
                  << (m_showDebugGeometry ? "on" : "off") << "\n";
    }
    else if (key->code == sf::Keyboard::Key::Num1 ||
             key->code == sf::Keyboard::Key::Numpad1)
    {
        setHeroLevel(0);
    }
    else if (key->code == sf::Keyboard::Key::Num2 ||
             key->code == sf::Keyboard::Key::Numpad2)
    {
        setHeroLevel(1);
    }
    else if (key->code == sf::Keyboard::Key::Num3 ||
             key->code == sf::Keyboard::Key::Numpad3)
    {
        setHeroLevel(2);
    }
}

void GameManager::update(float dt, sf::Vector2f input)
{
    if (!m_loaded || !m_hero || dt <= 0.0f)
    {
        return;
    }

    const float inputLength = std::sqrt(input.x * input.x + input.y * input.y);
    if (inputLength > 0.0f)
    {
        input /= inputLength;
    }

    const sf::Vector2f velocity = input * m_hero->getSpeed();
    m_hero->setVelocity(velocity);
    const EntityMovementResolver movementResolver(
        m_map,
        m_sceneEntities);
    movementResolver.moveDynamicEntity(*m_hero, velocity, dt);
    m_hero->update(dt);

    for (WaypointEntity& moving : m_waypointEntities)
    {
        if (moving.entity)
        {
            moving.controller.update(*moving.entity, dt);
        }
    }

    for (const std::unique_ptr<BaseEntity>& entity : m_sceneEntities)
    {
        if (entity)
        {
            entity->update(dt);
        }
    }
}

void GameManager::render(sf::RenderTarget& target) const
{
    if (!m_loaded)
    {
        return;
    }
    m_renderer.draw(target, m_renderActors.actors());
    if (m_showDebugGeometry)
    {
        m_renderer.drawDebug(target, m_renderActors.actors());
    }
}

int GameManager::scenePixelWidth() const
{
    return m_visualScene.pixelWidth > 0
               ? m_visualScene.pixelWidth
               : m_map.width * m_map.gridSize;
}

int GameManager::scenePixelHeight() const
{
    return m_visualScene.pixelHeight > 0
               ? m_visualScene.pixelHeight
               : m_map.height * m_map.gridSize;
}

void GameManager::setHeroLevel(int level)
{
    if (!m_hero || level < 0 || level >= static_cast<int>(m_map.levels.size()))
    {
        return;
    }
    m_hero->setCurrentLevel(level);
    std::cout << "[GameManager] Hero level=" << level << "\n";
}
