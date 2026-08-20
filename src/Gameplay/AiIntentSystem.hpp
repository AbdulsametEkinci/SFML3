#pragma once

#include "ControlAssignments.hpp"
#include "GameplayIntent.hpp"
#include "RouteFollowerSystem.hpp"
#include "../World/GameWorld.hpp"

#include <vector>

namespace Gameplay
{
class AiIntentSystem
{
public:
    void configure(const World::GameWorld& world);
    void bindRoute(
        EntityId entity,
        std::vector<sf::Vector2f> points);
    void collect(
        const World::GameWorld& world,
        const ControlAssignments& controls,
        float dt,
        IntentBuffer& outIntents);

private:
    struct Binding
    {
        EntityId entity;
        RouteFollowerState follower;
    };

    std::vector<Binding> m_routes;
    RouteFollowerSystem m_routeFollower;
};
}
