#pragma once

#include "../Entity/Hero.hpp"
#include "../Entity/StaticEntity.hpp"
#include "../Map/MapRenderer.hpp"
#include "../Map/MapRuntime.hpp"
#include "../Map/TextureManager.hpp"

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
    MapRuntime m_map;
    TextureManager m_textures;
    MapRenderer m_renderer;
    std::unique_ptr<Hero> m_hero;
    std::vector<std::unique_ptr<StaticEntity>> m_staticEntities;
    bool m_debugOverlay = false;
    bool m_loaded = false;
};
