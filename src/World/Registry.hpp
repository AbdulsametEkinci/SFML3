#pragma once

#include "ComponentRegistry.hpp"
#include "EntityRegistry.hpp"

#include <cassert>
#include <utility>

namespace World
{
// Authoritative ECS lifetime boundary. Creation and destruction always update
// identity storage and every component pool as one operation. The narrow
// entities()/components() views remain available to systems that only query or
// mutate data and must not own lifecycle decisions.
class Registry
{
public:
    [[nodiscard]] EntityId create(EntityKind kind);
    [[nodiscard]] EntityId create(EntityId requested, EntityKind kind);
    [[nodiscard]] bool destroy(EntityId entity);
    void reserve(std::size_t capacity);
    void clear();

    [[nodiscard]] bool valid(EntityId entity) const;
    [[nodiscard]] EntityKind kind(EntityId entity) const;
    [[nodiscard]] std::size_t size() const;

    [[nodiscard]] EntityRegistry& entities();
    [[nodiscard]] const EntityRegistry& entities() const;
    [[nodiscard]] ComponentRegistry& components();
    [[nodiscard]] const ComponentRegistry& components() const;

    template<typename Component>
    Component& set(EntityId entity, Component value)
    {
        assert(valid(entity) && "Cannot attach a component to a dead entity");
        return m_components.set<Component>(entity, std::move(value));
    }

    template<typename Component, typename... Args>
    Component& emplace(EntityId entity, Args&&... args)
    {
        assert(valid(entity) && "Cannot attach a component to a dead entity");
        return m_components.emplace<Component>(
            entity,
            std::forward<Args>(args)...);
    }

    template<typename Component>
    [[nodiscard]] Component* tryGet(EntityId entity)
    {
        return valid(entity)
                   ? m_components.tryGet<Component>(entity)
                   : nullptr;
    }

    template<typename Component>
    [[nodiscard]] const Component* tryGet(EntityId entity) const
    {
        return valid(entity)
                   ? m_components.tryGet<Component>(entity)
                   : nullptr;
    }

    template<typename Component>
    [[nodiscard]] bool has(EntityId entity) const
    {
        return valid(entity) && m_components.has<Component>(entity);
    }

    template<typename... Components, typename Function>
    void each(Function&& function)
    {
        m_components.each<Components...>(
            std::forward<Function>(function));
    }

    template<typename... Components, typename Function>
    void each(Function&& function) const
    {
        m_components.each<Components...>(
            std::forward<Function>(function));
    }

private:
    EntityRegistry m_entities;
    ComponentRegistry m_components;
};
}
