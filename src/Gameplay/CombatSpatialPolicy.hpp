#pragma once

#include "CombatTargetQuery.hpp"
#include "../Entity/CombatSpatialSlotComponent.hpp"
#include "../Entity/UnitOrderComponent.hpp"
#include "../Navigation/NavigationGrid.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

class CollisionWorld;

namespace Gameplay
{
struct CombatAnchorSnapshot
{
    EntityId entity;
    sf::Vector2f position;
    sf::Vector2f forward{1.0f, 0.0f};
    float travelSpeed = 0.0f;
    int level = 0;
    bool moving = false;
};

// Owns persistent Guard and engagement slot leases. It converts tactical
// spatial policy into stable destinations but never requests a route or emits
// movement intents.
class CombatSpatialPolicy
{
public:
    void clear();
    void beginFrame();
    void finishFrame();

    [[nodiscard]] std::optional<CombatAnchorSnapshot> guardAnchor(
        EntityId actor,
        const UnitOrderComponent& order,
        const EntityRegistry& entities,
        const ComponentRegistry& components,
        const CollisionWorld& collisionWorld,
        float dt);

    [[nodiscard]] sf::Vector2f assignGuardSlot(
        EntityId actor,
        EntityKind actorKind,
        const UnitOrderComponent& order,
        const CombatAnchorSnapshot& anchor,
        int actorLevel,
        float dt,
        ComponentRegistry& components) const;

    [[nodiscard]] std::optional<sf::Vector2f> assignEngagementSlot(
        EntityId actor,
        std::uint64_t orderId,
        const CombatTargetSnapshot& target,
        const Navigation::LevelGrid& grid,
        ComponentRegistry& components);

    [[nodiscard]] std::optional<sf::Vector2f> transientEngagementSlot(
        EntityId actor,
        const CombatTargetSnapshot& target,
        const Navigation::LevelGrid& grid,
        const ComponentRegistry& components) const;

    void clearSlot(EntityId actor, ComponentRegistry& components) const;
    void clearSlotIf(
        EntityId actor,
        CombatSpatialSlotKind kind,
        ComponentRegistry& components) const;
    [[nodiscard]] bool retryEngagementSlot(
        EntityId actor,
        ComponentRegistry& components) const;
    [[nodiscard]] bool retryGuardSlot(
        EntityId actor,
        ComponentRegistry& components) const;

private:
    struct FormationAnchorRuntime
    {
        std::uint64_t orderId = 0;
        sf::Vector2f forward{1.0f, 0.0f};
        sf::Vector2f desiredForward{1.0f, 0.0f};
        sf::Vector2f committedPosition;
        sf::Vector2f lastPosition;
        std::uint64_t updatedFrame = 0;
    };

    [[nodiscard]] bool slotClaimed(
        EntityId target,
        std::uint32_t ordinal) const;
    [[nodiscard]] std::optional<sf::Vector2f> engagementSlotPosition(
        EntityId attacker,
        const CombatTargetSnapshot& target,
        std::uint32_t ordinal,
        const ComponentRegistry& components) const;

    std::vector<std::pair<EntityId, std::uint32_t>> m_engagementClaims;
    std::vector<FormationAnchorRuntime> m_formationAnchors;
    std::uint64_t m_frame = 0;
};
}
