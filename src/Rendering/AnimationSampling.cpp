#include "AnimationSampling.hpp"

#include <algorithm>
#include <cmath>

namespace Rendering
{
int animationFrameIndex(
    const AnimationClipVisual& clip,
    float elapsed)
{
    if (clip.frameCount <= 1 || clip.frameStride <= 0)
    {
        return 0;
    }

    const float nonNegativeElapsed = std::max(elapsed, 0.0f);
    if (clip.frameDurations.size() >=
        static_cast<std::size_t>(clip.frameCount))
    {
        float totalDuration = 0.0f;
        for (int frame = 0; frame < clip.frameCount; ++frame)
        {
            totalDuration += std::max(clip.frameDurations[frame], 0.0f);
        }
        if (totalDuration <= 0.0f)
        {
            return 0;
        }

        float cursor = std::fmod(nonNegativeElapsed, totalDuration);
        for (int frame = 0; frame < clip.frameCount; ++frame)
        {
            cursor -= std::max(clip.frameDurations[frame], 0.0f);
            if (cursor < 0.0f)
            {
                return frame;
            }
        }
        return clip.frameCount - 1;
    }

    if (clip.secondsPerFrame <= 0.0f)
    {
        return 0;
    }

    return static_cast<int>(std::floor(
               nonNegativeElapsed / clip.secondsPerFrame)) %
           clip.frameCount;
}

sf::IntRect animationSourceRect(
    sf::IntRect baseSourceRect,
    const AnimationClipVisual& clip,
    float elapsed)
{
    baseSourceRect.position.x +=
        animationFrameIndex(clip, elapsed) * clip.frameStride;
    return baseSourceRect;
}

AnimationClipVisual asepriteAnimationClip(
    AsepriteAnimationId id,
    int tilesetUid)
{
    const AsepriteAnimationMetadata* metadata =
        asepriteAnimationMetadata(id);
    if (!metadata)
    {
        return {tilesetUid};
    }

    AnimationClipVisual clip{
        tilesetUid,
        metadata->frameCount > 1 ? metadata->frameWidth : 0,
        metadata->frameCount,
    };
    const bool uniformTiming =
        !metadata->frameDurations.empty() &&
        std::all_of(
            metadata->frameDurations.begin() + 1,
            metadata->frameDurations.end(),
            [first = metadata->frameDurations.front()](float duration)
            {
                return duration == first;
            });
    if (uniformTiming)
    {
        clip.secondsPerFrame = metadata->frameDurations.front();
    }
    else
    {
        clip.frameDurations = metadata->frameDurations;
    }
    return clip;
}
}
