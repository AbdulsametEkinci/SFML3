#pragma once

#include "EntityId.hpp"
#include "../Entity/BaseEntity.hpp"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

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
    [[nodiscard]] EntityId findFirstId(EntityKind kind) const;
    [[nodiscard]] EntityId findByInstanceId(
        std::string_view instanceId) const;

private:
    std::vector<Record> m_records;
    std::uint32_t m_nextId = 1;
};
