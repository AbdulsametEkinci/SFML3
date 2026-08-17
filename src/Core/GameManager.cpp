#include "GameManager.hpp"

#include "../Entity/EntityFactory.hpp"
#include "../Gameplay/GameplayCommandProcessor.hpp"
#include "../Map/LdtkWorldLoader.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <SFML/Window/Keyboard.hpp>

#include <algorithm>
#include <iostream>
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

    m_animationTime += dt;

    const CollisionWorld collisionWorld(
        m_terrainCollision,
        m_map.ramps,
        m_collisionEntities);
    std::vector<GameplayCommand> commands;
    commands.reserve(m_sceneEntities.size() + 1);
    commands.emplace_back(MoveCommand{m_hero.get(), heroInput});

    for (const std::unique_ptr<BaseEntity>& entity : m_sceneEntities)
    {
        SceneEntity* sceneEntity =
            entity ? dynamic_cast<SceneEntity*>(entity.get()) : nullptr;
        if (!sceneEntity || !sceneEntity->isMovingUnit())
        {
            continue;
        }

        sf::Vector2f direction = aiInput;
        if (sceneEntity->getKind() != EntityKind::AiUnit)
        {
            const float speed = sceneEntity->getMovementSpeed();
            const sf::Vector2f routeVelocity =
                sceneEntity->routeVelocity(dt);
            direction = speed > 0.0f
                            ? routeVelocity / speed
                            : sf::Vector2f{};
        }
        commands.emplace_back(MoveCommand{sceneEntity, direction});
    }

    const GameplayCommandProcessor commandProcessor(collisionWorld);
    commandProcessor.process(commands, dt);
    m_hero->update(dt);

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
