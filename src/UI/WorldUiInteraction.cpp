#include "WorldUiInteraction.hpp"

#include "EntityUiProfile.hpp"

#include <algorithm>

namespace
{
sf::FloatRect translatedRect(
    const sf::FloatRect& local,
    sf::Vector2f entityPosition)
{
    return {local.position + entityPosition, local.size};
}

bool sameAction(
    const UI::WorldUiAction& lhs,
    const UI::WorldUiAction& rhs)
{
    return lhs.kind == rhs.kind &&
           lhs.entity == rhs.entity &&
           lhs.pawnJob == rhs.pawnJob &&
           lhs.buildingArchetype == rhs.buildingArchetype;
}
}

namespace UI
{
bool WorldUiInteraction::pointerPressed(
    sf::Vector2f worldPosition,
    const Presentation::WorldUiViewModel& viewModel)
{
    m_captured = targetAt(worldPosition, viewModel);
    return m_captured.has_value();
}

WorldUiReleaseResult WorldUiInteraction::pointerReleased(
    sf::Vector2f worldPosition,
    const Presentation::WorldUiViewModel& viewModel)
{
    if (!m_captured)
    {
        return {};
    }

    const std::optional<WorldUiAction> released =
        targetAt(worldPosition, viewModel);
    const std::optional<WorldUiAction> action =
        released && sameAction(*m_captured, *released)
            ? released
            : std::nullopt;
    m_captured.reset();
    return {true, action};
}

void WorldUiInteraction::cancel()
{
    m_captured.reset();
}

bool WorldUiInteraction::isInteractiveAt(
    sf::Vector2f worldPosition,
    const Presentation::WorldUiViewModel& viewModel) const
{
    return interactiveTargetAt(worldPosition, viewModel).has_value();
}

std::optional<WorldUiAction> WorldUiInteraction::targetAt(
    sf::Vector2f worldPosition,
    const Presentation::WorldUiViewModel& viewModel)
{
    if (const std::optional<WorldUiAction> target =
            interactiveTargetAt(worldPosition, viewModel))
    {
        return target;
    }

    const bool hasSelection = std::any_of(
        viewModel.entities.begin(),
        viewModel.entities.end(),
        [](const Presentation::WorldUiEntityState& entity)
        {
            return entity.selected;
        });
    if (hasSelection)
    {
        return WorldUiAction{
            WorldUiActionKind::SelectEntity,
            {},
            PawnJob::Unassigned,
            BuildingArchetype::House,
        };
    }
    return std::nullopt;
}

std::optional<WorldUiAction> WorldUiInteraction::interactiveTargetAt(
    sf::Vector2f worldPosition,
    const Presentation::WorldUiViewModel& viewModel)
{
    const auto selected = std::find_if(
        viewModel.entities.begin(),
        viewModel.entities.end(),
        [](const Presentation::WorldUiEntityState& entity)
        {
            return entity.selected;
        });
    if (selected != viewModel.entities.end() &&
        selected->showBuildingMenu)
    {
        const EntityUiProfile& profile = entityUiProfile(selected->kind);
        if (profile.pawnBuildingMenu)
        {
            for (const PawnBuildingChoiceProfile& choice :
                 profile.pawnBuildingMenu->choices)
            {
                if (translatedRect(
                        choice.clickableBoundsFromEntityPivot,
                        selected->position)
                        .contains(worldPosition))
                {
                    return WorldUiAction{
                        WorldUiActionKind::ChooseBuilding,
                        selected->id,
                        PawnJob::Unassigned,
                        choice.archetype,
                    };
                }
            }
        }
    }

    if (selected != viewModel.entities.end() &&
        selected->showPawnTools)
    {
        const EntityUiProfile& profile = entityUiProfile(selected->kind);
        if (profile.pawnToolPalette)
        {
            for (const PawnToolSlotProfile& slot :
                 profile.pawnToolPalette->slots)
            {
                if (translatedRect(
                        slot.clickableBoundsFromEntityPivot,
                        selected->position)
                        .contains(worldPosition))
                {
                    return WorldUiAction{
                        WorldUiActionKind::AssignPawnJob,
                        selected->id,
                        slot.job,
                        BuildingArchetype::House,
                    };
                }
            }
        }
    }

    for (auto entity = viewModel.entities.rbegin();
         entity != viewModel.entities.rend();
         ++entity)
    {
        const EntityUiProfile& profile = entityUiProfile(entity->kind);
        if (!profile.pawnToolPalette || !entity->pawnJob)
        {
            continue;
        }
        if (translatedRect(
                profile.pawnToolPalette->selectionBoundsFromEntityPivot,
                entity->position)
                .contains(worldPosition))
        {
            return WorldUiAction{
                WorldUiActionKind::SelectEntity,
                entity->id,
                PawnJob::Unassigned,
                BuildingArchetype::House,
            };
        }
    }

    return std::nullopt;
}
}
