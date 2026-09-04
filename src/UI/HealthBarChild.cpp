#include "HealthBarChild.hpp"

namespace UI
{
HealthBarChild::HealthBarChild(
    WorldProgressBarElementProfile profile)
    : m_profile(std::move(profile))
{
}

void HealthBarChild::draw(
    sf::RenderTarget& target,
    const UiAssets& assets,
    const UiRenderers& renderers,
    const sf::Font& /*font*/,
    const EntityUiChildContext& ctx) const
{
    if (ctx.isUnconstructedBuilding)
    {
        return;
    }
    if (!ctx.normalizedHealth)
    {
        return;
    }
    const ThreeSliceAssetView base =
        assets.threeSlice(m_profile.baseSkin);
    const SpriteAssetView fill =
        assets.sprite(m_profile.fillSkin);
    if (!base || !fill)
    {
        return;
    }

    renderers.progressBar.draw(
        target,
        *base.texture,
        *base.skin,
        *fill.texture,
        *fill.skin,
        {
            m_profile.baseSkin,
            m_profile.fillSkin,
            translated(
                m_profile.layoutFromEntityPivot,
                ctx.position),
            m_profile.baseCenterRepeatCount,
            m_profile.fillOffset,
            m_profile.maximumFillWidth *
                *ctx.normalizedHealth,
        });
}
}
