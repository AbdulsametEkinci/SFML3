#pragma once

#include "../Navigation/NavigationSystem.hpp"
#include "../World/GameWorld.hpp"

#include <vector>

class CollisionWorld;

namespace Gameplay
{
// Route authority for units carrying a persistent combat order. Tactical
// systems write NavigationGoalComponent; this system owns route lifecycle and
// publishes one path tangent for CombatSteeringSystem.
class CombatNavigationSystem
{
public:
    void clear();
    void resolve(
        World::GameWorld& world,
        Navigation::System& navigation,
        CollisionWorld& collisionWorld,
        float dt);

private:
    std::vector<GridCell> m_goals;
};
}
