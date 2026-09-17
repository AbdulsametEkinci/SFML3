#include "CombatTargetingPolicy.hpp"

#include "../Physics/CollisionWorld.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace Gameplay
{
namespace
{
constexpr float scoreEpsilon = 0.001f;
constexpr float targetSwitchBenefit = 48.0f;
constexpr float assignmentPenalty = 32.0f;

struct TargetRoleCost
{
    EntityKind attacker = EntityKind::Unknown;
    EntityKind target = EntityKind::Unknown;
    float penalty = 0.0f;
};

constexpr std::array targetRoleCosts{
    TargetRoleCost{EntityKind::Lancer, EntityKind::Lancer, 0.0f},
    TargetRoleCost{EntityKind::Lancer, EntityKind::Warrior, 32.0f},
    TargetRoleCost{EntityKind::Warrior, EntityKind::Warrior, 0.0f},
    TargetRoleCost{EntityKind::Warrior, EntityKind::Archer, 24.0f},
    TargetRoleCost{EntityKind::Warrior, EntityKind::Lancer, 110.0f},
    TargetRoleCost{EntityKind::Archer, EntityKind::Lancer, 0.0f},
    TargetRoleCost{EntityKind::Archer, EntityKind::Archer, 32.0f},
};

float lengthSquared(sf::Vector2f value)
{
    return value.x * value.x + value.y * value.y;
}

float distance(sf::Vector2f first, sf::Vector2f second)
{
    return std::sqrt(lengthSquared(first - second));
}

float rolePenalty(EntityKind attacker, EntityKind target)
{
    const auto found = std::find_if(
        targetRoleCosts.begin(),
        targetRoleCosts.end(),
        [attacker, target](const TargetRoleCost& cost)
        {
            return cost.attacker == attacker && cost.target == target;
        });
    if (found != targetRoleCosts.end())
    {
        return found->penalty;
    }
    if (isBuildingKind(target))
    {
        return 150.0f;
    }
    return target == EntityKind::Hero ? 110.0f : 70.0f;
}

bool hostileTo(
    EntityId actor,
    EntityId target,
    const ComponentRegistry& components)
{
    const FactionComponent* actorFaction = components.getFaction(actor);
    const FactionComponent* targetFaction = components.getFaction(target);
    return actorFaction && targetFaction &&
           actorFaction->color != targetFaction->color;
}

bool attacksProtectedTarget(
    EntityId candidate,
    const CombatTargetSearchContext& context,
    const ComponentRegistry& components)
{
    const ActionComponent* action = components.getAction(candidate);
    return context.protectedTarget && action &&
           action->state() == ActionState::Attacking &&
           action->attackTarget() == context.protectedTarget;
}
}

void CombatTargetingPolicy::clear()
{
    m_assignments.clear();
}

void CombatTargetingPolicy::beginFrame()
{
    m_assignments.clear();
}

bool CombatTargetingPolicy::activeArmyUnit(
    EntityId entity,
    const EntityRegistry& entities,
    const ComponentRegistry& components) const
{
    const HealthComponent* health = components.getHealth(entity);
    const MotionComponent* motion = components.getMotion(entity);
    return entities.contains(entity) &&
           isArmyUnitKind(entities.kind(entity)) &&
           !components.getGarrisoned(entity) &&
           health && !health->depleted() &&
           motion && motion->speed > 0.0f &&
           components.getFaction(entity) &&
           components.getTransform(entity) &&
           components.getFacing(entity) &&
           components.getAction(entity) &&
           components.getAttack(entity) &&
           components.getNavigationAgent(entity) &&
           components.getCombatAi(entity) &&
           components.getUnitOrder(entity);
}

std::optional<CombatTargetSnapshot> CombatTargetingPolicy::snapshot(
    EntityId actor,
    EntityId target,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld) const
{
    const AttackComponent* attack = components.getAttack(actor);
    if (!attack || !hostileTo(actor, target, components))
    {
        return std::nullopt;
    }
    return combatTargetSnapshot(
        target,
        attack->profile.target,
        entities,
        components,
        collisionWorld);
}

std::optional<CombatTargetSnapshot> CombatTargetingPolicy::inAttackRange(
    EntityId attacker,
    EntityId target,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld,
    float radiusScale) const
{
    const AttackComponent* attack = components.getAttack(attacker);
    const TransformComponent* transform = components.getTransform(attacker);
    if (!attack || !transform ||
        attack->profile.area.radii.x <= 0.0f ||
        attack->profile.area.radii.y <= 0.0f)
    {
        return std::nullopt;
    }
    std::optional<CombatTargetSnapshot> targetSnapshot = snapshot(
        attacker,
        target,
        entities,
        components,
        collisionWorld);
    if (!targetSnapshot ||
        !attackDepthMatches(
            collisionWorld.collisionLevel(attacker),
            targetSnapshot->level,
            attack->profile.target))
    {
        return std::nullopt;
    }

    return attackAreaOverlapsTargetAt(
               attack->profile,
               transform->position,
               attackDirectionToward(
                   attack->profile,
                   transform->position,
                   targetSnapshot->hitPosition),
               *targetSnapshot,
               radiusScale)
               ? targetSnapshot
               : std::nullopt;
}

bool CombatTargetingPolicy::retain(
    EntityId actor,
    CombatAiComponent& ai,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld)
{
    if (!ai.target ||
        !snapshot(actor, ai.target, entities, components, collisionWorld))
    {
        ai.target = {};
        return false;
    }
    incrementAssignment(ai.target);
    return true;
}

EntityId CombatTargetingPolicy::acquire(
    EntityId actor,
    EntityKind actorKind,
    const CombatTargetSearchContext& context,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld) const
{
    const NavigationAgentComponent* agent =
        components.getNavigationAgent(actor);
    const TransformComponent* actorTransform = components.getTransform(actor);
    if (!actorTransform)
    {
        return {};
    }
    EntityId best;
    float bestCost = std::numeric_limits<float>::max();
    bool bestAttacksProtectedTarget = false;
    components.each<HealthComponent, TransformComponent>(
        [&](EntityId candidate,
            const HealthComponent& health,
            const TransformComponent& transform)
        {
        if (health.depleted() || (agent && agent->rejects(candidate)) ||
            !snapshot(
                actor,
                candidate,
                entities,
                components,
                collisionWorld))
        {
            return;
        }
        const float distanceFromSearchCenter =
            distance(transform.position, context.origin);
        const bool insideProtectedResponse =
            context.protectedTarget &&
            distance(transform.position, context.protectedOrigin) <=
                context.protectedRadius;
        if (distanceFromSearchCenter > context.radius &&
            !insideProtectedResponse)
        {
            return;
        }
        const std::optional<float> cost = threatScore(
            actor,
            actorKind,
            candidate,
            context,
            entities,
            components);
        if (!cost)
        {
            return;
        }
        const bool candidateAttacksProtectedTarget =
            attacksProtectedTarget(candidate, context, components);
        if (!best ||
            (candidateAttacksProtectedTarget &&
             !bestAttacksProtectedTarget) ||
            (candidateAttacksProtectedTarget ==
                 bestAttacksProtectedTarget &&
             (*cost < bestCost - scoreEpsilon ||
              (std::abs(*cost - bestCost) <= scoreEpsilon &&
               candidate.value < best.value))))
        {
            best = candidate;
            bestCost = *cost;
            bestAttacksProtectedTarget =
                candidateAttacksProtectedTarget;
        }
        });
    return best;
}

bool CombatTargetingPolicy::prefersChallenger(
    EntityId actor,
    EntityKind actorKind,
    EntityId current,
    EntityId challenger,
    const CombatTargetSearchContext& context,
    const EntityRegistry& entities,
    const ComponentRegistry& components) const
{
    if (!current || !challenger || current == challenger)
    {
        return false;
    }
    const std::optional<float> currentScore = threatScore(
        actor,
        actorKind,
        current,
        context,
        entities,
        components);
    const std::optional<float> challengerScore = threatScore(
        actor,
        actorKind,
        challenger,
        context,
        entities,
        components);
    const bool currentAttacksProtectedTarget =
        attacksProtectedTarget(current, context, components);
    const bool challengerAttacksProtectedTarget =
        attacksProtectedTarget(challenger, context, components);
    if (currentAttacksProtectedTarget !=
        challengerAttacksProtectedTarget)
    {
        return challengerAttacksProtectedTarget;
    }
    return currentScore && challengerScore &&
           *challengerScore + targetSwitchBenefit < *currentScore;
}

std::optional<float> CombatTargetingPolicy::threatScore(
    EntityId actor,
    EntityKind actorKind,
    EntityId candidate,
    const CombatTargetSearchContext& context,
    const EntityRegistry& entities,
    const ComponentRegistry& components) const
{
    if (!actor || !candidate || !entities.contains(candidate))
    {
        return std::nullopt;
    }
    const TransformComponent* transform = components.getTransform(candidate);
    if (!transform)
    {
        return std::nullopt;
    }

    std::size_t assigned = assignmentCount(candidate);
    if (candidate == context.currentTarget && assigned > 0)
    {
        --assigned;
    }

    float score =
        distance(transform->position, context.origin) +
        rolePenalty(actorKind, entities.kind(candidate)) +
        static_cast<float>(assigned) * assignmentPenalty;
    return score;
}

void CombatTargetingPolicy::assign(
    CombatAiComponent& ai,
    EntityId target)
{
    if (ai.target == target)
    {
        return;
    }
    release(ai);
    ai.target = target;
    if (target)
    {
        incrementAssignment(target);
    }
}

void CombatTargetingPolicy::release(CombatAiComponent& ai)
{
    if (!ai.target)
    {
        return;
    }
    decrementAssignment(ai.target);
    ai.target = {};
}

std::size_t CombatTargetingPolicy::assignmentCount(EntityId target) const
{
    const auto found = std::find_if(
        m_assignments.begin(),
        m_assignments.end(),
        [target](const auto& entry)
        {
            return entry.first == target;
        });
    return found == m_assignments.end() ? 0 : found->second;
}

void CombatTargetingPolicy::incrementAssignment(EntityId target)
{
    const auto found = std::find_if(
        m_assignments.begin(),
        m_assignments.end(),
        [target](const auto& entry)
        {
            return entry.first == target;
        });
    if (found == m_assignments.end())
    {
        m_assignments.emplace_back(target, 1);
    }
    else
    {
        ++found->second;
    }
}

void CombatTargetingPolicy::decrementAssignment(EntityId target)
{
    const auto found = std::find_if(
        m_assignments.begin(),
        m_assignments.end(),
        [target](const auto& entry)
        {
            return entry.first == target;
        });
    if (found == m_assignments.end())
    {
        return;
    }
    if (found->second > 1)
    {
        --found->second;
    }
    else
    {
        m_assignments.erase(found);
    }
}
}
