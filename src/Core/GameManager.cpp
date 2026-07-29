#include "GameManager.hpp"

#include "../Entity/EntityFactory.hpp"
#include "../Entity/EntityAnimationResources.hpp"
#include "../Entity/HeroAnimationResources.hpp"
#include "../Map/LdtkWorldLoader.hpp"
#include "../Map/TerrainAlgorithms.hpp"
#include "../Physics/EntityMovementResolver.hpp"

#include <SFML/Window/Keyboard.hpp>

#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <iostream>
#include <set>
#include <string>

namespace
{
bool loadHeroAnimationTextures(TextureManager& textures)
{
    return textures.load(HeroAnimationResources::runTextureId, HeroAnimationResources::runPath)
           && textures.load(HeroAnimationResources::guardTextureId, HeroAnimationResources::guardPath)
           && textures.load(HeroAnimationResources::attack1TextureId, HeroAnimationResources::attack1Path)
           && textures.load(HeroAnimationResources::attack2TextureId, HeroAnimationResources::attack2Path);
}

bool loadSceneEntityAnimationTextures(TextureManager& textures)
{
    return textures.load(EntityAnimationResources::Sheep::moveTextureId, EntityAnimationResources::Sheep::movePath);
}

unsigned int wanderSeedFor(const EntitySpawn& spawn)
{
    const auto x = static_cast<unsigned int>(std::abs(static_cast<int>(spawn.position.x)));
    const auto y = static_cast<unsigned int>(std::abs(static_cast<int>(spawn.position.y)));
    const auto name = static_cast<unsigned int>(spawn.identifier.size());
    return x * 73856093u ^ y * 19349663u ^ name * 83492791u;
}

WanderController::Settings wanderSettingsFor(const EntitySpawn& spawn)
{
    if (spawn.identifier == "AI_Unit")
    {
        return {0.45f, 1.25f, 0.2f};
    }

    return {0.8f, 2.2f, 0.45f};
}

bool shouldWander(const EntitySpawn& spawn)
{
    return spawn.identifier == "Sheep" || spawn.identifier == "AI_Unit";
}

bool containsTileRenderOverride(
    const std::vector<MapRender::TileRenderOverride>& overrides,
    const MapRender::TileRenderOverride& candidate)
{
    return std::find_if(
               overrides.begin(),
               overrides.end(),
               [&candidate](const MapRender::TileRenderOverride& existing)
               {
                   return existing.level == candidate.level && existing.cell == candidate.cell;
               }) != overrides.end();
}

void appendRampUpperPortalTileOverrides(
    std::vector<MapRender::TileRenderOverride>& overrides,
    const RampSurface& activeRamp)
{
    for (const GridPos& cell : activeRamp.upperPortalCells)
    {
        const MapRender::TileRenderOverride renderOverride{activeRamp.upperLevel, cell};
        if (!containsTileRenderOverride(overrides, renderOverride))
        {
            overrides.push_back(renderOverride);
        }
    }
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

    if (!loadHeroAnimationTextures(m_textures) || !loadSceneEntityAnimationTextures(m_textures))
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

    m_sceneEntities.clear();
    m_wanderingEntities.clear();
    m_traversalSystem.clear();
    m_traversalSystem.registerRampSurfaces(m_map.rampSurfaces);
    for (const EntitySpawn& spawn : m_map.entitySpawns)
    {
        std::unique_ptr<SceneEntity> entity = EntityFactory::createEntity(spawn, m_textures);
        if (!entity)
        {
            return false;
        }

        std::cout << "[GameManager] Scene entity " << spawn.identifier << " created stand=("
                  << spawn.standingPoint.x << ", " << spawn.standingPoint.y << ") draw=("
                  << spawn.position.x << ", " << spawn.position.y << ") currentLevel=" << spawn.currentLevel << "\n";

        if (shouldWander(spawn))
        {
            m_wanderingEntities.push_back(
                {
                    entity.get(),
                    WanderController(wanderSeedFor(spawn), wanderSettingsFor(spawn)),
                });
        }

        if (entity->hasTraversalSurface())
        {
            m_traversalSystem.registerSurface(*entity);
        }

        m_sceneEntities.push_back(std::move(entity));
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
                m_traversalSystem.cancel(*m_hero);
                m_hero->setCurrentLevel(0);
                std::cout << "[Debug] Hero currentLevel=0\n";
            }
        }
        else if (keyPressed->code == sf::Keyboard::Key::Num2 || keyPressed->code == sf::Keyboard::Key::Numpad2)
        {
            if (m_hero && TerrainAlgorithms::findCollisionMask(m_map, 1))
            {
                m_traversalSystem.cancel(*m_hero);
                m_hero->setCurrentLevel(1);
                std::cout << "[Debug] Hero currentLevel=1\n";
            }
        }
        else if (keyPressed->code == sf::Keyboard::Key::Num3 || keyPressed->code == sf::Keyboard::Key::Numpad3)
        {
            if (m_hero && TerrainAlgorithms::findCollisionMask(m_map, 2))
            {
                m_traversalSystem.cancel(*m_hero);
                m_hero->setCurrentLevel(2);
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

    const EntityMovementResolver movementResolver(m_map, m_sceneEntities, m_traversalSystem);
    m_hero->setVelocity({input.x * m_hero->getSpeed(), input.y * m_hero->getSpeed()});
    movementResolver.moveDynamicEntity(*m_hero, m_hero->getVelocity(), dt);

    m_hero->update(dt);

    for (WanderingSceneEntity& wanderer : m_wanderingEntities)
    {
        if (!wanderer.entity)
        {
            continue;
        }

        wanderer.controller.update(*wanderer.entity, dt);
        movementResolver.moveDynamicEntity(*wanderer.entity, wanderer.entity->getVelocity(), dt, m_hero.get());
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
    if (!m_loaded || !m_hero)
    {
        return;
    }

    const std::vector<MapRender::DynamicDrawActor> dynamicActors = buildDynamicDrawActors();
    const std::vector<MapRender::TileRenderOverride> tileOverrides = buildTileRenderOverrides();
    m_renderer.draw(
        target,
        m_map,
        m_textures,
        m_hero->getCurrentLevel(),
        *m_hero,
        m_sceneEntities,
        dynamicActors,
        tileOverrides,
        m_debugOverlay);
}

std::vector<MapRender::DynamicDrawActor> GameManager::buildDynamicDrawActors() const
{
    std::vector<MapRender::DynamicDrawActor> dynamicActors;
    dynamicActors.reserve(m_wanderingEntities.size() + 1);
    dynamicActors.push_back(
        {
            m_hero.get(),
            m_hero->getRenderLevel(),
            m_hero->getSortY(),
            0,
            MapRender::DynamicRenderConstraint::after(m_traversalSystem.renderAfterAnchor(*m_hero)),
        });

    std::size_t stableOrder = 1;
    for (const WanderingSceneEntity& wanderer : m_wanderingEntities)
    {
        if (wanderer.entity)
        {
            dynamicActors.push_back(
                {
                    wanderer.entity,
                    wanderer.entity->getRenderLevel(),
                    wanderer.entity->getSortY(),
                    stableOrder++,
                    MapRender::DynamicRenderConstraint::after(m_traversalSystem.renderAfterAnchor(*wanderer.entity)),
                });
        }
    }

    return dynamicActors;
}

std::vector<MapRender::TileRenderOverride> GameManager::buildTileRenderOverrides() const
{
    std::vector<MapRender::TileRenderOverride> overrides;

    const auto appendActiveRampOverrides =
        [this, &overrides](const BaseEntity* entity)
    {
        if (!entity)
        {
            return;
        }

        if (const RampSurface* activeRamp = m_traversalSystem.activeRampSurface(*entity))
        {
            appendRampUpperPortalTileOverrides(overrides, *activeRamp);
        }
    };

    appendActiveRampOverrides(m_hero.get());

    for (const WanderingSceneEntity& wanderer : m_wanderingEntities)
    {
        appendActiveRampOverrides(wanderer.entity);
    }

    return overrides;
}
