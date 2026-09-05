#pragma once

#include "FacingComponent.hpp"

#include <algorithm>

enum class ActionState
{
    None,
    Attacking,
};

// Gameplay-owned action lifecycle. Animation samples this state but does not
// decide when an action starts, locks movement, or completes.
class ActionComponent
{
public:
    // Whether a new attack can begin right now. Mirrors the acceptance
    // guards inside startAttack.
    [[nodiscard]] bool canStartAttack(float duration) const
    {
        return duration > 0.0f && m_state == ActionState::None;
    }

    [[nodiscard]] bool startAttack(
        float duration,
        float impactFraction,
        HorizontalFacing facing,
        FacingDirection direction,
        int variantCount);
    void update(float dt);

    // True once when the attack reaches its impact time (the blow visually
    // connecting mid-swing). Consuming clears the latch; a combat system uses
    // it to emit hit feedback before the authoritative damage resolves.
    [[nodiscard]] bool consumeAttackImpact();

    // True once after an attack's duration elapses (the attack "animation"
    // finished). Consuming clears the latch; it is meant for a combat system
    // to apply the attack's effects at impact time rather than at start time.
    [[nodiscard]] bool consumeAttackFinished();

    [[nodiscard]] ActionState state() const;
    [[nodiscard]] float elapsed() const;
    [[nodiscard]] HorizontalFacing facing() const;
    [[nodiscard]] FacingDirection direction() const;
    // Which attack variant this swing plays (0 = primary, 1 = secondary).
    // The variant is chosen per attack at startAttack time so animation and
    // audio can pair the same clip onto the same swing.
    [[nodiscard]] int attackVariant() const;

private:
    ActionState m_state = ActionState::None;
    float m_elapsed = 0.0f;
    float m_duration = 0.0f;
    float m_impactTime = 0.0f;
    bool m_attackImpacted = false;
    bool m_attackFinished = false;
    HorizontalFacing m_facing = HorizontalFacing::Right;
    FacingDirection m_direction = FacingDirection::Right;
    int m_attackCount = 0;
    int m_attackVariant = 0;
};
