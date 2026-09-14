#pragma once

#include <cstdint>

struct EntityId
{
    std::uint32_t value = 0;

    // Packed generational handle. The lower 20 bits address the entity slot;
    // the upper 12 bits reject stale references after slot reuse.
    static constexpr std::uint32_t indexBits = 20;
    static constexpr std::uint32_t indexMask =
        (std::uint32_t{1} << indexBits) - 1;
    static constexpr std::uint32_t generationMask =
        (std::uint32_t{1} << (32 - indexBits)) - 1;

    [[nodiscard]] static constexpr EntityId make(
        std::uint32_t index,
        std::uint32_t generation)
    {
        return EntityId{
            (index & indexMask) |
            ((generation & generationMask) << indexBits)};
    }

    [[nodiscard]] constexpr std::uint32_t index() const
    {
        return value & indexMask;
    }

    [[nodiscard]] constexpr std::uint32_t generation() const
    {
        return (value >> indexBits) & generationMask;
    }

    [[nodiscard]] constexpr explicit operator bool() const
    {
        return index() != 0;
    }
};

[[nodiscard]] constexpr inline bool operator==(EntityId lhs, EntityId rhs)
{
    return lhs.value == rhs.value;
}

[[nodiscard]] constexpr inline bool operator!=(EntityId lhs, EntityId rhs)
{
    return !(lhs == rhs);
}
