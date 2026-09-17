#pragma once

#include "../Entity/AttackComponent.hpp"
#include "../Entity/InteractionArea.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <SFML/Graphics/Rect.hpp>

#include <optional>

class CollisionWorld;

namespace Gameplay
{
// Immutable description of the incoming combat body at query time. Unit
// targets use Interaction_Range; buildings use Attackable_Range.
struct CombatTargetSnapshot
{
    EntityId id;
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f entityPosition;
    sf::Vector2f hitPosition;
    sf::FloatRect bounds;
    int level = 0;
    const InteractionArea* area = nullptr;
    HorizontalFacing facing = HorizontalFacing::Right;
};

// Missing faction data is treated as neutral/legacy and remains targetable;
// two authored player factions are hostile only when their colors differ.
[[nodiscard]] bool areHostile(
    EntityId first,
    EntityId second,
    const ComponentRegistry& components);

[[nodiscard]] bool attackDepthMatches(
    int attackerDepth,
    int targetDepth,
    const AttackTargetProfile& profile);

[[nodiscard]] std::optional<CombatTargetSnapshot> combatTargetSnapshot(
    EntityId target,
    const AttackTargetProfile& profile,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld);

// Predicts the authored attack orientation that ActionSystem will commit when
// aiming from actorPosition toward targetPosition.
[[nodiscard]] sf::Vector2f attackDirectionToward(
    const AttackProfile& attack,
    sf::Vector2f actorPosition,
    sf::Vector2f targetPosition);

// Authoritative direct-attack geometry query shared by tactical range checks,
// engagement-slot validation and AttackResolver. radiusScale below one is a
// deliberate safety margin for navigation destinations.
[[nodiscard]] bool attackAreaOverlapsTargetAt(
    const AttackProfile& attack,
    sf::Vector2f actorPosition,
    sf::Vector2f attackDirection,
    const CombatTargetSnapshot& target,
    float radiusScale = 1.0f);

// Explicit target wins when supplied. A targetless command acquires the
// nearest legal body intersecting the attack's circular/elliptical range.
[[nodiscard]] std::optional<CombatTargetSnapshot> acquireAttackTarget(
    EntityId attacker,
    std::optional<EntityId> preferredTarget,
    const AttackProfile& attack,
    const EntityRegistry& entities,
    const ComponentRegistry& components,
    const CollisionWorld& collisionWorld);
}
