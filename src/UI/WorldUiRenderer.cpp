#include "WorldUiRenderer.hpp"

#include "EntityUiProfile.hpp"

namespace UI
{
bool WorldUiRenderer::initialize()
{
    return m_assets.loadThreeSlice(SkinId::BigBarBase) &&
           m_assets.loadSprite(SkinId::BigBarFill) &&
           m_assets.loadThreeSlice(SkinId::SmallBarBase) &&
           m_assets.loadSprite(SkinId::SmallBarFill) &&
           m_assets.loadPlacementCursor(SkinId::Cursor04);
}

void WorldUiRenderer::draw(
    sf::RenderTarget& target,
    const Presentation::WorldUiViewModel& viewModel) const
{
    for (const Presentation::WorldUiEntityState& actor :
         viewModel.entities)
    {
        const EntityUiProfile& profile =
            entityUiProfile(actor.kind);
        const std::optional<Presentation::WorldUiBuildingState>& building =
            actor.building;
        const bool isUnconstructedBuilding =
            building && !building->constructed;
        if (profile.placementCursor && isUnconstructedBuilding)
        {
            const PlacementCursorAssetView cursor =
                m_assets.placementCursor(
                    profile.placementCursor->skin);
            if (cursor)
            {
                m_placementCursorRenderer.draw(
                    target,
                    *cursor.texture,
                    *cursor.skin,
                    {
                        actor.position,
                        building->footprint,
                        building->placementCursorHeight,
                    });
            }
        }
        for (const WorldThreeSliceElementProfile& element :
             profile.threeSliceElements)
        {
            const ThreeSliceAssetView asset =
                m_assets.threeSlice(element.skin);
            if (!asset)
            {
                continue;
            }

            m_threeSliceRenderer.draw(
                target,
                *asset.texture,
                *asset.skin,
                {
                    element.skin,
                    translated(
                        element.layoutFromEntityPivot,
                        actor.position),
                    element.centerRepeatCount,
                });
        }

        for (const WorldProgressBarElementProfile& element :
             profile.progressBarElements)
        {
            if (isUnconstructedBuilding)
            {
                continue;
            }
            if (!actor.normalizedHealth)
            {
                continue;
            }
            const ThreeSliceAssetView base =
                m_assets.threeSlice(element.baseSkin);
            const SpriteAssetView fill =
                m_assets.sprite(element.fillSkin);
            if (!base || !fill)
            {
                continue;
            }

            m_progressBarRenderer.draw(
                target,
                *base.texture,
                *base.skin,
                *fill.texture,
                *fill.skin,
                {
                    element.baseSkin,
                    element.fillSkin,
                    translated(
                        element.layoutFromEntityPivot,
                        actor.position),
                    element.baseCenterRepeatCount,
                    element.fillOffset,
                    element.maximumFillWidth *
                        *actor.normalizedHealth,
                });
        }
    }
}
}
