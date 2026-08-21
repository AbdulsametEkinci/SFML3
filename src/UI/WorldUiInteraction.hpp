#pragma once

#include "../Entity/PawnComponent.hpp"
#include "../Entity/BuildingArchetype.hpp"
#include "../Presentation/WorldSnapshot.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>

namespace UI
{
enum class WorldUiActionKind
{
    SelectEntity,
    AssignPawnJob,
    ChooseBuilding,
};

struct WorldUiAction
{
    WorldUiActionKind kind = WorldUiActionKind::SelectEntity;
    EntityId entity;
    PawnJob pawnJob = PawnJob::Unassigned;
    BuildingArchetype buildingArchetype = BuildingArchetype::House;
};

struct WorldUiReleaseResult
{
    bool consumed = false;
    std::optional<WorldUiAction> action;
};

class WorldUiInteraction
{
public:
    [[nodiscard]] bool pointerPressed(
        sf::Vector2f worldPosition,
        const Presentation::WorldUiViewModel& viewModel);
    [[nodiscard]] WorldUiReleaseResult pointerReleased(
        sf::Vector2f worldPosition,
        const Presentation::WorldUiViewModel& viewModel);
    [[nodiscard]] bool isInteractiveAt(
        sf::Vector2f worldPosition,
        const Presentation::WorldUiViewModel& viewModel) const;
    void cancel();

private:
    [[nodiscard]] static std::optional<WorldUiAction> interactiveTargetAt(
        sf::Vector2f worldPosition,
        const Presentation::WorldUiViewModel& viewModel);
    [[nodiscard]] static std::optional<WorldUiAction> targetAt(
        sf::Vector2f worldPosition,
        const Presentation::WorldUiViewModel& viewModel);

    std::optional<WorldUiAction> m_captured;
};
}
