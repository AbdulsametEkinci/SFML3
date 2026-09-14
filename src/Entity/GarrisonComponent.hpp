#pragma once

#include "EntityKind.hpp"
#include "../World/EntityId.hpp"

#include <SFML/System/Vector2.hpp>

// Authored slot recipe. It is independent of Tower/Archer so another prefab
// can expose the same relationship without adding an EntityKind branch to a
// gameplay system.
struct GarrisonSlotDefinition
{
    EntityKind automaticOccupant = EntityKind::Unknown;
    sf::Vector2f localOffset;
    int levelDelta = 0;
    bool spawnWhenConstructed = false;
    bool destroyOccupantWithHost = true;
};

// One garrison slot per host for now. The occupant handle is runtime state;
// automaticSpawnConsumed prevents a dead initial defender from respawning.
struct GarrisonSlotComponent
{
    GarrisonSlotDefinition definition;
    EntityId occupant;
    bool automaticSpawnConsumed = false;

    [[nodiscard]] bool vacant() const
    {
        return !occupant;
    }

    void occupy(EntityId entity)
    {
        occupant = entity;
    }

    void vacate()
    {
        occupant = {};
    }
};

// Reverse ownership edge stored on the defender. This makes host cleanup and
// future "leave tower" commands independent from entity kinds.
struct GarrisonedComponent
{
    EntityId host;
};
