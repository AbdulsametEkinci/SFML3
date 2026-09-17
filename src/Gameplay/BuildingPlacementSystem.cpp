#include "BuildingPlacementSystem.hpp"
#include "WorkerOrderState.hpp"

#include <cmath>

namespace
{
sf::Vector2f snapToPlacementGrid(sf::Vector2f position)
{
    constexpr float gridSize =
        static_cast<float>(Gameplay::buildingPlacementGridSize);
    return {
        std::round(position.x / gridSize) * gridSize,
        std::round(position.y / gridSize) * gridSize,
    };
}
}

namespace Gameplay
{
void BuildingPlacementSystem::apply(
    const IntentBuffer& intents,
    World::GameWorld& world,
    BuildingPlacementState& state,
    const WorkerOrderTransitions& transitions) const
{
    for (const Intent& intent : intents)
    {
        if (std::holds_alternative<SelectEntityIntent>(intent) ||
            std::holds_alternative<SelectArmyUnitsIntent>(intent))
        {
            if (state.phase != BuildingPlacementPhase::Inactive)
            {
                state.reset();
            }
            continue;
        }

        if (const auto* assigned =
                std::get_if<AssignPawnJobIntent>(&intent))
        {
            if (assigned->job != PawnJob::Builder &&
                assigned->pawn == state.builder)
            {
                state.reset();
            }
            continue;
        }

        if (const auto* open =
                std::get_if<OpenBuildingCatalogIntent>(&intent))
        {
            if (!world.entities().contains(open->builder))
            {
                continue;
            }
            const PawnComponent* pawn =
                world.components().getPawn(open->builder);
            if (!pawn || pawn->job != PawnJob::Builder)
            {
                continue;
            }

            state.phase = BuildingPlacementPhase::ChoosingBuilding;
            state.builder = open->builder;
            state.archetype.reset();
            state.worldPosition = snapToPlacementGrid(
                world.components().getTransform(open->builder)->position);
            state.level = world.components().getLevel(open->builder)->current;
            state.placementValid = false;
            continue;
        }

        if (const auto* choose =
                std::get_if<ChooseBuildingIntent>(&intent))
        {
            if (state.phase != BuildingPlacementPhase::ChoosingBuilding ||
                choose->builder != state.builder)
            {
                continue;
            }

            if (!world.entities().contains(state.builder))
            {
                state.reset();
                continue;
            }
            state.phase = BuildingPlacementPhase::Positioning;
            state.archetype = choose->archetype;
            state.worldPosition = snapToPlacementGrid(
                world.components().getTransform(state.builder)->position);
            state.level = world.components().getLevel(state.builder)->current;
            state.placementValid = m_validator.isPlacementValid(
                world,
                buildingEntityKind(*state.archetype),
                state.worldPosition,
                state.level);
            continue;
        }

        if (const auto* move =
                std::get_if<MoveBuildingPlacementIntent>(&intent))
        {
            if (state.isPositioning())
            {
                state.worldPosition = snapToPlacementGrid(
                    move->worldPosition);
                state.placementValid = m_validator.isPlacementValid(
                    world,
                    buildingEntityKind(*state.archetype),
                    state.worldPosition,
                    state.level);
            }
            continue;
        }

        if (const auto* confirm =
                std::get_if<ConfirmBuildingPlacementIntent>(&intent))
        {
            if (!state.isPositioning())
            {
                continue;
            }
            state.worldPosition = snapToPlacementGrid(
                confirm->worldPosition);
            state.placementValid = m_validator.isPlacementValid(
                world,
                buildingEntityKind(*state.archetype),
                state.worldPosition,
                state.level);
            if (canBuild(world, state))
            {
                const FactionComponent* builderFaction =
                    world.components().getFaction(state.builder);
                const EntityId building = world.spawn(
                    buildingEntityKind(*state.archetype),
                    state.worldPosition,
                    state.level,
                    builderFaction
                        ? std::optional<FactionComponent>{*builderFaction}
                        : std::nullopt);
                if (building)
                {
                    if (BuildingComponent* component =
                            world.components().getBuilding(building))
                    {
                        component->beginConstruction();
                    }
                    if (world.components().getOrder(state.builder))
                    {
                        transitions.replace(state.builder,
                            ConstructBuildingOrder{building});
                    }
                    state.reset();
                }
            }
            continue;
        }

        if (std::holds_alternative<CancelBuildingPlacementIntent>(intent))
        {
            state.reset();
        }
    }

    if (state.isPositioning())
    {
        state.placementValid = m_validator.isPlacementValid(
            world,
            buildingEntityKind(*state.archetype),
            state.worldPosition,
            state.level);
    }
}

bool BuildingPlacementSystem::canBuild(
    const World::GameWorld&,
    const BuildingPlacementState& state) const
{
    // Resource and ownership policies remain deliberately deferred. Spatial
    // validity is now authoritative for this iteration.
    return state.isPositioning() && state.placementValid;
}
}
