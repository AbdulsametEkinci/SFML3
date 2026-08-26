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
    return id;
}

bool EntityRegistry::remove(EntityId id)
{
    const auto found = std::find_if(
        m_records.begin(),
        m_records.end(),
        [id](const Record& record) { return record.id == id; });
    if (found == m_records.end())
    {
        return false;
    }
    m_records.erase(found);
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
    const auto found = std::find_if(
        m_records.begin(),
        m_records.end(),
        [id](const Record& record) { return record.id == id; });
    return found != m_records.end() ? found->entity.get() : nullptr;
}

const BaseEntity* EntityRegistry::find(EntityId id) const
{
    const auto found = std::find_if(
        m_records.begin(),
        m_records.end(),
        [id](const Record& record) { return record.id == id; });
    return found != m_records.end() ? found->entity.get() : nullptr;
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
