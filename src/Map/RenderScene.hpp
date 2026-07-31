#pragma once

#include "MapRuntime.hpp"
#include "../Entity/BaseEntity.hpp"

#include <vector>

namespace MapRender
{
struct RenderActor
{
    const BaseEntity* entity = nullptr;
    int level = 0;
    sf::Vector2f sortPosition;
};

struct RenderScene
{
    const MapRuntime& map;
    const std::vector<RenderActor>& actors;
};
}
