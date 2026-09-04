#pragma once

#include "WorldUiAction.hpp"
#include "../Presentation/WorldSnapshot.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>

namespace Rendering
{
struct RenderScene;
}

namespace UI
{
class WorldUiInteraction
{
public:
    [[nodiscard]] bool pointerPressed(
        sf::Vector2f worldPosition,
        const Rendering::RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot);
    [[nodiscard]] WorldUiReleaseResult pointerReleased(
        sf::Vector2f worldPosition,
        const Rendering::RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot);
    [[nodiscard]] bool isInteractiveAt(
        sf::Vector2f worldPosition,
        const Rendering::RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot) const;
    void cancel();

private:
    [[nodiscard]] static std::optional<WorldUiAction> interactiveTargetAt(
        sf::Vector2f worldPosition,
        const Rendering::RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot);
    [[nodiscard]] static std::optional<WorldUiAction> targetAt(
        sf::Vector2f worldPosition,
        const Rendering::RenderScene& scene,
        const Presentation::RenderSnapshot& snapshot);

    std::optional<WorldUiAction> m_captured;
};
}
