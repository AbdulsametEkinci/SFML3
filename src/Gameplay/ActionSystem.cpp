#include "ActionSystem.hpp"

#include "CollisionBodyAdapter.hpp"
#include "CombatTargetQuery.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <algorithm>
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

float projectileFlightDuration(
    sf::Vector2f source,
    sf::Vector2f target,
    const ProjectileAttackProfile& profile)
{
    const sf::Vector2f delta = target - source;
    const float distance = std::sqrt(
        delta.x * delta.x + delta.y * delta.y);
    const float rawDuration = profile.speed > 0.0f
                                  ? distance / profile.speed
                                  : profile.minimumFlightDuration;
    const float minimum = std::max(profile.minimumFlightDuration, 0.01f);
    const float maximum = std::max(profile.maximumFlightDuration, minimum);
    return std::clamp(rawDuration, minimum, maximum);
}

float projectileArcHeight(
    sf::Vector2f source,
    sf::Vector2f target,
    const ProjectileAttackProfile& profile)
{
    const sf::Vector2f delta = target - source;
    const float distance = std::sqrt(
        delta.x * delta.x + delta.y * delta.y);
    const float minimum = std::max(profile.minimumArcHeight, 0.0f);
    const float maximum = std::max(profile.maximumArcHeight, minimum);
    return std::clamp(
        distance * profile.arcHeightScale,
        minimum,
        maximum);
}

}

namespace Gameplay
{
ActionSystem::ActionSystem(
    CollisionWorld& collisionWorld,
    EntityRegistry& entities,
    ComponentRegistry& components,
    const MapRuntime& map,
    ProjectileSystem& projectiles)
    : m_collisionWorld(collisionWorld),
      m_entities(entities),
      m_components(components),
      m_map(map),
      m_projectiles(projectiles),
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
    m_components.each<ActionComponent>(
        [&](EntityId id, ActionComponent& action)
        {
        if (!action.consumeAttackImpact())
        {
            return;
        }
        const AttackComponent* attack = m_components.getAttack(id);
        if (attack && attack->profile.projectile)
        {
            const TransformComponent* transform =
                m_components.getTransform(id);
            const LevelComponent* level = m_components.getLevel(id);
            const std::optional<EntityId> targetId =
                action.attackTarget();
            const std::optional<CombatTargetSnapshot> target =
                targetId
                    ? combatTargetSnapshot(
                          *targetId,
                          attack->profile.target,
                          m_entities,
                          m_components,
                          m_collisionWorld)
                    : std::nullopt;
            const int sourceDepth =
                m_collisionWorld.collisionLevel(id);
            if (transform && level && target &&
                attackDepthMatches(
                    sourceDepth,
                    target->level,
                    attack->profile.target))
            {
                const ProjectileAttackProfile& projectile =
                    *attack->profile.projectile;
                const sf::Vector2f launchPosition =
                    transform->position +
                    (action.facing() == HorizontalFacing::Right
                         ? projectile.rightLaunchOffset
                         : projectile.leftLaunchOffset);
                // This aim point is copied once at the release marker. The
                // projectile never asks the original target where it moved.
                const sf::Vector2f targetPosition = target->hitPosition;
                const float flightDuration = projectileFlightDuration(
                    launchPosition,
                    targetPosition,
                    projectile);
                const float arcHeight = projectileArcHeight(
                    launchPosition,
                    targetPosition,
                    projectile);
                const std::uint32_t projectileId = m_projectiles.launch(
                    ProjectileLaunchRequest{
                        projectile.kind,
                        id,
                        target->id,
                        attack->profile.target,
                        attack->profile.effect,
                        launchPosition,
                        targetPosition,
                        arcHeight,
                        projectile.collisionRadius,
                        flightDuration,
                        sourceDepth,
                    });
                outEvents.emplace_back(
                    ProjectileLaunchedEvent{
                        projectileId,
                        projectile.kind,
                        id,
                        target->id,
                        launchPosition,
                        targetPosition,
                        arcHeight,
                        flightDuration,
                        level->current,
                        sourceDepth,
                        target->level,
                    });
            }
            return;
        }
        m_attackResolver.resolve(id, outEvents);
        });
}

void ActionSystem::finishAttacks()
{
    m_components.each<ActionComponent>(
        [](EntityId, ActionComponent& action)
        {
        if (!action.consumeAttackFinished())
        {
            return;
        }
        // ActionComponent has ended the action. Its impact already resolved.
        });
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
        ramp->direction = std::nullopt;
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
    const TransformComponent* actorTransform =
        m_components.getTransform(intent.actor);
    if (!actorFacing || !actorAction || !actorTransform)
    {
        return;
    }

    const AttackProfile& profile = attackComponent->profile;
    if (!actorAction->canStartAttack(profile.duration))
    {
        return;
    }
    std::optional<EntityId> attackTarget;
    if (profile.projectile)
    {
        const std::optional<CombatTargetSnapshot> target =
            acquireAttackTarget(
                intent.actor,
                intent.target,
                profile,
                m_entities,
                m_components,
                m_collisionWorld);
        if (!target)
        {
            return;
        }
        attackTarget = target->id;
        actorFacing->face(target->hitPosition - actorTransform->position);
    }
    else if (intent.target && m_entities.contains(*intent.target))
    {
        // Direct attacks still resolve through the authored area sweep, but
        // retaining the requested target exposes an incoming-swing fact to
        // tactical defence without coupling the defender to AttackSystem.
        attackTarget = intent.target;
        if (hasDirection(intent.direction))
        {
            actorFacing->face(*intent.direction);
        }
    }
    else if (hasDirection(intent.direction))
    {
        actorFacing->face(*intent.direction);
    }
    const HorizontalFacing horizontal = actorFacing->horizontal();
    const FacingDirection direction = hasDirection(intent.direction)
                                          ? actorFacing->direction()
                                          : (horizontal == HorizontalFacing::Left
                                                 ? FacingDirection::Left
                                                 : FacingDirection::Right);
    // The swing sound is a presentation cue, but it is emitted here the
    // moment the attack genuinely starts (state flips to Attacking) so audio
    // follows the gameplay decision instead of sampling the drawn animation.
    // The variant is settled by startAttack, keeping the clip paired to the
    // swing the animation will play.
    const bool started = actorAction->startAttack(
        profile.duration,
        profile.minimumInterval,
        profile.impactFraction,
        horizontal,
        direction,
        profile.variantCount,
        attackTarget);
    if (!started)
    {
        return;
    }
    if (profile.emitsSwingCue)
    {
        outEvents.emplace_back(
            SwingCue{
                intent.actor,
                m_entities.kind(intent.actor),
                actorAction->attackVariant(),
                actorTransform->position,
            });
    }
    if (MotionComponent* motion =
            m_components.getMotion(intent.actor))
    {
        motion->velocity = {};
    }
    // The marker resolves a direct attack immediately or launches a delayed
    // projectile delivery. In both cases the action remains active until its
    // authored duration ends.
}

}
