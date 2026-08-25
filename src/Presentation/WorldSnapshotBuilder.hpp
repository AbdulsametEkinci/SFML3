#pragma once

#include "WorldSnapshot.hpp"
#include "WorldSnapshotRequest.hpp"
#include "../World/GameWorld.hpp"

namespace Presentation
{
class WorldSnapshotBuilder
{
public:
    [[nodiscard]] WorldSnapshot build(
        const World::GameWorld& world,
        const WorldSnapshotRequest& request) const;
};
}
