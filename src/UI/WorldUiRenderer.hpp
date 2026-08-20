#pragma once

#include "HorizontalThreeSlice.hpp"
#include "PlacementCursor.hpp"
#include "ProgressBar.hpp"
#include "UiAssets.hpp"
#include "../Entity/EntityRegistry.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

#include <vector>

namespace UI
{
class WorldUiRenderer
{
public:
    [[nodiscard]] bool initialize();

    void draw(
        sf::RenderTarget& target,
        const EntityRegistry& entities) const;

private:
    UiAssets m_assets;
    HorizontalThreeSliceRenderer m_threeSliceRenderer;
    ProgressBarRenderer m_progressBarRenderer;
    PlacementCursorRenderer m_placementCursorRenderer;
};
}
