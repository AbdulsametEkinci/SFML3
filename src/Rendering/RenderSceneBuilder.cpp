#include "RenderSceneBuilder.hpp"

#include "DustEffectCatalog.hpp"
#include "EntityAnimationCatalog.hpp"
#include "FactionVisualCatalog.hpp"
#include "ResourceVisualCatalog.hpp"
#include "ShorelineFoamBuilder.hpp"
#include "../Content/GameCatalog.hpp"
#include "../UI/EntityUiProfile.hpp"
#include "../UI/HealthBarChild.hpp"
#include "../UI/ToolPaletteChild.hpp"
#include "../UI/BuildingMenuChild.hpp"
#include "../UI/ToolSlotControl.hpp"
#include "../UI/BuildChoiceControl.hpp"
#include "../UI/SelectionControl.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>
#include <utility>

namespace
{
const TerrainLevel* findTerrainLevel(const MapRuntime& map, int levelIndex)
{
    const auto found = std::find_if(
        map.levels.begin(),
        map.levels.end(),
        [levelIndex](const TerrainLevel& level) { return level.index == levelIndex; });
    return found != map.levels.end() ? &*found : nullptr;
}

EntityId findEntityId(
    const AuthoredWorldDto& authored,
    const std::string& sourceInstanceId)
{
    const auto found = std::find_if(
        authored.entities.begin(),
        authored.entities.end(),
        [&sourceInstanceId](const AuthoredEntityDto& entity)
        {
            return entity.sourceInstanceId == sourceInstanceId;
        });
    return found != authored.entities.end()
               ? found->spawn.id
               : EntityId{};
}

std::string resolveCatalogAssetPath(
    const AuthoredRenderData& authored,
    const std::string& relativePath)
{
    const std::filesystem::path path(relativePath);
    if (path.empty() || path.is_absolute() || authored.assetRoot.empty())
    {
        return path.lexically_normal().string();
    }

    return (authored.assetRoot / path).lexically_normal().string();
}

void ensureAnimationAsset(
    Rendering::RenderScene& scene,
    const AuthoredRenderData& authored,
    const Rendering::AlternateAnimationAsset* animation)
{
    if (!animation ||
        std::any_of(
            scene.tilesets.begin(),
            scene.tilesets.end(),
            [animation](const Rendering::TilesetAsset& asset)
            {
                return asset.identifier == animation->identifier;
            }))
    {
        return;
    }

    const Rendering::AsepriteAnimationMetadata* metadata =
        Rendering::asepriteAnimationMetadata(animation->animationId);
    if (!metadata && !animation->exportedStrip)
    {
        return;
    }

    const std::string texturePath = animation->exportedStrip
        ? animation->exportedStrip->texturePath
        : metadata->exportPath;
    const sf::Vector2i textureSize = animation->exportedStrip
        ? sf::Vector2i{
              animation->exportedStrip->frameSize.x *
                  animation->exportedStrip->frameCount,
              animation->exportedStrip->frameSize.y}
        : metadata->exportSize;

    scene.tilesets.push_back(
        {
            animation->tilesetUid,
            animation->identifier,
            resolveCatalogAssetPath(
                authored,
                texturePath),
            textureSize,
        });
}

void ensureEntityAnimationAssets(
    const Rendering::EntityAnimationDefinition& definition,
    Rendering::RenderScene& scene,
    const AuthoredRenderData& authored)
{
    ensureAnimationAsset(
        scene, authored,
        definition.idleAsset ? &*definition.idleAsset : nullptr);
    ensureAnimationAsset(
        scene, authored,
        definition.moving ? &*definition.moving : nullptr);
    ensureAnimationAsset(
        scene, authored,
        definition.attacking ? &*definition.attacking : nullptr);
    ensureAnimationAsset(
        scene, authored,
        definition.attackingSecondary
            ? &*definition.attackingSecondary
            : nullptr);
    ensureAnimationAsset(
        scene, authored,
        definition.defending ? &*definition.defending : nullptr);
    for (const Rendering::DirectionalAnimationAsset& directional :
         definition.directionalAttacks)
    {
        ensureAnimationAsset(
            scene, authored,
            directional.animation ? &*directional.animation : nullptr);
    }
    for (const Rendering::DirectionalAnimationAsset& directional :
         definition.directionalDefences)
    {
        ensureAnimationAsset(
            scene, authored,
            directional.animation ? &*directional.animation : nullptr);
    }
    for (const Rendering::PawnJobAnimationSetAsset& variant :
         definition.pawnJobVariants)
    {
        ensureAnimationAsset(
            scene, authored,
            variant.idle ? &*variant.idle : nullptr);
        ensureAnimationAsset(
            scene, authored,
            variant.moving ? &*variant.moving : nullptr);
        ensureAnimationAsset(
            scene, authored,
            variant.interacting ? &*variant.interacting : nullptr);
    }
    for (const Rendering::PawnCargoAnimationAsset& variant :
         definition.pawnCargoVariants)
    {
        ensureAnimationAsset(
            scene, authored,
            variant.moving ? &*variant.moving : nullptr);
    }
}

sf::Vector2i tilesetPixelSize(
    const Rendering::RenderScene& scene,
    int tilesetUid)
{
    const auto found = std::find_if(
        scene.tilesets.begin(),
        scene.tilesets.end(),
        [tilesetUid](const Rendering::TilesetAsset& asset)
        {
            return asset.uid == tilesetUid;
        });
    return found != scene.tilesets.end()
               ? found->pixelSize
               : sf::Vector2i{};
}

Rendering::EntityVisual buildEntityVisual(
    EntityId entityId,
    EntityKind kind,
    int tilesetUid,
    sf::IntRect authoredSourceRect,
    sf::Vector2f authoredDisplaySize,
    sf::Vector2f authoredPivot,
    std::size_t stableOrder,
    Rendering::RenderScene& scene,
    const AuthoredRenderData& authored,
    const Content::EntityDefinition& definition)
{
    ensureEntityAnimationAssets(
        definition.visual.animation,
        scene,
        authored);
    const Rendering::EntityVisualLayout layout =
        Rendering::buildEntityVisualLayout(
            definition.visual.animation,
            authoredSourceRect,
            authoredDisplaySize,
            authoredPivot,
            tilesetPixelSize(scene, tilesetUid));

    Rendering::EntityVisual visual{
        entityId,
        kind,
        tilesetUid,
        layout.frameSourceRect,
        layout.displaySize,
        layout.pivot,
        layout.partitionRect,
        stableOrder,
        Rendering::buildEntityAnimationVisual(
            definition.visual.animation,
            tilesetUid,
            scene.tilesets),
        definition.visual.spritePartition,
    };

    // Populate UI children from the entity's UI profile.
    const UI::EntityUiProfile& profile = definition.ui;
    for (const UI::WorldProgressBarElementProfile& bar :
         profile.progressBarElements)
    {
        visual.uiChildren.push_back(
            std::make_unique<UI::HealthBarChild>(bar));
    }
    if (profile.pawnToolPalette)
    {
        visual.uiChildren.push_back(
            std::make_unique<UI::ToolPaletteChild>(
                *profile.pawnToolPalette));
    }
    if (profile.pawnBuildingMenu)
    {
        visual.uiChildren.push_back(
            std::make_unique<UI::BuildingMenuChild>(
                *profile.pawnBuildingMenu));
    }

    // Populate UI controls (tappable regions) from the same profile. Insertion
    // order expresses hit-test priority per entity: build menu choices, then
    // tool palette slots, then the body selection area. The selection area
    // exists for any entity carrying a tool palette (a real unit), mirroring
    // the original hit-test gating.
    if (profile.pawnBuildingMenu)
    {
        for (const UI::PawnBuildingChoiceProfile& choice :
             profile.pawnBuildingMenu->choices)
        {
            visual.uiControls.push_back(
                std::make_unique<UI::BuildChoiceControl>(choice));
        }
    }
    if (profile.pawnToolPalette)
    {
        for (const UI::PawnToolSlotProfile& slot :
             profile.pawnToolPalette->slots)
        {
            visual.uiControls.push_back(
                std::make_unique<UI::ToolSlotControl>(slot));
        }
        visual.uiControls.push_back(
            std::make_unique<UI::SelectionControl>(
                profile.pawnToolPalette->selectionBoundsFromEntityPivot));
    }

    return visual;
}

void appendDepletedResourceVisuals(
    Rendering::RenderScene& scene,
    const Content::GameCatalog& catalog)
{
    for (const Rendering::EntityVisual& prototype :
         scene.entityPrototypes)
    {
        const auto& configured =
            catalog.entity(prototype.kind).depletedVisual;
        const Rendering::DepletedResourceVisualDefinition* definition =
            configured ? &*configured : nullptr;
        if (!definition || definition->frameSize.x <= 0 ||
            definition->frameSize.y <= 0)
        {
            continue;
        }

        const bool hasTileset = std::any_of(
            scene.tilesets.begin(),
            scene.tilesets.end(),
            [definition](const Rendering::TilesetAsset& asset)
            {
                return asset.uid == definition->tilesetUid;
            });
        if (!hasTileset)
        {
            scene.tilesets.push_back(
                {
                    definition->tilesetUid,
                    definition->identifier,
                    definition->texturePath,
                    definition->frameSize,
                });
        }

        Rendering::EntityVisual visual;
        visual.kind = prototype.kind;
        visual.tilesetUid = definition->tilesetUid;
        visual.sourceRect = {{0, 0}, definition->frameSize};
        visual.displaySize = {
            static_cast<float>(definition->frameSize.x),
            static_cast<float>(definition->frameSize.y),
        };
        visual.pivot = {
            definition->pivotPixels.x /
                static_cast<float>(definition->frameSize.x),
            definition->pivotPixels.y /
                static_cast<float>(definition->frameSize.y),
        };
        visual.partitionRect = visual.sourceRect;
        visual.stableOrder = prototype.stableOrder;
        visual.animation.idle.tilesetUid = definition->tilesetUid;
        visual.spritePartition = prototype.spritePartition;
        scene.resourceVisuals.push_back(
            {
                prototype.kind,
                ResourceSourceState::Depleted,
                std::move(visual),
            });
    }
}

void appendFactionTilesetVariants(
    Rendering::RenderScene& scene,
    const std::vector<Rendering::FactionTexturePathRule>& rules)
{
    const std::vector<Rendering::TilesetAsset> authoredTilesets =
        scene.tilesets;
    int nextUid = 0;
    for (const Rendering::TilesetAsset& asset : scene.tilesets)
    {
        nextUid = std::max(nextUid, asset.uid + 1);
    }

    for (const Rendering::TilesetAsset& base : authoredTilesets)
    {
        const std::string genericPath =
            std::filesystem::path(base.path).generic_string();
        const std::optional<std::string> variantPath =
            Rendering::factionTextureVariantPath(
                genericPath,
                PlayerColor::Red,
                rules);
        if (!variantPath ||
            !std::filesystem::exists(
                std::filesystem::path(*variantPath)))
        {
            continue;
        }

        const auto existing = std::find_if(
            scene.tilesets.begin(),
            scene.tilesets.end(),
            [&variantPath](const Rendering::TilesetAsset& candidate)
            {
                return std::filesystem::path(candidate.path)
                           .generic_string() == *variantPath;
            });
        const int variantUid = existing != scene.tilesets.end()
                                   ? existing->uid
                                   : nextUid++;
        if (existing == scene.tilesets.end())
        {
            scene.tilesets.push_back(
                {
                    variantUid,
                    base.identifier + "_Red",
                    *variantPath,
                    base.pixelSize,
                });
        }
        scene.factionTilesetVariants.push_back(
            {
                base.uid,
                PlayerColor::Red,
                variantUid,
            });
    }
}

void appendTiles(
    const AuthoredRenderLayerDto& layer,
    const MapRuntime& map,
    std::size_t& stableOrder,
    std::vector<Rendering::TerrainTileVisual>& outTiles)
{
    const TerrainLevel* terrain =
        findTerrainLevel(map, layer.level);
    for (const AuthoredRenderTileDto& tile : layer.tiles)
    {
        const sf::Vector2f localPosition =
            tile.position - layer.layerOffset;

        bool wall = false;
        if (layer.role == AuthoredRenderLayerRole::Terrain &&
            terrain && terrain->gridSize > 0)
        {
            const int cellX =
                static_cast<int>(localPosition.x) / terrain->gridSize;
            const int cellY =
                static_cast<int>(localPosition.y) / terrain->gridSize;
            if (terrain->inside(cellX, cellY))
            {
                wall = terrain->at(cellX, cellY).role == CellRole::Wall;
            }
        }

        outTiles.push_back(
            {
                layer.level,
                layer.tilesetUid,
                tile.sourceRect,
                tile.position,
                wall,
                stableOrder++,
            });
    }
}

sf::FloatRect upperLevelPromotionMask(
    const AuthoredRampDto& ramp,
    int gridSize)
{
    const float unit = static_cast<float>(gridSize);
    if (unit <= 0.0f)
    {
        return {};
    }

    // renderPivot is the lower-left corner of the Ramp's upper 64 px tile.
    // That tile occupies the mask's lower-left slot for Right ramps and its
    // lower-right slot for Left ramps.
    const sf::Vector2f rampUpperTile{
        ramp.renderPivot.x,
        ramp.renderPivot.y - unit,
    };
    return {
        {
            rampUpperTile.x -
                (ramp.direction == RampDirection::Left ? unit : 0.0f),
            rampUpperTile.y - unit * 2.0f,
        },
        {unit * 2.0f, unit * 3.0f},
    };
}

}

namespace Rendering
{
bool RenderSceneBuilder::build(
    const AuthoredWorldDto& authored,
    const Content::GameCatalog& catalog,
    RenderScene& outScene) const
{
    outScene = {};
    const AuthoredRenderData& render = authored.render;
    const MapRuntime& map = authored.world;
    for (int index = 0;
         index < static_cast<int>(EntityKind::Count);
         ++index)
    {
        const EntityKind kind = static_cast<EntityKind>(index);
        const auto& reaction = catalog.entity(kind).hitReaction;
        if (reaction)
        {
            outScene.hitReactionProfiles.push_back(
                {kind, *reaction});
        }
        const auto& cursor =
            catalog.entity(kind).ui.placementCursor;
        if (cursor)
        {
            outScene.placementCursorProfiles.push_back(
                {kind, cursor->skin});
        }
    }
    outScene.ramps.reserve(authored.ramps.size());
    for (const AuthoredRampDto& ramp : authored.ramps)
    {
        outScene.ramps.push_back(
            {
                ramp.id,
                ramp.lowerLevel,
                ramp.direction,
                ramp.renderPivot,
                ramp.upperSide,
                ramp.lowerSide,
                ramp.lowerPortal,
                ramp.upperPortal,
                ramp.collisionLevelBoundary,
                ramp.backBarrier,
                ramp.frontBarrier,
                upperLevelPromotionMask(ramp, map.gridSize),
            });
    }
    if (render.pixelWidth <= 0 || render.pixelHeight <= 0)
    {
        std::cerr << "[RenderSceneBuilder] Invalid authored scene size\n";
        return false;
    }

    outScene.tilesets.reserve(render.tilesets.size());
    for (const AuthoredTilesetDto& tileset : render.tilesets)
    {
        outScene.tilesets.push_back(
            {
                tileset.uid,
                tileset.identifier,
                tileset.resolvedPath,
                tileset.pixelSize,
            });
    }

    outScene.pixelWidth = render.pixelWidth;
    outScene.pixelHeight = render.pixelHeight;

    std::size_t tileOrder = 0;
    for (const AuthoredRenderLayerDto& layer : render.layers)
    {
        if (layer.tilesetUid < 0)
        {
            continue;
        }

        if (layer.role == AuthoredRenderLayerRole::ShorelineFoam)
        {
            std::vector<TerrainTileVisual> generatedFoam =
                ShorelineFoamBuilder{}.build(
                    map,
                    {
                        layer.tilesetUid,
                        layer.tileSize,
                        layer.level,
                        layer.sourceOrigin,
                        layer.layerOffset,
                    },
                    tileOrder);
            outScene.tiles.insert(
                outScene.tiles.end(),
                generatedFoam.begin(),
                generatedFoam.end());
        }
        else
        {
            appendTiles(
                layer,
                map,
                tileOrder,
                outScene.tiles);
        }
    }

    outScene.entityPrototypes.reserve(
        render.entityPrototypes.size());
    std::size_t prototypeOrder = 0;
    for (const AuthoredEntityVisualDto& prototype :
         render.entityPrototypes)
    {
        outScene.entityPrototypes.push_back(
            buildEntityVisual(
                {},
                prototype.kind,
                prototype.tilesetUid,
                prototype.sourceRect,
                prototype.displaySize,
                prototype.pivot,
                prototypeOrder++,
                outScene,
                render,
                catalog.entity(prototype.kind)));
    }

    appendDepletedResourceVisuals(outScene, catalog);

    std::size_t entityOrder = 0;
    for (const AuthoredEntityVisualDto& instance :
         render.entityInstances)
    {
        const EntityId entityId = findEntityId(
            authored,
            instance.sourceInstanceId);
        if (!entityId)
        {
            std::cerr
                << "[RenderSceneBuilder] Entity has no runtime ID\n";
            continue;
        }

        outScene.entities.push_back(
            buildEntityVisual(
                entityId,
                instance.kind,
                instance.tilesetUid,
                instance.sourceRect,
                instance.displaySize,
                instance.pivot,
                entityOrder++,
                outScene,
                render,
                catalog.entity(instance.kind)));
    }

    // All entity and alternate animation textures now exist in the scene.
    // Build faction variants once; per-frame rendering only performs a UID
    // lookup and never rewrites paths or reloads textures.
    appendFactionTilesetVariants(
        outScene,
        catalog.factionTextureRules);

    // Dust effects draw in front of every world entity, so their stableOrder
    // must exceed both the instance and prototype orders assigned above.
    const std::size_t dustStableOrder =
        outScene.entities.size() + outScene.entityPrototypes.size();
    outScene.dustDefinitions = {
        catalog.effects.mainDust,
        catalog.effects.overlayDust,
    };
    outScene.deathEffectDuration =
        catalog.effects.deathEffectDuration;
    outScene.dyingUnitFadeTime =
        catalog.effects.dyingUnitFadeTime;
    outScene.dustOverlayOffset =
        catalog.effects.dustOverlayOffset;
    appendDustEffectVisual(
        outScene,
        catalog.effects.mainDust,
        catalog.effects.overlayDust,
        dustStableOrder);

    const Rendering::AlternateAnimationAsset& arrow =
        catalog.effects.arrow;
    ensureAnimationAsset(outScene, render, &arrow);
    if (const Rendering::AsepriteAnimationMetadata* metadata =
            Rendering::asepriteAnimationMetadata(arrow.animationId))
    {
        const auto authoredArrow = std::find_if(
            outScene.tilesets.begin(),
            outScene.tilesets.end(),
            [&arrow](const Rendering::TilesetAsset& candidate)
            {
                return candidate.identifier == arrow.identifier;
            });
        const int arrowTilesetUid =
            authoredArrow != outScene.tilesets.end()
                ? authoredArrow->uid
                : arrow.tilesetUid;
        outScene.arrowProjectile = Rendering::ProjectileVisual{
            arrowTilesetUid,
            {{0, 0}, {metadata->frameWidth, metadata->frameHeight}},
            {
                static_cast<float>(metadata->frameWidth),
                static_cast<float>(metadata->frameHeight),
            },
            dustStableOrder + 1,
        };
    }

    std::cout << "[RenderSceneBuilder] tiles=" << outScene.tiles.size()
              << " prototypes=" << outScene.entityPrototypes.size()
              << " resourceVisuals=" << outScene.resourceVisuals.size()
              << " entities=" << outScene.entities.size()
              << "\n";
    return !outScene.tiles.empty();
}
}
