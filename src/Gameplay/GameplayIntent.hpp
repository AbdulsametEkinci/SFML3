#pragma once

#include "../World/EntityId.hpp"
#include "../Entity/BuildingArchetype.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/UnitOrderKind.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>
#include <variant>
#include <vector>

namespace Gameplay
{
enum class MoveIntentAuthority
{
    Unspecified = 0,
    ScriptedRoute = 10,
    PlayerControl = 20,
    WorkerOrder = 30,
    CombatOrder = 40,
};

// Intents describe requested gameplay outcomes. They contain no execution
// behavior and no entity pointers; systems decide whether each request is
// currently legal.
struct MoveIntent
{
    EntityId actor;
    sf::Vector2f direction;
    // Tactical catch-up/kite policy may temporarily scale authored movement
    // speed. Movement remains the sole place that turns it into velocity.
    float speedMultiplier = 1.0f;
    // Movement arbitration is explicit. Producer call order must not silently
    // decide which subsystem owns an actor this frame.
    MoveIntentAuthority authority = MoveIntentAuthority::Unspecified;
};

// A directed combat command: the actor initiates an attack toward a target, in
// an (optional) direction. The target is the command's payload so the attack
// is independent of either entity but records who attacked whom. When no
// target is given the resolver sweeps the attack area and hits whatever is in
// range.
struct AttackIntent
{
    EntityId actor;
    std::optional<EntityId> target;
    std::optional<sf::Vector2f> direction;
};

struct LevelOverrideIntent
{
    EntityId actor;
    int level = 0;
};

struct SetDefenceIntent
{
    EntityId actor;
    bool active = false;
    std::optional<sf::Vector2f> direction;
};

enum class ArmySelectionOperation
{
    Replace,
    Toggle,
    ReplaceKind,
    AddKind,
};

struct SelectArmyUnitsIntent
{
    EntityId exemplar;
    ArmySelectionOperation operation = ArmySelectionOperation::Replace;
};

// One immutable command packet captures the selected ids at click time. The
// UnitOrderSystem validates every actor and expands the command into persistent
// data components; UI never starts movement, defence, or attacks directly.
struct IssueUnitOrderIntent
{
    std::vector<EntityId> actors;
    UnitOrderKind order = UnitOrderKind::AttackTarget;
    EntityId target;
    // Authored/AI orders may limit autonomous engagement. Player-issued
    // direct orders leave this empty and therefore pursue their chosen target.
    std::optional<float> engagementRadius;
    UnitOrderTargetPolicy targetPolicy = UnitOrderTargetPolicy::Explicit;
};

// A ground command is position-owned rather than disguised as an entity
// command. UnitOrderSystem validates the captured actors and assigns their
// stable formation destinations.
struct IssueUnitMoveOrderIntent
{
    std::vector<EntityId> actors;
    sf::Vector2f destination;
    int destinationLevel = 0;
};

struct InteractIntent
{
    EntityId actor;
};

struct AdvanceDialogueIntent
{
    EntityId actor;
    EntityId speaker;
};

struct SelectDialogueChoiceIntent
{
    EntityId actor;
    EntityId speaker;
    std::size_t choiceIndex = 0;
};

struct CloseDialogueIntent
{
    EntityId actor;
    EntityId speaker;
};

struct SelectEntityIntent
{
    EntityId entity;
};

struct AssignPawnJobIntent
{
    EntityId pawn;
    PawnJob job = PawnJob::Unassigned;
};

struct OpenBuildingCatalogIntent
{
    EntityId builder;
};

struct ChooseBuildingIntent
{
    EntityId builder;
    BuildingArchetype archetype = BuildingArchetype::House;
};

struct MoveBuildingPlacementIntent
{
    sf::Vector2f worldPosition;
};

struct ConfirmBuildingPlacementIntent
{
    sf::Vector2f worldPosition;
};

struct CancelBuildingPlacementIntent
{
};

// One authoritative resource-work impact emitted by the worker FSM at the
// authored animation hit time. It is a transient command, not a persistent
// assignment and not an economy deposit.
struct ResourceHitIntent
{
    EntityId worker;
    EntityId source;
};

using Intent = std::variant<
    MoveIntent,
    AttackIntent,
    SetDefenceIntent,
    SelectArmyUnitsIntent,
    IssueUnitOrderIntent,
    IssueUnitMoveOrderIntent,
    InteractIntent,
    AdvanceDialogueIntent,
    SelectDialogueChoiceIntent,
    CloseDialogueIntent,
    LevelOverrideIntent,
    SelectEntityIntent,
    AssignPawnJobIntent,
    OpenBuildingCatalogIntent,
    ChooseBuildingIntent,
    MoveBuildingPlacementIntent,
    ConfirmBuildingPlacementIntent,
    CancelBuildingPlacementIntent,
    ResourceHitIntent>;
using IntentBuffer = std::vector<Intent>;
}
