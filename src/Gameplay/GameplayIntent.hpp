#pragma once

#include "../World/EntityId.hpp"
#include "../Entity/BuildingArchetype.hpp"
#include "../Entity/PawnComponent.hpp"

#include <SFML/System/Vector2.hpp>

#include <optional>
#include <variant>
#include <vector>

namespace Gameplay
{
// Intents describe requested gameplay outcomes. They contain no execution
// behavior and no entity pointers; systems decide whether each request is
// currently legal.
struct MoveIntent
{
    EntityId actor;
    sf::Vector2f direction;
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
