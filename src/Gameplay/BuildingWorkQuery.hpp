#pragma once
#include "../World/EntityId.hpp"
class EntityRegistry;
class ComponentRegistry;

namespace Gameplay::BuildingWorkQueries
{
[[nodiscard]] bool canConstruct(EntityId target, const EntityRegistry& entities,
                               const ComponentRegistry& components);
[[nodiscard]] bool canDeliver(EntityId target, const EntityRegistry& entities,
                             const ComponentRegistry& components);
[[nodiscard]] EntityId nearestConstruction(EntityId worker, const EntityRegistry& entities,
                                          const ComponentRegistry& components);
[[nodiscard]] EntityId nearestCastle(EntityId worker, const EntityRegistry& entities,
                                    const ComponentRegistry& components);
}
