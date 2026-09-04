#pragma once

#include "../Gameplay/GameSession.hpp"
#include "../UI/WorldUiInteraction.hpp"

#include <SFML/System/Vector2.hpp>

namespace Rendering
{
struct RenderScene;
}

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

    [[nodiscard]] bool cancelBuildingPlacement(
        Gameplay::GameSession& session);
    [[nodiscard]] bool isInteractiveAt(
        sf::Vector2f position,
        const Rendering::RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot,
        const Gameplay::GameSession& session) const;
    void reset();
    void cancel(Gameplay::GameSession& session);

private:
    static void enqueue(
        const UI::WorldUiAction& action,
        Gameplay::GameSession& session);

    UI::WorldUiInteraction m_interaction;
};
