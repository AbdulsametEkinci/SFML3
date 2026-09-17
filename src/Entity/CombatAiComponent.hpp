#pragma once

#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstdint>

enum class CombatTacticalMode
{
    Idle,
    FollowAnchor,
    ApproachTarget,
    AttackTarget,
    HoldPosition,
    DefendAgainstThreat,
    EvadeThreat,
    KiteRetreat,
};

// Per-entity tactical memory only. Decision rules, target scoring and command
// execution remain in systems.
struct CombatAiComponent
{
    EntityId target;
    EntityId threat;
    std::uint64_t observedOrderId = 0;
    CombatTacticalMode mode = CombatTacticalMode::Idle;
    sf::Vector2f committedDestination;
    float destinationLockRemaining = 0.0f;
    float targetSearchRemaining = 0.0f;
    float attackRangeGraceRemaining = 0.0f;
    float defenceHoldRemaining = 0.0f;
    float evadeRemaining = 0.0f;
    std::uint32_t decisionSequence = 0;
    std::uint32_t observedProjectileThreatId = 0;
    bool projectileDefenceAccepted = false;
    bool defenceFromProjectile = false;
    bool primaryTargetResolved = false;
    // A Guard order keeps clearing the local combat pocket once contact has
    // started. Order replacement resets the component and therefore cancels
    // this latch without coupling combat behavior to selection/input code.
    bool guardEngaged = false;
};
