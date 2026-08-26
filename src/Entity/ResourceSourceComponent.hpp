#pragma once

#include "Collider.hpp"
#include "ResourceKind.hpp"

enum class ResourceSourceState
{
    Available,
    Depleted,
};

enum class ResourceDepletionPolicy
{
    RemainInWorld,
    RemoveEntity,
};

struct ResourceSourceDefinition
{
    ResourceKind kind = ResourceKind::Wood;
    int yieldPerHit = 0;
    EllipseCollider depletedCollider;
    ResourceDepletionPolicy depletionPolicy =
        ResourceDepletionPolicy::RemainInWorld;
};

class ResourceSourceComponent
{
public:
    explicit ResourceSourceComponent(ResourceSourceDefinition definition)
        : m_definition(definition)
    {
    }

    [[nodiscard]] ResourceKind kind() const
    {
        return m_definition.kind;
    }

    [[nodiscard]] int yieldPerHit() const
    {
        return m_definition.yieldPerHit;
    }

    [[nodiscard]] const EllipseCollider& depletedCollider() const
    {
        return m_definition.depletedCollider;
    }

    [[nodiscard]] ResourceDepletionPolicy depletionPolicy() const
    {
        return m_definition.depletionPolicy;
    }

    [[nodiscard]] ResourceSourceState state() const
    {
        return m_state;
    }

    [[nodiscard]] bool available() const
    {
        return m_state == ResourceSourceState::Available;
    }

    void deplete()
    {
        m_state = ResourceSourceState::Depleted;
    }

private:
    ResourceSourceDefinition m_definition;
    ResourceSourceState m_state = ResourceSourceState::Available;
};
