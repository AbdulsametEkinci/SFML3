#pragma once

#include "../Entity/EntityKind.hpp"
#include "../Entity/FactionComponent.hpp"
#include "../Entity/FacingComponent.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/ResourceSourceComponent.hpp"
#include "../Presentation/HitReactionCatalog.hpp"
#include "../UI/EntityUiChild.hpp"
#include "../UI/UiSkinRegistry.hpp"
#include "../UI/WorldUiControl.hpp"
#include "../World/EntityId.hpp"
#include "../World/WorldGeometry.hpp"
#include "SpritePartitionProfile.hpp"
#include "RenderEffectProfile.hpp"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace UI
{
class UiAssets;
struct UiRenderers;
}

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

struct DirectionalAnimationClipVisual
{
    FacingDirection direction = FacingDirection::Right;
    AnimationClipVisual clip;
    bool flipHorizontally = false;
};

struct PawnJobAnimationSetVisual
{
    PawnJob job = PawnJob::Unassigned;
    AnimationClipVisual idle;
    std::optional<AnimationClipVisual> moving;
    std::optional<AnimationClipVisual> interacting;
};

struct PawnCargoAnimationVisual
{
    ResourceKind resource = ResourceKind::Wood;
    AnimationClipVisual moving;
};

struct EntityAnimationVisual
{
    AnimationClipVisual idle;
    std::optional<AnimationClipVisual> moving;
    std::optional<AnimationClipVisual> attacking;
    std::optional<AnimationClipVisual> attackingSecondary;
    std::optional<AnimationClipVisual> defending;
    std::vector<DirectionalAnimationClipVisual> directionalAttacks;
    std::vector<DirectionalAnimationClipVisual> directionalDefences;
    std::vector<PawnJobAnimationSetVisual> pawnJobVariants;
    std::vector<PawnCargoAnimationVisual> pawnCargoVariants;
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
    SpritePartitionProfile spritePartition;
    // UI children anchored to this entity (health bar, tool palette, etc.).
    // Drawn immediately after the entity sprite in the same depth layer.
    std::vector<std::unique_ptr<UI::EntityUiChild>> uiChildren;
    // Tappable rectangular regions anchored to this entity (tool slots, build
    // choices, selection area) — the Unity Collider/Button analogue. Hit
    // testing resolves these into WorldUiActions.
    std::vector<std::unique_ptr<UI::WorldUiControl>> uiControls;
};

struct ResourceEntityVisual
{
    EntityKind kind = EntityKind::Unknown;
    ResourceSourceState state = ResourceSourceState::Available;
    EntityVisual visual;
};

struct ProjectileVisual
{
    int tilesetUid = -1;
    sf::IntRect sourceRect;
    sf::Vector2f displaySize;
    std::size_t stableOrder = 0;
};

struct FactionTilesetVariant
{
    int baseTilesetUid = -1;
    PlayerColor color = PlayerColor::Blue;
    int variantTilesetUid = -1;
};

struct EntityHitReactionProfile
{
    EntityKind kind = EntityKind::Unknown;
    Presentation::HitReactionStyle style =
        Presentation::HitReactionStyle::None;
};

struct EntityPlacementCursorProfile
{
    EntityKind kind = EntityKind::Unknown;
    UI::SkinId skin = UI::SkinId::Cursor04;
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
    sf::FloatRect upperLevelPromotionMask;
};

struct RenderScene
{
    int pixelWidth = 0;
    int pixelHeight = 0;
    std::vector<TilesetAsset> tilesets;
    std::vector<TerrainTileVisual> tiles;
    // Instance-independent visuals authored in LDtk entity definitions.
    // Runtime-spawned entities resolve these without requiring a dummy level
    // instance of the same kind.
    std::vector<EntityVisual> entityPrototypes;
    std::vector<EntityVisual> entities;
    std::vector<ResourceEntityVisual> resourceVisuals;
    std::vector<FactionTilesetVariant> factionTilesetVariants;
    std::vector<EntityHitReactionProfile> hitReactionProfiles;
    std::vector<EntityPlacementCursorProfile> placementCursorProfiles;
    // Presentation-only runtime effect prefabs (for example the dust on unit
    // defeat). They have no gameplay entity and are drawn from
    // Presentation::RenderSnapshot::effects.
    std::vector<EntityVisual> dustEffects;
    std::vector<DustEffectDefinition> dustDefinitions;
    float deathEffectDuration = 1.0f;
    float dyingUnitFadeTime = 0.6f;
    sf::Vector2f dustOverlayOffset{16.0f, 16.0f};
    std::optional<ProjectileVisual> arrowProjectile;
    std::vector<RenderRampGeometry> ramps;

    // UI resources shared by entity UI children during rendering.
    // Owned by WorldUiRenderer; RenderScene holds non-owning pointers.
    const UI::UiAssets* uiAssets = nullptr;
    const UI::UiRenderers* uiRenderers = nullptr;
    const sf::Font* uiFont = nullptr;

    [[nodiscard]] const EntityVisual* findDustVisual() const;
    // One-based convenience: 1 = main (Dust02), 2 = overlay (Dust01).
    [[nodiscard]] const EntityVisual* findDustOverlayVisual() const;
    [[nodiscard]] const EntityVisual* findEntity(EntityId entityId) const;
    [[nodiscard]] const EntityVisual* resolveEntityVisual(
        EntityId entityId,
        EntityKind fallbackKind,
        std::optional<ResourceSourceState> resourceState =
            std::nullopt) const;
    [[nodiscard]] int resolveFactionTileset(
        int baseTilesetUid,
        std::optional<PlayerColor> color) const;
    [[nodiscard]] const RenderRampGeometry* findRamp(
        RampId rampId) const;
};

}
