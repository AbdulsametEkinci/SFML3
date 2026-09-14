#pragma once

#include "Registry.hpp"

#include <vector>

namespace World
{
// Defers structural ECS mutations until an explicit simulation barrier.
// Commands contain only an entity handle and a function pointer, avoiding
// per-command heap allocation and keeping the buffer reusable across frames.
class EntityCommandBuffer
{
public:
    void destroy(EntityId entity)
    {
        m_commands.push_back({entity, &destroyEntity});
    }

    template<typename Component>
    void erase(EntityId entity)
    {
        m_commands.push_back({entity, &eraseComponent<Component>});
    }

    void flush(Registry& registry)
    {
        for (const Command& command : m_commands)
        {
            command.apply(registry, command.entity);
        }
        m_commands.clear();
    }

    void clear()
    {
        m_commands.clear();
    }

    [[nodiscard]] bool empty() const
    {
        return m_commands.empty();
    }

private:
    using Apply = void (*)(Registry&, EntityId);

    struct Command
    {
        EntityId entity;
        Apply apply = nullptr;
    };

    static void destroyEntity(Registry& registry, EntityId entity)
    {
        (void)registry.destroy(entity);
    }

    template<typename Component>
    static void eraseComponent(Registry& registry, EntityId entity)
    {
        if (registry.valid(entity))
        {
            (void)registry.components().erase<Component>(entity);
        }
    }

    std::vector<Command> m_commands;
};
}
