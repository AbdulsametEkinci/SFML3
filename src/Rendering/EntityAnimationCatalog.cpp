#include "EntityAnimationCatalog.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr int warriorRunTilesetUid = 110002;
constexpr float asepriteFrameDuration = 0.1f;

const Rendering::AlternateAnimationAsset warriorRun{
    warriorRunTilesetUid,
    "Warrior_Run",
    "Assets/Units/Blue_Units/Warrior/Warrior_Run.png",
    {1152, 192},
    192,
    6,
    asepriteFrameDuration,
};

const Rendering::EntityAnimationDefinition staticDefinition{};
const Rendering::EntityAnimationDefinition warriorDefinition{
    192,
    8,
    asepriteFrameDuration,
    &warriorRun,
};
const Rendering::EntityAnimationDefinition sheepDefinition{
    128,
    6,
    asepriteFrameDuration,
    nullptr,
};
const Rendering::EntityAnimationDefinition treeDefinition{
    192,
    8,
    asepriteFrameDuration,
    nullptr,
};
const Rendering::EntityAnimationDefinition bushDefinition{
    128,
    8,
    asepriteFrameDuration,
    nullptr,
};
}

namespace Rendering
{
const EntityAnimationDefinition& entityAnimationDefinition(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Hero:
    case EntityKind::AiUnit:
        return warriorDefinition;
    case EntityKind::Sheep:
        return sheepDefinition;
    case EntityKind::Tree:
    case EntityKind::Tree2:
    case EntityKind::Tree4:
    case EntityKind::Tree7:
        return treeDefinition;
    case EntityKind::Bushe1:
    case EntityKind::Bushe2:
    case EntityKind::Bushe3:
    case EntityKind::Bushe4:
        return bushDefinition;
    default:
        return staticDefinition;
    }
}

EntityAnimationVisual buildEntityAnimationVisual(
    EntityKind kind,
    int defaultTilesetUid,
    sf::Vector2i defaultTextureSize)
{
    const EntityAnimationDefinition& definition =
        entityAnimationDefinition(kind);
    const int availableFrames =
        definition.idleFrameStride > 0 && defaultTextureSize.x > 0
            ? defaultTextureSize.x / definition.idleFrameStride
            : 1;
    const int idleFrameCount = std::clamp(
        definition.idleFrameCount,
        1,
        std::max(availableFrames, 1));

    EntityAnimationVisual result;
    result.idle = {
        defaultTilesetUid,
        idleFrameCount > 1 ? definition.idleFrameStride : 0,
        idleFrameCount,
        definition.idleSecondsPerFrame,
    };
    if (definition.moving)
    {
        result.moving = AnimationClipVisual{
            definition.moving->tilesetUid,
            definition.moving->frameStride,
            definition.moving->frameCount,
            definition.moving->secondsPerFrame,
        };
    }
    return result;
}

SampledEntityFrame EntityAnimationSampler::sample(
    const EntityVisual& visual,
    const Animation::Playback& playback) const
{
    const AnimationClipVisual* clip = &visual.animation.idle;
    if (playback.motionState() == Animation::MotionState::Moving &&
        visual.animation.moving)
    {
        clip = &*visual.animation.moving;
    }

    int frameIndex = 0;
    if (clip->frameCount > 1 && clip->secondsPerFrame > 0.0f)
    {
        frameIndex = static_cast<int>(std::floor(
            playback.stateElapsed() / clip->secondsPerFrame));
        frameIndex %= clip->frameCount;
    }

    sf::IntRect sourceRect = visual.sourceRect;
    sourceRect.position.x += frameIndex * clip->frameStride;
    return {
        clip->tilesetUid,
        sourceRect,
        playback.facing() == Animation::HorizontalFacing::Left,
    };
}
}
