#include "ToolPaletteChild.hpp"

namespace UI
{
ToolPaletteChild::ToolPaletteChild(PawnToolPaletteProfile profile)
    : m_profile(std::move(profile))
{
}

void ToolPaletteChild::draw(
    sf::RenderTarget& target,
    const UiAssets& assets,
    const UiRenderers& renderers,
    const sf::Font& /*font*/,
    const EntityUiChildContext& ctx) const
{
    if (!ctx.showPawnTools)
    {
        return;
    }

    for (const PawnToolSlotProfile& slot : m_profile.slots)
    {
        const SpriteAssetView asset = assets.sprite(slot.skin);
        if (!asset)
        {
            continue;
        }
        renderers.sprite.draw(
            target,
            *asset.texture,
            *asset.skin,
            {
                slot.skin,
                {
                    ctx.position +
                        slot.spriteOffsetFromEntityPivot,
                    {0.0f, 0.0f},
                    1.0f,
                },
                sf::Color::White,
            });
    }
}
}
