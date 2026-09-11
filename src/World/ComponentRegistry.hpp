#pragma once

#include "EntityId.hpp"
#include "../Entity/ActionComponent.hpp"
#include "../Entity/AnimationPlayback.hpp"
#include "../Entity/AttackComponent.hpp"
#include "../Entity/BuildingComponent.hpp"
#include "../Entity/CollisionComponent.hpp"
#include "../Entity/FacingComponent.hpp"
#include "../Entity/HealthComponent.hpp"
#include "../Entity/InteractionArea.hpp"
#include "../Entity/InteractRangeComponent.hpp"
#include "../Entity/KnockbackComponent.hpp"
#include "../Entity/LevelComponent.hpp"
#include "../Entity/MotionComponent.hpp"
#include "../Entity/NavigationAgentComponent.hpp"
#include "../Entity/OrderComponent.hpp"
#include "../Entity/PawnComponent.hpp"
#include "../Entity/RampTraversalComponent.hpp"
#include "../Entity/ResourceSourceComponent.hpp"
#include "../Entity/DialogueComponent.hpp"
#include "../Entity/TransformComponent.hpp"
#include "../Entity/WorkerComponent.hpp"
#include "../Entity/WorkerInventoryComponent.hpp"

#include <cstdint>
#include <unordered_map>

// Sole component storage. Each per-type pool is keyed by EntityId. Entity
// identity/kind lives in EntityRegistry; every other component an entity owns
// is stored here. Systems read and write components through this registry.
class ComponentRegistry
{
public:
    // --- Always-present component setters ---

    void setTransform(EntityId id, TransformComponent value);
    void setLevel(EntityId id, LevelComponent value);
    void setCollision(EntityId id, CollisionComponent value);
    void setAction(EntityId id, ActionComponent value);
    void setRampTraversal(EntityId id, RampTraversalComponent value);
    void setFacing(EntityId id, FacingComponent value);
    void setAnimation(EntityId id, Animation::Playback value);

    // --- Optional component setters (insert-or-assign) ---

    void setMotion(EntityId id, MotionComponent value);
    void setInteraction(EntityId id, InteractionArea value);
    void setInteractRange(EntityId id, InteractRangeComponent value);
    void setAttackRange(EntityId id, InteractionArea value);
    void setDamageArea(EntityId id, DamageAreaComponent value);
    void setHealth(EntityId id, HealthComponent value);
    void setBuilding(EntityId id, BuildingComponent value);
    void setAttack(EntityId id, AttackComponent value);
    void setKnockback(EntityId id, KnockbackComponent value);
    void setPawn(EntityId id, PawnComponent value);
    void setResourceSource(EntityId id, ResourceSourceComponent value);
    void setWorker(EntityId id, WorkerComponent value);
    void setWorkerInventory(EntityId id, WorkerInventoryComponent value);
    void setNavigationAgent(EntityId id, NavigationAgentComponent value);
    void setOrder(EntityId id, OrderComponent value);
    void setDialogue(EntityId id, DialogueComponent value);

    // --- Optional component removers ---

    void eraseMotion(EntityId id);
    void eraseInteraction(EntityId id);
    void eraseInteractRange(EntityId id);
    void eraseAttackRange(EntityId id);
    void eraseDamageArea(EntityId id);
    void eraseHealth(EntityId id);
    void eraseBuilding(EntityId id);
    void eraseAttack(EntityId id);
    void eraseKnockback(EntityId id);
    void erasePawn(EntityId id);
    void eraseResourceSource(EntityId id);
    void eraseWorker(EntityId id);
    void eraseWorkerInventory(EntityId id);
    void eraseNavigationAgent(EntityId id);
    void eraseOrder(EntityId id);
    void eraseDialogue(EntityId id);

    void remove(EntityId id);
    void clear();

    // --- Always-present component access ---

    [[nodiscard]] TransformComponent* getTransform(EntityId id);
    [[nodiscard]] const TransformComponent* getTransform(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, TransformComponent>&
    transformPool() const;

    [[nodiscard]] LevelComponent* getLevel(EntityId id);
    [[nodiscard]] const LevelComponent* getLevel(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, LevelComponent>&
    levelPool() const;

    [[nodiscard]] CollisionComponent* getCollision(EntityId id);
    [[nodiscard]] const CollisionComponent* getCollision(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, CollisionComponent>&
    collisionPool() const;

    [[nodiscard]] ActionComponent* getAction(EntityId id);
    [[nodiscard]] const ActionComponent* getAction(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, ActionComponent>&
    actionPool() const;

    [[nodiscard]] RampTraversalComponent* getRampTraversal(EntityId id);
    [[nodiscard]] const RampTraversalComponent* getRampTraversal(
        EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        RampTraversalComponent>&
    rampTraversalPool() const;

    [[nodiscard]] FacingComponent* getFacing(EntityId id);
    [[nodiscard]] const FacingComponent* getFacing(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, FacingComponent>&
    facingPool() const;

    [[nodiscard]] Animation::Playback* getAnimation(EntityId id);
    [[nodiscard]] const Animation::Playback* getAnimation(EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        Animation::Playback>&
    animationPool() const;

    // --- Optional component access ---

    [[nodiscard]] MotionComponent* getMotion(EntityId id);
    [[nodiscard]] const MotionComponent* getMotion(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, MotionComponent>&
    motionPool() const;

    [[nodiscard]] InteractionArea* getInteraction(EntityId id);
    [[nodiscard]] const InteractionArea* getInteraction(EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        InteractionArea>&
    interactionPool() const;

    [[nodiscard]] InteractRangeComponent* getInteractRange(EntityId id);
    [[nodiscard]] const InteractRangeComponent* getInteractRange(
        EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        InteractRangeComponent>&
    interactRangePool() const;

    [[nodiscard]] InteractionArea* getAttackRange(EntityId id);
    [[nodiscard]] const InteractionArea* getAttackRange(EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        InteractionArea>&
    attackRangePool() const;

    [[nodiscard]] DamageAreaComponent* getDamageArea(EntityId id);
    [[nodiscard]] const DamageAreaComponent* getDamageArea(EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        DamageAreaComponent>&
    damageAreaPool() const;

    [[nodiscard]] HealthComponent* getHealth(EntityId id);
    [[nodiscard]] const HealthComponent* getHealth(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, HealthComponent>&
    healthPool() const;

    [[nodiscard]] BuildingComponent* getBuilding(EntityId id);
    [[nodiscard]] const BuildingComponent* getBuilding(EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        BuildingComponent>&
    buildingPool() const;

    [[nodiscard]] AttackComponent* getAttack(EntityId id);
    [[nodiscard]] const AttackComponent* getAttack(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, AttackComponent>&
    attackPool() const;

    [[nodiscard]] KnockbackComponent* getKnockback(EntityId id);
    [[nodiscard]] const KnockbackComponent* getKnockback(EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        KnockbackComponent>&
    knockbackPool() const;

    [[nodiscard]] PawnComponent* getPawn(EntityId id);
    [[nodiscard]] const PawnComponent* getPawn(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, PawnComponent>&
    pawnPool() const;

    [[nodiscard]] ResourceSourceComponent* getResourceSource(EntityId id);
    [[nodiscard]] const ResourceSourceComponent* getResourceSource(
        EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        ResourceSourceComponent>&
    resourceSourcePool() const;

    [[nodiscard]] WorkerComponent* getWorker(EntityId id);
    [[nodiscard]] const WorkerComponent* getWorker(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, WorkerComponent>&
    workerPool() const;

    [[nodiscard]] WorkerInventoryComponent* getWorkerInventory(EntityId id);
    [[nodiscard]] const WorkerInventoryComponent* getWorkerInventory(
        EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        WorkerInventoryComponent>&
    workerInventoryPool() const;

    [[nodiscard]] NavigationAgentComponent* getNavigationAgent(EntityId id);
    [[nodiscard]] const NavigationAgentComponent* getNavigationAgent(
        EntityId id) const;
    [[nodiscard]] const std::unordered_map<
        std::uint32_t,
        NavigationAgentComponent>&
    navigationAgentPool() const;

    [[nodiscard]] OrderComponent* getOrder(EntityId id);
    [[nodiscard]] const OrderComponent* getOrder(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, OrderComponent>&
    orderPool() const;

    [[nodiscard]] DialogueComponent* getDialogue(EntityId id);
    [[nodiscard]] const DialogueComponent* getDialogue(EntityId id) const;
    [[nodiscard]] const std::unordered_map<std::uint32_t, DialogueComponent>&
    dialoguePool() const;

private:
    std::unordered_map<std::uint32_t, TransformComponent> m_transform;
    std::unordered_map<std::uint32_t, LevelComponent> m_level;
    std::unordered_map<std::uint32_t, CollisionComponent> m_collision;
    std::unordered_map<std::uint32_t, ActionComponent> m_action;
    std::unordered_map<std::uint32_t, RampTraversalComponent> m_rampTraversal;
    std::unordered_map<std::uint32_t, FacingComponent> m_facing;
    std::unordered_map<std::uint32_t, Animation::Playback> m_animation;

    std::unordered_map<std::uint32_t, MotionComponent> m_motion;
    std::unordered_map<std::uint32_t, InteractionArea> m_interaction;
    std::unordered_map<std::uint32_t, InteractRangeComponent> m_interactRange;
    std::unordered_map<std::uint32_t, InteractionArea> m_attackRange;
    std::unordered_map<std::uint32_t, DamageAreaComponent> m_damageArea;
    std::unordered_map<std::uint32_t, HealthComponent> m_health;
    std::unordered_map<std::uint32_t, BuildingComponent> m_building;
    std::unordered_map<std::uint32_t, AttackComponent> m_attack;
    std::unordered_map<std::uint32_t, KnockbackComponent> m_knockback;
    std::unordered_map<std::uint32_t, PawnComponent> m_pawn;
    std::unordered_map<std::uint32_t, ResourceSourceComponent>
        m_resourceSource;
    std::unordered_map<std::uint32_t, WorkerComponent> m_worker;
    std::unordered_map<std::uint32_t, WorkerInventoryComponent>
        m_workerInventory;
    std::unordered_map<std::uint32_t, NavigationAgentComponent>
        m_navigationAgent;
    std::unordered_map<std::uint32_t, OrderComponent> m_orders;
    std::unordered_map<std::uint32_t, DialogueComponent> m_dialogue;
};
