#pragma once

#include "../Entity/ActionComponent.hpp"
#include "../Entity/AnimationPlayback.hpp"
#include "../Entity/AttackComponent.hpp"
#include "../Entity/BuildingComponent.hpp"
#include "../Entity/CollisionComponent.hpp"
#include "../Entity/InteractionArea.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/ResourceSourceComponent.hpp"
#include "../Entity/WorkerComponent.hpp"
#include "../World/EntityId.hpp"
#include "../World/RampId.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>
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
    std::optional<WorkerPhase> workerPhase;
    float workerElapsed = 0.0f;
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
    sf::Color tint = sf::Color::White;
    VisualTransform visualTransform;
};

struct RenderSnapshot
{
    std::vector<RenderEntityState> entities;
};

struct WorldUiBuildingState
{
    bool constructed = true;
    sf::FloatRect placementBounds;
};

struct WorldUiEntityState
{
    EntityId id;
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
    std::optional<float> normalizedHealth;
    std::optional<WorldUiBuildingState> building;
    std::optional<PawnJob> pawnJob;
    std::optional<ResourceSourceState> resourceState;
    bool selected = false;
    bool showPawnTools = false;
    bool showBuildingMenu = false;
};

struct BuildingPlacementPreviewState
{
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
    sf::FloatRect placementBoundsFromPivot;
    int gridSize = 0;
    bool canBuild = true;
};

struct WorldUiViewModel
{
    std::vector<WorldUiEntityState> entities;
    std::optional<BuildingPlacementPreviewState> buildingPlacement;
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

struct WorldSnapshot
{
    RenderSnapshot render;
    WorldUiViewModel worldUi;
    WorldDebugSnapshot debug;
    CameraTarget camera;
    ResourceStockpileState resources;
};
}
