#pragma once

#include "EntityUiChild.hpp"
#include "EntityUiProfile.hpp"

namespace UI
{
class HealthBarChild : public EntityUiChild
{
public:
    explicit HealthBarChild(
        WorldProgressBarElementProfile profile);

    void draw(
        sf::RenderTarget& target,
        const UiAssets& assets,
        const UiRenderers& renderers,
        const sf::Font& font,
        const EntityUiChildContext& ctx) const override;

private:
    WorldProgressBarElementProfile m_profile;
};
}
