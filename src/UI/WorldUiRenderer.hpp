#pragma once

#include "HorizontalThreeSlice.hpp"
#include "PlacementCursor.hpp"
#include "ProgressBar.hpp"
#include "SpriteWidget.hpp"
#include "Text.hpp"
#include "UiAssets.hpp"
#include "../Presentation/WorldSnapshot.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Font.hpp>

#include <vector>

namespace UI
{
class WorldUiRenderer
{
public:
    [[nodiscard]] bool initialize();

    void draw(
        sf::RenderTarget& target,
        const Presentation::WorldUiViewModel& viewModel) const;

private:
    UiAssets m_assets;
    HorizontalThreeSliceRenderer m_threeSliceRenderer;
    ProgressBarRenderer m_progressBarRenderer;
    PlacementCursorRenderer m_placementCursorRenderer;
    SpriteWidgetRenderer m_spriteRenderer;
    TextRenderer m_textRenderer;
    sf::Font m_font;
};
}
