#pragma once

#include "../World/ComponentRegistry.hpp"
#include "../World/EntityRegistry.hpp"

#include <SFML/System/Vector2.hpp>

#include <vector>

namespace Gameplay
{
struct MoveFormationAssignment
{
    EntityId actor;
    sf::Vector2f position;
};

// Pure placement policy. It snapshots one role-aware formation when the
// command is issued; navigation never chases a continuously moving slot.
class MoveFormationPolicy
{
public:
    [[nodiscard]] static std::vector<MoveFormationAssignment> assign(
        const std::vector<EntityId>& actors,
        sf::Vector2f destination,
        const EntityRegistry& entities,
        const ComponentRegistry& components);
};
}
