#include "ActionSystem.hpp"

#include "CollisionBodyAdapter.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <cmath>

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
    GameplayEventBuffer& outEvents)
{
    for (const Intent& intent : intents)
    {
        if (const auto* attack = std::get_if<AttackIntent>(&intent))
        {
            apply(*attack, outEvents);
        }
    }
}

void ActionSystem::resolveAttackImpacts(
    GameplayEventBuffer& outEvents)
{
    for (const EntityId& id : m_entities.ids())
    {
        ActionComponent* action = m_components.getAction(id);
        if (!action || !action->consumeAttackImpact())
        {
            continue;
        }
        m_attackResolver.resolve(id, outEvents, /*applyDamage=*/false);
    }
}

void ActionSystem::resolveFinishedAttacks(
    GameplayEventBuffer& outEvents)
{
    for (const EntityId& id : m_entities.ids())
    {
        ActionComponent* action = m_components.getAction(id);
        if (!action || !action->consumeAttackFinished())
        {
            continue;
        }
        m_attackResolver.resolve(id, outEvents, /*applyDamage=*/true);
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
}

void ActionSystem::apply(
    const AttackIntent& intent,
    GameplayEventBuffer& outEvents)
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
    const AttackProfile& profile = attackComponent->profile;
    if (!actorAction->canStartAttack(profile.duration))
    {
        return;
    }

    // The swing sound is a presentation cue, but it is emitted here the
    // moment the attack genuinely starts (state flips to Attacking) so audio
    // follows the gameplay decision instead of sampling the drawn animation.
    // The variant is settled by startAttack, keeping the clip paired to the
    // swing the animation will play.
    const bool started = actorAction->startAttack(
        profile.duration,
        profile.impactFraction,
        horizontal,
        direction,
        profile.variantCount);
    if (!started)
    {
        return;
    }
    outEvents.emplace_back(
        SwingCue{
            intent.actor,
            m_entities.kind(intent.actor),
            actorAction->attackVariant(),
            m_components.getTransform(intent.actor)->position,
        });
    if (MotionComponent* motion =
            m_components.getMotion(intent.actor))
    {
        motion->velocity = {};
    }
    // Damage is NOT applied here. The attack plays its animation first and
    // a combat system resolves it on impact (feedback) and when the
    // animation finishes (authoritative damage).
}

}
