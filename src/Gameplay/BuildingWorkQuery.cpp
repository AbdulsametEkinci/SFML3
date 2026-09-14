#include "BuildingWorkQuery.hpp"
#include "../World/EntityRegistry.hpp"
#include "../World/ComponentRegistry.hpp"
#include <limits>

namespace Gameplay::BuildingWorkQueries
{
namespace
{
bool alive(EntityId id, const EntityRegistry& entities, const ComponentRegistry& components)
{
    const auto* health = components.getHealth(id);
    return entities.contains(id) && components.getBuilding(id) &&
        components.getTransform(id) && components.getLevel(id) &&
        components.getInteraction(id) && (!health || !health->depleted());
}
using Eligible = bool (*)(EntityId, const EntityRegistry&, const ComponentRegistry&);
EntityId nearest(EntityId worker, const EntityRegistry& entities,
                 const ComponentRegistry& components, Eligible eligible)
{
    const auto* transform = components.getTransform(worker);
    if (!transform) return {};
    const auto* agent = components.getNavigationAgent(worker);
    EntityId best;
    float bestDistance = std::numeric_limits<float>::max();
    components.each<
        BuildingComponent,
        TransformComponent,
        LevelComponent,
        InteractionArea>(
        [&](
            EntityId id,
            const BuildingComponent&,
            const TransformComponent& candidateTransform,
            const LevelComponent&,
            const InteractionArea&)
        {
        if (!eligible(id, entities, components) ||
            (agent && agent->rejects(id))) return;
        const auto delta = candidateTransform.position - transform->position;
        const float distance = delta.x * delta.x + delta.y * delta.y;
        if (distance < bestDistance) { best = id; bestDistance = distance; }
        });
    return best;
}
}

bool canConstruct(EntityId id, const EntityRegistry& entities, const ComponentRegistry& components)
{
    return alive(id, entities, components) && !components.getBuilding(id)->isConstructed();
}
bool canDeliver(EntityId id, const EntityRegistry& entities, const ComponentRegistry& components)
{
    return alive(id, entities, components) && entities.kind(id) == EntityKind::Castle &&
        components.getBuilding(id)->isConstructed();
}
EntityId nearestConstruction(EntityId worker, const EntityRegistry& entities,
                             const ComponentRegistry& components)
{
    return nearest(worker, entities, components, canConstruct);
}
EntityId nearestCastle(EntityId worker, const EntityRegistry& entities,
                       const ComponentRegistry& components)
{
    return nearest(worker, entities, components, canDeliver);
}
}
