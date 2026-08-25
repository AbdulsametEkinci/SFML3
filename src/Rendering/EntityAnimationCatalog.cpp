#include "EntityAnimationCatalog.hpp"

#include "AnimationSampling.hpp"
#include "EntityVisualCatalog.hpp"

#include <algorithm>

namespace
{
int resolveTilesetUid(
    const Rendering::AlternateAnimationAsset& animation,
    const std::vector<Rendering::TilesetAsset>& tilesets)
{
    const auto found = std::find_if(
        tilesets.begin(),
        tilesets.end(),
        [&animation](const Rendering::TilesetAsset& asset)
        {
            return asset.identifier == animation.identifier;
        });
    return found != tilesets.end()
               ? found->uid
               : animation.tilesetUid;
}

Rendering::AnimationClipVisual buildAlternateClip(
    const Rendering::AlternateAnimationAsset& animation,
    const std::vector<Rendering::TilesetAsset>& tilesets)
{
    return Rendering::asepriteAnimationClip(
        animation.animationId,
        resolveTilesetUid(animation, tilesets));
}
}

namespace Rendering
{
const EntityAnimationDefinition& entityAnimationDefinition(EntityKind kind)
{
    return entityVisualDefinition(kind).animation;
}

EntityAnimationVisual buildEntityAnimationVisual(
    EntityKind kind,
    int defaultTilesetUid,
    const std::vector<TilesetAsset>& tilesets)
{
    const EntityAnimationDefinition& definition =
        entityAnimationDefinition(kind);
    EntityAnimationVisual result;
    result.idle = asepriteAnimationClip(
        definition.idleAnimation,
        defaultTilesetUid);
    if (definition.moving)
    {
        result.moving = buildAlternateClip(
            *definition.moving,
            tilesets);
    }
    if (definition.attacking)
    {
        result.attacking = buildAlternateClip(
            *definition.attacking,
            tilesets);
    }
    result.directionalAttacks.reserve(
        definition.directionalAttacks.size());
    for (const DirectionalAnimationAsset& directional :
         definition.directionalAttacks)
    {
        if (!directional.animation)
        {
            continue;
        }
        result.directionalAttacks.push_back(
            {
                directional.direction,
                buildAlternateClip(*directional.animation, tilesets),
                directional.flipHorizontally,
            });
    }
    result.pawnIdleVariants.reserve(
        definition.pawnIdleVariants.size());
    for (const PawnJobAnimationAsset& variant :
         definition.pawnIdleVariants)
    {
        if (!variant.animation)
        {
            continue;
        }
        result.pawnIdleVariants.push_back(
            {
                variant.job,
                buildAlternateClip(*variant.animation, tilesets),
            });
    }
    return result;
}

EntityVisualLayout buildEntityVisualLayout(
    EntityKind kind,
    sf::IntRect authoredSourceRect,
    sf::Vector2f authoredDisplaySize,
    sf::Vector2f authoredPivot,
    sf::Vector2i defaultTextureSize)
{
    EntityVisualLayout result{
        authoredSourceRect,
        authoredDisplaySize,
        authoredPivot,
        {{0, 0}, authoredSourceRect.size},
    };

    const EntityAnimationDefinition& definition =
        entityAnimationDefinition(kind);
    const AsepriteAnimationMetadata* metadata =
        asepriteAnimationMetadata(definition.idleAnimation);
    const int frameWidth = metadata ? metadata->frameWidth : 0;
    const int frameHeight = metadata
                                ? metadata->frameHeight
                                : defaultTextureSize.y;
    if (frameWidth <= 0 || frameHeight <= 0 ||
        authoredSourceRect.size.x <= 0 ||
        authoredSourceRect.size.y <= 0)
    {
        return result;
    }

    const int frameOriginX =
        (authoredSourceRect.position.x / frameWidth) * frameWidth;
    const sf::Vector2i selectionOffset{
        authoredSourceRect.position.x - frameOriginX,
        authoredSourceRect.position.y,
    };
    const sf::Vector2f pivotPixels{
        static_cast<float>(selectionOffset.x) +
            authoredPivot.x * authoredSourceRect.size.x,
        static_cast<float>(selectionOffset.y) +
            authoredPivot.y * authoredSourceRect.size.y,
    };

    result.frameSourceRect = {
        {frameOriginX, 0},
        {frameWidth, frameHeight},
    };
    result.displaySize = {
        static_cast<float>(frameWidth),
        static_cast<float>(frameHeight),
    };
    result.pivot = {
        pivotPixels.x / static_cast<float>(frameWidth),
        pivotPixels.y / static_cast<float>(frameHeight),
    };
    result.partitionRect = {
        {
            std::clamp(selectionOffset.x, 0, frameWidth),
            std::clamp(selectionOffset.y, 0, frameHeight),
        },
        {
            std::clamp(
                authoredSourceRect.size.x,
                0,
                std::max(0, frameWidth - selectionOffset.x)),
            std::clamp(
                authoredSourceRect.size.y,
                0,
                std::max(0, frameHeight - selectionOffset.y)),
        },
    };
    return result;
}

SampledEntityFrame EntityAnimationSampler::sample(
    const EntityVisual& visual,
    const Presentation::RenderAnimationState& state) const
{
    const AnimationClipVisual* clip = &visual.animation.idle;
    float elapsed = state.motionElapsed;
    bool flipHorizontally =
        state.horizontalFacing == HorizontalFacing::Left;
    if (state.pawnJob)
    {
        const auto variant = std::find_if(
            visual.animation.pawnIdleVariants.begin(),
            visual.animation.pawnIdleVariants.end(),
            [&state](const PawnJobAnimationClipVisual& candidate)
            {
                return candidate.job == *state.pawnJob;
            });
        if (variant != visual.animation.pawnIdleVariants.end())
        {
            clip = &variant->clip;
        }
    }
    if (state.action == ActionState::Attacking)
    {
        const auto directional = std::find_if(
            visual.animation.directionalAttacks.begin(),
            visual.animation.directionalAttacks.end(),
            [&state](const DirectionalAnimationClipVisual& candidate)
            {
                return candidate.direction == state.actionDirection;
            });
        if (directional != visual.animation.directionalAttacks.end())
        {
            clip = &directional->clip;
            flipHorizontally = directional->flipHorizontally;
            elapsed = state.actionElapsed;
        }
        else if (visual.animation.attacking)
        {
            clip = &*visual.animation.attacking;
            flipHorizontally =
                state.actionFacing ==
                HorizontalFacing::Left;
            elapsed = state.actionElapsed;
        }
    }
    else if (state.motion == Animation::MotionState::Moving &&
        visual.animation.moving)
    {
        clip = &*visual.animation.moving;
    }

    return {
        clip->tilesetUid,
        animationSourceRect(visual.sourceRect, *clip, elapsed),
        flipHorizontally,
    };
}
}
