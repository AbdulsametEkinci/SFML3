#include "GameManager.hpp"

#include "../Entity/EntityFactory.hpp"
#include "../Map/LdtkWorldLoader.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../Physics/EntityMovementResolver.hpp"

#include <SFML/Window/Keyboard.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>

namespace
{
sf::Vector2f normalized(sf::Vector2f input)
{
    const float length = std::sqrt(input.x * input.x + input.y * input.y);
    return length > 0.0f ? input / length : sf::Vector2f{};
}
}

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

    HeroSpawn heroSpawn;
    if (!LdtkWorldLoader{}.build(projectSource, m_map, heroSpawn))
    {
        return false;
    }
    m_terrainCollision.build(m_map);

    Rendering::RenderScene renderScene;
    if (!Rendering::RenderSceneBuilder{}.build(
            projectSource,
            m_map,
            renderScene))
    {
        return false;
    }
    if (!m_renderer.initialize(std::move(renderScene)))
    {
        return false;
    }

    m_hero = EntityFactory::createHero(heroSpawn);
    if (!m_hero)
    {
        return false;
    }

    m_renderActors.clear();
    m_renderActors.push_back({m_hero.get(), heroSpawn.instanceId});
    m_collisionEntities.clear();
    m_collisionEntities.push_back(m_hero.get());
    m_sceneEntities.clear();
    for (const EntitySpawn& spawn : m_map.entitySpawns)
    {
        std::unique_ptr<SceneEntity> entity = EntityFactory::createEntity(spawn);
        if (!entity)
        {
            return false;
        }

        m_renderActors.push_back({entity.get(), spawn.instanceId});
        m_collisionEntities.push_back(entity.get());
        m_sceneEntities.push_back(std::move(entity));
    }

    std::cout << "[GameManager] Render actors=" << m_renderActors.size() << "\n";
    std::cout << "[GameManager] Controls: WASD Hero, arrows AI Unit, 1/2/3 set Hero level, F3 debug, Esc exits\n";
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
        m_showDebug = !m_showDebug;
        std::cout << "[GameManager] Debug="
                  << (m_showDebug ? "on" : "off") << "\n";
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

void GameManager::update(
    float dt,
    sf::Vector2f heroInput,
    sf::Vector2f aiInput)
{
    if (!m_loaded || !m_hero || dt <= 0.0f)
    {
        return;
    }

    heroInput = normalized(heroInput);
    aiInput = normalized(aiInput);
    m_animationTime += dt;

    const sf::Vector2f requestedHeroVelocity =
        heroInput * m_hero->getSpeed();
    const CollisionWorld collisionWorld(
        m_terrainCollision,
        m_map.ramps,
        m_collisionEntities);
    const EntityMovementResolver movementResolver(collisionWorld);
    const sf::Vector2f heroDisplacement = movementResolver.move(
        *m_hero,
        requestedHeroVelocity,
        dt);
    m_hero->setVelocity(heroDisplacement / dt);
    m_hero->update(dt);

    for (const std::unique_ptr<BaseEntity>& entity : m_sceneEntities)
    {
        if (entity)
        {
            if (SceneEntity* sceneEntity =
                    dynamic_cast<SceneEntity*>(entity.get()))
            {
                const sf::Vector2f sceneVelocity =
                    sceneEntity->getKind() == EntityKind::AiUnit
                        ? aiInput * sceneEntity->getMovementSpeed()
                        : sceneEntity->routeVelocity(dt);
                const sf::Vector2f displacement = movementResolver.move(
                    *sceneEntity,
                    sceneVelocity,
                    dt,
                    MovementCollisionResponse::Stop);
                sceneEntity->setVelocity(displacement / dt);
            }
            entity->update(dt);
        }
    }
}

void GameManager::render(sf::RenderTarget& target) const
{
    if (m_loaded)
    {
        m_renderer.draw(target, m_renderActors, m_animationTime);
        if (m_showDebug)
        {
            m_debugRenderer.draw(target, m_map, m_renderActors);
        }
    }
}

int GameManager::scenePixelWidth() const
{
    return m_renderer.pixelWidth() > 0
               ? m_renderer.pixelWidth()
               : m_map.width * m_map.gridSize;
}

int GameManager::scenePixelHeight() const
{
    return m_renderer.pixelHeight() > 0
               ? m_renderer.pixelHeight()
               : m_map.height * m_map.gridSize;
}

void GameManager::setHeroLevel(int level)
{
    if (!m_hero || level < 0 || level >= static_cast<int>(m_map.levels.size()))
    {
        return;
    }
    m_hero->setActiveRampId(std::nullopt);
    m_hero->setCurrentLevel(level);
    std::cout << "[GameManager] Hero level=" << level << "\n";
}
