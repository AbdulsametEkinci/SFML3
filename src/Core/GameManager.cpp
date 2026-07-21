#include "GameManager.hpp"

#include "../Entity/EntityFactory.hpp"
#include "../Entity/EntityAnimationResources.hpp"
#include "../Entity/HeroAnimationResources.hpp"
#include "../Map/LdtkWorldLoader.hpp"
#include "../Map/TerrainAlgorithms.hpp"
#include "../Map/TraversalGeometry.hpp"
#include "../Physics/GridCollision.hpp"

#include <SFML/Window/Keyboard.hpp>

#include <cstdlib>
#include <cmath>
#include <iostream>
#include <limits>
#include <optional>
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

sf::Vector2f collisionCenter(const BaseEntity& entity)
{
    const sf::FloatRect collision = entity.getWorldCollisionRect();
    return {
        collision.position.x + collision.size.x * 0.5f,
        collision.position.y + collision.size.y * 0.5f,
    };
}

sf::FloatRect translatedCollision(const BaseEntity& entity, sf::Vector2f displacement)
{
    sf::FloatRect collision = entity.getWorldCollisionRect();
    collision.position += displacement;
    return collision;
}

bool rectsOverlap(const sf::FloatRect& lhs, const sf::FloatRect& rhs)
{
    return lhs.position.x < rhs.position.x + rhs.size.x && lhs.position.x + lhs.size.x > rhs.position.x &&
           lhs.position.y < rhs.position.y + rhs.size.y && lhs.position.y + lhs.size.y > rhs.position.y;
}

GridPos cellAtPoint(sf::Vector2f point, int gridSize)
{
    if (gridSize <= 0)
    {
        return {};
    }

    return {
        static_cast<int>(std::floor(point.x / static_cast<float>(gridSize))),
        static_cast<int>(std::floor(point.y / static_cast<float>(gridSize))),
    };
}

bool cellsAreNear(GridPos lhs, GridPos rhs)
{
    return std::abs(lhs.x - rhs.x) <= 1 && std::abs(lhs.y - rhs.y) <= 1;
}

float distanceSquared(sf::Vector2f lhs, sf::Vector2f rhs)
{
    const sf::Vector2f delta = lhs - rhs;
    return delta.x * delta.x + delta.y * delta.y;
}

sf::Vector2f normalizedOrZero(sf::Vector2f vector)
{
    const float length = std::sqrt(vector.x * vector.x + vector.y * vector.y);
    if (length <= 0.0001f)
    {
        return {};
    }

    return {vector.x / length, vector.y / length};
}

float signedDepthTowardInterior(
    const LineSegment& boundary,
    sf::Vector2f interiorReference,
    sf::Vector2f point)
{
    const float referenceSide = TraversalGeometry::sideOf(boundary, interiorReference);
    const float direction = referenceSide >= 0.0f ? 1.0f : -1.0f;
    return TraversalGeometry::sideOf(boundary, point) * direction;
}

bool movesTowardInterior(
    const LineSegment& boundary,
    sf::Vector2f interiorReference,
    sf::Vector2f currentPoint,
    sf::Vector2f candidatePoint)
{
    constexpr float movementEpsilon = 0.001f;
    return signedDepthTowardInterior(boundary, interiorReference, candidatePoint) >
           signedDepthTowardInterior(boundary, interiorReference, currentPoint) + movementEpsilon;
}

bool pointIsBelowOffset(const TraversalSurface& surface, sf::Vector2f point)
{
    constexpr float tolerance = 0.001f;
    return TraversalGeometry::sideOf(surface.offset, point) >= -tolerance;
}

bool outsideThrough(const LineSegment& boundary, sf::Vector2f interiorReference, sf::Vector2f point)
{
    constexpr float tolerance = 0.5f;
    return signedDepthTowardInterior(boundary, interiorReference, point) < -tolerance;
}

bool collisionHitsSideWall(
    const sf::FloatRect& collision,
    CollisionShape shape,
    const TraversalSurface& surface)
{
    return TraversalGeometry::overlaps(collision, shape, surface.sideA) ||
           TraversalGeometry::overlaps(collision, shape, surface.sideB);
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
    m_traversalEntities.clear();
    m_activeTraversals.clear();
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
            m_traversalEntities.push_back(entity.get());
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
                m_activeTraversals.erase(m_hero.get());
                m_hero->setCurrentLevel(0);
                std::cout << "[Debug] Hero currentLevel=0\n";
            }
        }
        else if (keyPressed->code == sf::Keyboard::Key::Num2 || keyPressed->code == sf::Keyboard::Key::Numpad2)
        {
            if (m_hero && TerrainAlgorithms::findCollisionMask(m_map, 1))
            {
                m_activeTraversals.erase(m_hero.get());
                m_hero->setCurrentLevel(1);
                std::cout << "[Debug] Hero currentLevel=1\n";
            }
        }
        else if (keyPressed->code == sf::Keyboard::Key::Num3 || keyPressed->code == sf::Keyboard::Key::Numpad3)
        {
            if (m_hero && TerrainAlgorithms::findCollisionMask(m_map, 2))
            {
                m_activeTraversals.erase(m_hero.get());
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

    m_hero->setVelocity({input.x * m_hero->getSpeed(), input.y * m_hero->getSpeed()});
    moveDynamicEntity(*m_hero, m_hero->getVelocity(), dt);

    m_hero->update(dt);

    for (WanderingSceneEntity& wanderer : m_wanderingEntities)
    {
        if (!wanderer.entity)
        {
            continue;
        }

        wanderer.controller.update(*wanderer.entity, dt);
        moveDynamicEntity(*wanderer.entity, wanderer.entity->getVelocity(), dt, m_hero.get());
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

    std::vector<MapRender::DynamicDrawActor> dynamicActors;
    dynamicActors.reserve(m_wanderingEntities.size() + 1);
    dynamicActors.push_back(
        {
            m_hero.get(),
            m_hero->getCurrentLevel(),
            m_hero->getSortY(),
            0,
            findTraversalRenderAfterAnchor(*m_hero),
            findTraversalRenderAfterPackage(*m_hero),
        });

    std::size_t stableOrder = 1;
    for (const WanderingSceneEntity& wanderer : m_wanderingEntities)
    {
        if (wanderer.entity)
        {
            dynamicActors.push_back(
                {
                    wanderer.entity,
                    wanderer.entity->getCurrentLevel(),
                    wanderer.entity->getSortY(),
                    stableOrder++,
                    findTraversalRenderAfterAnchor(*wanderer.entity),
                    findTraversalRenderAfterPackage(*wanderer.entity),
                });
        }
    }

    m_renderer.draw(target, m_map, m_textures, *m_hero, m_sceneEntities, dynamicActors, m_debugOverlay);
}

const BaseEntity* GameManager::findTraversalRenderAfterAnchor(const BaseEntity& actor) const
{
    const auto active = m_activeTraversals.find(&actor);
    if (active == m_activeTraversals.end() || !active->second.anchor)
    {
        return nullptr;
    }

    return active->second.anchor;
}

const OccluderGroup* GameManager::findTraversalRenderAfterPackage(const BaseEntity& actor) const
{
    const auto active = m_activeTraversals.find(&actor);
    if (active == m_activeTraversals.end() || !active->second.anchor)
    {
        return nullptr;
    }

    const std::optional<TraversalSurface> surface = active->second.anchor->getWorldTraversalSurface();
    if (!surface)
    {
        return nullptr;
    }

    return findTraversalExitPackage(*surface, active->second.anchor->getCurrentLevel());
}

const OccluderGroup* GameManager::findTraversalExitPackage(const TraversalSurface& surface, int lowerLevel) const
{
    const int upperLevel = lowerLevel + 1;
    const sf::Vector2f entranceMidpoint = TraversalGeometry::midpoint(surface.entrance);
    const sf::Vector2f exitMidpoint = TraversalGeometry::midpoint(surface.exit);
    const sf::Vector2f exitDirection = normalizedOrZero(exitMidpoint - entranceMidpoint);
    const sf::Vector2f samplePoint = exitMidpoint + exitDirection * (static_cast<float>(m_map.gridSize) * 0.5f);
    const GridPos sampleCell = cellAtPoint(samplePoint, m_map.gridSize);

    const OccluderGroup* bestPackage = nullptr;
    float bestDistance = std::numeric_limits<float>::max();
    for (const OccluderGroup& package : m_map.occluderGroups)
    {
        if (package.targetLevel != lowerLevel || package.sourceLevel != upperLevel)
        {
            continue;
        }

        for (const VisualTile* tile : package.visualTiles)
        {
            if (!tile || tile->levelIndex != upperLevel || !cellsAreNear(tile->cell, sampleCell))
            {
                continue;
            }

            const sf::Vector2f tileCenter{
                tile->position.x + static_cast<float>(m_map.gridSize) * 0.5f,
                tile->position.y + static_cast<float>(m_map.gridSize) * 0.5f,
            };
            const float distance = distanceSquared(samplePoint, tileCenter);
            if (distance < bestDistance)
            {
                bestDistance = distance;
                bestPackage = &package;
            }
        }
    }

    if (bestPackage)
    {
        return bestPackage;
    }

    for (const OccluderGroup& package : m_map.occluderGroups)
    {
        if (package.targetLevel != lowerLevel || package.sourceLevel != upperLevel)
        {
            continue;
        }

        const float distance = std::abs(package.sortY - exitMidpoint.y);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            bestPackage = &package;
        }
    }

    return bestPackage;
}

void GameManager::moveDynamicEntity(
    BaseEntity& entity,
    sf::Vector2f velocity,
    float dt,
    const BaseEntity* extraBlocker)
{
    const auto active = m_activeTraversals.find(&entity);
    if (active != m_activeTraversals.end())
    {
        if (active->second.anchor)
        {
            if (const std::optional<TraversalSurface> surface = active->second.anchor->getWorldTraversalSurface())
            {
                moveEntityOnTraversal(entity, velocity, dt, *surface);
                updateTraversalExit(entity, active->second);
                return;
            }
        }

        m_activeTraversals.erase(active);
    }

    if (const SceneEntity* entry = findTraversalEntry(entity, velocity, dt))
    {
        const int entryLevel = entity.getCurrentLevel();
        ActiveTraversal& traversal = m_activeTraversals[&entity];
        traversal.anchor = entry;
        traversal.entryLevel = entryLevel;

        entity.setCurrentLevel(entry->getCurrentLevel());
        if (const std::optional<TraversalSurface> surface = entry->getWorldTraversalSurface())
        {
            moveEntityOnTraversal(entity, velocity, dt, *surface);
            updateTraversalExit(entity, traversal);
        }
        return;
    }

    if (const CollisionMask* mask = TerrainAlgorithms::findCollisionMask(m_map, entity.getCurrentLevel()))
    {
        moveEntityWithMapCollision(entity, velocity, dt, *mask, extraBlocker);
    }
}

void GameManager::moveEntityWithMapCollision(
    BaseEntity& entity,
    sf::Vector2f velocity,
    float dt,
    const CollisionMask& mask,
    const BaseEntity* extraBlocker) const
{
    const sf::Vector2f start = entity.getPosition();

    entity.setPosition({start.x + velocity.x * dt, start.y});
    if (!canOccupyMapCollision(entity, mask, extraBlocker))
    {
        entity.setPosition(start);
    }

    const sf::Vector2f afterX = entity.getPosition();
    entity.setPosition({afterX.x, afterX.y + velocity.y * dt});
    if (!canOccupyMapCollision(entity, mask, extraBlocker))
    {
        entity.setPosition(afterX);
    }
}

bool GameManager::canOccupyMapCollision(
    const BaseEntity& entity,
    const CollisionMask& mask,
    const BaseEntity* extraBlocker) const
{
    return GridCollision::canOccupyWorldArea(entity, mask, m_map.gridSize, m_sceneEntities, extraBlocker) &&
           !hitsTraversalGroundBarrier(entity);
}

bool GameManager::hitsTraversalGroundBarrier(const BaseEntity& entity) const
{
    for (const SceneEntity* anchor : m_traversalEntities)
    {
        if (!anchor || entity.getCurrentLevel() != anchor->getCurrentLevel())
        {
            continue;
        }

        const std::optional<TraversalSurface> surface = anchor->getWorldTraversalSurface();
        if (!surface || !rectsOverlap(entity.getWorldCollisionRect(), surface->bounds))
        {
            continue;
        }

        if (TraversalGeometry::overlaps(entity.getWorldCollisionRect(), entity.getCollisionShape(), surface->offset) ||
            TraversalGeometry::overlaps(entity.getWorldCollisionRect(), entity.getCollisionShape(), surface->ground))
        {
            return true;
        }
    }

    return false;
}

const SceneEntity* GameManager::findTraversalEntry(
    const BaseEntity& entity,
    sf::Vector2f velocity,
    float dt) const
{
    if (velocity.x == 0.0f && velocity.y == 0.0f)
    {
        return nullptr;
    }

    const sf::Vector2f currentCenter = collisionCenter(entity);
    const sf::Vector2f displacement{velocity.x * dt, velocity.y * dt};
    const sf::FloatRect candidateCollision = translatedCollision(entity, displacement);
    const sf::Vector2f candidateCenter{
        candidateCollision.position.x + candidateCollision.size.x * 0.5f,
        candidateCollision.position.y + candidateCollision.size.y * 0.5f,
    };

    for (const SceneEntity* anchor : m_traversalEntities)
    {
        if (!anchor)
        {
            continue;
        }

        const std::optional<TraversalSurface> surface = anchor->getWorldTraversalSurface();
        if (!surface || !rectsOverlap(candidateCollision, surface->bounds))
        {
            continue;
        }

        if (!TraversalGeometry::overlaps(candidateCollision, entity.getCollisionShape(), *surface))
        {
            continue;
        }

        const int lowerLevel = anchor->getCurrentLevel();
        if (entity.getCurrentLevel() == lowerLevel)
        {
            if (!pointIsBelowOffset(*surface, candidateCenter))
            {
                continue;
            }

            const bool touchesEntrance =
                TraversalGeometry::overlaps(candidateCollision, entity.getCollisionShape(), surface->entrance);
            const bool crossesEntrance =
                outsideThrough(surface->entrance, TraversalGeometry::midpoint(surface->exit), currentCenter) &&
                !outsideThrough(surface->entrance, TraversalGeometry::midpoint(surface->exit), candidateCenter);
            if ((touchesEntrance || crossesEntrance) &&
                movesTowardInterior(surface->entrance, TraversalGeometry::midpoint(surface->exit), currentCenter, candidateCenter))
            {
                return anchor;
            }
        }
        else if (entity.getCurrentLevel() == lowerLevel + 1)
        {
            const bool touchesExit =
                TraversalGeometry::overlaps(candidateCollision, entity.getCollisionShape(), surface->exit);
            const bool crossesExit =
                outsideThrough(surface->exit, TraversalGeometry::midpoint(surface->entrance), currentCenter) &&
                !outsideThrough(surface->exit, TraversalGeometry::midpoint(surface->entrance), candidateCenter);
            if ((touchesExit || crossesExit) &&
                movesTowardInterior(surface->exit, TraversalGeometry::midpoint(surface->entrance), currentCenter, candidateCenter))
            {
                return anchor;
            }
        }
    }

    return nullptr;
}

void GameManager::moveEntityOnTraversal(
    BaseEntity& entity,
    sf::Vector2f velocity,
    float dt,
    const TraversalSurface& surface) const
{
    const auto canOccupyTraversal = [&entity, &surface]()
    {
        return !collisionHitsSideWall(entity.getWorldCollisionRect(), entity.getCollisionShape(), surface);
    };

    const sf::Vector2f start = entity.getPosition();

    entity.setPosition({start.x + velocity.x * dt, start.y});
    if (!canOccupyTraversal())
    {
        entity.setPosition(start);
    }

    const sf::Vector2f afterX = entity.getPosition();
    entity.setPosition({afterX.x, afterX.y + velocity.y * dt});
    if (!canOccupyTraversal())
    {
        entity.setPosition(afterX);
    }
}

void GameManager::updateTraversalExit(BaseEntity& entity, ActiveTraversal& traversal)
{
    if (!traversal.anchor)
    {
        m_activeTraversals.erase(&entity);
        return;
    }

    const std::optional<TraversalSurface> surface = traversal.anchor->getWorldTraversalSurface();
    if (!surface)
    {
        m_activeTraversals.erase(&entity);
        return;
    }

    const int lowerLevel = traversal.anchor->getCurrentLevel();
    const sf::Vector2f center = collisionCenter(entity);
    const bool overlapsSurface =
        TraversalGeometry::overlaps(entity.getWorldCollisionRect(), entity.getCollisionShape(), *surface);
    entity.setCurrentLevel(lowerLevel);

    if (overlapsSurface)
    {
        return;
    }

    const int upperLevel = lowerLevel + 1;
    if (outsideThrough(surface->exit, TraversalGeometry::midpoint(surface->entrance), center))
    {
        entity.setCurrentLevel(upperLevel);
        m_activeTraversals.erase(&entity);
        return;
    }

    if (outsideThrough(surface->entrance, TraversalGeometry::midpoint(surface->exit), center))
    {
        entity.setCurrentLevel(lowerLevel);
        m_activeTraversals.erase(&entity);
        return;
    }

    entity.setCurrentLevel(traversal.entryLevel);
    m_activeTraversals.erase(&entity);
}
