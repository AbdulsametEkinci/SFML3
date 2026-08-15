#pragma once

#include "../Entity/BaseEntity.hpp"
#include "../Entity/Hero.hpp"
#include "../Entity/SceneEntity.hpp"
#include "../Entity/WaypointController.hpp"
#include "../Map/MapRuntime.hpp"
#include "../Rendering/LdtkVisualScene.hpp"
#include "../Rendering/RenderActorRegistry.hpp"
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
    void update(float dt, sf::Vector2f input = {});
    void render(sf::RenderTarget& target) const;

    [[nodiscard]] int scenePixelWidth() const;
    [[nodiscard]] int scenePixelHeight() const;

private:
    struct WaypointEntity
    {
        SceneEntity* entity = nullptr;
        WaypointController controller;
    };

    void setHeroLevel(int level);
    MapRuntime m_map;
    Rendering::LdtkVisualScene m_visualScene;
    Rendering::WorldRenderer m_renderer;
    Rendering::RenderActorRegistry m_renderActors;
    std::unique_ptr<Hero> m_hero;
    std::vector<std::unique_ptr<BaseEntity>> m_sceneEntities;
    std::vector<WaypointEntity> m_waypointEntities;
    bool m_showDebugGeometry = false;
    bool m_loaded = false;
};
