#pragma once

#include "EntityId.hpp"
#include "../Entity/EntityKind.hpp"

#include <cstdint>
#include <limits>
#include <vector>

// Tracks entity identity and lifetime only. Component data lives in the
// ComponentRegistry, which is the sole owner of runtime component storage.
class EntityRegistry
{
public:
    [[nodiscard]] EntityId add(EntityKind kind);
    [[nodiscard]] EntityId add(EntityId id, EntityKind kind);
    [[nodiscard]] bool remove(EntityId id);
    void reserve(std::size_t capacity);
    void clear();

    [[nodiscard]] bool contains(EntityId id) const;
    [[nodiscard]] EntityKind kind(EntityId id) const;
    [[nodiscard]] std::size_t size() const;

    // Dense live entity ids. Destruction uses swap-pop, so order is not a
    // gameplay contract and callers must not retain iterators across mutation.
    [[nodiscard]] const std::vector<EntityId>& ids() const;

    [[nodiscard]] EntityId findFirstId(EntityKind kind) const;

private:
    struct Slot
    {
        EntityKind kind = EntityKind::Unknown;
        std::uint16_t generation = 0;
        bool alive = false;
        std::size_t denseIndex = invalidIndex;
        std::size_t freeIndex = invalidIndex;
    };

    static constexpr std::size_t invalidIndex =
        std::numeric_limits<std::size_t>::max();

    void removeFreeIndex(std::uint32_t entityIndex);

    std::vector<EntityId> m_order;
    // Slot zero is permanently invalid, making a zero-initialized EntityId
    // safe. Destroyed indices enter the free list and are reused with a new
    // generation.
    std::vector<Slot> m_slots{1};
    std::vector<std::uint32_t> m_freeIndices;
};
