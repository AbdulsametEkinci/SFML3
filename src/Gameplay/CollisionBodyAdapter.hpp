#pragma once

#include "../Physics/CollisionBody.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <vector>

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
}
