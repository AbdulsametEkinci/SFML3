#pragma once

#include "RenderScene.hpp"
#include "../Presentation/WorldSnapshot.hpp"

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
    int idleFrameStride = 0;
    int idleFrameCount = 1;
    float idleSecondsPerFrame = 0.0f;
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
    sf::Vector2i defaultTextureSize,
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
