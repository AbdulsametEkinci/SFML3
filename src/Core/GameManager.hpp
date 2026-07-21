#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Entity/Hero.hpp"
#include "../Entity/SceneEntity.hpp"
#include "../Entity/WanderController.hpp"
#include "../Map/MapRenderer.hpp"
#include "../Map/MapRuntime.hpp"
#include "../Map/TextureManager.hpp"
#include "../Physics/TraversalSystem.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>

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

    void moveDynamicEntity(
        BaseEntity& entity,
        sf::Vector2f velocity,
        float dt,
        const BaseEntity* extraBlocker = nullptr);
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

    MapRuntime m_map;
    TextureManager m_textures;
    MapRenderer m_renderer;
    std::unique_ptr<Hero> m_hero;
    std::vector<std::unique_ptr<BaseEntity>> m_sceneEntities;
    std::vector<WanderingSceneEntity> m_wanderingEntities;
    TraversalSystem m_traversalSystem;
    bool m_debugOverlay = false;
    bool m_loaded = false;
};
