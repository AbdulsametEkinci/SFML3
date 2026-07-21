#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Entity/Hero.hpp"
#include "../Entity/SceneEntity.hpp"
#include "../Entity/WanderController.hpp"
#include "../Map/MapRenderer.hpp"
#include "../Map/MapRuntime.hpp"
#include "../Map/TextureManager.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>

#include <map>
#include <memory>
#include <vector>

class GameManager
{
public:
    [[nodiscard]] bool initialize();

    void handleEvent(const sf::Event& event, sf::RenderWindow& window);
    void update(float dt);
    void render(sf::RenderTarget& target) const;

private:
    struct WanderingSceneEntity
    {
        SceneEntity* entity = nullptr;
        WanderController controller;
    };

    struct ActiveTraversal
    {
        const SceneEntity* anchor = nullptr;
        int entryLevel = 0;
    };

    void moveDynamicEntity(
        BaseEntity& entity,
        sf::Vector2f velocity,
        float dt,
        const BaseEntity* extraBlocker = nullptr);
    [[nodiscard]] const SceneEntity* findTraversalEntry(
        const BaseEntity& entity,
        sf::Vector2f velocity,
        float dt) const;
    void moveEntityWithMapCollision(
        BaseEntity& entity,
        sf::Vector2f velocity,
        float dt,
        const CollisionMask& mask,
        const BaseEntity* extraBlocker = nullptr) const;
    [[nodiscard]] bool canOccupyMapCollision(
        const BaseEntity& entity,
        const CollisionMask& mask,
        const BaseEntity* extraBlocker) const;
    [[nodiscard]] bool hitsTraversalGroundBarrier(const BaseEntity& entity) const;
    void moveEntityOnTraversal(BaseEntity& entity, sf::Vector2f velocity, float dt, const TraversalSurface& surface) const;
    void updateTraversalExit(BaseEntity& entity, ActiveTraversal& traversal);
    [[nodiscard]] const BaseEntity* findTraversalRenderAfterAnchor(const BaseEntity& actor) const;
    [[nodiscard]] const OccluderGroup* findTraversalRenderAfterPackage(const BaseEntity& actor) const;
    [[nodiscard]] const OccluderGroup* findTraversalExitPackage(const TraversalSurface& surface, int lowerLevel) const;

    MapRuntime m_map;
    TextureManager m_textures;
    MapRenderer m_renderer;
    std::unique_ptr<Hero> m_hero;
    std::vector<std::unique_ptr<BaseEntity>> m_sceneEntities;
    std::vector<WanderingSceneEntity> m_wanderingEntities;
    std::vector<SceneEntity*> m_traversalEntities;
    std::map<const BaseEntity*, ActiveTraversal> m_activeTraversals;
    bool m_debugOverlay = false;
    bool m_loaded = false;
};
