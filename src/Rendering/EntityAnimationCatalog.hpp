#pragma once

#include "AsepriteAnimationValidation.hpp"
#include "RenderScene.hpp"
#include "../Presentation/WorldSnapshot.hpp"

namespace Rendering
{
struct AlternateAnimationAsset
{
    int tilesetUid = -1;
    const char* identifier = "";
    AsepriteAnimationId animationId = AsepriteAnimationId::None;
};

struct DirectionalAnimationAsset
{
    FacingDirection direction = FacingDirection::Right;
    const AlternateAnimationAsset* animation = nullptr;
    bool flipHorizontally = false;
};

struct PawnJobAnimationAsset
{
    PawnJob job = PawnJob::Unassigned;
    const AlternateAnimationAsset* animation = nullptr;
};

struct EntityAnimationDefinition
{
    AsepriteAnimationId idleAnimation = AsepriteAnimationId::None;
    const AlternateAnimationAsset* moving = nullptr;
    const AlternateAnimationAsset* attacking = nullptr;
    std::vector<DirectionalAnimationAsset> directionalAttacks;
    std::vector<PawnJobAnimationAsset> pawnIdleVariants;
};

struct EntityVisualLayout
{
    sf::IntRect frameSourceRect;
    sf::Vector2f displaySize;
    sf::Vector2f pivot;
    sf::IntRect partitionRect;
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
    const std::vector<TilesetAsset>& tilesets);

[[nodiscard]] EntityVisualLayout buildEntityVisualLayout(
    EntityKind kind,
    sf::IntRect authoredSourceRect,
    sf::Vector2f authoredDisplaySize,
    sf::Vector2f authoredPivot,
    sf::Vector2i defaultTextureSize);

class EntityAnimationSampler
{
public:
    [[nodiscard]] SampledEntityFrame sample(
        const EntityVisual& visual,
        const Presentation::RenderAnimationState& state) const;
};
}
