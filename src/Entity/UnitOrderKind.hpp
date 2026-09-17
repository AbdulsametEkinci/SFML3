#pragma once

enum class UnitOrderKind
{
    AttackTarget,
    GuardTarget,
    MoveToPosition,
};

// Explicit orders preserve the entity chosen by the player. Autonomous orders
// treat their target as a strategic objective and may acquire a local opponent.
enum class UnitOrderTargetPolicy
{
    // The target remains locked for the complete order.
    Explicit,
    // The clicked target is locked until defeated; surviving units then keep
    // the same Attack order and acquire nearby opponents autonomously.
    FocusThenAutonomous,
    Autonomous,
};
