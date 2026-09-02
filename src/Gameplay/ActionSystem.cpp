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
    ComponentRegistry& components,
    const MapRuntime& map)
    : m_collisionWorld(collisionWorld),
      m_entities(entities),
      m_components(components),
      m_map(map),
      m_attackResolver(collisionWorld, entities, components)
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

void ActionSystem::startAttacks(
    const IntentBuffer& intents,
    GameplayEventBuffer& outEvents) const
{
    for (const Intent& intent : intents)
    {
        if (const auto* attack = std::get_if<AttackIntent>(&intent))
        {
            apply(*attack, outEvents);
        }
    }
}

void ActionSystem::apply(const LevelOverrideIntent& intent) const
{
    if (!m_entities.contains(intent.actor) ||
        intent.level < 0 ||
        intent.level >= static_cast<int>(m_map.levels.size()))
    {
        return;
    }

    RampTraversalComponent* ramp = m_components.getRampTraversal(intent.actor);
    if (ramp)
    {
        ramp->activeRampId = std::nullopt;
    }
    LevelComponent* level = m_components.getLevel(intent.actor);
    if (level)
    {
        level->current = intent.level;
    }
    m_collisionWorld.updateBody(
        CollisionBodyAdapter::fromEntity(intent.actor, m_components));
    std::cout << "[ActionSystem] Controlled entity level="
              << intent.level << "\n";
}

void ActionSystem::apply(
    const AttackIntent& intent,
    GameplayEventBuffer& outEvents) const
{
    if (!m_entities.contains(intent.actor))
    {
        return;
    }

    AttackComponent* attackComponent =
        m_components.getAttack(intent.actor);
    if (!attackComponent)
    {
        return;
    }
    FacingComponent* actorFacing = m_components.getFacing(intent.actor);
    ActionComponent* actorAction = m_components.getAction(intent.actor);
    if (!actorFacing || !actorAction)
    {
        return;
    }

    if (hasDirection(intent.direction))
    {
        actorFacing->face(*intent.direction);
    }
    const HorizontalFacing horizontal = actorFacing->horizontal();
    const FacingDirection direction = hasDirection(intent.direction)
                                          ? actorFacing->direction()
                                          : (horizontal == HorizontalFacing::Left
                                                 ? FacingDirection::Left
                                                 : FacingDirection::Right);
    if (actorAction->startAttack(
            attackComponent->profile.duration,
            horizontal,
            direction))
    {
        if (MotionComponent* motion =
                m_components.getMotion(intent.actor))
        {
            motion->velocity = {};
        }
        m_attackResolver.resolve(intent.actor, outEvents);
    }
}

}
