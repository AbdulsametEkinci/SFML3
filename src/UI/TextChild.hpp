#pragma once

#include "EntityUiChild.hpp"
#include "EntityUiProfile.hpp"

#include <utility>

namespace UI
{
// World-space text component attached to an entity visual. Its profile is
// authored relative to the owning entity pivot, matching every other
// EntityUiChild.
class TextChild final : public EntityUiChild
{
public:
    explicit TextChild(WorldTextElementProfile profile)
        : m_profile(std::move(profile))
    {
    }

    void draw(
        sf::RenderTarget& target,
        const UiAssets& /*assets*/,
        const UiRenderers& renderers,
        const sf::Font& font,
        const EntityUiChildContext& ctx) const override
    {
        TextWidget widget{
            m_profile.value,
            m_profile.layoutFromEntityPivot,
            m_profile.style,
            m_profile.padding,
        };
        widget.layout.transform = translated(
            widget.layout.transform,
            ctx.position);
        renderers.text.draw(target, font, widget);
    }

private:
    WorldTextElementProfile m_profile;
};
}
