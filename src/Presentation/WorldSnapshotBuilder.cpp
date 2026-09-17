#include "WorldSnapshotBuilder.hpp"

#include "../Entity/AttackComponent.hpp"
#include "../Entity/BuildingComponent.hpp"
#include "../Entity/GarrisonComponent.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/ResourceSourceComponent.hpp"
#include "../Entity/WorkerComponent.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <algorithm>
#include <utility>

namespace Presentation
{
WorldSnapshot WorldSnapshotBuilder::build(
    const World::GameWorld& world,
    const WorldSnapshotRequest& request) const
{
    WorldSnapshot result;
    const EntityRegistry& registry = world.entities();
    const ComponentRegistry& components = world.components();
    result.render.entities.reserve(registry.size());
    result.debug.entities.reserve(registry.size());

    components.each<
        TransformComponent,
        LevelComponent,
        RampTraversalComponent,
        Animation::Playback,
        FacingComponent,
        ActionComponent,
        CollisionComponent>(
        [&](
            EntityId id,
            const TransformComponent& transform,
            const LevelComponent& level,
            const RampTraversalComponent& ramp,
            const Animation::Playback& animation,
            const FacingComponent& facing,
            const ActionComponent& action,
            const CollisionComponent& collision)
        {
        const BuildingComponent* building =
            components.getBuilding(id);
        const FactionComponent* faction =
            components.getFaction(id);

        const std::optional<float> constructionProgress =
            building && !building->isConstructed()
                ? std::optional<float>{building->constructionProgress()}
                : std::nullopt;

        const ResourceSourceComponent* resourceSource =
            components.getResourceSource(id);
        std::optional<float> normalizedHealth;
        if (components.getHealth(id) &&
            (!resourceSource || resourceSource->available()))
        {
            normalizedHealth =
                components.getHealth(id)->normalized();
        }
        const bool isUnconstructedBuilding =
            building && !building->isConstructed();
        const bool selected =
            id == request.selectedEntity ||
            std::find(
                request.selectedEntities.begin(),
                request.selectedEntities.end(),
                id) != request.selectedEntities.end();
        const bool showPawnTools =
            selected && request.pawnToolPaletteOpen;
        const bool showBuildingMenu =
            selected && request.buildingMenuOwner == id;

        result.render.entities.push_back(
            {
                id,
                registry.kind(id),
                transform.position,
                level.current,
                ramp.activeRampId,
                {
                    animation.motionState(),
                    animation.stateElapsed(),
                    facing.horizontal(),
                    facing.direction(),
                    action.state(),
                    action.elapsed(),
                    action.facing(),
                    action.direction(),
                    components.getPawn(id)
                        ? std::optional<PawnJob>{
                              components.getPawn(id)->job}
                        : std::nullopt,
                    components.getOrder(id) &&
                            components.getOrder(id)
                                ->get<DeliverInventoryOrder>() &&
                            components.getWorkerInventory(id)
                        ? components.getWorkerInventory(id)->kind()
                        : std::nullopt,
                    components.getWorker(id)
                        ? std::optional<WorkerSubPhase>{
                              components.getWorker(id)->cycle.phase()}
                        : std::nullopt,
                    components.getWorker(id)
                        ? components.getWorker(id)->cycle.elapsed()
                        : 0.0f,
                    action.attackVariant(),
                },
                components.getResourceSource(id)
                    ? std::optional<ResourceSourceState>{
                          components.getResourceSource(id)->state()}
                    : std::nullopt,
                1.0f,
                constructionProgress,
                building ? building->previewOpacity() : 0.3f,
                sf::Color::White,
                Presentation::VisualTransform{},
                components.getGarrisoned(id)
                    ? std::optional<EntityId>{
                          components.getGarrisoned(id)->host}
                    : std::nullopt,
                normalizedHealth,
                isUnconstructedBuilding,
                showPawnTools,
                showBuildingMenu,
                selected,
                faction
                    ? std::optional<PlayerColor>{
                          faction->color}
                    : std::nullopt,
            });

        if (isArmyUnitKind(registry.kind(id)) &&
            faction && faction->color == PlayerColor::Blue &&
            components.getCombatAi(id) &&
            !components.getGarrisoned(id) &&
            components.getHealth(id) &&
            !components.getHealth(id)->depleted())
        {
            result.armyRoster.push_back(
                {id, registry.kind(id), selected});
        }

        DebugEntityState debugState;
        debugState.id = id;
        debugState.position = transform.position;
        debugState.horizontalFacing = facing.horizontal();
        debugState.collision = collision;
        debugState.interaction = components.getInteraction(id)
                                     ? std::optional<InteractionArea>{
                                           *components.getInteraction(id)}
                                     : std::nullopt;
        debugState.interactRange = components.getInteractRange(id)
                                       ? std::optional<EllipseCollider>{
                                             components.getInteractRange(id)
                                                 ->area}
                                       : std::nullopt;
        debugState.attackRange = components.getAttackRange(id)
                                     ? std::optional<InteractionArea>{
                                           *components.getAttackRange(id)}
                                     : std::nullopt;
        debugState.activeRampId = ramp.activeRampId;
        if (action.state() == ActionState::Attacking &&
            components.getAttack(id))
        {
            debugState.attack = DebugAttackState{
                components.getAttack(id)->profile,
                attackDirectionVector(
                    components.getAttack(id)->profile,
                    action),
            };
        }
        result.debug.entities.push_back(std::move(debugState));
        });

    if (request.buildingPlacement)
    {
        const BuildingPlacementSnapshotInput& placement =
            *request.buildingPlacement;
        RenderEntityState preview;
        preview.kind = placement.kind;
        preview.position = placement.position;
        preview.level = placement.level;
        preview.opacity = 0.3f;
        preview.factionColor = placement.factionColor;
        result.render.entities.push_back(std::move(preview));
        result.buildingPlacement =
            BuildingPlacementPreviewState{
                placement.kind,
                placement.position,
                placement.placementBoundsFromPivot,
                placement.gridSize,
                placement.canBuild,
            };
    }

    const TransformComponent* target =
        components.getTransform(request.cameraTarget);
    result.camera.position = target
                                 ? target->position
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
