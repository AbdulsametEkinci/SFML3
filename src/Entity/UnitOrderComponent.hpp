#pragma once

#include "UnitOrderKind.hpp"
#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>

// Persistent, data-only order assigned to one combat unit. Units that receive
// one command share orderId, while roleSlotIndex remains stable for the life
// of that order. Tactical systems may choose transient targets and actions,
// but they never change the player's strategic order.
struct UnitOrderComponent
{
    std::uint64_t orderId = 0;
    UnitOrderKind kind = UnitOrderKind::AttackTarget;
    EntityId target;
    sf::Vector2f lastKnownTargetPosition;
    int lastKnownTargetLevel = 0;
    std::size_t roleSlotIndex = 0;
    std::size_t roleSlotCount = 1;
    // Empty means a direct order. A value constrains autonomous acquisition
    // and pursuit to the actor's local area.
    std::optional<float> engagementRadius;
    UnitOrderTargetPolicy targetPolicy = UnitOrderTargetPolicy::Explicit;
    // Position orders deliberately carry no target EntityId. The clicked
    // objective and the actor's immutable formation slot remain distinct so
    // local fallback never deforms the rest of the group.
    sf::Vector2f moveDestinationPosition;
    int moveDestinationLevel = 0;
    sf::Vector2f moveFormationPosition;
    sf::Vector2f assignedMovePosition;
    std::uint8_t moveFallbackIndex = 0;
};
