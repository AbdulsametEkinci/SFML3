#include "GameManager.hpp"

#include "../Entity/EntityFactory.hpp"
#include "../Entity/HeroAnimationResources.hpp"
#include "../Map/LdtkWorldLoader.hpp"
#include "../Map/TerrainAlgorithms.hpp"
#include "../Physics/GridCollision.hpp"

#include <SFML/Window/Keyboard.hpp>

#include <cmath>
#include <iostream>
#include <set>

namespace
{
bool loadHeroAnimationTextures(TextureManager& textures)
{
    return textures.load(HeroAnimationResources::idleTextureId, HeroAnimationResources::idlePath)
           && textures.load(HeroAnimationResources::runTextureId, HeroAnimationResources::runPath)
           && textures.load(HeroAnimationResources::guardTextureId, HeroAnimationResources::guardPath)
           && textures.load(HeroAnimationResources::attack1TextureId, HeroAnimationResources::attack1Path)
           && textures.load(HeroAnimationResources::attack2TextureId, HeroAnimationResources::attack2Path);
}
}

bool GameManager::initialize()
{
    LdtkWorldLoader loader;
    HeroSpawn heroSpawn;
    if (!loader.loadFromFile("Assets/map.ldtk", m_map, heroSpawn))
    {
        return false;
    }

    std::set<int> requiredTilesets;
    requiredTilesets.insert(heroSpawn.tilesetUid);
    for (const TerrainLevel& level : m_map.levels)
    {
        for (const VisualTile& tile : level.visualTiles)
        {
            requiredTilesets.insert(tile.tilesetUid);
        }
    }
    for (const EntitySpawn& spawn : m_map.entitySpawns)
    {
        requiredTilesets.insert(spawn.tilesetUid);
    }

    for (const TilesetDef& tileset : m_map.tilesets)
    {
        if (requiredTilesets.find(tileset.uid) == requiredTilesets.end())
        {
            continue;
        }

        if (!m_textures.load(tileset.uid, tileset.resolvedPath))
        {
            std::cerr << "[GameManager] Missing required tileset " << tileset.uid << "\n";
            return false;
        }
    }

    if (!loadHeroAnimationTextures(m_textures))
    {
        return false;
    }

//    heroSpawn.position.x += 192.0f;
//    heroSpawn.position.y -= 128.0f
    m_hero = EntityFactory::createHero(heroSpawn, m_textures);
    if (!m_hero)
    {
        return false;
    }
    // heroSpawn.position.y -= 192.0f;
    std::cout << "[GameManager] Hero created stand=(" << heroSpawn.standingPoint.x << ", "
              << heroSpawn.standingPoint.y << ") draw=(" << heroSpawn.position.x << ", " << heroSpawn.position.y
              << ") currentLevel=" << heroSpawn.currentLevel << "\n";

    m_staticEntities.clear();
    for (const EntitySpawn& spawn : m_map.entitySpawns)
    {
        std::unique_ptr<StaticEntity> entity = EntityFactory::createStaticEntity(spawn, m_textures);
        if (!entity)
        {
            return false;
        }

        std::cout << "[GameManager] Static entity " << spawn.identifier << " created stand=("
                  << spawn.standingPoint.x << ", " << spawn.standingPoint.y << ") draw=("
                  << spawn.position.x << ", " << spawn.position.y << ") currentLevel=" << spawn.currentLevel << "\n";
        m_staticEntities.push_back(std::move(entity));
    }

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

    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
    {
        if (keyPressed->code == sf::Keyboard::Key::Escape)
        {
            window.close();
        }
        else if (keyPressed->code == sf::Keyboard::Key::F3)
        {
            m_debugOverlay = !m_debugOverlay;
            std::cout << "[Debug] Overlay " << (m_debugOverlay ? "on" : "off") << "\n";
        }
        else if (keyPressed->code == sf::Keyboard::Key::Num1 || keyPressed->code == sf::Keyboard::Key::Numpad1)
        {
            if (m_hero && TerrainAlgorithms::findCollisionMask(m_map, 0))
            {
                m_hero->currentLevel = 0;
                std::cout << "[Debug] Hero currentLevel=0\n";
            }
        }
        else if (keyPressed->code == sf::Keyboard::Key::Num2 || keyPressed->code == sf::Keyboard::Key::Numpad2)
        {
            if (m_hero && TerrainAlgorithms::findCollisionMask(m_map, 1))
            {
                m_hero->currentLevel = 1;
                std::cout << "[Debug] Hero currentLevel=1\n";
            }
        }
        else if (keyPressed->code == sf::Keyboard::Key::Num3 || keyPressed->code == sf::Keyboard::Key::Numpad3)
        {
            if (m_hero && TerrainAlgorithms::findCollisionMask(m_map, 2))
            {
                m_hero->currentLevel = 2;
                std::cout << "[Debug] Hero currentLevel=2\n";
            }
        }
    }
}

void GameManager::update(float dt)
{
    if (!m_loaded || !m_hero)
    {
        return;
    }

    sf::Vector2f input;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
    {
        input.x -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
    {
        input.x += 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))
    {
        input.y -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))
    {
        input.y += 1.0f;
    }

    const float length = std::sqrt(input.x * input.x + input.y * input.y);
    if (length > 0.0f)
    {
        input.x /= length;
        input.y /= length;
    }

    m_hero->setVelocity({input.x * m_hero->getSpeed(), input.y * m_hero->getSpeed()});
    if (const CollisionMask* mask = TerrainAlgorithms::findCollisionMask(m_map, m_hero->currentLevel))
    {
        GridCollision::moveHeroWithCollision(*m_hero, dt, *mask, m_map.gridSize, m_staticEntities);
    }

    m_hero->update(dt);
}

void GameManager::render(sf::RenderTarget& target) const
{
    if (!m_loaded || !m_hero)
    {
        return;
    }

    m_renderer.draw(target, m_map, m_textures, *m_hero, m_staticEntities, m_debugOverlay);
}
