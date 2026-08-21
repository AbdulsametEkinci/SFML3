#pragma once

#include "WorldSnapshot.hpp"
#include "../Gameplay/BuildingPlacementState.hpp"
#include "../World/GameWorld.hpp"

namespace Presentation
{
class WorldSnapshotBuilder
{
public:
    [[nodiscard]] WorldSnapshot build(
        const World::GameWorld& world,
        EntityId cameraTarget,
        EntityId selectedEntity,
        bool pawnToolPaletteOpen,
        const Gameplay::BuildingPlacementState& buildingPlacement) const;
};
}
