#pragma once

#include "MapRuntime.hpp"
#include "TextureManager.hpp"
#include "../Entity/Hero.hpp"
#include "../Entity/StaticEntity.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <memory>
#include <vector>

class MapRenderer
{
public:
    void draw(
        sf::RenderTarget& target,
        const MapRuntime& map,
        const TextureManager& textures,
        const Hero& hero,
        const std::vector<std::unique_ptr<StaticEntity>>& staticEntities,
        bool debugOverlay) const;

private:
    void drawTile(sf::RenderTarget& target, const TextureManager& textures, const VisualTile& tile) const;
    void drawDebug(sf::RenderTarget& target, const MapRuntime& map, const Hero& hero) const;
};
