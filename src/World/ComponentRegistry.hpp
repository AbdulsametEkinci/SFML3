#pragma once

#include "EntityId.hpp"
#include "SparseComponentPool.hpp"
#include "../Entity/ActionComponent.hpp"
#include "../Entity/AnimationPlayback.hpp"
#include "../Entity/AttackComponent.hpp"
#include "../Entity/BuildingComponent.hpp"
#include "../Entity/CollisionComponent.hpp"
#include "../Entity/CombatAiComponent.hpp"
#include "../Entity/CombatSpatialSlotComponent.hpp"
#include "../Entity/DialogueComponent.hpp"
#include "../Entity/DamageReceiverComponent.hpp"
#include "../Entity/DefenceComponent.hpp"
#include "../Entity/FacingComponent.hpp"
#include "../Entity/FactionComponent.hpp"
#include "../Entity/GarrisonComponent.hpp"
#include "../Entity/HealthComponent.hpp"
#include "../Entity/InteractRangeComponent.hpp"
#include "../Entity/InteractionArea.hpp"
#include "../Entity/KnockbackComponent.hpp"
#include "../Entity/LevelComponent.hpp"
#include "../Entity/MotionComponent.hpp"
#include "../Entity/NavigationAgentComponent.hpp"
#include "../Entity/NavigationGoalComponent.hpp"
#include "../Entity/OrderComponent.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/RampTraversalComponent.hpp"
#include "../Entity/ResourceSourceComponent.hpp"
#include "../Entity/SteeringRequestComponent.hpp"
#include "../Entity/SteeringStateComponent.hpp"
#include "../Entity/TransformComponent.hpp"
#include "../Entity/UnitOrderComponent.hpp"
#include "../Entity/WorkerComponent.hpp"
#include "../Entity/WorkerInventoryComponent.hpp"

#include <array>
#include <cassert>
#include <functional>
#include <tuple>
#include <utility>
#include <vector>

// Owns exactly one sparse-set pool for every component type. Entity identity
// and lifetime remain in EntityRegistry. Named accessors form a compatibility
// facade is intentionally zero-cost; systems use dense each<T...>() for broad
// queries and the named methods for readable point access.
class ComponentRegistry
{
public:
    template<typename Component>
    Component& set(EntityId entity, Component value)
    {
        assert(entity && "Components require a valid entity handle");
        return pool<Component>().set(entity, std::move(value));
    }

    template<typename Component, typename... Args>
    Component& emplace(EntityId entity, Args&&... args)
    {
        assert(entity && "Components require a valid entity handle");
        return pool<Component>().emplace(
            entity,
            std::forward<Args>(args)...);
    }

    template<typename Component>
    [[nodiscard]] Component* tryGet(EntityId entity)
    {
        return pool<Component>().tryGet(entity);
    }

    template<typename Component>
    [[nodiscard]] const Component* tryGet(EntityId entity) const
    {
        return pool<Component>().tryGet(entity);
    }

    template<typename Component>
    [[nodiscard]] bool has(EntityId entity) const
    {
        return pool<Component>().contains(entity);
    }

    template<typename... Components>
    [[nodiscard]] bool allOf(EntityId entity) const
    {
        return (has<Components>(entity) && ...);
    }

    template<typename Component>
    bool erase(EntityId entity)
    {
        return pool<Component>().erase(entity);
    }

    template<typename Component>
    void reserve(std::size_t capacity)
    {
        pool<Component>().reserve(capacity);
    }

    // Iterates the smallest requested dense pool and joins the remaining
    // pools through O(1) sparse lookups. Structural changes to any requested
    // pool must be deferred until iteration finishes.
    template<typename... Components, typename Function>
    void each(Function&& function)
    {
        static_assert(sizeof...(Components) > 0);
        const std::array<const std::vector<EntityId>*, sizeof...(Components)>
            candidates{&pool<Components>().entities()...};
        const auto* smallest = candidates.front();
        for (const auto* candidate : candidates)
        {
            if (candidate->size() < smallest->size())
            {
                smallest = candidate;
            }
        }

        for (const EntityId entity : *smallest)
        {
            const auto joined = std::make_tuple(
                tryGet<Components>(entity)...);
            std::apply(
                [&](auto*... values)
                {
                    if (((values != nullptr) && ...))
                    {
                        std::invoke(function, entity, *values...);
                    }
                },
                joined);
        }
    }

    template<typename... Components, typename Function>
    void each(Function&& function) const
    {
        static_assert(sizeof...(Components) > 0);
        const std::array<const std::vector<EntityId>*, sizeof...(Components)>
            candidates{&pool<Components>().entities()...};
        const auto* smallest = candidates.front();
        for (const auto* candidate : candidates)
        {
            if (candidate->size() < smallest->size())
            {
                smallest = candidate;
            }
        }

        for (const EntityId entity : *smallest)
        {
            const auto joined = std::make_tuple(
                tryGet<Components>(entity)...);
            std::apply(
                [&](const auto*... values)
                {
                    if (((values != nullptr) && ...))
                    {
                        std::invoke(function, entity, *values...);
                    }
                },
                joined);
        }
    }

    void remove(EntityId entity)
    {
        std::apply(
            [entity](auto&... componentPools)
            {
                (componentPools.erase(entity), ...);
            },
            m_pools);
    }

    void clear()
    {
        std::apply(
            [](auto&... componentPools)
            {
                (componentPools.clear(), ...);
            },
            m_pools);
    }

#define SFML3_COMPONENT_ACCESSORS(Name, Type)                              \
    void set##Name(EntityId entity, Type value)                            \
    {                                                                      \
        set<Type>(entity, std::move(value));                               \
    }                                                                      \
    void erase##Name(EntityId entity)                                      \
    {                                                                      \
        erase<Type>(entity);                                               \
    }                                                                      \
    [[nodiscard]] Type* get##Name(EntityId entity)                         \
    {                                                                      \
        return tryGet<Type>(entity);                                       \
    }                                                                      \
    [[nodiscard]] const Type* get##Name(EntityId entity) const             \
    {                                                                      \
        return tryGet<Type>(entity);                                       \
    }

    SFML3_COMPONENT_ACCESSORS(Transform, TransformComponent)
    SFML3_COMPONENT_ACCESSORS(Level, LevelComponent)
    SFML3_COMPONENT_ACCESSORS(Collision, CollisionComponent)
    SFML3_COMPONENT_ACCESSORS(CombatAi, CombatAiComponent)
    SFML3_COMPONENT_ACCESSORS(CombatSpatialSlot, CombatSpatialSlotComponent)
    SFML3_COMPONENT_ACCESSORS(Action, ActionComponent)
    SFML3_COMPONENT_ACCESSORS(RampTraversal, RampTraversalComponent)
    SFML3_COMPONENT_ACCESSORS(Facing, FacingComponent)
    SFML3_COMPONENT_ACCESSORS(Animation, Animation::Playback)
    SFML3_COMPONENT_ACCESSORS(Motion, MotionComponent)
    SFML3_COMPONENT_ACCESSORS(Interaction, InteractionArea)
    SFML3_COMPONENT_ACCESSORS(InteractRange, InteractRangeComponent)
    SFML3_COMPONENT_ACCESSORS(DamageArea, DamageAreaComponent)
    SFML3_COMPONENT_ACCESSORS(Health, HealthComponent)
    SFML3_COMPONENT_ACCESSORS(Building, BuildingComponent)
    SFML3_COMPONENT_ACCESSORS(DamageReceiver, DamageReceiverComponent)
    SFML3_COMPONENT_ACCESSORS(Defence, DefenceComponent)
    SFML3_COMPONENT_ACCESSORS(Faction, FactionComponent)
    SFML3_COMPONENT_ACCESSORS(GarrisonSlot, GarrisonSlotComponent)
    SFML3_COMPONENT_ACCESSORS(Garrisoned, GarrisonedComponent)
    SFML3_COMPONENT_ACCESSORS(Attack, AttackComponent)
    SFML3_COMPONENT_ACCESSORS(Knockback, KnockbackComponent)
    SFML3_COMPONENT_ACCESSORS(Pawn, PawnComponent)
    SFML3_COMPONENT_ACCESSORS(ResourceSource, ResourceSourceComponent)
    SFML3_COMPONENT_ACCESSORS(SteeringRequest, SteeringRequestComponent)
    SFML3_COMPONENT_ACCESSORS(SteeringState, SteeringStateComponent)
    SFML3_COMPONENT_ACCESSORS(Worker, WorkerComponent)
    SFML3_COMPONENT_ACCESSORS(WorkerInventory, WorkerInventoryComponent)
    SFML3_COMPONENT_ACCESSORS(NavigationAgent, NavigationAgentComponent)
    SFML3_COMPONENT_ACCESSORS(NavigationGoal, NavigationGoalComponent)
    SFML3_COMPONENT_ACCESSORS(Order, OrderComponent)
    SFML3_COMPONENT_ACCESSORS(UnitOrder, UnitOrderComponent)
    SFML3_COMPONENT_ACCESSORS(Dialogue, DialogueComponent)

#undef SFML3_COMPONENT_ACCESSORS

    void setAttackRange(EntityId entity, InteractionArea value)
    {
        set<AttackRangeComponent>(
            entity,
            AttackRangeComponent{std::move(value)});
    }

    void eraseAttackRange(EntityId entity)
    {
        erase<AttackRangeComponent>(entity);
    }

    [[nodiscard]] InteractionArea* getAttackRange(EntityId entity)
    {
        AttackRangeComponent* component =
            tryGet<AttackRangeComponent>(entity);
        return component ? &component->area : nullptr;
    }

    [[nodiscard]] const InteractionArea* getAttackRange(
        EntityId entity) const
    {
        const AttackRangeComponent* component =
            tryGet<AttackRangeComponent>(entity);
        return component ? &component->area : nullptr;
    }

private:
    using Pools = std::tuple<
        SparseComponentPool<TransformComponent>,
        SparseComponentPool<LevelComponent>,
        SparseComponentPool<CollisionComponent>,
        SparseComponentPool<CombatAiComponent>,
        SparseComponentPool<CombatSpatialSlotComponent>,
        SparseComponentPool<ActionComponent>,
        SparseComponentPool<RampTraversalComponent>,
        SparseComponentPool<FacingComponent>,
        SparseComponentPool<Animation::Playback>,
        SparseComponentPool<MotionComponent>,
        SparseComponentPool<InteractionArea>,
        SparseComponentPool<InteractRangeComponent>,
        SparseComponentPool<AttackRangeComponent>,
        SparseComponentPool<DamageAreaComponent>,
        SparseComponentPool<HealthComponent>,
        SparseComponentPool<BuildingComponent>,
        SparseComponentPool<DamageReceiverComponent>,
        SparseComponentPool<DefenceComponent>,
        SparseComponentPool<FactionComponent>,
        SparseComponentPool<GarrisonSlotComponent>,
        SparseComponentPool<GarrisonedComponent>,
        SparseComponentPool<AttackComponent>,
        SparseComponentPool<KnockbackComponent>,
        SparseComponentPool<PawnComponent>,
        SparseComponentPool<ResourceSourceComponent>,
        SparseComponentPool<SteeringRequestComponent>,
        SparseComponentPool<SteeringStateComponent>,
        SparseComponentPool<WorkerComponent>,
        SparseComponentPool<WorkerInventoryComponent>,
        SparseComponentPool<NavigationAgentComponent>,
        SparseComponentPool<NavigationGoalComponent>,
        SparseComponentPool<OrderComponent>,
        SparseComponentPool<UnitOrderComponent>,
        SparseComponentPool<DialogueComponent>>;

    template<typename Component>
    [[nodiscard]] SparseComponentPool<Component>& pool()
    {
        return std::get<SparseComponentPool<Component>>(m_pools);
    }

    template<typename Component>
    [[nodiscard]] const SparseComponentPool<Component>& pool() const
    {
        return std::get<SparseComponentPool<Component>>(m_pools);
    }

    Pools m_pools;
};
