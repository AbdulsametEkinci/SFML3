#include "WorldSnapshotBuilder.hpp"

#include <algorithm>
#include <utility>

namespace Presentation
{
WorldSnapshot WorldSnapshotBuilder::build(
    const World::GameWorld& world,
    EntityId cameraTarget,
    EntityId selectedEntity,
    bool pawnToolPaletteOpen,
    const Gameplay::BuildingPlacementState& buildingPlacement) const
{
    WorldSnapshot result;
    const EntityRegistry& registry = world.entities();
    const std::size_t entityCount = registry.records().size();
    result.render.entities.reserve(entityCount);
    result.worldUi.entities.reserve(entityCount);
    result.debug.entities.reserve(entityCount);

    for (const EntityRegistry::Record& record : registry.records())
    {
        if (!record.entity)
        {
            continue;
        }
        const BaseEntity& entity = *record.entity;
        const std::optional<BuildingComponent>& building =
            entity.building();

        float opacity = 1.0f;
        if (building && !building->isConstructed())
        {
            opacity = building->previewOpacity();
        }
        result.render.entities.push_back(
            {
                record.id,
                entity.identity().kind,
                entity.transform().position,
                entity.level().current,
                entity.rampTraversal().activeRampId,
                {
                    entity.animation().motionState(),
                    entity.animation().stateElapsed(),
                    entity.facing().horizontal(),
                    entity.facing().direction(),
                    entity.action().state(),
                    entity.action().elapsed(),
                    entity.action().facing(),
                    entity.action().direction(),
                    entity.pawn()
                        ? std::optional<PawnJob>{entity.pawn()->job}
                        : std::nullopt,
                },
                opacity,
            });

        WorldUiEntityState uiState;
        uiState.id = record.id;
        uiState.kind = entity.identity().kind;
        uiState.position = entity.transform().position;
        if (entity.health())
        {
            uiState.normalizedHealth = entity.health()->normalized();
        }
        if (building)
        {
            uiState.building = WorldUiBuildingState{
                building->isConstructed(),
                building->footprint(),
                building->placementCursorHeight(),
            };
        }
        if (entity.pawn())
        {
            uiState.pawnJob = entity.pawn()->job;
        }
        uiState.selected = record.id == selectedEntity;
        uiState.showPawnTools =
            uiState.selected && pawnToolPaletteOpen;
        uiState.showBuildingMenu =
            uiState.selected &&
            buildingPlacement.phase ==
                Gameplay::BuildingPlacementPhase::ChoosingBuilding &&
            buildingPlacement.builder == record.id;
        result.worldUi.entities.push_back(std::move(uiState));

        DebugEntityState debugState;
        debugState.id = record.id;
        debugState.position = entity.transform().position;
        debugState.collision = entity.collision();
        debugState.interaction = entity.interaction();
        debugState.activeRampId =
            entity.rampTraversal().activeRampId;
        if (entity.action().state() == ActionState::Attacking &&
            entity.attack())
        {
            debugState.attack = DebugAttackState{
                entity.attack()->profile,
                attackDirectionVector(
                    entity.attack()->profile,
                    entity.action()),
            };
        }
        result.debug.entities.push_back(std::move(debugState));
    }

    if (buildingPlacement.isPositioning())
    {
        const EntityKind previewKind =
            buildingEntityKind(*buildingPlacement.archetype);
        RenderEntityState preview;
        preview.kind = previewKind;
        preview.position = buildingPlacement.worldPosition;
        preview.level = buildingPlacement.level;
        preview.opacity = 0.3f;
        result.render.entities.push_back(std::move(preview));
        result.worldUi.buildingPlacement =
            BuildingPlacementPreviewState{
                previewKind,
                buildingPlacement.worldPosition,
                buildingPlacement.placementValid,
            };
    }

    const BaseEntity* target = registry.find(cameraTarget);
    result.camera.position = target
                                 ? target->transform().position
                                 : sf::Vector2f{
                                       static_cast<float>(
                                           world.map().width *
                                           world.map().gridSize) *
                                           0.5f,
                                       static_cast<float>(
                                           world.map().height *
                                           world.map().gridSize) *
                                           0.5f,
                                   };
    return result;
}
}
