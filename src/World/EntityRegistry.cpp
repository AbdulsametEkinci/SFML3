#include "EntityRegistry.hpp"

#include <algorithm>
#include <utility>

EntityId EntityRegistry::add(EntityKind kind)
{
    while (m_kindById.count(m_nextEntityId) != 0)
    {
        ++m_nextEntityId;
    }
    const EntityId id{m_nextEntityId++};
    m_order.push_back(id);
    m_kindById[id.value] = kind;
    return id;
}

EntityId EntityRegistry::add(EntityId id, EntityKind kind)
{
    if (!id || contains(id))
    {
        return {};
    }
    m_order.push_back(id);
    m_kindById[id.value] = kind;
    m_nextEntityId = std::max(m_nextEntityId, id.value + 1);
    return id;
}

bool EntityRegistry::remove(EntityId id)
{
    const auto it = m_kindById.find(id.value);
    if (it == m_kindById.end())
    {
        return false;
    }
    m_kindById.erase(it);

    const auto orderIt = std::find(
        m_order.begin(),
        m_order.end(),
        id);
    if (orderIt != m_order.end())
    {
        m_order.erase(orderIt);
    }
    return true;
}

void EntityRegistry::clear()
{
    m_order.clear();
    m_kindById.clear();
    m_nextEntityId = 1;
}

bool EntityRegistry::contains(EntityId id) const
{
    return id && m_kindById.count(id.value) != 0;
}

EntityKind EntityRegistry::kind(EntityId id) const
{
    const auto it = m_kindById.find(id.value);
    return it != m_kindById.end() ? it->second : EntityKind::Unknown;
}

std::size_t EntityRegistry::size() const
{
    return m_order.size();
}

const std::vector<EntityId>& EntityRegistry::ids() const
{
    return m_order;
}

EntityId EntityRegistry::findFirstId(EntityKind kind) const
{
    const auto found = std::find_if(
        m_kindById.begin(),
        m_kindById.end(),
        [kind](const auto& entry)
        {
            return entry.second == kind;
        });
    return found != m_kindById.end() ? EntityId{found->first}
                                     : EntityId{};
}
