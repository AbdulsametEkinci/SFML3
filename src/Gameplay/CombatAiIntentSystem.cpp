#include "CombatAiIntentSystem.hpp"

#include "ProjectileSystem.hpp"
#include "../Entity/CombatAiComponent.hpp"
#include "../Entity/NavigationGoalComponent.hpp"
#include "../Entity/UnitOrderComponent.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>

namespace Gameplay
{
namespace
{
constexpr float guardThreatAcquireDistance = 500.0f;
constexpr float attackAcquisitionDistance = 560.0f;
constexpr float formationResumeDistance = 72.0f;
constexpr float guardResumeMargin = 42.0f;
constexpr float guardArrivalSlowdownDistance = 56.0f;
constexpr float archerKiteDistance = 220.0f;
constexpr float archerKiteReleaseDistance = 310.0f;
constexpr float archerPursuitDistance = 420.0f;
constexpr float archerRetreatDistance = 156.0f;
constexpr float scoreEpsilon = 0.001f;

float lengthSquared(sf::Vector2f value)
{
    return value.x * value.x + value.y * value.y;
}

float distance(sf::Vector2f first, sf::Vector2f second)
{
    return std::sqrt(lengthSquared(first - second));
}

bool insideEllipse(
    sf::Vector2f point,
    sf::Vector2f center,
    sf::Vector2f radii)
{
    if (radii.x <= 0.0f || radii.y <= 0.0f)
    {
        return false;
    }
    const sf::Vector2f normalizedDelta{
        (point.x - center.x) / radii.x,
        (point.y - center.y) / radii.y,
    };
    return lengthSquared(normalizedDelta) <= 1.0f;
}

sf::Vector2f normalized(sf::Vector2f value)
{
    const float valueLength = std::sqrt(lengthSquared(value));
    return valueLength > 0.001f ? value / valueLength : sf::Vector2f{};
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

void requestNavigationGoal(
    EntityId actor,
    std::uint64_t orderId,
    NavigationGoalKind kind,
    EntityId destination,
    sf::Vector2f position,
    int level,
    float arrivalRadius,
    sf::Vector2f arrivalRadii,
    int trackingCellStride,
    float speedMultiplier,
    float arrivalSlowdownDistance,
    ComponentRegistry& components)
{
    NavigationGoalComponent* existing =
        components.getNavigationGoal(actor);
    if (!existing)
    {
        existing = &components.set<NavigationGoalComponent>(
            actor,
            NavigationGoalComponent{});
    }
    NavigationGoalComponent& goal = *existing;
    const bool semanticChange =
        !goal.active || goal.ownerOrderId != orderId ||
        goal.kind != kind || goal.destination != destination ||
        goal.level != level;
    if (semanticChange)
    {
        ++goal.revision;
        goal.status = NavigationGoalStatus::Pending;
        goal.observesProgress = false;
    }
    goal.ownerOrderId = orderId;
    goal.kind = kind;
    goal.destination = destination;
    goal.position = position;
    goal.level = level;
    goal.arrivalRadius = std::max(arrivalRadius, 0.0f);
    goal.arrivalRadii = {
        std::max(arrivalRadii.x, 0.0f),
        std::max(arrivalRadii.y, 0.0f),
    };
    goal.trackingCellStride = std::max(trackingCellStride, 1);
    goal.arrivalSlowdownDistance =
        std::max(arrivalSlowdownDistance, 0.0f);
    goal.speedMultiplier = std::max(speedMultiplier, 0.0f);
    goal.active = true;
}

void clearNavigationGoal(
    EntityId actor,
    ComponentRegistry& components)
{
    NavigationGoalComponent* goal = components.getNavigationGoal(actor);
    if (!goal)
    {
        return;
    }
    if (goal->active || goal->kind != NavigationGoalKind::None)
    {
        ++goal->revision;
    }
    goal->active = false;
    goal->kind = NavigationGoalKind::None;
    goal->status = NavigationGoalStatus::Inactive;
    goal->observesProgress = false;
}

bool navigationFailedFor(
    EntityId actor,
    NavigationGoalKind kind,
    EntityId destination,
    const ComponentRegistry& components)
{
    const NavigationGoalComponent* goal =
        components.getNavigationGoal(actor);
    return goal && goal->active && goal->kind == kind &&
           goal->destination == destination &&
           goal->status == NavigationGoalStatus::Unreachable;
}

void releaseDefence(
    EntityId actor,
    const ComponentRegistry& components,
    IntentBuffer& outIntents)
{
    const ActionComponent* action = components.getAction(actor);
    if (components.getDefence(actor) && action &&
        action->state() == ActionState::Defending)
    {
        outIntents.emplace_back(
            SetDefenceIntent{actor, false, std::nullopt});
    }
}

std::optional<EntityId> incomingDirectThreat(
    EntityId defender,
    const ComponentRegistry& components)
{
    EntityId best;
    float soonestImpact = std::numeric_limits<float>::max();
    components.each<ActionComponent>(
        [&](EntityId attacker, const ActionComponent& action)
        {
        if (action.state() != ActionState::Attacking ||
            action.attackTarget() != defender ||
            !hostileTo(defender, attacker, components))
        {
            return;
        }
        const AttackComponent* attack = components.getAttack(attacker);
        if (!attack || attack->profile.projectile)
        {
            return;
        }
        const float impactTime =
            attack->profile.duration * attack->profile.impactFraction;
        const float remaining = impactTime - action.elapsed();
        if (remaining < -0.001f)
        {
            return;
        }
        if (remaining < soonestImpact ||
            (std::abs(remaining - soonestImpact) <= scoreEpsilon &&
             (!best || attacker.value < best.value)))
        {
            best = attacker;
            soonestImpact = remaining;
        }
        });
    return best ? std::optional<EntityId>{best} : std::nullopt;
}

bool shouldDefendAgainst(
    EntityId attacker,
    EntityKind defenderKind,
    const EntityRegistry& entities)
{
    if (defenderKind != EntityKind::Warrior)
    {
        return false;
    }
    const EntityKind attackerKind = entities.kind(attacker);
    return attackerKind == EntityKind::Lancer ||
           attackerKind == EntityKind::Warrior ||
           attackerKind == EntityKind::Hero;
}

float timeUntilImpact(
    EntityId attacker,
    const ComponentRegistry& components)
{
    const ActionComponent* action = components.getAction(attacker);
    const AttackComponent* attack = components.getAttack(attacker);
    if (!action || !attack)
    {
        return 0.0f;
    }
    return std::max(
        attack->profile.duration * attack->profile.impactFraction -
            action->elapsed(),
        0.0f);
}

sf::Vector2f retreatDestination(
    EntityId actor,
    sf::Vector2f actorPosition,
    sf::Vector2f threatPosition,
    float retreatDistance,
    std::uint32_t sequence)
{
    sf::Vector2f away = normalized(actorPosition - threatPosition);
    if (away == sf::Vector2f{})
    {
        away = actor.index() % 2U == 0U
                   ? sf::Vector2f{1.0f, 0.0f}
                   : sf::Vector2f{-1.0f, 0.0f};
    }
    const sf::Vector2f side{-away.y, away.x};
    const float sideSign = (actor.index() + sequence) % 2U == 0U
                               ? 1.0f
                               : -1.0f;
    return actorPosition + away * retreatDistance +
           side * (retreatDistance * 0.28f * sideSign);
}

const ProjectileThreatSnapshot* projectileThreatFor(
    EntityId target,
    const std::vector<ProjectileThreatSnapshot>& threats)
{
    const auto found = std::lower_bound(
        threats.begin(),
        threats.end(),
        target.value,
        [](const ProjectileThreatSnapshot& threat, std::uint32_t value)
        {
            return threat.intendedTarget.value < value;
        });
    return found != threats.end() && found->intendedTarget == target
               ? &*found
               : nullptr;
}
}

void CombatAiIntentSystem::clear()
{
    m_members.clear();
    m_projectileThreats.clear();
    m_targeting.clear();
    m_spatial.clear();
}

void CombatAiIntentSystem::collect(
    World::GameWorld& world,
    const ProjectileSystem& projectiles,
    CollisionWorld& collisionWorld,
    float dt,
    IntentBuffer& outIntents)
{
    EntityRegistry& entities = world.entities();
    ComponentRegistry& components = world.components();
    const Navigation::Grid& navigationGrid = world.navigationGrid();
    m_targeting.beginFrame();
    m_spatial.beginFrame();

    projectiles.collectThreats(m_projectileThreats);
    std::sort(
        m_projectileThreats.begin(),
        m_projectileThreats.end(),
        [](const ProjectileThreatSnapshot& left,
           const ProjectileThreatSnapshot& right)
        {
            return left.intendedTarget != right.intendedTarget
                       ? left.intendedTarget.value <
                             right.intendedTarget.value
                       : left.remainingFlightTime <
                             right.remainingFlightTime;
        });

    components.each<CombatAiComponent, UnitOrderComponent>(
        [&](EntityId actor,
            CombatAiComponent& ai,
            UnitOrderComponent& order)
        {
        if (!m_targeting.activeArmyUnit(actor, entities, components) ||
            ai.observedOrderId == order.orderId)
        {
            return;
        }
        ai = CombatAiComponent{};
        ai.observedOrderId = order.orderId;
        ai.targetSearchRemaining =
            static_cast<float>(actor.index() % 6U) * 0.025f;
        clearNavigationGoal(actor, components);
    });

    components.each<CombatAiComponent, UnitOrderComponent>(
        [&](EntityId actor,
            CombatAiComponent& ai,
            const UnitOrderComponent&)
        {
        const bool hadTarget = static_cast<bool>(ai.target);
        if (!m_targeting.activeArmyUnit(actor, entities, components) ||
            !m_targeting.retain(
                actor,
                ai,
                entities,
                components,
                collisionWorld))
        {
            m_spatial.clearSlotIf(
                actor,
                CombatSpatialSlotKind::Engagement,
                components);
            if (hadTarget)
            {
                ai.targetSearchRemaining = 0.0f;
            }
            ai.target = {};
            return;
        }
    });

    std::vector<std::uint64_t> orderIds;
    components.each<CombatAiComponent, UnitOrderComponent>(
        [&](EntityId actor,
            const CombatAiComponent&,
            const UnitOrderComponent& order)
        {
        if (m_targeting.activeArmyUnit(actor, entities, components) &&
            order.kind != UnitOrderKind::MoveToPosition &&
            order.orderId != 0 &&
            std::find(orderIds.begin(), orderIds.end(), order.orderId) ==
                orderIds.end())
        {
            orderIds.push_back(order.orderId);
        }
    });
    std::sort(orderIds.begin(), orderIds.end());

    for (const std::uint64_t orderId : orderIds)
    {
        m_members.clear();
        components.each<CombatAiComponent, UnitOrderComponent>(
            [&](EntityId actor,
                const CombatAiComponent&,
                const UnitOrderComponent& order)
            {
            if (order.orderId == orderId &&
                m_targeting.activeArmyUnit(actor, entities, components))
            {
                m_members.push_back(actor);
            }
        });
        std::sort(
            m_members.begin(),
            m_members.end(),
            [](EntityId left, EntityId right)
            {
                return left.value < right.value;
            });
        if (m_members.empty())
        {
            continue;
        }

        const EntityId representative = m_members.front();
        const UnitOrderComponent& representativeOrder =
            *components.getUnitOrder(representative);
        std::optional<CombatAnchorSnapshot> anchor = m_spatial.guardAnchor(
            representative,
            representativeOrder,
            entities,
            components,
            collisionWorld,
            dt);

        for (const EntityId member : m_members)
        {
            CombatAiComponent& ai = *components.getCombatAi(member);
            UnitOrderComponent& order = *components.getUnitOrder(member);
            const EntityKind memberKind = entities.kind(member);
            const TransformComponent& transform =
                *components.getTransform(member);
            const ActionComponent& action = *components.getAction(member);
            const float oldDefenceHold = ai.defenceHoldRemaining;
            ai.defenceHoldRemaining = std::max(
                ai.defenceHoldRemaining - std::max(dt, 0.0f),
                0.0f);
            ai.destinationLockRemaining = std::max(
                ai.destinationLockRemaining - std::max(dt, 0.0f),
                0.0f);
            ai.targetSearchRemaining = std::max(
                ai.targetSearchRemaining - std::max(dt, 0.0f),
                0.0f);
            ai.attackRangeGraceRemaining = std::max(
                ai.attackRangeGraceRemaining - std::max(dt, 0.0f),
                0.0f);
            if (ai.defenceHoldRemaining <= 0.0f)
            {
                ai.evadeRemaining = std::max(
                    ai.evadeRemaining - std::max(dt, 0.0f),
                    0.0f);
            }

            if (order.target && entities.contains(order.target))
            {
                if (const TransformComponent* targetTransform =
                        components.getTransform(order.target))
                {
                    order.lastKnownTargetPosition = targetTransform->position;
                    order.lastKnownTargetLevel =
                        collisionWorld.collisionLevel(order.target);
                }
            }

            std::optional<sf::Vector2f> guardSlot;
            if (anchor)
            {
                if (!anchor->moving && navigationFailedFor(
                        member,
                        NavigationGoalKind::GuardSlot,
                        anchor->entity,
                        components) &&
                    m_spatial.retryGuardSlot(member, components))
                {
                    clearNavigationGoal(member, components);
                }
                guardSlot = m_spatial.assignGuardSlot(
                    member,
                    memberKind,
                    order,
                    *anchor,
                    collisionWorld.collisionLevel(member),
                    dt,
                    components);
            }
            else
            {
                m_spatial.clearSlotIf(
                    member,
                    CombatSpatialSlotKind::Guard,
                    components);
            }
            const bool localEngagement =
                order.kind == UnitOrderKind::AttackTarget &&
                order.engagementRadius.has_value();
            const bool focusThenAutonomous =
                order.kind == UnitOrderKind::AttackTarget &&
                order.targetPolicy ==
                    UnitOrderTargetPolicy::FocusThenAutonomous;
            const std::optional<CombatTargetSnapshot> commandedTarget =
                order.kind == UnitOrderKind::AttackTarget && order.target
                    ? m_targeting.snapshot(
                          member,
                          order.target,
                          entities,
                          components,
                          collisionWorld)
                    : std::nullopt;
            if (focusThenAutonomous && !ai.primaryTargetResolved &&
                !commandedTarget)
            {
                ai.primaryTargetResolved = true;
                ai.targetSearchRemaining = 0.0f;
                if (ai.target == order.target)
                {
                    m_targeting.release(ai);
                }
                m_spatial.clearSlotIf(
                    member,
                    CombatSpatialSlotKind::Engagement,
                    components);
            }
            const bool explicitAttack =
                order.kind == UnitOrderKind::AttackTarget &&
                (order.targetPolicy == UnitOrderTargetPolicy::Explicit ||
                 (focusThenAutonomous && !ai.primaryTargetResolved));
            sf::Vector2f acquisitionOrigin = transform.position;
            float acquisitionRadius = localEngagement
                ? std::max(*order.engagementRadius, 0.0f)
                : attackAcquisitionDistance;
            if (anchor && guardSlot)
            {
                acquisitionOrigin = ai.guardEngaged
                    ? transform.position
                    : anchor->position;
                acquisitionRadius = ai.guardEngaged
                    ? attackAcquisitionDistance
                    : guardThreatAcquireDistance;
            }

            std::optional<CombatTargetSnapshot> currentTarget =
                ai.target
                    ? m_targeting.snapshot(
                          member,
                          ai.target,
                          entities,
                          components,
                          collisionWorld)
                    : std::nullopt;
            // Guard combat is continuous for the lifetime of the current
            // order. Anchor movement does not revoke a live combat target;
            // replacing the order or clearing the local threat pocket does.
            if (currentTarget && !explicitAttack && !anchor)
            {
                const float releaseRadius = std::max(
                    acquisitionRadius * 1.20f,
                    acquisitionRadius);
                if (distance(
                        currentTarget->hitPosition,
                        acquisitionOrigin) > releaseRadius)
                {
                    m_targeting.release(ai);
                    if (order.kind == UnitOrderKind::AttackTarget)
                    {
                        m_spatial.clearSlot(member, components);
                    }
                    currentTarget.reset();
                }
            }

            bool searchedForThreat = false;
            EntityId selected;
            if (!currentTarget && explicitAttack && commandedTarget)
            {
                selected = order.target;
            }
            const bool maySearch = !currentTarget || anchor.has_value();
            if (!selected && !explicitAttack && maySearch &&
                ai.targetSearchRemaining <= 0.0f)
            {
                searchedForThreat = true;
                const CombatTargetSearchContext searchContext{
                    acquisitionOrigin,
                    acquisitionRadius,
                    anchor ? anchor->entity : EntityId{},
                    anchor ? anchor->position : sf::Vector2f{},
                    anchor ? guardThreatAcquireDistance : 0.0f,
                    currentTarget ? ai.target : EntityId{},
                };
                selected = m_targeting.acquire(
                    member,
                    memberKind,
                    searchContext,
                    entities,
                    components,
                    collisionWorld);
                ai.targetSearchRemaining =
                    (anchor ? 0.22f : 0.16f) +
                    static_cast<float>(member.index() % 3U) * 0.01f;
                if (currentTarget &&
                    (!selected ||
                     !m_targeting.prefersChallenger(
                        member,
                        memberKind,
                        ai.target,
                        selected,
                        searchContext,
                        entities,
                        components)))
                {
                    selected = {};
                }
            }
            if (selected)
            {
                m_targeting.assign(ai, selected);
                currentTarget = m_targeting.snapshot(
                    member,
                    selected,
                    entities,
                    components,
                    collisionWorld);
            }
            if (anchor)
            {
                if (currentTarget)
                {
                    ai.guardEngaged = true;
                }
                else if (searchedForThreat)
                {
                    ai.guardEngaged = false;
                }
            }

            const bool mayReactDefensively =
                memberKind == EntityKind::Warrior &&
                (order.kind == UnitOrderKind::GuardTarget ||
                 order.kind == UnitOrderKind::AttackTarget);
            std::optional<EntityId> incoming =
                mayReactDefensively && components.getDefence(member) &&
                        action.state() != ActionState::Attacking
                    ? incomingDirectThreat(member, components)
                    : std::nullopt;
            if (incoming && order.kind == UnitOrderKind::AttackTarget &&
                entities.kind(*incoming) != EntityKind::Lancer)
            {
                incoming.reset();
            }
            const ProjectileThreatSnapshot* projectileThreat =
                order.kind == UnitOrderKind::GuardTarget &&
                        memberKind == EntityKind::Warrior &&
                        components.getDefence(member) &&
                        action.state() != ActionState::Attacking
                    ? projectileThreatFor(member, m_projectileThreats)
                    : nullptr;
            if (projectileThreat &&
                ai.observedProjectileThreatId !=
                    projectileThreat->projectileId)
            {
                ai.observedProjectileThreatId =
                    projectileThreat->projectileId;
                const std::uint32_t reactionRoll =
                    projectileThreat->projectileId * 37U +
                    member.index() * 17U;
                ai.projectileDefenceAccepted =
                    reactionRoll % 100U < 62U;
            }
            if (incoming && ai.threat != *incoming)
            {
                ai.threat = *incoming;
                ++ai.decisionSequence;
            }
            if (incoming && shouldDefendAgainst(
                    *incoming,
                    memberKind,
                    entities))
            {
                ai.defenceFromProjectile = false;
                ai.defenceHoldRemaining = std::max(
                    ai.defenceHoldRemaining,
                    timeUntilImpact(*incoming, components) + 0.14f);
                ai.mode = CombatTacticalMode::DefendAgainstThreat;
                clearNavigationGoal(member, components);
                outIntents.emplace_back(
                    SetDefenceIntent{
                        member,
                        true,
                        components.getTransform(*incoming)->position -
                            transform.position,
                    });
                continue;
            }

            if (!incoming && projectileThreat &&
                ai.projectileDefenceAccepted &&
                projectileThreat->remainingFlightTime > 0.02f)
            {
                ai.threat = projectileThreat->source;
                ai.defenceFromProjectile = true;
                ai.defenceHoldRemaining = std::max(
                    ai.defenceHoldRemaining,
                    projectileThreat->remainingFlightTime + 0.10f);
                ai.mode = CombatTacticalMode::DefendAgainstThreat;
                clearNavigationGoal(member, components);
                outIntents.emplace_back(
                    SetDefenceIntent{
                        member,
                        true,
                        projectileThreat->position - transform.position,
                    });
                continue;
            }

            if (ai.defenceHoldRemaining > 0.0f &&
                action.state() != ActionState::Attacking)
            {
                ai.mode = CombatTacticalMode::DefendAgainstThreat;
                clearNavigationGoal(member, components);
                std::optional<sf::Vector2f> guardDirection;
                if (ai.threat && entities.contains(ai.threat) &&
                    components.getTransform(ai.threat))
                {
                    guardDirection =
                        components.getTransform(ai.threat)->position -
                        transform.position;
                }
                outIntents.emplace_back(
                    SetDefenceIntent{member, true, guardDirection});
                continue;
            }

            if (oldDefenceHold > 0.0f &&
                ai.defenceHoldRemaining <= 0.0f &&
                !ai.defenceFromProjectile &&
                memberKind == EntityKind::Warrior && ai.threat &&
                entities.contains(ai.threat) &&
                entities.kind(ai.threat) != EntityKind::Lancer &&
                components.getTransform(ai.threat))
            {
                ai.committedDestination = retreatDestination(
                    member,
                    transform.position,
                    components.getTransform(ai.threat)->position,
                    104.0f,
                    ai.decisionSequence);
                ai.evadeRemaining = 0.42f;
                ai.destinationLockRemaining = 0.42f;
            }
            if (oldDefenceHold > 0.0f &&
                ai.defenceHoldRemaining <= 0.0f)
            {
                ai.defenceFromProjectile = false;
            }
            if (!incoming && oldDefenceHold <= 0.0f &&
                ai.defenceHoldRemaining <= 0.0f)
            {
                ai.threat = {};
            }

            if (ai.evadeRemaining > 0.0f &&
                memberKind == EntityKind::Warrior)
            {
                releaseDefence(member, components, outIntents);
                const int level = collisionWorld.collisionLevel(member);
                const Navigation::LevelGrid* grid =
                    navigationGrid.findLevel(level);
                if (grid)
                {
                    ai.mode = CombatTacticalMode::EvadeThreat;
                    requestNavigationGoal(
                        member,
                        order.orderId,
                        NavigationGoalKind::Evade,
                        member,
                        ai.committedDestination,
                        level,
                        8.0f,
                        {},
                        1,
                        1.18f,
                        0.0f,
                        components);
                    continue;
                }
                clearNavigationGoal(member, components);
            }

            if (currentTarget)
            {
                const float targetDistance = distance(
                    transform.position,
                    currentTarget->hitPosition);
                if (memberKind == EntityKind::Archer &&
                    action.state() != ActionState::Attacking &&
                    (targetDistance < archerKiteDistance ||
                     (ai.mode == CombatTacticalMode::KiteRetreat &&
                      ai.destinationLockRemaining > 0.0f &&
                      targetDistance < archerKiteReleaseDistance)))
                {
                    if (ai.mode != CombatTacticalMode::KiteRetreat ||
                        ai.destinationLockRemaining <= 0.0f)
                    {
                        ai.committedDestination = retreatDestination(
                            member,
                            transform.position,
                            currentTarget->hitPosition,
                            archerRetreatDistance,
                            ++ai.decisionSequence);
                        ai.destinationLockRemaining = 0.58f;
                    }
                    releaseDefence(member, components, outIntents);
                    const int level = collisionWorld.collisionLevel(member);
                    const Navigation::LevelGrid* grid =
                        navigationGrid.findLevel(level);
                    if (grid)
                    {
                        ai.mode = CombatTacticalMode::KiteRetreat;
                        requestNavigationGoal(
                            member,
                            order.orderId,
                            NavigationGoalKind::Kite,
                            member,
                            ai.committedDestination,
                            level,
                            8.0f,
                            {},
                            1,
                            1.12f,
                            0.0f,
                            components);
                        continue;
                    }
                    clearNavigationGoal(member, components);
                }

                // Combat legality comes before navigation. A unit already in
                // range must not drop a target merely because no new approach
                // slot/path can be produced around an occupied melee pocket.
                if (action.state() == ActionState::Attacking)
                {
                    clearNavigationGoal(member, components);
                    ai.mode = CombatTacticalMode::AttackTarget;
                    continue;
                }

                // The projectile's authored 512 px legality radius is wider
                // than the desired tactical band. Without this pursuit
                // threshold an Archer can keep shooting while a target walks
                // away and only starts following after losing range entirely.
                const bool archerShouldPursue =
                    memberKind == EntityKind::Archer &&
                    targetDistance > archerPursuitDistance;
                const std::optional<CombatTargetSnapshot> inRange =
                    archerShouldPursue
                        ? std::nullopt
                        : m_targeting.inAttackRange(
                              member,
                              ai.target,
                              entities,
                              components,
                              collisionWorld);
                if (inRange)
                {
                    ai.attackRangeGraceRemaining = 0.12f;
                    releaseDefence(member, components, outIntents);
                    clearNavigationGoal(member, components);
                    ai.mode = CombatTacticalMode::AttackTarget;
                    outIntents.emplace_back(
                        AttackIntent{
                            member,
                            ai.target,
                            inRange->hitPosition - transform.position,
                        });
                    continue;
                }

                if (!archerShouldPursue &&
                    ai.attackRangeGraceRemaining > 0.0f &&
                    m_targeting.inAttackRange(
                        member,
                        ai.target,
                        entities,
                        components,
                        collisionWorld,
                        1.10f))
                {
                    clearNavigationGoal(member, components);
                    ai.mode = CombatTacticalMode::HoldPosition;
                    continue;
                }

                const Navigation::LevelGrid* targetGrid =
                    navigationGrid.findLevel(currentTarget->level);
                if (!targetGrid)
                {
                    if (!explicitAttack && !anchor)
                    {
                        m_targeting.release(ai);
                        m_spatial.clearSlot(member, components);
                    }
                    clearNavigationGoal(member, components);
                    ai.mode = CombatTacticalMode::HoldPosition;
                    continue;
                }

                const bool pathFailed = navigationFailedFor(
                    member,
                    NavigationGoalKind::AttackApproach,
                    ai.target,
                    components);
                if (pathFailed)
                {
                    if (anchor)
                    {
                        // Dynamic crowd blockage is not a reason to abandon a
                        // Guard engagement. Clear the failed route and retry
                        // the same live target on the next decision pass.
                        clearNavigationGoal(member, components);
                        ai.targetSearchRemaining = 0.0f;
                        ai.mode = CombatTacticalMode::HoldPosition;
                        continue;
                    }
                    if (order.kind == UnitOrderKind::AttackTarget &&
                        explicitAttack &&
                        m_spatial.retryEngagementSlot(member, components))
                    {
                        clearNavigationGoal(member, components);
                    }
                    else
                    {
                        if (NavigationAgentComponent* agent =
                                components.getNavigationAgent(member))
                        {
                            agent->reject(ai.target, 1.0f);
                        }
                        m_targeting.release(ai);
                        if (order.kind == UnitOrderKind::AttackTarget)
                        {
                            m_spatial.clearSlot(member, components);
                        }
                        clearNavigationGoal(member, components);
                        ai.mode = CombatTacticalMode::HoldPosition;
                        continue;
                    }
                }

                std::optional<sf::Vector2f> directApproach;
                if (order.kind == UnitOrderKind::AttackTarget)
                {
                    directApproach = m_spatial.assignEngagementSlot(
                        member,
                        order.orderId,
                        *currentTarget,
                        *targetGrid,
                        components);
                }
                else
                {
                    directApproach = m_spatial.transientEngagementSlot(
                        member,
                        *currentTarget,
                        *targetGrid,
                        components);
                }
                if (!directApproach)
                {
                    if (!explicitAttack && !anchor)
                    {
                        m_targeting.release(ai);
                        if (order.kind == UnitOrderKind::AttackTarget)
                        {
                            m_spatial.clearSlot(member, components);
                        }
                    }
                    clearNavigationGoal(member, components);
                    ai.mode = CombatTacticalMode::HoldPosition;
                    continue;
                }

                releaseDefence(member, components, outIntents);
                ai.mode = CombatTacticalMode::ApproachTarget;
                requestNavigationGoal(
                    member,
                    order.orderId,
                    NavigationGoalKind::AttackApproach,
                    ai.target,
                    *directApproach,
                    currentTarget->level,
                    8.0f,
                    {},
                    1,
                    1.0f,
                    0.0f,
                    components);
                continue;
            }

            if (anchor)
            {
                const sf::Vector2f slot = *guardSlot;
                const CombatSpatialSlotComponent* assignedSlot =
                    components.getCombatSpatialSlot(member);
                if (!assignedSlot ||
                    assignedSlot->kind != CombatSpatialSlotKind::Guard)
                {
                    clearNavigationGoal(member, components);
                    ai.mode = CombatTacticalMode::HoldPosition;
                    continue;
                }
                const sf::Vector2f slotRadii =
                    assignedSlot->arrivalRadii;
                if (!anchor->moving)
                {
                    if (slotRadii.x <= 0.0f || slotRadii.y <= 0.0f)
                    {
                        clearNavigationGoal(member, components);
                        ai.mode = CombatTacticalMode::HoldPosition;
                        continue;
                    }
                    if (insideEllipse(
                            transform.position,
                            slot,
                            slotRadii) ||
                        (ai.mode == CombatTacticalMode::HoldPosition &&
                         insideEllipse(
                             transform.position,
                             slot,
                             slotRadii + sf::Vector2f{
                                 guardResumeMargin,
                                 guardResumeMargin})))
                    {
                        clearNavigationGoal(member, components);
                        ai.mode = CombatTacticalMode::HoldPosition;
                        releaseDefence(member, components, outIntents);
                        continue;
                    }
                }

                releaseDefence(member, components, outIntents);
                const Navigation::LevelGrid* anchorGrid =
                    navigationGrid.findLevel(anchor->level);
                if (!anchorGrid)
                {
                    clearNavigationGoal(member, components);
                    ai.mode = CombatTacticalMode::HoldPosition;
                    continue;
                }
                float followSpeedMultiplier = 1.0f;
                const MotionComponent* memberMotion =
                    components.getMotion(member);
                if (anchor->moving && anchor->travelSpeed > 0.0f &&
                    memberMotion && memberMotion->speed > 0.0f)
                {
                    const float recoveryScale =
                        assignedSlot->escortFollowing ? 1.12f : 1.0f;
                    followSpeedMultiplier = std::clamp(
                        anchor->travelSpeed * recoveryScale /
                            memberMotion->speed,
                        0.0f,
                        1.8f);
                }
                ai.mode = CombatTacticalMode::FollowAnchor;
                requestNavigationGoal(
                    member,
                    order.orderId,
                    NavigationGoalKind::GuardSlot,
                    anchor->entity,
                    slot,
                    anchor->level,
                    assignedSlot->arrivalRadius,
                    slotRadii,
                    anchor->moving ? 4 : 1,
                    followSpeedMultiplier,
                    anchor->moving
                        ? 0.0f
                        : guardArrivalSlowdownDistance,
                    components);
                continue;
            }

            const int level = order.lastKnownTargetLevel;
            const Navigation::LevelGrid* lastKnownGrid =
                navigationGrid.findLevel(level);
            if (order.kind == UnitOrderKind::AttackTarget &&
                !localEngagement && lastKnownGrid &&
                distance(transform.position, order.lastKnownTargetPosition) >
                    formationResumeDistance)
            {
                releaseDefence(member, components, outIntents);
                ai.mode = CombatTacticalMode::ApproachTarget;
                requestNavigationGoal(
                    member,
                    order.orderId,
                    NavigationGoalKind::LastKnownTarget,
                    member,
                    order.lastKnownTargetPosition,
                    level,
                    formationResumeDistance,
                    {},
                    1,
                    1.0f,
                    0.0f,
                    components);
                continue;
            }

            clearNavigationGoal(member, components);
            ai.mode = CombatTacticalMode::HoldPosition;
            releaseDefence(member, components, outIntents);
        }
    }

    m_spatial.finishFrame();
}
}
