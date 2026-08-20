#pragma once

#include <cstdint>

struct RampId
{
    std::uint32_t value = 0;

    [[nodiscard]] explicit operator bool() const
    {
        return value != 0;
    }
};

[[nodiscard]] inline bool operator==(RampId lhs, RampId rhs)
{
    return lhs.value == rhs.value;
}

[[nodiscard]] inline bool operator!=(RampId lhs, RampId rhs)
{
    return !(lhs == rhs);
}
