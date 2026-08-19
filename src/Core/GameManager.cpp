#include "GameManager.hpp"

#include "../Entity/EntityFactory.hpp"
#include "../Gameplay/GameplayCommandProcessor.hpp"
#include "../Map/LdtkWorldLoader.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <SFML/Window/Keyboard.hpp>

#include <algorithm>
#include <iostream>
#include <optional>
#include <utility>

namespace
{
std::optional<sf::Vector2f> directionIntent(sf::Vector2f input)
{
    return input.x != 0.0f || input.y != 0.0f
               ? std::optional<sf::Vector2f>{input}
               : std::nullopt;
}
}

bool GameManager::initialize()
{
    m_loaded = false;
    m_animationTime = 0.0f;
    m_heroAttackRequested = false;
    m_heroAttackKeyDown = false;
    m_lancerAttackRequested = false;
    m_lancerAttackKeyDown = false;
    m_buildRequested = false;
    m_buildKeyDown = false;
    m_hero = nullptr;
    m_lancer = nullptr;
    m_entities.clear();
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
    if (!m_worldUiRenderer.initialize())
    {
        return false;
    }

    std::unique_ptr<Hero> hero = EntityFactory::createHero(heroSpawn);
    if (!hero)
    {
        return false;
    }
    m_hero = hero.get();
    if (!m_entities.add(std::move(hero), heroSpawn.instanceId))
    {
        return false;
    }

    for (const EntitySpawn& spawn : m_map.entitySpawns)
    {
        std::unique_ptr<SceneEntity> entity = EntityFactory::createEntity(spawn);
        if (!entity)
        {
            return false;
        }

        if (entity->getKind() == EntityKind::Lancer && !m_lancer)
        {
            m_lancer = entity.get();
        }
        if (!m_entities.add(std::move(entity), spawn.instanceId))
        {
            return false;
        }
    }

    std::cout << "[GameManager] Entities="
              << m_entities.records().size() << "\n";
    std::cout << "[GameManager] Controls: WASD Hero, F Hero attack, arrows Lancer, L Lancer attack, Space build, 1/2/3 set Hero level, F3 debug, Esc exits\n";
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

    if (const auto* released = event.getIf<sf::Event::KeyReleased>())
    {
        if (released->code == sf::Keyboard::Key::F)
        {
            m_heroAttackKeyDown = false;
        }
        else if (released->code == sf::Keyboard::Key::L)
        {
            m_lancerAttackKeyDown = false;
        }
        else if (released->code == sf::Keyboard::Key::Space)
        {
            m_buildKeyDown = false;
        }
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
    else if (key->code == sf::Keyboard::Key::F)
    {
        if (!m_heroAttackKeyDown)
        {
            m_heroAttackRequested = true;
            m_heroAttackKeyDown = true;
        }
    }
    else if (key->code == sf::Keyboard::Key::L)
    {
        if (!m_lancerAttackKeyDown)
        {
            m_lancerAttackRequested = true;
            m_lancerAttackKeyDown = true;
        }
    }
    else if (key->code == sf::Keyboard::Key::Space)
    {
        if (!m_buildKeyDown)
        {
            m_buildRequested = true;
            m_buildKeyDown = true;
        }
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
    sf::Vector2f lancerInput)
{
    if (!m_loaded || !m_hero || dt <= 0.0f)
    {
        return;
    }

    m_animationTime += dt;

    const CollisionWorld collisionWorld(
        m_terrainCollision,
        m_map.ramps,
        m_entities);
    std::vector<GameplayCommand> commands;
    commands.reserve(m_entities.records().size() * 2 + 4);
    commands.emplace_back(MoveCommand{m_hero, heroInput});

    for (const EntityRegistry::Record& record : m_entities.records())
    {
        BaseEntity* entity = record.entity.get();
        if (entity == m_hero)
        {
            continue;
        }
        SceneEntity* sceneEntity =
            entity ? dynamic_cast<SceneEntity*>(entity) : nullptr;
        if (!sceneEntity || !sceneEntity->isMovingUnit())
        {
            continue;
        }

        sf::Vector2f direction = lancerInput;
        if (sceneEntity->getKind() != EntityKind::Lancer)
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

    // Input remains intent-only. The command processor prioritizes these
    // actions over movement and the entity decides whether locomotion is
    // currently allowed.
    if (m_heroAttackRequested)
    {
        commands.emplace_back(
            AttackCommand{
                m_hero,
                directionIntent(heroInput),
            });
        m_heroAttackRequested = false;
    }
    if (m_lancerAttackRequested)
    {
        if (m_lancer)
        {
            commands.emplace_back(
                AttackCommand{
                    m_lancer,
                    directionIntent(lancerInput),
                });
        }
        m_lancerAttackRequested = false;
    }
    if (m_buildRequested)
    {
        commands.emplace_back(BuildCommand{m_hero});
        m_buildRequested = false;
    }

    // External motion runs after authored movement. The command is queued
    // unconditionally because an AttackCommand earlier in this same batch
    // may start the knockback.
    for (const EntityRegistry::Record& record : m_entities.records())
    {
        commands.emplace_back(KnockbackCommand{record.entity.get()});
    }

    const GameplayCommandProcessor commandProcessor(
        collisionWorld,
        m_entities);
    commandProcessor.process(commands, dt);

    for (const EntityRegistry::Record& record : m_entities.records())
    {
        if (record.entity)
        {
            record.entity->update(dt);
        }
    }
}

void GameManager::render(sf::RenderTarget& target) const
{
    if (m_loaded)
    {
        m_renderer.draw(target, m_entities, m_animationTime);
        m_worldUiRenderer.draw(target, m_entities);
        if (m_showDebug)
        {
            m_debugRenderer.draw(target, m_map, m_entities);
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

sf::Vector2f GameManager::cameraFocusPosition() const
{
    if (m_hero)
    {
        return m_hero->getPosition();
    }
    return {
        static_cast<float>(scenePixelWidth()) * 0.5f,
        static_cast<float>(scenePixelHeight()) * 0.5f,
    };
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
