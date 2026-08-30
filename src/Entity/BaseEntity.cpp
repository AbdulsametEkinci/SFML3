#include "BaseEntity.hpp"

BaseEntity::BaseEntity(EntityKind kind)
    : m_identity{kind}
{
}

const IdentityComponent& BaseEntity::identity() const { return m_identity; }
TransformComponent& BaseEntity::transform() { return m_transform; }
const TransformComponent& BaseEntity::transform() const { return m_transform; }
LevelComponent& BaseEntity::level() { return m_level; }
const LevelComponent& BaseEntity::level() const { return m_level; }
std::optional<MotionComponent>& BaseEntity::motion() { return m_motion; }
const std::optional<MotionComponent>& BaseEntity::motion() const
{
    return m_motion;
}
CollisionComponent& BaseEntity::collision() { return m_collision; }
const CollisionComponent& BaseEntity::collision() const
{
    return m_collision;
}
std::optional<InteractionArea>& BaseEntity::interaction()
{
    return m_interaction;
}
const std::optional<InteractionArea>& BaseEntity::interaction() const
{
    return m_interaction;
}
std::optional<InteractionArea>& BaseEntity::attackRange()
{
    return m_attackRange;
}
const std::optional<InteractionArea>& BaseEntity::attackRange() const
{
    return m_attackRange;
}
std::optional<HealthComponent>& BaseEntity::health() { return m_health; }
const std::optional<HealthComponent>& BaseEntity::health() const
{
    return m_health;
}
std::optional<BuildingComponent>& BaseEntity::building()
{
    return m_building;
}
const std::optional<BuildingComponent>& BaseEntity::building() const
{
    return m_building;
}
std::optional<AttackComponent>& BaseEntity::attack() { return m_attack; }
const std::optional<AttackComponent>& BaseEntity::attack() const
{
    return m_attack;
}
ActionComponent& BaseEntity::action() { return m_action; }
const ActionComponent& BaseEntity::action() const { return m_action; }
std::optional<KnockbackComponent>& BaseEntity::knockback()
{
    return m_knockback;
}
const std::optional<KnockbackComponent>& BaseEntity::knockback() const
{
    return m_knockback;
}
std::optional<PawnComponent>& BaseEntity::pawn()
{
    return m_pawn;
}
const std::optional<PawnComponent>& BaseEntity::pawn() const
{
    return m_pawn;
}
std::optional<ResourceSourceComponent>& BaseEntity::resourceSource()
{
    return m_resourceSource;
}
const std::optional<ResourceSourceComponent>& BaseEntity::resourceSource() const
{
    return m_resourceSource;
}
std::optional<WorkerComponent>& BaseEntity::worker()
{
    return m_worker;
}
const std::optional<WorkerComponent>& BaseEntity::worker() const
{
    return m_worker;
}
std::optional<NavigationAgentComponent>& BaseEntity::navigationAgent()
{
    return m_navigationAgent;
}
const std::optional<NavigationAgentComponent>& BaseEntity::navigationAgent() const
{
    return m_navigationAgent;
}
std::optional<OrderComponent>& BaseEntity::orders()
{
    return m_orders;
}
const std::optional<OrderComponent>& BaseEntity::orders() const
{
    return m_orders;
}
RampTraversalComponent& BaseEntity::rampTraversal()
{
    return m_rampTraversal;
}
const RampTraversalComponent& BaseEntity::rampTraversal() const
{
    return m_rampTraversal;
}
FacingComponent& BaseEntity::facing() { return m_facing; }
const FacingComponent& BaseEntity::facing() const { return m_facing; }
Animation::Playback& BaseEntity::animation() { return m_animation; }
const Animation::Playback& BaseEntity::animation() const
{
    return m_animation;
}
