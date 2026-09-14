#include "Registry.hpp"

namespace World
{
EntityId Registry::create(EntityKind kind)
{
    return m_entities.add(kind);
}

EntityId Registry::create(EntityId requested, EntityKind kind)
{
    return m_entities.add(requested, kind);
}

bool Registry::destroy(EntityId entity)
{
    if (!m_entities.contains(entity))
    {
        return false;
    }

    m_components.remove(entity);
    return m_entities.remove(entity);
}

void Registry::reserve(std::size_t capacity)
{
    m_entities.reserve(capacity);
}

void Registry::clear()
{
    m_components.clear();
    m_entities.clear();
}

bool Registry::valid(EntityId entity) const
{
    return m_entities.contains(entity);
}

EntityKind Registry::kind(EntityId entity) const
{
    return m_entities.kind(entity);
}

std::size_t Registry::size() const
{
    return m_entities.size();
}

EntityRegistry& Registry::entities()
{
    return m_entities;
}

const EntityRegistry& Registry::entities() const
{
    return m_entities;
}

ComponentRegistry& Registry::components()
{
    return m_components;
}

const ComponentRegistry& Registry::components() const
{
    return m_components;
}
}
