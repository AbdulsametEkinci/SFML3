#include "ComponentRegistry.hpp"

#include <utility>

void ComponentRegistry::setTransform(
    EntityId id,
    TransformComponent value)
{
    m_transform.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setLevel(
    EntityId id,
    LevelComponent value)
{
    m_level.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setCollision(
    EntityId id,
    CollisionComponent value)
{
    m_collision.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setAction(
    EntityId id,
    ActionComponent value)
{
    m_action.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setRampTraversal(
    EntityId id,
    RampTraversalComponent value)
{
    m_rampTraversal.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setFacing(
    EntityId id,
    FacingComponent value)
{
    m_facing.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setAnimation(
    EntityId id,
    Animation::Playback value)
{
    m_animation.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setMotion(
    EntityId id,
    MotionComponent value)
{
    m_motion.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setInteraction(
    EntityId id,
    InteractionArea value)
{
    m_interaction.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setAttackRange(
    EntityId id,
    InteractionArea value)
{
    m_attackRange.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setInteractRange(
    EntityId id,
    InteractRangeComponent value)
{
    m_interactRange.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setDamageArea(
    EntityId id,
    DamageAreaComponent value)
{
    m_damageArea.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setHealth(
    EntityId id,
    HealthComponent value)
{
    m_health.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setBuilding(
    EntityId id,
    BuildingComponent value)
{
    m_building.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setAttack(
    EntityId id,
    AttackComponent value)
{
    m_attack.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setKnockback(
    EntityId id,
    KnockbackComponent value)
{
    m_knockback.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setPawn(
    EntityId id,
    PawnComponent value)
{
    m_pawn.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setResourceSource(
    EntityId id,
    ResourceSourceComponent value)
{
    m_resourceSource.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setWorker(
    EntityId id,
    WorkerComponent value)
{
    m_worker.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setWorkerInventory(
    EntityId id,
    WorkerInventoryComponent value)
{
    m_workerInventory.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setNavigationAgent(
    EntityId id,
    NavigationAgentComponent value)
{
    m_navigationAgent.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setOrder(
    EntityId id,
    OrderComponent value)
{
    m_orders.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::setDialogue(
    EntityId id,
    DialogueComponent value)
{
    m_dialogue.insert_or_assign(id.value, std::move(value));
}

void ComponentRegistry::eraseMotion(EntityId id)
{
    m_motion.erase(id.value);
}

void ComponentRegistry::eraseInteraction(EntityId id)
{
    m_interaction.erase(id.value);
}

void ComponentRegistry::eraseAttackRange(EntityId id)
{
    m_attackRange.erase(id.value);
}

void ComponentRegistry::eraseHealth(EntityId id)
{
    m_health.erase(id.value);
}

void ComponentRegistry::eraseBuilding(EntityId id)
{
    m_building.erase(id.value);
}

void ComponentRegistry::eraseAttack(EntityId id)
{
    m_attack.erase(id.value);
}

void ComponentRegistry::eraseKnockback(EntityId id)
{
    m_knockback.erase(id.value);
}

void ComponentRegistry::erasePawn(EntityId id)
{
    m_pawn.erase(id.value);
}

void ComponentRegistry::eraseResourceSource(EntityId id)
{
    m_resourceSource.erase(id.value);
}

void ComponentRegistry::eraseWorker(EntityId id)
{
    m_worker.erase(id.value);
}

void ComponentRegistry::eraseInteractRange(EntityId id)
{
    m_interactRange.erase(id.value);
}

void ComponentRegistry::eraseDamageArea(EntityId id)
{
    m_damageArea.erase(id.value);
}

void ComponentRegistry::eraseWorkerInventory(EntityId id)
{
    m_workerInventory.erase(id.value);
}

void ComponentRegistry::eraseNavigationAgent(EntityId id)
{
    m_navigationAgent.erase(id.value);
}

void ComponentRegistry::eraseOrder(EntityId id)
{
    m_orders.erase(id.value);
}

void ComponentRegistry::eraseDialogue(EntityId id)
{
    m_dialogue.erase(id.value);
}

void ComponentRegistry::remove(EntityId id)
{
    const auto key = id.value;
    m_transform.erase(key);
    m_level.erase(key);
    m_collision.erase(key);
    m_action.erase(key);
    m_rampTraversal.erase(key);
    m_facing.erase(key);
    m_animation.erase(key);
    m_motion.erase(key);
    m_interaction.erase(key);
    m_interactRange.erase(key);
    m_attackRange.erase(key);
    m_damageArea.erase(key);
    m_health.erase(key);
    m_building.erase(key);
    m_attack.erase(key);
    m_knockback.erase(key);
    m_pawn.erase(key);
    m_resourceSource.erase(key);
    m_worker.erase(key);
    m_workerInventory.erase(key);
    m_navigationAgent.erase(key);
    m_orders.erase(key);
    m_dialogue.erase(key);
}

void ComponentRegistry::clear()
{
    m_transform.clear();
    m_level.clear();
    m_collision.clear();
    m_action.clear();
    m_rampTraversal.clear();
    m_facing.clear();
    m_animation.clear();
    m_motion.clear();
    m_interaction.clear();
    m_interactRange.clear();
    m_attackRange.clear();
    m_damageArea.clear();
    m_health.clear();
    m_building.clear();
    m_attack.clear();
    m_knockback.clear();
    m_pawn.clear();
    m_resourceSource.clear();
    m_worker.clear();
    m_workerInventory.clear();
    m_navigationAgent.clear();
    m_orders.clear();
    m_dialogue.clear();
}

// --- Always-present ---

TransformComponent* ComponentRegistry::getTransform(EntityId id)
{
    auto it = m_transform.find(id.value);
    return it != m_transform.end() ? &it->second : nullptr;
}

const TransformComponent* ComponentRegistry::getTransform(EntityId id) const
{
    auto it = m_transform.find(id.value);
    return it != m_transform.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, TransformComponent>&
ComponentRegistry::transformPool() const
{
    return m_transform;
}

LevelComponent* ComponentRegistry::getLevel(EntityId id)
{
    auto it = m_level.find(id.value);
    return it != m_level.end() ? &it->second : nullptr;
}

const LevelComponent* ComponentRegistry::getLevel(EntityId id) const
{
    auto it = m_level.find(id.value);
    return it != m_level.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, LevelComponent>&
ComponentRegistry::levelPool() const
{
    return m_level;
}

CollisionComponent* ComponentRegistry::getCollision(EntityId id)
{
    auto it = m_collision.find(id.value);
    return it != m_collision.end() ? &it->second : nullptr;
}

const CollisionComponent* ComponentRegistry::getCollision(EntityId id) const
{
    auto it = m_collision.find(id.value);
    return it != m_collision.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, CollisionComponent>&
ComponentRegistry::collisionPool() const
{
    return m_collision;
}

ActionComponent* ComponentRegistry::getAction(EntityId id)
{
    auto it = m_action.find(id.value);
    return it != m_action.end() ? &it->second : nullptr;
}

const ActionComponent* ComponentRegistry::getAction(EntityId id) const
{
    auto it = m_action.find(id.value);
    return it != m_action.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, ActionComponent>&
ComponentRegistry::actionPool() const
{
    return m_action;
}

RampTraversalComponent* ComponentRegistry::getRampTraversal(EntityId id)
{
    auto it = m_rampTraversal.find(id.value);
    return it != m_rampTraversal.end() ? &it->second : nullptr;
}

const RampTraversalComponent* ComponentRegistry::getRampTraversal(
    EntityId id) const
{
    auto it = m_rampTraversal.find(id.value);
    return it != m_rampTraversal.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, RampTraversalComponent>&
ComponentRegistry::rampTraversalPool() const
{
    return m_rampTraversal;
}

FacingComponent* ComponentRegistry::getFacing(EntityId id)
{
    auto it = m_facing.find(id.value);
    return it != m_facing.end() ? &it->second : nullptr;
}

const FacingComponent* ComponentRegistry::getFacing(EntityId id) const
{
    auto it = m_facing.find(id.value);
    return it != m_facing.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, FacingComponent>&
ComponentRegistry::facingPool() const
{
    return m_facing;
}

Animation::Playback* ComponentRegistry::getAnimation(EntityId id)
{
    auto it = m_animation.find(id.value);
    return it != m_animation.end() ? &it->second : nullptr;
}

const Animation::Playback* ComponentRegistry::getAnimation(
    EntityId id) const
{
    auto it = m_animation.find(id.value);
    return it != m_animation.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, Animation::Playback>&
ComponentRegistry::animationPool() const
{
    return m_animation;
}

// --- Optional ---

MotionComponent* ComponentRegistry::getMotion(EntityId id)
{
    auto it = m_motion.find(id.value);
    return it != m_motion.end() ? &it->second : nullptr;
}

const MotionComponent* ComponentRegistry::getMotion(EntityId id) const
{
    auto it = m_motion.find(id.value);
    return it != m_motion.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, MotionComponent>&
ComponentRegistry::motionPool() const
{
    return m_motion;
}

InteractionArea* ComponentRegistry::getInteraction(EntityId id)
{
    auto it = m_interaction.find(id.value);
    return it != m_interaction.end() ? &it->second : nullptr;
}

const InteractionArea* ComponentRegistry::getInteraction(EntityId id) const
{
    auto it = m_interaction.find(id.value);
    return it != m_interaction.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, InteractionArea>&
ComponentRegistry::interactionPool() const
{
    return m_interaction;
}

InteractRangeComponent* ComponentRegistry::getInteractRange(EntityId id)
{
    auto it = m_interactRange.find(id.value);
    return it != m_interactRange.end() ? &it->second : nullptr;
}

const InteractRangeComponent* ComponentRegistry::getInteractRange(
    EntityId id) const
{
    auto it = m_interactRange.find(id.value);
    return it != m_interactRange.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, InteractRangeComponent>&
ComponentRegistry::interactRangePool() const
{
    return m_interactRange;
}

InteractionArea* ComponentRegistry::getAttackRange(EntityId id)
{
    auto it = m_attackRange.find(id.value);
    return it != m_attackRange.end() ? &it->second : nullptr;
}

const InteractionArea* ComponentRegistry::getAttackRange(
    EntityId id) const
{
    auto it = m_attackRange.find(id.value);
    return it != m_attackRange.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, InteractionArea>&
ComponentRegistry::attackRangePool() const
{
    return m_attackRange;
}

DamageAreaComponent* ComponentRegistry::getDamageArea(EntityId id)
{
    auto it = m_damageArea.find(id.value);
    return it != m_damageArea.end() ? &it->second : nullptr;
}

const DamageAreaComponent* ComponentRegistry::getDamageArea(
    EntityId id) const
{
    auto it = m_damageArea.find(id.value);
    return it != m_damageArea.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, DamageAreaComponent>&
ComponentRegistry::damageAreaPool() const
{
    return m_damageArea;
}

HealthComponent* ComponentRegistry::getHealth(EntityId id)
{
    auto it = m_health.find(id.value);
    return it != m_health.end() ? &it->second : nullptr;
}

const HealthComponent* ComponentRegistry::getHealth(EntityId id) const
{
    auto it = m_health.find(id.value);
    return it != m_health.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, HealthComponent>&
ComponentRegistry::healthPool() const
{
    return m_health;
}

BuildingComponent* ComponentRegistry::getBuilding(EntityId id)
{
    auto it = m_building.find(id.value);
    return it != m_building.end() ? &it->second : nullptr;
}

const BuildingComponent* ComponentRegistry::getBuilding(EntityId id) const
{
    auto it = m_building.find(id.value);
    return it != m_building.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, BuildingComponent>&
ComponentRegistry::buildingPool() const
{
    return m_building;
}

AttackComponent* ComponentRegistry::getAttack(EntityId id)
{
    auto it = m_attack.find(id.value);
    return it != m_attack.end() ? &it->second : nullptr;
}

const AttackComponent* ComponentRegistry::getAttack(EntityId id) const
{
    auto it = m_attack.find(id.value);
    return it != m_attack.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, AttackComponent>&
ComponentRegistry::attackPool() const
{
    return m_attack;
}

KnockbackComponent* ComponentRegistry::getKnockback(EntityId id)
{
    auto it = m_knockback.find(id.value);
    return it != m_knockback.end() ? &it->second : nullptr;
}

const KnockbackComponent* ComponentRegistry::getKnockback(
    EntityId id) const
{
    auto it = m_knockback.find(id.value);
    return it != m_knockback.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, KnockbackComponent>&
ComponentRegistry::knockbackPool() const
{
    return m_knockback;
}

PawnComponent* ComponentRegistry::getPawn(EntityId id)
{
    auto it = m_pawn.find(id.value);
    return it != m_pawn.end() ? &it->second : nullptr;
}

const PawnComponent* ComponentRegistry::getPawn(EntityId id) const
{
    auto it = m_pawn.find(id.value);
    return it != m_pawn.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, PawnComponent>&
ComponentRegistry::pawnPool() const
{
    return m_pawn;
}

ResourceSourceComponent* ComponentRegistry::getResourceSource(EntityId id)
{
    auto it = m_resourceSource.find(id.value);
    return it != m_resourceSource.end() ? &it->second : nullptr;
}

const ResourceSourceComponent* ComponentRegistry::getResourceSource(
    EntityId id) const
{
    auto it = m_resourceSource.find(id.value);
    return it != m_resourceSource.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, ResourceSourceComponent>&
ComponentRegistry::resourceSourcePool() const
{
    return m_resourceSource;
}

WorkerComponent* ComponentRegistry::getWorker(EntityId id)
{
    auto it = m_worker.find(id.value);
    return it != m_worker.end() ? &it->second : nullptr;
}

const WorkerComponent* ComponentRegistry::getWorker(EntityId id) const
{
    auto it = m_worker.find(id.value);
    return it != m_worker.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, WorkerComponent>&
ComponentRegistry::workerPool() const
{
    return m_worker;
}

WorkerInventoryComponent* ComponentRegistry::getWorkerInventory(EntityId id)
{
    auto it = m_workerInventory.find(id.value);
    return it != m_workerInventory.end() ? &it->second : nullptr;
}

const WorkerInventoryComponent* ComponentRegistry::getWorkerInventory(
    EntityId id) const
{
    auto it = m_workerInventory.find(id.value);
    return it != m_workerInventory.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, WorkerInventoryComponent>&
ComponentRegistry::workerInventoryPool() const
{
    return m_workerInventory;
}

NavigationAgentComponent* ComponentRegistry::getNavigationAgent(
    EntityId id)
{
    auto it = m_navigationAgent.find(id.value);
    return it != m_navigationAgent.end() ? &it->second : nullptr;
}

const NavigationAgentComponent* ComponentRegistry::getNavigationAgent(
    EntityId id) const
{
    auto it = m_navigationAgent.find(id.value);
    return it != m_navigationAgent.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, NavigationAgentComponent>&
ComponentRegistry::navigationAgentPool() const
{
    return m_navigationAgent;
}

OrderComponent* ComponentRegistry::getOrder(EntityId id)
{
    auto it = m_orders.find(id.value);
    return it != m_orders.end() ? &it->second : nullptr;
}

const OrderComponent* ComponentRegistry::getOrder(EntityId id) const
{
    auto it = m_orders.find(id.value);
    return it != m_orders.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, OrderComponent>&
ComponentRegistry::orderPool() const
{
    return m_orders;
}

DialogueComponent* ComponentRegistry::getDialogue(EntityId id)
{
    auto it = m_dialogue.find(id.value);
    return it != m_dialogue.end() ? &it->second : nullptr;
}

const DialogueComponent* ComponentRegistry::getDialogue(EntityId id) const
{
    auto it = m_dialogue.find(id.value);
    return it != m_dialogue.end() ? &it->second : nullptr;
}

const std::unordered_map<std::uint32_t, DialogueComponent>&
ComponentRegistry::dialoguePool() const
{
    return m_dialogue;
}
