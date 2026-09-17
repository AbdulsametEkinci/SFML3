#pragma once

#include "../Entity/CollisionComponent.hpp"
#include "../Entity/RampTrafficPolicy.hpp"
#include "../World/EntityId.hpp"
#include "../World/RampId.hpp"
#include "../World/RampTraversalDirection.hpp"

#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <optional>

// Immutable input consumed by physics. It contains only collision-relevant
// state and never grants access to the owning entity or mutable components.
struct CollisionBodyView
{
    EntityId id;
    sf::Vector2f position;
    int level = 0;
    const CollisionComponent* collision = nullptr;
    // Optional world-facing barrier derived from an active defence stance.
    // It is copied into the immutable physics view; the component registry is
    // never queried by collision policy.
    std::optional<EllipseCollider> hostileGuard;
    // Generic collision team used only to keep a guard from blocking allies.
    std::optional<int> team;
    // Optional per-axis diameter used only when both bodies opt in and share
    // a team. Terrain, enemies, the Hero and non-combat entities continue to
    // use the authored ellipse unchanged.
    sf::Vector2f friendlyCollisionSize;
    // Explicit collision response capability. Dynamic actors sharing the
    // same active ramp remain mutually collidable while ramp-area obstacles
    // are overridden.
    bool canShareRampCorridor = false;
    RampTrafficPolicy rampTraffic = RampTrafficPolicy::Exclusive;
    std::optional<RampId> activeRampId;
    std::optional<RampTraversalDirection> rampDirection;
};

[[nodiscard]] inline bool canShareRampConvoy(
    const CollisionBodyView& first,
    const CollisionBodyView& second)
{
    return first.rampTraffic == RampTrafficPolicy::Convoy &&
           second.rampTraffic == RampTrafficPolicy::Convoy &&
           first.team && second.team && *first.team == *second.team;
}

[[nodiscard]] inline bool usesCompressedFriendlyCollision(
    const CollisionBodyView& first,
    const CollisionBodyView& second)
{
    const bool firstOptedIn =
        first.friendlyCollisionSize.x > 0.0f ||
        first.friendlyCollisionSize.y > 0.0f;
    const bool secondOptedIn =
        second.friendlyCollisionSize.x > 0.0f ||
        second.friendlyCollisionSize.y > 0.0f;
    return first.team && second.team && *first.team == *second.team &&
           firstOptedIn && secondOptedIn;
}

[[nodiscard]] inline sf::Vector2f ellipseRadiiAgainst(
    const CollisionBodyView& body,
    const CollisionBodyView& other)
{
    if (!body.collision || !body.collision->ellipse)
    {
        return {};
    }
    sf::Vector2f size = body.collision->ellipse->size;
    if (usesCompressedFriendlyCollision(body, other))
    {
        size.x = std::clamp(
            body.friendlyCollisionSize.x,
            1.0f,
            size.x);
        size.y = std::clamp(
            body.friendlyCollisionSize.y,
            1.0f,
            size.y);
    }
    return size * 0.5f;
}

struct CollisionQuery
{
    CollisionBodyView body;
    sf::Vector2f desiredPosition;
};

struct RampTransition
{
    int level = 0;
    std::optional<RampId> activeRampId;
    std::optional<RampTraversalDirection> direction;
};

struct CollisionProjection
{
    sf::Vector2f position;
    RampTransition ramp;
    bool corrected = false;
    bool valid = false;
};

struct MovementResolution
{
    sf::Vector2f position;
    sf::Vector2f displacement;
    RampTransition ramp;
};
