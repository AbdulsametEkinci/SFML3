#include "ActionSystem.hpp"

#include "CollisionBodyAdapter.hpp"
#include "../Physics/CollisionWorld.hpp"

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

}

namespace Gameplay
{
ActionSystem::ActionSystem(
    CollisionWorld& collisionWorld,
    EntityRegistry& entities,
    const MapRuntime& map)
    : m_collisionWorld(collisionWorld),
      m_entities(entities),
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
    m_collisionWorld.updateBody(
        CollisionBodyAdapter::fromEntity(intent.actor, *actor));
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
        m_attackResolver.resolve(intent.actor, *actor);
    }
}

}
