#pragma once

#include <cstdint>

struct EntityId
{
    std::uint32_t value = 0;

    [[nodiscard]] explicit operator bool() const
    {
        return value != 0;
    }
};

[[nodiscard]] inline bool operator==(EntityId lhs, EntityId rhs)
{
    return lhs.value == rhs.value;
}

[[nodiscard]] inline bool operator!=(EntityId lhs, EntityId rhs)
{
    return !(lhs == rhs);
}
