#pragma once

#include "AttackComponent.hpp"
#include "AreaOrientationPolicy.hpp"
#include "BuildingComponent.hpp"
#include "DamageReceiverComponent.hpp"
#include "DefenceComponent.hpp"
#include "Collider.hpp"
#include "EntityKind.hpp"
#include "GarrisonComponent.hpp"
#include "HealthComponent.hpp"
#include "RampTrafficPolicy.hpp"
#include "ResourceSourceComponent.hpp"

#include <optional>

// Complete component recipe for one entity kind. The Entity layer owns this
// value type, while Bootstrap decides how gameplay, physics, and authored
// defaults are combined into concrete profiles.
struct EntityAssemblyProfile
{
    EntityKind kind = EntityKind::Unknown;
    std::optional<float> movementSpeed;
    std::optional<AttackProfile> attack;
    std::optional<DamageReceiverProfile> damageReceiver;
    std::optional<DefenceProfile> defence;
    std::optional<HealthComponentDefinition> health;
    std::optional<BuildingComponentDefinition> building;
    std::optional<ResourceSourceDefinition> resourceSource;
    std::optional<EllipseCollider> defaultEllipse;
    std::optional<EllipseCollider> interactRange;
    std::optional<GarrisonSlotDefinition> garrisonSlot;
    AreaOrientationPolicy interactionAreaOrientation =
        AreaOrientationPolicy::Fixed;
    AreaOrientationPolicy attackRangeOrientation =
        AreaOrientationPolicy::Fixed;
    AreaOrientationPolicy damageAreaOrientation =
        AreaOrientationPolicy::Fixed;
    bool pawn = false;
    bool worker = false;
    bool combatAi = false;
    std::optional<int> workerInventoryCapacity;
    bool navigationAgent = false;
    RampTrafficPolicy rampTraffic = RampTrafficPolicy::Exclusive;
    bool agentOrders = false;
};
