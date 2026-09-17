#include "WorldInteractionController.hpp"

#include "../Gameplay/InteractionAreaQueries.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
bool pointInsideEllipse(
    sf::Vector2f point,
    const EllipseCollider& ellipse,
    sf::Vector2f position)
{
    const sf::Vector2f radii = ellipse.size * 0.5f;
    if (radii.x <= 0.0f || radii.y <= 0.0f)
    {
        return false;
    }
    const sf::Vector2f delta = point - ellipse.centerAt(position);
    const float x = delta.x / radii.x;
    const float y = delta.y / radii.y;
    return x * x + y * y <= 1.0f;
}

bool pointInsideEntity(
    sf::Vector2f point,
    EntityId entity,
    UnitOrderKind order,
    const EntityRegistry& entities,
    const ComponentRegistry& components)
{
    const TransformComponent* transform = components.getTransform(entity);
    if (!transform)
    {
        return false;
    }
    const HorizontalFacing facing = components.getFacing(entity)
        ? components.getFacing(entity)->horizontal()
        : HorizontalFacing::Right;
    const DamageAreaComponent* damageArea =
        order == UnitOrderKind::AttackTarget &&
                isBuildingKind(entities.kind(entity))
            ? components.getDamageArea(entity)
            : nullptr;
    const InteractionArea* semanticArea = damageArea
        ? &damageArea->area
        : components.getInteraction(entity);
    if (semanticArea)
    {
        for (const RectangleCollider& cell : semanticArea->cells)
        {
            if (InteractionAreaQueries::cellBoundsAt(
                    *semanticArea,
                    cell,
                    transform->position,
                    facing).contains(point))
            {
                return true;
            }
        }
    }
    const CollisionComponent* collision = components.getCollision(entity);
    if (!collision)
    {
        return false;
    }
    if (collision->ellipse && pointInsideEllipse(
            point,
            *collision->ellipse,
            transform->position))
    {
        return true;
    }
    if (collision->tileMask)
    {
        for (const RectangleCollider& cell : collision->tileMask->cells)
        {
            if (cell.boundsAt(transform->position).contains(point))
            {
                return true;
            }
        }
    }
    return false;
}
}

bool WorldInteractionController::pointerPressed(
    sf::Vector2f position,
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    Gameplay::GameSession& session)
{
    if (session.buildingPlacement().isPositioning())
    {
        session.enqueue(
            Gameplay::ConfirmBuildingPlacementIntent{position});
        return true;
    }
    m_capturedGroundTarget.reset();
    m_capturedCommandTarget = commandTargetAt(position, session);
    if (m_capturedCommandTarget)
    {
        m_interaction.cancel();
        return true;
    }
    // Real entity/UI controls retain selection priority. WorldUiInteraction
    // also synthesizes an empty-space deselect target, so that fallback must
    // run only after a selected army gets a chance to issue a ground order.
    if (m_interaction.isInteractiveAt(position, scene, snapshot))
    {
        return m_interaction.pointerPressed(position, scene, snapshot);
    }
    m_capturedGroundTarget = groundTargetAt(position, session);
    if (m_capturedGroundTarget)
    {
        m_interaction.cancel();
        return true;
    }
    return m_interaction.pointerPressed(position, scene, snapshot);
}

bool WorldInteractionController::pointerReleased(
    sf::Vector2f position,
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    Gameplay::GameSession& session)
{
    if (m_capturedCommandTarget)
    {
        const CommandTarget captured = *m_capturedCommandTarget;
        const std::optional<CommandTarget> released =
            commandTargetAt(position, session);
        if (released && released->order == captured.order &&
            released->target == captured.target)
        {
            const std::vector<EntityId> actors = selectedArmy(session);
            if (!actors.empty())
            {
                session.enqueue(Gameplay::IssueUnitOrderIntent{
                    actors,
                    captured.order,
                    captured.target,
                    std::nullopt,
                    captured.order == UnitOrderKind::AttackTarget
                        ? UnitOrderTargetPolicy::FocusThenAutonomous
                        : UnitOrderTargetPolicy::Explicit,
                });
            }
        }
        m_capturedCommandTarget.reset();
        return true;
    }
    if (m_capturedGroundTarget)
    {
        const std::optional<GroundTarget> released =
            groundTargetAt(position, session);
        if (released)
        {
            const std::vector<EntityId> actors = selectedArmy(session);
            if (!actors.empty())
            {
                session.enqueue(Gameplay::IssueUnitMoveOrderIntent{
                    actors,
                    released->position,
                    released->level,
                });
            }
        }
        m_capturedGroundTarget.reset();
        return true;
    }
    const UI::WorldUiReleaseResult result =
        m_interaction.pointerReleased(position, scene, snapshot);
    if (!result.action)
    {
        return result.consumed;
    }

    enqueue(*result.action, session);
    return true;
}

WorldCommandCursorMode WorldInteractionController::commandCursorAt(
    sf::Vector2f position,
    const Gameplay::GameSession& session) const
{
    if (session.buildingPlacement().isPositioning())
    {
        return WorldCommandCursorMode::None;
    }
    const std::vector<EntityId> actors = selectedArmy(session);
    if (actors.empty())
    {
        return WorldCommandCursorMode::None;
    }
    const std::optional<CommandTarget> target =
        commandTargetAt(position, session);
    if (target)
    {
        return target->order == UnitOrderKind::AttackTarget
            ? WorldCommandCursorMode::Attack
            : WorldCommandCursorMode::Defence;
    }
    return groundTargetAt(position, session)
        ? WorldCommandCursorMode::MoveAllowed
        : WorldCommandCursorMode::MoveBlocked;
}

void WorldInteractionController::pointerMoved(
    sf::Vector2f position,
    Gameplay::GameSession& session)
{
    session.enqueue(
        Gameplay::MoveBuildingPlacementIntent{position});
}

bool WorldInteractionController::cancelBuildingPlacement(
    Gameplay::GameSession& session)
{
    if (session.buildingPlacement().phase ==
        Gameplay::BuildingPlacementPhase::Inactive)
    {
        return false;
    }
    session.enqueue(Gameplay::CancelBuildingPlacementIntent{});
    return true;
}

bool WorldInteractionController::clearArmySelection(
    Gameplay::GameSession& session)
{
    if (selectedArmy(session).empty())
    {
        return false;
    }
    reset();
    session.enqueue(Gameplay::SelectEntityIntent{});
    return true;
}

bool WorldInteractionController::isInteractiveAt(
    sf::Vector2f position,
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    const Gameplay::GameSession& session) const
{
    return session.buildingPlacement().isPositioning() ||
           commandTargetAt(position, session).has_value() ||
           m_interaction.isInteractiveAt(position, scene, snapshot);
}

void WorldInteractionController::reset()
{
    m_interaction.cancel();
    m_capturedCommandTarget.reset();
    m_capturedGroundTarget.reset();
}

std::vector<EntityId> WorldInteractionController::selectedArmy(
    const Gameplay::GameSession& session)
{
    std::vector<EntityId> result;
    const EntityRegistry& entities = session.world().entities();
    const ComponentRegistry& components = session.world().components();
    for (EntityId entity : session.selection().selectedEntities)
    {
        const HealthComponent* health = components.getHealth(entity);
        const FactionComponent* faction = components.getFaction(entity);
        if (entities.contains(entity) &&
            isArmyUnitKind(entities.kind(entity)) &&
            components.getCombatAi(entity) &&
            faction && faction->color == PlayerColor::Blue &&
            health && !health->depleted() &&
            !components.getGarrisoned(entity))
        {
            result.push_back(entity);
        }
    }
    return result;
}

std::optional<WorldInteractionController::CommandTarget>
WorldInteractionController::commandTargetAt(
    sf::Vector2f position,
    const Gameplay::GameSession& session) const
{
    const std::vector<EntityId> actors = selectedArmy(session);
    if (actors.empty())
    {
        return std::nullopt;
    }
    const EntityRegistry& entities = session.world().entities();
    const ComponentRegistry& components = session.world().components();
    const FactionComponent* actorFaction =
        components.getFaction(actors.front());
    if (!actorFaction)
    {
        return std::nullopt;
    }

    std::optional<CommandTarget> best;
    int bestLevel = std::numeric_limits<int>::min();
    float bestSortY = -std::numeric_limits<float>::max();
    for (EntityId candidate : entities.ids())
    {
        const FactionComponent* faction = components.getFaction(candidate);
        const HealthComponent* health = components.getHealth(candidate);
        const TransformComponent* transform = components.getTransform(candidate);
        const LevelComponent* level = components.getLevel(candidate);
        if (!faction || !health || health->depleted() || !transform || !level)
        {
            continue;
        }
        const bool hostile = faction->color != actorFaction->color;
        const EntityKind candidateKind = entities.kind(candidate);
        const bool guardAnchor =
            candidateKind == EntityKind::Hero ||
            isBuildingKind(candidateKind);
        const bool hasDifferentSelectedActor = std::any_of(
            actors.begin(),
            actors.end(),
            [candidate](EntityId actor)
            {
                return actor != candidate;
            });
        if (!hostile && (!guardAnchor || !hasDifferentSelectedActor))
        {
            continue;
        }
        const UnitOrderKind order = hostile
            ? UnitOrderKind::AttackTarget
            : UnitOrderKind::GuardTarget;
        if (!pointInsideEntity(
                position,
                candidate,
                order,
                entities,
                components))
        {
            continue;
        }
        if (!best || level->current > bestLevel ||
            (level->current == bestLevel &&
             (transform->position.y > bestSortY ||
              (transform->position.y == bestSortY &&
               candidate.value < best->target.value))))
        {
            best = CommandTarget{order, candidate};
            bestLevel = level->current;
            bestSortY = transform->position.y;
        }
    }
    return best;
}

std::optional<WorldInteractionController::GroundTarget>
WorldInteractionController::groundTargetAt(
    sf::Vector2f position,
    const Gameplay::GameSession& session) const
{
    if (selectedArmy(session).empty())
    {
        return std::nullopt;
    }

    const Navigation::Grid& navigation =
        session.world().navigationGrid();
    std::optional<GroundTarget> best;
    for (const TerrainCollisionGrid& terrain :
         session.world().terrainCollision().levels())
    {
        const Navigation::LevelGrid* level =
            navigation.findLevel(terrain.level);
        if (!level)
        {
            continue;
        }
        const GridCell cell = level->worldToCell(position);
        if (!level->inside(cell) || !level->isTerrainWalkable(cell) ||
            (best && best->level >= level->level))
        {
            continue;
        }
        best = GroundTarget{position, level->level};
    }
    return best;
}

void WorldInteractionController::cancel(
    Gameplay::GameSession& session)
{
    reset();
    session.cancelBuildingPlacement();
}

void WorldInteractionController::enqueue(
    const UI::WorldUiAction& action,
    Gameplay::GameSession& session)
{
    if (action.kind == UI::WorldUiActionKind::SelectEntity)
    {
        session.enqueue(
            Gameplay::SelectEntityIntent{action.entity});
        return;
    }

    if (action.kind == UI::WorldUiActionKind::AssignPawnJob)
    {
        session.enqueue(
            Gameplay::AssignPawnJobIntent{
                action.entity,
                action.pawnJob,
            });
        if (action.pawnJob == PawnJob::Builder)
        {
            session.enqueue(
                Gameplay::OpenBuildingCatalogIntent{
                    action.entity,
                });
        }
        return;
    }

    if (action.kind == UI::WorldUiActionKind::ChooseBuilding)
    {
        session.enqueue(
            Gameplay::ChooseBuildingIntent{
                action.entity,
                action.buildingArchetype,
            });
    }
}
