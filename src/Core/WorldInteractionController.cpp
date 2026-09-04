#include "WorldInteractionController.hpp"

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
    return m_interaction.pointerPressed(position, scene, snapshot);
}

bool WorldInteractionController::pointerReleased(
    sf::Vector2f position,
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    Gameplay::GameSession& session)
{
    const UI::WorldUiReleaseResult result =
        m_interaction.pointerReleased(position, scene, snapshot);
    if (!result.action)
    {
        return result.consumed;
    }

    enqueue(*result.action, session);
    return true;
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

bool WorldInteractionController::isInteractiveAt(
    sf::Vector2f position,
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot,
    const Gameplay::GameSession& session) const
{
    return session.buildingPlacement().isPositioning() ||
           m_interaction.isInteractiveAt(position, scene, snapshot);
}

void WorldInteractionController::reset()
{
    m_interaction.cancel();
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
