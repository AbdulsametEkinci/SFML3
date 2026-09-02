#include "WorkerOrderExecutor.hpp"

#include "CollisionBodyAdapter.hpp"
#include "InteractionSlot.hpp"
#include "ResourceProfileCatalog.hpp"
#include "ResourceTargetQuery.hpp"
#include "WorkerOrderState.hpp"
#include "../Navigation/NavigationSystem.hpp"

#include <algorithm>
#include <optional>

namespace Gameplay
{
namespace
{
constexpr float unreachableTargetRetryDelay = 2.0f;

const InteractionSlot* findSlot(
    const std::vector<InteractionSlot>& slots,
    GridCell cell)
{
    const auto found = std::find_if(
        slots.begin(),
        slots.end(),
        [cell](const InteractionSlot& slot)
        {
            return slot.cell == cell;
        });
    return found != slots.end() ? &*found : nullptr;
}

NavigationAgentComponent* navigationAgent(
    ComponentRegistry& components,
    EntityId id)
{
    return components.getNavigationAgent(id);
}

void clearNavigation(
    Navigation::System& navigation,
    EntityId workerId,
    NavigationAgentComponent* agent)
{
    navigation.cancel(workerId);
    if (agent)
    {
        agent->clearRoute();
    }
}

std::optional<Navigation::RouteAnchor> resolveStartAnchor(
    EntityId workerId,
    const ComponentRegistry& components,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld)
{
    int effectiveLevel = collisionWorld.collisionLevel(workerId);
    if (effectiveLevel < 0)
    {
        effectiveLevel = components.getLevel(workerId)->current;
    }

    std::optional<RampId> rampAnchor =
        components.getRampTraversal(workerId)->activeRampId;
    if (components.getNavigationAgent(workerId) &&
        components.getNavigationAgent(workerId)->isRampTransitioning())
    {
        rampAnchor = components.getNavigationAgent(workerId)->routeRamp;
        effectiveLevel = components.getNavigationAgent(workerId)->rampExitLevel;
    }

    const Navigation::RouteAnchor anchor =
        navigationGrid.routeAnchor(
            components.getTransform(workerId)->position,
            effectiveLevel,
            rampAnchor);
    return navigationGrid.findLevel(anchor.level)
               ? std::optional<Navigation::RouteAnchor>{anchor}
               : std::nullopt;
}

const GatherResourceOrder* gatherOrder(
    const ComponentRegistry& components,
    EntityId id)
{
    return components.getOrder(id)
               ? components.getOrder(id)->get<GatherResourceOrder>()
               : nullptr;
}

void abandonOrder(
    EntityId workerId,
    ComponentRegistry& components,
    WorkerOrderExecutionContext& context)
{
    context.assignment.releaseWorker(workerId);
    context.navigation.cancel(workerId);
    context.routeQualification.cancel(workerId);
    resetWorkerOrderState(
        workerId,
        components,
        WorkerNavigationReset::ClearRoute);
    context.outIntents.emplace_back(MoveIntent{workerId, {}});
}

void settleWithoutWork(
    EntityId workerId,
    ComponentRegistry& components,
    WorkerOrderExecutionContext& context)
{
    context.assignment.releaseWorker(workerId);
    context.routeQualification.cancel(workerId);
    resetWorkerOrderState(
        workerId,
        components,
        WorkerNavigationReset::Preserve);

    NavigationAgentComponent* agent = navigationAgent(components, workerId);
    if (agent && components.getMotion(workerId))
    {
        if (agent->destination)
        {
            context.navigation.cancel(workerId);
            if (agent->isRampTransitioning())
            {
                agent->clearDestination();
            }
            else
            {
                agent->clearRoute();
            }
        }

        const CollisionBodyView body =
            CollisionBodyAdapter::fromEntity(workerId, components);
        if (context.navigation.settleActiveRamp(
                context.navigationGrid,
                context.collisionWorld,
                body,
                *agent,
                context.dt))
        {
            context.outIntents.emplace_back(
                MoveIntent{
                    workerId,
                    context.navigation.movementDirection(
                        *agent,
                        components.getTransform(workerId)->position,
                        components.getMotion(workerId)->speed,
                        context.dt),
                });
            return;
        }
    }

    context.navigation.cancel(workerId);
    if (agent)
    {
        agent->clear();
    }
    context.outIntents.emplace_back(MoveIntent{workerId, {}});
}

void standIdle(
    EntityId workerId,
    ComponentRegistry& components,
    WorkerOrderExecutionContext& context)
{
    WorkerComponent& state = *components.getWorker(workerId);
    state.phase = WorkerPhase::Idle;
    state.workElapsed = 0.0f;
    state.impactTriggered = false;
    NavigationAgentComponent* agent = navigationAgent(components, workerId);
    if (agent && components.getMotion(workerId))
    {
        const CollisionBodyView body =
            CollisionBodyAdapter::fromEntity(workerId, components);
        if (context.navigation.settleActiveRamp(
                context.navigationGrid,
                context.collisionWorld,
                body,
                *agent,
                context.dt))
        {
            context.outIntents.emplace_back(
                MoveIntent{
                    workerId,
                    context.navigation.movementDirection(
                        *agent,
                        components.getTransform(workerId)->position,
                        components.getMotion(workerId)->speed,
                        context.dt),
                });
            return;
        }
    }

    context.outIntents.emplace_back(MoveIntent{workerId, {}});
}
}

WorkerOrderExecutionResult WorkerOrderExecutor::execute(
    EntityId workerId,
    ComponentRegistry& components,
    WorkerOrderExecutionContext& context) const
{
    const ResourceWorkStrategy* strategy =
        resourceWorkStrategy(components.getPawn(workerId)->job);
    if (!strategy)
    {
        settleWithoutWork(workerId, components, context);
        return WorkerOrderExecutionResult::Handled;
    }

    if (!resolveStartAnchor(
            workerId,
            components,
            context.navigationGrid,
            context.collisionWorld))
    {
        abandonOrder(workerId, components, context);
        return WorkerOrderExecutionResult::Handled;
    }

    WorkerComponent& workerState = *components.getWorker(workerId);
    NavigationAgentComponent* agent = navigationAgent(components, workerId);
    const GatherResourceOrder* order = gatherOrder(components, workerId);
    if (!order && context.assignment.isValidatingTarget(workerId))
    {
        workerState.reset();
        context.outIntents.emplace_back(MoveIntent{workerId, {}});
        return WorkerOrderExecutionResult::Handled;
    }

    const EntityId targetId = order ? order->source : EntityId{};
    if (!context.entities.contains(targetId) || !order ||
        order->resource != strategy->targetResource ||
        !ResourceTargetQueries::isEligible(
            workerId,
            components,
            targetId,
            strategy->targetResource,
            strategy->acquisitionRadius))
    {
        const bool wasTrackingTarget =
            static_cast<bool>(targetId) ||
            (agent && static_cast<bool>(agent->destination));
        context.assignment.releaseWorker(workerId);
        context.routeQualification.cancel(workerId);
        if (wasTrackingTarget)
        {
            context.navigation.cancel(workerId);
        }
        resetWorkerOrderState(
            workerId,
            components,
            wasTrackingTarget
                ? WorkerNavigationReset::ClearRoute
                : WorkerNavigationReset::Preserve);

        standIdle(workerId, components, context);
        return WorkerOrderExecutionResult::NeedsAcquisition;
    }

    const int targetLevel = components.getLevel(targetId)->current;
    const Navigation::LevelGrid* targetGrid =
        context.navigationGrid.findLevel(targetLevel);
    if (!targetGrid)
    {
        abandonOrder(workerId, components, context);
        return WorkerOrderExecutionResult::Handled;
    }

    std::vector<InteractionSlot> slots;
    ResourceTargetQueries::approachSlots(
        components,
        workerId,
        targetId,
        *targetGrid,
        slots);
    if (slots.empty())
    {
        abandonOrder(workerId, components, context);
        return WorkerOrderExecutionResult::Handled;
    }

    const InteractionSlot* activeSlot = nullptr;
    if (agent && agent->goalCell &&
        agent->matches(
            targetId,
            components.getTransform(targetId)->position,
            targetLevel) &&
        agent->routeStage == Navigation::NavigationRouteStage::ToDestination &&
        agent->arrived())
    {
        activeSlot = findSlot(slots, *agent->goalCell);
    }
    if (!activeSlot && (!agent || !agent->hasRemainingPath()))
    {
        activeSlot = findSlot(
            slots,
            targetGrid->worldToCell(components.getTransform(workerId)->position));
    }
    if (activeSlot)
    {
        components.getFacing(workerId)->face(
            activeSlot->requiredFacing == HorizontalFacing::Left
                ? sf::Vector2f{-1.0f, 0.0f}
                : sf::Vector2f{1.0f, 0.0f});
    }

    const std::optional<HorizontalFacing> attackFacing =
        ResourceTargetQueries::attackFacingForOverlap(
            workerId,
            components,
            targetId,
            context.collisionWorld);
    if (attackFacing)
    {
        components.getFacing(workerId)->face(
            *attackFacing == HorizontalFacing::Left
                ? sf::Vector2f{-1.0f, 0.0f}
                : sf::Vector2f{1.0f, 0.0f});
    }

    if (!attackFacing)
    {
        workerState.phase = WorkerPhase::MovingToTarget;
        workerState.workElapsed = 0.0f;
        workerState.impactTriggered = false;

        if (!agent || !components.getMotion(workerId))
        {
            context.outIntents.emplace_back(
                MoveIntent{workerId, {}});
            return WorkerOrderExecutionResult::Handled;
        }

        const CollisionBodyView body =
            CollisionBodyAdapter::fromEntity(workerId, components);
        const Navigation::RouteRequest request{
            targetId,
            components.getTransform(targetId)->position,
            targetLevel,
            goalCells(slots),
        };
        const Navigation::RouteSearchStatus status =
            context.navigation.plan(
                context.navigationGrid,
                context.collisionWorld,
                body,
                request,
                *agent,
                context.dt);
        if (status == Navigation::RouteSearchStatus::Unreachable)
        {
            agent->reject(targetId, unreachableTargetRetryDelay);
            abandonOrder(workerId, components, context);
            return WorkerOrderExecutionResult::Handled;
        }
        if (status == Navigation::RouteSearchStatus::Pending)
        {
            context.outIntents.emplace_back(
                MoveIntent{workerId, {}});
            return WorkerOrderExecutionResult::Handled;
        }

        context.outIntents.emplace_back(
            MoveIntent{
                workerId,
                context.navigation.movementDirection(
                    *agent,
                    components.getTransform(workerId)->position,
                    components.getMotion(workerId)->speed,
                    context.dt),
            });
        return WorkerOrderExecutionResult::Handled;
    }

    context.routeQualification.cancel(workerId);
    context.assignment.clearTargetValidation(workerId);
    clearNavigation(context.navigation, workerId, agent);
    context.outIntents.emplace_back(MoveIntent{workerId, {}});
    const int impacts =
        strategy->advanceInteraction(workerState, context.dt);
    for (int impact = 0; impact < impacts; ++impact)
    {
        context.outIntents.emplace_back(
            ResourceHitIntent{workerId, targetId});
    }
    return WorkerOrderExecutionResult::Handled;
}
}
