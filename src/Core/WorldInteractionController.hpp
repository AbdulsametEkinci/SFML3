#pragma once

#include "../Gameplay/GameSession.hpp"
#include "../UI/WorldUiInteraction.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>
#include <vector>

namespace Rendering
{
struct RenderScene;
}

enum class WorldCommandCursorMode
{
    None,
    Attack,
    Defence,
    MoveAllowed,
    MoveBlocked,
};

// Bridges presentation-owned world UI hit testing to typed gameplay intents.
// It owns no gameplay state; GameSession remains the authoritative receiver.
class WorldInteractionController
{
public:
    [[nodiscard]] bool pointerPressed(
        sf::Vector2f position,
        const Rendering::RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot,
        Gameplay::GameSession& session);
    [[nodiscard]] bool pointerReleased(
        sf::Vector2f position,
        const Rendering::RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot,
        Gameplay::GameSession& session);
    void pointerMoved(
        sf::Vector2f position,
        Gameplay::GameSession& session);

    [[nodiscard]] WorldCommandCursorMode commandCursorAt(
        sf::Vector2f position,
        const Gameplay::GameSession& session) const;

    [[nodiscard]] bool cancelBuildingPlacement(
        Gameplay::GameSession& session);
    [[nodiscard]] bool clearArmySelection(
        Gameplay::GameSession& session);
    [[nodiscard]] bool isInteractiveAt(
        sf::Vector2f position,
        const Rendering::RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot,
        const Gameplay::GameSession& session) const;
    void reset();
    void cancel(Gameplay::GameSession& session);

private:
    struct CommandTarget
    {
        UnitOrderKind order = UnitOrderKind::AttackTarget;
        EntityId target;
    };

    struct GroundTarget
    {
        sf::Vector2f position;
        int level = 0;
    };

    [[nodiscard]] std::optional<CommandTarget> commandTargetAt(
        sf::Vector2f position,
        const Gameplay::GameSession& session) const;
    [[nodiscard]] std::optional<GroundTarget> groundTargetAt(
        sf::Vector2f position,
        const Gameplay::GameSession& session) const;
    [[nodiscard]] static std::vector<EntityId> selectedArmy(
        const Gameplay::GameSession& session);
    static void enqueue(
        const UI::WorldUiAction& action,
        Gameplay::GameSession& session);

    UI::WorldUiInteraction m_interaction;
    std::optional<CommandTarget> m_capturedCommandTarget;
    std::optional<GroundTarget> m_capturedGroundTarget;
};
