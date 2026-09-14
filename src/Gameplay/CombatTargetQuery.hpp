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
