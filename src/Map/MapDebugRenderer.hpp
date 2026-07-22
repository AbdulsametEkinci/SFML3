#pragma once

#include "MapRuntime.hpp"
#include "../Entity/BaseEntity.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <memory>
#include <vector>

class MapDebugRenderer
{
public:
    static void draw(
        sf::RenderTarget& target,
        const MapRuntime& map,
        const BaseEntity& focusEntity,
        int contextLevel,
        const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities);
};
