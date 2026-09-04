#include "WorldUiInteraction.hpp"

#include "UiControl.hpp"
#include "WorldUiControl.hpp"
#include "../Rendering/RenderScene.hpp"

#include <algorithm>
#include <vector>

namespace
{
using Presentation::RenderEntityState;

UI::UiControlState controlState(const RenderEntityState& entity)
{
    return {
        entity.id,
        entity.position,
        entity.selected,
        entity.showPawnTools,
        entity.showBuildingMenu,
        entity.animation.pawnJob,
    };
}
}

namespace UI
{
bool WorldUiInteraction::pointerPressed(
    sf::Vector2f worldPosition,
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot)
{
    m_captured = targetAt(worldPosition, scene, snapshot);
    return m_captured.has_value();
}

WorldUiReleaseResult WorldUiInteraction::pointerReleased(
    sf::Vector2f worldPosition,
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot)
{
    if (!m_captured)
    {
        return {};
    }

    const std::optional<WorldUiAction> released =
        targetAt(worldPosition, scene, snapshot);
    const std::optional<WorldUiAction> action =
        released && *released == *m_captured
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
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot) const
{
    return interactiveTargetAt(worldPosition, scene, snapshot).has_value();
}

std::optional<WorldUiAction> WorldUiInteraction::targetAt(
    sf::Vector2f worldPosition,
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot)
{
    if (const std::optional<WorldUiAction> target =
            interactiveTargetAt(worldPosition, scene, snapshot))
    {
        return target;
    }

    // Clicking empty space while something is selected deselects it.
    const bool hasSelection = std::any_of(
        snapshot.entities.begin(),
        snapshot.entities.end(),
        [](const RenderEntityState& entity) { return entity.selected; });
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
    const Rendering::RenderScene& scene,
    const Presentation::RenderSnapshot& snapshot)
{
    // Iterate the selected entity first so its interactive overlays (build
    // menu, tool palette) take priority over any other entity's selection
    // area. Non-selected entities only expose their selection area through the
    // controls' isEnabled gating.
    std::vector<const RenderEntityState*> ordered;
    ordered.reserve(snapshot.entities.size());
    for (const RenderEntityState& entity : snapshot.entities)
    {
        ordered.push_back(&entity);
    }
    std::stable_partition(
        ordered.begin(),
        ordered.end(),
        [](const RenderEntityState* entity) { return entity->selected; });

    for (const RenderEntityState* entity : ordered)
    {
        const Rendering::EntityVisual* visual =
            scene.findEntity(entity->id);
        if (!visual)
        {
            continue;
        }
        const UiControlState state = controlState(*entity);
        for (const auto& control : visual->uiControls)
        {
            if (control->contains(worldPosition, state))
            {
                if (const std::optional<WorldUiAction> action =
                        control->resolve(state))
                {
                    return action;
                }
            }
        }
    }
    return std::nullopt;
}
}
