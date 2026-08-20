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
    const EntityRegistry& entities) const
{
    for (const EntityRegistry::Record& actor : entities.records())
    {
        if (!actor.entity)
        {
            continue;
        }

        const EntityUiProfile& profile =
            entityUiProfile(actor.entity->identity().kind);
        const std::optional<BuildingComponent>& building =
            actor.entity->building();
        const bool isUnconstructedBuilding =
            building && !building->isConstructed();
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
                        actor.entity->transform().position,
                        building->footprint(),
                        building->placementCursorHeight(),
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
                        actor.entity->transform().position),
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
            if (!actor.entity->health())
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
                        actor.entity->transform().position),
                    element.baseCenterRepeatCount,
                    element.fillOffset,
                    element.maximumFillWidth *
                        actor.entity->health()->normalized(),
                });
        }
    }
}
}
