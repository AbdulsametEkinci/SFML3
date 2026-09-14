#pragma once

#include "HorizontalThreeSlice.hpp"
#include "PlacementCursor.hpp"
#include "ProgressBar.hpp"
#include "SpriteWidget.hpp"
#include "Text.hpp"
#include "UiAssets.hpp"
#include "EntityUiChild.hpp"
#include "../Presentation/WorldSnapshot.hpp"
#include "../Rendering/RenderScene.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Font.hpp>

#include <vector>
#include <array>
#include <optional>

namespace UI
{
class WorldUiRenderer
{
public:
    [[nodiscard]] bool initialize();
    void setPlacementCursorProfiles(
        const std::vector<Rendering::EntityPlacementCursorProfile>& profiles);

    void draw(
        sf::RenderTarget& target,
        const Presentation::WorldSnapshot& snapshot) const;

    [[nodiscard]] const UiAssets& assets() const { return m_assets; }
    [[nodiscard]] const UiRenderers& renderers() const { return m_renderers; }
    [[nodiscard]] const sf::Font& font() const { return m_font; }

private:
    UiAssets m_assets;
    UiRenderers m_renderers;
    PlacementCursorRenderer m_placementCursorRenderer;
    sf::Font m_font;
    std::array<
        std::optional<SkinId>,
        static_cast<std::size_t>(EntityKind::Count)>
        m_placementCursorSkins;
};
}
