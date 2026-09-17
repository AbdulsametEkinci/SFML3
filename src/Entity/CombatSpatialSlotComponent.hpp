#pragma once

#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstdint>

enum class CombatSpatialSlotKind
{
    None,
    Engagement,
    Guard,
};

// Persistent spatial assignment for one strategic order. The slot identity is
// leased; its world position may translate with the target without selecting a
// different side every simulation tick.
struct CombatSpatialSlotComponent
{
    std::uint64_t ownerOrderId = 0;
    CombatSpatialSlotKind kind = CombatSpatialSlotKind::None;
    EntityId target;
    std::uint32_t ordinal = 0;
    std::uint32_t retryOffset = 0;
    sf::Vector2f position;
    // Optional navigation/arrival region around position. It is a tactical
    // reservation only and never becomes a physics collider.
    sf::Vector2f arrivalRadii;
    float arrivalRadius = 0.0f;
    sf::Vector2f escortOffset;
    int level = 0;
    // Moving Guard alternates between synchronized local cohesion and an
    // independent route-following recovery when the actor becomes detached.
    bool escortFollowing = false;
    bool escortOffsetAssigned = false;
    bool assigned = false;
};
