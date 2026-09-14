#include "EntityRegistry.hpp"

#include <algorithm>
#include <utility>

EntityId EntityRegistry::add(EntityKind kind)
{
    std::uint32_t index = 0;
    if (!m_freeIndices.empty())
    {
        index = m_freeIndices.back();
        m_freeIndices.pop_back();
        m_slots[index].freeIndex = invalidIndex;
    }
    else
    {
        index = static_cast<std::uint32_t>(m_slots.size());
        if (index > EntityId::indexMask)
        {
            return {};
        }
        m_slots.push_back({});
    }

    Slot& slot = m_slots[index];
    slot.kind = kind;
    slot.alive = true;
    const EntityId id = EntityId::make(index, slot.generation);
    slot.denseIndex = m_order.size();
    m_order.push_back(id);
    return id;
}

EntityId EntityRegistry::add(EntityId id, EntityKind kind)
{
    if (!id || id.index() > EntityId::indexMask)
    {
        return {};
    }
    if (m_slots.size() <= id.index())
    {
        const std::size_t previousSize = m_slots.size();
        m_slots.resize(static_cast<std::size_t>(id.index()) + 1);
        for (std::size_t freeIndex = previousSize;
             freeIndex < id.index();
             ++freeIndex)
        {
            Slot& freeSlot = m_slots[freeIndex];
            freeSlot.freeIndex = m_freeIndices.size();
            m_freeIndices.push_back(
                static_cast<std::uint32_t>(freeIndex));
        }
    }
    Slot& slot = m_slots[id.index()];
    if (slot.alive || slot.generation != id.generation())
    {
        return {};
    }
    removeFreeIndex(id.index());
    slot.kind = kind;
    slot.alive = true;
    slot.denseIndex = m_order.size();
    m_order.push_back(id);
    return id;
}

bool EntityRegistry::remove(EntityId id)
{
    if (!contains(id))
    {
        return false;
    }

    Slot& slot = m_slots[id.index()];
    const std::size_t denseIndex = slot.denseIndex;
    const EntityId moved = m_order.back();
    m_order[denseIndex] = moved;
    m_slots[moved.index()].denseIndex = denseIndex;
    m_order.pop_back();

    slot.alive = false;
    slot.kind = EntityKind::Unknown;
    slot.denseIndex = invalidIndex;
    slot.generation = static_cast<std::uint16_t>(
        (slot.generation + 1) & EntityId::generationMask);
    slot.freeIndex = m_freeIndices.size();
    m_freeIndices.push_back(id.index());
    return true;
}

void EntityRegistry::reserve(std::size_t capacity)
{
    m_order.reserve(capacity);
    m_slots.reserve(capacity + 1);
    m_freeIndices.reserve(capacity);
}

void EntityRegistry::clear()
{
    m_order.clear();
    m_slots.assign(1, {});
    m_freeIndices.clear();
}

bool EntityRegistry::contains(EntityId id) const
{
    if (!id || id.index() >= m_slots.size())
    {
        return false;
    }
    const Slot& slot = m_slots[id.index()];
    return slot.alive && slot.generation == id.generation();
}

EntityKind EntityRegistry::kind(EntityId id) const
{
    return contains(id) ? m_slots[id.index()].kind : EntityKind::Unknown;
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
        m_order.begin(),
        m_order.end(),
        [this, kind](EntityId id)
        {
            return this->kind(id) == kind;
        });
    return found != m_order.end() ? *found : EntityId{};
}

void EntityRegistry::removeFreeIndex(std::uint32_t entityIndex)
{
    Slot& slot = m_slots[entityIndex];
    if (slot.freeIndex == invalidIndex)
    {
        return;
    }

    const std::size_t removed = slot.freeIndex;
    const std::uint32_t moved = m_freeIndices.back();
    m_freeIndices[removed] = moved;
    m_slots[moved].freeIndex = removed;
    m_freeIndices.pop_back();
    slot.freeIndex = invalidIndex;
}
