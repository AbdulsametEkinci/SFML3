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

NavigationAgentComponent* navigationAgent(BaseEntity& worker)
{
    return worker.navigationAgent()
               ? &*worker.navigationAgent()
               : nullptr;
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
    const BaseEntity& worker,
    EntityId workerId,
    const Navigation::Grid& navigationGrid,
    const CollisionWorld& collisionWorld)
{
    int effectiveLevel = collisionWorld.collisionLevel(workerId);
    if (effectiveLevel < 0)
    {
        effectiveLevel = worker.level().current;
    }

    std::optional<RampId> rampAnchor =
        worker.rampTraversal().activeRampId;
    if (worker.navigationAgent() &&
        worker.navigationAgent()->isRampTransitioning())
    {
        rampAnchor = worker.navigationAgent()->routeRamp;
        effectiveLevel = worker.navigationAgent()->rampExitLevel;
    }

    const Navigation::RouteAnchor anchor =
        navigationGrid.routeAnchor(
            worker.transform().position,
            effectiveLevel,
            rampAnchor);
    return navigationGrid.findLevel(anchor.level)
               ? std::optional<Navigation::RouteAnchor>{anchor}
               : std::nullopt;
}

const GatherResourceOrder* gatherOrder(const BaseEntity& worker)
{
    return worker.orders()
               ? worker.orders()->get<GatherResourceOrder>()
               : nullptr;
}

void abandonOrder(
    EntityId workerId,
    BaseEntity& worker,
    WorkerOrderExecutionContext& context)
{
    context.assignment.releaseWorker(workerId);
    context.navigation.cancel(workerId);
    context.routeQualification.cancel(workerId);
    resetWorkerOrderState(
        worker,
        WorkerNavigationReset::ClearRoute);
    context.outIntents.emplace_back(MoveIntent{workerId, {}});
}

void settleWithoutWork(
    EntityId workerId,
    BaseEntity& worker,
    WorkerOrderExecutionContext& context)
{
    context.assignment.releaseWorker(workerId);
    context.routeQualification.cancel(workerId);
    resetWorkerOrderState(
        worker,
        WorkerNavigationReset::Preserve);

    NavigationAgentComponent* agent = navigationAgent(worker);
    if (agent && worker.motion())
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
            CollisionBodyAdapter::fromEntity(workerId, worker);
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
                        worker.transform().position,
                        worker.motion()->speed,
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
    BaseEntity& worker,
    WorkerOrderExecutionContext& context)
{
    WorkerComponent& state = *worker.worker();
    state.phase = WorkerPhase::Idle;
    state.workElapsed = 0.0f;
    state.impactTriggered = false;
    NavigationAgentComponent* agent = navigationAgent(worker);
    if (agent && worker.motion())
    {
        const CollisionBodyView body =
            CollisionBodyAdapter::fromEntity(workerId, worker);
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
                        worker.transform().position,
                        worker.motion()->speed,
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
    BaseEntity& worker,
    WorkerOrderExecutionContext& context) const
{
    const ResourceWorkStrategy* strategy =
        resourceWorkStrategy(worker.pawn()->job);
    if (!strategy)
    {
        settleWithoutWork(workerId, worker, context);
        return WorkerOrderExecutionResult::Handled;
    }

    if (!resolveStartAnchor(
            worker,
            workerId,
            context.navigationGrid,
            context.collisionWorld))
    {
        abandonOrder(workerId, worker, context);
        return WorkerOrderExecutionResult::Handled;
    }

    WorkerComponent& workerState = *worker.worker();
    NavigationAgentComponent* agent = navigationAgent(worker);
    const GatherResourceOrder* order = gatherOrder(worker);
    if (!order && context.assignment.isValidatingTarget(workerId))
    {
        workerState.reset();
        context.outIntents.emplace_back(MoveIntent{workerId, {}});
        return WorkerOrderExecutionResult::Handled;
    }

    const EntityId targetId = order ? order->source : EntityId{};
    BaseEntity* target = context.entities.find(targetId);
    if (!target || !order ||
        order->resource != strategy->targetResource ||
        !ResourceTargetQueries::isEligible(
            workerId,
            worker,
            targetId,
            *target,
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
            worker,
            wasTrackingTarget
                ? WorkerNavigationReset::ClearRoute
                : WorkerNavigationReset::Preserve);

        standIdle(workerId, worker, context);
        return WorkerOrderExecutionResult::NeedsAcquisition;
    }

    const int targetLevel = target->level().current;
    const Navigation::LevelGrid* targetGrid =
        context.navigationGrid.findLevel(targetLevel);
    if (!targetGrid)
    {
        abandonOrder(workerId, worker, context);
        return WorkerOrderExecutionResult::Handled;
    }

    std::vector<InteractionSlot> slots;
    ResourceTargetQueries::approachSlots(
        worker,
        *target,
        *targetGrid,
        slots);
    if (slots.empty())
    {
        abandonOrder(workerId, worker, context);
        return WorkerOrderExecutionResult::Handled;
    }

    const InteractionSlot* activeSlot = nullptr;
    if (agent && agent->goalCell &&
        agent->matches(
            targetId,
            target->transform().position,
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
            targetGrid->worldToCell(worker.transform().position));
    }
    if (activeSlot)
    {
        worker.facing().face(
            activeSlot->requiredFacing == HorizontalFacing::Left
                ? sf::Vector2f{-1.0f, 0.0f}
                : sf::Vector2f{1.0f, 0.0f});
    }

    const std::optional<HorizontalFacing> attackFacing =
        ResourceTargetQueries::attackFacingForOverlap(
            workerId,
            worker,
            targetId,
            *target,
            context.collisionWorld);
    if (attackFacing)
    {
        worker.facing().face(
            *attackFacing == HorizontalFacing::Left
                ? sf::Vector2f{-1.0f, 0.0f}
                : sf::Vector2f{1.0f, 0.0f});
    }

    if (!attackFacing)
    {
        workerState.phase = WorkerPhase::MovingToTarget;
        workerState.workElapsed = 0.0f;
        workerState.impactTriggered = false;

        if (!agent || !worker.motion())
        {
            context.outIntents.emplace_back(
                MoveIntent{workerId, {}});
            return WorkerOrderExecutionResult::Handled;
        }

        const CollisionBodyView body =
            CollisionBodyAdapter::fromEntity(workerId, worker);
        const Navigation::RouteRequest request{
            targetId,
            target->transform().position,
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
            abandonOrder(workerId, worker, context);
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
                    worker.transform().position,
                    worker.motion()->speed,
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
