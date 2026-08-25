#pragma once

#include "../Entity/ResourceKind.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

namespace Gameplay
{
class ResourceStockpile
{
public:
    [[nodiscard]] int amount(ResourceKind kind) const
    {
        return m_amounts[indexOf(kind)];
    }

    void deposit(ResourceKind kind, int amount)
    {
        m_amounts[indexOf(kind)] += std::max(amount, 0);
    }

    [[nodiscard]] bool trySpend(ResourceKind kind, int amount)
    {
        const int nonNegativeAmount = std::max(amount, 0);
        int& stored = m_amounts[indexOf(kind)];
        if (stored < nonNegativeAmount)
        {
            return false;
        }
        stored -= nonNegativeAmount;
        return true;
    }

private:
    [[nodiscard]] static constexpr std::size_t indexOf(ResourceKind kind)
    {
        switch (kind)
        {
        case ResourceKind::Wood:
            return 0;
        case ResourceKind::Meat:
            return 1;
        case ResourceKind::Gold:
            return 2;
        }
        return 0;
    }

    std::array<int, 3> m_amounts{};
};
}
