#pragma once

#include "AsepriteAnimationValidation.hpp"
#include "RenderScene.hpp"
#include "../Presentation/WorldSnapshot.hpp"

#include <optional>
#include <string>

namespace Rendering
{
struct ExportedSpriteStripAsset
{
    std::string texturePath;
    sf::Vector2i frameSize;
    int frameCount = 1;
    float secondsPerFrame = 0.0f;
};

struct AlternateAnimationAsset
{
    int tilesetUid = -1;
    std::string identifier;
    AsepriteAnimationId animationId = AsepriteAnimationId::None;
    std::optional<ExportedSpriteStripAsset> exportedStrip;
};

struct DirectionalAnimationAsset
{
    FacingDirection direction = FacingDirection::Right;
    std::optional<AlternateAnimationAsset> animation;
    bool flipHorizontally = false;
};

struct PawnJobAnimationSetAsset
{
    PawnJob job = PawnJob::Unassigned;
    std::optional<AlternateAnimationAsset> idle;
    std::optional<AlternateAnimationAsset> moving;
    std::optional<AlternateAnimationAsset> interacting;
};

struct PawnCargoAnimationAsset
{
    ResourceKind resource = ResourceKind::Wood;
    std::optional<AlternateAnimationAsset> moving;
};

// Simple horizontal sprite-strip metadata for content that does not need an
// Aseprite tag contract (for example an LDtk-authored decoration).
struct SpriteStripAnimationAsset
{
    int frameStride = 0;
    int frameCount = 1;
    float secondsPerFrame = 0.0f;
};

struct EntityAnimationDefinition
{
    AsepriteAnimationId idleAnimation = AsepriteAnimationId::None;
    std::optional<AlternateAnimationAsset> moving;
    std::optional<AlternateAnimationAsset> attacking;
    std::optional<AlternateAnimationAsset> attackingSecondary;
    std::optional<AlternateAnimationAsset> defending;
    std::vector<DirectionalAnimationAsset> directionalAttacks;
    std::vector<DirectionalAnimationAsset> directionalDefences;
    std::vector<PawnJobAnimationSetAsset> pawnJobVariants;
    std::vector<PawnCargoAnimationAsset> pawnCargoVariants;
    std::optional<AlternateAnimationAsset> idleAsset;
    std::optional<SpriteStripAnimationAsset> idleSpriteStrip;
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

[[nodiscard]] EntityAnimationVisual buildEntityAnimationVisual(
    const EntityAnimationDefinition& definition,
    int defaultTilesetUid,
    const std::vector<TilesetAsset>& tilesets);

[[nodiscard]] EntityVisualLayout buildEntityVisualLayout(
    const EntityAnimationDefinition& definition,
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
