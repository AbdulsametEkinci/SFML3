#include "EntityRegistry.hpp"

#include <algorithm>
#include <utility>

EntityId EntityRegistry::add(
    EntityId id,
    std::unique_ptr<BaseEntity> entity)
{
    if (!id || !entity || find(id))
    {
        return {};
    }

    m_records.push_back({id, std::move(entity)});
    m_idIndex[id.value] = m_records.size() - 1;
    m_nextEntityId = std::max(m_nextEntityId, id.value + 1);
    return id;
}

EntityId EntityRegistry::add(std::unique_ptr<BaseEntity> entity)
{
    if (!entity)
    {
        return {};
    }

    while (find(EntityId{m_nextEntityId}))
    {
        ++m_nextEntityId;
    }
    const EntityId id{m_nextEntityId++};
    m_records.push_back({id, std::move(entity)});
    m_idIndex[id.value] = m_records.size() - 1;
    return id;
}

bool EntityRegistry::remove(EntityId id)
{
    auto indexIt = m_idIndex.find(id.value);
    if (indexIt == m_idIndex.end())
    {
        return false;
    }

    std::size_t removeIdx = indexIt->second;
    auto& lastRecord = m_records.back();
    m_records[removeIdx] = std::move(lastRecord);
    m_idIndex[lastRecord.id.value] = removeIdx;
    m_records.pop_back();
    m_idIndex.erase(indexIt);
    return true;
}

void EntityRegistry::clear()
{
    m_records.clear();
    m_nextEntityId = 1;
}

const std::vector<EntityRegistry::Record>& EntityRegistry::records() const
{
    return m_records;
}

std::vector<EntityRegistry::Record>& EntityRegistry::records()
{
    return m_records;
}

BaseEntity* EntityRegistry::find(EntityId id)
{
    auto it = m_idIndex.find(id.value);
    if (it == m_idIndex.end())
        return nullptr;
    return m_records[it->second].entity.get();
}

const BaseEntity* EntityRegistry::find(EntityId id) const
{
    auto it = m_idIndex.find(id.value);
    if (it == m_idIndex.end())
        return nullptr;
    return m_records[it->second].entity.get();
}

EntityId EntityRegistry::findFirstId(EntityKind kind) const
{
    const auto found = std::find_if(
        m_records.begin(),
        m_records.end(),
        [kind](const Record& record)
        {
            return record.entity && record.entity->identity().kind == kind;
        });
    return found != m_records.end() ? found->id : EntityId{};
}
