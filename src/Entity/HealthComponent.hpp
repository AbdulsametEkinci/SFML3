#pragma once

#include <algorithm>

struct HealthComponentDefinition
{
    float maximum = 1.0f;
};

class HealthComponent
{
public:
    explicit HealthComponent(float maximum, float current = -1.0f)
        : m_maximum(std::max(maximum, 0.0f)),
          m_current(
              current < 0.0f
                  ? m_maximum
                  : std::clamp(current, 0.0f, m_maximum))
    {
    }

    [[nodiscard]] float current() const
    {
        return m_current;
    }

    [[nodiscard]] float maximum() const
    {
        return m_maximum;
    }

    [[nodiscard]] float normalized() const
    {
        return m_maximum > 0.0f ? m_current / m_maximum : 0.0f;
    }

    void setCurrent(float value)
    {
        m_current = std::clamp(value, 0.0f, m_maximum);
    }

    [[nodiscard]] float applyDamage(float amount)
    {
        const float previous = m_current;
        setCurrent(m_current - std::max(amount, 0.0f));
        return previous - m_current;
    }

    [[nodiscard]] bool depleted() const
    {
        return m_current <= 0.0f;
    }

private:
    float m_maximum = 0.0f;
    float m_current = 0.0f;
};
