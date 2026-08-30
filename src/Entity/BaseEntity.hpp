#pragma once

#include "ActionComponent.hpp"
#include "AnimationPlayback.hpp"
#include "AttackComponent.hpp"
#include "BuildingComponent.hpp"
#include "CollisionComponent.hpp"
#include "FacingComponent.hpp"
#include "HealthComponent.hpp"
#include "IdentityComponent.hpp"
#include "InteractionArea.hpp"
#include "KnockbackComponent.hpp"
#include "LevelComponent.hpp"
#include "MotionComponent.hpp"
#include "NavigationAgentComponent.hpp"
#include "OrderComponent.hpp"
#include "PawnComponent.hpp"
#include "RampTraversalComponent.hpp"
#include "ResourceSourceComponent.hpp"
#include "TransformComponent.hpp"
#include "WorkerComponent.hpp"

#include <optional>

// Transitional component storage. Entity-specific behavior belongs to
// systems; this type only owns the components while the registry still uses
// polymorphic entity allocation.
class BaseEntity
{
public:
    explicit BaseEntity(EntityKind kind);
    virtual ~BaseEntity() = default;

    [[nodiscard]] const IdentityComponent& identity() const;
    [[nodiscard]] TransformComponent& transform();
    [[nodiscard]] const TransformComponent& transform() const;
    [[nodiscard]] LevelComponent& level();
    [[nodiscard]] const LevelComponent& level() const;
    [[nodiscard]] std::optional<MotionComponent>& motion();
    [[nodiscard]] const std::optional<MotionComponent>& motion() const;
    [[nodiscard]] CollisionComponent& collision();
    [[nodiscard]] const CollisionComponent& collision() const;
    [[nodiscard]] std::optional<InteractionArea>& interaction();
    [[nodiscard]] const std::optional<InteractionArea>& interaction() const;
    [[nodiscard]] std::optional<InteractionArea>& attackRange();
    [[nodiscard]] const std::optional<InteractionArea>& attackRange() const;
    [[nodiscard]] std::optional<HealthComponent>& health();
    [[nodiscard]] const std::optional<HealthComponent>& health() const;
    [[nodiscard]] std::optional<BuildingComponent>& building();
    [[nodiscard]] const std::optional<BuildingComponent>& building() const;
    [[nodiscard]] std::optional<AttackComponent>& attack();
    [[nodiscard]] const std::optional<AttackComponent>& attack() const;
    [[nodiscard]] ActionComponent& action();
    [[nodiscard]] const ActionComponent& action() const;
    [[nodiscard]] std::optional<KnockbackComponent>& knockback();
    [[nodiscard]] const std::optional<KnockbackComponent>& knockback() const;
    [[nodiscard]] std::optional<PawnComponent>& pawn();
    [[nodiscard]] const std::optional<PawnComponent>& pawn() const;
    [[nodiscard]] std::optional<ResourceSourceComponent>& resourceSource();
    [[nodiscard]] const std::optional<ResourceSourceComponent>& resourceSource() const;
    [[nodiscard]] std::optional<WorkerComponent>& worker();
    [[nodiscard]] const std::optional<WorkerComponent>& worker() const;
    [[nodiscard]] std::optional<NavigationAgentComponent>& navigationAgent();
    [[nodiscard]] const std::optional<NavigationAgentComponent>& navigationAgent() const;
    [[nodiscard]] std::optional<OrderComponent>& orders();
    [[nodiscard]] const std::optional<OrderComponent>& orders() const;
    [[nodiscard]] RampTraversalComponent& rampTraversal();
    [[nodiscard]] const RampTraversalComponent& rampTraversal() const;
    [[nodiscard]] FacingComponent& facing();
    [[nodiscard]] const FacingComponent& facing() const;
    [[nodiscard]] Animation::Playback& animation();
    [[nodiscard]] const Animation::Playback& animation() const;

private:
    IdentityComponent m_identity;
    TransformComponent m_transform;
    LevelComponent m_level;
    std::optional<MotionComponent> m_motion;
    CollisionComponent m_collision;
    std::optional<InteractionArea> m_interaction;
    std::optional<InteractionArea> m_attackRange;
    std::optional<HealthComponent> m_health;
    std::optional<BuildingComponent> m_building;
    std::optional<AttackComponent> m_attack;
    ActionComponent m_action;
    std::optional<KnockbackComponent> m_knockback;
    std::optional<PawnComponent> m_pawn;
    std::optional<ResourceSourceComponent> m_resourceSource;
    std::optional<WorkerComponent> m_worker;
    std::optional<NavigationAgentComponent> m_navigationAgent;
    std::optional<OrderComponent> m_orders;
    RampTraversalComponent m_rampTraversal;
    FacingComponent m_facing;
    Animation::Playback m_animation;
};
