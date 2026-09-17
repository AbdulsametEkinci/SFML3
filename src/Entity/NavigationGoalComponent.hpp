#pragma once

#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

#include <cstdint>

// Semantic reason for locomotion. Navigation consumes this value only for
// ownership/debugging; combat policy remains the authority that chooses it.
enum class NavigationGoalKind
{
    None,
    AttackApproach,
    GuardSlot,
    Evade,
    Kite,
    LastKnownTarget,
    MoveOrder,
};

enum class NavigationGoalStatus
{
    Inactive,
    Pending,
    Moving,
    Arrived,
    Unreachable,
};

// Data-only hand-off between tactical policy and locomotion. Combat systems
// choose one destination; CombatNavigationSystem is the only combat movement
// producer and turns that destination into a MoveIntent.
struct NavigationGoalComponent
{
    std::uint64_t ownerOrderId = 0;
    std::uint32_t revision = 0;
    std::uint32_t resolvedRevision = 0;
    NavigationGoalKind kind = NavigationGoalKind::None;
    NavigationGoalStatus status = NavigationGoalStatus::Inactive;
    EntityId destination;
    sf::Vector2f position;
    int level = 0;
    float arrivalRadius = 1.0f;
    // When both axes are positive, arrival is evaluated against this ellipse
    // instead of arrivalRadius. This keeps area goals data-driven.
    sf::Vector2f arrivalRadii;
    // Moving targets can be tracked in coarser grid-cell increments so an
    // incremental A* search is not restarted by every few pixels of motion.
    int trackingCellStride = 1;
    float arrivalSlowdownDistance = 0.0f;
    float speedMultiplier = 1.0f;
    sf::Vector2f lastProgressPosition;
    float progressSampleElapsed = 0.0f;
    float stuckElapsed = 0.0f;
    bool observesProgress = false;
    bool active = false;
};
