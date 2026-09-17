#pragma once

#include "GameplayIntent.hpp"
#include "../World/GameWorld.hpp"

#include <cstdint>
#include <vector>

namespace Gameplay
{
class UnitOrderSystem
{
public:
    void clear();
    void apply(const IntentBuffer& intents, World::GameWorld& world);
    // Combat units are aggressive by default. This also converts a Guard
    // order whose protected entity was destroyed back into autonomous combat.
    void maintainAutonomousDefaults(World::GameWorld& world);

private:
    void assignAutonomousOrder(
        std::vector<EntityId> actors,
        World::GameWorld& world);

    std::uint64_t m_nextOrderId = 1;
};
}
