#include "DustEffectCatalog.hpp"

#include <algorithm>

namespace Rendering
{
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
    const DustEffectDefinition& main,
    const DustEffectDefinition& overlay,
    std::size_t stableOrder)
{
    if (scene.dustEffects.empty())
    {
        appendDustVisual(scene, main, stableOrder);
        appendDustVisual(scene, overlay, stableOrder);
    }
    return &scene.dustEffects.front();
}
}
