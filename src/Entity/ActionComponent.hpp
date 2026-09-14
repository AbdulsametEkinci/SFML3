#pragma once

#include "FacingComponent.hpp"
#include "../World/EntityId.hpp"

#include <algorithm>
#include <optional>

enum class ActionState
{
    None,
    Attacking,
    Defending,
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
        return duration > 0.0f &&
               m_state == ActionState::None &&
               m_attackIntervalRemaining <= 0.0f;
    }

    [[nodiscard]] bool startAttack(
        float duration,
        float minimumInterval,
        float impactFraction,
        HorizontalFacing facing,
        FacingDirection direction,
        int variantCount,
        std::optional<EntityId> target = std::nullopt);
    [[nodiscard]] bool startDefence(
        HorizontalFacing facing,
        FacingDirection direction);
    void updateDefenceFacing(
        HorizontalFacing facing,
        FacingDirection direction);
    void stopDefence();
    void update(float dt);

    // True once when the attack reaches its impact time (the blow visually
    // connecting mid-swing). Consuming clears only the pending notification;
    // feedback and authoritative damage resolve together at this marker.
    [[nodiscard]] bool consumeAttackImpact();

    // True once after an attack's duration elapses (the attack "animation"
    // finished). This is lifecycle completion, not another damage marker.
    [[nodiscard]] bool consumeAttackFinished();

    [[nodiscard]] ActionState state() const;
    [[nodiscard]] float elapsed() const;
    [[nodiscard]] HorizontalFacing facing() const;
    [[nodiscard]] FacingDirection direction() const;
    [[nodiscard]] std::optional<EntityId> attackTarget() const;
    // Which attack variant this swing plays (0 = primary, 1 = secondary).
    // The variant is chosen per attack at startAttack time so animation and
    // audio can pair the same clip onto the same swing.
    [[nodiscard]] int attackVariant() const;

private:
    ActionState m_state = ActionState::None;
    float m_elapsed = 0.0f;
    float m_duration = 0.0f;
    float m_impactTime = 0.0f;
    float m_attackIntervalRemaining = 0.0f;
    bool m_attackImpacted = false;
    bool m_impactReached = false;
    bool m_attackFinished = false;
    HorizontalFacing m_facing = HorizontalFacing::Right;
    FacingDirection m_direction = FacingDirection::Right;
    int m_attackCount = 0;
    int m_attackVariant = 0;
    std::optional<EntityId> m_attackTarget;
};
