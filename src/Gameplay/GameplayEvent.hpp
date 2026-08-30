#pragma once

#include "../Entity/EntityKind.hpp"
#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

#include <variant>
#include <vector>

namespace Gameplay
{
// Events are confirmed simulation facts. Unlike intents, consumers must not
// use them to decide whether an action is legal or mutate gameplay state.
struct EntityDamagedEvent
{
    EntityId source;
    EntityId target;
    EntityKind targetKind = EntityKind::Unknown;
    float damage = 0.0f;
    sf::Vector2f direction;
};

// An entity's health reached zero and it is being defeated (felled / killed /
// removed). Presentation and other read-model consumers may react to it.
struct EntityDefeatedEvent
{
    EntityId target;
    EntityKind targetKind = EntityKind::Unknown;
    sf::Vector2f position;
    int level = 0;
};

using GameplayEvent = std::variant<
    EntityDamagedEvent,
    EntityDefeatedEvent>;
using GameplayEventBuffer = std::vector<GameplayEvent>;
}
