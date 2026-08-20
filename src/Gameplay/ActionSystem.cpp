#include "ActionSystem.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
constexpr float directionEpsilon = 0.001f;

bool hasDirection(const std::optional<sf::Vector2f>& direction)
{
    return direction &&
           (std::abs(direction->x) > directionEpsilon ||
            std::abs(direction->y) > directionEpsilon);
}

float squaredDistanceToRect(sf::Vector2f point, sf::FloatRect rect)
{
    const float nearestX = std::clamp(
        point.x,
        rect.position.x,
        rect.position.x + rect.size.x);
    const float nearestY = std::clamp(
        point.y,
        rect.position.y,
        rect.position.y + rect.size.y);
    const sf::Vector2f delta{point.x - nearestX, point.y - nearestY};
    return delta.x * delta.x + delta.y * delta.y;
}
}

namespace Gameplay
{
ActionSystem::ActionSystem(
    const CollisionWorld& collisionWorld,
    EntityRegistry& entities,
    const MapRuntime& map)
    : m_entities(entities),
      m_map(map),
      m_attackResolver(collisionWorld, entities)
{
}

void ActionSystem::applyLevelOverrides(const IntentBuffer& intents) const
{
    for (const Intent& intent : intents)
    {
        if (const auto* level =
                std::get_if<LevelOverrideIntent>(&intent))
        {
            apply(*level);
        }
    }
}

void ActionSystem::startAttacks(const IntentBuffer& intents) const
{
    for (const Intent& intent : intents)
    {
        if (const auto* attack = std::get_if<AttackIntent>(&intent))
        {
            apply(*attack);
        }
    }
}

void ActionSystem::completeBuildings(const IntentBuffer& intents) const
{
    for (const Intent& intent : intents)
    {
        if (const auto* build = std::get_if<BuildIntent>(&intent))
        {
            apply(*build);
        }
    }
}

void ActionSystem::apply(const LevelOverrideIntent& intent) const
{
    BaseEntity* actor = m_entities.find(intent.actor);
    if (!actor || intent.level < 0 ||
        intent.level >= static_cast<int>(m_map.levels.size()))
    {
        return;
    }

    actor->rampTraversal().activeRampId = std::nullopt;
    actor->level().current = intent.level;
    std::cout << "[ActionSystem] Controlled entity level="
              << intent.level << "\n";
}

void ActionSystem::apply(const AttackIntent& intent) const
{
    BaseEntity* actor = m_entities.find(intent.actor);
    if (!actor || !actor->attack())
    {
        return;
    }

    if (hasDirection(intent.direction))
    {
        actor->facing().face(*intent.direction);
    }
    const HorizontalFacing horizontal = actor->facing().horizontal();
    const FacingDirection direction = hasDirection(intent.direction)
                                          ? actor->facing().direction()
                                          : (horizontal == HorizontalFacing::Left
                                                 ? FacingDirection::Left
                                                 : FacingDirection::Right);
    if (actor->action().startAttack(
            actor->attack()->profile.duration,
            horizontal,
            direction))
    {
        if (actor->motion())
        {
            actor->motion()->velocity = {};
        }
        m_attackResolver.resolve(*actor);
    }
}

void ActionSystem::apply(const BuildIntent& intent) const
{
    BaseEntity* builder = m_entities.find(intent.actor);
    if (!builder)
    {
        return;
    }

    for (const EntityRegistry::Record& record : m_entities.records())
    {
        if (!record.entity || record.id == intent.actor)
        {
            continue;
        }

        const std::optional<BuildingComponent>& building =
            record.entity->building();
        if (!building || building->isConstructed())
        {
            continue;
        }

        const sf::FloatRect worldFootprint{
            record.entity->transform().position +
                building->footprint().position,
            building->footprint().size,
        };
        const float allowedDistance = building->interactionDistance();
        if (squaredDistanceToRect(
                builder->transform().position,
                worldFootprint) <= allowedDistance * allowedDistance)
        {
            record.entity->building()->completeConstruction();
            std::cout << "[Building] Constructed "
                      << record.instanceId << "\n";
        }
    }
}
}
