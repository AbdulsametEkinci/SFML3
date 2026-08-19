#include "WorldUiRenderer.hpp"

#include "EntityUiProfile.hpp"

#include <iostream>

namespace UI
{
bool WorldUiRenderer::initialize()
{
    const auto loadThreeSlice = [this](SkinId id)
    {
        const HorizontalThreeSliceSkin* skin =
            m_skins.findHorizontalThreeSlice(id);
        if (!skin)
        {
            std::cerr << "[WorldUiRenderer] Three-slice skin is missing\n";
            return false;
        }
        return m_textures.load(skin->texturePath);
    };
    const auto loadSprite = [this](SkinId id)
    {
        const SpriteSkin* skin = m_skins.findSprite(id);
        if (!skin)
        {
            std::cerr << "[WorldUiRenderer] Sprite skin is missing\n";
            return false;
        }
        return m_textures.load(skin->texturePath);
    };
    const auto loadPlacementCursor = [this](SkinId id)
    {
        const PlacementCursorSkin* skin =
            m_skins.findPlacementCursor(id);
        if (!skin)
        {
            std::cerr << "[WorldUiRenderer] Placement cursor skin is missing\n";
            return false;
        }
        return m_textures.load(skin->texturePath);
    };

    return loadThreeSlice(SkinId::BigBarBase) &&
           loadSprite(SkinId::BigBarFill) &&
           loadThreeSlice(SkinId::SmallBarBase) &&
           loadSprite(SkinId::SmallBarFill) &&
           loadPlacementCursor(SkinId::Cursor04);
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
            entityUiProfile(actor.entity->getKind());
        const std::optional<BuildingComponent>& building =
            actor.entity->getBuilding();
        const bool isUnconstructedBuilding =
            building && !building->isConstructed();
        if (profile.placementCursor && isUnconstructedBuilding)
        {
            const PlacementCursorSkin* skin =
                m_skins.findPlacementCursor(
                    profile.placementCursor->skin);
            const sf::Texture* texture = skin
                ? m_textures.find(skin->texturePath)
                : nullptr;
            if (skin && texture)
            {
                m_placementCursorRenderer.draw(
                    target,
                    *texture,
                    *skin,
                    {
                        actor.entity->getPosition(),
                        building->footprint(),
                        building->placementCursorHeight(),
                    });
            }
        }
        for (const WorldThreeSliceElementProfile& element :
             profile.threeSliceElements)
        {
            const HorizontalThreeSliceSkin* skin =
                m_skins.findHorizontalThreeSlice(element.skin);
            if (!skin)
            {
                continue;
            }
            const sf::Texture* texture =
                m_textures.find(skin->texturePath);
            if (!texture)
            {
                continue;
            }

            m_threeSliceRenderer.draw(
                target,
                *texture,
                *skin,
                {
                    element.skin,
                    actor.entity->getPosition() +
                        element.anchorOffsetFromEntityPivot,
                    element.widgetPivot,
                    element.centerRepeatCount,
                    element.scale,
                });
        }

        for (const WorldProgressBarElementProfile& element :
             profile.progressBarElements)
        {
            if (isUnconstructedBuilding)
            {
                continue;
            }
            if (!actor.entity->getHealth())
            {
                continue;
            }
            const HorizontalThreeSliceSkin* baseSkin =
                m_skins.findHorizontalThreeSlice(element.baseSkin);
            const SpriteSkin* fillSkin =
                m_skins.findSprite(element.fillSkin);
            if (!baseSkin || !fillSkin)
            {
                continue;
            }
            const sf::Texture* baseTexture =
                m_textures.find(baseSkin->texturePath);
            const sf::Texture* fillTexture =
                m_textures.find(fillSkin->texturePath);
            if (!baseTexture || !fillTexture)
            {
                continue;
            }

            m_progressBarRenderer.draw(
                target,
                *baseTexture,
                *baseSkin,
                *fillTexture,
                *fillSkin,
                {
                    element.baseSkin,
                    element.fillSkin,
                    actor.entity->getPosition() +
                        element.anchorOffsetFromEntityPivot,
                    element.widgetPivot,
                    element.baseCenterRepeatCount,
                    element.scale,
                    element.fillOffset,
                    element.maximumFillWidth *
                        actor.entity->getHealth()->normalized(),
                });
        }
    }
}
}
