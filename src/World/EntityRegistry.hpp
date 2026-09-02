#pragma once

#include "EntityId.hpp"
#include "../Entity/EntityKind.hpp"

#include <cstdint>
#include <unordered_map>
#include <vector>

// Tracks entity identity and lifetime only. Component data lives in the
// ComponentRegistry, which is the sole owner of runtime component storage.
class EntityRegistry
{
public:
    [[nodiscard]] EntityId add(EntityKind kind);
    [[nodiscard]] EntityId add(EntityId id, EntityKind kind);
    [[nodiscard]] bool remove(EntityId id);
    void clear();

    [[nodiscard]] bool contains(EntityId id) const;
    [[nodiscard]] EntityKind kind(EntityId id) const;
    [[nodiscard]] std::size_t size() const;

    // Stable iteration order over live entity ids. The vector is valid while
    // the registry is not mutated; callers that mutate must reacquire it.
    [[nodiscard]] const std::vector<EntityId>& ids() const;

    [[nodiscard]] EntityId findFirstId(EntityKind kind) const;

private:
    std::vector<EntityId> m_order;
    std::unordered_map<std::uint32_t, EntityKind> m_kindById;
    std::uint32_t m_nextEntityId = 1;
};
