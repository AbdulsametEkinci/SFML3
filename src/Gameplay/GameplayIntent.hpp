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

struct AttackIntent
{
    EntityId actor;
    std::optional<sf::Vector2f> direction;
};

struct BuildIntent
{
    EntityId actor;
};

struct LevelOverrideIntent
{
    EntityId actor;
    int level = 0;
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
    BuildIntent,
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
