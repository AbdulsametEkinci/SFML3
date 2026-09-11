#pragma once

#include <algorithm>

enum class WorkerSubPhase { Idle, Interacting, Recovering };

struct WorkCycleProfile
{
    float duration = 0.0f;
    float impactTime = 0.0f;
    float recovery = 0.0f;
};

// Owns a single worker action clock. Knows no target, order, inventory or renderer.
class WorkCycle
{
public:
    [[nodiscard]] WorkerSubPhase phase() const { return m_phase; }
    [[nodiscard]] float elapsed() const { return m_elapsed; }
    [[nodiscard]] bool swinging() const
    {
        return m_active && m_phase == WorkerSubPhase::Interacting;
    }

    // At most one authoritative impact per call. Unconsumed time is retained
    // for the next cycle so the caller can resolve the impact before repeating.
    bool advance(const WorkCycleProfile& profile, float dt)
    {
        if (profile.duration <= 0.0f) { cancel(); return false; }
        float remaining = std::max(dt, 0.0f) + m_carry;
        m_carry = 0.0f;
        if (m_phase == WorkerSubPhase::Recovering)
        {
            const float step = std::min(remaining,
                std::max(m_profile.recovery - m_elapsed, 0.0f));
            m_elapsed += step;
            remaining -= step;
            if (m_elapsed + epsilon < m_profile.recovery) return false;
            m_active = false;
        }
        if (!m_active)
        {
            m_profile = profile;
            m_phase = WorkerSubPhase::Interacting;
            m_elapsed = 0.0f;
            m_impacted = false;
            m_active = true;
        }
        const float step = std::min(remaining,
            std::max(m_profile.duration - m_elapsed, 0.0f));
        m_elapsed += step;
        remaining -= step;
        const bool impact = !m_impacted && m_elapsed + epsilon >=
            std::clamp(m_profile.impactTime, 0.0f, m_profile.duration);
        m_impacted = m_impacted || impact;
        if (m_elapsed + epsilon >= m_profile.duration)
        {
            m_phase = m_profile.recovery > 0.0f
                ? WorkerSubPhase::Recovering : WorkerSubPhase::Interacting;
            m_active = m_profile.recovery > 0.0f;
            m_elapsed = 0.0f;
            m_carry = remaining;
        }
        return impact;
    }

    // Complete only the current swing, without another impact or recovery loop.
    void finish(float dt)
    {
        if (!swinging()) { cancel(); return; }
        m_elapsed += std::max(dt, 0.0f);
        if (m_elapsed + epsilon >= m_profile.duration) cancel();
    }

    void cancel() { *this = WorkCycle{}; }

private:
    static constexpr float epsilon = 0.00001f;
    WorkCycleProfile m_profile;
    WorkerSubPhase m_phase = WorkerSubPhase::Idle;
    float m_elapsed = 0.0f;
    float m_carry = 0.0f;
    bool m_active = false;
    bool m_impacted = false;
};
