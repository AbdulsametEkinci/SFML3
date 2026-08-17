#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Entity/Hero.hpp"
#include "../Entity/SceneEntity.hpp"
#include "../Map/MapRuntime.hpp"
#include "../Physics/TerrainCollisionMap.hpp"
#include "../Rendering/RenderScene.hpp"
#include "../Rendering/WorldDebugRenderer.hpp"
#include "../Rendering/WorldRenderer.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>

#include <cstddef>
#include <memory>
#include <vector>

class GameManager
{
public:
    [[nodiscard]] bool initialize();

    void handleEvent(const sf::Event& event, sf::RenderWindow& window);
    void update(
        float dt,
        sf::Vector2f heroInput = {},
        sf::Vector2f aiInput = {});
    void render(sf::RenderTarget& target) const;

    [[nodiscard]] int scenePixelWidth() const;
    [[nodiscard]] int scenePixelHeight() const;

private:
    void setHeroLevel(int level);
    MapRuntime m_map;
    TerrainCollisionMap m_terrainCollision;
    Rendering::WorldRenderer m_renderer;
    Rendering::WorldDebugRenderer m_debugRenderer;
    std::vector<Rendering::RenderActor> m_renderActors;
    std::vector<const BaseEntity*> m_collisionEntities;
    std::unique_ptr<Hero> m_hero;
    std::vector<std::unique_ptr<BaseEntity>> m_sceneEntities;
    float m_animationTime = 0.0f;
    bool m_showDebug = false;
    bool m_loaded = false;
};
