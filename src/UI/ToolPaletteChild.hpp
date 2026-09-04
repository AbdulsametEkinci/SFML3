#pragma once

#include "EntityUiChild.hpp"
#include "EntityUiProfile.hpp"

namespace UI
{
class ToolPaletteChild : public EntityUiChild
{
public:
    explicit ToolPaletteChild(PawnToolPaletteProfile profile);

    void draw(
        sf::RenderTarget& target,
        const UiAssets& assets,
        const UiRenderers& renderers,
        const sf::Font& font,
        const EntityUiChildContext& ctx) const override;

private:
    PawnToolPaletteProfile m_profile;
};
}
