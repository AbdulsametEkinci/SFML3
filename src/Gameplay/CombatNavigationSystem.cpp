#include "CombatNavigationSystem.hpp"

#include "CollisionBodyAdapter.hpp"
#include "../Entity/NavigationGoalComponent.hpp"
#include "../Entity/SteeringRequestComponent.hpp"
#include "../Entity/UnitOrderComponent.hpp"
#include "../Physics/CollisionWorld.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace Gameplay
{
namespace
{
constexpr float directSteeringDistance = 176.0f;
constexpr int defaultTrackedCellStride = 4;
constexpr float progressSampleWindow = 0.20f;
constexpr float minimumProgressDistance = 2.0f;
constexpr float stuckTimeout = 0.80f;

float lengthSquared(sf::Vector2f value)
{
    return value.x * value.x + value.y * value.y;
}

float distance(sf::Vector2f first, sf::Vector2f second)
{
    return std::sqrt(lengthSquared(first - second));
}

bool hasArrivalEllipse(sf::Vector2f radii)
{
    return radii.x > 0.0f && radii.y > 0.0f;
}

bool insideEllipse(
    sf::Vector2f point,
    sf::Vector2f center,
    sf::Vector2f radii)
{
    if (!hasArrivalEllipse(radii))
    {
        return false;
    }
    const sf::Vector2f normalizedDelta{
        (point.x - center.x) / radii.x,
        (point.y - center.y) / radii.y,
    };
    return lengthSquared(normalizedDelta) <= 1.0f;
}

sf::Vector2f movementDirection(
    sf::Vector2f position,
    sf::Vector2f destination,
    float speed,
    float speedMultiplier,
    float dt,
    float arrivalSlowdownDistance)
{
    if (speed <= 0.0f || speedMultiplier <= 0.0f || dt <= 0.0f)
    {
        return {};
    }
    const sf::Vector2f delta = destination - position;
    const float remaining = std::sqrt(lengthSquared(delta));
    if (remaining <= 0.001f)
    {
        return {};
    }
    const float arrivalScale = arrivalSlowdownDistance > 0.0f
        ? std::clamp(remaining / arrivalSlowdownDistance, 0.0f, 1.0f)
        : 1.0f;
    const float requestedDistance = std::min(
        speed * speedMultiplier * arrivalScale * dt,
        remaining);
    return delta *
        (requestedDistance / remaining / dt / speed / speedMultiplier);
}

void cancelRoute(
    EntityId actor,
    Navigation::System& navigation,
    NavigationAgentComponent& agent)
{
    if (agent.destination ||
        agent.pathState != NavigationPathState::Idle ||
        agent.routeStage != Navigation::NavigationRouteStage::Idle)
    {
        navigation.cancel(actor);
        agent.clearRoute();
    }
}

void addUniqueGoal(
    const Navigation::LevelGrid& grid,
    GridCell cell,
    std::vector<GridCell>& outGoals)
{
    if (!grid.inside(cell) || !grid.isTerrainWalkable(cell) ||
        std::find(outGoals.begin(), outGoals.end(), cell) != outGoals.end())
    {
        return;
    }
    outGoals.push_back(cell);
}

void buildPointGoals(
    const Navigation::LevelGrid& grid,
    sf::Vector2f position,
    std::vector<GridCell>& outGoals)
{
    outGoals.clear();
    const GridCell center = grid.worldToCell(position);
    constexpr std::array<GridCell, 9> offsets{
        GridCell{0, 0}, GridCell{-1, 0}, GridCell{1, 0},
        GridCell{0, -1}, GridCell{0, 1}, GridCell{-1, -1},
        GridCell{1, -1}, GridCell{-1, 1}, GridCell{1, 1},
    };
    for (const GridCell offset : offsets)
    {
        addUniqueGoal(
            grid,
            {center.x + offset.x, center.y + offset.y},
            outGoals);
    }
}

void buildEllipseGoals(
    const Navigation::LevelGrid& grid,
    sf::Vector2f position,
    sf::Vector2f radii,
    std::vector<GridCell>& outGoals)
{
    outGoals.clear();
    const GridCell minimum = grid.worldToCell(position - radii);
    const GridCell maximum = grid.worldToCell(position + radii);
    const int minimumX = std::clamp(minimum.x, 0, grid.width - 1);
    const int maximumX = std::clamp(maximum.x, 0, grid.width - 1);
    const int minimumY = std::clamp(minimum.y, 0, grid.height - 1);
    const int maximumY = std::clamp(maximum.y, 0, grid.height - 1);
    for (int y = minimumY; y <= maximumY; ++y)
    {
        for (int x = minimumX; x <= maximumX; ++x)
        {
            const GridCell cell{x, y};
            if (insideEllipse(grid.cellCenter(cell), position, radii))
            {
                addUniqueGoal(grid, cell, outGoals);
            }
        }
    }
    if (outGoals.empty())
    {
        buildPointGoals(grid, position, outGoals);
    }
}

sf::Vector2f coarseTrackedPosition(
    const Navigation::LevelGrid& grid,
    sf::Vector2f position,
    int requestedStride)
{
    GridCell cell = grid.worldToCell(position);
    if (!grid.inside(cell))
    {
        return position;
    }
    const int stride = std::max(requestedStride, 1);
    cell.x = std::min(
        (cell.x / stride) * stride + stride / 2,
        grid.width - 1);
    cell.y = std::min(
        (cell.y / stride) * stride + stride / 2,
        grid.height - 1);
    return grid.cellCenter(cell);
}

bool directPathClear(
    EntityId actor,
    sf::Vector2f from,
    sf::Vector2f to,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld)
{
    const CollisionBodyView body =
        CollisionBodyAdapter::fromEntity(actor, components);
    const float pathDistance = distance(from, to);
    const int samples = std::max(
        1,
        static_cast<int>(std::ceil(pathDistance / 28.0f)));
    for (int sample = 1; sample <= samples; ++sample)
    {
        const float ratio =
            static_cast<float>(sample) / static_cast<float>(samples);
        if (!collisionWorld.allowsPosition(
                body,
                from + (to - from) * ratio))
        {
            return false;
        }
    }
    return true;
}

void resetProgress(
    const TransformComponent& transform,
    NavigationGoalComponent& goal)
{
    goal.lastProgressPosition = transform.position;
    goal.progressSampleElapsed = 0.0f;
    goal.stuckElapsed = 0.0f;
    goal.observesProgress = true;
}

void observeProgress(
    EntityId actor,
    const TransformComponent& transform,
    float dt,
    NavigationGoalComponent& goal,
    NavigationAgentComponent& agent,
    Navigation::System& navigation)
{
    if (!goal.observesProgress)
    {
        resetProgress(transform, goal);
        return;
    }
    if (agent.pathState == NavigationPathState::Searching)
    {
        resetProgress(transform, goal);
        return;
    }
    goal.progressSampleElapsed += std::max(dt, 0.0f);
    if (goal.progressSampleElapsed < progressSampleWindow)
    {
        return;
    }

    const float sampledElapsed = goal.progressSampleElapsed;
    const float minimumProgressSquared =
        minimumProgressDistance * minimumProgressDistance;
    if (lengthSquared(transform.position - goal.lastProgressPosition) <
        minimumProgressSquared)
    {
        goal.stuckElapsed += sampledElapsed;
    }
    else
    {
        goal.stuckElapsed = 0.0f;
    }
    goal.lastProgressPosition = transform.position;
    goal.progressSampleElapsed = 0.0f;
    if (goal.stuckElapsed >= stuckTimeout)
    {
        cancelRoute(actor, navigation, agent);
        resetProgress(transform, goal);
        goal.status = NavigationGoalStatus::Pending;
    }
}

void publishSteering(
    EntityId actor,
    std::uint64_t orderId,
    sf::Vector2f direction,
    float speedMultiplier,
    ComponentRegistry& components)
{
    SteeringRequestComponent* request =
        components.getSteeringRequest(actor);
    if (!request)
    {
        request = &components.set<SteeringRequestComponent>(
            actor,
            SteeringRequestComponent{});
    }
    request->ownerOrderId = orderId;
    request->direction = direction;
    request->speedMultiplier = speedMultiplier;
    request->active = true;
}
}

void CombatNavigationSystem::clear()
{
    m_goals.clear();
}

void CombatNavigationSystem::resolve(
    World::GameWorld& world,
    Navigation::System& navigation,
    CollisionWorld& collisionWorld,
    float dt)
{
    ComponentRegistry& components = world.components();
    const Navigation::Grid& navigationGrid = world.navigationGrid();
    components.each<
        NavigationGoalComponent,
        NavigationAgentComponent,
        UnitOrderComponent,
        TransformComponent,
        MotionComponent>(
        [&](EntityId actor,
            NavigationGoalComponent& goal,
            NavigationAgentComponent& agent,
            const UnitOrderComponent& order,
            const TransformComponent& transform,
            const MotionComponent& motion)
        {
        agent.update(dt);
        const bool ownsCurrentOrder =
            goal.ownerOrderId != 0 && goal.ownerOrderId == order.orderId;
        const bool requiresEntityDestination =
            goal.kind != NavigationGoalKind::MoveOrder;
        if (!goal.active || !ownsCurrentOrder ||
            (requiresEntityDestination && !goal.destination))
        {
            cancelRoute(actor, navigation, agent);
            goal.status = NavigationGoalStatus::Inactive;
            goal.observesProgress = false;
            publishSteering(
                actor, order.orderId, {}, 1.0f, components);
            return;
        }

        if (goal.resolvedRevision != goal.revision)
        {
            cancelRoute(actor, navigation, agent);
            goal.resolvedRevision = goal.revision;
            goal.status = NavigationGoalStatus::Pending;
            resetProgress(transform, goal);
        }

        const int actorLevel = collisionWorld.collisionLevel(actor);
        const float remaining = distance(transform.position, goal.position);
        const bool usesArrivalEllipse =
            hasArrivalEllipse(goal.arrivalRadii);
        const bool arrived = actorLevel == goal.level &&
            (usesArrivalEllipse
                 ? insideEllipse(
                       transform.position,
                       goal.position,
                       goal.arrivalRadii)
                 : remaining <= std::max(goal.arrivalRadius, 0.0f));
        if (arrived)
        {
            cancelRoute(actor, navigation, agent);
            goal.status = NavigationGoalStatus::Arrived;
            goal.observesProgress = false;
            publishSteering(
                actor, order.orderId, {}, 1.0f, components);
            return;
        }

        observeProgress(
            actor,
            transform,
            dt,
            goal,
            agent,
            navigation);

        const bool longRangeGuardFollow =
            goal.kind == NavigationGoalKind::GuardSlot &&
            !usesArrivalEllipse && goal.arrivalRadius > 0.0f;
        sf::Vector2f directPathTarget = goal.position;
        if (longRangeGuardFollow && remaining > 0.001f)
        {
            const float travelDistance = std::max(
                remaining - goal.arrivalRadius,
                0.0f);
            directPathTarget = transform.position +
                (goal.position - transform.position) *
                    (travelDistance / remaining);
        }
        const float directTravelDistance = distance(
            transform.position,
            directPathTarget);
        if (actorLevel == goal.level &&
            directTravelDistance <= directSteeringDistance &&
            directPathClear(
                actor,
                transform.position,
                directPathTarget,
                components,
                collisionWorld))
        {
            cancelRoute(actor, navigation, agent);
            goal.status = NavigationGoalStatus::Moving;
            publishSteering(
                actor,
                order.orderId,
                movementDirection(
                    transform.position,
                    goal.position,
                    motion.speed,
                    goal.speedMultiplier,
                    dt,
                    goal.arrivalSlowdownDistance),
                goal.speedMultiplier,
                components);
            return;
        }

        const Navigation::LevelGrid* targetGrid =
            navigationGrid.findLevel(goal.level);
        if (!targetGrid)
        {
            cancelRoute(actor, navigation, agent);
            goal.status = NavigationGoalStatus::Unreachable;
            publishSteering(
                actor, order.orderId, {}, 1.0f, components);
            return;
        }

        const sf::Vector2f routePosition = coarseTrackedPosition(
            *targetGrid,
            goal.position,
            usesArrivalEllipse
                ? goal.trackingCellStride
                : defaultTrackedCellStride);
        if (usesArrivalEllipse)
        {
            buildEllipseGoals(
                *targetGrid,
                routePosition,
                goal.arrivalRadii,
                m_goals);
        }
        else
        {
            buildPointGoals(*targetGrid, routePosition, m_goals);
        }
        if (m_goals.empty())
        {
            cancelRoute(actor, navigation, agent);
            goal.status = NavigationGoalStatus::Unreachable;
            publishSteering(
                actor, order.orderId, {}, 1.0f, components);
            return;
        }

        Navigation::RouteRequest request{
            goal.destination,
            routePosition,
            goal.level,
            m_goals,
        };
        request.allowsPositionOnlyDestination =
            goal.kind == NavigationGoalKind::MoveOrder;
        const Navigation::RouteSearchStatus status = navigation.plan(
            navigationGrid,
            collisionWorld,
            CollisionBodyAdapter::fromEntity(actor, components),
            request,
            agent,
            dt);
        goal.status = status == Navigation::RouteSearchStatus::Found
            ? NavigationGoalStatus::Moving
            : (status == Navigation::RouteSearchStatus::Pending
                   ? NavigationGoalStatus::Pending
                   : NavigationGoalStatus::Unreachable);
        publishSteering(
            actor,
            order.orderId,
            status == Navigation::RouteSearchStatus::Found
                ? navigation.movementDirection(
                      agent,
                      transform.position,
                      motion.speed * goal.speedMultiplier,
                      dt)
                : sf::Vector2f{},
            goal.speedMultiplier,
            components);
        });
}
}
