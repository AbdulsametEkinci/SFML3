#pragma once

#include "../World/EntityId.hpp"

#include <array>
#include <cstddef>

namespace Gameplay
{
enum class ControlSlot : std::size_t
{
    Primary,
    DebugUnit,
    ArcherPreview,
    Count,
};

class ControlAssignments
{
public:
    void assign(ControlSlot slot, EntityId entity)
    {
        m_entities[indexOf(slot)] = entity;
    }

    [[nodiscard]] EntityId entity(ControlSlot slot) const
    {
        return m_entities[indexOf(slot)];
    }

    [[nodiscard]] bool contains(EntityId entityId) const
    {
        for (EntityId controlled : m_entities)
        {
            if (controlled && controlled == entityId)
            {
                return true;
            }
        }
        return false;
    }

    void clear()
    {
        m_entities.fill({});
    }

private:
    [[nodiscard]] static constexpr std::size_t indexOf(ControlSlot slot)
    {
        return static_cast<std::size_t>(slot);
    }

    std::array<
        EntityId,
        static_cast<std::size_t>(ControlSlot::Count)>
        m_entities{};
};
}
