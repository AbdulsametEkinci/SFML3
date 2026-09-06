#pragma once

#include "GameplayEvent.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
class EntityStateSystem
{
public:
    void update(
        EntityRegistry& entities,
        ComponentRegistry& components,
        float dt,
        GameplayEventBuffer& outEvents) const;
};
}
