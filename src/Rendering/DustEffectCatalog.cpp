#include "DustEffectCatalog.hpp"

#include <algorithm>

namespace
{
const Rendering::DustEffectDefinition dustMain{
    10001,
    "Dust_02",
    "Assets/Particle FX/Dust_02.png",
    {64, 64},
    {64.0f, 64.0f},
    {0.5f, 1.0f},
    10,
    0.1f,
};

const Rendering::DustEffectDefinition dustOverlay{
    10002,
    "Dust_01",
    "Assets/Particle FX/Dust_01.png",
    {64, 64},
    {64.0f, 64.0f},
    {0.5f, 1.0f},
    8,
    0.1f,
};
}

namespace Rendering
{
const DustEffectDefinition& dustMainDefinition()
{
    return dustMain;
}

const DustEffectDefinition& dustOverlayDefinition()
{
    return dustOverlay;
}

float dustTotalDuration()
{
    return static_cast<float>(dustMain.frameCount) *
           dustMain.secondsPerFrame;
}

namespace
{
void appendDustVisual(
    RenderScene& scene,
    const DustEffectDefinition& definition,
    std::size_t stableOrder)
{
    const bool hasTileset = std::any_of(
        scene.tilesets.begin(),
        scene.tilesets.end(),
        [&definition](const TilesetAsset& asset)
        {
            return asset.uid == definition.tilesetUid;
        });
    if (!hasTileset)
    {
        scene.tilesets.push_back(
            {
                definition.tilesetUid,
                definition.identifier,
                definition.texturePath,
                {definition.frameSize.x * definition.frameCount,
                 definition.frameSize.y},
            });
    }

    EntityVisual visual;
    visual.tilesetUid = definition.tilesetUid;
    visual.sourceRect = {{0, 0}, definition.frameSize};
    visual.displaySize = definition.displaySize;
    visual.pivot = definition.anchorPivot;
    visual.partitionRect = visual.sourceRect;
    visual.stableOrder = stableOrder;
    visual.animation.idle = {
        definition.tilesetUid,
        definition.frameSize.x,
        definition.frameCount,
        definition.secondsPerFrame,
    };
    scene.dustEffects.push_back(std::move(visual));
}
}

const EntityVisual* appendDustEffectVisual(
    RenderScene& scene,
    std::size_t stableOrder)
{
    if (scene.dustEffects.empty())
    {
        appendDustVisual(scene, dustMain, stableOrder);
        appendDustVisual(scene, dustOverlay, stableOrder);
    }
    return &scene.dustEffects.front();
}
}
