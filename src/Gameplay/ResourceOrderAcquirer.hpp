#pragma once
#include "ResourceAssignmentState.hpp"
#include "ResourceProfileCatalog.hpp"
#include "../Navigation/NavigationGrid.hpp"
#include "../Physics/CollisionWorld.hpp"
#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

namespace Navigation { class System; }
namespace Gameplay
{
class WorkerOrderTransitions;
enum class ResourceOrderAcquisitionResult
{
    Unavailable, NoWorkAvailable, PendingSearch, OrderAcquired, OrderRetained,
    OrderRetargeted,
};
// Resource discovery and route qualification; caller owns scheduling.
class ResourceOrderAcquirer
{
public:
    [[nodiscard]] ResourceOrderAcquisitionResult acquire(
        EntityId worker, EntityRegistry& entities, ComponentRegistry& components,
        const Navigation::Grid& navigationGrid, const CollisionWorld& collisionWorld,
        Navigation::System& navigation, Navigation::System& routeQualification,
        float dt, ResourceAssignmentState& assignment,
        const ResourceWorkCatalog& workCatalog,
        const WorkerOrderTransitions& transitions) const;
};
}
