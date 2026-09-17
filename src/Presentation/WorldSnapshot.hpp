#pragma once

#include "../Entity/ActionComponent.hpp"
#include "../Entity/AnimationPlayback.hpp"
#include "../Entity/AttackComponent.hpp"
#include "../Entity/BuildingComponent.hpp"
#include "../Entity/CollisionComponent.hpp"
#include "../Entity/FactionComponent.hpp"
#include "../Entity/InteractionArea.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/ResourceSourceComponent.hpp"
#include "../Entity/WorkerComponent.hpp"
#include "../World/EntityId.hpp"
#include "../World/RampId.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>
#include <cstdint>
#include <vector>

namespace Presentation
{
struct VisualTransform
{
    sf::Vector2f offset;
    sf::Vector2f scale{1.0f, 1.0f};
    float rotationDegrees = 0.0f;
};

struct RenderAnimationState
{
    Animation::MotionState motion = Animation::MotionState::Idle;
    float motionElapsed = 0.0f;
    HorizontalFacing horizontalFacing = HorizontalFacing::Right;
    FacingDirection facingDirection = FacingDirection::Right;
    ActionState action = ActionState::None;
    float actionElapsed = 0.0f;
    HorizontalFacing actionFacing = HorizontalFacing::Right;
    FacingDirection actionDirection = FacingDirection::Right;
    std::optional<PawnJob> pawnJob;
    // Set only while a full inventory is being delivered to a Castle.
    std::optional<ResourceKind> carriedResource;
    std::optional<WorkerSubPhase> workSubPhase;
    float workerElapsed = 0.0f;
    // Which attack clip variant this swing plays (0 = primary, 1 = secondary).
    // Decided by gameplay (ActionComponent) so animation and audio agree.
    int actionVariant = 0;
};

struct RenderEntityState
{
    EntityId id;
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
    int level = 0;
    std::optional<RampId> activeRampId;
    RenderAnimationState animation;
    std::optional<ResourceSourceState> resourceState;
    float opacity = 1.0f;
    std::optional<float> constructionProgress;
    float constructionGhostOpacity = 0.3f;
    sf::Color tint = sf::Color::White;
    VisualTransform visualTransform;
    // Optional presentation relation: draw-order uses the host slice on the
    // entity's render level without changing this entity's world position.
    std::optional<EntityId> renderPivotHost;

    // Entity UI child context (health, selection, menu visibility). Populated
    // by the snapshot builder so the render planner can build UiChildContext.
    std::optional<float> normalizedHealth;
    bool isUnconstructedBuilding = false;
    bool showPawnTools = false;
    bool showBuildingMenu = false;
    bool selected = false;
    std::optional<PlayerColor> factionColor;
};

// A presentation-only, id-less effect (for example a dust puff on defeat or
// the brief fade-out of a fallen unit). It is not a world entity: gameplay,
// UI, and debug layers ignore it.
//
// Dust02 is the centered puff that starts immediately. Dust01 starts two
// frames (0.2 s) later, offset +16 px on each axis, so both end at the same
// time and Dust01 does not cover the opening of Dust02.
enum class EffectType
{
    Dust02,
    Dust01,
    DyingUnit,
};

struct EffectParticleState
{
    EffectType type = EffectType::Dust02;
    EntityId sourceId;
    EntityKind sourceKind = EntityKind::Unknown;
    sf::Vector2f position;
    int level = 0;
    float elapsed = 0.0f;
    std::optional<PlayerColor> factionColor;
};

// World-space input for a textureless trail ribbon. Producers decide the
// sampled path, width curve, and color gradient; rendering only turns the
// points into geometry. Separate ribbons can be used as visible dashes.
struct TrailPointState
{
    sf::Vector2f position;
    float width = 0.0f;
    sf::Color color = sf::Color::White;
};

struct TrailRibbonState
{
    std::vector<TrailPointState> points;
    float sortY = 0.0f;
    int level = 0;
};

struct RenderSnapshot
{
    std::vector<RenderEntityState> entities;
    std::vector<EffectParticleState> effects;
    struct ArrowProjectileState
    {
        sf::Vector2f position;
        float rotationDegrees = 0.0f;
        float sortY = 0.0f;
        int level = 0;
        float embedProgress = 0.0f;
        float opacity = 1.0f;
    };
    std::vector<TrailRibbonState> trails;
    std::vector<ArrowProjectileState> arrows;
};

struct BuildingPlacementPreviewState
{
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
    sf::FloatRect placementBoundsFromPivot;
    int gridSize = 0;
    bool canBuild = true;
};

struct DebugAttackState
{
    AttackProfile profile;
    sf::Vector2f direction;
};

struct DebugEntityState
{
    EntityId id;
    sf::Vector2f position;
    HorizontalFacing horizontalFacing = HorizontalFacing::Right;
    CollisionComponent collision;
    std::optional<InteractionArea> interaction;
    std::optional<EllipseCollider> interactRange;
    std::optional<InteractionArea> attackRange;
    std::optional<RampId> activeRampId;
    std::optional<DebugAttackState> attack;
};

struct WorldDebugSnapshot
{
    std::vector<DebugEntityState> entities;
};

struct CameraTarget
{
    sf::Vector2f position;
};

struct ResourceStockpileState
{
    int wood = 0;
    int meat = 0;
    int gold = 0;
};

struct ResourceDepositPopupState
{
    EntityId worker;
    ResourceKind kind = ResourceKind::Wood;
    int amount = 0;
    sf::Vector2f position;
    float elapsed = 0.0f;
};

struct ArmyRosterEntryState
{
    EntityId entity;
    EntityKind kind = EntityKind::Unknown;
    bool selected = false;
};

struct WorldSnapshot
{
    RenderSnapshot render;
    std::optional<BuildingPlacementPreviewState> buildingPlacement;
    WorldDebugSnapshot debug;
    CameraTarget camera;
    ResourceStockpileState resources;
    std::vector<ResourceDepositPopupState> resourceDepositPopups;
    std::vector<ArmyRosterEntryState> armyRoster;
};
}
