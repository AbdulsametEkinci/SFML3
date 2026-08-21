#pragma once

#include "AsepriteAnimationValidation.hpp"
#include "../Entity/EntityKind.hpp"
#include "../Entity/FacingComponent.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../World/EntityId.hpp"
#include "../World/WorldGeometry.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Rendering
{
struct TilesetAsset
{
    int uid = -1;
    std::string identifier;
    std::string path;
    sf::Vector2i pixelSize;
};

struct AnimationClipVisual
{
    int tilesetUid = -1;
    int frameStride = 0;
    int frameCount = 1;
    float secondsPerFrame = 0.0f;
    std::vector<float> frameDurations;
};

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

struct DirectionalAnimationClipVisual
{
    FacingDirection direction = FacingDirection::Right;
    AnimationClipVisual clip;
    bool flipHorizontally = false;
};

struct PawnJobAnimationClipVisual
{
    PawnJob job = PawnJob::Unassigned;
    AnimationClipVisual clip;
};

struct EntityAnimationVisual
{
    AnimationClipVisual idle;
    std::optional<AnimationClipVisual> moving;
    std::optional<AnimationClipVisual> attacking;
    std::vector<DirectionalAnimationClipVisual> directionalAttacks;
    std::vector<PawnJobAnimationClipVisual> pawnIdleVariants;
};

struct TerrainTileVisual
{
    int level = 0;
    int tilesetUid = -1;
    sf::IntRect sourceRect;
    sf::Vector2f position;
    bool wall = false;
    std::size_t stableOrder = 0;
    std::optional<AnimationClipVisual> animation;
};

struct EntityVisual
{
    EntityId entityId;
    EntityKind kind = EntityKind::Unknown;
    int tilesetUid = -1;
    sf::IntRect sourceRect;
    sf::Vector2f displaySize;
    sf::Vector2f pivot;
    sf::IntRect partitionRect;
    std::size_t stableOrder = 0;
    EntityAnimationVisual animation;
};

// Presentation-only ramp data. Collision and traversal consume
// RampTraversalGeometry from MapRuntime instead.
struct RenderRampGeometry
{
    RampId id;
    int lowerLevel = 0;
    RampDirection direction = RampDirection::Right;
    sf::Vector2f renderPivot;
    LineSegment upperSide;
    LineSegment lowerSide;
    LineSegment lowerPortal;
    LineSegment upperPortal;
    LineSegment collisionLevelBoundary;
    LineSegment backBarrier;
    LineSegment frontBarrier;
    std::vector<sf::Vector2f> renderOcclusionMask;
    std::vector<GridCell> protectedUpperCells;
};

struct OnRampTileGroup
{
    RampId rampId;
    std::vector<TerrainTileVisual> tiles;
};

struct RenderScene
{
    int pixelWidth = 0;
    int pixelHeight = 0;
    std::vector<TilesetAsset> tilesets;
    std::vector<TerrainTileVisual> tiles;
    std::vector<EntityVisual> entities;
    std::vector<RenderRampGeometry> ramps;
    std::vector<OnRampTileGroup> onRampTileGroups;

    [[nodiscard]] const EntityVisual* findEntity(EntityId entityId) const;
    [[nodiscard]] const EntityVisual* resolveEntityVisual(
        EntityId entityId,
        EntityKind fallbackKind) const;
    [[nodiscard]] const RenderRampGeometry* findRamp(
        RampId rampId) const;
    [[nodiscard]] const OnRampTileGroup* findOnRampTiles(
        RampId rampId) const;
};

}
