#pragma once

#include "RenderScene.hpp"
#include "../Map/MapRuntime.hpp"
#include "../Presentation/WorldSnapshot.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <vector>

namespace Rendering
{
class WorldDebugRenderer
{
public:
    void draw(
        sf::RenderTarget& target,
        const MapRuntime& map,
        const RenderScene& scene,
        const Presentation::WorldDebugSnapshot& snapshot) const;
};
}
