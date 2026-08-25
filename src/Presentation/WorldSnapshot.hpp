#pragma once

#include "../Entity/ActionComponent.hpp"
#include "../Entity/AnimationPlayback.hpp"
#include "../Entity/AttackComponent.hpp"
#include "../Entity/BuildingComponent.hpp"
#include "../Entity/CollisionComponent.hpp"
#include "../Entity/InteractionArea.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../World/EntityId.hpp"
#include "../World/RampId.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>
#include <vector>

namespace Presentation
{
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
};

struct RenderEntityState
{
    EntityId id;
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
    int level = 0;
    std::optional<RampId> activeRampId;
    RenderAnimationState animation;
    float opacity = 1.0f;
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
    CollisionComponent collision;
    std::optional<InteractionArea> interaction;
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

struct WorldSnapshot
{
    RenderSnapshot render;
    WorldUiViewModel worldUi;
    WorldDebugSnapshot debug;
    CameraTarget camera;
};
}
