#include "ProjectileSystem.hpp"

#include "AttackResolver.hpp"
#include "CombatTargetQuery.hpp"
#include "InteractionAreaQueries.hpp"
#include "ProjectileTrajectory.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace
{
constexpr float segmentEpsilon = 0.0001f;
constexpr float maximumSweepProgress = 1.0f / 32.0f;

sf::Vector2f normalized(sf::Vector2f value)
{
    const float length = std::sqrt(
        value.x * value.x + value.y * value.y);
    return length > 0.001f
               ? value / length
               : sf::Vector2f{1.0f, 0.0f};
}

bool clipAxis(
    float origin,
    float delta,
    float minimum,
    float maximum,
    float& entry,
    float& exit)
{
    if (std::abs(delta) <= segmentEpsilon)
    {
        return origin >= minimum && origin <= maximum;
    }

    float first = (minimum - origin) / delta;
    float second = (maximum - origin) / delta;
    if (first > second)
    {
        std::swap(first, second);
    }
    entry = std::max(entry, first);
    exit = std::min(exit, second);
    return entry <= exit;
}

std::optional<float> segmentEntryFraction(
    sf::Vector2f start,
    sf::Vector2f end,
    const sf::FloatRect& bounds,
    float radius)
{
    const float expansion = std::max(radius, 0.0f);
    const float left = bounds.position.x - expansion;
    const float top = bounds.position.y - expansion;
    const float right =
        bounds.position.x + bounds.size.x + expansion;
    const float bottom =
        bounds.position.y + bounds.size.y + expansion;
    const sf::Vector2f delta = end - start;
    float entry = 0.0f;
    float exit = 1.0f;
    if (!clipAxis(start.x, delta.x, left, right, entry, exit) ||
        !clipAxis(start.y, delta.y, top, bottom, entry, exit) ||
        entry < 0.0f || entry > 1.0f)
    {
        return std::nullopt;
    }
    return entry;
}

struct ProjectileSweepHit
{
    EntityId target;
    sf::Vector2f position;
    float segmentFraction = 1.0f;
};

std::optional<ProjectileSweepHit> firstProjectileHit(
    sf::Vector2f start,
    sf::Vector2f end,
    const Gameplay::ProjectileLaunchRequest& launch,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld)
{
    std::optional<ProjectileSweepHit> nearest;
    float nearestFraction = std::numeric_limits<float>::max();
    components.each<HealthComponent>(
        [&](EntityId candidate, const HealthComponent&)
        {
        if (candidate == launch.source)
        {
            return;
        }
        if (!Gameplay::areHostile(
                launch.source,
                candidate,
                components))
        {
            return;
        }

        const std::optional<Gameplay::CombatTargetSnapshot> target =
            Gameplay::combatTargetSnapshot(
                candidate,
                launch.targetProfile,
                entities,
                components,
                collisionWorld);
        if (!target ||
            !Gameplay::attackDepthMatches(
                launch.sourceDepth,
                target->level,
                launch.targetProfile) ||
            !target->area)
        {
            return;
        }

        for (const RectangleCollider& cell : target->area->cells)
        {
            const sf::FloatRect bounds =
                InteractionAreaQueries::cellBoundsAt(
                    *target->area,
                    cell,
                    target->entityPosition,
                    target->facing);
            const std::optional<float> fraction = segmentEntryFraction(
                start,
                end,
                bounds,
                launch.collisionRadius);
            if (!fraction || *fraction >= nearestFraction)
            {
                continue;
            }

            nearestFraction = *fraction;
            nearest = ProjectileSweepHit{
                candidate,
                start + (end - start) * *fraction,
                *fraction,
            };
        }
        });
    return nearest;
}
}

namespace Gameplay
{
void ProjectileSystem::reset()
{
    m_active.clear();
    m_nextId = 1;
}

std::uint32_t ProjectileSystem::launch(
    const ProjectileLaunchRequest& request)
{
    const std::uint32_t id = m_nextId++;
    m_active.push_back({id, request, 0.0f, false});
    return id;
}

void ProjectileSystem::collectThreats(
    std::vector<ProjectileThreatSnapshot>& outThreats) const
{
    outThreats.clear();
    outThreats.reserve(m_active.size());
    for (const ActiveProjectile& projectile : m_active)
    {
        if (projectile.completed || !projectile.launch.target)
        {
            continue;
        }
        const float duration = std::max(
            projectile.launch.flightDuration,
            0.01f);
        const float progress = std::clamp(
            projectile.elapsed / duration,
            0.0f,
            1.0f);
        outThreats.push_back(
            {
                projectile.id,
                projectile.launch.source,
                projectile.launch.target,
                ProjectileTrajectory::positionAt(
                    projectile.launch.sourcePosition,
                    projectile.launch.targetPosition,
                    projectile.launch.arcHeight,
                    progress),
                std::max(duration - projectile.elapsed, 0.0f),
            });
    }
}

void ProjectileSystem::update(
    float dt,
    CollisionWorld& collisionWorld,
    EntityRegistry& entities,
    ComponentRegistry& components,
    GameplayEventBuffer& outEvents)
{
    const float elapsed = std::max(dt, 0.0f);
    AttackResolver impacts(collisionWorld, entities, components);
    for (ActiveProjectile& projectile : m_active)
    {
        if (projectile.completed)
        {
            continue;
        }

        const float duration = std::max(
            projectile.launch.flightDuration,
            0.01f);
        const float previousProgress = std::clamp(
            projectile.elapsed / duration,
            0.0f,
            1.0f);
        projectile.elapsed = std::min(
            projectile.elapsed + elapsed,
            duration);
        const float currentProgress = std::clamp(
            projectile.elapsed / duration,
            0.0f,
            1.0f);
        if (currentProgress <= previousProgress)
        {
            continue;
        }

        const float progressSpan = currentProgress - previousProgress;
        const int sweepCount = std::max(
            1,
            static_cast<int>(std::ceil(
                progressSpan / maximumSweepProgress)));
        for (int sweepIndex = 0;
             sweepIndex < sweepCount && !projectile.completed;
             ++sweepIndex)
        {
            const float startProgress =
                previousProgress +
                progressSpan *
                    (static_cast<float>(sweepIndex) /
                     static_cast<float>(sweepCount));
            const float endProgress =
                previousProgress +
                progressSpan *
                    (static_cast<float>(sweepIndex + 1) /
                     static_cast<float>(sweepCount));
            const sf::Vector2f segmentStart =
                ProjectileTrajectory::positionAt(
                    projectile.launch.sourcePosition,
                    projectile.launch.targetPosition,
                    projectile.launch.arcHeight,
                    startProgress);
            const sf::Vector2f segmentEnd =
                ProjectileTrajectory::positionAt(
                    projectile.launch.sourcePosition,
                    projectile.launch.targetPosition,
                    projectile.launch.arcHeight,
                    endProgress);
            const std::optional<ProjectileSweepHit> hit =
                firstProjectileHit(
                    segmentStart,
                    segmentEnd,
                    projectile.launch,
                    entities,
                    components,
                    collisionWorld);
            if (!hit)
            {
                continue;
            }

            const float impactProgress =
                startProgress +
                (endProgress - startProgress) *
                    hit->segmentFraction;
            const sf::Vector2f impactDirection = normalized(
                ProjectileTrajectory::tangentAt(
                    projectile.launch.sourcePosition,
                    projectile.launch.targetPosition,
                    projectile.launch.arcHeight,
                    impactProgress));
            (void)impacts.resolveProjectileHit(
                projectile.launch.source,
                hit->target,
                hit->position,
                projectile.launch.effect,
                outEvents);
            outEvents.emplace_back(
                ProjectileImpactedEvent{
                    projectile.id,
                    projectile.launch.kind,
                    projectile.launch.source,
                    hit->target,
                    hit->position,
                    impactDirection,
                    impactProgress,
                    ProjectileImpactSurface::Entity,
                });
            projectile.completed = true;
        }

        if (!projectile.completed && currentProgress >= 1.0f)
        {
            const sf::Vector2f impactDirection = normalized(
                ProjectileTrajectory::tangentAt(
                    projectile.launch.sourcePosition,
                    projectile.launch.targetPosition,
                    projectile.launch.arcHeight,
                    1.0f));
            outEvents.emplace_back(
                ProjectileImpactedEvent{
                    projectile.id,
                    projectile.launch.kind,
                    projectile.launch.source,
                    {},
                    projectile.launch.targetPosition,
                    impactDirection,
                    1.0f,
                    ProjectileImpactSurface::Ground,
                });
            projectile.completed = true;
        }
    }

    m_active.erase(
        std::remove_if(
            m_active.begin(),
            m_active.end(),
            [](const ActiveProjectile& projectile)
            {
                return projectile.completed;
            }),
        m_active.end());
}
}
