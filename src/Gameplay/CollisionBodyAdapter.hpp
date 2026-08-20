#pragma once

#include "../Physics/CollisionBody.hpp"
#include "../World/EntityRegistry.hpp"

#include <vector>

namespace Gameplay::CollisionBodyAdapter
{
[[nodiscard]] CollisionBodyView fromEntity(
    EntityId id,
    const BaseEntity& entity);

[[nodiscard]] std::vector<CollisionBodyView> fromRegistry(
    const EntityRegistry& entities);

void applyMovement(
    const MovementResolution& resolution,
    BaseEntity& entity);
}
