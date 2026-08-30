#pragma once

#include "EntityId.hpp"
#include "../Entity/BaseEntity.hpp"

#include <memory>
#include <unordered_map>
#include <vector>

class EntityRegistry
{
public:
    struct Record
    {
        EntityId id;
        std::unique_ptr<BaseEntity> entity;
    };

    [[nodiscard]] EntityId add(
        EntityId id,
        std::unique_ptr<BaseEntity> entity);
    [[nodiscard]] EntityId add(std::unique_ptr<BaseEntity> entity);
    [[nodiscard]] bool remove(EntityId id);
    void clear();

    [[nodiscard]] const std::vector<Record>& records() const;
    [[nodiscard]] std::vector<Record>& records();
    [[nodiscard]] BaseEntity* find(EntityId id);
    [[nodiscard]] const BaseEntity* find(EntityId id) const;
    [[nodiscard]] EntityId findFirstId(EntityKind kind) const;
private:
    std::vector<Record> m_records;
    std::unordered_map<std::uint32_t, std::size_t> m_idIndex;
    std::uint32_t m_nextEntityId = 1;
};
