#include "EntityAnimationCatalog.hpp"

#include "AnimationSampling.hpp"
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
    if (animation.exportedStrip)
    {
        return {
            resolveTilesetUid(animation, tilesets),
            animation.exportedStrip->frameSize.x,
            animation.exportedStrip->frameCount,
            animation.exportedStrip->secondsPerFrame,
        };
    }
    return Rendering::asepriteAnimationClip(
        animation.animationId,
        resolveTilesetUid(animation, tilesets));
}

Rendering::AsepriteAnimationId idleAnimationId(
    const Rendering::EntityAnimationDefinition& definition)
{
    return definition.idleAsset
               ? definition.idleAsset->animationId
               : definition.idleAnimation;
}
}

namespace Rendering
{
EntityAnimationVisual buildEntityAnimationVisual(
    const EntityAnimationDefinition& definition,
    int defaultTilesetUid,
    const std::vector<TilesetAsset>& tilesets)
{
    EntityAnimationVisual result;
    if (definition.idleSpriteStrip)
    {
        result.idle = {
            defaultTilesetUid,
            definition.idleSpriteStrip->frameStride,
            definition.idleSpriteStrip->frameCount,
            definition.idleSpriteStrip->secondsPerFrame,
        };
    }
    else
    {
        result.idle = definition.idleAsset
                          ? buildAlternateClip(
                                *definition.idleAsset,
                                tilesets)
                          : asepriteAnimationClip(
                                definition.idleAnimation,
                                defaultTilesetUid);
    }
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
    if (definition.attackingSecondary)
    {
        result.attackingSecondary = buildAlternateClip(
            *definition.attackingSecondary,
            tilesets);
    }
    if (definition.defending)
    {
        result.defending = buildAlternateClip(
            *definition.defending,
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
    result.directionalDefences.reserve(
        definition.directionalDefences.size());
    for (const DirectionalAnimationAsset& directional :
         definition.directionalDefences)
    {
        if (!directional.animation)
        {
            continue;
        }
        result.directionalDefences.push_back(
            {
                directional.direction,
                buildAlternateClip(*directional.animation, tilesets),
                directional.flipHorizontally,
            });
    }
    result.pawnJobVariants.reserve(
        definition.pawnJobVariants.size());
    for (const PawnJobAnimationSetAsset& variant :
         definition.pawnJobVariants)
    {
        if (!variant.idle)
        {
            continue;
        }
        PawnJobAnimationSetVisual visual;
        visual.job = variant.job;
        visual.idle = buildAlternateClip(*variant.idle, tilesets);
        if (variant.moving)
        {
            visual.moving = buildAlternateClip(
                *variant.moving,
                tilesets);
        }
        if (variant.interacting)
        {
            visual.interacting = buildAlternateClip(
                *variant.interacting,
                tilesets);
        }
        result.pawnJobVariants.push_back(visual);
    }
    result.pawnCargoVariants.reserve(
        definition.pawnCargoVariants.size());
    for (const PawnCargoAnimationAsset& variant :
         definition.pawnCargoVariants)
    {
        if (variant.moving)
        {
            result.pawnCargoVariants.push_back(
                {
                    variant.resource,
                    buildAlternateClip(*variant.moving, tilesets),
                });
        }
    }
    return result;
}

EntityVisualLayout buildEntityVisualLayout(
    const EntityAnimationDefinition& definition,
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

    const AsepriteAnimationMetadata* metadata =
        asepriteAnimationMetadata(idleAnimationId(definition));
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
    bool usesPawnJobAnimation = false;
    if (state.carriedResource &&
        state.motion == Animation::MotionState::Moving)
    {
        const auto cargo = std::find_if(
            visual.animation.pawnCargoVariants.begin(),
            visual.animation.pawnCargoVariants.end(),
            [&state](const PawnCargoAnimationVisual& candidate)
            {
                return candidate.resource == *state.carriedResource;
            });
        if (cargo != visual.animation.pawnCargoVariants.end())
        {
            usesPawnJobAnimation = true;
            clip = &cargo->moving;
        }
    }
    if (!usesPawnJobAnimation && state.pawnJob)
    {
        const auto variant = std::find_if(
            visual.animation.pawnJobVariants.begin(),
            visual.animation.pawnJobVariants.end(),
            [&state](const PawnJobAnimationSetVisual& candidate)
            {
                return candidate.job == *state.pawnJob;
            });
        if (variant != visual.animation.pawnJobVariants.end())
        {
            usesPawnJobAnimation = true;
            clip = &variant->idle;
            if (state.workSubPhase == WorkerSubPhase::Interacting &&
                variant->interacting)
            {
                clip = &*variant->interacting;
                elapsed = state.workerElapsed;
            }
            else if (state.workSubPhase == WorkerSubPhase::Recovering)
            {
                // Recovery (today butcher/sheep): brief pause between strikes.
                // Take the job-specific idle clip from the worker timer so it
                // flashes fresh from frame one each strike instead of looping
                // on the global motion clock.
                elapsed = state.workerElapsed;
            }
            else if (state.motion == Animation::MotionState::Moving &&
                     variant->moving)
            {
                clip = &*variant->moving;
            }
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
            const bool useSecondary =
                state.actionVariant > 0 &&
                visual.animation.attackingSecondary.has_value();
            clip = useSecondary
                       ? &*visual.animation.attackingSecondary
                       : &*visual.animation.attacking;
            flipHorizontally =
                state.actionFacing ==
                HorizontalFacing::Left;
            elapsed = state.actionElapsed;
        }
    }
    else if (state.action == ActionState::Defending)
    {
        const auto directional = std::find_if(
            visual.animation.directionalDefences.begin(),
            visual.animation.directionalDefences.end(),
            [&state](const DirectionalAnimationClipVisual& candidate)
            {
                return candidate.direction == state.actionDirection;
            });
        if (directional != visual.animation.directionalDefences.end())
        {
            clip = &directional->clip;
            flipHorizontally = directional->flipHorizontally;
            elapsed = state.actionElapsed;
        }
        else if (visual.animation.defending)
        {
            clip = &*visual.animation.defending;
            flipHorizontally =
                state.actionFacing == HorizontalFacing::Left;
            elapsed = state.actionElapsed;
        }
    }
    else if (!usesPawnJobAnimation &&
        state.motion == Animation::MotionState::Moving &&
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
