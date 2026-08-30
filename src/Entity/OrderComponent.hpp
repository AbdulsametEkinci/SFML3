#pragma once

#include "Order.hpp"

#include <optional>
#include <utility>

// One active goal per autonomous agent. Navigation paths and FSM phase are
// execution state, not additional orders.
struct OrderComponent
{
    std::optional<AgentOrder> active;

    [[nodiscard]] bool empty() const
    {
        return !active.has_value();
    }

    template <typename T>
    [[nodiscard]] T* get()
    {
        return active ? std::get_if<T>(&*active) : nullptr;
    }

    template <typename T>
    [[nodiscard]] const T* get() const
    {
        return active ? std::get_if<T>(&*active) : nullptr;
    }

    template <typename T>
    void replace(T order)
    {
        active = AgentOrder{std::move(order)};
    }

    void clear()
    {
        active.reset();
    }
};
