#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Entity/Hero.hpp"
#include "../Entity/SceneEntity.hpp"
#include "../Map/MapRuntime.hpp"
#include "../Physics/TerrainCollisionMap.hpp"
#include "../Rendering/RenderScene.hpp"
#include "../Rendering/WorldDebugRenderer.hpp"
#include "../Rendering/WorldRenderer.hpp"
#include "../UI/WorldUiRenderer.hpp"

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
        sf::Vector2f lancerInput = {});
    void render(sf::RenderTarget& target) const;

    [[nodiscard]] int scenePixelWidth() const;
    [[nodiscard]] int scenePixelHeight() const;
    [[nodiscard]] sf::Vector2f cameraFocusPosition() const;

private:
    void setHeroLevel(int level);
    MapRuntime m_map;
    TerrainCollisionMap m_terrainCollision;
    Rendering::WorldRenderer m_renderer;
    Rendering::WorldDebugRenderer m_debugRenderer;
    UI::WorldUiRenderer m_worldUiRenderer;
    std::vector<Rendering::RenderActor> m_renderActors;
    std::vector<const BaseEntity*> m_collisionEntities;
    std::vector<BaseEntity*> m_gameplayEntities;
    std::unique_ptr<Hero> m_hero;
    SceneEntity* m_lancer = nullptr;
    std::vector<std::unique_ptr<BaseEntity>> m_sceneEntities;
    float m_animationTime = 0.0f;
    bool m_heroAttackRequested = false;
    bool m_heroAttackKeyDown = false;
    bool m_lancerAttackRequested = false;
    bool m_lancerAttackKeyDown = false;
    bool m_showDebug = false;
    bool m_loaded = false;
};
