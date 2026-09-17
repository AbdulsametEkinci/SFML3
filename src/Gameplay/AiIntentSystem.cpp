#include "AiIntentSystem.hpp"

#include <algorithm>
#include <utility>

namespace Gameplay
{
void AiIntentSystem::configure(const World::GameWorld& world)
{
    m_routes.clear();
    const EntityRegistry& entities = world.entities();
    const ComponentRegistry& components = world.components();
    for (const EntitySpawn& spawn : world.map().entitySpawns)
    {
        const EntityId entityId = spawn.id;
        if (!entities.contains(entityId) ||
            spawn.movementPoints.empty())
        {
            continue;
        }
        const MotionComponent* motion = components.getMotion(entityId);
        if (!motion || motion->speed <= 0.0f)
        {
            continue;
        }

        bindRoute(entityId, spawn.movementPoints);
    }
}

void AiIntentSystem::bindRoute(
    EntityId entity,
    std::vector<sf::Vector2f> points)
{
    if (!entity)
    {
        return;
    }

    const auto existing = std::find_if(
        m_routes.begin(),
        m_routes.end(),
        [entity](const Binding& binding)
        {
            return binding.entity == entity;
        });
    if (existing != m_routes.end())
    {
        existing->follower = {std::move(points), 0};
        return;
    }
    m_routes.push_back({entity, {std::move(points), 0}});
}

void AiIntentSystem::collect(
    const World::GameWorld& world,
    const ControlAssignments& controls,
    float dt,
    IntentBuffer& outIntents)
{
    const EntityRegistry& entities = world.entities();
    const ComponentRegistry& components = world.components();
    for (Binding& binding : m_routes)
    {
        if (controls.contains(binding.entity))
        {
            continue;
        }

        if (!entities.contains(binding.entity))
        {
            continue;
        }
        const MotionComponent* motion =
            components.getMotion(binding.entity);
        if (!motion || motion->speed <= 0.0f)
        {
            continue;
        }

        const sf::Vector2f position =
            components.getTransform(binding.entity)->position;
        outIntents.emplace_back(
            MoveIntent{
                binding.entity,
                m_routeFollower.movementDirection(
                    binding.follower,
                    position,
                    motion->speed,
                    dt),
                1.0f,
                MoveIntentAuthority::ScriptedRoute,
            });
    }
}
}
