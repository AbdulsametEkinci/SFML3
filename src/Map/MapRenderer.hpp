#pragma once

#include "MapRuntime.hpp"
#include "RenderScene.hpp"
#include "TextureManager.hpp"
#include "../Entity/BaseEntity.hpp"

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
        int contextLevel,
        const BaseEntity& focusEntity,
        const std::vector<std::unique_ptr<BaseEntity>>& sceneEntities,
        const std::vector<MapRender::RenderActor>& renderActors,
        bool debugOverlay) const;
};
