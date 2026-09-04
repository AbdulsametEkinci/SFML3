#include "BuildingMenuChild.hpp"

namespace UI
{
BuildingMenuChild::BuildingMenuChild(
    PawnBuildingMenuProfile profile)
    : m_profile(std::move(profile))
{
}

void BuildingMenuChild::draw(
    sf::RenderTarget& target,
    const UiAssets& /*assets*/,
    const UiRenderers& renderers,
    const sf::Font& font,
    const EntityUiChildContext& ctx) const
{
    if (!ctx.showBuildingMenu)
    {
        return;
    }

    for (const PawnBuildingChoiceProfile& choice :
         m_profile.choices)
    {
        const sf::FloatRect bounds{
            ctx.position +
                choice.clickableBoundsFromEntityPivot.position,
            choice.clickableBoundsFromEntityPivot.size,
        };
        renderers.text.draw(
            target,
            font,
            {
                choice.label,
                {
                    {
                        bounds.position + bounds.size * 0.5f,
                        {0.5f, 0.5f},
                        1.0f,
                    },
                    bounds.size,
                },
                {
                    22,
                    sf::Color(244, 226, 178),
                    sf::Color(31, 38, 58),
                    2.0f,
                },
                {4.0f, 2.0f},
            });
    }
}
}
