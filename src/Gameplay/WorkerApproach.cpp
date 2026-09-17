#include "WorkerApproach.hpp"
#include "WorkerInteractionQuery.hpp"
#include "CollisionBodyAdapter.hpp"
#include "../Navigation/NavigationSystem.hpp"

namespace Gameplay
{
void WorkerApproach::idle(EntityId worker, const WorkerApproachContext& context) const
{
    auto& components = context.components;
    auto& state = *components.getWorker(worker);
    state.stopWork(); // Retry deadline is a separate lifetime.
    auto* agent = components.getNavigationAgent(worker);
    if (agent && components.getMotion(worker))
    {
        const auto body = CollisionBodyAdapter::fromEntity(worker, components);
        if (context.navigation.settleActiveRamp(
                context.navigationGrid, context.collisionWorld, body, *agent, context.dt))
        {
            state.isMoving = true;
            context.outIntents.emplace_back(MoveIntent{
                worker,
                context.navigation.movementDirection(
                    *agent,
                    components.getTransform(worker)->position,
                    components.getMotion(worker)->speed,
                    context.dt),
                1.0f,
                MoveIntentAuthority::WorkerOrder,
            });
            return;
        }
    }
    context.outIntents.emplace_back(
        MoveIntent{
            worker,
            {},
            1.0f,
            MoveIntentAuthority::WorkerOrder,
        });
}

WorkerApproachResult WorkerApproach::advance(
    EntityId worker, EntityId target, const WorkerApproachContext& context) const
{
    auto& components = context.components;
    auto& state = *components.getWorker(worker);
    auto* agent = components.getNavigationAgent(worker);
    const auto* transform = components.getTransform(target);
    const auto* level = components.getLevel(target);
    if (!transform || !level || !agent || !components.getMotion(worker) ||
        !WorkerInteractionQueries::resolveStartAnchor(
            worker, components, context.navigationGrid, context.collisionWorld))
        return WorkerApproachResult::Unreachable;

    const auto facing = WorkerInteractionQueries::attackFacingForOverlap(
        worker, components, target, context.collisionWorld);
    if (facing)
    {
        components.getFacing(worker)->face(*facing == HorizontalFacing::Left
            ? sf::Vector2f{-1.0f, 0.0f} : sf::Vector2f{1.0f, 0.0f});
        context.navigation.cancel(worker);
        // Keep the physical ramp exit committed until navigation settles it.
        if (agent->isRampTransitioning()) agent->clearDestination();
        else agent->clearRoute();
        state.isMoving = false;
        context.outIntents.emplace_back(
            MoveIntent{
                worker,
                {},
                1.0f,
                MoveIntentAuthority::WorkerOrder,
            });
        return WorkerApproachResult::Arrived;
    }

    if (state.cycle.swinging())
    {
        // Target movement is an automatic interruption, not a user cancellation.
        state.cycle.finish(context.dt);
        state.isMoving = false;
        context.outIntents.emplace_back(
            MoveIntent{
                worker,
                {},
                1.0f,
                MoveIntentAuthority::WorkerOrder,
            });
        return WorkerApproachResult::Moving;
    }

    const auto* grid = context.navigationGrid.findLevel(level->current);
    if (!grid) return WorkerApproachResult::Unreachable;
    std::vector<InteractionSlot> slots;
    WorkerInteractionQueries::approachSlots(components, worker, target, *grid, slots);
    if (slots.empty()) return WorkerApproachResult::Unreachable;

    state.stopWork();
    const Navigation::RouteRequest request{target, transform->position,
        level->current, goalCells(slots)};
    const auto status = context.navigation.plan(context.navigationGrid,
        context.collisionWorld, CollisionBodyAdapter::fromEntity(worker, components),
        request, *agent, context.dt);
    if (status == Navigation::RouteSearchStatus::Unreachable)
        return WorkerApproachResult::Unreachable;
    state.isMoving = status != Navigation::RouteSearchStatus::Pending;
    context.outIntents.emplace_back(MoveIntent{
        worker,
        state.isMoving
            ? context.navigation.movementDirection(
                  *agent,
                  components.getTransform(worker)->position,
                  components.getMotion(worker)->speed,
                  context.dt)
            : sf::Vector2f{},
        1.0f,
        MoveIntentAuthority::WorkerOrder,
    });
    return WorkerApproachResult::Moving;
}
}
