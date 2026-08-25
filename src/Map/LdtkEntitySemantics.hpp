#pragma once

#include "../Entity/EntityKind.hpp"

#include <string_view>

namespace LdtkEntitySemantics
{
inline EntityKind kindFromIdentifier(std::string_view identifier)
{
    if (identifier == "Hero")
    {
        return EntityKind::Hero;
    }
    if (identifier == "Warrior")
    {
        return EntityKind::Warrior;
    }
    if (identifier == "Lancer")
    {
        return EntityKind::Lancer;
    }
    if (identifier == "Sheep")
    {
        return EntityKind::Sheep;
    }
    if (identifier == "Tree1")
    {
        return EntityKind::Tree1;
    }
    if (identifier == "Tree2")
    {
        return EntityKind::Tree2;
    }
    if (identifier == "Tree3")
    {
        return EntityKind::Tree3;
    }
    if (identifier == "Tree4")
    {
        return EntityKind::Tree4;
    }
    if (identifier == "Bushe1")
    {
        return EntityKind::Bushe1;
    }
    if (identifier == "Bushe2")
    {
        return EntityKind::Bushe2;
    }
    if (identifier == "Bushe3")
    {
        return EntityKind::Bushe3;
    }
    if (identifier == "Bushe4")
    {
        return EntityKind::Bushe4;
    }
    if (identifier == "Castle")
    {
        return EntityKind::Castle;
    }
    if (identifier == "Barrack")
    {
        return EntityKind::Barrack;
    }
    if (identifier == "Pawn")
    {
        return EntityKind::Pawn;
    }
    if (identifier == "House1")
    {
        return EntityKind::House;
    }
    if (identifier == "Ramp")
    {
        return EntityKind::RampRight;
    }
    if (identifier == "Ramp_")
    {
        return EntityKind::RampLeft;
    }
    return EntityKind::Unknown;
}
}
