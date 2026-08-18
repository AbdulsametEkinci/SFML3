#include "EntityAnimationCatalog.hpp"

#include <algorithm>
#include <cmath>

namespace
{
constexpr int warriorRunTilesetUid = 110002;
constexpr int warriorAttackTilesetUid = 110003;
constexpr int lancerRunTilesetUid = 110004;
constexpr int lancerDownAttackTilesetUid = 110005;
constexpr int lancerDownRightAttackTilesetUid = 110006;
constexpr int lancerRightAttackTilesetUid = 110007;
constexpr int lancerUpRightAttackTilesetUid = 110008;
constexpr int lancerUpAttackTilesetUid = 110009;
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

const Rendering::AlternateAnimationAsset warriorAttack{
    warriorAttackTilesetUid,
    "Warrior_Attack1",
    "Assets/Units/Blue_Units/Warrior/Warrior_Attack1.png",
    {768, 192},
    192,
    4,
    asepriteFrameDuration,
};

const Rendering::AlternateAnimationAsset lancerRun{
    lancerRunTilesetUid,
    "Lancer_Run",
    "Assets/Units/Blue_Units/Lancer/Lancer_Run.png",
    {1920, 320},
    320,
    6,
    asepriteFrameDuration,
};

const Rendering::AlternateAnimationAsset lancerDownAttack{
    lancerDownAttackTilesetUid,
    "Lancer_Down_Attack",
    "Assets/Units/Blue_Units/Lancer/Lancer_Down_Attack.png",
    {960, 320},
    320,
    3,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset lancerDownRightAttack{
    lancerDownRightAttackTilesetUid,
    "Lancer_DownRight_Attack",
    "Assets/Units/Blue_Units/Lancer/Lancer_DownRight_Attack.png",
    {960, 320},
    320,
    3,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset lancerRightAttack{
    lancerRightAttackTilesetUid,
    "Lancer_Right_Attack",
    "Assets/Units/Blue_Units/Lancer/Lancer_Right_Attack.png",
    {960, 320},
    320,
    3,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset lancerUpRightAttack{
    lancerUpRightAttackTilesetUid,
    "Lancer_UpRight_Attack",
    "Assets/Units/Blue_Units/Lancer/Lancer_UpRight_Attack.png",
    {960, 320},
    320,
    3,
    asepriteFrameDuration,
};
const Rendering::AlternateAnimationAsset lancerUpAttack{
    lancerUpAttackTilesetUid,
    "Lancer_Up_Attack",
    "Assets/Units/Blue_Units/Lancer/Lancer_Up_Attack.png",
    {960, 320},
    320,
    3,
    asepriteFrameDuration,
};

const Rendering::EntityAnimationDefinition staticDefinition{};
const Rendering::EntityAnimationDefinition heroDefinition{
    192,
    8,
    asepriteFrameDuration,
    &warriorRun,
    &warriorAttack,
};
const Rendering::EntityAnimationDefinition warriorDefinition{
    192,
    8,
    asepriteFrameDuration,
    &warriorRun,
    nullptr,
};
const Rendering::EntityAnimationDefinition lancerDefinition{
    320,
    12,
    asepriteFrameDuration,
    &lancerRun,
    nullptr,
    {
        {
            Animation::FacingDirection::Right,
            &lancerRightAttack,
            false,
        },
        {
            Animation::FacingDirection::DownRight,
            &lancerDownRightAttack,
            false,
        },
        {
            Animation::FacingDirection::Down,
            &lancerDownAttack,
            false,
        },
        {
            Animation::FacingDirection::DownLeft,
            &lancerDownRightAttack,
            true,
        },
        {
            Animation::FacingDirection::Left,
            &lancerRightAttack,
            true,
        },
        {
            Animation::FacingDirection::UpLeft,
            &lancerUpRightAttack,
            true,
        },
        {
            Animation::FacingDirection::Up,
            &lancerUpAttack,
            false,
        },
        {
            Animation::FacingDirection::UpRight,
            &lancerUpRightAttack,
            false,
        },
    },
};
const Rendering::EntityAnimationDefinition sheepDefinition{
    128,
    6,
    asepriteFrameDuration,
    nullptr,
    nullptr,
};
const Rendering::EntityAnimationDefinition treeDefinition{
    192,
    8,
    asepriteFrameDuration,
    nullptr,
    nullptr,
};
const Rendering::EntityAnimationDefinition bushDefinition{
    128,
    8,
    asepriteFrameDuration,
    nullptr,
    nullptr,
};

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
    return {
        resolveTilesetUid(animation, tilesets),
        animation.frameStride,
        animation.frameCount,
        animation.secondsPerFrame,
    };
}
}

namespace Rendering
{
const EntityAnimationDefinition& entityAnimationDefinition(EntityKind kind)
{
    switch (kind)
    {
    case EntityKind::Hero:
        return heroDefinition;
    case EntityKind::Warrior:
        return warriorDefinition;
    case EntityKind::Lancer:
        return lancerDefinition;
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
    sf::Vector2i defaultTextureSize,
    const std::vector<TilesetAsset>& tilesets)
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
    const int frameWidth = definition.idleFrameStride;
    const int frameHeight = defaultTextureSize.y;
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
    const Animation::Playback& playback) const
{
    const AnimationClipVisual* clip = &visual.animation.idle;
    float elapsed = playback.stateElapsed();
    bool flipHorizontally =
        playback.facing() == Animation::HorizontalFacing::Left;
    if (playback.actionState() == Animation::ActionState::Attacking)
    {
        const auto directional = std::find_if(
            visual.animation.directionalAttacks.begin(),
            visual.animation.directionalAttacks.end(),
            [&playback](const DirectionalAnimationClipVisual& candidate)
            {
                return candidate.direction == playback.actionDirection();
            });
        if (directional != visual.animation.directionalAttacks.end())
        {
            clip = &directional->clip;
            flipHorizontally = directional->flipHorizontally;
            elapsed = playback.actionElapsed();
        }
        else if (visual.animation.attacking)
        {
            clip = &*visual.animation.attacking;
            flipHorizontally =
                playback.actionFacing() ==
                Animation::HorizontalFacing::Left;
            elapsed = playback.actionElapsed();
        }
    }
    else if (playback.motionState() == Animation::MotionState::Moving &&
        visual.animation.moving)
    {
        clip = &*visual.animation.moving;
    }

    int frameIndex = 0;
    if (clip->frameCount > 1 && clip->secondsPerFrame > 0.0f)
    {
        frameIndex = static_cast<int>(std::floor(
            elapsed / clip->secondsPerFrame));
        frameIndex %= clip->frameCount;
    }

    sf::IntRect sourceRect = visual.sourceRect;
    sourceRect.position.x += frameIndex * clip->frameStride;
    return {
        clip->tilesetUid,
        sourceRect,
        flipHorizontally,
    };
}
}
