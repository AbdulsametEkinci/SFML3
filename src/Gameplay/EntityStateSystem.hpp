#pragma once

#include "../World/EntityRegistry.hpp"

namespace Gameplay
{
class EntityStateSystem
{
public:
    void update(EntityRegistry& entities, float dt) const;
};
}
