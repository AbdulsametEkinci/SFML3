#include "EntityRegistry.hpp"

#include <algorithm>
#include <utility>

EntityId EntityRegistry::add(
    std::unique_ptr<BaseEntity> entity,
    std::string instanceId)
{
    if (!entity)
    {
        return {};
    }

    const EntityId id{m_nextId++};
    m_records.push_back(
        {id, std::move(instanceId), std::move(entity)});
    return id;
}

void EntityRegistry::clear()
{
    m_records.clear();
    m_nextId = 1;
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

BaseEntity* EntityRegistry::findFirst(EntityKind kind)
{
    const auto found = std::find_if(
        m_records.begin(),
        m_records.end(),
        [kind](const Record& record)
        {
            return record.entity && record.entity->getKind() == kind;
        });
    return found != m_records.end() ? found->entity.get() : nullptr;
}
