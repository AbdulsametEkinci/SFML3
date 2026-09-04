#pragma once

#include "HorizontalThreeSlice.hpp"
#include "PlacementCursor.hpp"
#include "ProgressBar.hpp"
#include "SpriteWidget.hpp"
#include "Text.hpp"
#include "UiAssets.hpp"
#include "EntityUiChild.hpp"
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

    [[nodiscard]] const UiAssets& assets() const { return m_assets; }
    [[nodiscard]] const UiRenderers& renderers() const { return m_renderers; }
    [[nodiscard]] const sf::Font& font() const { return m_font; }

private:
    UiAssets m_assets;
    UiRenderers m_renderers;
    PlacementCursorRenderer m_placementCursorRenderer;
    sf::Font m_font;
};
}
