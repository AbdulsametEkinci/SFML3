#pragma once

#include "HorizontalThreeSlice.hpp"
#include "ProgressBar.hpp"
#include "UiSkinRegistry.hpp"
#include "UiTextureCache.hpp"
#include "../Rendering/RenderScene.hpp"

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
        const std::vector<Rendering::RenderActor>& actors) const;

private:
    UiSkinRegistry m_skins;
    UiTextureCache m_textures;
    HorizontalThreeSliceRenderer m_threeSliceRenderer;
    ProgressBarRenderer m_progressBarRenderer;
};
}
