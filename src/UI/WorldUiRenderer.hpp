#pragma once

#include "HorizontalThreeSlice.hpp"
#include "PlacementCursor.hpp"
#include "ProgressBar.hpp"
#include "UiSkinRegistry.hpp"
#include "UiTextureCache.hpp"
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
    UiSkinRegistry m_skins;
    UiTextureCache m_textures;
    HorizontalThreeSliceRenderer m_threeSliceRenderer;
    ProgressBarRenderer m_progressBarRenderer;
    PlacementCursorRenderer m_placementCursorRenderer;
};
}
