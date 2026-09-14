#pragma once

#include "../Entity/CollisionComponent.hpp"
#include "../World/EntityId.hpp"
#include "../World/RampId.hpp"

#include <SFML/System/Vector2.hpp>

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
    // Explicit collision response capability. Dynamic actors sharing the
    // same active ramp remain mutually collidable while ramp-area obstacles
    // are overridden.
    bool canShareRampCorridor = false;
    std::optional<RampId> activeRampId;
};

struct CollisionQuery
{
    CollisionBodyView body;
    sf::Vector2f desiredPosition;
};

struct RampTransition
{
    int level = 0;
    std::optional<RampId> activeRampId;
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
