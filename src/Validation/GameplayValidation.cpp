#include "GameplayValidation.hpp"

#include "../Content/GameCatalogLoader.hpp"
#include "../Gameplay/ResourceAssignmentState.hpp"
#include "../Gameplay/ResourceProfileCatalog.hpp"
#include "../Gameplay/PawnJobSystem.hpp"
#include "../Gameplay/WorkerOrderState.hpp"
#include "../Gameplay/PawnWorkPolicy.hpp"
#include "../Gameplay/GameplayIntent.hpp"
#include "../Gameplay/LevelFlowSystem.hpp"
#include "../Entity/WorkerInventoryComponent.hpp"
#include "../Entity/ResourceKind.hpp"
#include "../Navigation/NavigationSystem.hpp"
#include "../Navigation/NavigationGrid.hpp"
#include "../Navigation/AStarPathfinder.hpp"
#include "../Rendering/RenderSceneBuilder.hpp"

#include <cstddef>
#include <iostream>
#include <optional>
#include <string_view>
#include <utility>

namespace
{
Navigation::LevelGrid makeOpenGrid(int width, int height)
{
    Navigation::LevelGrid grid;
    grid.width = width;
    grid.height = height;

    const std::size_t cellCount =
        static_cast<std::size_t>(width * height);
    grid.terrainWalkable.assign(cellCount, true);
    grid.terrainComponents.assign(cellCount, 0);
    return grid;
}

bool require(bool condition, std::string_view message)
{
    if (condition)
    {
        return true;
    }

    std::cerr << "[validate-gameplay] FAILED: " << message << '\n';
    return false;
}

bool validateBudgetedPathSearch()
{
    const Navigation::LevelGrid grid = makeOpenGrid(16, 16);
    const GridCell start{0, 0};
    const GridCell goal{15, 15};
    const auto canTraverse = [&grid](GridCell cell)
    {
        return grid.isTerrainWalkable(cell);
    };
    const auto canTransition = [](GridCell, GridCell)
    {
        return true;
    };

    Navigation::AStarPathfinder pathfinder;
    Navigation::PathSearchJob job = pathfinder.beginSearch(
        grid,
        start,
        {goal},
        canTraverse);

    if (!require(
            job.status() == Navigation::PathSearchStatus::Pending,
            "a valid distant route must begin in Pending state"))
    {
        return false;
    }

    constexpr std::size_t nodeBudget = 1;
    constexpr std::size_t maximumAdvances = 512;
    std::size_t advances = 0;
    while (job.status() == Navigation::PathSearchStatus::Pending &&
           advances < maximumAdvances)
    {
        const Navigation::PathSearchProgress progress =
            pathfinder.advanceSearch(
                job,
                grid,
                canTraverse,
                canTransition,
                nodeBudget);
        if (!require(
                progress.expandedNodes <= nodeBudget,
                "A* exceeded its per-advance node budget"))
        {
            return false;
        }
        ++advances;
    }

    const Navigation::PathResult& result = job.result();
    return require(
               job.status() == Navigation::PathSearchStatus::Found,
               "budgeted A* did not reach Found within the bounded advances") &&
           require(result.found, "Found search returned an empty result flag") &&
           require(!result.cells.empty(), "Found search returned no route cells") &&
           require(
               result.cells.back() == goal,
               "Found route does not terminate at the requested goal") &&
           require(result.cost > 0, "non-trivial route has a non-positive cost");
}

bool validateBoundedUnreachableSearch()
{
    const Navigation::LevelGrid grid = makeOpenGrid(12, 8);
    const GridCell start{1, 4};
    const GridCell goal{10, 4};
    const auto canTraverse = [&grid](GridCell cell)
    {
        return grid.isTerrainWalkable(cell);
    };
    const auto canTransition = [](GridCell from, GridCell to)
    {
        constexpr int barrierLeft = 5;
        constexpr int barrierRight = 6;
        const bool crossesRight =
            from.x == barrierLeft && to.x == barrierRight;
        const bool crossesLeft =
            from.x == barrierRight && to.x == barrierLeft;
        return !crossesRight && !crossesLeft;
    };

    Navigation::AStarPathfinder pathfinder;
    Navigation::PathSearchJob job = pathfinder.beginSearch(
        grid,
        start,
        {goal},
        canTraverse);

    if (!require(
            job.status() == Navigation::PathSearchStatus::Pending,
            "dynamic separation must start as a resumable search"))
    {
        return false;
    }

    constexpr std::size_t nodeBudget = 3;
    constexpr std::size_t maximumAdvances = 64;
    std::size_t advances = 0;
    while (job.status() == Navigation::PathSearchStatus::Pending &&
           advances < maximumAdvances)
    {
        const Navigation::PathSearchProgress progress =
            pathfinder.advanceSearch(
                job,
                grid,
                canTraverse,
                canTransition,
                nodeBudget);
        if (!require(
                progress.expandedNodes <= nodeBudget,
                "unreachable A* exceeded its per-advance node budget"))
        {
            return false;
        }
        ++advances;
    }

    return require(
               job.status() == Navigation::PathSearchStatus::Unreachable,
               "dynamically unreachable goal did not terminate") &&
           require(
               advances <= maximumAdvances,
               "unreachable search exhausted the validation safety bound") &&
           require(
               !job.result().found && job.result().cells.empty(),
               "unreachable search retained a successful route result");
}

bool validateResourceAssignmentState()
{
    Gameplay::ResourceAssignmentState assignment;
    Gameplay::WorkerAcquisitionQueue queue;
    const EntityId firstWorker{1};
    const EntityId secondWorker{2};
    const EntityId thirdWorker{3};
    const EntityId firstSource{10};
    const EntityId secondSource{11};

    queue.enqueue(firstWorker);
    queue.enqueue(secondWorker);
    queue.enqueue(firstWorker);
    if (!require(
            queue.size() == 2,
            "resource acquisition queue accepted a duplicate worker"))
    {
        return false;
    }

    const std::optional<EntityId> firstPending =
        queue.take();
    const std::optional<EntityId> secondPending =
        queue.take();
    if (!require(
            firstPending == firstWorker && secondPending == secondWorker,
            "resource acquisition queue did not preserve fair queue order") ||
        !require(
            !queue.take().has_value(),
            "empty resource acquisition queue returned a worker"))
    {
        return false;
    }

    assignment.reserve(firstWorker, firstSource);
    assignment.reserve(secondWorker, firstSource);
    if (!require(
            assignment.reservedByOther(firstSource, thirdWorker),
            "full resource source accepted an unassigned worker") ||
        !require(
            !assignment.reservedByOther(firstSource, firstWorker),
            "resource source rejected one of its assigned workers"))
    {
        return false;
    }

    assignment.reserve(firstWorker, secondSource);
    if (!require(
            assignment.workersOnSource(firstSource).size() == 1 &&
                assignment.workersOnSource(firstSource).front() ==
                    secondWorker,
            "moving a reservation left the worker on its previous source") ||
        !require(
            assignment.workersOnSource(secondSource).size() == 1 &&
                assignment.workersOnSource(secondSource).front() ==
                    firstWorker,
            "resource reservation was not committed to the new source"))
    {
        return false;
    }

    assignment.releaseSource(firstSource);
    assignment.releaseWorker(firstWorker);
    return require(
               assignment.workersOnSource(firstSource).empty(),
               "releaseSource retained resource reservations") &&
           require(
               assignment.workersOnSource(secondSource).empty(),
               "releaseWorker retained a resource reservation");
}

bool validateResourceWorkCadence(
    const Gameplay::ResourceWorkCatalog& resourceWork)
{
    const Gameplay::ResourceWorkStrategy* lumberjack =
        resourceWork.find(PawnJob::Lumberjack);
    const Gameplay::ResourceWorkStrategy* butcher =
        resourceWork.find(PawnJob::Butcher);
    if (!require(
            lumberjack && butcher,
            "resource work strategies are missing"))
    {
        return false;
    }

    WorkerComponent worker;
    const int earlyImpacts =
        lumberjack->advanceInteraction(worker, 0.29f);
    const int impact =
        lumberjack->advanceInteraction(worker, 0.01f);
    if (!require(
            earlyImpacts == 0 && impact == 1,
            "lumberjack impact cadence drifted from its authored threshold") ||
        !require(
            worker.cycle.phase() == WorkerSubPhase::Interacting,
            "zero-recovery work did not begin the next interaction cycle"))
    {
        return false;
    }

    worker.reset();
    const int butcherImpact =
        butcher->advanceInteraction(worker, 0.2f);
    const int duplicateImpact =
        butcher->advanceInteraction(worker, 0.19f);
    const int recoveryEntry =
        butcher->advanceInteraction(worker, 0.01f);
    return require(
               butcherImpact == 1 && duplicateImpact == 0 &&
                   recoveryEntry == 0,
               "butcher interaction emitted duplicate impacts") &&
           require(
               worker.cycle.phase() == WorkerSubPhase::Recovering,
               "butcher interaction did not enter recovery");
}

bool validateWorkerInventory()
{
    WorkerInventoryComponent inventory;
    if (!require(
            inventory.collect(ResourceKind::Wood, 10) == 10 &&
                inventory.kind() == ResourceKind::Wood &&
                inventory.amount() == 10,
            "worker inventory did not adopt its first collected resource"))
    {
        return false;
    }

    // This models any number of job/route changes: without a successful
    // collect call, cargo remains untouched.
    if (!require(
            inventory.kind() == ResourceKind::Wood &&
                inventory.amount() == 10,
            "worker inventory changed outside a collection boundary"))
    {
        return false;
    }

    if (!require(
            inventory.collect(ResourceKind::Meat, 10) == 10 &&
                inventory.kind() == ResourceKind::Meat &&
                inventory.amount() == 10,
            "first different-resource collection did not replace cargo"))
    {
        return false;
    }

    inventory.collect(ResourceKind::Meat, 20);
    const int rejectedOverflow =
        inventory.collect(ResourceKind::Meat, 10);
    if (!require(
            inventory.full() && inventory.amount() == 30 &&
                rejectedOverflow == 0,
            "worker inventory capacity invariant failed"))
    {
        return false;
    }

    if (!require(
            inventory.collect(ResourceKind::Wood, 10) == 10 &&
                inventory.kind() == ResourceKind::Wood &&
                inventory.amount() == 10,
            "different collection did not replace a full load"))
    {
        return false;
    }

    inventory.clear();
    return require(
        inventory.empty() && !inventory.kind(),
        "worker inventory did not clear after delivery");
}

bool validateFullInventoryJobInterruption(
    const Gameplay::ResourceWorkCatalog& resourceWork)
{
    EntityRegistry entities;
    ComponentRegistry components;
    const EntityId worker = entities.add(EntityKind::Pawn);
    const EntityId castle = entities.add(EntityKind::Castle);
    Gameplay::ResourceAssignmentState assignments;
    Gameplay::WorkerAcquisitionQueue acquisitions;
    Navigation::NavigationSurfaceCache surfaces;
    Navigation::System navigation{surfaces};
    Navigation::System qualification{surfaces};
    Gameplay::WorkerOrderTransitions transitions{
        components, assignments, navigation, qualification, acquisitions};
    components.setPawn(worker, PawnComponent{PawnJob::Lumberjack});
    components.setWorker(worker, WorkerComponent{});
    WorkerInventoryComponent inventory;
    inventory.collect(ResourceKind::Wood, 30);
    components.setWorkerInventory(worker, inventory);
    OrderComponent orders;
    orders.replace(DeliverInventoryOrder{castle});
    components.setOrder(worker, orders);

    SelectionState selection;
    selection.selectedEntity = worker;
    Gameplay::IntentBuffer intents{
        Gameplay::AssignPawnJobIntent{worker, PawnJob::Butcher},
    };
    Gameplay::PawnJobSystem{}.apply(
        intents,
        entities,
        components,
        selection, transitions);

    const bool interruptedForButcher =
        components.getPawn(worker)->job == PawnJob::Butcher &&
        components.getOrder(worker)->empty() &&
        !Gameplay::PawnWorkPolicy::shouldDeliver(
            components.getPawn(worker)->job,
            *components.getWorkerInventory(worker),
            resourceWork) &&
        components.getWorkerInventory(worker)->kind() ==
            ResourceKind::Wood &&
        components.getWorkerInventory(worker)->amount() == 30;
    intents = {
        Gameplay::AssignPawnJobIntent{worker, PawnJob::Lumberjack},
    };
    Gameplay::PawnJobSystem{}.apply(
        intents,
        entities,
        components,
        selection, transitions);

    return require(
               interruptedForButcher,
               "Butcher did not interrupt delivery while preserving cargo") &&
           require(
               components.getPawn(worker)->job == PawnJob::Lumberjack,
               "second job interruption did not select Lumberjack") &&
           require(
               components.getOrder(worker)->empty() &&
                   Gameplay::PawnWorkPolicy::shouldDeliver(
                       components.getPawn(worker)->job,
                       *components.getWorkerInventory(worker),
                       resourceWork),
               "matching cargo job did not restore delivery eligibility") &&
           require(
               components.getWorkerInventory(worker)->kind() ==
                       ResourceKind::Wood &&
                   components.getWorkerInventory(worker)->amount() == 30,
               "job interruptions mutated cargo before collection");
}

bool validateRenderSceneWithoutAuthoredInstances(
    const Content::GameCatalog& catalog)
{
    AuthoredWorldDto authored;
    authored.render.pixelWidth = 8;
    authored.render.pixelHeight = 8;
    authored.render.tilesets.push_back(
        {1, "Fixture", "fixture.png", {8, 8}});

    AuthoredRenderLayerDto layer;
    layer.role = AuthoredRenderLayerRole::Tiles;
    layer.level = 0;
    layer.tilesetUid = 1;
    layer.tileSize = 8;
    layer.tiles.push_back(
        {{{0, 0}, {8, 8}}, {0.0f, 0.0f}});
    authored.render.layers.push_back(std::move(layer));

    Rendering::RenderScene scene;
    return require(
               Rendering::RenderSceneBuilder{}.build(
                   authored,
                   catalog,
                   scene),
               "typed render scene rejected a map without authored entities") &&
           require(
               scene.entities.empty(),
               "zero-instance render fixture created an authored entity") &&
           require(
               scene.tiles.size() == 1,
               "zero-instance render fixture lost its static tile");
}

bool validateLevelFlowEffects()
{
    constexpr EntityId actor{1};
    constexpr EntityId speaker{2};
    Gameplay::LevelFlowDefinition definition;
    definition.levelId = "fixture";
    definition.dialogueCompleted.push_back({
        "intro_complete",
        speaker,
        true,
        {
            {Gameplay::LevelEffectKind::GrantResource,
             ResourceKind::Gold, 25, {}},
            {Gameplay::LevelEffectKind::SetFlag,
             ResourceKind::Wood, 0, "intro_complete"},
            {Gameplay::LevelEffectKind::UnlockRegion,
             ResourceKind::Wood, 0, "north_gate"},
        },
    });

    Gameplay::LevelProgressState progress;
    Gameplay::ResourceStockpile stockpile;
    Gameplay::GameplayEventBuffer events{
        Gameplay::DialogueCompletedEvent{actor, speaker},
    };
    Gameplay::LevelFlowSystem{}.apply(
        definition,
        progress,
        stockpile,
        events);

    const auto* granted = events.size() == 2
                              ? std::get_if<Gameplay::ResourceGrantedEvent>(
                                    &events[1])
                              : nullptr;
    if (!require(
            stockpile.amount(ResourceKind::Gold) == 25,
            "dialogue completion did not grant configured resources") ||
        !require(
            progress.hasFlag("intro_complete") &&
                progress.unlockedRegions.count("north_gate") == 1,
            "dialogue completion did not apply level progress effects") ||
        !require(
            granted && granted->amount == 25 &&
                granted->sourceRuleId == "intro_complete",
            "resource grant did not emit a typed presentation fact"))
    {
        return false;
    }

    events = {Gameplay::DialogueCompletedEvent{actor, speaker}};
    Gameplay::LevelFlowSystem{}.apply(
        definition,
        progress,
        stockpile,
        events);
    return require(
               stockpile.amount(ResourceKind::Gold) == 25,
               "a once-only level rule granted its reward twice") &&
           require(
               events.size() == 1,
               "a once-only level rule emitted duplicate reward feedback");
}
}

namespace Validation
{
bool validateGameplayCore()
{
    Content::GameCatalog catalog;
    std::string catalogError;
    if (!Content::GameCatalogLoader{}.load(
            ".",
            catalog,
            catalogError))
    {
        std::cerr << "[validate-gameplay] FAILED: "
                  << catalogError << '\n';
        return false;
    }

    const bool budgetedPath = validateBudgetedPathSearch();
    const bool boundedFailure = validateBoundedUnreachableSearch();
    const bool resourceAssignments = validateResourceAssignmentState();
    const bool resourceCadence =
        validateResourceWorkCadence(catalog.resourceWork);
    const bool workerInventory = validateWorkerInventory();
    const bool fullInventoryJobInterruption =
        validateFullInventoryJobInterruption(catalog.resourceWork);
    const bool emptyAuthoredScene =
        validateRenderSceneWithoutAuthoredInstances(catalog);
    const bool levelFlow = validateLevelFlowEffects();
    if (!budgetedPath || !boundedFailure || !resourceAssignments ||
        !resourceCadence || !workerInventory ||
        !fullInventoryJobInterruption || !emptyAuthoredScene ||
        !levelFlow)
    {
        return false;
    }

    std::cout <<
        "[validate-gameplay] A*, resource work, typed render boundary, and "
        "level-flow checks passed.\n";
    return true;
}
} // namespace Validation
