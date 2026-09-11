#pragma once
#include "GameplayIntent.hpp"
#include "../Navigation/NavigationGrid.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/ComponentRegistry.hpp"

namespace Navigation { class System; }

namespace Gameplay
{
// Navigation needs no inventory, stockpile, resource reservation or work policy.
struct WorkerApproachContext
{
    ComponentRegistry& components;
    const Navigation::Grid& navigationGrid;
    const CollisionWorld& collisionWorld;
    Navigation::System& navigation;
    IntentBuffer& outIntents;
    float dt;
};
enum class WorkerApproachResult { Arrived, Moving, Unreachable };
class WorkerApproach
{
public:
    [[nodiscard]] WorkerApproachResult advance(
        EntityId worker, EntityId target, const WorkerApproachContext& context) const;
    void idle(EntityId worker, const WorkerApproachContext& context) const;
};
}
