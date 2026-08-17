#pragma once

#include "RenderScene.hpp"

namespace Rendering
{
struct AlternateAnimationAsset
{
    int tilesetUid = -1;
    const char* identifier = "";
    const char* relativePath = "";
    sf::Vector2i pixelSize;
    int frameStride = 0;
    int frameCount = 1;
    float secondsPerFrame = 0.0f;
};

struct EntityAnimationDefinition
{
    int idleFrameStride = 0;
    int idleFrameCount = 1;
    float idleSecondsPerFrame = 0.0f;
    const AlternateAnimationAsset* moving = nullptr;
};

struct SampledEntityFrame
{
    int tilesetUid = -1;
    sf::IntRect sourceRect;
    bool flipHorizontally = false;
};

[[nodiscard]] const EntityAnimationDefinition&
entityAnimationDefinition(EntityKind kind);

[[nodiscard]] EntityAnimationVisual buildEntityAnimationVisual(
    EntityKind kind,
    int defaultTilesetUid,
    sf::Vector2i defaultTextureSize);

class EntityAnimationSampler
{
public:
    [[nodiscard]] SampledEntityFrame sample(
        const EntityVisual& visual,
        const Animation::Playback& playback) const;
};
}
