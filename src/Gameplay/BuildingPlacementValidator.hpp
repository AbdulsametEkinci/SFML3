#pragma once

#include "../Entity/EntityKind.hpp"
#include "../World/GameWorld.hpp"

#include <SFML/System/Vector2.hpp>

namespace Gameplay
{
class BuildingPlacementValidator
{
public:
    [[nodiscard]] bool isPlacementValid(
        const World::GameWorld& world,
        EntityKind buildingKind,
        sf::Vector2f position,
        int level) const;
};
}
