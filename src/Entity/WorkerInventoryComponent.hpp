#pragma once

#include "ResourceKind.hpp"

#include <algorithm>
#include <optional>

// Single-slot AoE-style worker inventory. The resource kind is adopted only
// when an authoritative harvest impact succeeds; job selection and travel do
// not mutate cargo.
class WorkerInventoryComponent
{
public:
    explicit WorkerInventoryComponent(int capacity = 30)
        : m_capacity(std::max(capacity, 1))
    {
    }

    [[nodiscard]] bool empty() const { return m_amount <= 0; }
    [[nodiscard]] bool full() const { return m_amount >= m_capacity; }
    [[nodiscard]] int amount() const { return m_amount; }
    [[nodiscard]] int capacity() const { return m_capacity; }
    [[nodiscard]] std::optional<ResourceKind> kind() const { return m_kind; }

    // Returns the amount accepted. A different resource replaces the current
    // cargo exactly at this collection boundary.
    int collect(ResourceKind resource, int amount)
    {
        const int positiveAmount = std::max(amount, 0);
        if (positiveAmount == 0)
        {
            return 0;
        }
        if (!m_kind || *m_kind != resource)
        {
            m_kind = resource;
            m_amount = 0;
        }
        if (full())
        {
            return 0;
        }
        const int accepted = std::min(
            positiveAmount,
            m_capacity - m_amount);
        m_amount += accepted;
        return accepted;
    }

    void clear()
    {
        m_kind.reset();
        m_amount = 0;
    }

private:
    int m_capacity = 30;
    std::optional<ResourceKind> m_kind;
    int m_amount = 0;
};
