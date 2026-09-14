#pragma once

#include "EntityId.hpp"

#include <cstddef>
#include <utility>
#include <vector>

// One dense pool per component type. An entity can occupy at most one dense
// slot in a pool; set() updates that slot instead of creating duplicates.
// Sparse entries store denseIndex + 1 so zero remains the absent sentinel.
template<typename Component>
class SparseComponentPool
{
public:
    [[nodiscard]] bool contains(EntityId entity) const
    {
        const std::uint32_t index = entity.index();
        if (!entity || index >= m_sparse.size())
        {
            return false;
        }
        const std::uint32_t encoded = m_sparse[index];
        if (encoded == 0)
        {
            return false;
        }
        const std::size_t denseIndex = encoded - 1;
        return denseIndex < m_entities.size() &&
               m_entities[denseIndex] == entity;
    }

    [[nodiscard]] Component* tryGet(EntityId entity)
    {
        return contains(entity)
                   ? &m_components[m_sparse[entity.index()] - 1]
                   : nullptr;
    }

    [[nodiscard]] const Component* tryGet(EntityId entity) const
    {
        return contains(entity)
                   ? &m_components[m_sparse[entity.index()] - 1]
                   : nullptr;
    }

    Component& set(EntityId entity, Component value)
    {
        ensureSparse(entity.index());
        if (Component* current = tryGet(entity))
        {
            *current = std::move(value);
            return *current;
        }

        // A reused entity index can only reach here if a stale component was
        // not removed by the lifecycle owner. Remove it defensively before
        // binding the new generation.
        if (m_sparse[entity.index()] != 0)
        {
            eraseDense(m_sparse[entity.index()] - 1);
        }

        const std::size_t denseIndex = m_entities.size();
        m_entities.push_back(entity);
        m_components.push_back(std::move(value));
        m_sparse[entity.index()] =
            static_cast<std::uint32_t>(denseIndex + 1);
        return m_components.back();
    }

    template<typename... Args>
    Component& emplace(EntityId entity, Args&&... args)
    {
        return set(
            entity,
            Component{std::forward<Args>(args)...});
    }

    bool erase(EntityId entity)
    {
        if (!contains(entity))
        {
            return false;
        }
        eraseDense(m_sparse[entity.index()] - 1);
        return true;
    }

    void clear()
    {
        m_sparse.clear();
        m_entities.clear();
        m_components.clear();
    }

    void reserve(std::size_t capacity)
    {
        m_entities.reserve(capacity);
        m_components.reserve(capacity);
    }

    [[nodiscard]] std::size_t size() const
    {
        return m_entities.size();
    }

    [[nodiscard]] const std::vector<EntityId>& entities() const
    {
        return m_entities;
    }

private:
    void ensureSparse(std::uint32_t entityIndex)
    {
        if (m_sparse.size() <= entityIndex)
        {
            m_sparse.resize(
                static_cast<std::size_t>(entityIndex) + 1,
                0);
        }
    }

    void eraseDense(std::size_t denseIndex)
    {
        const std::size_t last = m_entities.size() - 1;
        const EntityId removed = m_entities[denseIndex];
        if (denseIndex != last)
        {
            m_entities[denseIndex] = m_entities[last];
            m_components[denseIndex] = std::move(m_components[last]);
            m_sparse[m_entities[denseIndex].index()] =
                static_cast<std::uint32_t>(denseIndex + 1);
        }
        m_entities.pop_back();
        m_components.pop_back();
        m_sparse[removed.index()] = 0;
    }

    std::vector<std::uint32_t> m_sparse;
    std::vector<EntityId> m_entities;
    std::vector<Component> m_components;
};
