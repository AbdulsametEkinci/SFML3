#pragma once

#include "../Entity/EntityKind.hpp"
#include "../Entity/FactionComponent.hpp"
#include "../World/EntityId.hpp"

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <optional>
#include <vector>

namespace Presentation
{
// Presentation-ready placement data. The snapshot builder deliberately does
// not depend on Gameplay::BuildingPlacementState or its state machine.
struct BuildingPlacementSnapshotInput
{
    EntityKind kind = EntityKind::Unknown;
    sf::Vector2f position;
    int level = 0;
    sf::FloatRect placementBoundsFromPivot;
    int gridSize = 0;
    bool canBuild = false;
    std::optional<PlayerColor> factionColor;
};

// Crosses the application/presentation boundary once per simulation frame.
// It contains only identities and already-decided presentation facts; no UI
// widget and no mutable gameplay state is exposed through this contract.
struct WorldSnapshotRequest
{
    EntityId cameraTarget;
    EntityId selectedEntity;
    std::vector<EntityId> selectedEntities;
    bool pawnToolPaletteOpen = false;
    EntityId buildingMenuOwner;
    std::optional<BuildingPlacementSnapshotInput> buildingPlacement;
};
}
