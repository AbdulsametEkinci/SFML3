#pragma once

#include "../Physics/CollisionBody.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <vector>

class CollisionWorld;

namespace Gameplay::CollisionBodyAdapter
{
[[nodiscard]] CollisionBodyView fromEntity(
    EntityId id,
    const ComponentRegistry& components);

[[nodiscard]] std::vector<CollisionBodyView> fromRegistry(
    const EntityRegistry& entities,
    const ComponentRegistry& components);

void applyMovement(
    const MovementResolution& resolution,
    ComponentRegistry& components,
    EntityId id);

// Tears an entity out of collision, component, and entity storage in one
// consistent step. The world/registry/component removal order must stay
// in lockstep wherever an entity is destroyed (combat, resource depletion).
void remove(
    EntityId id,
    EntityRegistry& entities,
    ComponentRegistry& components,
    CollisionWorld& collisionWorld);
}
