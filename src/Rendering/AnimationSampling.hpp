#pragma once

#include "AsepriteAnimationValidation.hpp"
#include "RenderScene.hpp"

namespace Rendering
{
[[nodiscard]] int animationFrameIndex(
    const AnimationClipVisual& clip,
    float elapsed);

[[nodiscard]] sf::IntRect animationSourceRect(
    sf::IntRect baseSourceRect,
    const AnimationClipVisual& clip,
    float elapsed);

[[nodiscard]] AnimationClipVisual asepriteAnimationClip(
    AsepriteAnimationId id,
    int tilesetUid = -1);
}
