#include "BuildingPlacementSystem.hpp"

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
    BuildingPlacementState& state) const
{
    for (const Intent& intent : intents)
    {
        if (std::holds_alternative<SelectEntityIntent>(intent))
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
            const BaseEntity* builder =
                world.entities().find(open->builder);
            if (!builder || !builder->pawn() ||
                builder->pawn()->job != PawnJob::Builder)
            {
                continue;
            }

            state.phase = BuildingPlacementPhase::ChoosingBuilding;
            state.builder = open->builder;
            state.archetype.reset();
            state.worldPosition = snapToPlacementGrid(
                builder->transform().position);
            state.level = builder->level().current;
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

            const BaseEntity* builder =
                world.entities().find(state.builder);
            if (!builder)
            {
                state.reset();
                continue;
            }
            state.phase = BuildingPlacementPhase::Positioning;
            state.archetype = choose->archetype;
            state.worldPosition = snapToPlacementGrid(
                builder->transform().position);
            state.level = builder->level().current;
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
                if (world.spawn(
                        buildingEntityKind(*state.archetype),
                        state.worldPosition,
                        state.level))
                {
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
