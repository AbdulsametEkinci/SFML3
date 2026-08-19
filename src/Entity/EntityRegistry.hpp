#pragma once

#include "BaseEntity.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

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

class EntityRegistry
{
public:
    struct Record
    {
        EntityId id;
        std::string instanceId;
        std::unique_ptr<BaseEntity> entity;
    };

    [[nodiscard]] EntityId add(
        std::unique_ptr<BaseEntity> entity,
        std::string instanceId);
    void clear();

    [[nodiscard]] const std::vector<Record>& records() const;
    [[nodiscard]] std::vector<Record>& records();
    [[nodiscard]] BaseEntity* find(EntityId id);
    [[nodiscard]] const BaseEntity* find(EntityId id) const;
    [[nodiscard]] BaseEntity* findFirst(EntityKind kind);

private:
    std::vector<Record> m_records;
    std::uint32_t m_nextId = 1;
};
