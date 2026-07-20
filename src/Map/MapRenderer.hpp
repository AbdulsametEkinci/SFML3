#pragma once

#include "MapRuntime.hpp"
#include "TextureManager.hpp"
#include "../Entity/BaseEntity.hpp"
#include "../Entity/Hero.hpp"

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
        const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
        bool debugOverlay) const;
};
